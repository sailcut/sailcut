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

#include <cstdlib>
#include <ctime>

#include <QObject>
#include <QtTest>

#include "geocpp/geocpp.h"

/** Outputs a CMatrix to a stream.
 */
std::ostream &operator<<(std::ostream &o, const CMatrix &m)
{
    o << "[";
    for (size_t i = 0; i < m.rows(); ++i) {
        for (size_t j = 0; j < m.columns(); ++j)
            o << m(i, j);
        if (i != m.rows() - 1)
            o << std::endl;
    }
    o << "]";
    return o;
}

class tst_GeoCpp : public QObject
{
    Q_OBJECT

private slots:
    void testVector();
    void testVectorFuzzyCompare();
    void testVectorProducts();
    void testMatrix4x4();
    void testRect();
    void testRectExpandToRatio();
    void testRectJoin();
    void testSubSpace();
    void testSubSpaceIntersectionPoint();
};

void tst_GeoCpp::testVector()
{
    CVector3d u3(1, 2, 3);
    CVector3d v3(5, 8, 9);
    QCOMPARE(u3, CVector3d(1, 2, 3));
    //QCOMPARE(u3.length(), 3.74166);
    QCOMPARE(u3.x(), 1.0);
    QCOMPARE(u3.y(), 2.0);
    QCOMPARE(u3.z(), 3.0);

    u3.setX(5);
    QCOMPARE(u3, CVector3d(5, 2, 3));
    QCOMPARE(u3.x(), 5.0);
    QCOMPARE(u3.y(), 2.0);
    QCOMPARE(u3.z(), 3.0);

    QCOMPARE(v3, CVector3d(5, 8, 9));
    QCOMPARE(-v3, CVector3d(-5, -8, -9));
    QCOMPARE(u3 + v3, CVector3d(10, 10, 12));
    QCOMPARE(u3 - v3, CVector3d(0, -6, -6));
    QCOMPARE(u3 * 2, CVector3d(10, 4, 6));
    QCOMPARE(2 * u3, CVector3d(10, 4, 6));

    u3[2] = 456;
    QCOMPARE(u3, CVector3d(5, 2, 456));
    QCOMPARE(u3.x(), 5.0);
    QCOMPARE(u3.y(), 2.0);
    QCOMPARE(u3.z(), 456.0);
}

void tst_GeoCpp::testVectorFuzzyCompare()
{
    // Rounding errors are ignored.
    const CPoint3d p(1000, 4300, 0);
    QVERIFY(qFuzzyCompare(p, p));
    QVERIFY(qFuzzyCompare(p, p + CVector3d(1e-9, -1e-9, 1e-9)));

    // A micron is a real difference, whatever the axis.
    QVERIFY(!qFuzzyCompare(p, p + CVector3d(1e-3, 0, 0)));
    QVERIFY(!qFuzzyCompare(p, p - CVector3d(0, 1e-3, 0)));
    QVERIFY(!qFuzzyCompare(p, p + CVector3d(0, 0, 1e-3)));
}

void tst_GeoCpp::testVectorProducts()
{
    const CVector3d x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
    QCOMPARE(CVector3d::crossProduct(x, y), z);
    QCOMPARE(CVector3d::crossProduct(y, z), x);
    QCOMPARE(CVector3d::crossProduct(z, x), y);
    QCOMPARE(CVector3d::crossProduct(y, x), -z);
    QCOMPARE(CVector3d::crossProduct(x, x), CVector3d(0, 0, 0));
    QCOMPARE(CVector3d::crossProduct(CVector3d(1, 2, 3), CVector3d(5, 8, 9)), CVector3d(-6, 6, -2));

    QCOMPARE(CVector3d::dotProduct(x, x), 1.0);
    QCOMPARE(CVector3d::dotProduct(x, y), 0.0);
    QCOMPARE(CVector3d::dotProduct(CVector3d(1, 2, 3), CVector3d(5, 8, 9)), 48.0);

    QCOMPARE(CVector3d(3000, 4000, 12000).length(), 13000.0);
    QVERIFY(qFuzzyCompare(CVector3d(3000, 4000, 12000).normalized(),
                          CVector3d(3.0 / 13, 4.0 / 13, 12.0 / 13)));
    QCOMPARE(CVector3d(0, 0, 0).normalized(), CVector3d(0, 0, 0));
}

void tst_GeoCpp::testMatrix4x4()
{
    const CPoint3d p(1000, 2000, 3000);

    // Identity.
    QCOMPARE(CMatrix4x4() * p, p);

    // Translation.
    CMatrix4x4 t;
    t.translate(CVector3d(10, 20, 30));
    QCOMPARE(t * p, CPoint3d(1010, 2020, 3030));

    // Rotation by a quarter turn around each axis.
    CMatrix4x4 rx, ry, rz;
    rx.rotate(M_PI / 2, CVector3d(1, 0, 0));
    ry.rotate(M_PI / 2, CVector3d(0, 1, 0));
    rz.rotate(M_PI / 2, CVector3d(0, 0, 1));
    QVERIFY(qFuzzyCompare(rx * p, CPoint3d(1000, -3000, 2000)));
    QVERIFY(qFuzzyCompare(ry * p, CPoint3d(3000, 2000, -1000)));
    QVERIFY(qFuzzyCompare(rz * p, CPoint3d(-2000, 1000, 3000)));

    // The last operation is applied first.
    CMatrix4x4 around;
    around.translate(p);
    around.rotate(M_PI / 2, CVector3d(0, 0, 1));
    around.translate(-p);
    QVERIFY(qFuzzyCompare(around * p, p));
    QVERIFY(qFuzzyCompare(around * CPoint3d(1500, 2000, 3000), CPoint3d(1000, 2500, 3000)));

    // Rotation by an arbitrary angle, less accurate as matrices are
    // multiplied using single precision.
    CMatrix4x4 r30;
    r30.rotate(M_PI / 6, CVector3d(0, 0, 1));
    QVERIFY((r30 * CPoint3d(10000, 0, 0) - CPoint3d(10000 * cos(M_PI / 6), 5000, 0)).length()
            < 1e-2);
}

void tst_GeoCpp::testRectExpandToRatio()
{
    const CRect3d r(CPoint3d(0, 0, 0), CPoint3d(2000, 1000, 0));

    // Same ratio.
    QCOMPARE(r.expandToRatio(2).min, r.min);
    QCOMPARE(r.expandToRatio(2).max, r.max);

    // Taller.
    QCOMPARE(r.expandToRatio(1).min, CPoint3d(0, -500, 0));
    QCOMPARE(r.expandToRatio(1).max, CPoint3d(2000, 1500, 0));

    // Wider.
    QCOMPARE(r.expandToRatio(4).min, CPoint3d(-1000, 0, 0));
    QCOMPARE(r.expandToRatio(4).max, CPoint3d(3000, 1000, 0));

    // Empty.
    QCOMPARE(CRect3d().expandToRatio(2).width(), 0.0);
    QCOMPARE(CRect3d().expandToRatio(2).height(), 0.0);
}

void tst_GeoCpp::testRectJoin()
{
    const CRect3d r1(CPoint3d(0, 0, 0), CPoint3d(10, 10, 10));
    const CRect3d r2(CPoint3d(-5, 2, 3), CPoint3d(4, 15, 6));

    const CRect3d joined = r1.join(r2);
    QCOMPARE(joined.min, CPoint3d(-5, 0, 0));
    QCOMPARE(joined.max, CPoint3d(10, 15, 10));

    QCOMPARE(r2.join(r1).min, joined.min);
    QCOMPARE(r2.join(r1).max, joined.max);

    const CRect3d moved = r1 + CVector3d(1, 2, 3);
    QCOMPARE(moved.min, CPoint3d(1, 2, 3));
    QCOMPARE(moved.max, CPoint3d(11, 12, 13));
}

void tst_GeoCpp::testRect()
{
    CRect3d r(CPoint3d(-2, -2, -2), CPoint3d(1, 1, 1));
    QCOMPARE(r.min, CPoint3d(-2, -2, -2));
    QCOMPARE(r.max, CPoint3d(1, 1, 1));
    QCOMPARE(r.center(), CPoint3d(-0.5, -0.5, -0.5));
    QCOMPARE(r.height(), 3.0);
    QCOMPARE(r.width(), 3.0);

    CRect3d r2 = r * 3;
    QCOMPARE(r2.min, CPoint3d(-5, -5, -5));
    QCOMPARE(r2.max, CPoint3d(4, 4, 4));
    QCOMPARE(r2.center(), CPoint3d(-0.5, -0.5, -0.5));
    QCOMPARE(r2.height(), 9.0);
    QCOMPARE(r2.width(), 9.0);
}

void tst_GeoCpp::testSubSpace(void)
{
    const CSubSpace L3A = CSubSpace::line(CPoint3d(0, 0, 1), CVector3d(1, 1, 0));
    const CSubSpace L3B = CSubSpace::line(CPoint3d(0, 0, 0), CVector3d(1, 1, 1));
    const CSubSpace P3A =
            CSubSpace::plane(CPoint3d(2, 3, 7), CVector3d(1, 0, 5), CVector3d(0, 1, 0));
    const CSubSpace P3B =
            CSubSpace::plane(CPoint3d(4, -5, 1), CVector3d(-3, 0, 1), CVector3d(0, 1, 0));
    const CPoint3d p3(2, 2, 2), q3(2, 1, 2), r3(4, 5, 7), s3(2, 2, 1);

    CSubSpace h;

    // Lines.
    QCOMPARE(L3A.contains(p3), false);
    QCOMPARE(L3A.contains(s3), true);

    QCOMPARE(L3B.contains(p3), true);
    QCOMPARE(L3B.contains(q3), false);

    // Planes.
    QCOMPARE(P3A.contains(p3), false);
    QCOMPARE(P3A.contains(r3), false);

    QCOMPARE(P3B.contains(p3), false);
    QCOMPARE(P3B.contains(r3), false);

    // Line / line intersection.
    h = L3A.intersect(L3B);
    QCOMPARE(h.getdim(), 0);
    QCOMPARE(L3A.contains(h.getp()), true);
    QCOMPARE(L3B.contains(h.getp()), true);

    // Plane / plane intersection.
    h = P3A.intersect(P3B);
    QCOMPARE(h.getdim(), 1);
    QCOMPARE(P3A.contains(h.getp()), true);
    QCOMPARE(P3B.contains(h.getp()), true);

    // Plane / line intersection.
    h = P3A.intersect(L3A);
    QCOMPARE(h.getdim(), 0);
    QCOMPARE(P3A.contains(h.getp()), true);
    QCOMPARE(L3A.contains(h.getp()), true);

    // Line / plane intersection.
    h = L3A.intersect(P3A);
    QCOMPARE(h.getdim(), 0);
    QCOMPARE(P3A.contains(h.getp()), true);
    QCOMPARE(L3A.contains(h.getp()), true);
}

void tst_GeoCpp::testSubSpaceIntersectionPoint()
{
    // Typical luff, foot and leech.
    const CPoint3d tack(1000, 500, 0), head(1800, 12500, 0), clew(5200, 900, 0);
    const CSubSpace luff = CSubSpace::line(tack, head - tack);
    const CSubSpace foot = CSubSpace::line(clew, tack - clew);
    const CSubSpace leech = CSubSpace::line(head, clew - head);

    QVERIFY(qFuzzyCompare(luff.intersectionPoint(foot, "foot"), tack));
    QVERIFY(qFuzzyCompare(luff.intersectionPoint(leech, "leech"), head));
    QVERIFY(qFuzzyCompare(foot.intersectionPoint(leech, "leech"), clew));

    // Parallel lines.
    const CSubSpace parallel = CSubSpace::line(clew, head - tack);
    QCOMPARE(luff.intersect(parallel).getdim(), -1);
    QVERIFY_THROWS_EXCEPTION(std::runtime_error, luff.intersectionPoint(parallel, "parallel"));

    // Identical lines.
    QCOMPARE(luff.intersect(luff).getdim(), 1);
    QVERIFY_THROWS_EXCEPTION(std::runtime_error, luff.intersectionPoint(luff, "itself"));

    // Lines which do not cross.
    const CSubSpace above = CSubSpace::line(tack + CVector3d(0, 0, 100), clew - tack);
    QCOMPARE(luff.intersect(above).getdim(), -1);

    // The order should not matter.
    QCOMPARE(parallel.intersect(luff).getdim(), -1);
    QCOMPARE(above.intersect(luff).getdim(), -1);

    // A line needs a direction.
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, CSubSpace::line(tack, CVector3d(0, 0, 0)));
}

QTEST_MAIN(tst_GeoCpp)
#include "tst_geocpp.moc"
