/*
 * Copyright (C) Robert Lainé & Jeremy Lainé
 * See AUTHORS file for a full list of contributors.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 */

#include "sailwriter-3mf.h"

#include <QDataStream>
#include <QIODevice>
#include <QList>
#include <QXmlStreamWriter>

/***********************************

           ZIP archive

***********************************/

/** A file inside a ZIP archive.
 */
struct ZipEntry
{
    QByteArray name;
    QByteArray data;
};

/** Returns the checksum which is used in ZIP archives, known as CRC-32.
 */
static quint32 checksum(const QByteArray &data)
{
    quint32 crc = 0xFFFFFFFF;
    for (const char byte : data) {
        crc ^= quint8(byte);
        for (int bit = 0; bit < 8; bit++)
            crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320 : crc >> 1;
    }
    return ~crc;
}

/** Write the description of a file, which is found both in front of its data
 *  and in the directory at the end of the archive.
 */
static void writeZipDescription(QDataStream &out, const ZipEntry &entry)
{
    // The date is the earliest possible one, the first of January 1980.
    const quint16 version = 20, flags = 0, uncompressed = 0, time = 0, date = 0x21, extraSize = 0;

    out << version << flags << uncompressed << time << date << checksum(entry.data);
    out << quint32(entry.data.size()) << quint32(entry.data.size());
    out << quint16(entry.name.size()) << extraSize;
}

/** Returns a ZIP archive which holds the given files, without compressing them.
 */
static QByteArray toZip(const QList<ZipEntry> &entries)
{
    const quint32 fileSignature = 0x04034B50, directorySignature = 0x02014B50,
                  endSignature = 0x06054B50;

    QByteArray files, directory, end;
    QDataStream filesOut(&files, QIODevice::WriteOnly);
    QDataStream directoryOut(&directory, QIODevice::WriteOnly);
    QDataStream endOut(&end, QIODevice::WriteOnly);
    for (QDataStream *out : { &filesOut, &directoryOut, &endOut })
        out->setByteOrder(QDataStream::LittleEndian);

    for (const ZipEntry &entry : entries) {
        const quint32 offset = files.size();
        filesOut << fileSignature;
        writeZipDescription(filesOut, entry);
        filesOut.writeRawData(entry.name.constData(), entry.name.size());
        filesOut.writeRawData(entry.data.constData(), entry.data.size());

        const quint16 version = 20, commentSize = 0, disk = 0, internalAttributes = 0;
        const quint32 externalAttributes = 0;
        directoryOut << directorySignature << version;
        writeZipDescription(directoryOut, entry);
        directoryOut << commentSize << disk << internalAttributes << externalAttributes << offset;
        directoryOut.writeRawData(entry.name.constData(), entry.name.size());
    }

    const quint16 disk = 0, directoryDisk = 0, count = entries.size(), commentSize = 0;
    endOut << endSignature << disk << directoryDisk << count << count;
    endOut << quint32(directory.size()) << quint32(files.size()) << commentSize;
    return files + directory + end;
}

/***********************************

            3MF export

***********************************/

/** Returns the index of a point, which is added if it is not in the list yet.
 */
static size_t indexOf(std::vector<CPoint3d> &points, const CPoint3d &point)
{
    for (size_t i = 0; i < points.size(); i++)
        if (qFuzzyCompare(points[i], point))
            return i;
    points.push_back(point);
    return points.size() - 1;
}

/** Write the surface of a panel.
 */
static void writeMesh(QXmlStreamWriter &xml, const CPanel &panel)
{
    // Triangles which are next to each other must refer to the same points.
    std::vector<CPoint3d> points;
    std::vector<std::array<size_t, 3>> triangles;
    for (const CTriangle &triangle : panel.triangles())
        triangles.push_back({ indexOf(points, triangle[0]), indexOf(points, triangle[1]),
                              indexOf(points, triangle[2]) });

    xml.writeStartElement("mesh");
    xml.writeStartElement("vertices");
    for (const CPoint3d &point : points) {
        xml.writeEmptyElement("vertex");
        xml.writeAttribute("x", QString::number(point.x(), 'f', 6));
        xml.writeAttribute("y", QString::number(point.y(), 'f', 6));
        xml.writeAttribute("z", QString::number(point.z(), 'f', 6));
    }
    xml.writeEndElement();
    xml.writeStartElement("triangles");
    for (const std::array<size_t, 3> &triangle : triangles) {
        xml.writeEmptyElement("triangle");
        xml.writeAttribute("v1", QString::number(triangle[0]));
        xml.writeAttribute("v2", QString::number(triangle[1]));
        xml.writeAttribute("v3", QString::number(triangle[2]));
    }
    xml.writeEndElement();
    xml.writeEndElement();
}

/** Returns the 3D model, with one object per panel.
 */
static QByteArray toModel(const CPanelGroup &sail)
{
    QByteArray model;
    QXmlStreamWriter xml(&model);
    xml.setAutoFormatting(true);
    xml.setAutoFormattingIndent(1);
    xml.writeStartDocument();
    xml.writeStartElement("model");
    xml.writeDefaultNamespace("http://schemas.microsoft.com/3dmanufacturing/core/2015/02");
    xml.writeAttribute("unit", "millimeter");

    xml.writeStartElement("metadata");
    xml.writeAttribute("name", "Title");
    xml.writeCharacters(QString::fromStdString(sail.title));
    xml.writeEndElement();

    xml.writeStartElement("resources");
    for (size_t i = 0; i < sail.size(); i++) {
        // The "surface" type would be more accurate as a sail has no thickness,
        // but some programs such as PrusaSlicer cannot open it.
        xml.writeStartElement("object");
        xml.writeAttribute("id", QString::number(i + 1));
        xml.writeAttribute("type", "model");
        xml.writeAttribute("name", "Panel " + QString::fromStdString(sail[i].label.name));
        writeMesh(xml, sail[i]);
        xml.writeEndElement();
    }
    xml.writeEndElement();

    xml.writeStartElement("build");
    for (size_t i = 0; i < sail.size(); i++) {
        xml.writeEmptyElement("item");
        xml.writeAttribute("objectid", QString::number(i + 1));
    }
    xml.writeEndElement();

    xml.writeEndElement();
    xml.writeEndDocument();
    return model;
}

/** Converts a 3D sail to a 3MF document, with one object per panel.
 *
 * @param sail the sail to convert
 */
QByteArray to3mf(const CPanelGroup &sail)
{
    const QByteArray contentTypes =
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">\n"
            " <Default Extension=\"rels\" "
            "ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>\n"
            " <Default Extension=\"model\" "
            "ContentType=\"application/vnd.ms-package.3dmanufacturing-3dmodel+xml\"/>\n"
            "</Types>\n";

    const QByteArray relationships =
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<Relationships "
            "xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">\n"
            " <Relationship Id=\"model\" Target=\"/3D/3dmodel.model\""
            " Type=\"http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel\"/>\n"
            "</Relationships>\n";

    return toZip({
            { "[Content_Types].xml", contentTypes },
            { "_rels/.rels", relationships },
            { "3D/3dmodel.model", toModel(sail) },
    });
}
