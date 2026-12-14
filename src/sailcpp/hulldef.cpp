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

#include "hulldef.h"


/** Constructs a CHullDef object from the default hull parameters
 *
 */
CHullDef::CHullDef()
{
    // default values for hull member variables are set here
    hullID = "Test hull 1";
    DLOA    = 7500;    // Deck length in millimetre
    DfwdHeight = 1000; // Deck height forward
    DaftHeight = 850;  // Deck height aft
    DSlopeA = 6;       // Deck side slope in degree from horizontal
    DBW = 2500;        // Deck max beam width
    DaftW = 2000;      // Deck aft width
    StemA = 65;        // Stem inclination in degree from horizontal
    TransomA = 80;     // Transom inclination

    BLWL    = 7000;    // Bottom length in millimetre
    BfwdHeight = 100;  // Bottom chine forward height
    BaftHeight = 200;  // Bottom chine aft height
    BSlopeA = 12;      // Bottom chine plane side slope in degree from horizontal
    BBW = 2500;        // Bottom max beam width
    // Bottom chine max width position in percent of bottom length.
    BBWPos = 50;
    BaftW = 2000;      // Bottom aft width
    BDeadriseA = 12;   // Bottom plank dead rise from horizontal
    BSweepA = 30;      // Bottom plank sweep angle in degree
    BfwdShape = 2;     // forward coefficient power of X
    BaftShape = 3;     // aft coefficient power of X

    NBPlank = 3;
    AutoPlank = true;
    TopPlankA = 75;   // inclination in degree from horizontal
    LowPlankA = 30;
}

/** Adjusts the dimensions of a hull which are out of limits.
 *
 * @param def the hull definition
 * @return the dimensions which were out of limits
 */
HullAdjustments adjustDimensions(CHullDef &def)
{
    HullAdjustments adjustments;

    limit(adjustments, BOTTOM_LENGTH, def.BLWL, 100, 100000);

    // Use whole numbers, otherwise the minimum height of the deck could exceed its maximum.
    const long length = def.BLWL;
    limit(adjustments, BOTTOM_FORWARD_HEIGHT, def.BfwdHeight, NO_MINIMUM, length / 5);
    limit(adjustments, BOTTOM_AFT_HEIGHT, def.BaftHeight, NO_MINIMUM, length / 5);
    limit(adjustments, BOTTOM_MAX_WIDTH, def.BBW, length / 20, length / 2);
    limit(adjustments, BOTTOM_AFT_WIDTH, def.BaftW, 0, def.BBW);
    limit(adjustments, DECK_FORWARD_HEIGHT, def.DfwdHeight, def.BfwdHeight + length / 20, length / 4);
    limit(adjustments, DECK_AFT_HEIGHT, def.DaftHeight, def.BaftHeight + length / 20, length / 4);
    return adjustments;
}
