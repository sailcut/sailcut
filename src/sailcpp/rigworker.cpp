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
#include <stdexcept>

#include "rigworker.h"
#include "sailcalc.h"

/** Adds a shroud on each side of a rig.
 *
 * @param rig the rig
 * @param bottom the point of the central plane at the height of the bottom of the shrouds
 * @param bottomDistance the distance from this point to the bottom of each shroud
 * @param top the point of the central plane at the height of the top of the shrouds
 * @param topDistance the distance from this point to the top of each shroud
 * @param width the width of the shrouds
 */
static void addShrouds(CPanelGroup &rig, const CPoint3d &bottom, real bottomDistance,
                       const CPoint3d &top, real topDistance, real width)
{
    const CVector3d halfWidth(width / 2, 0, 0);
    for (int side : { 1, -1 }) {
        const CPoint3d start = bottom + CVector3d(0, 0, side * bottomDistance);
        const CPoint3d end = top + CVector3d(0, 0, side * topDistance);

        CPanel shroud;
        shroud.bottom.fill(start + halfWidth, end + halfWidth);
        shroud.top.fill(start - halfWidth, end - halfWidth);
        shroud.left.fill(shroud.bottom.front(), shroud.top.front());
        shroud.right.fill(shroud.bottom.back(), shroud.top.back());
        rig.push_back(shroud);
    }
}

/** The constructor does some preliminary calculations to set
 *  internal variables.
 */
CRigWorker::CRigWorker(const CRigDef &d) : CRigDef(d) { }

/** Creates the rig.
 *
 * @return CPanelGroup
 * @throws an exception if there are too many spreaders.
 */
CPanelGroup CRigWorker::makeRig() const
{
    if (SPNB > 3)
        throw std::runtime_error("too many spreaders");

    CPoint3d p0, p1, p2;
    CVector3d v1(1, 0, 0), vm(0, 1, 0);
    CPanel mast1, mast2; // half mast section
    unsigned int i = 0, j = 0;
    //unsigned int npl = mast1.left.size();   // number of right/left points
    unsigned int npb = mast1.bottom.size(); // number of bottom/top points
    real h = 0, chord;

    CPanelGroup rig;
    rig.type = RIG; // used for color scheme in saildispgl
    rig.title = rigID;

    // add mast //
    chord = MChord / 2;
    // Straight mast chord vector.
    vm = CVector3d(MRakeM, MHeight, 0);

    // base section of mast
    h = 0;
    p0 = mastCenter(h);
    for (j = 0; j < npb; j++) {
        v1 = CVector3d(cos(M_PI * real(j) / (npb - 1)), 0, sin(M_PI * real(j) / (npb - 1)));
        v1.setZ(v1.z() * MWidth / MChord);
        mast1.top[j] = p0 + chord * v1;
        mast2.top[j] = p0 - chord * v1;
    }

    // all other sections of mast
    for (i = 1; i <= 20; i++) {
        // top of current section
        h = real(i) * MHeight / 20;
        p2 = mastCenter(h);

        for (j = 0; j < npb; j++) {
            v1 = CVector3d(cos(M_PI * real(j) / (npb - 1)), 0, sin(M_PI * real(j) / (npb - 1)));
            v1.setZ(v1.z() * MWidth / MChord);
            mast1.bottom[j] = mast1.top[j];
            mast2.bottom[j] = mast2.top[j];
            mast1.top[j] = p2 + chord * v1;
            mast2.top[j] = p2 - chord * v1;
        }
        mast1.left.fill(mast1.bottom[0], mast1.top[0]);
        mast1.right.fill(mast1.bottom[npb - 1], mast1.top[npb - 1]);

        mast2.left.fill(mast2.bottom[0], mast2.top[0]);
        mast2.right.fill(mast2.bottom[npb - 1], mast2.top[npb - 1]);
        // add mast panel to rig
        rig.push_back(mast1);
        rig.push_back(mast2);
    }

    // add spreaders //
    chord = MChord / 6;
    for (i = 1; i <= SPNB; i++) {
        p2 = mastCenter(SPH[i]);
        //printf ("P2 x= %f, y= %f \n", p2.x(), p2.y());
        for (j = 0; j < npb; j++) {
            v1 = CVector3d(cos(M_PI * real(j) / (npb - 1)), sin(M_PI * real(j) / (npb - 1)), 0);
            v1.setY(v1.y() / 2);
            mast1.bottom[j] = p2 + chord * v1;
            mast1.bottom[j] = mast1.bottom[j] + CVector3d(0, 0, -SPW[i]);
            mast1.top[j] = mast1.bottom[j] + CVector3d(0, 0, 2 * SPW[i]);
        }
        mast1.left.fill(mast1.bottom[0], mast1.top[0]);
        mast1.right.fill(mast1.bottom[npb - 1], mast1.top[npb - 1]);

        rig.push_back(mast1);

        // make symetrical by rotation
        mast1 = mast1.rotated(p2, M_PI, ZAXIS);

        rig.push_back(mast1);
    }

    // Add the shrouds, starting from the centre of the mast base.
    const real shroudWidth = MChord / 6;
    p1 = p0;

    for (i = 1; i <= SPNB; i++) {
        p2 = mastCenter(SPH[i]);

        // Shrouds start at the tip of the spreaders below, except at the deck.
        const real innerBase = (i == 1) ? LSB : SPW[i - 1];
        const real outerBase = (i == 1) ? CSB : SPW[i - 1];

        // The inner shrouds go to the mast, the outer ones to the tip of the spreaders.
        addShrouds(rig, p1, innerBase, p2, MWidth / 2, shroudWidth);
        addShrouds(rig, p1, outerBase, p2, SPW[i], shroudWidth);

        p1 = p2;
    }

    // Add the top of the cap shrouds, which are the only ones if there are no spreaders.
    const real capBase = (SPNB == 0) ? LSB : SPW[SPNB];
    addShrouds(rig, p1, capBase, mastCenter(CSH), MWidth / 2, shroudWidth);

    return rig;
}

/** Routine for computing the 3D point at center of mast
 *  at a given height
 */
CPoint3d CRigWorker::mastCenter(const real &HM) const
{
    CPoint3d p0, p1;
    CVector3d vm;
    real chord = MChord / 2;

    // Straight mast chord vector.
    vm = CVector3d(MRakeM, MHeight, 0);
    // upright mast base centre point
    p0 = CPoint3d(foreJ + chord, 0, 0);
    // base centre point offset by rake
    p0 = p0 + CVector3d(-(MRakeM * foreI / MHeight), 0, 0);

    real h = HM / MHeight;
    if (h < 0)
        h = 0;
    if (h > 1)
        h = 1;

    // round
    real round = MRnd * RoundP(h, MRndPos);
    // printf ("i= %d, MRnd = %f \n", i, round);

    // straight mast section center point
    p1 = p0 + HM * vm.normalized();

    // displace center point of section by round
    p1 = p1 + rotateNormalized(M_PI / 2, vm) * round;
    //
    return p1;
}
