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

#include "formprint.h"
#include "formsail.h"
#include "formsaildef.h"
#include "formmould.h"

#include "fileio.h"
#include "sailexport.h"
#include "sailprinter.h"
#include "sailcpp/sailworker.h"
#include "sailwriter-3mf.h"
#include "sailwriter-carlson.h"
#include "sailwriter-dxf.h"
#include "sailwriter-hand.h"
#include "sailwriter-svg.h"
#include "sailwriter-txt.h"
#include "savedialog.h"

#include <QLayout>
#include <QMenu>
#include <QMessageBox>
#include <QTabWidget>
#include <QPrintDialog>
#include <QPrinter>

static const ExportFormat carlson = { QT_TRANSLATE_NOOP("QObject", "Carlson plotter files"), ".sp4", toCarlson };
static const ExportFormat dxf2d = { QT_TRANSLATE_NOOP("QObject", "DXF files"), ".dxf", toDxf2d };
static const ExportFormat dxf3d = { QT_TRANSLATE_NOOP("QObject", "DXF files"), ".dxf", toDxf3d };
static const ExportFormat hand = { QT_TRANSLATE_NOOP("QObject", "Text files"), ".txt", toHand };
static const ExportFormat svg = { QT_TRANSLATE_NOOP("QObject", "SVG files"), ".svg", toSvg };
static const ExportFormat threeMf = { QT_TRANSLATE_NOOP("QObject", "3MF files"), ".3mf", to3mf };
static const ExportFormat txt = { QT_TRANSLATE_NOOP("QObject", "Text files"), ".txt", toTxt };
static const ExportFormat xml = { panelsDocument.description, panelsDocument.extension, toXml };


/**
 * Constructs a window to display a sail.
 *
 * @param parent the parent widget
 */
CFormSail::CFormSail(QWidget *parent)
    : CFormMain(parent)
{
    // create menu bar
    setupMenuBar();

    // create main widget
    setupMainWidget();

    // set language
    connect(qApp, SIGNAL(languageChanged()),
            this, SLOT(languageChange()));
    languageChange();

    // set initial definition
    setDef(def);
}


/**
 * Sets the strings of the subwidgets using the current
 * language.
 */
void CFormSail::languageChange()
{
    setWindowTitle( tr("sail") );

    // print submenu
    menuPrint->setTitle( tr("&Print") );
    actionPrintData->setText( tr("data") );
    actionPrintDwg->setText( tr("drawing") );
    actionPrintDev->setText( tr("development") );

    // export 3d submenu
    menuExport3d->setTitle( tr("E&xport 3D sail") );
    actionExport3d3MF->setText( tr("to &3MF") );
    actionExport3dDXF->setText( tr("to &DXF") );
    actionExport3dDXFSplit->setText( tr("to DXF (split)") );
    actionExport3dSVG->setText( tr("to &SVG") );
    actionExport3dTXT->setText( tr("to &TXT sail") );
    actionExport3dXML->setText( tr("to &XML sail") );

    // export flat submenu
    menuExportFlat->setTitle( tr("Export &development") );
    actionExportFlatCarlson->setText( tr("to &Carlson plotter") );
    actionExportFlatDXF->setText( tr("to &DXF") );
    actionExportFlatDXFSplit->setText( tr("to DXF (split)") );
    actionExportFlatHand->setText( tr("to &Hand-plotting format") );
    actionExportFlatSVG->setText( tr("to &SVG") );
    actionExportFlatTXT->setText( tr("to &TXT sail") );
    actionExportFlatXML->setText( tr("to &XML sail") );

    // view menu
    actionViewDef->setText( tr("&Dimensions") );
    actionViewMould->setText( tr("&Mould") );
    actionViewPatch->setText( tr("&Patches") );

    // tabs
    tabs->setTabText(tabs->panel.size()-1, tr("development"));
}


/**
 * Reads a sail from a file, and warns the user if its dimensions are out of limits.
 *
 * @param filename
 */
void CFormSail::read(const QString &filename)
{
    setDef(readSailDef(filename));

    // Only warn, as adjusting the dimensions would change the user's sail.
    CSailDef adjusted = def;
    const SailAdjustments adjustments = adjustDimensions(adjusted);
    if (!adjustments.empty())
        QMessageBox::information(this, "Sailcut", tr("Some dimensions of this sail are out of limits. If you edit it, these will be adjusted: %1.").arg(CFormSailDef::dimensionNames(adjustments)));
}


void CFormSail::write(const QString &filename)
{
    writeFile(filename, toXml(def));
}


/**
 * Replaces the current sail definition, and reports any error to the user.
 *
 * @param newdef
 * @return false if the sail cannot be laid out, the current one is then kept
 */
bool CFormSail::changeDef(const CSailDef &newdef)
{
    try {
        setDef(newdef);
    } catch (std::exception const&) {
        CFormSailDef::showLayoutError(this);
        return false;
    }
    return true;
}


/**
 * Displays a dialog to choose a file, then exports a sail to it.
 *
 * @param group the sail to export
 * @param format the file format
 * @param mode whether to write a single file or one file per panel
 */
void CFormSail::exportDialog(const CPanelGroup &group, const ExportFormat &format, ExportMode mode)
{
    const QString filename = getSaveFileName(this, QString(), QObject::tr(format.description), format.extension);
    if (filename.isNull())
        return;

    try {
        if (mode == SINGLE_FILE)
            exportSail(group, filename, format);
        else if (confirmOverwrite(this, panelFileNames(group, filename, format)))
            exportPanels(group, filename, format);
    } catch (write_error const&) {
        QMessageBox::information(this, tr("error"), tr("There was an error writing to the selected file."));
    }
}


/**
 * Replaces the current sail definition.
 *
 * @param newdef
 * @throws an exception if the sail cannot be laid out, the current one is then kept.
 */
void CFormSail::setDef(const CSailDef& newdef)
{
    CPanelGroup newflatsail, newdispsail;
    const CPanelGroup newsail = CSailWorker(newdef).makeSail(newflatsail, newdispsail);

    def = newdef;
    sail = newsail;
    flatsail = newflatsail;
    dispsail = newdispsail;
    tabs->setObject(sail);
    tabs->panel[tabs->panel.size()-1]->setObject(dispsail);
}


/**
 * Creates the menu bar
 */
void CFormSail::setupMenuBar()
{
    // File sub menus //
    // print submenu
    menuPrint = new QMenu(this);
    actionPrintData = menuPrint->addAction("", this, SLOT( slotPrintData() ));
    actionPrintDwg = menuPrint->addAction("", this, SLOT( slotPrintDwg() ));
    actionPrintDev = menuPrint->addAction("", this, SLOT( slotPrintDev() ));
    addFileMenu(menuPrint);

    // export 3d submenu
    menuExport3d = new QMenu(this);
    actionExport3d3MF = menuExport3d->addAction("", this, SLOT( slotExport3MF() ) );
    actionExport3dDXF = menuExport3d->addAction("", this, SLOT( slotExportDXF() ) );
    actionExport3dDXFSplit = menuExport3d->addAction("", this, SLOT( slotExportDXFSplit() ) );
    actionExport3dSVG = menuExport3d->addAction("", this, SLOT( slotExportSVG() ) );
    actionExport3dTXT = menuExport3d->addAction("", this, SLOT( slotExportTXT() ) );
    actionExport3dXML = menuExport3d->addAction("", this, SLOT( slotExportXML() ) );
    addFileMenu(menuExport3d);

    // export flat submenu
    menuExportFlat = new QMenu(this); //menuFile->addMenu("");
    actionExportFlatCarlson = menuExportFlat->addAction("", this, SLOT( slotExportFlatCarlson() ) );
    actionExportFlatDXF = menuExportFlat->addAction("", this, SLOT( slotExportFlatDXF() ) );
    actionExportFlatDXFSplit = menuExportFlat->addAction("", this, SLOT( slotExportFlatDXFSplit() ) );
    actionExportFlatHand = menuExportFlat->addAction("", this, SLOT( slotExportFlatHand() ) );
    actionExportFlatSVG = menuExportFlat->addAction("", this, SLOT( slotExportFlatSVG() ) );
    actionExportFlatTXT = menuExportFlat->addAction("", this, SLOT( slotExportFlatTXT() ) );
    actionExportFlatXML = menuExportFlat->addAction("", this, SLOT( slotExportFlatXML() ) );
    addFileMenu(menuExportFlat);

    // View actions

    actionViewDef = new QAction(this);
    connect( actionViewDef, SIGNAL( triggered() ), this, SLOT( slotDef() ) );
    addViewAction(actionViewDef);

    actionViewMould = new QAction(this);
    connect( actionViewMould, SIGNAL( triggered() ), this, SLOT ( slotMould() ) );
    addViewAction(actionViewMould);

    // TODO : enable the following action when the patch viewer is ready
    actionViewPatch = new QAction(this);
    actionViewPatch->setEnabled(false);
    addViewAction(actionViewPatch);
}


/**
 * Creates the main widget
 */
void CFormSail::setupMainWidget()
{
    tabs = new CSailViewerTabs(this);
    tabs->addViewer(new CSailViewerPanel(NULL, WIREFRAME, false));
    setCentralWidget(tabs);
}


/**
 * Displays the sail CFormSailDef sail definition dialog.
 */
void CFormSail::slotDef()
{
    // we pass the CFormSailDef a pointer to a copy of the sail definition so
    // that it can update it if necessary
    CSailDef defcopy = def;

    // Show the dialog again if the sail cannot be laid out, so that the user can correct it.
    while (CFormSailDef(this, &defcopy).exec())
    {
        if (changeDef(defcopy))
            break;
    }
}


/**
 * Exports the 3D sail to a 3MF file.
 */
void CFormSail::slotExport3MF()
{
    exportDialog(sail, threeMf, SINGLE_FILE);
}


/**
 * Export the 3D sail to a DXF file.
 */
void CFormSail::slotExportDXF()
{
    exportDialog(sail, dxf3d, SINGLE_FILE);
}


/**
 * Export the 3D sail to several DXF files (one per panel).
 */
void CFormSail::slotExportDXFSplit()
{
    exportDialog(sail, dxf3d, ONE_FILE_PER_PANEL);
}


/**
 * Exports the 3D sail to an SVG file.
 */
void CFormSail::slotExportSVG()
{
    exportDialog(sail, svg, SINGLE_FILE);
}


/**
 * Exports the 3D sail to a TXT file.
 */
void CFormSail::slotExportTXT()
{
    exportDialog(sail, txt, SINGLE_FILE);
}


/**
 * Exports the 3D sail to an XML file.
 */
void CFormSail::slotExportXML()
{
    exportDialog(sail, xml, SINGLE_FILE);
}


/**
 * Exports the flat sail to a Carlson plotter file
 */
void CFormSail::slotExportFlatCarlson()
{
    exportDialog(flatsail, carlson, SINGLE_FILE);
}


/**
 * Exports the flat sail with panels staggered as displayed to a DXF file
  */
void CFormSail::slotExportFlatDXF()
{
    exportDialog(dispsail, dxf2d, SINGLE_FILE);
}


/**
 * Export the flat sail to several DXF files (one per panel).
 */
void CFormSail::slotExportFlatDXFSplit()
{
    exportDialog(flatsail, dxf2d, ONE_FILE_PER_PANEL);
}


/**
 * Exports the flat sail to a "hand" sail file.
 */
void CFormSail::slotExportFlatHand()
{
    exportDialog(flatsail, hand, SINGLE_FILE);
}


/**
 * Exports the flat sail to an SVG file.
 */
void CFormSail::slotExportFlatSVG()
{
    exportDialog(dispsail, svg, SINGLE_FILE);
}


/**
 * Exports the flat sail to a TXT sail file.
 */
void CFormSail::slotExportFlatTXT()
{
    exportDialog(flatsail, txt, SINGLE_FILE);
}


/**
 * Exports the flat sail to an XML sail file
 */
void CFormSail::slotExportFlatXML()
{
    exportDialog(flatsail, xml, SINGLE_FILE);
}


/**
 * Displays the CFormMould sail mould definition dialog.
 */
void CFormSail::slotMould()
{
    // we pass the CFormMould a pointer to a copy of the sail mould so
    // that it can update it if necessary
    CSailDef defcopy = def;

    // Show the dialog again if the sail cannot be laid out, so that the user can correct it.
    while (CFormMould(this, &defcopy.mould).exec())
    {
        if (changeDef(defcopy))
            break;
    }
}


/**
 * Print the current sail data.
 */
void CFormSail::slotPrintData()
{
    CSailDataPrinter prt(def);
    CFormPrint(&prt, QPageLayout::Portrait).exec();
}


/**
 * Print the current developed sail drawings one panel per page
 * with coordinates of key points for handplotting.
 */
void CFormSail::slotPrintDev()
{
    CSailDevelPrinter prt(flatsail);
    CFormPrint(&prt, QPageLayout::Landscape).exec();
}


/**
 * Print the current sail drawing.
 */
void CFormSail::slotPrintDwg()
{
    CSailDrawingPrinter prt(sail);
    CFormPrint(&prt, QPageLayout::Portrait).exec();
}


