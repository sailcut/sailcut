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

#ifndef RIGDEF_H
#define RIGDEF_H

#include <map>
#include <string>

#include "sailcalc.h"


/** The dimensions of a rig which have limits.
 */
enum RigDimension {
    RIG_FORETRIANGLE_HOIST,
    RIG_FORETRIANGLE_BASE,
    MAST_HEIGHT,
    MAST_CHORD,
    MAST_WIDTH,
    MAST_RAKE,
    MAST_ROUND,
    MAINSAIL_TACK_HEIGHT,
    MAINSAIL_HEAD_HEIGHT,
    CAP_SHROUD_HEIGHT,
    CAP_SHROUD_BASE,
    LOWER_SHROUD_BASE,
    SPREADER_NUMBER,
    SPREADER_HEIGHT_1,
    SPREADER_HEIGHT_2,
    SPREADER_HEIGHT_3,
};

/** The dimensions which were adjusted.
 */
typedef std::map<RigDimension, Adjustment> RigAdjustments;

/** This class holds the parameters that define a rig
 *  and the default parameters.
 *
 * @ingroup SailCpp
 * @see CRigWorker
 */
class CRigDef
{
public:
    CRigDef();

    /** rig ID name */
    std::string rigID;
    /** fore triangle hoist*/
    real foreI;
    /** fore triangle base*/
    real foreJ;

    ////// mast /////
    /** mast height */
    real MHeight;
    /** Mast chord. */
    real MChord;
    /** mast width */
    real MWidth;
    /** mast rake */
    real MRakeM;
    /** mast rake angle in degree */
    real MRakeD;
    /** mast base distance to stem */
    real MBase;
    /** mast round */
    real MRnd;
    /** mast round position */
    int MRndPos;

    /** Boom height above deck */
    real BAD;
    /** mainsail tack */
    CVector3d MStack;
    /** mainsail head height above deck */
    real HAD;
    /** mainsail head point */
    CVector3d MShead;

    ////// spreaders and shrouds /////
    /** cap shroud height */
    real CSH;
    /** cap shroud base */
    real CSB;
    /** lower shroud base */
    real LSB;
    /** number of spreaders */
    unsigned int SPNB;
    /** spreader height */
    real SPH[4];
    /** spreader width */
    real SPW[4];
};

RigAdjustments adjustDimensions(CRigDef &def);

#endif
