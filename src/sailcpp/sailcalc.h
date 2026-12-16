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

#ifndef SAILCALC_H
#define SAILCALC_H

#include <cmath>
#include <limits>
#include <map>

#include "geocpp/geocpp.h"

/** @defgroup SailCpp Sail computations library
 *
 * SailCpp is the library that performs all the plotting calculations.
 * It provides classes for generating sails, hulls, rigs and boats from
 * their definitions.
 */

/** The reason why a dimension was adjusted.
 */
enum Adjustment { TOO_LOW, TOO_HIGH };

/* Computation of parabolic edge round. */
real RoundP(const real &x, const int &p);
/* Computation of angle of triangle defined by 3 sides. */
real Atriangle(const real &a, const real &b, const real &c);
/* Computation of angle of triangle defined by 3 points. */
real Atriangle3d(const CPoint3d &pta, const CPoint3d &ptb, const CPoint3d &ptc);
/* Computation of distance of a point to a line defined by 2 points. */
real Distance3d(const CPoint3d &pta, const CPoint3d &ptb, const CPoint3d &ptc);

/* Logical viewport calculation. */
CRect3d calcLRect(const CRect3d &viewRect, const CRect3d &objRect, const CPoint3d center,
                  real zoom);

const real NO_MINIMUM = -std::numeric_limits<real>::infinity();

/** Adjusts a dimension if it is out of limits.
 *
 * @param adjustments the adjustment is added to this list
 * @param dimension the dimension to check
 * @param value the value of the dimension
 * @param min the minimum value, rounded up if it is used
 * @param max the maximum value, rounded down if it is used, or if the value is not a number
 */
template <typename Dimension, typename T>
void limit(std::map<Dimension, Adjustment> &adjustments, Dimension dimension, T &value, real min,
           real max)
{
    if (value < min) {
        value = std::ceil(min);
        adjustments[dimension] = TOO_LOW;
    } else if (std::isnan(value) || value > max) {
        value = std::floor(max);
        adjustments[dimension] = TOO_HIGH;
    }
}

#endif
