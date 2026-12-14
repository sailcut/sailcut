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

#include <cmath>

#include <QLabel>
#include <QRadioButton>
#include <QLineEdit>

#include <QMessageBox>

#include "adjustments.h"
#include "formhulldef.h"


/** The names of the dimensions. Some labels of the dialog are used by both the
 *  deck and the bottom, so they cannot be displayed on their own.
 */
static const std::map<HullDimension, const char*> dimensionLabels = {
    { BOTTOM_LENGTH, QT_TRANSLATE_NOOP("CFormHullDef", "Bottom length") },
    { BOTTOM_FORWARD_HEIGHT, QT_TRANSLATE_NOOP("CFormHullDef", "Bottom forward height") },
    { BOTTOM_AFT_HEIGHT, QT_TRANSLATE_NOOP("CFormHullDef", "Bottom aft height") },
    { BOTTOM_MAX_WIDTH, QT_TRANSLATE_NOOP("CFormHullDef", "Bottom max width") },
    { BOTTOM_AFT_WIDTH, QT_TRANSLATE_NOOP("CFormHullDef", "Bottom aft width") },
    { DECK_FORWARD_HEIGHT, QT_TRANSLATE_NOOP("CFormHullDef", "Deck forward height") },
    { DECK_AFT_HEIGHT, QT_TRANSLATE_NOOP("CFormHullDef", "Deck aft height") },
};


/** The constructor.
 *
 * @param parent the parent window
 * @param hullptr pointer to the CHullDef
 */
CFormHullDef::CFormHullDef( QWidget* parent, CHullDef * hullptr )
        : QDialog(parent)
{
    setupUi(this);
    setModal(true);

    /* we store the pointer to the CHullDef so we can update it when
       the user clicks OK */
    hulldef = hullptr;

    showDimensions( HullAdjustments() );

    /// signal and slots connections
    connect( btnCheck, SIGNAL( clicked() ), this, SLOT( slotCheck() ) );
    connect( btnOK, SIGNAL( clicked() ), this, SLOT( accept() ) );
    connect( btnCancel, SIGNAL( clicked() ), this, SLOT( reject() ) );

    // resize
    resize(minimumSizeHint());
}


/** Reads the dimensions entered by the user, and adjusts the ones which
 *  are out of limits.
 *
 *  @return the dimensions which were out of limits
 */
HullAdjustments CFormHullDef::check()
{
    readDimensions();
    const HullAdjustments adjustments = adjustDimensions(*hulldef);
    showDimensions(adjustments);
    return adjustments;
}


/** Saves the parameters entered by the user in the CHullDef.
 *  slot connected to OK button
 */
void CFormHullDef::accept()
{
    // Let the user review the adjusted dimensions before closing the dialog.
    if (slotCheck())
        QDialog::accept();
}


/** Returns the translated names of some dimensions, separated by commas.
 */
QString CFormHullDef::dimensionNames(const HullAdjustments &adjustments)
{
    return ::dimensionNames(adjustments, dimensionLabels, "CFormHullDef");
}


/** Checks the dimensions, and tells the user if some were adjusted.
 *  Slot connected to the Check button.
 *
 *  @return whether all the dimensions were within limits
 */
bool CFormHullDef::slotCheck()
{
    const HullAdjustments adjustments = check();
    if (adjustments.empty())
        return true;

    QMessageBox::information(this, "Sailcut", adjustmentMessage(dimensionNames(adjustments)));
    return false;
}


/** Stores the dimensions entered by the user in the CHullDef.
 */
void CFormHullDef::readDimensions()
{
    hulldef->hullID = txt_HullID->text().simplified().toStdString();

    // deck
    hulldef->DfwdHeight = txt_DfwdHeight->text().toDouble();
    hulldef->DaftHeight = txt_DaftHeight->text().toDouble();
    hulldef->DSlopeA = spinBox_DSlopeA->value();

    // bottom
    hulldef->BLWL = txt_BLWL->text().toDouble();
    hulldef->StemA = spinBox_StemA->value();
    hulldef->TransomA = spinBox_TransomA->value();
    hulldef->BfwdHeight = txt_BfwdHeight->text().toDouble();
    hulldef->BaftHeight = txt_BaftHeight->text().toDouble();
    hulldef->BSlopeA = spinBox_BSlopeA->value();
    hulldef->BBW = txt_BBW->text().toDouble();
    hulldef->BBWPos = spinBox_BBWPos->value();
    hulldef->BaftW = txt_BaftW->text().toDouble();
    hulldef->BfwdShape = spinBox_BfwdShape->value();
    hulldef->BaftShape = spinBox_BaftShape->value();
    hulldef->BDeadriseA = spinBox_BDeadriseA->value();
    hulldef->BSweepA = spinBox_BSweepA->value();

    // planking
    hulldef->NBPlank = spinBox_NBPlank->value();
    hulldef->AutoPlank = checkBox_AutoPlank->isChecked();
    hulldef->TopPlankA = spinBox_TopPlankA->value();
    hulldef->LowPlankA = spinBox_LowPlankA->value();
}


/** Displays the dimensions of the hull.
 *
 *  @param adjustments the dimensions to highlight
 */
void CFormHullDef::showDimensions(const HullAdjustments &adjustments)
{
    txt_HullID->setText(QString::fromStdString(hulldef->hullID));

    // deck
    showDimension(txt_DfwdHeight, hulldef->DfwdHeight, DECK_FORWARD_HEIGHT, adjustments);
    showDimension(txt_DaftHeight, hulldef->DaftHeight, DECK_AFT_HEIGHT, adjustments);
    spinBox_DSlopeA->setValue(hulldef->DSlopeA);

    // bottom
    showDimension(txt_BLWL, hulldef->BLWL, BOTTOM_LENGTH, adjustments);
    spinBox_StemA->setValue(hulldef->StemA);
    spinBox_TransomA->setValue(hulldef->TransomA);
    showDimension(txt_BfwdHeight, hulldef->BfwdHeight, BOTTOM_FORWARD_HEIGHT, adjustments);
    showDimension(txt_BaftHeight, hulldef->BaftHeight, BOTTOM_AFT_HEIGHT, adjustments);
    spinBox_BSlopeA->setValue(hulldef->BSlopeA);
    showDimension(txt_BBW, hulldef->BBW, BOTTOM_MAX_WIDTH, adjustments);
    spinBox_BBWPos->setValue(hulldef->BBWPos);
    showDimension(txt_BaftW, hulldef->BaftW, BOTTOM_AFT_WIDTH, adjustments);
    spinBox_BfwdShape->setValue(hulldef->BfwdShape);
    spinBox_BaftShape->setValue(hulldef->BaftShape);
    spinBox_BDeadriseA->setValue(hulldef->BDeadriseA);
    spinBox_BSweepA->setValue(hulldef->BSweepA);

    // planking
    spinBox_NBPlank->setValue(hulldef->NBPlank);
    checkBox_AutoPlank->setChecked(hulldef->AutoPlank);
    spinBox_TopPlankA->setValue(hulldef->TopPlankA);
    spinBox_LowPlankA->setValue(hulldef->LowPlankA);
}
