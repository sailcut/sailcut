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
#include <limits>

#include "geocpp/geocpp.h"
#include "saildef.h"


/**************************************************************************

                       construction / destruction

**************************************************************************/

/** Constructs a CSailDef object from the default sail parameters.
 *
 */
CSailDef::CSailDef()
{
    // default values for member variables are set here
    sailType = MAINSAIL;
    sailCut = CROSS;
    sailID = "Test sail 1";

    LOA    = 7000;   // length of hull in millimetre
    foreJ  = 2000;    // base of fore triangle
    foreI  = 6500;    // height of fore triangle

    tackX  = 1972;    // longitudinal distance of main sail tack from stem in millimetre
    tackY  = 750;     // height of sail tack above stem in millimetre
    luffL  = 6250;    // in millimetre
    rake   = 161;     // in millimetre
    gaffDeg= 45;     // in degree
    gaffL  = 2500;   // in millimetre
    leechL = 8220;   // in millimetre
    footL  = 4100;   // in millimetre

    luffR  = 67;     // in millimetre // NOTE: Positive value for mast bend Negative for headstay sag
    luffRP = 50;      // in percent of luff length
    gaffR  = 150;    // in millimetre
    gaffRP = 50;     // in percent
    leechR = -120;  // in millimetre // NOTE: Negative value for hollow leech
    leechRP= 55;    // in percent
    footR  = 150;   // in millimetre // NOTE: Positive value for foot roach
    footRP = 50;    // in percent

    clothW = 900;        // in millimetre
    seamW = 13;         // in millimetre
    leechHemW = 40;  // in millimetre
    footHemW = 30;
    hemsW = 10;        // in millimetre

    twistDeg = 18;      // in degree
    sheetDeg = 0;

    dihedralDeg = 168;     // in degree

    nbSections = 5;      // radial sections
    nbGores = 5;         // radial gores
    nbLuffGores = 2;   // luff gores
}

static const real NO_MINIMUM = -std::numeric_limits<real>::infinity();

/** Adjusts a dimension if it is out of limits.
 *
 * @param adjustments the adjustment is added to this list
 * @param dimension the dimension to check
 * @param value the value of the dimension
 * @param min the minimum value, rounded up if it is used
 * @param max the maximum value, rounded down if it is used, or if the value is not a number
 */
template <typename T>
static void limit(SailAdjustments &adjustments, SailDimension dimension, T &value, real min, real max)
{
    if (value < min) {
        value = std::ceil(min);
        adjustments[dimension] = TOO_LOW;
    } else if (std::isnan(value) || value > max) {
        value = std::floor(max);
        adjustments[dimension] = TOO_HIGH;
    }
}

/** Adjusts the dimensions of the boat and the position of the tack.
 */
static void limitRig(SailAdjustments &adjustments, CSailDef &def)
{
    limit(adjustments, BOAT_LENGTH, def.LOA, 100, 100000);
    limit(adjustments, FORETRIANGLE_BASE, def.foreJ, 0.05 * def.LOA, 0.9 * def.LOA);
    limit(adjustments, FORETRIANGLE_HOIST, def.foreI, 0.1 * def.LOA, 4 * def.LOA);
    limit(adjustments, TACK_HEIGHT, def.tackY, NO_MINIMUM, 0.5 * def.foreI);

    // The tack of a jib is on the stay.
    if (def.sailType != JIB)
        limit(adjustments, TACK_DISTANCE, def.tackX, NO_MINIMUM, 0.9 * def.LOA);
}

/** Adjusts the leech and foot for the sides of the sail to meet.
 *
 * @param height the length of the sides which the leech and foot must span
 */
static void limitLeechAndFoot(SailAdjustments &adjustments, CSailDef &def, real height)
{
    const real mast = def.luffL + def.gaffL;
    limit(adjustments, LEECH_LENGTH, def.leechL, 0.5 * mast, mast + 0.5 * def.footL);
    limit(adjustments, FOOT_LENGTH, def.footL, std::max(height - def.leechL, 0.1 * def.luffL), def.leechL);
}

/** Adjusts the sides of a main sail.
 */
static void limitMainSail(SailAdjustments &adjustments, CSailDef &def)
{
    limit(adjustments, LUFF_RAKE, def.rake, -0.3 * def.foreI, 0.3 * def.foreI);
    limit(adjustments, LUFF_LENGTH, def.luffL, 0.1 * def.foreI, 3 * def.foreI);
    limit(adjustments, LUFF_ROUND, def.luffR, -def.luffL / 10, def.luffL / 10);
    limit(adjustments, FOOT_LENGTH, def.footL, 0.15 * def.luffL, 1.5 * def.luffL);
    limit(adjustments, GAFF_LENGTH, def.gaffL, 5, def.footL);
    limit(adjustments, GAFF_ROUND, def.gaffR, 0, def.gaffL / 8);
    limitLeechAndFoot(adjustments, def, def.luffL + def.gaffL);
}

/** Adjusts the sides of a jib.
 */
static void limitJib(SailAdjustments &adjustments, CSailDef &def)
{
    const real stay = std::hypot(def.foreI - def.tackY, def.foreJ);
    limit(adjustments, LUFF_LENGTH, def.luffL, stay / 10, stay - 1);

    // Allow more round for a code zero.
    limit(adjustments, LUFF_ROUND, def.luffR, -def.luffL / 10, def.luffL / 5);
    limit(adjustments, GAFF_LENGTH, def.gaffL, 1, 100);
    def.gaffR = 0;

    // With a longer foot, the limits of the leech and foot would contradict each other.
    limit(adjustments, FOOT_LENGTH, def.footL, 0.1 * def.luffL, 2 * (def.luffL + def.gaffL));
    limitLeechAndFoot(adjustments, def, def.luffL);
}

/** Adjusts the luff and foot of a wing, and calculates its gaff and leech.
 */
static void limitWing(SailAdjustments &adjustments, CSailDef &def)
{
    limit(adjustments, LUFF_LENGTH, def.luffL, 0.1 * def.foreI, 3 * def.foreI);
    limit(adjustments, LUFF_RAKE, def.rake, 0, def.luffL);
    limit(adjustments, LUFF_ROUND, def.luffR, 0, def.luffL / 4);
    limit(adjustments, DIHEDRAL_ANGLE, def.dihedralDeg, 90, 180);

    // Keep the leech longer than the foot, and shorter than the luff plus half the foot.
    const real maxFoot = std::min(def.luffL * def.luffL / (2 * std::max(def.rake, 1.0)), (def.luffL + 2 * def.rake) / 0.75);
    limit(adjustments, FOOT_LENGTH, def.footL, 0.1 * def.luffL, maxFoot);

    // The gaff is horizontal.
    def.gaffL = 2;
    def.gaffR = 0;
    def.gaffDeg = radiansToDegrees(std::acos(def.rake / def.luffL));

    // The foot is horizontal.
    const real height = def.luffL * std::sin(degreesToRadians(def.gaffDeg));
    def.leechL = std::floor(std::hypot(def.rake + def.gaffL - def.footL, height));
    def.footR = 0;
}

/** Adjusts the width of the cloth, seams and hems.
 */
static void limitCloth(SailAdjustments &adjustments, CSailDef &def)
{
    // Make the sail out of 3 to 100 panels.
    limit(adjustments, CLOTH_WIDTH, def.clothW, def.leechL / 100, def.leechL / 3);

    const real hem = 5 + def.clothW / 10;
    limit(adjustments, SEAM_WIDTH, def.seamW, 0, hem);
    limit(adjustments, LEECH_HEM_WIDTH, def.leechHemW, 0, 2 * hem);
    limit(adjustments, FOOT_HEM_WIDTH, def.footHemW, 0, 2 * hem);
    limit(adjustments, OTHER_HEMS_WIDTH, def.hemsW, 0, hem);

    if (def.sailCut == RADIAL) {
        limit(adjustments, RADIAL_GORES, def.nbGores, 3, 12);
        limit(adjustments, RADIAL_SECTIONS, def.nbSections, 3, 8);
        limit(adjustments, LUFF_GORES, def.nbLuffGores, 1, def.nbGores - 2);
    }
}

/** Adjusts the dimensions of a sail which are out of limits, and calculates
 *  the ones which are imposed by the type of sail.
 *
 * @param def the sail definition
 * @return the dimensions which were out of limits
 */
SailAdjustments adjustDimensions(CSailDef &def)
{
    SailAdjustments adjustments;

    limitRig(adjustments, def);
    switch (def.sailType) {
    case MAINSAIL:
        limitMainSail(adjustments, def);
        break;
    case JIB:
        limitJib(adjustments, def);
        break;
    case WING:
        limitWing(adjustments, def);
        break;
    }
    limit(adjustments, LEECH_ROUND, def.leechR, -std::min(def.leechL / 10, def.footL / 5), 0.3 * def.leechL);
    limit(adjustments, FOOT_ROUND, def.footR, -def.footL / 5, def.footL / 5);
    def.footRP = 50;
    limitCloth(adjustments, def);
    limit(adjustments, TWIST_ANGLE, def.twistDeg, 0, 45);
    limit(adjustments, SHEETING_ANGLE, def.sheetDeg, 0, 45);
    return adjustments;
}
