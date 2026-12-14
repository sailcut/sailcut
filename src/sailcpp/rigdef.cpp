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

#include "rigdef.h"


/** Constructs a CRigDef object from the default rig parameters.
 *
 */
CRigDef::CRigDef()
{
    // default values for member variables are set here
    rigID = "Test rig 1";
    foreI  = 6500;    // height of fore triangle
    foreJ  = 2000;    // base of fore triangle
    MHeight = 8000;   // mast height
    MChord = 140;
    MWidth = 70;
    MRakeM = 220;
    MRakeD = radiansToDegrees(atan2(MRakeM, MHeight));
    MBase = foreJ - MRakeM * (foreI/MHeight);
    MRnd = 110;
    MRndPos = 50;

    CSH = 7000;     // cap shroud height
    CSB = 500;
    LSB = 400;
    SPNB = 3;       // number of spreaders
    SPH[0] = 0;
    SPW[0] = CSB;
    SPH[1] = 1800;
    SPW[1] = CSB;
    SPH[2] = 3600;
    SPW[2] = CSB -50;
    SPH[3] = 5400;
    SPW[3] = CSB -200;

    BAD = 750;      // height of boom
    //MStack = CVector3d(2100, 750 , 0);
    HAD = 7000;
    //MShead = CVector3d(2200, 7000, 0);
}

/** Adjusts the dimensions of the mast.
 */
static void limitMast(RigAdjustments &adjustments, CRigDef &def)
{
    limit(adjustments, MAST_HEIGHT, def.MHeight, def.foreI, 1.8 * def.foreI);
    limit(adjustments, MAST_CHORD, def.MChord, def.MHeight / 200, def.MHeight / 10);
    limit(adjustments, MAST_WIDTH, def.MWidth, def.MChord / 5, def.MChord);
    limit(adjustments, MAST_RAKE, def.MRakeM, -def.MHeight / 5, def.MHeight / 5);
    limit(adjustments, MAST_ROUND, def.MRnd, NO_MINIMUM, def.MHeight / 10);

    def.MRakeD = radiansToDegrees(std::atan2(def.MRakeM, def.MHeight));
    def.MBase = def.foreJ - def.MRakeM * (def.foreI / def.MHeight);
}

/** Adjusts the dimensions of the shrouds and spreaders.
 */
static void limitShrouds(RigAdjustments &adjustments, CRigDef &def)
{
    limit(adjustments, SPREADER_NUMBER, def.SPNB, 0, 3);
    const real spreaders = def.SPNB;

    limit(adjustments, CAP_SHROUD_HEIGHT, def.CSH, 0.75 * def.foreI, def.MHeight);
    limit(adjustments, LOWER_SHROUD_BASE, def.LSB, def.CSH / (10 * (1 + spreaders)), def.CSH / (2 + spreaders));

    // Without spreaders, there is a single shroud on each side.
    if (def.SPNB == 0)
        def.CSB = def.LSB;
    else
        limit(adjustments, CAP_SHROUD_BASE, def.CSB, def.LSB, 2 * def.LSB);

    def.SPH[0] = 0;
    def.SPW[0] = def.LSB;
    if (def.SPNB >= 1)
        limit(adjustments, SPREADER_HEIGHT_1, def.SPH[1], def.CSH / (2 + spreaders), def.CSH / (0.5 + spreaders));
    if (def.SPNB >= 2) {
        const real above = def.CSH - def.SPH[1];
        limit(adjustments, SPREADER_HEIGHT_2, def.SPH[2], def.SPH[1] + above / (1 + spreaders), def.SPH[1] + above / (spreaders - 0.5));
    }
    if (def.SPNB >= 3) {
        const real above = def.CSH - def.SPH[2];
        limit(adjustments, SPREADER_HEIGHT_3, def.SPH[3], def.SPH[2] + above / spreaders, def.CSH);
    }
}

/** Adjusts the dimensions of a rig which are out of limits, and calculates
 *  the ones which depend on them.
 *
 * @param def the rig definition
 * @return the dimensions which were out of limits
 */
RigAdjustments adjustDimensions(CRigDef &def)
{
    RigAdjustments adjustments;

    limit(adjustments, RIG_FORETRIANGLE_HOIST, def.foreI, 100, 100000);
    limit(adjustments, RIG_FORETRIANGLE_BASE, def.foreJ, def.foreI / 10, 2 * def.foreI);
    limitMast(adjustments, def);
    limit(adjustments, MAINSAIL_TACK_HEIGHT, def.BAD, 0, def.MHeight / 2);
    limit(adjustments, MAINSAIL_HEAD_HEIGHT, def.HAD, def.BAD + 10, def.MHeight);
    limitShrouds(adjustments, def);
    return adjustments;
}
