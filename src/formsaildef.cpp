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

#include <map>

#include <QButtonGroup>
#include <QCoreApplication>
#include <QLabel>
#include <QMessageBox>
#include <QRadioButton>
#include <QLineEdit>

#include "formsaildef.h"
#include "sailcpp/sailworker.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

/** The constructor.
 *
 * @param parent the parent window
 * @param sailptr pointer to the CSailDef
 */
CFormSailDef::CFormSailDef( QWidget* parent, CSailDef * sailptr )
        : QDialog(parent)
{
    setupUi(this);
    setModal(true);

    // we store the pointer to the CSailDef so we can update it when
    // the user clicks OK
    saildef = sailptr;

    // Write all the sail data to the screen dimensions of sail.
    setSailCut( saildef->sailCut );
    setSailType( saildef->sailType );

    txtSailID->setText(QString::fromStdString(saildef->sailID));

    showDimensions( SailAdjustments() );

    // Create button group for sail type.
    QButtonGroup *bgrpSailType = new QButtonGroup( this );
    bgrpSailType->addButton( radioMainSail );
    bgrpSailType->addButton( radioJib );
    bgrpSailType->addButton( radioWing );

    // Create button group for sail cut.
    QButtonGroup *bgrpSailCut = new QButtonGroup( this );
    bgrpSailCut->addButton( radioCross );
    bgrpSailCut->addButton( radioTwist );
    bgrpSailCut->addButton( radioHorizontal );
    bgrpSailCut->addButton( radioVertical );
    bgrpSailCut->addButton( radioMitre );
    bgrpSailCut->addButton( radioMitre2 );
    bgrpSailCut->addButton( radioRadial );

    // Set signals and slots connections
    connect( btnOK, SIGNAL( clicked() ), this, SLOT( accept() ) );
    connect( btnCancel, SIGNAL( clicked() ), this, SLOT( reject() ) );
    connect( btnCompute, SIGNAL( pressed() ), this, SLOT( slotCompute() ) );
    connect( bgrpSailType, SIGNAL( buttonClicked(QAbstractButton *) ), this, SLOT( slotSailType() ) );
    connect( bgrpSailCut, SIGNAL( buttonClicked(QAbstractButton *) ), this, SLOT( slotSailCut() ) );

    // Activate "compute" to calculate sail area and diagonal and display them.
    compute();

    // resize
    resize(minimumSizeHint());
}


// member functions

/**
 *  Compute and Display ancillary data of the sail computation
 */
void CFormSailDef::compute()
{
    lblSailArea->clear();
    lblDiagonal->clear();

    try {
        CSailWorker worker(*saildef);
        lblSailArea->setText ( QString::number( worker.Area() ) );
        lblDiagonal->setText ( QString::number( worker.Diagonal() ) );
    } catch (std::exception const&) {
        // Leave the results empty, the user needs the dialog to correct the dimensions.
    }
}


/** The labels of the dimensions in the dialog, which are translated with it. */
static const std::map<SailDimension, const char*> dimensionLabels = {
    { BOAT_LENGTH, "Boat length LOA" },
    { FORETRIANGLE_BASE, "Fore triangle base  J" },
    { FORETRIANGLE_HOIST, "Fore triangle hoist  I" },
    { TACK_DISTANCE, "Distance tack to stem" },
    { TACK_HEIGHT, "Tack height" },
    { LUFF_RAKE, "Luff rake" },
    { LUFF_LENGTH, "Luff length" },
    { LUFF_ROUND, "Luff round" },
    { GAFF_LENGTH, "Gaff length" },
    { GAFF_ROUND, "Gaff round" },
    { LEECH_LENGTH, "Leech length" },
    { LEECH_ROUND, "Leech round" },
    { FOOT_LENGTH, "Foot length" },
    { FOOT_ROUND, "Foot round" },
    { CLOTH_WIDTH, "Cloth width" },
    { SEAM_WIDTH, "Seam width" },
    { LEECH_HEM_WIDTH, "Leech hem" },
    { FOOT_HEM_WIDTH, "Foot hem" },
    { OTHER_HEMS_WIDTH, "Other hems" },
    { DIHEDRAL_ANGLE, "Dihedral angle" },
    { TWIST_ANGLE, "Twist angle" },
    { SHEETING_ANGLE, "Sheeting angle" },
    { RADIAL_GORES, "Number of radial gores" },
    { RADIAL_SECTIONS, "Number of sections" },
    { LUFF_GORES, "Number of luff gores" },
};


/**
 *  Returns the translated names of some dimensions, separated by commas.
 */
QString CFormSailDef::dimensionNames(const SailAdjustments &adjustments)
{
    QStringList names;
    for (const auto &adjustment : adjustments)
        names << QCoreApplication::translate("CFormSailDefBase", dimensionLabels.at(adjustment.first)).simplified();
    return names.join(", ");
}


/**
 *  Returns the sail cut layout from the form.
 */
enumSailCut CFormSailDef::getSailCut()
{
    if ( radioHorizontal->isChecked() )
        return HORIZONTAL;
    else if ( radioMitre->isChecked() )
        return MITRE;
    else if ( radioMitre2->isChecked() )
        return MITRE2;
    else if ( radioRadial->isChecked() )
        return RADIAL;
    else if ( radioTwist->isChecked() )
        return TWIST;
    else if ( radioVertical->isChecked() )
        return VERTICAL;
    else
        /* default */
        return CROSS;
}


/**
 *  Returns the sail type from the form.
 */
enumSailType CFormSailDef::getSailType()
{
    if ( radioJib->isChecked() )
        return JIB;
    else if ( radioWing->isChecked() )
        return WING;
    else
        /* default */
        return MAINSAIL;
}


/**
 *  Enables or disables appropriate controls depending
 *  on the sail cut.
 */
void CFormSailDef::setSailCut( enumSailCut cut )
{
    switch ( cut )
    {
    case CROSS:
        radioCross->setChecked( true );
        break;
    case HORIZONTAL:
        radioHorizontal->setChecked( true );
        break;
    case RADIAL:
        radioRadial->setChecked( true );
        break;
    case TWIST:
        radioTwist->setChecked( true );
        break;
    case VERTICAL:
        radioVertical->setChecked( true );
        break;
    case MITRE:
        radioMitre->setChecked( true );
        break;
    case MITRE2:
        radioMitre2->setChecked( true );
        break;
    }
}


/**
 *  Enables or disables appropriate controls depending
 *  on the sail type.
 */
void CFormSailDef::setSailType( enumSailType type )
{
    switch ( type )
    {
    case MAINSAIL:
#ifdef DEBUG
        std::cout << "setSailType( MAINSAIL )" << std::endl;
#endif
        radioMainSail->setChecked( true );
        txtTackDist->setEnabled( true );
        txtTackHeight->setEnabled( true );
        txtRake->setEnabled( true );

        txtTriangBase->setEnabled( true );
        txtTriangHoist->setEnabled( true );

        txtGaffLen->setEnabled( true );
        txtGaffRound->setEnabled( true );
        txtGaffAngle->setEnabled( true );

        txtDihedral->setEnabled( false );
        radioCross->setEnabled( true );
        radioHorizontal->setEnabled( true );
        radioRadial->setEnabled( true );
        radioTwist->setEnabled( true );
        radioVertical->setEnabled( true );
        radioMitre->setEnabled( true );
        radioMitre2->setEnabled( true );
        break;

    case JIB:
#ifdef DEBUG
        std::cout << "setSailType( JIB )" << std::endl;
#endif
        radioJib->setChecked( true );
        txtTackDist->setEnabled( false );
        txtTackHeight->setEnabled( true );
        txtRake->setEnabled( false );

        txtTriangBase->setEnabled( true );
        txtTriangHoist->setEnabled( true );

        txtGaffLen->setEnabled( true );
        txtGaffRound->setEnabled( true );
        txtGaffAngle->setEnabled( true );

        txtDihedral->setEnabled( false );
        radioCross->setEnabled( true );
        radioHorizontal->setEnabled( true );
        radioRadial->setEnabled( true );
        radioTwist->setEnabled( true );
        radioVertical->setEnabled( true );
        radioMitre->setEnabled( true );
        radioMitre2->setEnabled( true );
        break;

    case WING:
#ifdef DEBUG
        std::cout << "setSailType( WING )" << std::endl;
#endif
        radioWing->setChecked( true );
        txtTackDist->setEnabled( true );
        txtTackHeight->setEnabled( true );
        txtRake->setEnabled( true );

        txtTriangBase->setEnabled( true );
        txtTriangHoist->setEnabled( true );

        txtGaffLen->setEnabled( false );
        txtGaffRound->setEnabled( false );
        txtGaffAngle->setEnabled( false );

        txtDihedral->setEnabled( true );
        radioHorizontal->setChecked( true );
        radioCross->setEnabled( false );
        //radioHorizontal->setEnabled( true );
        radioRadial->setEnabled( false );
        radioTwist->setEnabled( false );
        radioVertical->setEnabled( false );
        radioMitre->setEnabled( false );
        radioMitre2->setEnabled( false );
        break;

    }
}


/**
 *  Returns the message to display when some dimensions have been adjusted.
 */
static QString adjustmentMessage(const SailAdjustments &adjustments)
{
    return CFormSailDef::tr("These dimensions were out of limits and have been adjusted: %1.").arg(CFormSailDef::dimensionNames(adjustments));
}


/**
 *  Displays a dimension, in red if it was too high or purple if it was too low.
 */
static void showDimension(QLineEdit *field, real value, SailDimension dimension, const SailAdjustments &adjustments)
{
    QPalette palette;
    const auto adjustment = adjustments.find(dimension);
    if (adjustment != adjustments.end())
        palette.setColor(QPalette::Text, adjustment->second == TOO_LOW ? Qt::magenta : Qt::red);
    field->setPalette(palette);
    field->setText(QString::number(value));
}


// Qt overrides

/**
 *  Saves the parameters entered by the user in the CSailDef.
 *  Slot connected to OK button
 */
void CFormSailDef::accept()
{
    // Let the user review the adjusted dimensions before closing the dialog.
    const SailAdjustments adjustments = check();
    if (adjustments.empty())
        QDialog::accept();
    else
        QMessageBox::information(this, "Sailcut", adjustmentMessage(adjustments));
}


/**
 *  Reads the dimensions entered by the user, and adjusts the ones which
 *  are out of limits.
 *
 *  @return the dimensions which were out of limits
 */
SailAdjustments CFormSailDef::check()
{
    readDimensions();
    const SailAdjustments adjustments = adjustDimensions(*saildef);
    showDimensions(adjustments);
    return adjustments;
}


/**
 *  Stores the dimensions entered by the user in the CSailDef.
 */
void CFormSailDef::readDimensions()
{
    saildef->sailCut = getSailCut();
    saildef->sailType = getSailType();
    saildef->sailID = txtSailID->text().simplified().toStdString();

    saildef->LOA = txtLOA->text().toDouble();
    saildef->foreJ = txtTriangBase->text().toDouble();
    saildef->foreI = txtTriangHoist->text().toDouble();
    saildef->tackX = txtTackDist->text().toDouble();
    saildef->tackY = txtTackHeight->text().toDouble();
    saildef->rake = txtRake->text().toDouble();

    saildef->luffL = txtLuffLen->text().toDouble();
    saildef->luffR = txtLuffRound->text().toDouble();
    saildef->luffRP = txtLuffRoundPos->text().toInt();

    saildef->gaffDeg = txtGaffAngle->text().toDouble();
    saildef->gaffL = txtGaffLen->text().toDouble();
    saildef->gaffR = txtGaffRound->text().toDouble();

    saildef->leechL = txtLeechLen->text().toDouble();
    saildef->leechR = txtLeechRound->text().toDouble();
    saildef->leechRP = txtLeechRoundPos->text().toInt();

    saildef->footL = txtFootLen->text().toDouble();
    saildef->footR = txtFootRound->text().toDouble();

    saildef->clothW = txtClothWidth->text().toDouble();
    saildef->seamW = txtSeamWidth->text().toDouble();
    saildef->leechHemW = txtLeechHemWidth->text().toDouble();
    saildef->footHemW = txtFootHemWidth->text().toDouble();
    saildef->hemsW = txtHemsWidth->text().toDouble();

    saildef->mould.profile[2].setDepth(txtTopDepth->text().toDouble() / 100);
    saildef->mould.profile[1].setDepth(txtMidDepth->text().toDouble() / 100);
    saildef->mould.profile[0].setDepth(txtFootDepth->text().toDouble() / 100);

    saildef->dihedralDeg = txtDihedral->text().toDouble();
    saildef->twistDeg = txtTwistAngle->text().toDouble();
    saildef->sheetDeg = txtSheetAngle->text().toDouble();

    saildef->nbSections = txtSections->text().toUInt();
    saildef->nbGores = txtGores->text().toUInt();
    saildef->nbLuffGores = txtLuffGores->text().toUInt();
}


/**
 *  Displays the dimensions of the sail.
 *
 *  @param adjustments the dimensions to highlight
 */
void CFormSailDef::showDimensions(const SailAdjustments &adjustments)
{
    txtSailID->setText(QString::fromStdString(saildef->sailID));

    showDimension(txtLOA, saildef->LOA, BOAT_LENGTH, adjustments);
    showDimension(txtTriangBase, saildef->foreJ, FORETRIANGLE_BASE, adjustments);
    showDimension(txtTriangHoist, saildef->foreI, FORETRIANGLE_HOIST, adjustments);
    showDimension(txtTackDist, saildef->tackX, TACK_DISTANCE, adjustments);
    showDimension(txtTackHeight, saildef->tackY, TACK_HEIGHT, adjustments);
    showDimension(txtRake, saildef->rake, LUFF_RAKE, adjustments);

    showDimension(txtLuffLen, saildef->luffL, LUFF_LENGTH, adjustments);
    showDimension(txtLuffRound, saildef->luffR, LUFF_ROUND, adjustments);
    txtLuffRoundPos->setText(QString::number(saildef->luffRP));

    txtGaffAngle->setText(QString::number(saildef->gaffDeg));
    showDimension(txtGaffLen, saildef->gaffL, GAFF_LENGTH, adjustments);
    showDimension(txtGaffRound, saildef->gaffR, GAFF_ROUND, adjustments);

    showDimension(txtLeechLen, saildef->leechL, LEECH_LENGTH, adjustments);
    showDimension(txtLeechRound, saildef->leechR, LEECH_ROUND, adjustments);
    txtLeechRoundPos->setText(QString::number(saildef->leechRP));

    showDimension(txtFootLen, saildef->footL, FOOT_LENGTH, adjustments);
    showDimension(txtFootRound, saildef->footR, FOOT_ROUND, adjustments);

    showDimension(txtClothWidth, saildef->clothW, CLOTH_WIDTH, adjustments);
    showDimension(txtSeamWidth, saildef->seamW, SEAM_WIDTH, adjustments);
    showDimension(txtLeechHemWidth, saildef->leechHemW, LEECH_HEM_WIDTH, adjustments);
    showDimension(txtFootHemWidth, saildef->footHemW, FOOT_HEM_WIDTH, adjustments);
    showDimension(txtHemsWidth, saildef->hemsW, OTHER_HEMS_WIDTH, adjustments);

    txtTopDepth->setText(QString::number(saildef->mould.profile[2].getDepth() * 100));
    txtMidDepth->setText(QString::number(saildef->mould.profile[1].getDepth() * 100));
    txtFootDepth->setText(QString::number(saildef->mould.profile[0].getDepth() * 100));

    showDimension(txtDihedral, saildef->dihedralDeg, DIHEDRAL_ANGLE, adjustments);
    showDimension(txtTwistAngle, saildef->twistDeg, TWIST_ANGLE, adjustments);
    showDimension(txtSheetAngle, saildef->sheetDeg, SHEETING_ANGLE, adjustments);

    showDimension(txtSections, saildef->nbSections, RADIAL_SECTIONS, adjustments);
    showDimension(txtGores, saildef->nbGores, RADIAL_GORES, adjustments);
    showDimension(txtLuffGores, saildef->nbLuffGores, LUFF_GORES, adjustments);
}


/**
 *  Tells the user that a sail cannot be laid out.
 *
 *  @param parent the parent widget
 */
void CFormSailDef::showLayoutError(QWidget *parent)
{
    QMessageBox::information(parent, tr("error"), tr("The panels of this sail cannot be calculated. Check its dimensions and cloth width, or try another cut."));
}


/**
 *  Enable/disable appropriate controls when the user
 *  changes the sail cut.
 **/
void CFormSailDef::slotSailCut()
{
    setSailCut( getSailCut() );
}


/**
 *  Saves the parameters entered by the user in the CSailDef.
 *  compute and display ancillary sail data
 *
 *  slot connected to Compute button
 */
void CFormSailDef::slotCompute()
{
    try {
        showMeasurements();
    } catch (std::exception const&) {
        showLayoutError(this);
    }
}


/**
 *  Checks the dimensions, then displays the measurements of the sail.
 *
 *  @throws an exception if they cannot be calculated.
 */
void CFormSailDef::showMeasurements()
{
    real h=0, w=0, w1=0;
    QString txta, txtb, txtc, warning;

    const SailAdjustments adjustments = check();
    if (!adjustments.empty())
        warning = adjustmentMessage(adjustments) + "\n\n";

    // calculate sail area and diagonal
    compute();

    CSailWorker worker(*saildef);

    txta = tr("Sail corners coordinates");
    txta = txta+"\n  "+tr("tack")+" \t x = "+QString::number(int(worker.tack.x())) +"\n\t y = "+QString::number(int(worker.tack.y())) +" mm";
    txta = txta+"\n  "+tr("clew")+" \t x = "+QString::number(int(worker.clew.x())) +"\n\t y = "+QString::number(int(worker.clew.y())) +" mm";
    txta = txta+"\n  "+tr("head")+" \t x = "+QString::number(int(worker.head.x())) +"\n\t y = "+QString::number(int(worker.head.y())) +" mm";
    txta = txta+"\n  "+tr("peak")+" \t x = "+QString::number(int(worker.peak.x())) +"\n\t y = "+QString::number(int(worker.peak.y())) +" mm";

    w = worker.SailLP();
    txtb = "\nLP = " +QString::number(int(w)) +" mm ";

    txtc = "\n" + tr("Sail width measurements ");
    h=0.875;
    w = worker.IRCwidth(h);
    w1 = worker.SailWidth(h);
    // printf ("h=%f IRC width=%f IOR width=%f \n", h, w, w1);
    txtc = txtc +"\n  h= " +QString::number(h)+"\t IRC w= " +QString::number(int(w)) +" mm \t IOR w= " +QString::number(int(w1)) +" mm";

    h=0.75;
    w = worker.IRCwidth(h);
    w1 = worker.SailWidth(h);
    // printf ("h=%f IRC width=%f IOR width=%f \n", h, w, w1);
    txtc = txtc+ "\n  h= " +QString::number(h)+"\t IRC w= " +QString::number(int(w)) +" mm \t IOR w= " +QString::number(int(w1)) +" mm";

    h=0.5;
    w = worker.IRCwidth(h);
    w1 = worker.SailWidth(h);
    txtc = txtc  + "\n  h= "+QString::number(h)+"\t IRC w= "+QString::number(int(w)) +" mm \t IOR w= " +QString::number(int(w1)) +" mm";

    h=0.25;
    w = worker.IRCwidth(h);
    w1 = worker.SailWidth(h);
    txtc = txtc  + "\n  h= "+QString::number(h)+"\t IRC w= "+QString::number(int(w)) +" mm \t IOR w= " +QString::number(int(w1)) +" mm";

    // Display ancillary data in a message box.
    QMessageBox::information(this, "Sailcut", warning + txta + "\n" + txtb + "\n" + txtc);
}


/**
 *  Enable/disable appropriate controls when the user
 *  changes the sail type.
 **/
void CFormSailDef::slotSailType()
{
    setSailType( getSailType() );
}
