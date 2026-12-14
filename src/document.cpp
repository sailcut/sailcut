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

#include "document.h"

#include <QObject>
#include <QStringList>

#include "saildoc.h"
#include "sailcpp/hullworker.h"
#include "sailcpp/rigworker.h"
#include "sailcpp/sailworker.h"

/** Returns whether a file is of the given type, based on its extension.
 *
 * @param filename the name of the file
 * @param type the type of document
 */
bool isDocument(const QString &filename, const DocumentType &type)
{
    return filename.endsWith(type.extension, Qt::CaseInsensitive);
}


/** Loads the panels of a boat element from the file it refers to.
 *
 * @param element the boat element, its type and file name must be set
 * @throws read_error if reading failed, or another exception if the panels
 *         cannot be calculated.
 */
void loadPanels(CBoatElement &element)
{
    const QString filename = QString::fromStdString(element.filename);

    // Only replace the panels, not the description of the element.
    CPanelGroup &panels = element;
    switch (element.type)
    {
    case SAILDEF:
        panels = CSailWorker(readSailDef(filename)).makeSail();
        break;
    case HULLDEF:
        panels = CHullWorker(readHullDef(filename)).makeHull();
        break;
    case RIGDEF:
        panels = CRigWorker(readRigDef(filename)).makeRig();
        break;
    case PANELGROUP:
        panels = readPanelGroup(filename);
        break;
    }
}


/** Returns the filter for a dialog which opens documents.
 *
 * @param types the types of documents which can be opened
 */
QString openFilter(const QList<DocumentType> &types)
{
    QStringList patterns;
    for (const DocumentType &type : types)
        patterns.append("*" + type.extension);
    return QObject::tr("Sailcut CAD files") + " (" + patterns.join(" ") + ")";
}
