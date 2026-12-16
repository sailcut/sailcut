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

#include "sailexport.h"

#include "fileio.h"

/** Exports a sail to a single file.
 *
 * @param sail the sail to export
 * @param filename the file to write to
 * @param format the file format
 * @throws write_error if writing failed.
 */
void exportSail(const CPanelGroup &sail, const QString &filename, const ExportFormat &format)
{
    writeFile(filename, format.encode(sail));
}

/** Exports a sail to one file per panel.
 *
 * @param sail the sail to export
 * @param filename the file name from which the name of each file is derived
 * @param format the file format
 * @throws write_error if writing failed.
 *
 * @see panelFileNames
 */
void exportPanels(const CPanelGroup &sail, const QString &filename, const ExportFormat &format)
{
    const QStringList filenames = panelFileNames(sail, filename, format);
    for (unsigned int i = 0; i < sail.size(); i++)
        exportSail(CPanelGroup(sail[i]), filenames[i], format);
}

/** Returns the names of the files when exporting a sail to one file per panel.
 *
 * @param sail the sail to export
 * @param filename the file name from which the name of each file is derived
 * @param format the file format
 */
QStringList panelFileNames(const CPanelGroup &sail, const QString &filename,
                           const ExportFormat &format)
{
    QString base = filename;
    QString ext = format.extension;
    if (filename.endsWith(ext, Qt::CaseInsensitive)) {
        // Keep the extension as the user typed it.
        ext = filename.right(ext.length());
        base.chop(ext.length());
    }

    QStringList filenames;
    for (unsigned int i = 0; i < sail.size(); i++)
        filenames.append(base + "-" + QString::number(i) + ext);
    return filenames;
}
