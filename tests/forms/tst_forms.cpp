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

#include <QApplication>
#include <QBuffer>
#include <QDomDocument>
#include <QLineEdit>
#include <QPageSize>
#include <QRadioButton>
#include <QSpinBox>
#include <QSvgGenerator>
#include <QtTest>

#include "adjustments.h"
#include "formhulldef.h"
#include "formrigdef.h"
#include "formsaildef.h"
#include "saildoc.h"
#include "sailprinter.h"

// The size of an A4 page in points.
static const QSize PAGE_SIZE = QPageSize::sizePoints(QPageSize::A4);

/** Prints the data sheet of a sail on an A4 page.
 *
 * @return an SVG document, as its texts can be read back
 */
static QDomDocument printDataSheet(const CSailDef &def)
{
    QBuffer buffer;
    QSvgGenerator generator;
    generator.setOutputDevice(&buffer);
    generator.setResolution(72);
    generator.setSize(PAGE_SIZE);
    CTextPainter painter(&generator);
    CSailDataPrinter(def).print(&painter, 0, 1, 10);
    painter.end();

    QDomDocument document;
    document.setContent(buffer.data());
    return document;
}

/** Returns the value which is printed after a title on the data sheet of a sail.
 */
static QString printedValue(const CSailDef &def, const QString &title)
{
    const QDomDocument document = printDataSheet(def);
    const QDomNodeList nodes = document.elementsByTagName("text");
    for (int i = 0; i + 1 < nodes.size(); i++)
        if (nodes.at(i).toElement().text().trimmed() == title)
            return nodes.at(i + 1).toElement().text().trimmed();
    return QString();
}

/** Returns a jib on a stay which is 5 m long.
 */
static CSailDef jibDefinition()
{
    CSailDef def;
    def.sailType = JIB;
    def.foreI = 4000;
    def.foreJ = 3000;
    def.tackY = 400;
    def.luffL = 4000;
    return def;
}

/** Returns the color of the text in a field of a dialog.
 */
static QColor textColor(const QDialog &dialog, const QString &field)
{
    return dialog.findChild<QLineEdit *>(field)->palette().color(QPalette::Text);
}

/** Returns a list which contains all the dimensions between two of them.
 */
template <typename Dimension>
static std::map<Dimension, Adjustment> allDimensions(Dimension first, Dimension last)
{
    std::map<Dimension, Adjustment> adjustments;
    for (int dimension = first; dimension <= last; dimension++)
        adjustments[Dimension(dimension)] = TOO_LOW;
    return adjustments;
}

class tst_Forms : public QObject
{
    Q_OBJECT

private slots:
    void testDimensionNames();
    void testHullDefAdjusted();
    void testHullDefDeckAngle();
    void testHullDefUnchanged();
    void testPrintJib();
    void testPrintRoundPositions();
    void testPrintWidth();
    void testRigDefAdjusted();
    void testRigDefSpreaders();
    void testRigDefTyping();
    void testRigDefUnchanged();
    void testSailDefAdjusted();
    void testSailDefFractions();
    void testSailDefJib();
    void testSailDefUnchanged();
    void testWarnOutOfLimits();
};

/** Checks that every dimension which has limits has its own name.
 */
void tst_Forms::testDimensionNames()
{
    const HullAdjustments hull = allDimensions(BOTTOM_LENGTH, DECK_AFT_HEIGHT);
    const RigAdjustments rig = allDimensions(RIG_FORETRIANGLE_HOIST, SPREADER_HEIGHT_3);
    const SailAdjustments sail = allDimensions(BOAT_LENGTH, LUFF_GORES);

    QStringList names = CFormHullDef::dimensionNames(hull).split(", ");
    QCOMPARE(names.removeDuplicates(), 0);
    QCOMPARE(names.size(), qsizetype(hull.size()));
    names = CFormRigDef::dimensionNames(rig).split(", ");
    QCOMPARE(names.removeDuplicates(), 0);
    QCOMPARE(names.size(), qsizetype(rig.size()));
    names = CFormSailDef::dimensionNames(sail).split(", ");
    QCOMPARE(names.removeDuplicates(), 0);
    QCOMPARE(names.size(), qsizetype(sail.size()));
}

/** Checks that the dimensions which are out of limits are adjusted and highlighted.
 */
void tst_Forms::testHullDefAdjusted()
{
    CHullDef def;
    CFormHullDef form(nullptr, &def);
    const QColor normal = textColor(form, "txt_BBW");
    form.findChild<QLineEdit *>("txt_BaftW")->setText("3000");
    form.findChild<QLineEdit *>("txt_DfwdHeight")->clear();

    const HullAdjustments expected = { { BOTTOM_AFT_WIDTH, TOO_HIGH },
                                       { DECK_FORWARD_HEIGHT, TOO_LOW } };
    QCOMPARE(form.check(), expected);
    QCOMPARE(form.findChild<QLineEdit *>("txt_BaftW")->text(), QString("2500"));
    QCOMPARE(form.findChild<QLineEdit *>("txt_DfwdHeight")->text(), QString("450"));
    QCOMPARE(textColor(form, "txt_BaftW"), QColor(Qt::red));
    QCOMPARE(textColor(form, "txt_DfwdHeight"), QColor(Qt::magenta));
    QCOMPARE(textColor(form, "txt_BBW"), normal);

    // The adjusted dimensions are accepted.
    QCOMPARE(form.check(), HullAdjustments());
    QCOMPARE(textColor(form, "txt_BaftW"), normal);
}

/** Checks that the side angle of the deck can be displayed and changed.
 */
void tst_Forms::testHullDefDeckAngle()
{
    CHullDef def;
    def.DSlopeA = 8;
    CFormHullDef form(nullptr, &def);
    QSpinBox *field = form.findChild<QSpinBox *>("spinBox_DSlopeA");
    QCOMPARE(field->value(), 8);

    field->setValue(15);
    form.check();
    QCOMPARE(def.DSlopeA, 15);
}

/** Checks that a hull is kept as is if the user does not change anything.
 */
void tst_Forms::testHullDefUnchanged()
{
    // Every dimension differs from its default value.
    CHullDef def;
    def.hullID = "My hull";
    def.DfwdHeight = 1100;
    def.DaftHeight = 950;
    def.DSlopeA = 8;
    def.StemA = 70;
    def.TransomA = 85;
    def.BLWL = 7500;
    def.BfwdHeight = 110;
    def.BaftHeight = 210;
    def.BSlopeA = 14;
    def.BBW = 2600;
    def.BBWPos = 35;
    def.BaftW = 2100;
    def.BDeadriseA = 15;
    def.BSweepA = 25;
    def.BfwdShape = 4;
    def.BaftShape = 5;
    def.NBPlank = 2;
    def.AutoPlank = false;
    def.TopPlankA = 80;
    def.LowPlankA = 35;
    const QByteArray expected = toXml(def);

    CFormHullDef form(nullptr, &def);
    QCOMPARE(form.check(), HullAdjustments());
    QCOMPARE(toXml(def), expected);
}

/** Checks that the data sheet of a jib has its position on the stay.
 */
void tst_Forms::testPrintJib()
{
    CSailDef def = jibDefinition();
    QCOMPARE(printedValue(def, "Tack position X"), QString("300"));
    QCOMPARE(printedValue(def, "Luff rake"), QString("2400"));
    QCOMPARE(printedValue(def, "Gaff round"), QString("0"));

    // The tack of a main sail is not on the stay.
    def.sailType = MAINSAIL;
    QCOMPARE(printedValue(def, "Tack position X"), QString("1972"));
    QCOMPARE(printedValue(def, "Luff rake"), QString("161"));
    QCOMPARE(printedValue(def, "Gaff round"), QString("150"));
}

/** Checks that the data sheet of a sail has the position of the round of each side.
 */
void tst_Forms::testPrintRoundPositions()
{
    CSailDef def;
    def.luffRP = 41;
    def.footRP = 42;
    def.leechRP = 43;
    def.gaffRP = 44;

    QCOMPARE(printedValue(def, "Luff round position"), QString("41"));
    QCOMPARE(printedValue(def, "Foot round position"), QString("42"));
    QCOMPARE(printedValue(def, "Leech round position"), QString("43"));
    QCOMPARE(printedValue(def, "Gaff round position"), QString("44"));
}

/** Checks that all the texts of the data sheet of a sail fit the width of the page.
 */
void tst_Forms::testPrintWidth()
{
    // Without fonts, characters are replaced by wide boxes which all have the same width.
    const QFontMetrics metrics{ QFont() };
    if (metrics.horizontalAdvance("i") == metrics.horizontalAdvance("W"))
        QSKIP("This platform has no fonts to measure texts.");

    const QDomDocument document = printDataSheet(CSailDef());
    const QDomNodeList nodes = document.elementsByTagName("text");
    QVERIFY(!nodes.isEmpty());
    for (int i = 0; i < nodes.size(); i++) {
        const QDomElement element = nodes.at(i).toElement();
        QFont font(element.attribute("font-family"));
        font.setPixelSize(element.attribute("font-size").toInt());
        const double right = element.attribute("x").toDouble()
                + QFontMetrics(font).horizontalAdvance(element.text());
        QVERIFY2(right <= PAGE_SIZE.width(),
                 qPrintable(QString("\"%1\" ends at %2").arg(element.text()).arg(right)));
    }
}

/** Checks that the dimensions which are out of limits are adjusted and highlighted.
 */
void tst_Forms::testRigDefAdjusted()
{
    CRigDef def;
    CFormRigDef form(nullptr, &def);
    const QColor normal = textColor(form, "txt_MH");
    form.findChild<QLineEdit *>("txt_foreJ")->clear();
    form.findChild<QLineEdit *>("txt_MC")->setText("900");

    const RigAdjustments expected = { { RIG_FORETRIANGLE_BASE, TOO_LOW },
                                      { MAST_CHORD, TOO_HIGH },
                                      { MAST_WIDTH, TOO_LOW } };
    QCOMPARE(form.check(), expected);
    QCOMPARE(form.findChild<QLineEdit *>("txt_foreJ")->text(), QString("650"));
    QCOMPARE(form.findChild<QLineEdit *>("txt_MC")->text(), QString("800"));
    QCOMPARE(textColor(form, "txt_foreJ"), QColor(Qt::magenta));
    QCOMPARE(textColor(form, "txt_MC"), QColor(Qt::red));
    QCOMPARE(textColor(form, "txt_MH"), normal);

    // The adjusted dimensions are accepted.
    QCOMPARE(form.check(), RigAdjustments());
    QCOMPARE(textColor(form, "txt_MC"), normal);
}

/** Checks that only the fields of the spreaders which are used can be edited.
 */
void tst_Forms::testRigDefSpreaders()
{
    CRigDef def;
    def.SPNB = 2;
    CFormRigDef form(nullptr, &def);
    QVERIFY(form.findChild<QLineEdit *>("txt_SPH2")->isEnabled());
    QVERIFY(form.findChild<QLineEdit *>("txt_SPW2")->isEnabled());
    QVERIFY(!form.findChild<QLineEdit *>("txt_SPH3")->isEnabled());
    QVERIFY(!form.findChild<QLineEdit *>("txt_SPW3")->isEnabled());

    QSpinBox *number = form.findChild<QSpinBox *>("spinBox_SPNB");
    number->setValue(0);
    QVERIFY(!form.findChild<QLineEdit *>("txt_SPH1")->isEnabled());
    number->setValue(3);
    QVERIFY(form.findChild<QLineEdit *>("txt_SPH1")->isEnabled());
    QVERIFY(form.findChild<QLineEdit *>("txt_SPH3")->isEnabled());
}

/** Checks that a dimension can be typed one digit at a time.
 */
void tst_Forms::testRigDefTyping()
{
    CRigDef def;
    CFormRigDef form(nullptr, &def);
    QLineEdit *field = form.findChild<QLineEdit *>("txt_foreI");
    field->selectAll();
    QTest::keyClicks(field, "5000");
    QCOMPARE(field->text(), QString("5000"));
}

/** Checks that a rig is kept as is if the user does not change anything.
 */
void tst_Forms::testRigDefUnchanged()
{
    CRigDef expected;
    expected.MRndPos = 60;
    expected.BAD = 600;
    expected.HAD = 6000;
    expected.SPNB = 1;
    expected.SPH[1] = 3500;
    CRigDef def = expected;
    CFormRigDef form(nullptr, &def);
    QCOMPARE(form.findChild<QLineEdit *>("txt_BAD")->text(), QString("600"));

    QCOMPARE(form.check(), RigAdjustments());
    QCOMPARE(def.MRndPos, expected.MRndPos);
    QCOMPARE(def.BAD, expected.BAD);
    QCOMPARE(def.HAD, expected.HAD);
    QCOMPARE(def.CSH, expected.CSH);
    QCOMPARE(def.SPNB, expected.SPNB);
    QCOMPARE(def.SPH[1], expected.SPH[1]);
}

/** Checks that the dimensions which are out of limits are adjusted and highlighted.
 */
void tst_Forms::testSailDefAdjusted()
{
    CSailDef def;
    CFormSailDef form(nullptr, &def);
    const QColor normal = textColor(form, "txtLuffLen");
    form.findChild<QLineEdit *>("txtTriangHoist")->setText("30000");
    form.findChild<QLineEdit *>("txtTwistAngle")->setText("-5");

    const SailAdjustments expected = { { FORETRIANGLE_HOIST, TOO_HIGH }, { TWIST_ANGLE, TOO_LOW } };
    QCOMPARE(form.check(), expected);
    QCOMPARE(def.foreI, 28000.0);
    QCOMPARE(def.twistDeg, 0.0);
    QCOMPARE(form.findChild<QLineEdit *>("txtTriangHoist")->text(), QString("28000"));
    QCOMPARE(textColor(form, "txtTriangHoist"), QColor(Qt::red));
    QCOMPARE(textColor(form, "txtTwistAngle"), QColor(Qt::magenta));
    QCOMPARE(textColor(form, "txtLuffLen"), normal);

    // The adjusted dimensions are accepted.
    QCOMPARE(form.check(), SailAdjustments());
    QCOMPARE(textColor(form, "txtTriangHoist"), normal);
}

/** Checks that the angles and depths do not need to be whole numbers.
 */
void tst_Forms::testSailDefFractions()
{
    CSailDef def;
    CFormSailDef form(nullptr, &def);
    form.findChild<QLineEdit *>("txtDihedral")->setText("168.5");
    form.findChild<QLineEdit *>("txtTwistAngle")->setText("18.5");
    form.findChild<QLineEdit *>("txtSheetAngle")->setText("2.5");
    form.findChild<QLineEdit *>("txtTopDepth")->setText("6.5");
    form.findChild<QLineEdit *>("txtMidDepth")->setText("8.5");
    form.findChild<QLineEdit *>("txtFootDepth")->setText("3.5");

    QCOMPARE(form.check(), SailAdjustments());
    QCOMPARE(def.dihedralDeg, 168.5);
    QCOMPARE(def.twistDeg, 18.5);
    QCOMPARE(def.sheetDeg, 2.5);
    QCOMPARE(def.mould.profile[2].getDepth(), 0.065);
    QCOMPARE(def.mould.profile[1].getDepth(), 0.085);
    QCOMPARE(def.mould.profile[0].getDepth(), 0.035);
    QCOMPARE(form.findChild<QLineEdit *>("txtMidDepth")->text(), QString("8.5"));
}

/** Checks that the position of a jib is calculated, without changing the one of other sails.
 */
void tst_Forms::testSailDefJib()
{
    CSailDef def = jibDefinition();
    CFormSailDef form(nullptr, &def);
    const QLineEdit *tackDistance = form.findChild<QLineEdit *>("txtTackDist");
    const QLineEdit *rake = form.findChild<QLineEdit *>("txtRake");
    const QLineEdit *gaffAngle = form.findChild<QLineEdit *>("txtGaffAngle");
    const QLineEdit *gaffRound = form.findChild<QLineEdit *>("txtGaffRound");
    for (const QLineEdit *field : { tackDistance, rake, gaffAngle, gaffRound })
        QVERIFY(!field->isEnabled());
    QCOMPARE(tackDistance->text(), QString("300"));
    QCOMPARE(rake->text(), QString("2400"));
    QCOMPARE(gaffAngle->text(), QString("43.1301"));
    QCOMPARE(gaffRound->text(), QString("0"));

    form.findChild<QRadioButton *>("radioMainSail")->click();
    for (const QLineEdit *field : { tackDistance, rake, gaffAngle, gaffRound })
        QVERIFY(field->isEnabled());
    QCOMPARE(tackDistance->text(), QString("1972"));
    QCOMPARE(rake->text(), QString("161"));
    QCOMPARE(gaffAngle->text(), QString("45"));
    QCOMPARE(gaffRound->text(), QString("150"));

    // Keep the other dimensions which were entered before selecting a jib.
    form.findChild<QLineEdit *>("txtRake")->setText("200");
    form.findChild<QLineEdit *>("txtTackHeight")->setText("200");
    form.findChild<QRadioButton *>("radioJib")->click();
    QCOMPARE(tackDistance->text(), QString("150"));
    QCOMPARE(rake->text(), QString("2400"));
    form.findChild<QRadioButton *>("radioMainSail")->click();
    QCOMPARE(rake->text(), QString("200"));
    QCOMPARE(tackDistance->text(), QString("1972"));
}

/** Checks that a sail is kept as is if the user does not change anything.
 */
void tst_Forms::testSailDefUnchanged()
{
    const CSailDef expected;
    CSailDef def = expected;
    CFormSailDef form(nullptr, &def);

    QCOMPARE(form.check(), SailAdjustments());
    QCOMPARE(def.luffL, expected.luffL);
    QCOMPARE(def.leechR, expected.leechR);
    QCOMPARE(def.twistDeg, expected.twistDeg);
    QCOMPARE(def.nbGores, expected.nbGores);
    QCOMPARE(def.sailID, expected.sailID);
}

/** Checks that a message is only displayed if some dimensions are out of limits.
 */
void tst_Forms::testWarnOutOfLimits()
{
    QString message;
    const auto closeMessage = [&message] {
        if (QMessageBox *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            message = box->text();
            box->accept();
        }
    };

    QTimer::singleShot(0, closeMessage);
    warnOutOfLimits(
            nullptr,
            CFormRigDef::dimensionNames({ { MAST_CHORD, TOO_HIGH }, { MAST_RAKE, TOO_LOW } }));
    QVERIFY(message.endsWith(": Mast chord, Mast rake."));

    message.clear();
    QTimer::singleShot(0, closeMessage);
    warnOutOfLimits(nullptr, CFormRigDef::dimensionNames({}));
    QCoreApplication::processEvents();
    QCOMPARE(message, QString());
}

int main(int argc, char *argv[])
{
    // The tests do not need a display.
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    tst_Forms test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_forms.moc"
