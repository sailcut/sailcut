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

#include "fileio.h"

#include <QFile>
#include <QSaveFile>

/** Returns the content of a file.
 *
 * @param filename the file to read from
 * @throws read_error if reading failed.
 */
QByteArray readFile(const QString &filename)
{
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly))
        throw read_error("readFile : cannot open file for read access!");

    const QByteArray data = file.readAll();
    if (file.error() != QFileDevice::NoError)
        throw read_error("readFile : cannot read from file!");
    return data;
}


/** Writes data to a file, replacing its content.
 *
 * If writing fails the existing file is left untouched, unless we cannot
 * create files in its directory.
 *
 * @param filename the file to write to
 * @param data the new content of the file
 * @throws write_error if writing failed.
 */
void writeFile(const QString &filename, const QByteArray &data)
{
    QSaveFile file(filename);

    // If we cannot create a temporary file, overwrite the existing file.
    file.setDirectWriteFallback(true);
    if (!file.open(QIODevice::WriteOnly))
        throw write_error("writeFile : cannot open file for write access!");

    // If the disk becomes full, write() can return a short count without commit() failing.
    if (file.write(data) != data.size() || !file.commit())
        throw write_error("writeFile : cannot write to file!");
}
