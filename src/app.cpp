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

#include "app.h"

#include <QDir>
#include <QDebug>
#include <QDesktopServices>
#include <QFile>
#include <QLibraryInfo>
#include <QTranslator>
#include <QUrl>

#include "formboat.h"
#include "formhull.h"
#include "formpanelgroup.h"
#include "formrig.h"
#include "formsail.h"
#include "saildoc.h"

/**
 * Creates an new Sailcut application.
 *
 * @param argc
 * @param argv
 */
CSailApp::CSailApp(int &argc, char **argv) : QApplication(argc, argv)
{
    // create and install translators
    transApp = new QTranslator(this);
    transQt = new QTranslator(this);

    // the file containing the user's preferences
    prefsfile = QDir::home().filePath(".sailcutrc");
}

/**
 * Creates a new boat and shows it in a new window.
 */
void CSailApp::createBoat() const
{
    CFormMain *wnd = new CFormBoat;
    wnd->show();
}

/**
 * Creates a new hull and shows it in a new window.
 */
void CSailApp::createHull() const
{
    CFormMain *wnd = new CFormHull;
    wnd->show();
}

/**
 * Creates a new rig and shows it in a new window.
 */
void CSailApp::createRig() const
{
    CFormMain *wnd = new CFormRig;
    wnd->show();
}

/**
 * Creates a new sail and shows it in a new window.
 */
void CSailApp::createSail() const
{
    CFormMain *wnd = new CFormSail;
    wnd->show();
}

/**
 * Shows the Sailcut CAD Handbook.
 */
void CSailApp::showHandbook() const
{
    QDir appDir(applicationDirPath());

    const QString locale = prefs.language;
    QStringList locales(locale);
    if (locale != "en")
        locales.append("en");

    // look for local documentation or fall back to online documentation
    QUrl url("https://www.sailcut.org/handbook/en/");
    for (int i = 0; i < locales.size(); i++) {
        const QString handbook =
                appDir.absoluteFilePath(QString(SAILCUT_DOC_PATH) + QDir::separator()
                                        + locales.at(i) + QDir::separator() + "index.html");
        if (QFile::exists(handbook)) {
            url = QUrl::fromLocalFile(handbook);
            break;
        }
    }

    QDesktopServices::openUrl(url);
}

/**
 * Returns the preferred language.
 */
QString CSailApp::language() const
{
    return prefs.language;
}

/**
 * Sets the preferred language.
 */
void CSailApp::setLanguage(const QString &language)
{
    if (language != prefs.language) {
        prefs.language = language;
        loadTranslation(language);
        emit languageChanged();
    }
}

/**
 * Returns the preferred window size.
 */
QSize CSailApp::windowSize() const
{
    return QSize(prefs.mainWindowWidth, prefs.mainWindowHeight);
}

/**
 * Sets the preferred window size.
 */
void CSailApp::setWindowSize(const QSize &size)
{
    if (size != windowSize()) {
        prefs.mainWindowHeight = size.height();
        prefs.mainWindowWidth = size.width();
        emit windowSizeChanged();
    }
}

/**
 * Loads translation strings for a given language.
 */
void CSailApp::loadTranslation(const QString locale)
{
    QDir appDir(applicationDirPath());

    // translation file for Qt
    removeTranslator(transQt);
    if (transQt->load(QString("qt_") + locale,
                      QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        installTranslator(transQt);
    }

    // translation file for application strings
    removeTranslator(transApp);
    if (transApp->load(QString("sailcut_") + locale, appDir.absoluteFilePath(SAILCUT_DATA_PATH))) {
        installTranslator(transApp);
    }
}

/**
 * Opens the specified file in a new window, and reports any error to the user.
 *
 * @param filename the file to open
 * @return whether the file was opened
 */
bool CSailApp::open(const QString &filename)
{
    CFormMain *wnd;
    if (isDocument(filename, sailDocument)) {
        wnd = new CFormSail;
    } else if (isDocument(filename, hullDocument)) {
        wnd = new CFormHull;
    } else if (isDocument(filename, boatDocument)) {
        wnd = new CFormBoat;
    } else if (isDocument(filename, rigDocument)) {
        wnd = new CFormRig;
    } else if (isDocument(filename, panelsDocument)) {
        wnd = new CFormPanelGroup;
    } else {
        CFormMain::showLoadError(filename);
        return false;
    }

    if (!wnd->load(filename)) {
        wnd->deleteLater();
        return false;
    }

    wnd->show();
    return true;
}

QStringList CSailApp::recentDocuments() const
{
    QStringList documents;
    for (unsigned int i = 0; i < prefs.mruDocuments.size(); ++i)
        documents.push_back(prefs.mruDocuments[i]);
    return documents;
}

/**
 * Puts an entry at the top of the Most Recently Used files.
 *
 * @param filename The entry to be added
 */
void CSailApp::addRecentDocument(const QString &filename)
{
    std::vector<QString> &mru = prefs.mruDocuments;
    removeRecentDocument(filename);
    mru.insert(mru.begin(), filename);

    // limit the number of entries
    if (mru.size() > 9)
        mru.resize(9);

    emit recentDocumentsChanged();
}

/**
 * Removes an entry from the Most Recently Used files.
 *
 * @param filename The entry to be removed
 */
void CSailApp::removeRecentDocument(const QString &filename)
{
    std::vector<QString> &mru = prefs.mruDocuments;
    std::vector<QString>::iterator it = std::find(mru.begin(), mru.end(), filename);
    if (it != mru.end()) {
        mru.erase(it);
        emit recentDocumentsChanged();
    }
}

/**
 * Try to read the user's preferences
 */
void CSailApp::readPrefs()
{
    try {
        if (QFile(prefsfile).exists()) {
            CPrefs newPrefs = ::readPrefs(prefsfile);
            setLanguage(newPrefs.language);
            if (newPrefs.mruDocuments != prefs.mruDocuments) {
                prefs.mruDocuments = newPrefs.mruDocuments;
                emit recentDocumentsChanged();
            }
            setWindowSize(QSize(newPrefs.mainWindowWidth, newPrefs.mainWindowHeight));
        }
    } catch (read_error const &) {
        std::cout << "CSailApp::readPrefs : could not read preferences" << std::endl;
    }
}

/**
 * Try to write the user's preferences.
 */
void CSailApp::writePrefs()
{
    try {
        writeFile(prefsfile, toXml(prefs));
    } catch (write_error const &) {
        std::cout << "CSailApp::writePrefs : could not write preferences" << std::endl;
    }
}
