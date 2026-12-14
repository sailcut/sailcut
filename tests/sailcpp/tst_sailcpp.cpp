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
#include <cstdlib>
#include <ctime>

#include <QDir>
#include <QObject>
#include <QtTest>

#include "geocpp/geocpp.h"
#include "sailcpp/panel.h"
#include "sailcpp/sailcalc.h"
#include "sailcpp/sailworker.h"
#include "sailwriter-xml.h"

Q_DECLARE_METATYPE(CSailDef)

/** Returns whether all the points of a panel have valid coordinates.
 */
static bool isFinite(const CPanel &panel)
{
    const CSide* sides[] = {
        &panel.left, &panel.right, &panel.top, &panel.bottom,
        &panel.cutLeft, &panel.cutRight, &panel.cutTop, &panel.cutBottom,
    };
    for (const CSide *side : sides)
        for (const CPoint3d &p : *side)
            if (!std::isfinite(p.x()) || !std::isfinite(p.y()) || !std::isfinite(p.z()))
                return false;
    return true;
}

/** Returns the area of a 3D panel once projected on the XY plane.
 */
static real projectedArea(const CPanel &panel)
{
    std::vector<CPoint3d> outline;
    outline.insert(outline.end(), panel.bottom.begin(), panel.bottom.end());
    outline.insert(outline.end(), panel.right.begin(), panel.right.end());
    outline.insert(outline.end(), panel.top.rbegin(), panel.top.rend());
    outline.insert(outline.end(), panel.left.rbegin(), panel.left.rend());

    real area = 0;
    for (size_t i = 1; i + 1 < outline.size(); i++)
        area += CVector3d::crossProduct(outline[i] - outline[0], outline[i+1] - outline[0]).z() / 2;
    return area;
}

static real projectedArea(const CPanelGroup &sail)
{
    real area = 0;
    for (const CPanel &panel : sail)
        area += projectedArea(panel);
    return area;
}

class tst_SailCpp : public QObject
{
    Q_OBJECT

private slots:
    void testMakeSail_data();
    void testMakeSail();
    void testRotateNormalized();
    void testSide();
    void testTriangle();
    void testTriangle3d();
};

/** Lays out the default sail and all the sample sails using every cut.
 */
void tst_SailCpp::testMakeSail_data()
{
    const struct {
        const char *name;
        enumSailCut cut;
    } cuts[] = {
        { "cross", CROSS },
        { "twist", TWIST },
        { "horizontal", HORIZONTAL },
        { "vertical", VERTICAL },
        { "radial", RADIAL },
        { "mitre", MITRE },
        { "mitre2", MITRE2 },
    };

    QTest::addColumn<CSailDef>("def");

    QList<QPair<QString, CSailDef>> defs;
    defs.append(qMakePair(QString("default"), CSailDef()));

    const QDir dir(QFINDTESTDATA("../../test-cases"));
    const QFileInfoList files = dir.entryInfoList(QStringList("*.saildef"), QDir::Files, QDir::Name);
    QVERIFY(!files.isEmpty());
    for (const QFileInfo &file : files)
        defs.append(qMakePair(file.completeBaseName(), CSailDefXmlWriter().read(file.filePath())));

    for (const auto &item : defs) {
        CSailDef def = item.second;
        for (const auto &cut : cuts) {
            def.sailCut = cut.cut;
            QTest::newRow(qPrintable(item.first + " " + cut.name)) << def;
        }
        def.sailType = WING;
        QTest::newRow(qPrintable(item.first + " wing")) << def;
    }

    // Sail from issue #8, the layout depended on rounding errors.
    CSailDef def;
    def.sailType = JIB;
    def.sailCut = RADIAL;
    def.LOA = 11430;
    def.foreI = 16130;
    def.foreJ = 4589;
    def.tackX = 4606;
    def.tackY = 725;
    def.rake = 322;
    def.luffL = 15969;
    def.luffR = 1000;
    def.footL = 8000;
    def.footR = 500;
    def.leechL = 15847;
    def.leechR = 1000;
    def.leechRP = 70;
    def.gaffL = 5;
    def.gaffR = 0;
    def.gaffDeg = 90;
    def.nbSections = 4;
    def.nbGores = 12;
    def.nbLuffGores = 6;
    def.sheetDeg = 5;
    def.mould.profile[2].setDepth(0.02);
    def.mould.profile[1].setDepth(0.21);
    def.mould.profile[0].setDepth(0.11);
    QTest::newRow("issue 8") << def;

    // The angle at the tack is obtuse, so the luff extends past the last foot panel.
    def = CSailDef();
    def.sailCut = MITRE;
    def.rake = 1000;
    def.luffL = 5312.5;
    def.luffR = 20;
    def.footL = 4879;
    def.footR = 80;
    def.leechL = 9042;
    def.leechR = 80;
    def.gaffL = 1400;
    def.gaffR = 10;
    def.gaffDeg = 29;
    QTest::newRow("mitre obtuse tack 1") << def;

    def.luffL = 6812.5;
    def.luffR = 100;
    def.footL = 5289;
    def.footR = 20;
    def.leechL = 10357.2;
    def.leechR = -100;
    def.gaffL = 1500;
    def.gaffR = 0;
    def.gaffDeg = 41;
    QTest::newRow("mitre obtuse tack 2") << def;
}

void tst_SailCpp::testMakeSail()
{
    QFETCH(CSailDef, def);

    CPanelGroup sail, flat, disp;
    QString error;
    try {
        sail = CSailWorker(def).makeSail(flat, disp);
    } catch (const std::exception &e) {
        error = e.what();
    }

    QEXPECT_FAIL("testBugMitre2-800 vertical", "Layout fails", Abort);
    QVERIFY2(error.isEmpty(), qPrintable(error));

    QVERIFY(sail.size() > 0);
    QCOMPARE(flat.size(), sail.size());
    QCOMPARE(disp.size(), sail.size());
    for (size_t i = 0; i < sail.size(); i++) {
        QVERIFY2(isFinite(sail[i]), qPrintable(QString("3D panel %1").arg(i)));
        QVERIFY2(isFinite(flat[i]), qPrintable(QString("flat panel %1").arg(i)));
        QVERIFY2(isFinite(disp[i]), qPrintable(QString("display panel %1").arg(i)));
    }

    // Whatever the cut, the panels must cover the whole sail without overlapping.
    if (def.sailType != WING) {
        CSailDef reference = def;
        reference.sailCut = HORIZONTAL;
        const real expected = projectedArea(CSailWorker(reference).makeSail(flat, disp));
        const real actual = projectedArea(sail);
        QEXPECT_FAIL("default-staysail mitre2", "Panels do not cover the whole sail", Abort);
        QVERIFY2(std::fabs(actual - expected) < 0.01 * expected,
                 qPrintable(QString("area is %1 m2 instead of %2 m2").arg(actual * 1e-6).arg(expected * 1e-6)));
    }
}

void tst_SailCpp::testRotateNormalized()
{
    // The result is a unit vector, rotated anti-clockwise.
    const struct {
        real angle;
        CVector3d input;
        CVector3d expected;
    } tests[] = {
        { 0, CVector3d(5000, 0, 0), CVector3d(1, 0, 0) },
        { M_PI/2, CVector3d(5000, 0, 0), CVector3d(0, 1, 0) },
        { M_PI/2, CVector3d(0, 5000, 0), CVector3d(-1, 0, 0) },
        { M_PI/6, CVector3d(5000, 0, 0), CVector3d(std::sqrt(3)/2, 0.5, 0) },
        { -M_PI/6, CVector3d(5000, 0, 0), CVector3d(std::sqrt(3)/2, -0.5, 0) },
    };
    for (const auto &test : tests)
        QVERIFY(qFuzzyCompare(rotateNormalized(test.angle, test.input), test.expected));
}

void tst_SailCpp::testSide()
{
    CSide side(0);

    // Empty.
    QCOMPARE(side.left(), 0);
    QCOMPARE(side.bottom(), 0);

    // 1 point.
    side.push_back(CPoint3d(1, 2, 3));
    QCOMPARE(side.left(), 1);
    QCOMPARE(side.bottom(), 2);

    // 2 points.
    side.push_back(CPoint3d(2, 3, 4));
    QCOMPARE(side.left(), 1);
    QCOMPARE(side.bottom(), 2);

    // 3 points.
    side.push_back(CPoint3d(-1, -2, -3));
    QCOMPARE(side.left(), -1);
    QCOMPARE(side.bottom(), -2);
}

void tst_SailCpp::testTriangle()
{
    // Equilateral, then right-angled.
    QCOMPARE(Atriangle(2000, 2000, 2000), M_PI / 3);
    QCOMPARE(Atriangle(5000, 4000, 3000), M_PI / 2);
    QCOMPARE(Atriangle(3000, 4000, 5000), std::atan2(3, 4));

    // Flat.
    QCOMPARE(Atriangle(3000, 1000, 2000), M_PI);
    QCOMPARE(Atriangle(1000, 3000, 2000), 0.0);
    QCOMPARE(Atriangle(1000, 2000, 3000), 0.0);

    // Flat, with rounding errors.
    QCOMPARE(Atriangle(1931.4299842200228, 1.1368683772161603e-13, 1931.4299842200232), 0.0);
}

void tst_SailCpp::testTriangle3d()
{
    // Right-angled, outside of the XY plane.
    const CPoint3d p1(1000, 2000, 3000), p2(1000, 5000, 3000), p3(1000, 2000, 7000);
    QCOMPARE(Atriangle3d(p1, p2, p3), M_PI / 2);
    QCOMPARE(Atriangle3d(p2, p3, p1), std::atan2(4, 3));
    QCOMPARE(Atriangle3d(p3, p1, p2), std::atan2(3, 4));

    // Equilateral.
    QCOMPARE(Atriangle3d(CPoint3d(1000, 0, 0), CPoint3d(0, 1000, 0), CPoint3d(0, 0, 1000)), M_PI / 3);

    // Flat.
    const CPoint3d start(0, 0, 0), middle(0, 0, 1000), end(0, 0, 3000);
    QCOMPARE(Atriangle3d(middle, start, end), M_PI);
    QCOMPARE(Atriangle3d(start, middle, end), 0.0);
    QCOMPARE(Atriangle3d(end, start, middle), 0.0);
}

QTEST_GUILESS_MAIN(tst_SailCpp)
#include "tst_sailcpp.moc"
