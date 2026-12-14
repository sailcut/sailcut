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

#include <QFileDialog>
#include <QFileInfo>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>

#include "app.h"
#include "formmain.h"
#include "formsail.h"
#include "formhull.h"
#include "formrig.h"
#include "formpanelgroup.h"
#include "formboat.h"
#include "fileio.h"
#include "savedialog.h"

#include "sailcut.xpm"


/**
 * Constructs Sailcut CAD's main window.
 *
 * @param parent the parent widget
 */
CFormMain::CFormMain(QWidget *parent)
    : QMainWindow(parent)
{
    app = qobject_cast<CSailApp*>(qApp);
    setMinimumSize( QSize( 400, 400 ) );
    setWindowIcon( QPixmap( (const char **)sailcut_xpm ) );

    // create status bar
    statusbar = new QStatusBar(this);
    setStatusBar(statusbar);

    // create menu bar
    setupMenuBar();

    // set language
    connect(qApp, SIGNAL(languageChanged()),
            this, SLOT(languageChange()));
    languageChange();

    // set recent documents
    connect(qApp, SIGNAL(recentDocumentsChanged()),
            this, SLOT(recentDocumentsChanged()));
    recentDocumentsChanged();

    // resize to preferred size
    resize(app->windowSize().expandedTo(minimumSizeHint()));
}


void CFormMain::addFileMenu(QMenu *menu)
{
    menuFile->insertMenu(actionFileSep, menu);
}


void CFormMain::addViewAction(QAction *action)
{
    menuView->insertAction(menuLanguage->menuAction(), action);
}


/**
 * This event is received when the user closes the dialog.
 */
void CFormMain::closeEvent(QCloseEvent *e)
{
    app->setWindowSize(size());
    QMainWindow::closeEvent(e);
}


/**
 * Sets the strings of the subwidgets using the current
 * language.
 */
void CFormMain::languageChange()
{
    menuFile->setTitle( tr("&File") );

    menuFileNew->setTitle( tr("&New") );
    actionNewSail->setText( tr("sail") );
    actionNewHull->setText( tr("hull") );
    actionNewRig->setText( tr("rig") );
    actionNewBoat->setText( tr("boat") );
    actionOpen->setText( tr("&Open") );
    menuRecent->setTitle( tr("Open &recent") );
    actionSave->setText( tr("&Save") );
    actionSaveAs->setText( tr("Save &As") );

    actionQuit->setText( tr("&Quit") );

    // View menu
    menuView->setTitle( tr("&View") );
    menuLanguage->setTitle( tr("Language") );

    // Help menu
    menuHelp->setTitle( tr("&Help") );
    actionHandbook->setText( tr("Sailcut CAD &Handbook") );
    actionAboutQt->setText( tr("About &Qt") );
    actionAbout->setText( tr("About &Sailcut CAD") );
}


bool CFormMain::load(const QString &filename)
{
    try {
        read(filename);
    } catch (std::exception const&) {
        // Besides reading the file, calculating the panels can fail.
        showLoadError(filename);
        app->removeRecentDocument(filename);
        return false;
    }

    statusbar->showMessage(tr("loaded '%1'").arg(filename));
    app->addRecentDocument(filename);
    this->filename = filename;
    updateTitle();
    return true;
}


/**
 * Creates the "Open Recent" menu from the Most Recently Used files list.
 */
void CFormMain::recentDocumentsChanged()
{
    menuRecent->clear();
    foreach (const QString &document, app->recentDocuments())
        menuRecent->addAction(document, this, SLOT(slotOpenRecent()))->setData(document);
}


/**
 * Saves the document, and reports any error to the user.
 *
 * @param newfilename the file to write to
 */
void CFormMain::save(const QString &newfilename)
{
    try {
        write(newfilename);
    } catch (write_error const&) {
        QMessageBox::information(0, tr("error"), tr("There was an error writing to the selected file."));
        return;
    }

    filename = newfilename;
    updateTitle();
    statusbar->showMessage(tr("wrote '%1'").arg(filename));
    app->addRecentDocument(filename);
}


/**
 * Creates the menu bar
 */
void CFormMain::setupMenuBar()
{
    // File menu
    menuFile = menuBar()->addMenu("");
    menuFileNew = menuFile->addMenu("");
    actionNewSail = menuFileNew->addAction("", app, SLOT(createSail()));
    actionNewHull = menuFileNew->addAction("", app, SLOT(createHull()));
    actionNewRig = menuFileNew->addAction("", app, SLOT(createRig()));
    actionNewBoat = menuFileNew->addAction("", app, SLOT(createBoat()));
    actionOpen = menuFile->addAction("", this, SLOT( slotOpen() ) );
    menuRecent = menuFile->addMenu("");
    menuFile->addSeparator();
    actionSave = menuFile->addAction("", this, SLOT( slotSave() ) );
    actionSaveAs = menuFile->addAction("", this, SLOT( slotSaveAs() ) );
    actionFileSep = menuFile->addSeparator();
    actionQuit = menuFile->addAction( "", this, SLOT( close() ) );

    // View menu
    menuView = menuBar()->addMenu("");
    menuLanguage = menuView->addMenu("");

    // language text is not to be translated
    menuLanguage->addAction( "English", this, SLOT( slotLanguage() ) )->setData("en");
    menuLanguage->addAction( QString::fromUtf8("Français"), this, SLOT( slotLanguage() ) )->setData("fr");
    menuLanguage->addAction( "Nederlands", this, SLOT( slotLanguage() ) )->setData("nl");
    menuLanguage->addAction( "Deutsch", this, SLOT( slotLanguage() ) )->setData("de");
    menuLanguage->addAction( "Italiano", this, SLOT( slotLanguage() ) )->setData("it");
    menuLanguage->addAction( "Norsk", this, SLOT( slotLanguage() ) )->setData("no");
    menuLanguage->addAction( "Dansk", this, SLOT( slotLanguage() ) )->setData("dk");
    // menuLanguage->addAction( "Svenska", this, SLOT( slotLanguage() ) )->setData("sv");
    menuLanguage->addAction( QString::fromUtf8("Portugês"), this, SLOT( slotLanguage() ) )->setData("pt");
    // menuLanguage->addAction( QString::fromUtf8("Español"), this, SLOT( slotLanguage() ) )->setData("es");
    menuLanguage->addAction( "Russian", this, SLOT( slotLanguage() ) )->setData("ru");
    //menuLanguage->addAction( "Polish", this, SLOT( slotLanguage() ) )->setData("pl");

    // Help menu
    menuHelp = menuBar()->addMenu("");

    actionHandbook = menuHelp->addAction( "", app, SLOT( showHandbook() ) );
    actionAboutQt = menuHelp->addAction( "", this, SLOT( slotAboutQt() ) );
    actionAbout = menuHelp->addAction( "", this, SLOT( slotAbout() ) );

}


/**
 * Tells the user that a file could not be loaded.
 *
 * @param filename the name of the file
 */
void CFormMain::showLoadError(const QString &filename)
{
    QMessageBox::information(0, tr("error"), tr("error loading '%1'").arg(filename));
}


/**
 * Displays the "About Sailcut CAD" dialog box
 */
void CFormMain::slotAbout()
{
    QMessageBox::about( this, tr("About Sailcut CAD"),

                        "<h2>Sailcut CAD " SAILCUT_VERSION "</h2>"
                        "<p>Sailcut is a software for designing boat sails<br/>"
                        "Copyright (C) Robert Lainé & Jeremy Lainé"

                        "<p>For more information, visit the project's page at <a href=\"https://www.sailcut.org/\">https://www.sailcut.org/</a>.</p>"

                        "<table border=\"1\"><tr><td><small>"
                        "This program is free software; you can redistribute it and/or modify "
                        "it under the terms of the GNU General Public License as published by "
                        "the Free Software Foundation; version 2.<br/><br/>"

                        "This program is distributed in the hope that it will be useful, "
                        "but WITHOUT ANY WARRANTY; without even the implied warranty of "
                        "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the "
                        "GNU General Public License for more details.<br/><br/>"

                        "You should have received a copy of the GNU General Public License "
                        "along with this program; if not, write to the Free Software "
                        "Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA"
                        "</small></td></tr></table>"
                      );
}


/**
 * Displays the "About Qt" dialog box
 */
void CFormMain::slotAboutQt()
{
    QMessageBox::aboutQt( this );
}


/**
 * Switches the current language.
 */
void CFormMain::slotLanguage()
{
    QAction *a = qobject_cast<QAction *>(sender());
    if (a)
        app->setLanguage(a->data().toString());
}


/**
 * Displays a dialog box to open an XML sail definition.
 */
void CFormMain::slotOpen()
{
    const QString filter = openFilter({sailDocument, hullDocument, rigDocument, boatDocument, panelsDocument});
    QString newfile = QFileDialog::getOpenFileName(0, tr("Open"), "", filter);
    if ( !newfile.isNull() )
        app->open(newfile);
}


/**
 * Opens a recently used sail definition.
 */
void CFormMain::slotOpenRecent()
{
    QAction *a = qobject_cast<QAction *>(sender());
    if (a)
        app->open(a->data().toString());
}


/**
 * Saves the current sail definition to an XML file.
 */
void CFormMain::slotSave()
{
    if (filename.isEmpty()) {
        slotSaveAs();
        return;
    }

    save(filename);
}


/**
 * Opens a dialog to select the XML to which the sail definition should be saved.
 */
void CFormMain::slotSaveAs()
{
    const DocumentType type = documentType();
    const QString newfilename = getSaveFileName(0, filename, QObject::tr(type.description), type.extension);
    if (!newfilename.isNull())
        save(newfilename);
}


/**
 * Shows which document is open in the title of the window.
 */
void CFormMain::updateTitle()
{
    setWindowTitle(filename.isEmpty() ? tr(documentType().name) : QFileInfo(filename).fileName());
}
