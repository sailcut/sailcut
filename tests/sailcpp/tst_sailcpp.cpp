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

#include <QObject>
#include <QtTest>

#include "geocpp/geocpp.h"
#include "sailcpp/panel.h"
#include "sailcpp/sailcalc.h"

class tst_SailCpp : public QObject
{
    Q_OBJECT

private slots:
    void testSide();
    void testTriangle();
    void testTriangle3d();
};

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

    // 2 points
    side.push_back(CPoint3d(2, 3, 4));
    QCOMPARE(side.left(), 1);
    QCOMPARE(side.bottom(), 2);

    // 2 points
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

QTEST_MAIN(tst_SailCpp)
#include "tst_sailcpp.moc"
