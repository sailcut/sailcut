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
#include <iostream>

#include <QLabel>
#include <QRadioButton>

#include <QMessageBox>

#include "adjustments.h"
#include "formrigdef.h"
#include "sailcpp/rigworker.h"


/** The constructor.
 *
 * @param parent the parent window
 * @param rigptr pointer to the CRigDef
 */
CFormRigDef::CFormRigDef( QWidget* parent, CRigDef * rigptr )
        : QDialog(parent)
{
    setupUi(this);
    setModal(true);

    /* we store the pointer to the CRigDef so we can update it when
       the user clicks OK */
    rigdef = rigptr;

    connect( btnOK, SIGNAL( clicked() ), this, SLOT( accept() ) );
    connect( btnCancel, SIGNAL( clicked() ), this, SLOT( reject() ) );
    connect( btnCheck, SIGNAL( clicked() ), this, SLOT( slotCheck() ) );
    connect( spinBox_SPNB, SIGNAL( valueChanged(int) ), this, SLOT( slotSpreaderNumber(int) ) );

    showDimensions( RigAdjustments() );
    slotSpreaderNumber( spinBox_SPNB->value() );

    // resize
    resize(minimumSizeHint());
}


/** The labels of the dimensions in the dialog, which are translated with it. */
static const std::map<RigDimension, const char*> dimensionLabels = {
    { RIG_FORETRIANGLE_HOIST, "Fore triangle hoist" },
    { RIG_FORETRIANGLE_BASE, "Fore triangle base" },
    { MAST_HEIGHT, "Mast height" },
    { MAST_CHORD, "Mast chord" },
    { MAST_WIDTH, "Mast width" },
    { MAST_RAKE, "Mast rake" },
    { MAST_ROUND, "Mast round" },
    { MAINSAIL_TACK_HEIGHT, "Tack height " },
    { MAINSAIL_HEAD_HEIGHT, "Head height" },
    { CAP_SHROUD_HEIGHT, "Cap shroud height" },
    { CAP_SHROUD_BASE, "Cap shroud base width" },
    { LOWER_SHROUD_BASE, "Lower shroud base width " },
    { SPREADER_NUMBER, "Number of spreaders" },
    { SPREADER_HEIGHT_1, "SPH1" },
    { SPREADER_HEIGHT_2, "SPH2" },
    { SPREADER_HEIGHT_3, "SPH3" },
};


/** Save the parameters entered by the user in the CRigDef.
 *  slot connected to OK button
 */
void CFormRigDef::accept()
{
    // Let the user review the adjusted dimensions before closing the dialog.
    if (slotCheck())
        QDialog::accept();
}


/** Returns the translated names of some dimensions, separated by commas.
 */
QString CFormRigDef::dimensionNames(const RigAdjustments &adjustments)
{
    return ::dimensionNames(adjustments, dimensionLabels, "CFormRigDefBase");
}


/** Sets the strings of the subwidgets using the current
 *  language.
 */
void CFormRigDef::languageChange()
{   /* FIXME use proper labels
    lbl_RigID->setText( tr("Rig identification") );
    lbl_foreJ->setText( tr("Fore triangle base") );
    lbl_foreI->setText( tr("Fore triangle height") );
    lbl_MastWidth->setText( tr("Mast width") );
    lbl_MastChord->setText( tr("Mast chord") );
    lbl_MastRakeAngle->setText( tr("Mast rake angle") );
    lbl_MastRake->setText( tr("Mast rake") );
    lbl_MastHeight->setText( tr("Mast height") );
    lbl_MastRound->setText( tr("Mast round") );
    lbl_MastRoundPos->setText( tr("Mast round position") );

    lbl_CapShroudHeight->setText( tr("Cap shroud height") );
    lbl_CapShroudBase->setText( tr("Cap shroud base width") );
    lbl_LowerShroudBase->setText( tr("Lower shroud base width") );
    lbl_SpreaderHeight1->setText( tr("Spreader height") );
    lbl_SpreaderHeight2->setText( tr("Spreader height") );
    lbl_SpreaderHeight3->setText( tr("Spreader height") );
    lbl_SpreaderWidth1->setText( tr("Spreader width") );
    lbl_SpreaderWidth2->setText( tr("Spreader width") );
    lbl_SpreaderWidth3->setText( tr("Spreader width") );
    label_SpreaderNumber->setText( tr("Number of spreaders") );

    lbl_BAD->setText( tr("Mainsail tack height") );
    lbl_HAD->setText( tr("Mainsail head height") );
    lbl_Luff_Round->setText( tr("Luff round") );
    lbl_Luff->setText( tr("Luff length") );

    */
}


/** Reads the dimensions entered by the user, and adjusts the ones which
 *  are out of limits.
 *
 *  @return the dimensions which were out of limits
 */
RigAdjustments CFormRigDef::check()
{
    readDimensions();
    const RigAdjustments adjustments = adjustDimensions(*rigdef);
    showDimensions(adjustments);
    return adjustments;
}


/** Stores the dimensions entered by the user in the CRigDef.
 */
void CFormRigDef::readDimensions()
{
    rigdef->rigID = txt_RigID->text().simplified().toStdString();
    rigdef->foreI = txt_foreI->text().toDouble();
    rigdef->foreJ = txt_foreJ->text().toDouble();
    rigdef->MHeight = txt_MH->text().toDouble();
    rigdef->MChord = txt_MC->text().toDouble();
    rigdef->MWidth = txt_MW->text().toDouble();
    rigdef->MRakeM = txt_MRkM->text().toDouble();
    rigdef->MRnd = txt_MRnd->text().toDouble();
    rigdef->BAD = txt_BAD->text().toDouble();
    rigdef->HAD = txt_HAD->text().toDouble();
    rigdef->CSH = txt_CSH->text().toDouble();
    rigdef->CSB = txt_CSB->text().toDouble();
    rigdef->LSB = txt_LSB->text().toDouble();
    rigdef->SPH[1] = txt_SPH1->text().toDouble();
    rigdef->SPH[2] = txt_SPH2->text().toDouble();
    rigdef->SPH[3] = txt_SPH3->text().toDouble();
    rigdef->SPW[1] = txt_SPW1->text().toDouble();
    rigdef->SPW[2] = txt_SPW2->text().toDouble();
    rigdef->SPW[3] = txt_SPW3->text().toDouble();
    rigdef->MRndPos = spinBox_MRndPos->value();
    rigdef->SPNB = spinBox_SPNB->value();
}


/** Displays the dimensions of the rig, and of the mainsail which fits it.
 *
 *  @param adjustments the dimensions to highlight
 */
void CFormRigDef::showDimensions(const RigAdjustments &adjustments)
{
    txt_RigID->setText(QString::fromStdString(rigdef->rigID));
    showDimension(txt_foreI, rigdef->foreI, RIG_FORETRIANGLE_HOIST, adjustments);
    showDimension(txt_foreJ, rigdef->foreJ, RIG_FORETRIANGLE_BASE, adjustments);
    showDimension(txt_MH, rigdef->MHeight, MAST_HEIGHT, adjustments);
    showDimension(txt_MC, rigdef->MChord, MAST_CHORD, adjustments);
    showDimension(txt_MW, rigdef->MWidth, MAST_WIDTH, adjustments);
    showDimension(txt_MRkM, rigdef->MRakeM, MAST_RAKE, adjustments);
    showDimension(txt_MRnd, rigdef->MRnd, MAST_ROUND, adjustments);
    showDimension(txt_BAD, rigdef->BAD, MAINSAIL_TACK_HEIGHT, adjustments);
    showDimension(txt_HAD, rigdef->HAD, MAINSAIL_HEAD_HEIGHT, adjustments);
    showDimension(txt_CSH, rigdef->CSH, CAP_SHROUD_HEIGHT, adjustments);
    showDimension(txt_CSB, rigdef->CSB, CAP_SHROUD_BASE, adjustments);
    showDimension(txt_LSB, rigdef->LSB, LOWER_SHROUD_BASE, adjustments);
    showDimension(txt_SPH1, rigdef->SPH[1], SPREADER_HEIGHT_1, adjustments);
    showDimension(txt_SPH2, rigdef->SPH[2], SPREADER_HEIGHT_2, adjustments);
    showDimension(txt_SPH3, rigdef->SPH[3], SPREADER_HEIGHT_3, adjustments);
    txt_SPW1->setText(QString::number(rigdef->SPW[1]));
    txt_SPW2->setText(QString::number(rigdef->SPW[2]));
    txt_SPW3->setText(QString::number(rigdef->SPW[3]));
    spinBox_MRndPos->setValue(rigdef->MRndPos);
    spinBox_SPNB->setValue(rigdef->SPNB);
    lbl_MRkD->setText(QString::number(rigdef->MRakeD));
    showMainSail();
}


/** Calculates the tack and luff of the mainsail which fits the rig, and
 *  displays them.
 */
void CFormRigDef::showMainSail()
{
    CRigWorker worker(*rigdef);
    rigdef->MStack = worker.mastCenter( rigdef->BAD ) + CVector3d(rigdef->MChord /2, 0, 0);
    rigdef->MShead = worker.mastCenter( rigdef->HAD ) + CVector3d(rigdef->MChord /2, 0, 0);

    CVector3d MSluff = CVector3d(rigdef->MShead - rigdef->MStack);

    // compute mainsail luff round and its position
    CPoint3d p1, p2;
    real h=0, rd1 = 0, rd2 = 0;
    unsigned int rdPos = 49;
    unsigned int j = 5;
    do
    {
        j++;
        p1 = rigdef->MStack + MSluff*(real( j ) / 50);
        h = p1.y();
        p2 = worker.mastCenter( h ) + CVector3d(rigdef->MChord /2, 0, 0);
        rd2 = CVector3d(p1-p2).x();

        if (fabs(rd2) < fabs(rd1) )
            rdPos = (j - 1) * 2;
        else
            rd1 = rd2;
    }
    while ( rd1 == rd2 && j < 45);

    // display mainsail data
    lbl_MS_TackX->setText( QString::number( int(round(rigdef->MStack.x()) ) ) );
    lbl_MS_TackY->setText( QString::number( int(rigdef->MStack.y()) ));

    lbl_MS_LuffL->setText( QString::number( int(round(MSluff.length()) ) ) );
    lbl_MS_Rake->setText( QString::number( int(round(MSluff.x()) ) ) );

    lbl_MS_LuffR->setText( QString::number( round(rd1) ) );
    lbl_MS_LuffRP->setText( QString::number( rdPos ) +" %" );
}


/** Checks the dimensions, and tells the user if some were adjusted.
 *  Slot connected to the Check button.
 *
 *  @return whether all the dimensions were within limits
 */
bool CFormRigDef::slotCheck()
{
    const RigAdjustments adjustments = check();
    if (adjustments.empty())
        return true;

    QMessageBox::information(this, "Sailcut", adjustmentMessage(dimensionNames(adjustments)));
    return false;
}


/** Enables the fields of the spreaders which are used.
 *
 *  @param number the number of spreaders
 */
void CFormRigDef::slotSpreaderNumber(int number)
{
    txt_SPH1->setEnabled(number >= 1);
    txt_SPW1->setEnabled(number >= 1);
    txt_SPH2->setEnabled(number >= 2);
    txt_SPW2->setEnabled(number >= 2);
    txt_SPH3->setEnabled(number >= 3);
    txt_SPW3->setEnabled(number >= 3);
}
