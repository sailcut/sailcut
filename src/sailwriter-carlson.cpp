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

#include "sailwriter-carlson.h"

#include <iomanip>
#include <sstream>

#define CRLF "\r\n"

/** Write the header of a panel.
 *
 * @param out the output
 * @param label the label of the panel
 */
static void writePanelHeader(std::ostream &out, const CPanelLabel &label)
{
    // The label is always horizontal.
    const int rotation = 0;

    out << "panel, " << label.name << ", " << label.color << ", " << label.origin.x() << ", "
        << label.origin.y() << ", " << rotation << ", " << label.height << CRLF;
}

/** Write an outline.
 *
 * @param out the output
 * @param command what to do with the outline, either "draw" or "cut"
 * @param points the points of the outline
 */
static void writeOutline(std::ostream &out, const char *command,
                         const std::vector<CPoint3d> &points)
{
    // The first column is 16 characters wide.
    out << std::left;
    out << std::setw(16) << command << points.size() << CRLF;
    for (const CPoint3d &point : points)
        out << std::setw(16) << point.x() << point.y() << CRLF;
}

/** Converts a developed sail to the Carlson plotter format.
 *
 * @param sail the sail to convert
 */
QByteArray toCarlson(const CPanelGroup &sail)
{
    std::ostringstream out;
    out << "Sailcut Carlson plotter development: Test1" << CRLF;
    for (const CPanel &panel : sail) {
        writePanelHeader(out, panel.label);
        writeOutline(out, "draw", panel.outline());
        writeOutline(out, "cut", panel.cutOutline());
    }
    out << "EOF" << CRLF;
    return QByteArray::fromStdString(out.str());
}
