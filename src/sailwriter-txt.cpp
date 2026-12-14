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

#include "sailwriter-txt.h"

#include <sstream>

/** Converts a sail to text.
 *
 * @param sail the sail to convert
 */
QByteArray toTxt(const CPanelGroup &sail)
{
    std::ostringstream out;
    out << sail.title << std::endl;
    out << sail;

    // Use the same line endings on all platforms.
    return QByteArray::fromStdString(out.str()).replace("\n", "\r\n");
}
