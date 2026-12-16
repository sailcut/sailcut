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

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <limits>
#include <set>
#include <utility>

#include <QDir>
#include <QMap>
#include <QObject>
#include <QTemporaryDir>
#include <QtTest>

#ifdef Q_OS_UNIX
#  include <csignal>
#  include <sys/resource.h>
#endif

#include "document.h"
#include "fileio.h"
#include "geocpp/geocpp.h"
#include "saildoc.h"
#include "sailcpp/hullworker.h"
#include "sailcpp/panel.h"
#include "sailcpp/rigworker.h"
#include "sailcpp/sailcalc.h"
#include "sailcpp/sailworker.h"
#include "sailexport.h"
#include "sailwriter-3mf.h"
#include "sailwriter-carlson.h"
#include "sailwriter-dxf.h"
#include "sailwriter-hand.h"
#include "sailwriter-txt.h"

Q_DECLARE_METATYPE(CHullDef)
Q_DECLARE_METATYPE(CRigDef)
Q_DECLARE_METATYPE(CSailDef)
Q_DECLARE_METATYPE(HullAdjustments)
Q_DECLARE_METATYPE(RigAdjustments)
Q_DECLARE_METATYPE(SailAdjustments)

/** Returns the largest distance between the sides of a panel at its corners.
 */
static real cornerGap(const CPanel &panel)
{
    return std::max({
            (panel.left.front() - panel.bottom.front()).length(),
            (panel.left.back() - panel.top.front()).length(),
            (panel.right.front() - panel.bottom.back()).length(),
            (panel.right.back() - panel.top.back()).length(),
    });
}

/** Returns whether all the points of a panel have valid coordinates.
 */
static bool isFinite(const CPanel &panel)
{
    const CSide *sides[] = {
        &panel.left,    &panel.right,    &panel.top,    &panel.bottom,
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
    const std::vector<CPoint3d> outline = panel.outline();

    // The outline is clockwise, so use its points in reverse to get a positive area.
    real area = 0;
    for (size_t i = 1; i + 1 < outline.size(); i++)
        area += CVector3d::crossProduct(outline[i + 1] - outline[0], outline[i] - outline[0]).z()
                / 2;
    return area;
}

static real projectedArea(const CPanelGroup &sail)
{
    real area = 0;
    for (const CPanel &panel : sail)
        area += projectedArea(panel);
    return area;
}

/** Returns the triangles which cover all the panels.
 */
static std::vector<CTriangle> allTriangles(const CPanelGroup &panels)
{
    std::vector<CTriangle> all;
    for (const CPanel &panel : panels) {
        const std::vector<CTriangle> triangles = panel.triangles();
        all.insert(all.end(), triangles.begin(), triangles.end());
    }
    return all;
}

/** Returns the distance between a point and the closest point of a side.
 */
static real distanceToSide(const CPoint3d &point, const CSide &side)
{
    real distance = (point - side.front()).length();
    for (size_t i = 1; i < side.size(); i++) {
        const CVector3d segment = side[i] - side[i - 1];
        if (segment.length() < EPS_DISTANCE)
            continue;
        const real position = CVector3d::dotProduct(point - side[i - 1], segment)
                / CVector3d::dotProduct(segment, segment);
        const CPoint3d closest = side[i - 1] + segment * std::clamp(position, real(0), real(1));
        distance = std::min(distance, (point - closest).length());
    }
    return distance;
}

/** Returns the largest distance between a side of a panel and the other panels.
 */
static real largestGap(const CPanelGroup &panels)
{
    real gap = 0;
    for (size_t i = 0; i < panels.size(); i++) {
        for (const CSide *side :
             { &panels[i].left, &panels[i].right, &panels[i].top, &panels[i].bottom }) {
            for (const CPoint3d &point : *side) {
                real closest = std::numeric_limits<real>::infinity();
                for (size_t j = 0; j < panels.size(); j++)
                    if (j != i)
                        for (const CSide *other : { &panels[j].left, &panels[j].right,
                                                    &panels[j].top, &panels[j].bottom })
                            closest = std::min(closest, distanceToSide(point, *other));
                gap = std::max(gap, closest);
            }
        }
    }
    return gap;
}

/** Returns the sum of the angles, in radians, of the triangles which meet at a point.
 *
 * @param point a point of the sail
 * @param sail the triangles of the sail, where the point is looked up
 * @param panels the triangles to measure, in the same order as those of the sail
 */
static real angleAround(const CPoint3d &point, const std::vector<CTriangle> &sail,
                        const std::vector<CTriangle> &panels)
{
    real angle = 0;
    for (size_t t = 0; t < sail.size(); t++) {
        const CTriangle &panel = panels[t];
        for (size_t i = 0; i < 3; i++)
            if ((sail[t][i] - point).length() < 0.01)
                angle += Atriangle3d(panel[i], panel[(i + 1) % 3], panel[(i + 2) % 3]);
    }
    return angle;
}

/** Returns how far the flat panels of a radial sail are from the angles of the sail,
 *  in degrees, along the seams between its sections.
 */
static real crossSeamError(const CPanelGroup &sail, const CPanelGroup &flat)
{
    const std::vector<CTriangle> sailTriangles = allTriangles(sail);
    const std::vector<CTriangle> flatTriangles = allTriangles(flat);

    real error = 0;
    for (const CPanel &panel : sail) {
        for (const CSide *side : { &panel.left, &panel.right }) {
            // Skip the corners of the panels, as this is where flat panels give the sail its depth.
            for (size_t i = 1; i + 1 < side->size(); i++) {
                const real sailAngle = angleAround(side->at(i), sailTriangles, sailTriangles);
                const real flatAngle = angleAround(side->at(i), sailTriangles, flatTriangles);

                // Panels only go all the way around the points inside the sail.
                if (sailAngle > 1.5 * M_PI)
                    error = std::max(error, std::fabs(sailAngle - flatAngle));
            }
        }
    }
    return error * 180 / M_PI;
}

static const struct
{
    const char *name;
    enumSailCut cut;
} cuts[] = {
    { "cross", CROSS },       { "twist", TWIST },   { "horizontal", HORIZONTAL },
    { "vertical", VERTICAL }, { "radial", RADIAL }, { "mitre", MITRE },
    { "mitre2", MITRE2 },
};

/** Returns the lug sails from the discussion in issue #54, by name.
 */
static QList<QPair<QString, CSailDef>> lugSails()
{
    CSailDef fat;
    fat.LOA = 4600;
    fat.foreI = 2000;
    fat.foreJ = 1200;
    fat.tackX = 1000;
    fat.tackY = 230;
    fat.rake = 100;
    fat.luffL = 1380;
    fat.luffR = 0;
    fat.footL = 1813;
    fat.footR = 75;
    fat.leechL = 2417;
    fat.leechR = -25;
    fat.gaffL = 1528;
    fat.gaffR = 50;
    fat.gaffDeg = 43.2;
    fat.clothW = 450;
    fat.twistDeg = 5;

    // The foot is twice as long as the luff.
    CSailDef expedition = fat;
    expedition.LOA = 7000;
    expedition.foreI = 6500;
    expedition.foreJ = 2000;
    expedition.tackX = 1972;
    expedition.tackY = 750;
    expedition.rake = 50;
    expedition.luffL = 1050;
    expedition.footL = 2100;
    expedition.leechL = 2500;
    expedition.gaffL = 2050;
    expedition.gaffDeg = 36;
    expedition.twistDeg = 0;

    CSailDef longGaff = expedition;
    longGaff.leechL = 2700;
    longGaff.gaffL = 2300;

    return {
        { "fat lug", fat },
        { "expedition lug", expedition },
        { "long gaff lug", longGaff },
    };
}

/** Returns the name of the layout used for the given sail.
 */
static QString layoutName(const CSailDef &def)
{
    if (def.sailType == WING)
        return "wing";
    for (const auto &cut : cuts)
        if (cut.cut == def.sailCut)
            return cut.name;
    return QString();
}

/** Returns how far a side extends from the straight line between its ends,
 *  positive if it is on the left when going from the first to the last point.
 */
static real sideRound(const CSide &side)
{
    const CVector3d chord = side.back() - side.front();
    if (chord.length() < EPS_DISTANCE)
        return 0;

    real round = 0;
    for (const CPoint3d &point : side) {
        const real distance = CVector3d::crossProduct(chord.normalized(), point - side.front()).z();
        if (std::fabs(distance) > std::fabs(round))
            round = distance;
    }
    return round;
}

/** Returns the measurements which define the shape of a developed panel, in mm.
 */
static QList<real> measurePanel(const CPanel &panel)
{
    const CSide *outlines[][4] = {
        { &panel.left, &panel.top, &panel.right, &panel.bottom },
        { &panel.cutLeft, &panel.cutTop, &panel.cutRight, &panel.cutBottom },
    };

    QList<real> values;
    for (const auto &sides : outlines) {
        for (const CSide *side : sides)
            values << (side->back() - side->front()).length();
        // The diagonal, without it the angles between the sides are not known.
        values << (sides[2]->back() - sides[0]->front()).length();
        for (const CSide *side : sides)
            values << sideRound(*side);
    }
    return values;
}

class tst_SailCpp : public QObject
{
    Q_OBJECT

private:
    void compareLayout(const CSailDef &def, const CPanelGroup &flat);

    /** The expected measurements of the panels, by layout then by sail. */
    QMap<QString, QMap<QString, QStringList>> m_layouts;

private slots:
    void test3mf();
    void cleanupTestCase();
    void initTestCase();
    void testAdd6HemsLongCorners();
    void testAdd6HemsStraightSides();
    void testAdjustDimensions_data();
    void testAdjustDimensions();
    void testAdjustDimensionsSamples();
    void testAdjustDimensionsWing();
    void testAdjustHull_data();
    void testAdjustHull();
    void testAdjustHullSamples();
    void testAdjustRig_data();
    void testAdjustRig();
    void testAdjustRigHoist();
    void testAdjustRigWithoutSpreaders();
    void testCarlson();
    void testCornerNormals();
    void testDevelop();
    void testDxf();
    void testExportPanels_data();
    void testExportPanels();
    void testHand();
    void testHullClosed_data();
    void testHullClosed();
    void testHullMaxWidthPosition_data();
    void testHullMaxWidthPosition();
    void testIsDocument();
    void testLoadPanels_data();
    void testLoadPanels();
    void testLoadPanelsLayoutError_data();
    void testLoadPanelsLayoutError();
    void testMakeRigShrouds();
    void testMakeSail_data();
    void testMakeSail();
    void testOpenFilter();
    void testPanelOutline();
    void testReadInvalidDocument();
    void testRadialLayoutError_data();
    void testRadialLayoutError();
    void testRadialWidth();
    void testReadWriteFile();
    void testRotateNormalized();
    void testSailWidth_data();
    void testSailWidth();
    void testSaveError();
    void testSaveReadOnlyDirectory();
    void testSide();
    void testTriangle();
    void testTriangle3d();
    void testTriangles_data();
    void testTriangles();
    void testTxt();
    void testWing();
    void testXml();
};

/** Compares the panels with the ones stored in the `layouts` directory.
 */
void tst_SailCpp::compareLayout(const CSailDef &def, const CPanelGroup &flat)
{
    QStringList &expected = m_layouts[layoutName(def)][QTest::currentDataTag()];

    if (qEnvironmentVariableIsSet("UPDATE_LAYOUTS")) {
        expected.clear();
        for (const CPanel &panel : flat) {
            QStringList fields;
            for (const real value : measurePanel(panel))
                // Adding zero avoids writing "-0.0".
                fields << QString::number(std::round(value * 10) / 10 + 0.0, 'f', 1);
            expected << fields.join(' ');
        }
        return;
    }

    const qsizetype panelCount = flat.size();
    QCOMPARE(panelCount, expected.size());
    for (qsizetype i = 0; i < panelCount; i++) {
        const QList<real> values = measurePanel(flat[i]);
        const QStringList fields = expected[i].split(' ');
        QCOMPARE(values.size(), fields.size());
        for (int j = 0; j < values.size(); j++)
            QVERIFY2(std::fabs(values[j] - fields[j].toDouble()) < 0.1,
                     qPrintable(QString("panel %1, column %2 is %3 instead of %4 mm")
                                        .arg(i + 1)
                                        .arg(j + 1)
                                        .arg(values[j], 0, 'f', 1)
                                        .arg(fields[j])));
    }
}

void tst_SailCpp::cleanupTestCase()
{
    if (!qEnvironmentVariableIsSet("UPDATE_LAYOUTS"))
        return;

    const QDir dir(QFINDTESTDATA("layouts"));
    for (auto layout = m_layouts.cbegin(); layout != m_layouts.cend(); ++layout) {
        QString text = "# The shape of each developed panel in mm, without then with the hems:\n"
                       "# length of the left, top, right and bottom sides and of the diagonal,\n"
                       "# then round of the left, top, right and bottom sides.\n";
        for (auto sail = layout->cbegin(); sail != layout->cend(); ++sail)
            text += "\n" + sail.key() + "\n  " + sail->join("\n  ") + "\n";
        writeFile(dir.filePath(layout.key() + ".txt"), text.toUtf8());
    }
}

void tst_SailCpp::initTestCase()
{
    const QDir dir(QFINDTESTDATA("layouts"));
    for (const QFileInfo &file : dir.entryInfoList(QStringList("*.txt"), QDir::Files)) {
        QStringList *panels = nullptr;
        for (const QString &line : QString::fromUtf8(readFile(file.filePath())).split('\n')) {
            const QString text = line.trimmed();
            if (text.isEmpty() || text.startsWith('#'))
                continue;
            // The lines which describe panels are indented.
            if (!line.startsWith(' '))
                panels = &m_layouts[file.completeBaseName()][text];
            else if (panels)
                panels->append(text);
        }
    }
}

void tst_SailCpp::test3mf()
{
    CPanelGroup sail = CSailWorker(CSailDef()).makeSail();
    sail.title = "Main & jib";
    const QByteArray archive = to3mf(sail);

    // The archive starts with the types, whose checksum was verified using unzip.
    QVERIFY(archive.startsWith(QByteArray("PK\x03\x04")));
    QCOMPARE(archive.mid(14, 4).toHex(), QByteArray("1825d3a4"));
    QCOMPARE(archive.mid(30, 19), QByteArray("[Content_Types].xml"));

    // The model is the last file, it is followed by the directory.
    const qsizetype start = archive.lastIndexOf("<?xml");
    const qsizetype end = archive.indexOf("PK\x01\x02", start);
    QDomDocument model;
    QVERIFY(model.setContent(archive.mid(start, end - start)));
    QCOMPARE(model.documentElement().attribute("unit"), QString("millimeter"));
    QCOMPARE(model.elementsByTagName("metadata").at(0).toElement().text(), QString("Main & jib"));

    const QDomNodeList objects = model.elementsByTagName("object");
    QCOMPARE(objects.size(), int(sail.size()));
    QCOMPARE(model.elementsByTagName("item").size(), int(sail.size()));
    for (int i = 0; i < objects.size(); i++) {
        const QDomElement object = objects.at(i).toElement();
        const QDomNodeList vertices = object.elementsByTagName("vertex");
        const QDomNodeList triangles = object.elementsByTagName("triangle");

        // Triangles share their points, which are at most those of the grid.
        QVERIFY(vertices.size() <= int(sail[i].left.size() * sail[i].top.size()));
        QCOMPARE(triangles.size(), int(sail[i].triangles().size()));
        for (int j = 0; j < triangles.size(); j++)
            for (const char *corner : { "v1", "v2", "v3" })
                QVERIFY(triangles.at(j).toElement().attribute(corner, "-1").toUInt()
                        < uint(vertices.size()));
    }
}

/** Checks that the hems do not extend far from the corners of the panel.
 */
void tst_SailCpp::testAdd6HemsLongCorners()
{
    const struct
    {
        CPoint3d bottomLeft, topLeft, topRight, bottomRight;
    } tests[] = {
        // The upper left corner is very sharp.
        { CPoint3d(1900, 730), CPoint3d(0, 900), CPoint3d(2000, 900), CPoint3d(2000, 730) },
        // The left side almost extends the bottom one.
        { CPoint3d(0, 0), CPoint3d(-500, 5), CPoint3d(0, 900), CPoint3d(2000, 0) },
    };
    for (const auto &test : tests) {
        CPanel panel;
        panel.left.fill(test.bottomLeft, test.topLeft);
        panel.top.fill(test.topLeft, test.topRight);
        panel.right.fill(test.bottomRight, test.topRight);
        panel.bottom.fill(test.bottomLeft, test.bottomRight);
        const CRect3d rect = panel.boundingRect();

        panel.addHems(30, 30, 30, 10);
        const CRect3d cutRect = panel.boundingRect();
        QVERIFY(rect.min.x() - cutRect.min.x() < 200);
        QVERIFY(rect.min.y() - cutRect.min.y() < 200);
        QVERIFY(cutRect.max.x() - rect.max.x() < 200);
        QVERIFY(cutRect.max.y() - rect.max.y() < 200);
    }
}

void tst_SailCpp::testAdd6HemsStraightSides()
{
    CPanel panel;
    panel.left.fill(CPoint3d(0, 0), CPoint3d(0, 900));
    panel.right.fill(CPoint3d(2000, 0), CPoint3d(2000, 900));
    panel.bottom.fill(panel.left.front(), panel.right.front());
    panel.top.fill(panel.left.back(), panel.right.back());
    panel.add6Hems(10, 10, 20, 30, 30, 40);

    // The whole side must be moved by the width of the hem.
    for (const CPoint3d &point : panel.cutLeft)
        QVERIFY(std::fabs(point.x() + 10) < EPS_DISTANCE);
    for (const CPoint3d &point : panel.cutRight)
        QVERIFY(std::fabs(point.x() - 2030) < EPS_DISTANCE);
}

void tst_SailCpp::testAdjustDimensions_data()
{
    QTest::addColumn<CSailDef>("def");
    QTest::addColumn<SailAdjustments>("adjustments");

    const CSailDef main;
    QTest::newRow("main") << main << SailAdjustments();

    // Change a single dimension of the default sail.
    const struct
    {
        const char *name;
        real CSailDef::*value;
        SailDimension dimension;
        real tooLow;
        real tooHigh;
    } rows[] = {
        { "fore triangle base", &CSailDef::foreJ, FORETRIANGLE_BASE, 349, 6301 },
        { "luff rake", &CSailDef::rake, LUFF_RAKE, -1951, 1951 },
        { "luff round", &CSailDef::luffR, LUFF_ROUND, -626, 626 },
        { "gaff round", &CSailDef::gaffR, GAFF_ROUND, -1, 313 },
        { "leech round", &CSailDef::leechR, LEECH_ROUND, -821, 2467 },
        { "foot round", &CSailDef::footR, FOOT_ROUND, -821, 821 },
        { "seam width", &CSailDef::seamW, SEAM_WIDTH, -1, 96 },
        { "leech hem", &CSailDef::leechHemW, LEECH_HEM_WIDTH, -1, 191 },
        { "foot hem", &CSailDef::footHemW, FOOT_HEM_WIDTH, -1, 191 },
        { "other hems", &CSailDef::hemsW, OTHER_HEMS_WIDTH, -1, 96 },
        { "twist angle", &CSailDef::twistDeg, TWIST_ANGLE, -1, 46 },
        { "sheeting angle", &CSailDef::sheetDeg, SHEETING_ANGLE, -1, 46 },
    };
    for (const auto &row : rows) {
        CSailDef def = main;
        def.*row.value = row.tooLow;
        QTest::addRow("%s too low", row.name)
                << def << SailAdjustments{ { row.dimension, TOO_LOW } };
        def.*row.value = row.tooHigh;
        QTest::addRow("%s too high", row.name)
                << def << SailAdjustments{ { row.dimension, TOO_HIGH } };
    }

    CSailDef rig = main;
    rig.tackX = 6301;
    rig.tackY = 3251;
    QTest::newRow("tack position too high")
            << rig << SailAdjustments{ { TACK_DISTANCE, TOO_HIGH }, { TACK_HEIGHT, TOO_HIGH } };
    rig = main;
    rig.foreI = 28001;
    QTest::newRow("fore triangle hoist too high")
            << rig << SailAdjustments{ { FORETRIANGLE_HOIST, TOO_HIGH } };
    rig = main;
    rig.LOA = 100001;
    QTest::newRow("boat length too high") << rig
                                          << SailAdjustments{ { BOAT_LENGTH, TOO_HIGH },
                                                              { FORETRIANGLE_BASE, TOO_LOW },
                                                              { FORETRIANGLE_HOIST, TOO_LOW } };

    // The sail of a small model.
    CSailDef model = main;
    model.LOA = 100;
    model.foreJ = 40;
    model.foreI = 200;
    model.tackX = 40;
    model.tackY = 20;
    model.rake = 5;
    model.luffL = 150;
    model.gaffL = 50;
    model.leechL = 200;
    model.footL = 100;
    model.luffR = model.gaffR = model.leechR = model.footR = 0;
    model.clothW = 20;
    model.seamW = model.leechHemW = model.footHemW = model.hemsW = 1;
    QTest::newRow("model") << model << SailAdjustments();
    model.LOA = 99;
    QTest::newRow("boat length too low") << model << SailAdjustments{ { BOAT_LENGTH, TOO_LOW } };
    model.LOA = 2010;
    model.foreJ = 150;
    QTest::newRow("fore triangle hoist too low")
            << model << SailAdjustments{ { FORETRIANGLE_HOIST, TOO_LOW } };

    CSailDef luff = main;
    luff.LOA = 10000;
    luff.foreI = 30000;
    luff.luffL = 2999;
    luff.leechL = 6000;
    QTest::newRow("luff length too low") << luff << SailAdjustments{ { LUFF_LENGTH, TOO_LOW } };
    luff = main;
    luff.LOA = 5000;
    luff.foreI = 2000;
    QTest::newRow("luff length too high") << luff << SailAdjustments{ { LUFF_LENGTH, TOO_HIGH } };

    CSailDef gaff = main;
    gaff.gaffL = 6151;
    gaff.leechL = 10000;
    QTest::newRow("gaff length too high") << gaff << SailAdjustments{ { GAFF_LENGTH, TOO_HIGH } };
    gaff.gaffL = 4;
    gaff.gaffR = 0;
    gaff.leechL = main.leechL;
    QTest::newRow("gaff length too low") << gaff << SailAdjustments{ { GAFF_LENGTH, TOO_LOW } };

    CSailDef foot = main;
    foot.footL = 12501;
    foot.leechL = 13000;
    QTest::newRow("foot length too high") << foot << SailAdjustments{ { FOOT_LENGTH, TOO_HIGH } };
    foot.footL = 937;
    foot.gaffL = 500;
    foot.gaffR = 0;
    foot.leechL = 7000;
    QTest::newRow("foot length too low") << foot << SailAdjustments{ { FOOT_LENGTH, TOO_LOW } };

    for (const auto &item : lugSails())
        QTest::newRow(qPrintable(item.first)) << item.second << SailAdjustments();

    CSailDef leech = main;
    leech.leechL = 4374;
    QTest::newRow("leech length too low")
            << leech << SailAdjustments{ { LEECH_LENGTH, TOO_LOW }, { FOOT_LENGTH, TOO_LOW } };
    leech.leechL = 10801;
    QTest::newRow("leech length too high")
            << leech << SailAdjustments{ { LEECH_LENGTH, TOO_HIGH } };

    CSailDef cloth = main;
    cloth.clothW = 82;
    QTest::newRow("cloth width too low") << cloth
                                         << SailAdjustments{ { CLOTH_WIDTH, TOO_LOW },
                                                             { LEECH_HEM_WIDTH, TOO_HIGH },
                                                             { FOOT_HEM_WIDTH, TOO_HIGH } };
    cloth.clothW = 2741;
    QTest::newRow("cloth width too high") << cloth << SailAdjustments{ { CLOTH_WIDTH, TOO_HIGH } };
    cloth.clothW = std::numeric_limits<real>::quiet_NaN();
    QTest::newRow("cloth width not a number")
            << cloth << SailAdjustments{ { CLOTH_WIDTH, TOO_HIGH } };

    CSailDef radial = main;
    radial.nbGores = 13;
    radial.nbSections = 2;
    radial.nbLuffGores = 11;
    QTest::newRow("gores of a cross cut") << radial << SailAdjustments();
    radial.sailCut = RADIAL;
    QTest::newRow("gores of a radial cut") << radial
                                           << SailAdjustments{ { RADIAL_GORES, TOO_HIGH },
                                                               { RADIAL_SECTIONS, TOO_LOW },
                                                               { LUFF_GORES, TOO_HIGH } };

    CSailDef jib = main;
    jib.sailType = JIB;
    jib.luffL = 5000;
    jib.gaffL = 10;
    jib.leechL = 4800;
    jib.footL = 2500;
    QTest::newRow("jib") << jib << SailAdjustments();
    jib.gaffL = 101;
    QTest::newRow("jib with a long gaff") << jib << SailAdjustments{ { GAFF_LENGTH, TOO_HIGH } };
    jib.gaffL = 10;
    jib.tackX = 99999;
    jib.rake = 99999;
    jib.dihedralDeg = 0;
    QTest::newRow("jib with unused dimensions") << jib << SailAdjustments();
    jib.luffL = 6250;
    QTest::newRow("jib longer than the stay")
            << jib << SailAdjustments{ { LUFF_LENGTH, TOO_HIGH } };
    jib.luffL = 1000;
    jib.leechL = 4000;
    jib.footL = 4000;
    QTest::newRow("jib with a long foot") << jib
                                          << SailAdjustments{ { LEECH_LENGTH, TOO_HIGH },
                                                              { FOOT_LENGTH, TOO_HIGH },
                                                              { CLOTH_WIDTH, TOO_HIGH } };

    CSailDef wing = main;
    wing.sailType = WING;
    QTest::newRow("wing") << wing << SailAdjustments();
    wing.rake = -1;
    wing.dihedralDeg = 80;
    QTest::newRow("wing angles") << wing
                                 << SailAdjustments{ { LUFF_RAKE, TOO_LOW },
                                                     { DIHEDRAL_ANGLE, TOO_LOW } };
    wing = main;
    wing.sailType = WING;
    wing.footL = 9000;
    QTest::newRow("wing with a long foot") << wing << SailAdjustments{ { FOOT_LENGTH, TOO_HIGH } };
    wing.luffL = 0;
    wing.footL = 500;
    wing.luffR = 0;
    wing.rake = 0;
    wing.leechR = 0;
    wing.clothW = 200;
    QTest::newRow("wing without luff") << wing << SailAdjustments{ { LUFF_LENGTH, TOO_LOW } };
}

void tst_SailCpp::testAdjustDimensions()
{
    QFETCH(CSailDef, def);
    QFETCH(SailAdjustments, adjustments);

    QCOMPARE(adjustDimensions(def), adjustments);

    // The adjusted dimensions are within limits.
    QCOMPARE(adjustDimensions(def), SailAdjustments());
}

/** Checks that the dimensions of the sample sails are within limits.
 */
void tst_SailCpp::testAdjustDimensionsSamples()
{
    const QFileInfoList files =
            QDir(QFINDTESTDATA("../../test-cases")).entryInfoList(QStringList("*.saildef"));
    QVERIFY(!files.isEmpty());
    for (const QFileInfo &file : files) {
        CSailDef def = readSailDef(file.filePath());
        QVERIFY2(adjustDimensions(def).empty(), qPrintable(file.fileName()));
    }
}

/** Checks the dimensions which are calculated for a wing.
 */
void tst_SailCpp::testAdjustDimensionsWing()
{
    CSailDef def;
    def.sailType = WING;
    def.rake = 0;
    def.luffL = 4000;
    def.footL = 3002;
    adjustDimensions(def);

    QCOMPARE(def.gaffDeg, 90.0);
    QCOMPARE(def.gaffL, 2.0);
    QCOMPARE(def.gaffR, 0.0);
    QCOMPARE(def.leechL, 5000.0);
    QCOMPARE(def.footR, 0.0);
}

void tst_SailCpp::testAdjustHull_data()
{
    QTest::addColumn<CHullDef>("def");
    QTest::addColumn<HullAdjustments>("adjustments");

    QTest::newRow("hull") << CHullDef() << HullAdjustments();

    // The other dimensions of this hull remain within limits when changing a single one.
    CHullDef hull;
    hull.BaftW = 0;
    hull.DfwdHeight = 1750;
    hull.DaftHeight = 1750;
    const struct
    {
        const char *name;
        real CHullDef::*value;
        HullDimension dimension;
        real tooLow;
        real tooHigh;
    } rows[] = {
        { "bottom max width", &CHullDef::BBW, BOTTOM_MAX_WIDTH, 349, 3501 },
        { "bottom aft width", &CHullDef::BaftW, BOTTOM_AFT_WIDTH, -1, 2501 },
        { "deck forward height", &CHullDef::DfwdHeight, DECK_FORWARD_HEIGHT, 449, 1751 },
        { "deck aft height", &CHullDef::DaftHeight, DECK_AFT_HEIGHT, 549, 1751 },
    };
    for (const auto &row : rows) {
        CHullDef def = hull;
        def.*row.value = row.tooLow;
        QTest::addRow("%s too low", row.name)
                << def << HullAdjustments{ { row.dimension, TOO_LOW } };
        def.*row.value = row.tooHigh;
        QTest::addRow("%s too high", row.name)
                << def << HullAdjustments{ { row.dimension, TOO_HIGH } };
    }

    CHullDef bottom = hull;
    bottom.BfwdHeight = 1401;
    bottom.BaftHeight = 1402;
    QTest::newRow("bottom too high") << bottom
                                     << HullAdjustments{ { BOTTOM_FORWARD_HEIGHT, TOO_HIGH },
                                                         { BOTTOM_AFT_HEIGHT, TOO_HIGH } };

    CHullDef length;
    length.BLWL = 99;
    length.BfwdHeight = length.BaftHeight = 10;
    length.BBW = length.BaftW = 40;
    length.DfwdHeight = length.DaftHeight = 20;
    QTest::newRow("bottom length too low")
            << length << HullAdjustments{ { BOTTOM_LENGTH, TOO_LOW } };
    length.BLWL = 100001;
    length.BBW = 30000;
    length.DfwdHeight = length.DaftHeight = 20000;
    QTest::newRow("bottom length too high")
            << length << HullAdjustments{ { BOTTOM_LENGTH, TOO_HIGH } };

    // Without rounding the limits, the height of the deck could not satisfy both of them.
    CHullDef fractions = length;
    fractions.BLWL = 103;
    fractions.BfwdHeight = 20.6;
    fractions.BBW = fractions.BaftW = 40;
    fractions.DfwdHeight = 0;
    fractions.DaftHeight = 20;
    QTest::newRow("fractions") << fractions
                               << HullAdjustments{ { BOTTOM_FORWARD_HEIGHT, TOO_HIGH },
                                                   { DECK_FORWARD_HEIGHT, TOO_LOW } };
}

void tst_SailCpp::testAdjustHull()
{
    QFETCH(CHullDef, def);
    QFETCH(HullAdjustments, adjustments);

    QCOMPARE(adjustDimensions(def), adjustments);

    // The adjusted dimensions are within limits.
    QCOMPARE(adjustDimensions(def), HullAdjustments());
}

/** Checks that the dimensions of the sample hulls are within limits.
 */
void tst_SailCpp::testAdjustHullSamples()
{
    const QFileInfoList files =
            QDir(QFINDTESTDATA("../../test-cases")).entryInfoList(QStringList("*.hulldef"));
    QVERIFY(!files.isEmpty());
    for (const QFileInfo &file : files) {
        CHullDef def = readHullDef(file.filePath());
        QVERIFY2(adjustDimensions(def).empty(), qPrintable(file.fileName()));
    }
}

void tst_SailCpp::testAdjustRig_data()
{
    QTest::addColumn<CRigDef>("def");
    QTest::addColumn<RigAdjustments>("adjustments");

    const CRigDef rig;
    QTest::newRow("rig") << rig << RigAdjustments();

    // Change a single dimension of a rig without spreaders.
    const struct
    {
        const char *name;
        real CRigDef::*value;
        RigDimension dimension;
        real tooLow;
        real tooHigh;
    } rows[] = {
        { "fore triangle base", &CRigDef::foreJ, RIG_FORETRIANGLE_BASE, 649, 13001 },
        { "mast width", &CRigDef::MWidth, MAST_WIDTH, 27, 141 },
        { "mast rake", &CRigDef::MRakeM, MAST_RAKE, -1601, 1601 },
        { "mainsail tack height", &CRigDef::BAD, MAINSAIL_TACK_HEIGHT, -1, 4001 },
        { "mainsail head height", &CRigDef::HAD, MAINSAIL_HEAD_HEIGHT, 759, 8001 },
        { "cap shroud height", &CRigDef::CSH, CAP_SHROUD_HEIGHT, 4874, 8001 },
    };
    for (const auto &row : rows) {
        // The limits of the spreaders depend on the height of the cap shroud.
        CRigDef def = rig;
        def.SPNB = 0;
        def.LSB = 800;
        def.*row.value = row.tooLow;
        QTest::addRow("%s too low", row.name)
                << def << RigAdjustments{ { row.dimension, TOO_LOW } };
        def.*row.value = row.tooHigh;
        QTest::addRow("%s too high", row.name)
                << def << RigAdjustments{ { row.dimension, TOO_HIGH } };
    }

    CRigDef mast = rig;
    mast.MHeight = 11701;
    QTest::newRow("mast height too high") << mast << RigAdjustments{ { MAST_HEIGHT, TOO_HIGH } };
    mast.MHeight = 6499;
    mast.HAD = 6000;
    mast.CSH = 6500;
    QTest::newRow("mast height too low") << mast << RigAdjustments{ { MAST_HEIGHT, TOO_LOW } };
    mast = rig;
    mast.MRnd = 801;
    QTest::newRow("mast round too high") << mast << RigAdjustments{ { MAST_ROUND, TOO_HIGH } };
    mast = rig;
    mast.MChord = 39;
    mast.MWidth = 20;
    QTest::newRow("mast chord too low") << mast << RigAdjustments{ { MAST_CHORD, TOO_LOW } };
    mast.MChord = 801;
    mast.MWidth = 200;
    QTest::newRow("mast chord too high") << mast << RigAdjustments{ { MAST_CHORD, TOO_HIGH } };

    CRigDef shrouds = rig;
    shrouds.CSB = 399;
    QTest::newRow("cap shroud base too low")
            << shrouds << RigAdjustments{ { CAP_SHROUD_BASE, TOO_LOW } };
    shrouds.CSB = 801;
    QTest::newRow("cap shroud base too high")
            << shrouds << RigAdjustments{ { CAP_SHROUD_BASE, TOO_HIGH } };
    shrouds.LSB = 1401;
    shrouds.CSB = 1500;
    QTest::newRow("lower shroud base too high")
            << shrouds << RigAdjustments{ { LOWER_SHROUD_BASE, TOO_HIGH } };
    shrouds.LSB = 174;
    shrouds.CSB = 300;
    QTest::newRow("lower shroud base too low")
            << shrouds << RigAdjustments{ { LOWER_SHROUD_BASE, TOO_LOW } };

    // Spreaders which are too low, then too high.
    const struct
    {
        unsigned int spreader;
        RigDimension dimension;
        real tooLow;
        real tooHigh;
    } spreaders[] = {
        { 1, SPREADER_HEIGHT_1, 2333, 4667 },
        { 2, SPREADER_HEIGHT_2, 3533, 5267 },
        { 3, SPREADER_HEIGHT_3, 4733, 7001 },
    };
    for (const auto &row : spreaders) {
        CRigDef def = rig;
        def.SPNB = row.spreader;
        def.SPH[row.spreader] = row.tooLow;
        QTest::addRow("spreader %u too low", row.spreader)
                << def << RigAdjustments{ { row.dimension, TOO_LOW } };
        def.SPH[row.spreader] = row.tooHigh;
        QTest::addRow("spreader %u too high", row.spreader)
                << def << RigAdjustments{ { row.dimension, TOO_HIGH } };
    }

    CRigDef number = rig;
    number.SPNB = 4;
    QTest::newRow("too many spreaders")
            << number << RigAdjustments{ { SPREADER_NUMBER, TOO_HIGH } };
}

void tst_SailCpp::testAdjustRig()
{
    QFETCH(CRigDef, def);
    QFETCH(RigAdjustments, adjustments);

    QCOMPARE(adjustDimensions(def), adjustments);

    // The adjusted dimensions are within limits.
    QCOMPARE(adjustDimensions(def), RigAdjustments());
}

/** Checks the fore triangle hoist, which all the other limits depend on.
 */
void tst_SailCpp::testAdjustRigHoist()
{
    CRigDef def;
    def.foreI = 0;
    QCOMPARE(adjustDimensions(def).at(RIG_FORETRIANGLE_HOIST), TOO_LOW);
    QCOMPARE(def.foreI, 100.0);
    QCOMPARE(adjustDimensions(def), RigAdjustments());

    def.foreI = std::numeric_limits<real>::quiet_NaN();
    QCOMPARE(adjustDimensions(def).at(RIG_FORETRIANGLE_HOIST), TOO_HIGH);
    QCOMPARE(def.foreI, 100000.0);
    QCOMPARE(adjustDimensions(def), RigAdjustments());
}

/** Checks the dimensions which are calculated for a rig.
 */
void tst_SailCpp::testAdjustRigWithoutSpreaders()
{
    CRigDef def;
    def.MRakeM = 800;
    def.SPNB = 0;
    def.LSB = 800;
    QCOMPARE(adjustDimensions(def), RigAdjustments());
    QCOMPARE(def.MRakeD, radiansToDegrees(std::atan(0.1)));
    QCOMPARE(def.MBase, 1350.0);
    QCOMPARE(def.CSB, def.LSB);
}

void tst_SailCpp::testCarlson()
{
    CPanelGroup flatsail, dispsail;
    CSailWorker(CSailDef()).makeSail(flatsail, dispsail);

    // Each panel has a draw line and a cut line.
    const qsizetype panelCount = flatsail.size();
    const QByteArray carlson = toCarlson(flatsail);
    QVERIFY(carlson.startsWith("Sailcut Carlson plotter development: Test1\r\npanel, 0, "));
    QVERIFY(carlson.endsWith("\r\nEOF\r\n"));
    QCOMPARE(carlson.count("\r\npanel, "), panelCount);
    QCOMPARE(carlson.count("\r\ndraw            56\r\n"), panelCount);
    QCOMPARE(carlson.count("\r\ncut             56\r\n"), panelCount);
    QVERIFY(!carlson.contains("\r\r\n"));
}

/** Checks that the normals of two triangles are averaged where they meet.
 */
void tst_SailCpp::testCornerNormals()
{
    // The triangles have the same area and are perpendicular.
    const CPoint3d start(0, 0, 0), end(0, 1000, 0);
    const CTriangle facingZ = { start, end, CPoint3d(-1000, 0, 0) };
    const CTriangle facingX = { end, start, CPoint3d(0, 0, -1000) };
    const CVector3d x(1, 0, 0), z(0, 0, 1), average = (x + z).normalized();

    const std::vector<CVector3d> normals = cornerNormals({ facingZ, facingX });
    const std::vector<CVector3d> expected = { average, average, z, average, average, x };
    QCOMPARE(normals.size(), expected.size());
    for (size_t i = 0; i < normals.size(); i++)
        QVERIFY(qFuzzyCompare(normals[i], expected[i]));
}

/** Checks that the ends of a bent panel are straight once it is flat.
 */
void tst_SailCpp::testDevelop()
{
    // The panel is part of a cylinder, and its ends are perpendicular to the axis.
    const real radius = 3000, length = 2000, angle = 0.3;
    CPanel panel;
    panel.bottom.fill(CPoint3d(0, -radius * sin(angle / 2), radius * cos(angle / 2)),
                      CPoint3d(length, -radius * sin(angle / 2), radius * cos(angle / 2)));
    panel.top.fill(CPoint3d(0, radius * sin(angle / 2), radius * cos(angle / 2)),
                   CPoint3d(length, radius * sin(angle / 2), radius * cos(angle / 2)));
    for (size_t i = 0; i < panel.left.size(); i++) {
        const real a = angle * (real(i) / (panel.left.size() - 1) - 0.5);
        panel.left[i] = CPoint3d(0, radius * sin(a), radius * cos(a));
        panel.right[i] = CPoint3d(length, radius * sin(a), radius * cos(a));
    }

    const CPanel flat = panel.develop(ALIGN_BOTTOM);
    QVERIFY(std::fabs(sideRound(flat.left)) < 0.001);
    QVERIFY(std::fabs(sideRound(flat.right)) < 0.001);
}

void tst_SailCpp::testDxf()
{
    CPanelGroup flatsail, dispsail;
    const CPanelGroup sail = CSailWorker(CSailDef()).makeSail(flatsail, dispsail);

    // Each panel has a draw line and a cut line.
    const qsizetype panelCount = sail.size();
    const QByteArray dxf2d = toDxf2d(dispsail);
    QVERIFY(dxf2d.startsWith("999\r\nDXF created by Sailcut CAD\r\n0\r\nSECTION\r\n"));
    QVERIFY(dxf2d.endsWith("0\r\nENDSEC\r\n0\r\nEOF\r\n"));
    QCOMPARE(dxf2d.count("\r\nLAYER\r\n2\r\n"), panelCount);
    QCOMPARE(dxf2d.count("\r\nPOLYLINE\r\n"), 2 * panelCount);
    QCOMPARE(dxf2d.count("\r\nSEQEND\r\n"), 2 * panelCount);
    QCOMPARE(dxf2d.count("\r\n3DFACE\r\n"), 0);

    const QByteArray dxf3d = toDxf3d(sail);
    QVERIFY(dxf3d.startsWith("999\r\nDXF created by Sailcut CAD\r\n0\r\nSECTION\r\n"));
    QVERIFY(dxf3d.endsWith("0\r\nENDSEC\r\n0\r\nEOF\r\n"));
    QCOMPARE(dxf3d.count("\r\nLAYER\r\n2\r\n"), panelCount);
    QCOMPARE(dxf3d.count("\r\nPOLYLINE\r\n"), 0);
    QVERIFY(dxf3d.count("\r\n3DFACE\r\n") > 0);
}

void tst_SailCpp::testExportPanels_data()
{
    QTest::addColumn<QString>("filename");
    QTest::addColumn<QStringList>("expected");

    QTest::newRow("lower case") << "sail.dxf" << QStringList({ "sail-0.dxf", "sail-1.dxf" });
    QTest::newRow("upper case") << "sail.DXF" << QStringList({ "sail-0.DXF", "sail-1.DXF" });
    QTest::newRow("no extension") << "sail" << QStringList({ "sail-0.dxf", "sail-1.dxf" });
    QTest::newRow("repeated extension")
            << "sail.dxf.dxf" << QStringList({ "sail.dxf-0.dxf", "sail.dxf-1.dxf" });
}

/** Checks that there is one file per panel, next to the requested file.
 */
void tst_SailCpp::testExportPanels()
{
    QFETCH(QString, filename);
    QFETCH(QStringList, expected);

    CPanelGroup sail = CSailWorker(CSailDef()).makeSail();
    sail.resize(2);

    // The extension also appears in the directory's name.
    const QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QDir root(temp.path());
    QVERIFY(root.mkpath("test.dxf.d"));
    const QDir dir(root.filePath("test.dxf.d"));

    const ExportFormat format = { "DXF files", ".dxf", toDxf3d };
    QCOMPARE(panelFileNames(sail, filename, format), expected);
    exportPanels(sail, dir.filePath(filename), format);
    QCOMPARE(dir.entryList(QDir::Files, QDir::Name), expected);
    for (int i = 0; i < expected.size(); i++)
        QCOMPARE(readFile(dir.filePath(expected[i])), toDxf3d(CPanelGroup(sail[i])));
}

void tst_SailCpp::testHand()
{
    CPanelGroup sail(2);
    sail.title = "My sail";

    const QByteArray hand = toHand(sail);
    QVERIFY(hand.startsWith("My sail\r\n===== CPanel : 0 ====\r\n"));
    QCOMPARE(hand.count("===== CPanel : "), 2);
}

void tst_SailCpp::testHullClosed_data()
{
    QTest::addColumn<CHullDef>("def");

    const CHullDef def;
    QTest::newRow("default") << def;

    // The sides meet at the bow.
    CHullDef vertical = def;
    vertical.TopPlankA = 90;
    QTest::newRow("vertical sides") << vertical;

    CHullDef straight = def;
    straight.BSweepA = 0;
    QTest::newRow("no sweep") << straight;

    const QDir dir(QFINDTESTDATA("../../test-cases"));
    for (const QString &name : dir.entryList({ "*.hulldef" }))
        QTest::newRow(qPrintable(name)) << readHullDef(dir.filePath(name));
}

/** Checks that there are no gaps between the panels of a hull.
 */
void tst_SailCpp::testHullClosed()
{
    QFETCH(CHullDef, def);

    const real gap = largestGap(CHullWorker(def).makeHull());
    QVERIFY2(gap < 0.01, qPrintable(QString("the largest gap is %1 mm").arg(gap)));
}

void tst_SailCpp::testHullMaxWidthPosition_data()
{
    QTest::addColumn<int>("position");

    QTest::newRow("stem") << 0;
    QTest::newRow("forward") << 35;
    QTest::newRow("aft") << 70;
    QTest::newRow("transom") << 100;
}

/** Checks that the bottom of a hull is widest at the position which the user chose.
 */
void tst_SailCpp::testHullMaxWidthPosition()
{
    QFETCH(int, position);

    CHullDef def;
    def.BBWPos = position;
    const CSide chine = CHullWorker(def).makeHull()[0].bottom;

    size_t widest = 0;
    for (size_t i = 0; i < chine.size(); i++) {
        QVERIFY(std::isfinite(chine[i].z()));
        if (chine[i].z() > chine[widest].z())
            widest = i;
    }
    QCOMPARE(chine[widest].z(), def.BBW / 2);
    QCOMPARE(chine[widest].x() - chine[0].x(), def.BLWL * position / 100);
}

/** Lays out the default sail and all the sample sails using every cut.
 */
void tst_SailCpp::testIsDocument()
{
    QVERIFY(isDocument("main.saildef", sailDocument));
    QVERIFY(isDocument("MAIN.SAILDEF", sailDocument));
    QVERIFY(!isDocument("main.saildef", hullDocument));
    QVERIFY(!isDocument("main.saildef.txt", sailDocument));
    QVERIFY(!isDocument("saildef", sailDocument));
}

void tst_SailCpp::testLoadPanels_data()
{
    QTest::addColumn<int>("type");
    QTest::addColumn<QByteArray>("xml");
    QTest::addColumn<QByteArray>("expected");

    const CPanelGroup sail = CSailWorker(CSailDef()).makeSail();
    QTest::newRow("hull") << int(HULLDEF) << toXml(CHullDef())
                          << toXml(CHullWorker(CHullDef()).makeHull());
    QTest::newRow("panels") << int(PANELGROUP) << toXml(sail) << toXml(sail);
    QTest::newRow("rig") << int(RIGDEF) << toXml(CRigDef())
                         << toXml(CRigWorker(CRigDef()).makeRig());
    QTest::newRow("sail") << int(SAILDEF) << toXml(CSailDef()) << toXml(sail);
}

void tst_SailCpp::testLoadPanels()
{
    QFETCH(int, type);
    QFETCH(QByteArray, xml);
    QFETCH(QByteArray, expected);

    const QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString filename = temp.filePath("element.xml");
    writeFile(filename, xml);

    CBoatElement element;
    element.type = enumBoatElementType(type);
    element.filename = filename.toStdString();
    element.origin = CPoint3d(1, 2, 3);
    loadPanels(element);

    // The rest of the description is left untouched.
    const CPanelGroup &panels = element;
    QCOMPARE(toXml(panels), expected);
    QCOMPARE(element.type, enumBoatElementType(type));
    QCOMPARE(element.filename, filename.toStdString());
    QCOMPARE(element.origin, CPoint3d(1, 2, 3));

    element.filename = temp.filePath("missing.xml").toStdString();
    QVERIFY_THROWS_EXCEPTION(read_error, loadPanels(element));
}

void tst_SailCpp::testLoadPanelsLayoutError_data()
{
    QTest::addColumn<int>("type");
    QTest::addColumn<QByteArray>("xml");

    // The transom is parallel to the bottom.
    CHullDef hull;
    hull.BSlopeA = 0;
    hull.BaftHeight = hull.BfwdHeight;
    hull.TransomA = 0;
    QTest::newRow("hull") << int(HULLDEF) << toXml(hull);

    // There are too many spreaders.
    CRigDef rig;
    rig.SPNB = 4;
    QTest::newRow("rig") << int(RIGDEF) << toXml(rig);

    // The leech is too short to reach the gaff.
    CSailDef sail;
    sail.leechL = 100;
    QTest::newRow("sail") << int(SAILDEF) << toXml(sail);
}

void tst_SailCpp::testLoadPanelsLayoutError()
{
    QFETCH(int, type);
    QFETCH(QByteArray, xml);

    const QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString filename = temp.filePath("element.xml");
    writeFile(filename, xml);

    CBoatElement element;
    element.type = enumBoatElementType(type);
    element.filename = filename.toStdString();
    element.push_back(CPanel());
    QVERIFY_THROWS_EXCEPTION(std::exception, loadPanels(element));

    // The current panels are kept.
    QCOMPARE(element.size(), size_t(1));
}

/** The distances of the bottom and the top of shrouds from the central plane,
 *  which are negative on one side of the rig.
 */
typedef std::set<std::pair<real, real>> ShroudEnds;

/** Returns the ends of the shrouds of a rig which start at the deck.
 */
static ShroudEnds shroudsAtDeck(const CRigDef &def)
{
    ShroudEnds ends;
    for (const CPanel &panel : CRigWorker(def).makeRig()) {
        const CPoint3d bottom = panel.left.front();
        const CPoint3d top = panel.right.front();

        // The mast also starts at the deck, but is close to the central plane.
        if (bottom.y() == 0 && std::fabs(bottom.z()) > def.MWidth)
            ends.insert({ bottom.z(), top.z() });
    }
    return ends;
}

/** Checks that the lower and cap shrouds start at their own base width.
 */
void tst_SailCpp::testMakeRigShrouds()
{
    CRigDef def;
    def.MWidth = 70;
    def.LSB = 400;
    def.CSB = 500;
    def.SPW[1] = 450;

    // The lower shrouds go to the mast, the cap shrouds to the spreaders.
    const ShroudEnds lowerAndCap = { { 400, 35 }, { -400, -35 }, { 500, 450 }, { -500, -450 } };
    QCOMPARE(shroudsAtDeck(def), lowerAndCap);

    // This does not depend on whether the dimensions were checked.
    adjustDimensions(def);
    QCOMPARE(shroudsAtDeck(def), lowerAndCap);

    // Without spreaders, the cap shroud is identical to the lower shroud.
    def.SPNB = 0;
    const ShroudEnds lower = { { 400, 35 }, { -400, -35 } };
    QCOMPARE(shroudsAtDeck(def), lower);
}

void tst_SailCpp::testMakeSail_data()
{
    QTest::addColumn<CSailDef>("def");

    QList<QPair<QString, CSailDef>> defs;
    defs.append(qMakePair(QString("default"), CSailDef()));

    const QDir dir(QFINDTESTDATA("../../test-cases"));
    const QFileInfoList files =
            dir.entryInfoList(QStringList("*.saildef"), QDir::Files, QDir::Name);
    QVERIFY(!files.isEmpty());
    for (const QFileInfo &file : files)
        defs.append(qMakePair(file.completeBaseName(), readSailDef(file.filePath())));

    for (const auto &item : defs) {
        CSailDef def = item.second;
        for (const auto &cut : cuts) {
            def.sailCut = cut.cut;
            QTest::newRow(qPrintable(item.first + " " + cut.name)) << def;
        }
        def.sailType = WING;
        QTest::newRow(qPrintable(item.first + " wing")) << def;
    }

    // The mitre layouts do not support all lug sails.
    for (const auto &item : lugSails()) {
        CSailDef def = item.second;
        for (const auto &cut : cuts) {
            if (cut.cut == MITRE || cut.cut == MITRE2)
                continue;
            def.sailCut = cut.cut;
            QTest::newRow(qPrintable(item.first + " " + cut.name)) << def;
        }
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

    // The side of a leech panel is almost straight, so its hem must not have a spike.
    def = CSailDef();
    def.sailCut = MITRE;
    def.clothW = 1300;
    def.seamW = 21;
    def.hemsW = 20;
    def.leechHemW = 32;
    def.footHemW = 11;
    def.rake = 200;
    def.luffL = 5687.5;
    def.luffR = 80;
    def.footL = 4961;
    def.footR = 80;
    def.leechL = 9453;
    def.leechR = 40;
    def.gaffL = 1300;
    def.gaffR = 20;
    def.gaffDeg = 9;
    QTest::newRow("mitre hem spike") << def;

    // The mitre meets the luff just below the head.
    def = CSailDef();
    def.sailCut = MITRE;
    def.rake = 150;
    def.luffL = 3000;
    def.luffR = 0;
    def.footL = 2400;
    def.footR = 70;
    def.leechL = 6580;
    def.leechR = -25;
    def.gaffL = 3600;
    def.gaffR = 70;
    def.gaffDeg = 50;
    QTest::newRow("mitre near head") << def;

    // The last panel is too wide for the cloth.
    def = CSailDef();
    def.sailType = JIB;
    def.sailCut = VERTICAL;
    def.LOA = 7500;
    def.foreI = 6225;
    def.foreJ = 1875;
    def.tackX = 100;
    def.tackY = 100;
    def.rake = 1292;
    def.luffL = 4483;
    def.luffR = -58;
    def.footL = 1165;
    def.footR = 86;
    def.leechL = 4348;
    def.leechR = 78;
    def.gaffL = 30;
    def.gaffR = 0;
    def.gaffDeg = 90;
    def.clothW = 1300;
    def.seamW = 7;
    def.hemsW = 27;
    def.leechHemW = 36;
    def.footHemW = 50;
    QTest::newRow("vertical jib") << def;

    // The foot round is deeper than the cloth.
    def.sailCut = MITRE2;
    def.LOA = 11100;
    def.foreI = 14541;
    def.foreJ = 3441;
    def.tackX = 50;
    def.tackY = 400;
    def.rake = 2580;
    def.luffL = 11206;
    def.luffR = -67;
    def.footL = 8292;
    def.footR = 737;
    def.leechL = 9973;
    def.leechR = -260;
    def.gaffL = 15;
    def.clothW = 600;
    def.seamW = 5;
    def.hemsW = 21;
    def.leechHemW = 10;
    def.footHemW = 33;
    QTest::newRow("mitre2 deep foot round") << def;

    // The foot is almost aligned with the line between its centre and the head.
    def = CSailDef();
    def.sailType = JIB;
    def.sailCut = RADIAL;
    def.LOA = 8300;
    def.foreI = 9628;
    def.foreJ = 2822;
    def.tackX = 0;
    def.tackY = 800;
    def.rake = 2424;
    def.luffL = 8619;
    def.luffR = -146;
    def.footL = 2154;
    def.footR = 129;
    def.leechL = 6550;
    def.leechR = 124;
    def.gaffL = 80;
    def.gaffR = 0;
    def.gaffDeg = 90;
    def.clothW = 800;
    def.seamW = 18;
    def.hemsW = 19;
    def.leechHemW = 13;
    def.footHemW = 47;
    QTest::newRow("radial steep foot") << def;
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
        // The first panel of some wings is open.
        QVERIFY2(def.sailType == WING || cornerGap(sail[i]) < 0.01,
                 qPrintable(
                         QString("3D panel %1 has a gap of %2 mm").arg(i).arg(cornerGap(sail[i]))));
        QVERIFY2(isFinite(flat[i]), qPrintable(QString("flat panel %1").arg(i)));
        QVERIFY2(isFinite(disp[i]), qPrintable(QString("display panel %1").arg(i)));
    }

    compareLayout(def, flat);

    // The sections of a radial sail must fit together without bulging at the seams.
    if (def.sailCut == RADIAL && def.sailType != WING) {
        const real error = crossSeamError(sail, flat);
        QEXPECT_FAIL("expedition lug radial", "The seams bulge by 1 mm", Continue);
        QEXPECT_FAIL("long gaff lug radial", "The seams bulge by 2 mm", Continue);
        QVERIFY2(error < 0.3,
                 qPrintable(QString("the flat panels are off by %1 degrees at a cross seam")
                                    .arg(error)));
    }

    // Whatever the cut, the panels must cover the whole sail without overlapping.
    if (def.sailType != WING) {
        CSailDef reference = def;
        reference.sailCut = HORIZONTAL;
        const real expected = projectedArea(CSailWorker(reference).makeSail(flat, disp));
        const real actual = projectedArea(sail);
        QVERIFY2(std::fabs(actual - expected) < 0.01 * expected,
                 qPrintable(QString("area is %1 m2 instead of %2 m2")
                                    .arg(actual * 1e-6)
                                    .arg(expected * 1e-6)));
    }
}

void tst_SailCpp::testOpenFilter()
{
    QCOMPARE(openFilter({ sailDocument, hullDocument }),
             QString("Sailcut CAD files (*.saildef *.hulldef)"));
}

void tst_SailCpp::testPanelOutline()
{
    const CPoint3d bottomLeft(0, 0, 0), topLeft(0, 1, 0), topRight(2, 1, 0), bottomRight(2, 0, 0);

    CPanel panel;
    panel.left.fill(bottomLeft, topLeft);
    panel.top.fill(topLeft, topRight);
    panel.right.fill(bottomRight, topRight);
    panel.bottom.fill(bottomLeft, bottomRight);

    // Each side starts at the corner where the previous one ended.
    const std::vector<CPoint3d> outline = panel.outline();
    size_t start = 0;
    QCOMPARE(outline[start], bottomLeft);
    start += panel.left.size();
    QCOMPARE(outline[start], topLeft);
    start += panel.top.size();
    QCOMPARE(outline[start], topRight);
    start += panel.right.size();
    QCOMPARE(outline[start], bottomRight);
    QCOMPARE(outline.back(), bottomLeft);
}

/** Checks that we report a read error if a file does not hold the expected document.
 */
void tst_SailCpp::testReadInvalidDocument()
{
    const QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString filename = temp.filePath("test.saildef");

    writeFile(filename, "This is not XML.");
    QVERIFY_THROWS_EXCEPTION(read_error, readSailDef(filename));

    // This is a valid document, but of another type.
    writeFile(filename, toXml(CHullDef()));
    QVERIFY_THROWS_EXCEPTION(read_error, readSailDef(filename));

    // We can still use panels if we do not know their type.
    QByteArray panels = toXml(CPanelGroup());
    QVERIFY(panels.contains("\"SAIL\""));
    writeFile(filename, panels.replace("\"SAIL\"", "\"UNKNOWN\""));
    QCOMPARE(readPanelGroup(filename).type, SAIL);
}

void tst_SailCpp::testRadialLayoutError_data()
{
    QTest::addColumn<uint>("sections");
    QTest::addColumn<uint>("gores");
    QTest::addColumn<uint>("luffGores");
    QTest::addColumn<real>("clothW");

    const CSailDef def;
    QTest::newRow("no section") << 0u << def.nbGores << def.nbLuffGores << def.clothW;
    QTest::newRow("too many sections") << 10u << def.nbGores << def.nbLuffGores << def.clothW;
    QTest::newRow("no gore") << def.nbSections << 0u << 0u << def.clothW;
    QTest::newRow("too many gores") << def.nbSections << 60u << 30u << def.clothW;
    QTest::newRow("huge number of gores")
            << def.nbSections << std::numeric_limits<uint>::max() << def.nbLuffGores << def.clothW;
    QTest::newRow("only luff gores") << def.nbSections << 5u << 5u << def.clothW;
    QTest::newRow("more luff gores than gores") << def.nbSections << 5u << 6u << def.clothW;
    QTest::newRow("no room for the foot") << def.nbSections << 40u << 10u << def.clothW;
    QTest::newRow("narrow cloth") << def.nbSections << def.nbGores << def.nbLuffGores << real(10);
    QTest::newRow("no cloth") << def.nbSections << def.nbGores << def.nbLuffGores << real(0);
}

/** Checks that we report an error if the panels of a radial cut sail cannot be laid out.
 */
void tst_SailCpp::testRadialLayoutError()
{
    QFETCH(uint, sections);
    QFETCH(uint, gores);
    QFETCH(uint, luffGores);
    QFETCH(real, clothW);

    CSailDef def;
    def.sailCut = RADIAL;
    def.nbSections = sections;
    def.nbGores = gores;
    def.nbLuffGores = luffGores;
    def.clothW = clothW;
    QVERIFY_THROWS_EXCEPTION(layout_error, CSailWorker(def).makeSail());
}

/** Checks that the panels of a radial cut sail fit the cloth.
 */
void tst_SailCpp::testRadialWidth()
{
    CSailDef def;
    def.sailCut = RADIAL;
    for (const real clothW : { 600, 700, 800 }) {
        def.clothW = clothW;
        CPanelGroup flat, disp;
        CSailWorker(def).makeSail(flat, disp);
        for (const CPanel &panel : flat)
            QVERIFY(panel.boundingRect().height() <= clothW);
    }

    // Most panels cannot fit the narrowest cloth we accept, do not exceed the maximum number.
    def.clothW = def.leechL / 100 + 1;
    QVERIFY(CSailWorker(def).makeSail().size() <= 210);
}

void tst_SailCpp::testReadWriteFile()
{
    const QTemporaryDir temp;
    QVERIFY(temp.isValid());

    // The data is not altered, and a shorter content fully replaces a longer one.
    const QString filename = temp.filePath("test.bin");
    for (const QByteArray &data :
         { QByteArray("first\r\nsecond\n\0third", 20), QByteArray("short"), QByteArray() }) {
        writeFile(filename, data);
        QCOMPARE(readFile(filename), data);
    }

    QVERIFY_THROWS_EXCEPTION(read_error, readFile(temp.filePath("missing.bin")));
    QVERIFY_THROWS_EXCEPTION(write_error, writeFile(temp.filePath("missing/test.bin"), "data"));
}

void tst_SailCpp::testRotateNormalized()
{
    // The result is a unit vector, rotated anti-clockwise.
    const struct
    {
        real angle;
        CVector3d input;
        CVector3d expected;
    } tests[] = {
        { 0, CVector3d(5000, 0, 0), CVector3d(1, 0, 0) },
        { M_PI / 2, CVector3d(5000, 0, 0), CVector3d(0, 1, 0) },
        { M_PI / 2, CVector3d(0, 5000, 0), CVector3d(-1, 0, 0) },
        { M_PI / 6, CVector3d(5000, 0, 0), CVector3d(std::sqrt(3) / 2, 0.5, 0) },
        { -M_PI / 6, CVector3d(5000, 0, 0), CVector3d(std::sqrt(3) / 2, -0.5, 0) },
    };
    for (const auto &test : tests)
        QVERIFY(qFuzzyCompare(rotateNormalized(test.angle, test.input), test.expected));
}

void tst_SailCpp::testSailWidth_data()
{
    QTest::addColumn<real>("height");

    QTest::newRow("25%") << real(0.25);
    QTest::newRow("50%") << real(0.5);
    QTest::newRow("75%") << real(0.75);
}

void tst_SailCpp::testSailWidth()
{
    QFETCH(real, height);

    // The sail is flat and turns around a vertical luff, so distances are easy to calculate.
    CSailDef def;
    def.footR = def.gaffR = def.leechR = def.luffR = 0;
    def.mould.profile.assign(3, CProfile(0, 0, 0));
    def.rake = 0;
    def.sheetDeg = 10;
    def.twistDeg = 0;
    CSailWorker worker(def);

    const CVector3d luff = worker.head - worker.tack;
    const CPoint3d leechPoint = worker.clew + CVector3d(worker.peak - worker.clew) * height;
    const CPoint3d luffPoint = worker.tack + luff * height;
    const CVector3d luffNormal = rotateNormalized(M_PI / 2, luff);
    const real distanceToLuff =
            std::fabs(CVector3d::dotProduct(leechPoint - worker.tack, luffNormal));

    QVERIFY(std::fabs(worker.IRCwidth(height) - distanceToLuff) < 0.1);
    QVERIFY(std::fabs(worker.SailWidth(height) - CVector3d(leechPoint - luffPoint).length()) < 0.1);
}

/** Checks that the existing file is left untouched if saving fails.
 */
void tst_SailCpp::testSaveError()
{
#ifdef Q_OS_UNIX
    const QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString filename = temp.filePath("test.saildef");

    CSailDef def;
    def.sailID = "original";
    writeFile(filename, toXml(def));

    // Limit the size of files to simulate a full disk.
    struct rlimit limit;
    QCOMPARE(getrlimit(RLIMIT_FSIZE, &limit), 0);
    struct rlimit lowered = limit;
    lowered.rlim_cur = 1024 * 1024;
    const auto handler = std::signal(SIGXFSZ, SIG_IGN);
    QCOMPARE(setrlimit(RLIMIT_FSIZE, &lowered), 0);

    bool failed = false;
    def.sailID = std::string(2 * lowered.rlim_cur, 'x');
    try {
        writeFile(filename, toXml(def));
    } catch (write_error const &) {
        failed = true;
    }

    // Restore the limit before checking anything, as a failure leaves the function.
    QCOMPARE(setrlimit(RLIMIT_FSIZE, &limit), 0);
    std::signal(SIGXFSZ, handler);

    QVERIFY(failed);
    QCOMPARE(readSailDef(filename).sailID, std::string("original"));
    QCOMPARE(QDir(temp.path()).entryList(QDir::Files), QStringList("test.saildef"));
#else
    QSKIP("This platform cannot limit the size of files.");
#endif
}

/** Checks that we can save to an existing file, even if we cannot create new ones.
 */
void tst_SailCpp::testSaveReadOnlyDirectory()
{
#ifdef Q_OS_UNIX
    const QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString filename = temp.filePath("test.bin");
    writeFile(filename, "original");

    const QFile::Permissions readOnly = QFile::ReadOwner | QFile::ExeOwner;
    QVERIFY(QFile::setPermissions(temp.path(), readOnly));
    bool failed = false;
    try {
        writeFile(filename, "new");
    } catch (write_error const &) {
        failed = true;
    }

    // Otherwise the directory cannot be removed.
    QVERIFY(QFile::setPermissions(temp.path(), readOnly | QFile::WriteOwner));

    QVERIFY(!failed);
    QCOMPARE(readFile(filename), QByteArray("new"));
#else
    QSKIP("This platform does not have read-only directories.");
#endif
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
    QCOMPARE(Atriangle3d(CPoint3d(1000, 0, 0), CPoint3d(0, 1000, 0), CPoint3d(0, 0, 1000)),
             M_PI / 3);

    // Flat.
    const CPoint3d start(0, 0, 0), middle(0, 0, 1000), end(0, 0, 3000);
    QCOMPARE(Atriangle3d(middle, start, end), M_PI);
    QCOMPARE(Atriangle3d(start, middle, end), 0.0);
    QCOMPARE(Atriangle3d(end, start, middle), 0.0);
}

void tst_SailCpp::testTriangles_data()
{
    QTest::addColumn<CPoint3d>("leftMiddle");
    QTest::addColumn<CPoint3d>("rightMiddle");
    QTest::addColumn<CPoint3d>("topRight");

    QTest::newRow("straight sides")
            << CPoint3d(0, 450) << CPoint3d(2000, 450) << CPoint3d(2000, 900);
    QTest::newRow("round sides") << CPoint3d(-100, 450) << CPoint3d(2100, 450)
                                 << CPoint3d(2000, 900);
    QTest::newRow("hollow sides") << CPoint3d(100, 450) << CPoint3d(1900, 450)
                                  << CPoint3d(2000, 900);
    QTest::newRow("pointed, hollow side")
            << CPoint3d(0, 450) << CPoint3d(900, 450) << CPoint3d(1, 900);
}

/** Checks that the triangles cover the panel exactly once and face the same way.
 */
void tst_SailCpp::testTriangles()
{
    QFETCH(CPoint3d, leftMiddle);
    QFETCH(CPoint3d, rightMiddle);
    QFETCH(CPoint3d, topRight);

    CPanel panel;
    panel.left.fill(CPoint3d(0, 0), leftMiddle, CPoint3d(0, 900));
    panel.right.fill(CPoint3d(2000, 0), rightMiddle, topRight);
    panel.bottom.fill(panel.left.front(), panel.right.front());
    panel.top.fill(panel.left.back(), panel.right.back());

    real area = 0;
    for (const CTriangle &triangle : panel.triangles()) {
        const real z =
                CVector3d::crossProduct(triangle[1] - triangle[0], triangle[2] - triangle[0]).z();
        QVERIFY(z > 0);
        area += z / 2;
    }
    QCOMPARE(area, projectedArea(panel));

    // A panel which is reduced to a point has no triangles.
    QVERIFY(CPanel().triangles().empty());
}

void tst_SailCpp::testTxt()
{
    CPanelGroup sail(2);
    sail.title = "My sail";

    const QByteArray txt = toTxt(sail);
    QVERIFY(txt.startsWith("My sail\r\n===== CPanel : 0 ====\r\n"));
    QCOMPARE(txt.count("===== CPanel : "), 2);
}

/** Checks the second half of a wing, including with the narrowest cloth we accept.
 */
void tst_SailCpp::testWing()
{
    CSailDef def;
    def.sailType = WING;
    for (const real clothW : { def.clothW, def.leechL / 100 + 1 }) {
        def.clothW = clothW;
        CPanelGroup flat, disp;
        const CPanelGroup sail = CSailWorker(def).makeSail(flat, disp);
        QVERIFY(sail.size() % 2 == 0);
        QCOMPARE(flat.size(), sail.size());
        QCOMPARE(disp.size(), sail.size());

        const size_t half = sail.size() / 2;
        CPanelGroup first, second;
        for (size_t i = 0; i < half; i++) {
            const CPoint3d point = sail[i].left.front();
            QCOMPARE(sail[half + i].left.front(), CPoint3d(point.x(), -point.y(), point.z()));
            first.push_back(disp[i]);
            second.push_back(disp[half + i]);
        }

        // The developed halves must not overlap.
        QVERIFY(second.boundingRect().min.y() > first.boundingRect().max.y());
    }
}

/** Checks that the files which are written can be opened.
 */
void tst_SailCpp::testXml()
{
    const QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString filename = temp.filePath("test.panel3d");

    const CPanelGroup sail = CSailWorker(CSailDef()).makeSail();
    writeFile(filename, toXml(sail));
    const CPanelGroup opened = readPanelGroup(filename);
    QCOMPARE(opened.title, sail.title);
    QCOMPARE(opened.size(), sail.size());
    QCOMPARE(toXml(opened), toXml(sail));

    CBoatElement element;
    element.type = SAILDEF;
    element.filename = "main.saildef";
    CBoatDef boat;
    boat.push_back(element);
    writeFile(filename, toXml(boat));
    QCOMPARE(readBoatDef(filename).size(), boat.size());
    QCOMPARE(toXml(readBoatDef(filename)), toXml(boat));

    // The name of the mast chord has a typo in files.
    CRigDef rig;
    rig.MChord = 150;
    writeFile(filename, toXml(rig));
    QVERIFY(toXml(rig).contains("name=\"MCord\""));
    QCOMPARE(readRigDef(filename).MChord, rig.MChord);
    QCOMPARE(toXml(readRigDef(filename)), toXml(rig));

    CPrefs prefs;
    prefs.language = "fr";
    prefs.mruDocuments.push_back("main.saildef");
    writeFile(filename, toXml(prefs));
    QCOMPARE(readPrefs(filename).language, prefs.language);
    QCOMPARE(readPrefs(filename).mruDocuments, prefs.mruDocuments);
}

QTEST_GUILESS_MAIN(tst_SailCpp)
#include "tst_sailcpp.moc"
