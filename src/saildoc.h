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

#ifndef SAILDOC_H
#define SAILDOC_H

#include <QDomDocument>
#include "fileio.h"
#include "sailcpp/panelgroup.h"
#include "sailcpp/boatdef.h"
#include "sailcpp/hulldef.h"
#include "sailcpp/rigdef.h"
#include "sailcpp/saildef.h"
#include "prefs.h"


class doc_element_error : public std::runtime_error
{
public:
    doc_element_error(const std::string &message) : std::runtime_error(message)
    {
        std::cout << what() << std::endl;
    }
};

/** @defgroup FileIo File input and output
*/

/** This class handles all input and output to Sailcut XML documents.
 *
 * @ingroup FileIo
 */
class CSailDoc : protected QDomDocument
{
public:
    CSailDoc();
    CSailDoc( const QString &filename );

    /** Creates an element of the given type. */
    QDomElement createElement(const QString &type)
    {
        return QDomDocument::createElement(type);
    };
    QDomElement createElement(const QString &type, const QString &name);
    QDomElement createElement(const QString &type, const QString &name, const QString& value);
    QDomElement findElement(const QDomNode &parent, const QString &type, const QString &name);

    // input
    void get
    (const QDomNode &parent, int &i, const QString &name );
    void get
    (const QDomNode &parent, unsigned int &i, const QString &name );
    void get
    (const QDomNode &parent, real &r, const QString &name );
    void get
    (const QDomNode &parent, std::string &s, const QString &name );
    void get
    (const QDomNode &parent, QString &s, const QString &name );
    void get
    (const QDomNode &parent, CPoint3d &p, const QString &name );
    void get
    (const QDomNode &parent, enumBoatElementType &t, const QString &name );
    void get
    (const QDomNode &parent, enumPanelGroupType &t, const QString &name );
    void get
    (const QDomNode &parent, enumSailCut &c, const QString &name );
    void get
    (const QDomNode &parent, enumSailType &t, const QString &name );
    void get
    (const QDomNode &parent, CHullDef &d, const QString &name );
    void get
    (const QDomNode &parent, CSailDef &d, const QString &name );
    void get
    (const QDomNode &parent, CSide &s, const QString &name );
    void get
    (const QDomNode &parent, CPanel &p, const QString &name );
    void get
    (const QDomNode &parent, CBoatDef &d, const QString &name );
    void get
    (const QDomNode &parent, CBoatElement &s, const QString &name );
    void get
    (const QDomNode &parent, CPanelGroup &g, const QString &name );
    void get
    (const QDomNode &parent, CProfile &p, const QString &name );
    void get
    (const QDomNode &parent, CSailMould &m, const QString &name );
    void get
    (const QDomNode &parent, CPrefs &p, const QString &name );
    void get
    (const QDomNode &parent, CRigDef &d, const QString &name );

    // output
    void put(QDomNode &parent, const int &i, const QString &name ="" );
    void put(QDomNode &parent, const unsigned int &i, const QString &name ="" );
    void put(QDomNode &parent, const real &r, const QString &name ="" );
    void put(QDomNode &parent, const std::string &s, const QString &name="" );
    void put(QDomNode &parent, const QString &s, const QString &name="" );
    void put(QDomNode &parent, const CPoint3d &p, const QString &name="" );
    void put(QDomNode &parent, const enumBoatElementType &t, const QString &name="");
    void put(QDomNode &parent, const enumPanelGroupType &t, const QString &name="" );
    void put(QDomNode &parent, const enumSailCut &c, const QString &name="" );
    void put(QDomNode &parent, const enumSailType &t, const QString &name="" );
    void put(QDomNode &parent, const CBoatDef &d, const QString &name="" );
    void put(QDomNode &parent, const CBoatElement &s, const QString &name="" );
    void put(QDomNode &parent, const CHullDef &d, const QString &name="" );
    void put(QDomNode &parent, const CSailDef &d, const QString &name="" );
    void put(QDomNode &parent, const CSide &s, const QString &name="" );
    void put(QDomNode &parent, const CPanel &p, const QString &name="" );
    void put(QDomNode &parent, const CPanelGroup &g, const QString &name="" );
    void put(QDomNode &parent, const CProfile &p, const QString &name="" );
    void put(QDomNode &parent, const CSailMould &m, const QString &name="" );
    void put(QDomNode &parent, const CPrefs &p, const QString &name="" );
    void put(QDomNode &parent, const CRigDef &d, const QString &name="" );

    using QDomDocument::toByteArray;

    /** the toplevel element */
    QDomElement top;

protected:
    /** Reads a vector of elements from an XML document.
     *
     * @param parent the parent node
     * @param v the vector
     * @param name the name of the vector
     */
    template<class myType>
    void get_vector
    (QDomNode &parent, std::vector<myType>& v, const QString &name="")
    {
        QDomElement e = findElement( parent, "vector", name);
        if ( e.isNull() )
            throw doc_element_error(QString("CSailDoc::get(vector, " + name + ") : did not find requested element").toStdString());

        unsigned int size =   e.attributes().namedItem("size").nodeValue().toInt();
        v.resize(size);

        for ( unsigned int i = 0; i < size; i++)
        {
            get
            (e, v[i], QString::number(i));
        }
    }

    /** Writes a vector of elements to an XML document.
     *
     * @param parent the parent node
     * @param v the vector
     * @param name the name of the vector
     */
    template<class myType>
    void put_vector(QDomNode &parent, const std::vector<myType>& v, const QString &name="")
    {
        QDomElement e = createElement("vector",name);
        e.setAttribute("size", (unsigned int)v.size());
        parent.appendChild(e);

        for (unsigned int i =0; i<v.size(); i++)
            put(e, v[i], QString::number(i));
    }
};

CBoatDef readBoatDef(const QString &filename);
CHullDef readHullDef(const QString &filename);
CPanelGroup readPanelGroup(const QString &filename);
CPrefs readPrefs(const QString &filename);
CRigDef readRigDef(const QString &filename);
CSailDef readSailDef(const QString &filename);

QByteArray toXml(const CBoatDef &def);
QByteArray toXml(const CHullDef &def);
QByteArray toXml(const CPanelGroup &panels);
QByteArray toXml(const CPrefs &prefs);
QByteArray toXml(const CRigDef &def);
QByteArray toXml(const CSailDef &def);

#endif
