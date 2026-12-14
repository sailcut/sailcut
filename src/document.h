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

#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <QList>
#include <QString>

class CBoatElement;

/** The DocumentType struct describes a type of document which we can open and save.
 */
struct DocumentType
{
    /** description of the file type */
    QString description;
    /** file extension, including the dot */
    QString extension;
};

const DocumentType boatDocument = { "Boat definitions", ".boatdef" };
const DocumentType hullDocument = { "Hull definitions", ".hulldef" };
const DocumentType panelsDocument = { "3D sails or hulls", ".panel3d" };
const DocumentType rigDocument = { "Rig definitions", ".rigdef" };
const DocumentType sailDocument = { "Sail definitions", ".saildef" };

bool isDocument(const QString &filename, const DocumentType &type);
void loadPanels(CBoatElement &element);
QString openFilter(const QList<DocumentType> &types);

#endif
