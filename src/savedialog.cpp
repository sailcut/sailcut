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

#include "savedialog.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>

/** Asks the user whether to replace the files which already exist, if any.
 *
 * @param parent the parent widget
 * @param filenames the files we are about to write
 * @return whether we can write the files
 */
bool confirmOverwrite(QWidget *parent, const QStringList &filenames)
{
    QStringList existing;
    for (const QString &filename : filenames)
        if (QFileInfo::exists(filename))
            existing.append(QFileInfo(filename).fileName());
    if (existing.isEmpty())
        return true;

    const QString question =
            QObject::tr("Do you want to replace these files?") + "\n\n" + existing.join(", ");
    const auto answer = QMessageBox::question(parent, QObject::tr("Save"), question,
                                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    return answer == QMessageBox::Yes;
}

/** Displays a dialog to choose the file to save to, and adds the extension
 *  if the user did not type it.
 *
 * @param parent the parent widget
 * @param filename the initial file name
 * @param description the description of the file type
 * @param extension the file extension, including the dot
 * @return the name of the file, or a null string if the user cancelled
 */
QString getSaveFileName(QWidget *parent, const QString &filename, const QString &description,
                        const QString &extension)
{
    const QString filter = description + " (*" + extension + ")";
    const QString chosen =
            QFileDialog::getSaveFileName(parent, QObject::tr("Save"), filename, filter);
    if (chosen.isNull() || chosen.endsWith(extension, Qt::CaseInsensitive))
        return chosen;

    // The dialog does not know that we add the extension, so check for an existing file.
    const QString completed = chosen + extension;
    if (!confirmOverwrite(parent, { completed }))
        return QString();
    return completed;
}
