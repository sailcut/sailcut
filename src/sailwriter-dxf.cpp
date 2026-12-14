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

#include "sailwriter-dxf.h"

#include <QString>
#include <QStringList>

#define DXF_ENTITY       0
#define DXF_NAME         2
#define DXF_LINE         6
#define DXF_LAYER        8
#define DXF_X            10
#define DXF_Y            20
#define DXF_Z            30
#define DXF_COLOR        62
#define DXF_HAS_VERTICES 66
#define DXF_FLAG         70
#define DXF_COMMENT      999

#define DXF_BLACK        "0"
#define DXF_RED          "1"
#define DXF_YELLOW       "2"
#define DXF_GREEN        "3"
#define DXF_CYAN         "4"
#define DXF_BLUE         "5"
#define DXF_MAGENTA      "6"
#define DXF_WHITE        "7"

/***********************************

           DXF components

***********************************/

/** Write a DXF atom.
 *
 * @param out the output
 * @param code atom code
 * @param content atom content
 */
static void writeAtom(QByteArray &out, int code, const QString &content)
{
    // Use the same line endings on all platforms.
    out += QByteArray::number(code) + "\r\n" + content.toLatin1() + "\r\n";
}


/** Write a point.
 *
 * @param out the output
 * @param p the point
 * @param index the index of the point in the entity
 */
static void writePoint(QByteArray &out, const CPoint3d &p, int index)
{
    writeAtom(out, DXF_X + index, QString::number(p.x()));
    writeAtom(out, DXF_Y + index, QString::number(p.y()));
    writeAtom(out, DXF_Z + index, QString::number(p.z()));
}


/** Write a triangular face, unless it is empty.
 *
 * @param out the output
 * @param p0 first point
 * @param p1 second point
 * @param p2 third point
 * @param layer
 */
static void writeFace(QByteArray &out, const CPoint3d &p0, const CPoint3d &p1, const CPoint3d &p2, unsigned int layer)
{
    const real area = CVector3d::crossProduct(p1 - p0, p2 - p0).length();
    if (area <= EPS)
        return;

    writeAtom(out, DXF_ENTITY, "3DFACE");
    writeAtom(out, DXF_LAYER, QString::number(layer));
    writePoint(out, p0, 0);
    writePoint(out, p1, 1);
    writePoint(out, p2, 2);

    // AutoCAD expects four points, so repeat the last one.
    writePoint(out, p2, 3);
}


/** Write a 2D vertex.
 *
 * @param out the output
 * @param pt point
 * @param layer
 */
static void writeVertex(QByteArray &out, const CPoint3d &pt, unsigned int layer)
{
    writeAtom(out, DXF_ENTITY, "VERTEX");
    writeAtom(out, DXF_LAYER, QString::number(layer));
    writeAtom(out, DXF_X, QString::number(pt.x()));
    writeAtom(out, DXF_Y, QString::number(pt.y()));
}


/** Write an outline as a closed 2D polyline.
 *
 * @param out the output
 * @param points the points of the outline
 * @param layer
 * @param color the color
 */
static void writeOutline(QByteArray &out, const std::vector<CPoint3d> &points, unsigned int layer, const QString &color)
{
    writeAtom(out, DXF_ENTITY, "POLYLINE");
    writeAtom(out, DXF_LAYER, QString::number(layer));
    writeAtom(out, DXF_COLOR, color);
    writeAtom(out, DXF_HAS_VERTICES, "1");
    writeAtom(out, DXF_LINE, "CONTINUOUS");

    CPoint3d last = points[0];
    writeVertex(out, last, layer);
    for (const CPoint3d &point : points)
    {
        // Skip repeated points.
        if (CVector3d(point - last).length() > EPS_DISTANCE)
        {
            writeVertex(out, point, layer);
            last = point;
        }
    }

    // Close the outline.
    writeVertex(out, points[0], layer);
    writeAtom(out, DXF_ENTITY, "SEQEND");
}


/** Write everything which comes before the panels.
 *
 * @param out the output
 * @param layerColors the color of each layer
 */
static void writeBegin(QByteArray &out, const QStringList &layerColors)
{
    writeAtom(out, DXF_COMMENT, "DXF created by Sailcut CAD");

    // Write an empty header section.
    writeAtom(out, DXF_ENTITY, "SECTION");
    writeAtom(out, DXF_NAME, "HEADER");
    writeAtom(out, DXF_ENTITY, "ENDSEC");

    // Write the layers.
    writeAtom(out, DXF_ENTITY, "SECTION");
    writeAtom(out, DXF_NAME, "TABLES");
    writeAtom(out, DXF_ENTITY, "TABLE");
    writeAtom(out, DXF_NAME, "LAYER");
    writeAtom(out, DXF_FLAG, "6");
    for (int i = 0; i < layerColors.size(); i++)
    {
        writeAtom(out, DXF_ENTITY, "LAYER");
        writeAtom(out, DXF_NAME, QString::number(i + 1));
        writeAtom(out, DXF_FLAG, "64");
        writeAtom(out, DXF_COLOR, layerColors[i]);
        writeAtom(out, DXF_LINE, "CONTINUOUS");
    }
    writeAtom(out, DXF_ENTITY, "ENDTAB");
    writeAtom(out, DXF_ENTITY, "ENDSEC");

    // Start the section which contains the panels.
    writeAtom(out, DXF_ENTITY, "SECTION");
    writeAtom(out, DXF_NAME, "ENTITIES");
}


/** Write everything which comes after the panels.
 *
 * @param out the output
 */
static void writeEnd(QByteArray &out)
{
    writeAtom(out, DXF_ENTITY, "ENDSEC");
    writeAtom(out, DXF_ENTITY, "EOF");
}


/***********************************

           2D DXF export

***********************************/

/** Write the draw and cut lines of a developed panel.
 *
 * @param out the output
 * @param panel the panel to write
 * @param layer the layer on which the panel is written
 */
static void writePanel2d(QByteArray &out, const CPanel &panel, unsigned int layer)
{
    writeOutline(out, panel.outline(), layer, DXF_BLUE);
    writeOutline(out, panel.cutOutline(), layer, DXF_RED);
}


/** Converts a developed sail to a 2D DXF document, with one panel per layer.
 *
 * @param sail the sail to convert
 */
QByteArray toDxf2d(const CPanelGroup &sail)
{
    QStringList layerColors;
    for (unsigned int i = 0; i < sail.size(); i++)
        layerColors.append(DXF_GREEN);

    QByteArray out;
    writeBegin(out, layerColors);
    for (unsigned int i = 0; i < sail.size(); i++)
        writePanel2d(out, sail[i], i + 1);
    writeEnd(out);
    return out;
}


/***********************************

           3D DXF export

***********************************/

/** Write the faces of a 3D panel.
 *
 * @param out the output
 * @param panel the panel to write
 * @param layer the layer on which the panel is written
 */
static void writePanel3d(QByteArray &out, const CPanel &panel, unsigned int layer)
{
    const CSide &top = panel.top;
    const CSide &btm = panel.bottom;
    const CSide &left = panel.left;
    const CSide &right = panel.right;
    unsigned int i;

    // Left triangle fan.
    CPoint3d center = (left.front() + left.back()) * 0.5;
    for (i = 1; i < left.size(); i++)
        writeFace(out, center, left[i-1], left[i], layer);

    // Panel triangle strip.
    for (i = 1; i < top.size(); i++)
    {
        writeFace(out, top[i-1], btm[i-1], top[i], layer);
        writeFace(out, top[i], btm[i], btm[i-1], layer);
    }

    // Right triangle fan.
    center = (right.front() + right.back()) * 0.5;
    for (i = 1; i < right.size(); i++)
        writeFace(out, center, right[i-1], right[i], layer);
}


/** Converts a 3D sail to a 3D DXF document, with one panel per layer.
 *
 * @param sail the sail to convert
 */
QByteArray toDxf3d(const CPanelGroup &sail)
{
    // Alternate between two colors to tell the panels apart.
    QStringList layerColors;
    for (unsigned int i = 0; i < sail.size(); i++)
        layerColors.append(i % 2 ? DXF_YELLOW : DXF_CYAN);

    QByteArray out;
    writeBegin(out, layerColors);
    for (unsigned int i = 0; i < sail.size(); i++)
        writePanel3d(out, sail[i], i + 1);
    writeEnd(out);
    return out;
}
