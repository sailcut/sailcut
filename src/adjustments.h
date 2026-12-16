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

#ifndef ADJUSTMENTS_H
#define ADJUSTMENTS_H

#include <map>

#include <QCoreApplication>
#include <QLineEdit>
#include <QMessageBox>
#include <QObject>

#include "sailcpp/sailcalc.h"

/** Returns the translated names of some dimensions, separated by commas.
 *
 * @param adjustments the dimensions
 * @param labels the labels of the dimensions in their dialog
 * @param context the translation context of the dialog
 */
template <typename Dimension>
QString dimensionNames(const std::map<Dimension, Adjustment> &adjustments,
                       const std::map<Dimension, const char *> &labels, const char *context)
{
    QStringList names;
    for (const auto &adjustment : adjustments)
        names << QCoreApplication::translate(context, labels.at(adjustment.first)).simplified();
    return names.join(", ");
}

/** Returns the message to display when some dimensions have been adjusted.
 *
 * @param names the names of the dimensions
 */
inline QString adjustmentMessage(const QString &names)
{
    return QObject::tr("These dimensions were out of limits and have been adjusted: %1.")
            .arg(names);
}

/** Displays a dimension, in red if it was too high or purple if it was too low.
 */
template <typename Dimension>
void showDimension(QLineEdit *field, real value, Dimension dimension,
                   const std::map<Dimension, Adjustment> &adjustments)
{
    QPalette palette;
    const auto adjustment = adjustments.find(dimension);
    if (adjustment != adjustments.end())
        palette.setColor(QPalette::Text, adjustment->second == TOO_LOW ? Qt::magenta : Qt::red);
    field->setPalette(palette);
    field->setText(QString::number(value));
}

/** Warns the user if some dimensions of the file they opened are out of limits.
 *
 * @param parent the parent window
 * @param names the names of the dimensions, or an empty string if there are none
 */
inline void warnOutOfLimits(QWidget *parent, const QString &names)
{
    if (!names.isEmpty())
        QMessageBox::information(parent, "Sailcut",
                                 QObject::tr("Some dimensions in this file are out of limits. If "
                                             "you edit the dimensions, these will be adjusted: %1.")
                                         .arg(names));
}

#endif
