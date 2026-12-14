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
#include <QLineEdit>
#include <QtTest>

#include "formrigdef.h"
#include "formsaildef.h"

/** Returns the color of the text in a field of a dialog.
 */
static QColor textColor(const QDialog &dialog, const QString &field)
{
    return dialog.findChild<QLineEdit*>(field)->palette().color(QPalette::Text);
}

class tst_Forms : public QObject
{
    Q_OBJECT

private slots:
    void testRigDefTyping();
    void testRigDefUnchanged();
    void testSailDefAdjusted();
    void testSailDefFractions();
    void testSailDefUnchanged();
};

/** Checks that a dimension can be typed one digit at a time.
 */
void tst_Forms::testRigDefTyping()
{
    CRigDef def;
    CFormRigDef form(nullptr, &def);
    QLineEdit *field = form.findChild<QLineEdit*>("txt_foreI");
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
    QCOMPARE(form.findChild<QLineEdit*>("txt_BAD")->text(), QString("600"));

    QVERIFY(form.check());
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
    form.findChild<QLineEdit*>("txtTriangHoist")->setText("30000");
    form.findChild<QLineEdit*>("txtTwistAngle")->setText("-5");

    const SailAdjustments expected = { { FORETRIANGLE_HOIST, TOO_HIGH }, { TWIST_ANGLE, TOO_LOW } };
    QCOMPARE(form.check(), expected);
    QCOMPARE(def.foreI, 28000.0);
    QCOMPARE(def.twistDeg, 0.0);
    QCOMPARE(form.findChild<QLineEdit*>("txtTriangHoist")->text(), QString("28000"));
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
    form.findChild<QLineEdit*>("txtDihedral")->setText("168.5");
    form.findChild<QLineEdit*>("txtTwistAngle")->setText("18.5");
    form.findChild<QLineEdit*>("txtSheetAngle")->setText("2.5");
    form.findChild<QLineEdit*>("txtTopDepth")->setText("6.5");
    form.findChild<QLineEdit*>("txtMidDepth")->setText("8.5");
    form.findChild<QLineEdit*>("txtFootDepth")->setText("3.5");

    QCOMPARE(form.check(), SailAdjustments());
    QCOMPARE(def.dihedralDeg, 168.5);
    QCOMPARE(def.twistDeg, 18.5);
    QCOMPARE(def.sheetDeg, 2.5);
    QCOMPARE(def.mould.profile[2].getDepth(), 0.065);
    QCOMPARE(def.mould.profile[1].getDepth(), 0.085);
    QCOMPARE(def.mould.profile[0].getDepth(), 0.035);
    QCOMPARE(form.findChild<QLineEdit*>("txtMidDepth")->text(), QString("8.5"));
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

int main(int argc, char *argv[])
{
    // The tests do not need a display.
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    tst_Forms test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_forms.moc"
