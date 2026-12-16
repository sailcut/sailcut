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

#ifndef SAILEXPORT_H
#define SAILEXPORT_H

#include <QByteArray>
#include <QString>
#include <QStringList>

#include "sailcpp/panelgroup.h"

/** The ExportFormat struct describes a file format to which we can export sails.
 *
 * @ingroup FileIo
 */
struct ExportFormat
{
    /** description of the file type, to be translated when it is displayed */
    const char *description;
    /** file extension, including the dot */
    QString extension;
    /** function which converts a sail to this format */
    QByteArray (*encode)(const CPanelGroup &sail);
};

void exportSail(const CPanelGroup &sail, const QString &filename, const ExportFormat &format);
void exportPanels(const CPanelGroup &sail, const QString &filename, const ExportFormat &format);
QStringList panelFileNames(const CPanelGroup &sail, const QString &filename,
                           const ExportFormat &format);

#endif
