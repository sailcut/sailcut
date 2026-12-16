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

#include "sailworker.h"
#include "sailcalc.h"

#define MAX_PANELS 210
// Maximum number of sections of a radial sail.
#define MAX_SECTIONS 9

/* To enable debugging */
// #define DEBUG 1

enum DisplayOptions { DontRotatePanels = 0, RotatePanels = 1 };

enum IntersectionType {
    FootIntersection = 1, // seam intersects foot
    LuffIntersection = 2, // seam intersects luff
    GaffIntersection = 3, // seam intersects gaff
    LeechIntersection = 4, // seam intersects leech
    MitreIntersection = 5, // seam intersects mitre
};

/** Prepare the display version of a developed sail.
 */
static CPanelGroup prepareDisplaySail(const CPanelGroup &flatsail, real verticalSpacing,
                                      DisplayOptions options = DontRotatePanels)
{
    CPanelGroup dispsail = flatsail;

    for (unsigned int j = 1; j < flatsail.size(); j++) {
        CPoint3d top = dispsail[j - 1].top[0];
        CPoint3d bot = dispsail[j].bottom[0];

        // rotation to align bottom of panel to top of previous panel
        if (options & RotatePanels) {
            real x = dispsail[j - 1].top.back().x() - top.x();
            real y = dispsail[j - 1].top.back().y() - top.y();
            real CC = atan2(y, x);
            dispsail[j] = dispsail[j].rotated(bot, CC, ZAXIS);
        }

        // translation v to align panel bottom edge origin to previous panel upper edge origin
        CVector3d v = top;
        v.setX(v.x() - bot.x());
        v.setY(v.y() + verticalSpacing); // adding offset to separate panels vertically

        dispsail[j] = dispsail[j] + v;
    }

    return dispsail;
}

/** Develops a panel, moving the points of its bottom edge by the same amount as
 *  when the top edge of the previous panel was straightened, so that their seam matches.
 */
static CPanel developNextPanel(const CPanel &panel, const std::vector<CVector3d> &deviation)
{
    CPanel developed = panel.develop(ALIGN_BOTTOM);
    for (size_t i = 1; i + 1 < developed.bottom.size(); i++)
        developed.bottom[i] = developed.bottom[i] + deviation[i];
    return developed;
}

/** Returns whether all the developed panels can be cut from the cloth.
 */
static bool fitCloth(const CPanelGroup &developed, real clothW)
{
    for (const CPanel &panel : developed)
        if (panel.boundingRect().height() > clothW)
            return false;
    return true;
}

/** Returns a shorter distance to the next seam, so that the panel fits the cloth.
 *
 *  The distance is reduced by 80% of the excess of width + 1mm.
 */
static real reduceStep(real step, real excess)
{
    return step - 0.8 * excess - 1;
}

/** Straightens the top edge of a developed panel.
 *
 * @return how much each point was moved
 */
static std::vector<CVector3d> straightenTopEdge(CPanel &panel)
{
    CSide &top = panel.top;
    std::vector<CVector3d> deviation(top.size());
    const CVector3d normal = rotateNormalized(M_PI / 2, top.back() - top.front());
    for (size_t i = 1; i + 1 < top.size(); i++) {
        deviation[i] = normal * -CVector3d::dotProduct(CVector3d(top[i] - top.front()), normal);
        top[i] = top[i] + deviation[i];
    }
    return deviation;
}

/**
 *  The constructor does some preliminary calculations to set
 *  internal variables.
 */
CSailWorker::CSailWorker(const CSailDef &s) : CSailDef(s)
{
    /* First compute the coordinates of the corner of the sail */
    CVector3d v1;
    real x = 0, headstay = 0;

    /* Then Compute the coordinates of the 4 corners of the sail */
    switch (sailType) {
    case JIB:
        x = tackY * foreJ / foreI;
        headstay = sqrt(foreI * foreI + foreJ * foreJ);
        rake = foreJ * luffL / headstay;
        tack = CPoint3d(x, tackY, 0);
        //gaffL = 1;
        gaffR = 0;
        gaffRP = 50; // imposed value for short gaff
        gaffDeg = radiansToDegrees(atan2(foreI, foreJ)) - 10;
        break;
    default:
        tack = CPoint3d(tackX, tackY, 0);
        break;
    }

    /** VC++ 6 pre-SP3 bug if we pass the result of a square root directly, see : MS knowledgebase 217164). */
    real stupid_hack = sqrt(luffL * luffL - rake * rake);
    head = tack + CVector3d(rake, stupid_hack, 0);

    // initial vector gaff set on vertical
    const CVector3d vertical(0, 1, 0);
    peak = head
            + rotateNormalized(-asin(rake / luffL) - degreesToRadians(gaffDeg), vertical) * gaffL;

    if (fabs(peak.y() - head.y()) < 1)
        peak.setY(head.y() + 1); // to avoid case with gaff horizontal

    /* Compute triangle tack-peak-clew. */
    real aa, b, bb;
    bb = atan2(peak.y() - tack.y(), peak.x() - tack.x());
    b = CVector3d(peak - tack).length();
    aa = Atriangle(leechL, b, footL);

    v1 = CVector3d(footL, 0, 0); // initial foot vector set on horizontal
    if (sailType == WING)
        clew = tack + v1;
    else
        clew = tack + rotateNormalized(bb - aa, v1) * footL;
    /* end of computation of corners of the sail */

    /** Define foot vector of sail edge. */
    footV = CVector3d(clew - tack);
    /** Define gaff vector of sail edge. */
    gaffV = CVector3d(peak - head);
    /** Define fleech vector of sail edge. */
    leechV = CVector3d(peak - clew);
    /** Define luff vector of sail edge. */
    luffV = CVector3d(head - tack);

    /** Define mitre vector bisecting foot-leech angle. */
    mitreV = CVector3d(tack - clew).normalized() + leechV.normalized();

    /** Define the unitary vectors perpendicular to foot edge, rotated anti-clockwise. */
    footVP = rotateNormalized(M_PI / 2, footV);
    /** Define the unitary vectors perpendicular to gaff edge, rotated anti-clockwise. */
    gaffVP = rotateNormalized(M_PI / 2, gaffV);
    /** Define the unitary vectors perpendicular to leech edge, rotated anti-clockwise. */
    leechVP = rotateNormalized(M_PI / 2, leechV);
    /** Define the unitary vectors perpendicular to luff edge, rotated anti-clockwise. */
    luffVP = rotateNormalized(M_PI / 2, luffV);

    /** Define useful straight lines of edges and mitre. */
    footLine = CSubSpace::line(tack, footV);
    gaffLine = CSubSpace::line(head, gaffV);
    leechLine = CSubSpace::line(clew, leechV);
    luffLine = CSubSpace::line(tack, luffV);
    mitreLine = CSubSpace::line(clew, mitreV);

    /** Define point at intersection of mitre and luff. */
    mitreLuffPt = EdgeIntersect(LUFF_EDGE, clew, mitreV);
}

/**
 *  Make a Sail from its definition.
 */
CPanelGroup CSailWorker::makeSail() const
{
    CPanelGroup flatsail, dispsail;
    return makeSail(flatsail, dispsail);
}

/**
 *  Make a Sail from its definition.
 *  This is the main routine of all the sail layout work
 *  The output is a 3D sail, its display and development versions.
 */
CPanelGroup CSailWorker::makeSail(CPanelGroup &flatsail, CPanelGroup &dispsail) const
{
    CPanelGroup output;

    switch (sailType) {
    case WING:
        output = LayoutWing(flatsail, dispsail);
        break;
    default:
        switch (sailCut) {
        case CROSS:
            output = LayoutCross(flatsail, dispsail);
            break;
        case TWIST:
            output = LayoutTwist(flatsail, dispsail);
            break;
        case HORIZONTAL:
            output = LayoutCross(flatsail, dispsail);
            break;
        case VERTICAL:
            output = LayoutVertical(flatsail, dispsail);
            break;
        case RADIAL:
            output = LayoutRadial(flatsail, dispsail);
            break;
        case MITRE:
            output = LayoutMitre(flatsail, dispsail);
            break;
        case MITRE2:
            output = LayoutMitre2(flatsail, dispsail);
            break;
        default:
            throw layout_error("CSailWorker::makeSail : unknown sail cut layout!");
        }
    }
    // place the labels at the centre of each panel
    output.placeLabels();
    dispsail.placeLabels();
    flatsail.plotLabels();

    // assign the sail names
    output.title = sailID + " (3D)";
    dispsail.title = sailID + " (3D)";
    flatsail.title = sailID + " (flat)";

    return output;
}

/**
 *  Creates a Cross cut or horizontal cut sail.
 *
 * @param flatsail the CPanelGroup object that will hold the developed sail
 * @param dispsail the CPanelGroup object that will hold the display
 *                 version of the developed sail
 * @return CPanelGroup
 */
CPanelGroup CSailWorker::LayoutCross(CPanelGroup &flatsail, CPanelGroup &dispsail) const
{
    /*  Create the arrays of points at the left and right ends of each seam,
    *   located on the straight edge of the sail (no round)
    *   seamLeft[] are on the luff side and seamRight[] are on the leech side
    */
    CPoint3d seamLeft[MAX_PANELS], seamRight[MAX_PANELS];

    /* Create the 3D sail and the corresponding developed sail. */
    CPanelGroup sail(MAX_PANELS);
    CPanelGroup developed(MAX_PANELS);

    /* create number of panels */
    unsigned int npanel = 1;
    // Number of right/left points.
    unsigned int sidePoints = sail[0].right.size();
    // Number of bottom/top points.
    unsigned int seamPoints = sail[0].bottom.size();

    unsigned int k = 0, tries = 0;
    bool isLastPanel = false;

    /* Create the array of the edges of the sail on which the left end of each seam is. */
    IntersectionType leftEdge[MAX_PANELS];

    /* define point ip for intersections */
    CPoint3d ip;

    CVector3d seamVector;
    CSubSpace seamLine;

    if (sailCut == HORIZONTAL)
        // Horizontal seam orientation for Horizontal cut.
        seamVector = CVector3d(-1, 0, 0);
    else
        // Perpendicular to the leech vector for classical cross cut.
        seamVector = leechVP;

    /* create variable for edge correction */
    std::vector<CVector3d> seamDeviation(seamPoints);
    std::vector<CVector3d> previousDeviation(seamPoints);

    /* seam 0 is on the foot of the sail ending at the clew */
    seamLeft[0] = tack;
    seamRight[0] = clew;
    leftEdge[0] = FootIntersection;

    /** Lay the panels starting from the foot, going upward to the peak */

    for (npanel = 1; npanel < MAX_PANELS - 1; npanel++) {
        // Current excess of width.
        real excess = 0;
        // Distance to the next seam.
        real step = clothW - seamW;
        tries = 0;

        do /* Loop for optimising the seam position to fit cloth width */
        {
            tries++;
            seamRight[npanel] = seamRight[npanel - 1] + step * leechV.normalized();
            seamLine = CSubSpace::line(seamRight[npanel], seamVector);

            // We are above the peak, so this is the last panel.
            if (CVector3d::dotProduct(seamRight[npanel] - peak, leechV) > 0) {
                isLastPanel = true;
                seamRight[npanel] = peak;
                // Check on which side of the sail the previous seam ends.
                if (leftEdge[npanel - 1] == FootIntersection) { // previous seam on foot
                    seamLeft[npanel] = head;
                    leftEdge[npanel] = LuffIntersection;
                    // Left points on foot-tack-luff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], tack, seamLeft[npanel],
                             FOOT_EDGE, LUFF_EDGE, seamVector);
                } else if (leftEdge[npanel - 1] == LuffIntersection) { // left points on luff
                    seamLeft[npanel] = head;
                    leftEdge[npanel] = LuffIntersection;
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             LUFF_EDGE, seamVector);
                } else { // left points on gaff
                    seamLeft[npanel] = seamLeft[npanel - 1];
                    leftEdge[npanel] = GaffIntersection;
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             GAFF_EDGE, seamVector);
                }

                // Fill right points on leech.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         LEECH_EDGE, seamVector);

                // fill bottom points
                sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);

                // fill top  points
                sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                          sail[npanel - 1].right[sidePoints - 1]);

                // move all top points of top panel to gaff curve
                for (k = 1; k < seamPoints - 1; k++)
                    sail[npanel - 1].top[k] =
                            EdgeIntersect(GAFF_EDGE, sail[npanel - 1].top[k],
                                          CVector3d(head.y() - peak.y(), peak.x() - head.x(), 0));
                // end peak panel //
            } else // normal panel below peak //////
            {
                /* find position of luff/seam intersection relative to tack and head */
                ip = seamLine.intersectionPoint(luffLine, "seam and luff");

                if (CVector3d::dotProduct(ip - tack, luffV) <= 0) { // seam intersects foot
                    seamLeft[npanel] = seamLine.intersectionPoint(footLine, "seam and foot");
                    leftEdge[npanel] = FootIntersection;

                    if (npanel == 1) { // set lower edge to start at same point seamLeft
                        seamLeft[0] = seamLeft[npanel];
                        leftEdge[0] = FootIntersection;
                    }
                } else if (CVector3d::dotProduct(ip - head, luffV) > 0) { // seam intersects gaff
                    seamLeft[npanel] = seamLine.intersectionPoint(gaffLine, "seam and gaff");
                    leftEdge[npanel] = GaffIntersection;
                } else { // seam intersects luff
                    seamLeft[npanel] = ip;
                    leftEdge[npanel] = LuffIntersection;
                    if (npanel == 1) { // force seam 0 to start at the tack
                        seamLeft[0] = tack;
                        leftEdge[0] = LuffIntersection;
                    }
                }

                /* We now add the intermediate points on all sides of the normal panel */

                /* Below is the code for the left side depending
                *  on leftEdge for the top side and bottom side
                */
                if (leftEdge[npanel - 1] == FootIntersection
                    && leftEdge[npanel] == FootIntersection) {
                    // Full foot.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             FOOT_EDGE, seamVector);
                } else if (leftEdge[npanel - 1] == LuffIntersection
                           && leftEdge[npanel] == LuffIntersection) {
                    // Full luff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             LUFF_EDGE, seamVector);
                } else if (leftEdge[npanel - 1] == GaffIntersection
                           && leftEdge[npanel] == GaffIntersection) {
                    // Full gaff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             GAFF_EDGE, seamVector);
                } else if (leftEdge[npanel - 1] == FootIntersection
                           && leftEdge[npanel] == LuffIntersection) {
                    // Foot-tack-luff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], tack, seamLeft[npanel],
                             FOOT_EDGE, LUFF_EDGE, seamVector);
                } else if (leftEdge[npanel - 1] == LuffIntersection
                           && leftEdge[npanel] == GaffIntersection) {
                    // Luff-head-gaff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], head, seamLeft[npanel],
                             LUFF_EDGE, GAFF_EDGE, seamVector);
                } // end IF ELSE for left side

                /* Below is the code for the intermediate points of the right side
                *  which are all on the leech for a crosscut layout.
                */
                // first check if upper point is not below lower point
                if (CVector3d::dotProduct(seamRight[npanel] - seamRight[npanel - 1], leechV) < 0)
                    seamRight[npanel] = seamRight[npanel - 1];

                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         LEECH_EDGE, seamVector);

                /* Below is the code for the intermediate points of the top and bottom sides.
                *  The first point is identical to the last point of the left side
                *  The last point is identical to the last point of the right side
                */
                sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                          sail[npanel - 1].right[sidePoints - 1]);
                sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);

                /* Below is the code for the intermediate points of the bottom side of first panel  */
                if (npanel == 1) { // move bottom side of first panel to foot curve
                    for (k = 1; k < seamPoints - 1; k++) {
                        sail[0].bottom[k] =
                                EdgeIntersect(FOOT_EDGE, sail[0].bottom[k], CVector3d(0, -1, 0));
                    }
                }
#ifdef DEBUG
                if (npanel == 1) {
                    std::cout << "CSailWorker::LayoutCross Crosscut foot after adding curve"
                              << std::endl;
                    for (k = 0; k < seamPoints; k++)
                        std::cout << "pt=" << k << " xyz=" << sail[0].bottom[k] << std::endl;
                }
#endif
            } /* end else normal panel */

            /** Go over all the points of current panel and calculate their Z */
            sail[npanel - 1] = Zpanel(sail[npanel - 1]);

#ifdef DEBUG
            if (npanel == 1) { // move bottom side of first panel to foot curve
                std::cout << "CSailWorker::LayoutCross Crosscut foot after Z " << std::endl;
                for (k = 0; k < seamPoints; k++)
                    std::cout << "pt=" << k << " xyz=" << sail[0].bottom[k] << std::endl;

                std::cout << "---end Z foot----   DO LOOP=" << tries << std::endl;
            }
#endif

            /** Develop the current panel */
            if (npanel == 1)
                developed[npanel - 1] = sail[npanel - 1].develop(ALIGN_TOP);
            else
                developed[npanel - 1] = developNextPanel(sail[npanel - 1], previousDeviation);

            /* Straighten the top edge, except if this is the last panel. */
            if (!isLastPanel)
                seamDeviation = straightenTopEdge(developed[npanel - 1]);

            /** Add the seam and hems allowance */
            if (npanel == 1) {
                developed[npanel - 1].add6Hems(hemsW, hemsW, seamW, leechHemW, leechHemW, footHemW);
            } else if (isLastPanel) {
                developed[npanel - 1].add6Hems(hemsW, hemsW, hemsW, leechHemW, leechHemW, 0);
            } else {
                if (leftEdge[npanel - 1] == FootIntersection
                    && leftEdge[npanel] == LuffIntersection)
                    developed[npanel - 1].add6Hems(footHemW, hemsW, seamW, leechHemW, leechHemW, 0);
                else
                    developed[npanel - 1].add6Hems(hemsW, hemsW, seamW, leechHemW, leechHemW, 0);
            }
            /* Check the width of developed panel and store the excess */
            excess = developed[npanel - 1].boundingRect().height() - clothW;

            step = reduceStep(step, excess);
        } while (excess > 0 && tries < 9);
        /* loop as long the excess of width is positive AND counter < 9 */

        previousDeviation = seamDeviation;

        /** Reposition the developed panel such that the
        *  lowest point is Y=0 AND most left point is X=0.
        */
        developed[npanel - 1].reframe();

        /* check if peak has been reached to break off */
        if (isLastPanel)
            break;
    } /** Loop FOR next panel */

    if (npanel == MAX_PANELS - 1)
        throw layout_error("CSailWorker::LayoutCross : MAX_PANELS without reaching head, do "
                           "increase cloth width ");

    /* Drop the unused panels. */
    sail.resize(npanel);
    developed.resize(npanel);
    flatsail = developed;

    dispsail = prepareDisplaySail(flatsail, 2 * seamW + 20, RotatePanels);

    return sail;
} /* end LayoutCross = cross cut or horizontal //////////////// */

/** Creates a twist foot cut sail.
 *
 * @param flatsail the CPanelGroup object that will hold the developed sail
 * @param dispsail the CPanelGroup object that will hold the display
 *                 version of the developed sail
 * @return CPanelGroup
 */
CPanelGroup CSailWorker::LayoutTwist(CPanelGroup &flatsail, CPanelGroup &dispsail) const
{
    /*  Create the arrays of points at the left and right ends of each seam,
     *   located on the straight edge of the sail (no round)
     */
    CPoint3d seamLeft[MAX_PANELS], seamRight[MAX_PANELS];

    /* Create the 3D sail and the corresponding developed sail. */
    CPanelGroup sail(MAX_PANELS);
    CPanelGroup developed(MAX_PANELS);

    /* create number of panels */
    unsigned int npanel = 1;
    // Number of right/left points.
    unsigned int sidePoints = sail[0].right.size();
    // Number of bottom/top points.
    unsigned int seamPoints = sail[0].bottom.size();

    unsigned int k = 0, tries = 0;
    bool isLastPanel = false;

    /* Create the array of the edges of the sail on which the left end of each seam is. */
    IntersectionType leftEdge[MAX_PANELS];

    /* define point ip for intersections */
    CPoint3d ip;

    /* define the seamVector as the vector perpendicular to the leech vector (peak-clew)*/
    CVector3d seamVector = leechVP;
    CSubSpace seamLine;
    CVector3d twistedSeamVector;
    CSubSpace twistedSeamLine;

    /* create variable for edge correction */
    std::vector<CVector3d> seamDeviation(seamPoints);
    std::vector<CVector3d> previousDeviation(seamPoints);

    /* seam 0 is on the foot of the sail ending at the clew */
    seamLeft[0] = tack;
    seamRight[0] = clew;
    leftEdge[0] = LuffIntersection;

    /** Start laying the panels from foot upward to the peak */
    for (npanel = 1; npanel < MAX_PANELS - 1; npanel++) {
        // Current excess of width.
        real excess = 0;
        // Distance to the next seam.
        real step = clothW - seamW;
        tries = 0;

        /* Loop for optimising the seam position to fit cloth width */
        do {
            tries++;
            seamRight[npanel] = seamRight[npanel - 1] + leechV.normalized() * step;
            seamLine = CSubSpace::line(seamRight[npanel], seamVector);

            // We are above the peak, so this is the last panel.
            if (CVector3d::dotProduct(seamRight[npanel] - peak, leechV) > 0) {
                isLastPanel = true;
                seamRight[npanel] = peak;

                // Check on which side of the sail the previous seam ends.
                if (leftEdge[npanel - 1] == LuffIntersection) { // left points on luff
                    seamLeft[npanel] = head;
                    leftEdge[npanel] = LuffIntersection;
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             LUFF_EDGE, seamVector);
                } else { // left points on gaff
                    seamLeft[npanel] = seamLeft[npanel - 1];
                    leftEdge[npanel] = GaffIntersection;
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             GAFF_EDGE, seamVector);
                }

                // Fill right points on leech.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         LEECH_EDGE, seamVector);

                // fill bottom points
                sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);

                // fill top  points
                sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                          sail[npanel - 1].right[sidePoints - 1]);

                // move all top points to gaff curve
                for (k = 1; k < seamPoints - 1; k++)
                    sail[npanel - 1].top[k] =
                            EdgeIntersect(GAFF_EDGE, sail[npanel - 1].top[k],
                                          CVector3d(head.y() - peak.y(), peak.x() - head.x(), 0));

                // end peak panel //////
            } else // normal panel
            {
                /* find nominal position of luff/seam intersection relative to tack and head */
                ip = seamLine.intersectionPoint(luffLine, "seam and luff");

                // The seam intersects the luff below the previous panel, or too close to it.
                if (CVector3d::dotProduct((ip - luffV.normalized() * (seamW + clothW / 5))
                                                  - seamLeft[npanel - 1],
                                          luffV)
                    < 0) {
                    seamLeft[npanel] =
                            seamLeft[npanel - 1] + luffV.normalized() * (seamW + clothW / 5);
                    leftEdge[npanel] = LuffIntersection;
                    twistedSeamVector =
                            CVector3d(seamLeft[npanel] - seamRight[npanel]).normalized();
                    twistedSeamLine = CSubSpace::line(seamRight[npanel], twistedSeamVector);
                    ip = twistedSeamLine.intersectionPoint(luffLine, "seamLT and luff");
#ifdef DEBUG
                    std::cout << "CSailWorker::LayoutTwist Seam 1 LUFF CORRECTION DO LOOP = "
                              << tries << std::endl;
                    std::cout << " ip = " << ip << std::endl;
                    std::cout << "seamLeft[0] " << seamLeft[0] << "  seamRight[0] " << seamRight[0]
                              << " type " << leftEdge[0] << std::endl;
                    std::cout << "seamLeft[1] " << seamLeft[1] << "  seamRight[1] " << seamRight[1]
                              << " type " << leftEdge[1] << std::endl;
                    std::cout << "seam VT = " << twistedSeamVector << std::endl;
                    std::cout << "--- " << std::endl;
#endif
                } else if (CVector3d::dotProduct(ip - head, luffV) > 0) { // seam intersects gaff
                    seamLeft[npanel] = seamLine.intersectionPoint(gaffLine, "seam and gaff");
                    leftEdge[npanel] = GaffIntersection;
                    twistedSeamVector = seamVector;
                } else { // seam intersects luff normally
                    seamLeft[npanel] = ip;
                    leftEdge[npanel] = LuffIntersection;
                    twistedSeamVector = seamVector;
                }

                /* We now add the intermediate points on all sides of the panel */

                /* Below is the code for the left side depending
                 *  on leftEdge for the top side and bottom side
                 */
                if (leftEdge[npanel - 1] == LuffIntersection
                    && leftEdge[npanel] == LuffIntersection) {
                    // Full luff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             LUFF_EDGE, twistedSeamVector);
                } else if (leftEdge[npanel - 1] == GaffIntersection
                           && leftEdge[npanel] == GaffIntersection) {
                    // Full gaff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             GAFF_EDGE, seamVector);
                } else if (leftEdge[npanel - 1] == LuffIntersection
                           && leftEdge[npanel] == GaffIntersection) {
                    // Luff-head-gaff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], head, seamLeft[npanel],
                             LUFF_EDGE, GAFF_EDGE, seamVector);
                }

                /*  Compute the intermediate points of the right side
                 *  which are all on the leech for a twist cut layout.
                 */
                // first check if upper point is not below lower point
                if (CVector3d::dotProduct(seamRight[npanel] - seamRight[npanel - 1], leechV) < 0)
                    seamRight[npanel] = seamRight[npanel - 1];

                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         LEECH_EDGE, seamVector);

                /*  Compute the intermediate points of the top and bottom sides.
                 *  The first point is identical to the last point of the left side
                 *  The last point is identical to the last point of the right side
                 */
                sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                          sail[npanel - 1].right[sidePoints - 1]);
                sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);
#ifdef DEBUG
                if (npanel == 1) {
                    std::cout << "CSailWorker::LaoutTwist foot straight  - LOOP= " << tries
                              << std::endl;
                    for (k = 0; k < seamPoints; k++)
                        std::cout << "pt=" << k << " Bottom xyz= " << sail[0].bottom[k]
                                  << " Top xyz= " << sail[0].top[k] << std::endl;
                }
#endif

                /* Move the intermediate points of the bottom side of first panel */
                if (npanel == 1) { // move bottom side of first panel to foot curve
                    for (k = 1; k < seamPoints - 1; k++)
                        sail[0].bottom[k] = EdgeIntersect(FOOT_EDGE, sail[0].bottom[k], footVP);
                }

            } /* end else normal panel //////// */

            /* Now we go over all the points and calculate their Z */
            sail[npanel - 1] = Zpanel(sail[npanel - 1]);

            /* Develop the current panel */
            if (npanel == 1)
                developed[npanel - 1] = sail[npanel - 1].develop(ALIGN_TOP);
            else
                developed[npanel - 1] = developNextPanel(sail[npanel - 1], previousDeviation);

            /* Straighten the top edge, except if this is the last panel. */
            if (!isLastPanel)
                seamDeviation = straightenTopEdge(developed[npanel - 1]);

            /* Add the seam and hems allowance */
            if (npanel == 1)
                developed[npanel - 1].add6Hems(hemsW, hemsW, seamW, leechHemW, leechHemW, footHemW);
            else if (isLastPanel)
                developed[npanel - 1].add6Hems(hemsW, hemsW, hemsW, leechHemW, leechHemW, 0);
            else
                developed[npanel - 1].add6Hems(hemsW, hemsW, seamW, leechHemW, leechHemW, 0);

#ifdef DEBUG
            if (npanel == 1) { // move bottom side of first panel to foot curve
                std::cout << "CSailWorker::LayoutTwist foot after adding seams " << std::endl;
                for (k = 0; k < seamPoints; k++)
                    std::cout << "pt=" << k << " xyz=" << developed[0].bottom[k] << std::endl;

                std::cout << "------END LOOP=" << tries << std::endl;
            }
#endif

            /* Check the width of developed panel */
            excess = developed[npanel - 1].boundingRect().height() - clothW;

            step = reduceStep(step, excess);
        } while (excess > 0 && tries < 9);
        /* loop as long the excess of width is positive AND counter < 9 */

        previousDeviation = seamDeviation;

        /* Now we reposition the developed panel such that
         *  bottom minimum is Y=0 AND most left point is X=0 */
        developed[npanel - 1].reframe();

        /* check if peak has been reached to break off */
        if (isLastPanel)
            break;
    } /* loop FOR next seam */

    if (npanel == MAX_PANELS - 1)
        throw layout_error("CSailWorker::LayoutTwist -5 : MAX_PANELS without reaching head, do "
                           "increase cloth width ");

    /* Drop the unused panels. */
    sail.resize(npanel);
    developed.resize(npanel);
    flatsail = developed;

    dispsail = prepareDisplaySail(flatsail, 2 * seamW + 20, RotatePanels);

    return sail;
} /* end layout twist foot //////////// */

/** Creates a VERTICAL cut sail.
 *
 * @param flatsail the CPanelGroup object that will hold the developed sail
 * @param dispsail the CPanelGroup object that will hold the display
 *                 version of the developed sail
 * @return CPanelGroup
 */
CPanelGroup CSailWorker::LayoutVertical(CPanelGroup &flatsail, CPanelGroup &dispsail) const
{
    /*  Create the arrays of points at the left and right ends of each seam,
    *   located on the straight edge of the sail (no round) */
    CPoint3d seamLeft[MAX_PANELS], seamRight[MAX_PANELS];

    /* Create the 3D sail and the corresponding developed sail. */
    CPanelGroup sail(MAX_PANELS);
    CPanelGroup developed(MAX_PANELS);

    /* create number of panels */
    unsigned int npanel = 1;
    // Number of right/left points.
    unsigned int sidePoints = sail[0].right.size();
    // Number of bottom/top points.
    unsigned int seamPoints = sail[0].bottom.size();

    unsigned int k = 0, tries = 0;
    bool isLastPanel = false;

    /* Create the array of the edges of the sail on which the right end of each seam is. */
    IntersectionType rightEdge[MAX_PANELS];

    /* define seamVector as the vector parrallel to the leech vector (peak-clew)*/
    CVector3d seamVector = leechV.normalized();
    CSubSpace seamLine;

    /* create variables for the development and edge corrections */
    CPoint3d pt(0, 0, 0); // test point

    /* create variable for panel width correction */
    std::vector<CVector3d> seamDeviation(seamPoints);
    std::vector<CVector3d> previousDeviation(seamPoints);

    /* seam 0 is on the leech of the sail ending at the peak */
    seamLeft[0] = clew;
    seamRight[0] = peak;
    rightEdge[0] = GaffIntersection;

    /** Lay the panels parallel to the leech, from the leech toward the tack */

    for (npanel = 1; npanel < MAX_PANELS - 1; npanel++) {
        // Current excess of width.
        real excess = 0;
        // Distance to the next seam.
        real step = clothW - seamW;
        tries = 0;

        /* Loop for optimising the seam position to fit cloth width */
        do {
            tries++;
            isLastPanel = false;

            pt = seamLeft[npanel - 1] + step * leechVP;
            seamLine = CSubSpace::line(pt, seamVector);
            seamLeft[npanel] = seamLine.intersectionPoint(footLine, "seam and foot");

            if (seamLeft[npanel].x() <= tack.x()) {
                // Last panel.
                step = CVector3d::dotProduct(tack - seamLeft[npanel - 1], leechVP);
                seamLeft[npanel] = tack;
                seamRight[npanel] = tack;
                rightEdge[npanel] = LuffIntersection;
                isLastPanel = true;
            } else { // normal panel
                seamRight[npanel] = seamLine.intersectionPoint(gaffLine, "seam and gaff");

                if (CVector3d::dotProduct(seamRight[npanel] - head, gaffV) > 0)
                    rightEdge[npanel] = GaffIntersection;
                else {
                    seamRight[npanel] = seamLine.intersectionPoint(luffLine, "seam and luff");
                    rightEdge[npanel] = LuffIntersection;
                }
            }

            // fill right side points
            if (rightEdge[npanel - 1] == LuffIntersection
                && rightEdge[npanel] == LuffIntersection) {
                // Full luff.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         LUFF_EDGE, seamVector);
            } else if (rightEdge[npanel - 1] == GaffIntersection
                       && rightEdge[npanel] == LuffIntersection) {
                // Gaff-head-luff.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], head, seamRight[npanel],
                         GAFF_EDGE, LUFF_EDGE, seamVector);
            } else {
                // Full gaff.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         GAFF_EDGE, seamVector);
            }
            // Fill left side points which are all on foot.
            fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel], FOOT_EDGE,
                     leechV);

            // fill bottom points
            sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);
            if (npanel == 1) {
                // bottom is on the leech
                for (k = 0; k < seamPoints; k++)
                    sail[npanel - 1].bottom[k] =
                            EdgeIntersect(LEECH_EDGE, sail[npanel - 1].bottom[k], leechVP);
            }

            /* fill top side points on seam */
            sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                      sail[npanel - 1].right[sidePoints - 1]);

            /* Go over all the points and calculate their z */
            sail[npanel - 1] = Zpanel(sail[npanel - 1]);

            /* Develop the current panel. The top of the last panel is a point,
             * so it cannot be used to align the panel.
             */
            if (npanel == 1)
                developed[npanel - 1] =
                        sail[npanel - 1].develop(isLastPanel ? ALIGN_BOTTOM : ALIGN_TOP);
            else
                developed[npanel - 1] = developNextPanel(sail[npanel - 1], previousDeviation);

            /* Straighten the top edge, except if this is the last panel. */
            if (!isLastPanel)
                seamDeviation = straightenTopEdge(developed[npanel - 1]);

            /* Width of the last panel, without the corners of hems. */
            const real bottomHemW = npanel == 1 ? leechHemW : 0;
            const real lastPanelW =
                    developed[npanel - 1].boundingRect().height() + hemsW + bottomHemW;

            /* Add the seam and hems allowance */
            if (isLastPanel)
                developed[npanel - 1].add6Hems(footHemW, footHemW, hemsW, hemsW, hemsW, bottomHemW);
            else
                developed[npanel - 1].add6Hems(footHemW, footHemW, seamW, hemsW, hemsW, bottomHemW);

            /* Check the width of developed panel and store excess */
            excess = (isLastPanel ? lastPanelW : developed[npanel - 1].boundingRect().height())
                    - clothW;

            // If the last panel is too wide, split it.
            step = isLastPanel ? step / 2 : reduceStep(step, excess);

        } while (excess > 0 && tries < 9);
        /* loop as long the excess of width is positive AND counter < 9 */

        previousDeviation = seamDeviation;

        /* Now we reposition the developed panel such that bottom left is X=0 Y=0 */
        developed[npanel - 1].reframe();

        /* check if peak has been reached to break off */
        if (isLastPanel)
            break;

    } /* Loop FOR next seam */

    if (npanel == MAX_PANELS - 1)
        throw layout_error("CSailWorker::LayoutVertical -4 : MAX_PANELS without reaching tack, do "
                           "increase cloth width ");

    /* Drop the unused panels. */
    sail.resize(npanel);
    developed.resize(npanel);
    flatsail = developed;

    dispsail = prepareDisplaySail(flatsail, 2 * seamW + 10);

    return sail;
} /* end layout vertical cut //////// */

/** Creates a WING with horizontal cut layout.
 *  The panels are layed parrallel to the central line of the wing (horizontal cut)
 * @param flatsail the CPanelGroup object that will hold the developed sail
 * @param dispsail the CPanelGroup object that will hold the display
 *                 version of the developed sail
 * @return CPanelGroup
 */
CPanelGroup CSailWorker::LayoutWing(CPanelGroup &flatsail, CPanelGroup &dispsail) const
{
    /*  Create the arrays of points at the left and right ends of each seam,
    *   located on the straight edge of the sail (no round) */
    CPoint3d seamLeft[MAX_PANELS], seamRight[MAX_PANELS];

    /* Create the 3D sail and the corresponding developed sail. */
    CPanelGroup sail(MAX_PANELS);
    CPanelGroup developed(MAX_PANELS);

    /* Create number of panels */
    unsigned int npanel = 1;
    // Number of right/left points.
    unsigned int sidePoints = sail[0].right.size();
    // Number of bottom/top points.
    unsigned int seamPoints = sail[0].bottom.size();

    /* Angle of the half wing from X-Y plane */
    real alfa = degreesToRadians((180 - dihedralDeg) / 2);

    unsigned int j = 0, k = 0;
    bool isLastPanel = false;

    /* Create the array of the edges of the sail on which the left end of each seam is. */
    IntersectionType leftEdge[MAX_PANELS];

    /* define point ip for intersections */
    CPoint3d ip;

    /* define seamVector as the horizontal vector*/
    CVector3d seamVector(-1, 0, 0);
    CSubSpace seamLine;

    /* create variable for edge correction */
    std::vector<CVector3d> seamDeviation(seamPoints);
    std::vector<CVector3d> previousDeviation(seamPoints);

    /* seam 0 is on the foot of the sail ending at the clew */
    seamLeft[0] = tack;
    seamRight[0] = clew;
    leftEdge[0] = FootIntersection;

    /** Position the seams starting from the centre of the wing (foot) */
    for (npanel = 1; npanel < MAX_PANELS - 1; npanel++) {
        seamRight[npanel] = seamRight[npanel - 1]
                + (clothW - seamW) / CVector3d::dotProduct(seamVector, leechVP)
                        * leechV.normalized();
        seamLine = CSubSpace::line(seamRight[npanel], seamVector);

        // We are above peak, stop last panel.
        if (CVector3d::dotProduct(seamRight[npanel] - peak, leechV) > 0) {
            isLastPanel = true;
            seamRight[npanel] = peak;
            // Check on which side of the sail the previous seam ends.
            if (leftEdge[npanel - 1] == FootIntersection) { // previous seam on foot
                seamLeft[npanel] = head;
                leftEdge[npanel] = LuffIntersection;
                // Left points on foot-tack-luff.
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], tack, seamLeft[npanel],
                         FOOT_EDGE, LUFF_EDGE, seamVector);
            } else if (leftEdge[npanel - 1] == LuffIntersection) { // left points on luff
                seamLeft[npanel] = head;
                leftEdge[npanel] = LuffIntersection;
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel], LUFF_EDGE,
                         seamVector);
            } else { // left points on gaff
                seamLeft[npanel] = seamLeft[npanel - 1];
                leftEdge[npanel] = GaffIntersection;
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel], GAFF_EDGE,
                         seamVector);
            }

            // Fill right points on leech.
            fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel], LEECH_EDGE,
                     seamVector);

            // fill bottom points
            sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);

            // fill top  points
            sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                      sail[npanel - 1].right[sidePoints - 1]);

            // move all top points of top panel to gaff curve
            for (k = 1; k < seamPoints - 1; k++)
                sail[npanel - 1].top[k] =
                        EdgeIntersect(GAFF_EDGE, sail[npanel - 1].top[k],
                                      CVector3d(head.y() - peak.y(), peak.x() - head.x(), 0));
            // end peak panel
        } else // normal panel
        {
            /* find position of luff/seam intersection relative to tack and head */
            ip = seamLine.intersectionPoint(luffLine, "seam and luff");

            if (CVector3d::dotProduct(ip - tack, luffV) <= 0) { // seam intersects foot
                seamLeft[npanel] = seamLine.intersectionPoint(footLine, "seam and foot");
                leftEdge[npanel] = FootIntersection;

                if (npanel == 1) { // set lower edge to start at same point seamLeft
                    seamLeft[0] = seamLeft[npanel];
                    leftEdge[0] = FootIntersection;
                }
            } else if (CVector3d::dotProduct(ip - head, luffV) > 0) { // seam intersects gaff
                seamLeft[npanel] = seamLine.intersectionPoint(gaffLine, "seam and gaff");
                leftEdge[npanel] = GaffIntersection;
            } else {
                // seam intersects luff
                seamLeft[npanel] = ip;
                leftEdge[npanel] = LuffIntersection;
                if (npanel == 1) {
                    // force seam 0 to start at the tack
                    seamLeft[0] = tack;
                    leftEdge[0] = LuffIntersection;
                }
            }

            /* We now add the intermediate points on all sides of the normal panel  */

            /* Below is the code for the left side depending
            *  on leftEdge for the top side and bottom side
            */
            if (leftEdge[npanel - 1] == FootIntersection && leftEdge[npanel] == FootIntersection) {
                // Full foot.
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel], FOOT_EDGE,
                         seamVector);
            } else if (leftEdge[npanel - 1] == LuffIntersection
                       && leftEdge[npanel] == LuffIntersection) {
                // Full luff.
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel], LUFF_EDGE,
                         seamVector);
            } else if (leftEdge[npanel - 1] == GaffIntersection
                       && leftEdge[npanel] == GaffIntersection) {
                // Full gaff.
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel], GAFF_EDGE,
                         seamVector);
            } else if (leftEdge[npanel - 1] == FootIntersection
                       && leftEdge[npanel] == LuffIntersection) {
                // Foot-tack-luff.
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], tack, seamLeft[npanel],
                         FOOT_EDGE, LUFF_EDGE, seamVector);
            } else if (leftEdge[npanel - 1] == LuffIntersection
                       && leftEdge[npanel] == GaffIntersection) {
                // Luff-head-gaff.
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], head, seamLeft[npanel],
                         LUFF_EDGE, GAFF_EDGE, seamVector);
            } // end IF ELSE for left side

            /* Below is the code for the intermediate points of the right side
            *  which are all on the leech for a crosscut layout.
            */
            fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel], LEECH_EDGE,
                     seamVector);

            /* Below is the code for the intermediate points of the top and bottom sides.
            *  The first point is identical to the last point of the left side
            *  The last point is identical to the last point of the right side
            */
            sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                      sail[npanel - 1].right[sidePoints - 1]);
            sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);

            /* Below is the code for the intermediate points of the bottom side of first panel  */
            if (npanel == 1) { // move bottom side of first panel to foot curve
                for (k = 1; k < seamPoints - 1; k++)
                    sail[0].bottom[k] =
                            EdgeIntersect(FOOT_EDGE, sail[0].bottom[k], CVector3d(0, -1, 0));
            }
        } // end else normal panel ///////////////// */

        /* Go over all the points and calculate their z */
        sail[npanel - 1] = Zpanel(sail[npanel - 1]);

        /* Rotate the panel by the dihedral angle */
        sail[npanel - 1] = sail[npanel - 1].rotated(tack, alfa, XAXIS);

        /* If it is the first panel, then cut the foot to tack level */
        if (npanel == 1) {
            for (k = 0; k < seamPoints - 1; k++)
                sail[0].bottom[k].setY(tack.y());

            sail[0].left[0].setY(tack.y());
            sail[0].right[0].setY(tack.y());
        }

        /* Develop the current panel */
        if (npanel == 1)
            developed[npanel - 1] = sail[npanel - 1].develop(ALIGN_TOP);
        else
            developed[npanel - 1] = developNextPanel(sail[npanel - 1], previousDeviation);

        /* Straighten the top edge, except if this is the last panel. */
        if (!isLastPanel)
            seamDeviation = straightenTopEdge(developed[npanel - 1]);

        /* Add the seam and hems allowance to wing horizontal layout */
        if (npanel == 1)
            developed[npanel - 1].add6Hems(hemsW, hemsW, seamW, leechHemW, leechHemW, footHemW);
        else if (isLastPanel)
            developed[npanel - 1].add6Hems(hemsW, hemsW, hemsW, leechHemW, leechHemW, 0);
        else
            developed[npanel - 1].add6Hems(hemsW, hemsW, seamW, leechHemW, leechHemW, 0);

        /* Reset the previous panel deviation to the current panel */
        previousDeviation = seamDeviation;

        /* Reposition the developed panel such that
        *  bottom minimum is Y=0 AND most left is X=0
        */
        developed[npanel - 1].reframe();

        /* check if peak has been reached to break off */
        if (isLastPanel)
            break;
    } /* loop FOR next seam ///////////// */

    if (npanel == MAX_PANELS - 1)
        throw layout_error("CSailWorker::LayoutWing -4 : got to MAX_PANELS without reaching head, "
                           "do increase cloth width ");

    /* Drop the unused panels. */
    sail.resize(npanel);
    developed.resize(npanel);

    const real spacing = 2 * seamW + 25;
    dispsail = prepareDisplaySail(developed, spacing, RotatePanels);

    /* Add the other half of the wing, and display its development above the first one. */
    const CVector3d offset(0, dispsail.boundingRect().height() + spacing, 0);
    for (j = 0; j < npanel; j++) {
        CPanel mirrored = sail[j];
        for (CSide *side : { &mirrored.left, &mirrored.right, &mirrored.top, &mirrored.bottom })
            for (CPoint3d &point : *side)
                point.setY(-point.y());

        sail.push_back(mirrored);
        developed.push_back(developed[j]);
        dispsail.push_back(dispsail[j] + offset);
    }
    flatsail = developed;

    return sail;
} /* end layoutWing = cross cut or horizontal //////////////////// */

/** Creates a radial cut sail.
 *
 * @param flatsail the CPanelGroup object that will hold the developed sail
 * @param dispsail the CPanelGroup object that will hold the display
 *                 version of the developed sail
 * @return CPanelGroup
 */
CPanelGroup CSailWorker::LayoutRadial(CPanelGroup &flatsail, CPanelGroup &dispsail) const
{
    // Files can hold numbers which the dialog does not allow.
    if (nbSections < 1 || nbSections > MAX_SECTIONS)
        throw layout_error("CSailWorker::LayoutRadial : the number of sections is out of range");
    if (nbLuffGores >= nbGores || nbGores > MAX_PANELS)
        throw layout_error("CSailWorker::LayoutRadial : the number of gores is out of range");

    unsigned int section = 0, j = 0, k = 0, a = 1, b = 1;
    // Limit of luff gores.
    unsigned int luffGores = nbLuffGores;
    // Number of central panels.
    unsigned int centralGores = 0;
    real x = 0, xm = 0, xp = 0, ym = 0;

    CPoint3d pt0, pt1, pt2, pt3, pt4, ptCentre, ptFoot; // points

    /* Create the 3D sail and the corresponding developed sail. */
    CPanelGroup sail(MAX_PANELS);
    CPanelGroup developed(MAX_PANELS);

    /* create number of panels */
    unsigned int npanel = 1;
    // Number of right/left points.
    unsigned int sidePoints = sail[0].right.size();
    // Number of bottom/top points.
    unsigned int seamPoints = sail[0].bottom.size();
    // Number of panels of each section.
    unsigned int nps[MAX_SECTIONS + 1];

    /* create variables for the development and edge corrections */
    CVector3d v(0, 0, 0);

    // Ends of the horizontal seams on the luff and on the leech, and the matching lines.
    CPoint3d luffH[MAX_SECTIONS + 1], leechH[MAX_SECTIONS + 1];
    CSubSpace seamH[MAX_SECTIONS + 1];
    CSubSpace seamLine;

    section = 0;
    luffH[section] = tack;
    leechH[section] = clew;
    seamH[section] = footLine;

    for (section = 1; section < nbSections; section++) {
        pt1 = tack + luffV * (real(section) / nbSections);
        pt2 = clew + leechV * (real(section) / nbSections);
        luffH[section] = EdgeIntersect(LUFF_EDGE, pt1, CVector3d(pt1 - pt2));
        leechH[section] = EdgeIntersect(LEECH_EDGE, pt2, CVector3d(pt2 - pt1));
        seamH[section] =
                CSubSpace::line(luffH[section], CVector3d(leechH[section] - luffH[section]));
    }

    // One more horizontal line than nbSections.
    section = nbSections;
    luffH[section] = head;
    leechH[section] = peak;
    seamH[section] = gaffLine;

    /*  Create arrays of points on luff and leech catenaries
    *   Luff and leech catenaries are the lines going from each side
    *     of the middle panel of the gaff to the tack and clew.
    *   They separate the surface of the sail in 3 zones:
    *     the luff zone, the central zone and the leech zone.
    *   The luff and leech zone have the same number of radial
    *     panels from top to bottom while in the central zone
    *     the number of panels increase by one at each section.
    */
    CPoint3d luffCatenary[MAX_SECTIONS + 1], leechCatenary[MAX_SECTIONS + 1];

    // top point on luff catenary
    pt0 = head + gaffV * (real(luffGores) / real(nbGores));
    luffCatenary[nbSections] = pt0;

    // top point on leech catenary
    pt0 = head + gaffV * (real(luffGores + 1) / real(nbGores));
    leechCatenary[nbSections] = pt0; // top of leech catenary

    // other points on both catenaries
    for (section = nbSections - 1; section > 0; section--) {
        pt0 = tack + footV * (real(section) / real(nbSections)) * (real(luffGores) / real(nbGores));
        seamLine = CSubSpace::line(luffCatenary[section + 1],
                                   CVector3d(pt0 - luffCatenary[section + 1]));
        luffCatenary[section] = seamH[section].intersectionPoint(seamLine, "luffCatenary");

        pt0 = clew
                - footV * (real(section) / real(nbSections))
                        * (real(nbGores - luffGores) / real(nbGores));
        seamLine = CSubSpace::line(leechCatenary[section + 1],
                                   CVector3d(pt0 - leechCatenary[section + 1]));
        leechCatenary[section] = seamH[section].intersectionPoint(seamLine, "leechCatenary");
    }

    section = 0;
    luffCatenary[section] = tack;
    leechCatenary[section] = clew;

    /* Now we cut the radial panels
    *  Panels are oriented with lower and upper edges on vertical catenary
    *  Bottom side is on luff side and top side is on leech side
    *  Left side is at the top of each section
    *  pt1 pt2 are the end point of bottom side with
    *  pt1 = top of horizontal section, pt2 = bottom of horizontal section
    *  The seams between sections are twice the normal seam width
    */
    npanel = 0;
    centralGores = 0;

    /** Lay the panels from the top section downward to the foot section. */
    for (section = nbSections; section > 0; section--) {
        // The section has one more central panel than the one above, and one less side panel than gores.
        if (npanel + centralGores + nbGores > MAX_PANELS)
            throw layout_error("CSailWorker::LayoutRadial : too many panels, do reduce the number "
                               "of gores or sections");

        // Counter of panels in current section.
        nps[section] = 0;
        /* Cutting the luff side panels
         *  which are left of the catenary separating the vertical zones
         */
        for (j = 1; j <= luffGores; j++) {
            if (j == 1) { // place bottom end points on luff catenary
                pt1 = luffH[section];
                pt2 = luffH[section - 1];

                sail[npanel].bottom.fill(pt1, pt2);

                for (k = 1; k < seamPoints - 1; k++)
                    sail[npanel].bottom[k] =
                            EdgeIntersect(LUFF_EDGE, sail[npanel].bottom[k],
                                          CVector3d(luffH[section - 1] - leechH[section - 1]));
            } else { // copy previous points
                pt1 = pt3;
                pt2 = pt4;
                sail[npanel].bottom.fill(pt1, pt2);
            }

            // we compute the top end points
            pt3 = luffH[section]
                    + CVector3d(luffCatenary[section] - luffH[section]) * (real(j) / luffGores);
            if (section == nbSections)
                pt3 = EdgeIntersect(GAFF_EDGE, pt3, gaffVP);

            pt4 = luffH[section - 1]
                    + CVector3d(luffCatenary[section - 1] - luffH[section - 1])
                            * (real(j) / luffGores);

            // we fill the other edges
            sail[npanel].top.fill(pt3, pt4);
            sail[npanel].left.fill(pt1, pt3);
            sail[npanel].right.fill(pt2, pt4);

            if (section == nbSections) {
                for (k = 1; k < sidePoints - 1; k++)
                    sail[npanel].left[k] = EdgeIntersect(GAFF_EDGE, sail[npanel].left[k], gaffVP);
            }

            // We compute Z
            sail[npanel] = Zpanel(sail[npanel]);

            // We develop the current panel
            developed[npanel] = sail[npanel].develop(ALIGN_TOP);

            // We add the seams and hems allowance
            if (section == nbSections) {
                if (j == 1)
                    developed[npanel].addHems(hemsW, seamW, 0, hemsW);
                else
                    developed[npanel].addHems(hemsW, seamW, 0, 0);
            } else if (j == 1)
                developed[npanel].addHems(2 * seamW, seamW, 0, hemsW);
            else
                developed[npanel].addHems(2 * seamW, seamW, 0, 0);

            nps[section]++;
            npanel++;
        }

        /*  Cut the middle panels which are between the
         *  vertical catenaries luff and leech sides. */
        if (section > 1) {
            // We add one more central panel than section above.
            centralGores++;
            a = int(floor(real(centralGores) / 2));
            b = int(ceil(real(centralGores) / 2));

            // we initialise the bottom end points
            pt3 = luffCatenary[section];
            if (section == nbSections)
                pt3 = EdgeIntersect(GAFF_EDGE, pt3, gaffVP);

            pt4 = luffCatenary[section - 1];

            // we now compute the other points
            for (j = 1; j <= centralGores; j++) {
                pt1 = pt3;
                pt2 = pt4;
                pt4 = luffCatenary[section - 1]
                        + CVector3d(leechCatenary[section - 1] - luffCatenary[section - 1])
                                * (real(j) / centralGores);

                if (centralGores < 4) {
                    pt3 = luffCatenary[section]
                            + CVector3d(leechCatenary[section] - luffCatenary[section])
                                    * (real(j) / centralGores);
                    if (section == nbSections)
                        pt3 = EdgeIntersect(GAFF_EDGE, pt3, gaffVP);
                } else {
                    if (j < a) // before middle point
                    {
                        pt3 = luffCatenary[section]
                                + CVector3d(leechCatenary[section] - luffCatenary[section])
                                        * (real(j) / (centralGores - 1));
                    } else if (j > b) // after middle point
                    {
                        pt3 = luffCatenary[section]
                                + CVector3d(leechCatenary[section] - luffCatenary[section])
                                        * (real(j - 1) / (centralGores - 1));
                    } else {
                        pt3 = luffCatenary[section]
                                + CVector3d(leechCatenary[section] - luffCatenary[section])
                                        * (real(j) / centralGores);
                    }
                }

                // we fill the 4 edges
                sail[npanel].left.fill(pt1, pt3);
                sail[npanel].right.fill(pt2, pt4);
                sail[npanel].bottom.fill(pt1, pt2);
                sail[npanel].top.fill(pt3, pt4);

                if (section == nbSections) {
                    for (k = 1; k < sidePoints - 1; k++)
                        sail[npanel].left[k] =
                                EdgeIntersect(GAFF_EDGE, sail[npanel].left[k], gaffVP);
                }

                // Now we go over all the points and calculate their z
                sail[npanel] = Zpanel(sail[npanel]);

                // We develop the current panel
                developed[npanel] = sail[npanel].develop(ALIGN_TOP);

                // We add the seams and hems allowance
                if (section == nbSections)
                    developed[npanel].addHems(hemsW, seamW, 0, 0);
                else
                    developed[npanel].addHems(2 * seamW, seamW, 0, 0);

                nps[section]++;
                npanel++;
            }
        } else // h = 1 middle panels of bottom section
        {
            // luff side central
            for (j = 1; j <= (centralGores / 2); j++) {
                pt1 = luffCatenary[section]
                        + CVector3d(leechCatenary[section] - luffCatenary[section])
                                * (real(j - 1) / centralGores);
                pt2 = tack;

                pt3 = luffCatenary[section]
                        + CVector3d(leechCatenary[section] - luffCatenary[section])
                                * (real(j) / centralGores);
                pt4 = pt2;

                ptCentre = pt3; // memorise last point on horizontal seam 1

                sail[npanel].left.fill(pt1, pt3);
                sail[npanel].right.fill(pt2, pt4);
                sail[npanel].bottom.fill(pt1, pt2);
                sail[npanel].top.fill(pt3, pt4);

                // compute Z
                sail[npanel] = Zpanel(sail[npanel]);

                // We develop the current panel
                developed[npanel] = sail[npanel].develop(ALIGN_TOP);

                // We add the seams allowance
                developed[npanel].addHems(2 * seamW, seamW, 0, 0);

                nps[section]++;
                npanel++;
            }

            // Lower central panels, on both sides.
            pt0 = (luffCatenary[nbSections] + leechCatenary[nbSections]) * 0.5;
            ptFoot = EdgeIntersect(FOOT_EDGE, ptCentre, CVector3d(ptCentre - pt0));
            // Intersections are less accurate when slanted, so put this point on the foot
            // in the same way as the other points of the edge.
            ptFoot = EdgeIntersect(FOOT_EDGE, ptFoot, footVP);

            // Keep room for the panels which are left to lay.
            const unsigned int leechPanels =
                    centralGores - centralGores / 2 + nbGores - luffGores - 1;
            const unsigned int maxFootGores = (MAX_PANELS - npanel - leechPanels) / 2;
            const real minFootGores =
                    std::max(real(2), std::floor((ptFoot - ptCentre).length() / clothW));
            if (minFootGores > maxFootGores)
                throw layout_error("CSailWorker::LayoutRadial : too many foot panels, do increase "
                                   "cloth width");

            // The seams, the foot round and the angle of the panels can make them wider
            // than the cloth.
            unsigned int footGores = minFootGores;
            CPanelGroup footSail, footDeveloped;
            layRadialFoot(ptCentre, ptFoot, footGores, footSail, footDeveloped);
            while (footGores < maxFootGores && !fitCloth(footDeveloped, clothW)) {
                footGores++;
                layRadialFoot(ptCentre, ptFoot, footGores, footSail, footDeveloped);
            }

            for (k = 0; k < footSail.size(); k++) {
                sail[npanel] = footSail[k];
                developed[npanel] = footDeveloped[k];
                nps[section]++;
                npanel++;
            }

            // leech side central
            for (j = centralGores / 2 + 1; j <= centralGores; j++) {
                pt1 = luffCatenary[section]
                        + CVector3d(leechCatenary[section] - luffCatenary[section])
                                * (real(j - 1) / centralGores);
                pt2 = clew;

                pt3 = luffCatenary[section]
                        + CVector3d(leechCatenary[section] - luffCatenary[section])
                                * (real(j) / centralGores);
                pt4 = pt2;

                sail[npanel].left.fill(pt1, pt3);
                sail[npanel].right.fill(pt2, pt4);
                sail[npanel].bottom.fill(pt1, pt2);
                sail[npanel].top.fill(pt3, pt4);

                // compute Z
                sail[npanel] = Zpanel(sail[npanel]);

                // We develop the current panel
                developed[npanel] = sail[npanel].develop(ALIGN_TOP);

                // We add the seams allowance
                developed[npanel].addHems(2 * seamW, seamW, 0, 0);

                nps[section]++;
                npanel++;
            }
        }

        /* Cut the leech side panels */
        for (j = 1; j < (nbGores - luffGores); j++) {
            pt1 = leechCatenary[section]
                    + CVector3d(leechH[section] - leechCatenary[section])
                            * (real(j - 1) / (nbGores - luffGores - 1));
            if (section == nbSections)
                pt1 = EdgeIntersect(GAFF_EDGE, pt1, gaffVP);

            pt2 = leechCatenary[section - 1]
                    + CVector3d(leechH[section - 1] - leechCatenary[section - 1])
                            * (real(j - 1) / (nbGores - luffGores - 1));

            pt3 = leechCatenary[section]
                    + CVector3d(leechH[section] - leechCatenary[section])
                            * (real(j) / (nbGores - luffGores - 1));
            if (section == nbSections)
                pt3 = EdgeIntersect(GAFF_EDGE, pt3, gaffVP);

            pt4 = leechCatenary[section - 1]
                    + CVector3d(leechH[section - 1] - leechCatenary[section - 1])
                            * (real(j) / (nbGores - luffGores - 1));

            sail[npanel].bottom.fill(pt1, pt2);
            sail[npanel].top.fill(pt3, pt4);
            sail[npanel].left.fill(pt1, pt3);
            sail[npanel].right.fill(pt2, pt4);

            if (section == nbSections) {
                for (k = 1; k < sidePoints - 1; k++)
                    sail[npanel].left[k] = EdgeIntersect(GAFF_EDGE, sail[npanel].left[k], gaffVP);
            }

            if (j == nbGores - luffGores - 1) {
                for (k = 1; k < seamPoints - 1; k++)
                    sail[npanel].top[k] =
                            EdgeIntersect(LEECH_EDGE, sail[npanel].top[k],
                                          CVector3d(luffH[section - 1] - leechH[section - 1]));
            }

            // we compute Z
            sail[npanel] = Zpanel(sail[npanel]);

            // We develop the current panel
            developed[npanel] = sail[npanel].develop(ALIGN_TOP);

            // We add the seams and hems allowance
            if (section == nbSections) {
                if (j == nbGores - luffGores - 1)
                    developed[npanel].addHems(hemsW, leechHemW, 0, 0);
                else
                    developed[npanel].addHems(hemsW, seamW, 0, 0);
            } else if (j == nbGores - luffGores - 1)
                developed[npanel].addHems(2 * seamW, leechHemW, 0, 0);
            else
                developed[npanel].addHems(2 * seamW, seamW, 0, 0);

            nps[section]++;
            npanel++;
        }
    }

    /* Drop the unused panels. */
    sail.resize(npanel);
    developed.resize(npanel);
    flatsail = developed;

    /* Prepare the displays version of the developed sail */
    dispsail = flatsail;
    j = 0, section = nbSections, k = 0;
    v = CVector3d(0, 0, 0);
    xp = 0;
    xm = 0;
    ym = 0;

    for (j = 0; j < npanel; j++) {
        if (k == nps[section]) {
            // decrement section and offset x
            section--;
            k = 0;
            xp = xm + 2 * seamW + 20; // offset for next section
            v.setX(xp);
            v.setY(0);
        }

        // translation v to stack panel above previous panel
        dispsail[j] = dispsail[j] + v;

        CRect3d pRect = dispsail[j].boundingRect();
        ym = pRect.height();
        v.setY(v.y() + ym + 2 * seamW + 20); // adding offset to separate next panel vertically

        x = pRect.max.x();
        if (x > xm)
            xm = x;
        k++;
    }

    return sail;
} /* end layout radial cut ///////////// */

/** Creates a mitre cut sail with panels perpendicular to Leech and Foot.
 *
 * @param flatsail the CPanelGroup object that will hold the developed sail
 * @param dispsail the CPanelGroup object that will hold the display
 *                 version of the developed sail
 * @return CPanelGroup
 */
CPanelGroup CSailWorker::LayoutMitre(CPanelGroup &flatsail, CPanelGroup &dispsail) const
{
    /*  Create the arrays of points at the left and right ends of each seam,
     *   located on the straight edge of the sail (no round)
     */
    CPoint3d seamLeft[MAX_PANELS], seamRight[MAX_PANELS];

    /* Create the 3D sail and the corresponding developed sail. */
    CPanelGroup sail(MAX_PANELS);
    CPanelGroup developed(MAX_PANELS);

    /* create number of panels */
    unsigned int npanelFoot = 1, npanel = 1;
    // Number of right/left points.
    unsigned int sidePoints = sail[0].right.size();
    // Number of bottom/top points.
    unsigned int seamPoints = sail[0].bottom.size();

    unsigned int k = 0, tries = 0;
    bool isLastPanel = false;

    /* Create the arrays of the edges of the sail on which the left and right
     * ends of each seam are.
     */
    IntersectionType leftEdge[MAX_PANELS], rightEdge[MAX_PANELS];

    /* define point ip for intersections */
    CPoint3d ip;
    /* seam Line */
    CSubSpace seamLine;

    /* create variables for the development and edge corrections */
    CPoint3d pt(0, 0, 0); // test point

    /* create variable for edge correction */
    std::vector<CVector3d> seamDeviation(seamPoints);
    std::vector<CVector3d> previousDeviation(seamPoints);

    /** Mitre Hem Width is set at twice the Seam Width. */
    real mitreHemW = 2 * seamW;

    /* seam 0 is on the foot of the sail ending at the clew */
    seamLeft[0] = clew;
    seamRight[0] = clew;
    leftEdge[0] = FootIntersection;
    rightEdge[0] = MitreIntersection;

    /* Distances from the clew along the foot. The luff extends past the tack
     * if the angle at the tack is obtuse, so the foot panels end either at the
     * tack or where the mitre meets the luff.
     */
    const CVector3d footU = footV.normalized();
    const real tackDist = CVector3d::dotProduct(clew - tack, footU);
    const real mitreLuffDist = CVector3d::dotProduct(clew - mitreLuffPt, footU);
    const real luffStart = std::min(tackDist, mitreLuffDist);
    const real footEnd = std::max(tackDist, mitreLuffDist);

    /* If the luff is almost parallel to the seams, they must not cross it. */
    const bool avoidLuff = footEnd - luffStart < clothW / 2;

    /** First Cut the foot panels perpendicular to the foot,
     *  starting at the clew and moving toward the tack. */

    for (npanel = 1; npanel < (MAX_PANELS / 2) - 1; npanel++) {
        // Current excess of width.
        real excess = 0;
        // Distance to the next seam.
        real step = clothW - seamW;
        tries = 0;

        /* Loop for optimising the seam position to fit cloth width */
        do {
            tries++;

            // Move base point along the foot.
            const real prevDist = CVector3d::dotProduct(clew - seamLeft[npanel - 1], footU);
            isLastPanel = prevDist + step >= footEnd;
            if (isLastPanel)
                step = footEnd - prevDist;
            else if (avoidLuff && prevDist < luffStart && prevDist + step > luffStart)
                step = luffStart - prevDist;

            pt = seamLeft[npanel - 1] - step * footU;
            seamLine = CSubSpace::line(pt, footVP);

            if (isLastPanel) {
                // Last panel.
                if (leftEdge[npanel - 1] == LuffIntersection) {
                    seamLeft[npanel] = mitreLuffPt;
                    leftEdge[npanel] = LuffIntersection;
                } else {
                    seamLeft[npanel] = tack;
                    leftEdge[npanel] = FootIntersection;
                }

                if (rightEdge[npanel - 1] == MitreIntersection) {
                    seamRight[npanel] = mitreLuffPt;
                    rightEdge[npanel] = MitreIntersection;
                } else {
                    seamRight[npanel] = tack;
                    rightEdge[npanel] = LuffIntersection;
                }
            } else {
                // Normal panel.
                if (prevDist + step <= tackDist + EPS_DISTANCE) {
                    seamLeft[npanel] = seamLine.intersectionPoint(footLine, "seam and foot");
                    leftEdge[npanel] = FootIntersection;
                } else {
                    seamLeft[npanel] = seamLine.intersectionPoint(luffLine, "seam and luff");
                    leftEdge[npanel] = LuffIntersection;
                }

                seamRight[npanel] = seamLine.intersectionPoint(mitreLine, "seam and mitre");
                if (CVector3d::dotProduct(seamRight[npanel] - mitreLuffPt, mitreV) > EPS_DISTANCE) {
                    rightEdge[npanel] = LuffIntersection;
                    seamRight[npanel] = seamLine.intersectionPoint(luffLine, "seam and luff");
                } else {
                    rightEdge[npanel] = MitreIntersection;
                }
            }

            // fill right side points
            if (rightEdge[npanel - 1] == LuffIntersection
                && rightEdge[npanel] == LuffIntersection) {
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         LUFF_EDGE, footVP);
            } else if (rightEdge[npanel - 1] == MitreIntersection
                       && rightEdge[npanel] == LuffIntersection) {
                sail[npanel - 1].right.fill(seamRight[npanel - 1], mitreLuffPt, seamRight[npanel]);

                for (k = sidePoints / 2 + 1; k < sidePoints; k++)
                    sail[npanel - 1].right[k] =
                            EdgeIntersect(LUFF_EDGE, sail[npanel - 1].right[k], footVP);
            } else { // std::cout <<  "CSailWorker::LayoutMitre full mitre" << std::endl;
                sail[npanel - 1].right.fill(seamRight[npanel - 1], seamRight[npanel]);
            }

            // Fill left side points. Points on the luff are moved along the foot
            // as the luff can be close to parallel to the seam.
            if (leftEdge[npanel - 1] == LuffIntersection) {
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel], LUFF_EDGE,
                         footV);
                if (isLastPanel)
                    sail[npanel - 1].left[sidePoints - 1] = mitreLuffPt;
            } else if (leftEdge[npanel] == LuffIntersection) {
                sail[npanel - 1].left.fill(seamLeft[npanel - 1], tack, seamLeft[npanel]);
                for (k = 0; k < sidePoints / 2; k++)
                    sail[npanel - 1].left[k] =
                            EdgeIntersect(FOOT_EDGE, sail[npanel - 1].left[k], footVP);
                for (k = sidePoints / 2 + 1; k < sidePoints; k++)
                    sail[npanel - 1].left[k] =
                            EdgeIntersect(LUFF_EDGE, sail[npanel - 1].left[k], footV);
            } else {
                fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel], FOOT_EDGE,
                         footVP);
            }

            // fill the intermediate points of bottom side
            sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);

            // fill the intermediate points of top side on seam
            sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                      sail[npanel - 1].right[sidePoints - 1]);
            if (isLastPanel && leftEdge[npanel] == FootIntersection
                && rightEdge[npanel] == MitreIntersection) {
                for (k = 0; k < seamPoints; k++)
                    sail[npanel - 1].top[k] =
                            EdgeIntersect(LUFF_EDGE, sail[npanel - 1].top[k], footV);
            }

            /* Go over all the points of the foot panel and calculate their z */
            sail[npanel - 1] = Zpanel(sail[npanel - 1]);

            /* Now we develop the current foot panel */
            if (npanel == 1)
                developed[npanel - 1] = sail[npanel - 1].develop(ALIGN_TOP);
            else
                developed[npanel - 1] = developNextPanel(sail[npanel - 1], previousDeviation);

            /* Straighten the top edge, except if this is the last panel. */
            if (!isLastPanel)
                seamDeviation = straightenTopEdge(developed[npanel - 1]);

            /* Width of the last panel. It does not include the corners of hems,
             * which can extend far from the panel.
             */
            const real lastPanelW = developed[npanel - 1].boundingRect().height() + hemsW;

            /* Add the seam and hems allowance to the foot panels */
            const real lowerHemW = leftEdge[npanel - 1] == LuffIntersection ? hemsW : footHemW;
            const real upperHemW = leftEdge[npanel] == LuffIntersection ? hemsW : footHemW;
            if (isLastPanel)
                developed[npanel - 1].add6Hems(lowerHemW, upperHemW, hemsW, 0, 0, 0);
            else {
                if (rightEdge[npanel - 1] == LuffIntersection
                    && rightEdge[npanel] == LuffIntersection)
                    developed[npanel - 1].add6Hems(lowerHemW, upperHemW, seamW, hemsW, hemsW, 0);
                else if (rightEdge[npanel - 1] == MitreIntersection
                         && rightEdge[npanel] != MitreIntersection)
                    developed[npanel - 1].add6Hems(lowerHemW, upperHemW, seamW, hemsW, 0, 0);
                else
                    developed[npanel - 1].add6Hems(lowerHemW, upperHemW, seamW, 0, 0, 0);
            }
            /* Check the width of developed foot panel. */
            excess = (isLastPanel ? lastPanelW : developed[npanel - 1].boundingRect().height())
                    - clothW;

            // If the last panel is too wide, split it.
            step = isLastPanel ? step / 2 : reduceStep(step, excess);
        } while (excess > 0 && tries < 9);
        /* loop as long the excess of width is positive AND counter < 9 */

        previousDeviation = seamDeviation;

        /* Now we reposition the developed panel such that bottom left is X=0 Y=0 */
        developed[npanel - 1].reframe();

        /* check if peak has been reached to break off */
        if (isLastPanel)
            break;
    } /* Loop FOR next foot panel seam /////////// */

    /* Store the number of panels in foot */
    npanelFoot = npanel;
    if (npanel == MAX_PANELS / 2 - 1)
        throw layout_error("CSailWorker::LayoutMitre -5 : Foot got to MAX_PANELS/2 without "
                           "reaching tack, do increase cloth width.");

    seamLeft[npanel] = clew;
    seamRight[npanel] = clew;
    leftEdge[npanel] = MitreIntersection;
    rightEdge[npanel] = LeechIntersection;

    /** Then lay the leech panels perpendicular to the leech,
     *  starting from clew and moving upwards to the peak.  */

    // On wide sails with a short luff, the mitre passes above the head.
    const bool mitreMeetsLuff =
            CVector3d::dotProduct(head - mitreLuffPt, luffV.normalized()) > EPS_DISTANCE;

    isLastPanel = false;
    for (npanel = npanel + 1; npanel < MAX_PANELS - 1; npanel++) {
        // Current excess of width.
        real excess = 0;
        // Distance to the next seam.
        real step = clothW - seamW;
        tries = 0;

        /* Loop for optimising the seam position to fit cloth width */
        do {
            tries++;
            isLastPanel = false;
            seamRight[npanel] = seamRight[npanel - 1] + step * leechV.normalized();
            rightEdge[npanel] = LeechIntersection;
            seamLine = CSubSpace::line(seamRight[npanel], leechVP);

            if (CVector3d::dotProduct(seamRight[npanel] - peak, leechV) >= 0) {
                // We are above peak, stop last panel.
                step = CVector3d(peak - seamRight[npanel - 1]).length();
                isLastPanel = true;
                seamRight[npanel] = peak;

                // Check on which side of the sail the previous seam ends.
                if (leftEdge[npanel - 1] == MitreIntersection) { // previous seam on mitre
                    seamLeft[npanel] = head;
                    leftEdge[npanel] = LuffIntersection;
                    // left points on mitrePt-head
                    sail[npanel - 1].left.fill(seamLeft[npanel - 1], mitreLuffPt, seamLeft[npanel]);

                    for (k = sidePoints / 2 + 1; k < sidePoints; k++)
                        sail[npanel - 1].left[k] =
                                EdgeIntersect(LUFF_EDGE, sail[npanel - 1].left[k], leechVP);
                } else if (leftEdge[npanel - 1] == LuffIntersection) { // left points on luff
                    seamLeft[npanel] = head;
                    leftEdge[npanel] = LuffIntersection;
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             LUFF_EDGE, leechVP);
                } else { // left points on gaff
                    seamLeft[npanel] = peak;
                    leftEdge[npanel] = GaffIntersection;
                    sail[npanel - 1].left.fill(seamLeft[npanel - 1], seamLeft[npanel]);
                    for (k = 0; k < sidePoints - 1; k++)
                        sail[npanel - 1].left[k] =
                                EdgeIntersect(GAFF_EDGE, sail[npanel - 1].left[k], leechVP);
                }

                // Fill right points on leech.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         LEECH_EDGE, leechVP);

                // fill bottom points
                sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);

                // fill top  points
                sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                          sail[npanel - 1].right[sidePoints - 1]);

                // Move all top points to gaff curve.
                if (leftEdge[npanel] < GaffIntersection) {
                    for (k = 1; k < seamPoints - 1; k++)
                        sail[npanel - 1].top[k] = EdgeIntersect(
                                GAFF_EDGE, sail[npanel - 1].top[k],
                                CVector3d(head.y() - peak.y(), peak.x() - head.x(), 0));
                }
            } else // normal panel //////
            {
                /* find position of luff/seam intersection relative to tack and head
                 * the case when the intersection is not a point needs to be handled */
                ip = seamLine.intersectionPoint(mitreLine, "seam and mitre");

                if (CVector3d::dotProduct(ip - mitreLuffPt, mitreV) <= 0) { // seam intersects mitre
                    seamLeft[npanel] = ip;
                    leftEdge[npanel] = MitreIntersection;
                } else {
                    ip = seamLine.intersectionPoint(luffLine, "seam and luff");

                    if (CVector3d::dotProduct(ip - head, luffV) > 0) { // seam intersects gaff
                        seamLeft[npanel] = seamLine.intersectionPoint(gaffLine, "seam and gaff");
                        leftEdge[npanel] = GaffIntersection;
                    } else { // seam intersects luff
                        seamLeft[npanel] = ip;
                        leftEdge[npanel] = LuffIntersection;
                    }
                }

                /* The left side of a panel can only go around one corner, so end the seam
                 * at the head instead of going around both the end of the mitre and the head.
                 */
                bool aroundMitreEnd = leftEdge[npanel - 1] == MitreIntersection
                        && leftEdge[npanel] == LuffIntersection;
                if (mitreMeetsLuff && leftEdge[npanel - 1] == MitreIntersection
                    && leftEdge[npanel] == GaffIntersection) {
                    aroundMitreEnd = true;
                    step = CVector3d::dotProduct(head - seamRight[npanel - 1], leechV.normalized());
                    seamLeft[npanel] = head;
                    seamRight[npanel] = seamRight[npanel - 1] + step * leechV.normalized();
                }

                /* We now add intermediate points on all sides of the normal panel */

                /* Below is the code for the left side depending
                 *  on leftEdge for the top side and bottom side
                 */
                if (leftEdge[npanel - 1] == LuffIntersection
                    && leftEdge[npanel] == LuffIntersection) {
                    // Full luff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             LUFF_EDGE, leechVP);
                } else if (leftEdge[npanel - 1] == GaffIntersection
                           && leftEdge[npanel] == GaffIntersection) {
                    // Full gaff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel],
                             GAFF_EDGE, leechVP);
                } else if (leftEdge[npanel - 1] == LuffIntersection
                           && leftEdge[npanel] == GaffIntersection) {
                    // Luff-head-gaff.
                    fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], head, seamLeft[npanel],
                             LUFF_EDGE, GAFF_EDGE, leechVP);
                } else if (aroundMitreEnd) {
                    // Mitre-luff.
                    sail[npanel - 1].left.fill(seamLeft[npanel - 1], mitreLuffPt, seamLeft[npanel]);
                    for (k = 0; k < sidePoints / 2; k++)
                        sail[npanel - 1].left[k] =
                                MitreIntersect(sail[npanel - 1].left[k], leechVP);
                    for (k = sidePoints / 2 + 1; k < sidePoints; k++)
                        sail[npanel - 1].left[k] =
                                EdgeIntersect(LUFF_EDGE, sail[npanel - 1].left[k], leechVP);
                } else { // full mitre
                    sail[npanel - 1].left.fill(seamLeft[npanel - 1], seamLeft[npanel]);
                }

                // Fill the intermediate points of the right side.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         LEECH_EDGE, leechVP);

                // Fill the intermediate points of the top side of the leech panel
                sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                          sail[npanel - 1].right[sidePoints - 1]);

                // Fill the intermediate points of the bottom side of leech panel
                sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);

            } /* end else normal panel //////////////  */

            /* Now we go over all the points of the leech panel and calculate their z */
            sail[npanel - 1] = Zpanel(sail[npanel - 1]);

            /* Now we develop the current leech panel */
            if (npanel == npanelFoot + 1)
                developed[npanel - 1] = sail[npanel - 1].develop(ALIGN_TOP);
            else
                developed[npanel - 1] = developNextPanel(sail[npanel - 1], previousDeviation);

            /* Straighten the top edge, except if this is the last panel. */
            if (!isLastPanel)
                seamDeviation = straightenTopEdge(developed[npanel - 1]);

            /* Width of the last panel, without the corners of hems. */
            const real lastPanelW = developed[npanel - 1].boundingRect().height() + hemsW;

            /* Add the seam and hems allowance to leech panels */
            if (isLastPanel)
                developed[npanel - 1].add6Hems(leftEdge[npanel - 1] == MitreIntersection ? mitreHemW
                                                                                         : hemsW,
                                               hemsW, hemsW, leechHemW, leechHemW, 0);
            else {
                if (leftEdge[npanel - 1] < 5 && leftEdge[npanel] < 5)
                    developed[npanel - 1].add6Hems(hemsW, hemsW, seamW, leechHemW, leechHemW, 0);
                else if (leftEdge[npanel - 1] == 5 && leftEdge[npanel] < 5)
                    developed[npanel - 1].add6Hems(mitreHemW, hemsW, seamW, leechHemW, leechHemW,
                                                   0);
                else
                    developed[npanel - 1].add6Hems(mitreHemW, mitreHemW, seamW, leechHemW,
                                                   leechHemW, 0);
            }
            /* Check the width of developed leech panel. */
            excess = (isLastPanel ? lastPanelW : developed[npanel - 1].boundingRect().height())
                    - clothW;

            // If the last panel is too wide, split it.
            step = isLastPanel ? step / 2 : reduceStep(step, excess);
        } while (excess > 0 && tries < 9);
        /* loop as long the excess of width is positive AND counter < 9 */

        previousDeviation = seamDeviation;

        /* Now we reposition the developed panel such that bottom left is X=0 Y=0 */
        developed[npanel - 1].reframe();

        /* check if peak has been reached to break off */
        if (isLastPanel)
            break;
    } /* loop FOR next seam of leech panels */

    if (npanel == MAX_PANELS - 1)
        throw layout_error("CSailWorker::LayoutMitre -3 : Leech got to MAX_PANELS without reaching "
                           "head, you need to increase cloth width ");

    /* Drop the unused panels. */
    sail.resize(npanel);
    developed.resize(npanel);
    flatsail = developed;

    dispsail = prepareDisplaySail(flatsail, 2 * seamW + 10);

    return sail;
} /* end layoutMitre cut //////////////////// */

/** Creates a Mitre 2 cut sail with panels Parallel to Leech & Foot.
 *
 * @param flatsail the CPanelGroup object that will hold
 *   the developed sail
 * @param dispsail the CPanelGroup object that will hold
 *   the display version of the developed sail
 * @return CPanelGroup
 */

CPanelGroup CSailWorker::LayoutMitre2(CPanelGroup &flatsail, CPanelGroup &dispsail) const
{
    /*  Create the arrays of points at the left and right ends of each seam,
     *   located on the straight edge of the sail (no round)
     */
    CPoint3d seamLeft[MAX_PANELS], seamRight[MAX_PANELS];

    /* Create the 3D sail and the corresponding developed sail. */
    CPanelGroup sail(MAX_PANELS);
    CPanelGroup developed(MAX_PANELS);

    /* create number of panels */
    unsigned int npanelFoot = 1, npanel = 1;
    // Number of right/left points.
    unsigned int sidePoints = sail[0].right.size();
    // Number of bottom/top points.
    unsigned int seamPoints = sail[0].bottom.size();

    unsigned int k = 0, tries = 0, maxTries = 9;
    bool isLastPanel = false;

    /* Create the array of the edges of the sail on which the right end of each seam is. */
    IntersectionType rightEdge[MAX_PANELS];

    /* define seam line */
    CSubSpace seamLine;

    /* create variables for the development and edge corrections */
    CPoint3d pt(0, 0, 0); // test point

    /* create variable for edge correction */
    std::vector<CVector3d> seamDeviation(seamPoints);
    std::vector<CVector3d> previousDeviation(seamPoints);

    /** Mitre Hem Width is set at twice the Seam Width. */
    real mitreHemW = 2 * seamW;

    /** Start by laying the foot panels parallel to the foot,
     *  from the foot upward toward the mitre */

    seamLeft[0] = tack;
    seamRight[0] = clew;
    rightEdge[0] = MitreIntersection;

    for (npanel = 1; npanel < MAX_PANELS / 2 - 1; npanel++) {
        // std::cout << " ----- FOR LOOP foot npanel = " << npanel << std::endl;
        // Current excess of width.
        real excess = 0;
        // Distance to the next seam.
        real step = clothW - seamW;
        tries = 0;

        /* begin the loop for optimising the seam position to fit cloth width */
        do {
            tries++;
            isLastPanel = false;

            // Move base point perpendicular to foot.
            pt = seamLeft[npanel - 1] + step * footVP.normalized();
            seamLine = CSubSpace::line(pt, footV);

            // find intersection on luff and mitre
            seamLeft[npanel] = seamLine.intersectionPoint(luffLine, "seam and luff");

            seamRight[npanel] = seamLine.intersectionPoint(mitreLine, "seam and mitre");
            rightEdge[npanel] = MitreIntersection;

            // Check if top seam is past luff mitre point.
            if (CVector3d::dotProduct(seamRight[npanel] - mitreLuffPt, mitreV) > EPS_DISTANCE) {
                // Last foot panel is meeting Mitre luff point.
                step = CVector3d::dotProduct(mitreLuffPt - seamLeft[npanel - 1],
                                             footVP.normalized());
                seamLeft[npanel] = mitreLuffPt;
                // New top edge on mitre.
                seamRight[npanel] = seamRight[npanel - 1];
                rightEdge[npanel] = LuffIntersection;
                isLastPanel = true;
            }

            // fill right side points which are all on mitre
            sail[npanel - 1].right.fill(seamRight[npanel - 1], seamRight[npanel]);
            for (k = 0; k < sidePoints; k++)
                sail[npanel - 1].right[k] = MitreIntersect(sail[npanel - 1].right[k], footV);

            // Fill left side points which are all on luff.
            fillSide(sail[npanel - 1].left, seamLeft[npanel - 1], seamLeft[npanel], LUFF_EDGE,
                     footV);

            // fill bottom points
            sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);
            if (npanel == 1) {
                // bottom is on the foot
                for (k = 0; k < seamPoints; k++)
                    sail[npanel - 1].bottom[k] =
                            EdgeIntersect(FOOT_EDGE, sail[npanel - 1].bottom[k], footVP);
            }

            // fill top side points on seam
            sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                      sail[npanel - 1].right[sidePoints - 1]);

            /* Now we go over all the points and calculate their Z */
            sail[npanel - 1] = Zpanel(sail[npanel - 1]);

            /* Now we develop the current panel. The top of the last panel is on the
             * mitre, so it cannot be used to align the panel.
             */
            if (npanel == 1)
                developed[npanel - 1] =
                        sail[npanel - 1].develop(isLastPanel ? ALIGN_BOTTOM : ALIGN_TOP);
            else
                developed[npanel - 1] = developNextPanel(sail[npanel - 1], previousDeviation);

            /* Straighten the top edge, except if this is the last panel. */
            if (!isLastPanel)
                seamDeviation = straightenTopEdge(developed[npanel - 1]);

            /* Now we add the seam and hems allowance to the foot panels */
            const real bottomHemW = npanel == 1 ? footHemW : 0;

            /* Width of the last panel, without the corners of hems. */
            const real lastPanelW =
                    developed[npanel - 1].boundingRect().height() + mitreHemW + bottomHemW;

            if (isLastPanel)
                // Last foot section panel.
                developed[npanel - 1].add6Hems(hemsW, hemsW, mitreHemW, mitreHemW, 1.5 * mitreHemW,
                                               bottomHemW);
            else
                developed[npanel - 1].add6Hems(hemsW, hemsW, seamW, mitreHemW, mitreHemW,
                                               bottomHemW);

            /* Now we check the width of developed panel */
            excess = (isLastPanel ? lastPanelW : developed[npanel - 1].boundingRect().height())
                    - clothW;

            // If the last panel is too wide, split it.
            step = isLastPanel ? step / 2 : reduceStep(step, excess);

            /* If the foot round is as deep as the cloth, the first seam joins
             * the tack and the clew.
             */
            if (npanel == 1)
                step = std::max(step, real(0));

            if (tries == maxTries)
                std::cout << "CSailcorker::LayoutMitre2  Foot panel " << npanel
                          << " may be wider than cloth by " << excess << "mm." << std::endl;
        } while (excess > 0 && tries < maxTries);
        /* Loop DO as long as the excess of width is positive  AND counter <9 */

        previousDeviation = seamDeviation;

        /* Reposition the developed panel such that bottom left is X=0 Y=0 */
        developed[npanel - 1].reframe();

        /* Check if peak has been reached to break off */
        if (isLastPanel)
            break;
    } /* Loop FOR next seam */

    /* Store the number of panels in the foot area */
    npanelFoot = npanel;
    if (npanelFoot == MAX_PANELS / 2 - 1)
        throw layout_error("CSailWorker::LayoutMitre2 : Foot got to MAX_PANELS/2 without reaching "
                           "Mitre intersection at Luff. Please increase cloth width.");

    /** Continue by laying the leech panels parallel to the leech,
     *  from the leech toward the luff intersection with the mitre. */

    seamLeft[npanel] = clew;
    seamRight[npanel] = peak;
    rightEdge[npanel] = GaffIntersection;
    isLastPanel = false;

    for (npanel = npanelFoot + 1; npanel < MAX_PANELS - 1; npanel++) {
        // printf(" ----- FOR panel = %d \n" , npanel);
        // Current excess of width.
        real excess = 0;
        // Distance to the next seam.
        real step = clothW - seamW;
        tries = 0;

        /* begin the loop for optimising the seam position to fit cloth width */
        do {
            tries++;
            isLastPanel = false;

            /* Determine width of Panel Perpendicular to Leech side. */
            pt = seamLeft[npanel - 1] + step * leechVP.normalized();
            seamLine = CSubSpace::line(pt, leechV);

            // Find intersection on mitre.
            seamLeft[npanel] = seamLine.intersectionPoint(mitreLine, "seam and mitre");
            // Point beyond clew.
            if (seamLeft[npanel].x() >= clew.x())
                seamLeft[npanel] = clew;

            // Check if top seam is past luff mitre point.
            if (CVector3d::dotProduct(seamLeft[npanel] - mitreLuffPt, mitreV) > EPS_DISTANCE) {
                // Last leech panel.
                step = CVector3d::dotProduct(mitreLuffPt - seamLeft[npanel - 1],
                                             leechVP.normalized());
                // New top edge on mitre.
                seamLeft[npanel] = seamLeft[npanel - 1];
                seamRight[npanel] = mitreLuffPt;
                rightEdge[npanel] = LuffIntersection;
                isLastPanel = true;
            } else {
                // printf ("normal panel \n");
                seamRight[npanel] = seamLine.intersectionPoint(gaffLine, "seam and gaff");

                if (CVector3d::dotProduct(seamRight[npanel] - head, gaffV) > EPS_DISTANCE)
                    rightEdge[npanel] = GaffIntersection;
                else {
                    seamRight[npanel] = seamLine.intersectionPoint(luffLine, "seam and luff");
                    rightEdge[npanel] = LuffIntersection;
                }
            }

            // fill right side points
            if (rightEdge[npanel - 1] == LuffIntersection
                && rightEdge[npanel] == LuffIntersection) {
                // Full luff.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         LUFF_EDGE, leechV);
            } else if (rightEdge[npanel - 1] == GaffIntersection
                       && rightEdge[npanel] == LuffIntersection) {
                // Gaff-head-luff.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], head, seamRight[npanel],
                         GAFF_EDGE, LUFF_EDGE, leechV);
            } else {
                // Full gaff.
                fillSide(sail[npanel - 1].right, seamRight[npanel - 1], seamRight[npanel],
                         GAFF_EDGE, leechV);
            }

            // fill left side points which are all on the mitre
            sail[npanel - 1].left.fill(seamLeft[npanel - 1], seamLeft[npanel]);
            // Clew limit.
            if (!qFuzzyCompare(seamLeft[npanel - 1], seamLeft[npanel])) {
                for (k = 0; k < sidePoints; k++)
                    sail[npanel - 1].left[k] = MitreIntersect(sail[npanel - 1].left[k], leechV);
            }

            // fill bottom points
            sail[npanel - 1].bottom.fill(sail[npanel - 1].left[0], sail[npanel - 1].right[0]);
            if (npanel == npanelFoot + 1) { // bottom is on the leech
                for (k = 0; k < seamPoints; k++)
                    sail[npanel - 1].bottom[k] =
                            EdgeIntersect(LEECH_EDGE, sail[npanel - 1].bottom[k], leechVP);
            }

            // fill top side points on seam
            sail[npanel - 1].top.fill(sail[npanel - 1].left[sidePoints - 1],
                                      sail[npanel - 1].right[sidePoints - 1]);
            /* Now we go over all the points and calculate their z */
            sail[npanel - 1] = Zpanel(sail[npanel - 1]);

            /* Now we develop the current panel. The top of the last panel is on the
             * mitre, so it cannot be used to align the panel.
             */
            if (npanel == npanelFoot + 1)
                developed[npanel - 1] =
                        sail[npanel - 1].develop(isLastPanel ? ALIGN_BOTTOM : ALIGN_TOP);
            else
                developed[npanel - 1] = developNextPanel(sail[npanel - 1], previousDeviation);

            /* Straighten the top edge, except if this is the last panel. */
            if (!isLastPanel)
                seamDeviation = straightenTopEdge(developed[npanel - 1]);

            /* Now we add the seam and hems allowance to the leech panels*/
            const real bottomHemW = npanel == npanelFoot + 1 ? leechHemW : 0;

            /* Width of the last panel, without the corners of hems. */
            const real lastPanelW = developed[npanel - 1].boundingRect().height() + bottomHemW;

            if (isLastPanel)
                developed[npanel - 1].add6Hems(0, 0, 0, hemsW, hemsW, bottomHemW);
            else
                developed[npanel - 1].add6Hems(0, 0, seamW, hemsW, hemsW, bottomHemW);

            /* Now we check the width of developed panel and correct for the next loop */
            excess = (isLastPanel ? lastPanelW : developed[npanel - 1].boundingRect().height())
                    - clothW;

            // If the last panel is too wide, split it.
            step = isLastPanel ? step / 2 : reduceStep(step, excess);

            if (tries == maxTries)
                std::cout << "CSailWorker::LayoutMitre2  Leech panel " << npanel
                          << " may be wider than cloth by " << excess << "mm." << std::endl;
        } while (excess > 0 && tries < maxTries);
        /* loop DO as long as the excess of width is positive  AND counter <9 */

        previousDeviation = seamDeviation;

        /* Now we reposition the developed panel such that bottom left is X=0 Y=0 */
        developed[npanel - 1].reframe();

        /* check if peak has been reached to break off */
        if (isLastPanel)
            break;

    } /* Loop FOR next seam */

    if (npanel == MAX_PANELS - 1)
        throw layout_error("CSailWorker::LayoutMitre2 -f : MAX_PANELS without reaching Miter "
                           "Intersect Point at Luff. Please increase cloth width.");

    /* Drop the unused panels. */
    sail.resize(npanel);
    developed.resize(npanel);
    flatsail = developed;

    dispsail = prepareDisplaySail(flatsail, 2 * seamW + 10);

    return sail;
} /* end LayoutMitre2 ////////////////// */

/** Routine used for computing the chord of the profiles.
 *  Return a 3d point which is the aft intersection of
 *  the horizontal line passing by p1 with the leech.
 *  If the point p1 is above or below the leech segment then
 *  the aft intersection is forced to be on the vertical of the
 *  corresponding peak or clew.
 */
CPoint3d CSailWorker::AftIntersect(const CPoint3d &pt1) const
{
    // real x=0, y=0, z=0; // for debugging only

    CPoint3d pAft = pt1; // aft intersection point is initialised at p1
    CVector3d vH = CVector3d(1, 0, 0);

    if (pt1.y() >= peak.y()) { // rear point above the peak, set output on vertical above peak
        pAft.setX(peak.x());
    } else if (pt1.y()
               <= clew.y()) { // rear point on or below the clew, set output on vertical below clew
        pAft.setX(clew.x());
    } else { // move point on leech which is not straight
        pAft = EdgeIntersect(LEECH_EDGE, pt1, vH);
    }
    // ensure that Z=0
    pAft.setZ(0);
    //
    return pAft;
}

/**
 *  Routine for computing the area of the sail taking
 *  into account the luff and leech round.
 */
real CSailWorker::Area()
{
    real surface = CVector3d::crossProduct(luffV, footV).length() / 2;
    surface = surface + CVector3d::crossProduct(leechV, gaffV).length() / 2;
    surface = surface + .75 * (luffL * luffR + footL * footR + leechL * leechR + gaffL * gaffR);
    /// round down the sail area to cm2 and return it in m2
    return (.0001 * floor(surface / 100));
}

/**
 *  Routine for computing the diagonal length from head to clew.
 */
real CSailWorker::Diagonal()
{
    return floor(CVector3d(head - clew).length());
}

/**
 *  Routine for computing the width of the sail at a given
 *  relative height on the leech in accordance with IRC rule.
 */
real CSailWorker::IRCwidth(const real &HL)
{
    real h1 = 0, h2 = 0, LL = 0, l1 = 0;
    //printf ("IRC height = %f \n", HL);

    /// compute the leech edge length LL
    h1 = 1;
    LL = LeechLength(h1);
    //printf ("IRC leech length = %f \n", LL);

    /* compute the point on leech for relative length HL */
    h2 = HL;
    //do
    {
        h1 = h2;
        l1 = LeechLength(h1);
        h2 = h1 * (1 - (l1 - LL * HL) / (LL * HL));
        //printf (" HL=%f  l1=%f  h1=%f - h2=%f \n", HL, l1, h1, h2);
        h1 = h2;
        l1 = LeechLength(h1);
        h2 = h1 * (1 - (l1 - LL * HL) / (LL * HL));
        //printf (" HL=%f  l1=%f  h1=%f - h2=%f \n", HL, l1, h1, h2);
    }
    //while ( fabs(h1-h2)>.001 );

    /* compute the shortest distance to the real luff */
    const CPoint3d leechPoint = EdgeIntersect(LEECH_EDGE, clew + leechV * h2, leechVP);
    const CPoint3d luffPoint = EdgeIntersect(LUFF_EDGE, leechPoint, luffVP);
    return ProfileLength(luffPoint, leechPoint);
}

/**
 *  Routine for computing the width of the sail at a given
 *  relative height on the luff and the leech.
 */
real CSailWorker::SailWidth(const real &HL)
{
    real h = 0, h1 = 0, h2 = 0, LeL = 0, LuL = 0, l1 = 0;
    //printf ("IRC height = %f \n", HL);

    // compute the leech edge length LeL
    h = 1;
    LeL = LeechLength(h);
    //printf ("IOR leech length = %f \n", LeL);

    /* compute the height of point on leech for relative length HL */
    h2 = HL;
    //do
    {
        h = h2;
        l1 = LeechLength(h);
        h2 = h * (1 - (l1 - LeL * HL) / (LeL * HL));
        //printf (" HL=%f  l1=%f  h1=%f - h2=%f \n", HL, l1, h, h2);
        h = h2;
        l1 = LeechLength(h);
        h2 = h * (1 - (l1 - LeL * HL) / (LeL * HL));
        //printf (" HL=%f  l1=%f  h=%f - h1=%f \n", HL, l1, h, h2);
    }
    //while ( fabs(h1-h2)>.001 );

    /* compute the luff edge length LuL */
    h = 1;
    LuL = LuffLength(h);
    //printf ("IOR luff length = %f \n", LuL);

    /* compute the height of point on luff for relative length HL */
    h1 = HL;
    //do
    {
        h = h1;
        l1 = LuffLength(h);
        h1 = h * (1 - (l1 - LuL * HL) / (LuL * HL));
        //printf (" HL=%f  l1=%f  h1=%f - h2=%f \n", HL, l1, h, h1);
        h = h1;
        l1 = LuffLength(h);
        h1 = h * (1 - (l1 - LuL * HL) / (LuL * HL));
        //printf (" HL=%f  l1=%f  h=%f - h1=%f \n", HL, l1, h, h1);
    }
    //while ( fabs(h1-h2)>.001 );

    /* compute the shortest distance real leech to the real luff */
    const CPoint3d leechPoint = EdgeIntersect(LEECH_EDGE, clew + leechV * h2, leechVP);
    const CPoint3d luffPoint = EdgeIntersect(LUFF_EDGE, tack + luffV * h1, luffVP);
    return ProfileLength(luffPoint, leechPoint);
}

/**
 *  Routine for computing the perpendicular width of the sail
 *  from clew to luff, measured perpendicular to the luff.
 */
real CSailWorker::SailLP()
{
    return ProfileLength(EdgeIntersect(LUFF_EDGE, clew, luffVP), clew);
}

/**
 *  Routine for computing the actual length of the leech edge
 *  up to a given relative heigth on straight leech line.
 */
real CSailWorker::LeechLength(const real &h)
{
    unsigned int i = 0, imax = 20;
    CPoint3d p1, p2, p3;
    real l = 0, h1 = 0;

    p1 = Zpoint(clew);

    for (i = 1; i <= imax; i++) {
        h1 = real(i) / imax;
        p2 = clew + leechV * (h * h1);
        p3 = Zpoint(EdgeIntersect(LEECH_EDGE, p2, leechVP));
        l = l + CVector3d(p3 - p1).length();
        // printf ("step = %f - p2.y = %f - leech length = %f \n", h1, p2.y(), l);
        p1 = p3;
    }
    return (l);
}

/**
 *  Routine for computing the actual length of the luff edge
 *  up to a given relative heigth on straight luff line.
 */
real CSailWorker::LuffLength(const real &h)
{
    unsigned int i = 0, imax = 20;
    CPoint3d p1 = tack, p2, p3;
    real l = 0, h1 = 0;

    for (i = 1; i < imax; i++) {
        h1 = real(i) / imax;
        p2 = tack + luffV * (h * h1);
        p3 = Zpoint(EdgeIntersect(LUFF_EDGE, p2, luffVP));
        l = l + CVector3d(p3 - p1).length();
        p1 = p3;
    }
    return (l);
}

/**
 *  Routine used for computing the forward end of the chord of the profile.
 *  Return a 3d point which is the forward intersection of
 *  the horizontal line passing by p1 with either foot, luff or gaff.
 */
CPoint3d CSailWorker::FwdIntersect(const CPoint3d &pt1) const
{
    CPoint3d pFwd = pt1; // forward intersection point initialised at p1
    CVector3d vH = CVector3d(1, 0, 0);

    if (pt1.y() <= tack.y()) // point is at or below tack
    {
        pFwd.setX(tack.x()); // set forward point on vertical below tack
        // pFwd.setZ(tack.z());
    } else if (pt1.y() < head.y()) // forward point is on luff curve
    {
        pFwd = EdgeIntersect(LUFF_EDGE, pt1, vH);
    } else if (pt1.y() == head.y()) // point exactly at head height
    {
        pFwd.setX(head.x());
        // pFwd.setZ(head.z());
    } else if (pt1.y() < peak.y()) { // forward point is on gaff
        pFwd = EdgeIntersect(GAFF_EDGE, pt1, vH);
    } else { // point is above peak
        pFwd.setX(peak.x()); // set forward point on vertical above peak
        //pFwd.setZ(peak.z()); //
    }
    // Ensure Z = 0
    pFwd.setZ(0);
    //
    return pFwd;
} /*  end FwdIntersect //////////////// */

/**
 *  Routine used for computing the point position on a sail curved edge.
 *  Return a 3D point which is the intersection of the vector v1
 *  passing by pt1 point inside sail area with the Edge curve.
 */
CPoint3d CSailWorker::EdgeIntersect(const enumEdgeType &Edge, const CPoint3d &pt1,
                                    const CVector3d &v1) const
{
    if (v1.length() <= EPS_DISTANCE)
        throw layout_error("CSailWorker::EdgeIntersect : input vector is nul");

    // Input line
    CSubSpace InputLine = CSubSpace::line(pt1, v1);
    // Edge end points
    CPoint3d pEnd1, pEnd2;
    // Edge Vector
    CVector3d vEdge;
    // Edge perpendicular vector toward outside of sail
    CVector3d vpEdge;
    // Edge round
    real EdgeR = 0;
    // Edge round position from end1 toward end2
    int EdgeRP;

    switch (Edge) {
    case LUFF_EDGE:
        pEnd1 = tack;
        pEnd2 = head;
        EdgeR = luffR;
        EdgeRP = luffRP;
        vEdge = CVector3d(pEnd2 - pEnd1);
        vpEdge = rotateNormalized(M_PI / 2, vEdge);
        break;

    case GAFF_EDGE:
        pEnd1 = head;
        pEnd2 = peak;
        EdgeR = gaffR;
        EdgeRP = gaffRP;
        vEdge = CVector3d(pEnd2 - pEnd1);
        vpEdge = rotateNormalized(M_PI / 2, vEdge);
        break;

    case FOOT_EDGE:
        pEnd1 = tack;
        pEnd2 = clew;
        EdgeR = footR;
        EdgeRP = footRP;
        vEdge = CVector3d(pEnd2 - pEnd1);
        vpEdge = rotateNormalized(-M_PI / 2, vEdge);
        break;

    case LEECH_EDGE:
        pEnd1 = clew;
        pEnd2 = peak;
        EdgeR = leechR;
        EdgeRP = leechRP;
        vEdge = CVector3d(pEnd2 - pEnd1);
        vpEdge = rotateNormalized(-M_PI / 2, vEdge);
        break;
    }

    // Edge line
    CSubSpace Line2 = CSubSpace::line(pEnd1, vEdge);

    real h1 = 0, h2 = 0, d1 = 0, d2 = 0;
    CPoint3d p0, p1, p2, p3;
    CVector3d v;

    // find point p0 at intersection of straight edge with input line
    p0 = InputLine.intersectionPoint(Line2, "with edge");
    p2 = p0; // default output

    if (CVector3d::dotProduct(p0 - pEnd1, vEdge) <= 0)
        p2 = pEnd1; // intersection left of edge
    else if (CVector3d::dotProduct(p0 - pEnd2, vEdge) >= 0)
        p2 = pEnd2; // intersection right of edge
    else if (fabs(EdgeR) > 1) { // intersection is on curved edge
        h1 = CVector3d(p0 - pEnd1).length() / (vEdge.length() + EPS); // relative height
        d1 = EdgeR * RoundP(h1, EdgeRP); // local depth of edge curve
        p1 = p0 + vpEdge * d1;

        // define a line parrallel to edge at distance d1
        Line2 = CSubSpace::line(p1, vEdge);

        // point2 at intersection of input line with parrallel to edge is always valid
        p2 = InputLine.intersectionPoint(Line2, "with parallel to edge");

        v = CVector3d(p2 - p1);

        if (v.length() > EPS_DISTANCE) {
            // Translate p0 on straight edge.
            p3 = p0 + v;

            // check if p3 is inside edge
            if (CVector3d::dotProduct(p3 - pEnd1, vEdge) <= 0) // p3 outside left of edge end
                p2 = pEnd1;
            else if (CVector3d::dotProduct(p3 - pEnd2, vEdge) >= 0) // p3 outside right of edge end
                p2 = pEnd2;
            else { // point is on edge curve
                h2 = CVector3d(p3 - pEnd1).length() / (vEdge.length() + EPS);
                d2 = EdgeR * RoundP(h2, EdgeRP); // local depth of edge curve
                p2 = p3 + vpEdge * d2;
            }

            v = CVector3d(p2 - p1);

            if (v.length() <= EPS_DISTANCE)
                // Keep p1 which is strictly on input line.
                p2 = p1;
            else {
                // Displaced point 2 and p1 are used for Line2.
                Line2 = CSubSpace::line(p1, v);
                // Compute final intersection point p2.
                p2 = InputLine.intersectionPoint(Line2, "with ?");
            }
        }
    }
    //
    return p2;
} /* end  EdgeIntersect //////////////////// */

/** Fills a panel's side with points which are all on the same edge of the sail.
 *
 * @param side the side to fill
 * @param start the first point, on the straight edge
 * @param end the last point, on the straight edge
 * @param edge the edge of the sail
 * @param v the direction in which the points are moved to the edge
 */
void CSailWorker::fillSide(CSide &side, const CPoint3d &start, const CPoint3d &end,
                           enumEdgeType edge, const CVector3d &v) const
{
    side.fill(start, end);
    for (CPoint3d &point : side)
        point = EdgeIntersect(edge, point, v);
}

/** Fills a panel's side which goes around a corner of the sail.
 *
 *  The middle point is the corner.
 *
 * @param side the side to fill
 * @param start the first point, on the straight lower edge
 * @param corner the corner between the two edges
 * @param end the last point, on the straight upper edge
 * @param lowerEdge the edge of the sail before the corner
 * @param upperEdge the edge of the sail after the corner
 * @param v the direction in which the points are moved to the edges
 */
void CSailWorker::fillSide(CSide &side, const CPoint3d &start, const CPoint3d &corner,
                           const CPoint3d &end, enumEdgeType lowerEdge, enumEdgeType upperEdge,
                           const CVector3d &v) const
{
    side.fill(start, corner, end);

    const size_t middle = side.size() / 2;
    for (size_t i = 0; i < middle; i++)
        side[i] = EdgeIntersect(lowerEdge, side[i], v);
    for (size_t i = middle + 1; i < side.size(); i++)
        side[i] = EdgeIntersect(upperEdge, side[i], v);
}

/**
 *  Routine used for computing the intersection with mitre line.
 *  Return a 3d point which is the intersection of the vector v1
 *  passing by pt1 point with the mitre line.
 */
CPoint3d CSailWorker::MitreIntersect(const CPoint3d &pt1, const CVector3d &v1) const
{
    if (v1.length() <= EPS_DISTANCE)
        throw layout_error("CSailWorker::MitreIntersect : input vector is nul");
    // real x=0, y=0, z=0; // for debugging only

    /* straight line passing through input point */
    CSubSpace ptv1 = CSubSpace::line(pt1, v1);

    CPoint3d p2 = pt1;

    if (CVector3d(p2 - clew).length() <= EPS_DISTANCE)
        p2 = clew;
    else {
        /* point at intersection of input vector and mitre
           ckecking if it is inside segment or not is in LayoutMitre */
        p2 = ptv1.intersectionPoint(mitreLine, "with mitre");
    }
    return p2;
}

/** Returns the length of the sail's profile between two points.
 *
 * @param fwd the forward point, on the flat sail
 * @param aft the aft point, on the flat sail
 */
real CSailWorker::ProfileLength(const CPoint3d &fwd, const CPoint3d &aft) const
{
    const unsigned int steps = 10;
    real length = 0;
    CPoint3d previous = Zpoint(fwd);
    for (unsigned int i = 1; i <= steps; i++) {
        const CPoint3d point = Zpoint(fwd + CVector3d(aft - fwd) * (real(i) / steps));
        length += CVector3d(point - previous).length();
        previous = point;
    }
    return length;
}

/**
 *  Routine used for computing the Z of a point of the sail.
 *  Return a 3D point which is the input point p1 with its Z modified.
 */
CPoint3d CSailWorker::Zpoint(const CPoint3d &p1) const
{
    CPoint3d p2 = p1; // p2 will be the returned point with Z added to p1

    real x = 0, z = 0, twist = 0, pivotX = 0, pos = 0, chord = 1;
    // Forward and rear ends of the chord.
    CPoint3d pFwd = FwdIntersect(p1);
    CPoint3d pAft = AftIntersect(p1);

    // Compute the local chord of the profile.
    chord = CVector3d(pAft - pFwd).length();

    // Compute Z from the normalised position on the profile, without dividing by zero.
    if (chord < 1) {
        pos = 0;
        z = 0;
    } else // position on profile
    {
        pos = (CVector3d(p1 - pFwd).length()) / chord;

        /* computing the relative height on the sail */
        real h1 = (p1.y() - tack.y()) / (peak.y() - tack.y()); // for mould

        /* Now computing actual Z  including twist and sheeting angle
        *  kluff, kleech, depth coefficient used in z1=f(pos, h1) of the
        *  sailmould are interpolated between the respective profile[0..2].
        *  The position of profile[1] is driven by vertpos which is
        *  the vertical position of the middle profile entered in the
        *  left vertical pane of formmouldbase.
        */
        z = chord * mould.interpol(h1).z(pos);
    }

    /* computing the twist from the relative height on straight leech */
    real h2 = (p1.y() - clew.y()) / leechV.y();

    if (h2 >= 1) // above peak
        h2 = 1;
    else if (h2 <= 0) // below clew
        h2 = 0;

    twist = degreesToRadians(h2 * twistDeg + sheetDeg);

    if (p1.y() >= head.y()) // on gaff
        pivotX = head.x();
    else if (p1.y() <= tack.y()) // below tack
        pivotX = tack.x();
    else // on luff
        pivotX = pFwd.x();

    x = p1.x() - pivotX;

    /* applying the twist by rotating the profile around pivotX */
    p2.setX(pivotX + x * cos(twist) - z * sin(twist));
    p2.setZ(x * sin(twist) + z * cos(twist));

    return p2;
} /*  end  Zpoint ///////////////// */

/**
 * Routine used for computing the Z of all the points of a panel.
 * Returns a CPanel with all its points Z's modified.
 */
CPanel CSailWorker::Zpanel(const CPanel &p1) const
{
    CPanel ret = p1;
    unsigned int k;

    for (k = 0; k < ret.left.size(); k++)
        ret.left[k] = Zpoint(ret.left[k]);

    for (k = 0; k < ret.right.size(); k++)
        ret.right[k] = Zpoint(ret.right[k]);

    for (k = 0; k < ret.top.size(); k++)
        ret.top[k] = Zpoint(ret.top[k]);

    for (k = 0; k < ret.bottom.size(); k++)
        ret.bottom[k] = Zpoint(ret.bottom[k]);

    return ret;
}

/** Creates the panels of a radial cut sail which go from the tack then from the clew
 *  to the line between the centre of the lowest seam and the foot.
 *
 * @param centre the point at the centre of the lowest seam
 * @param foot the point on the foot below it
 * @param gores the number of panels on each side
 * @param sail the CPanelGroup object that will hold the 3D panels
 * @param developed the CPanelGroup object that will hold the developed panels
 */
void CSailWorker::layRadialFoot(const CPoint3d &centre, const CPoint3d &foot, unsigned int gores,
                                CPanelGroup &sail, CPanelGroup &developed) const
{
    const CVector3d step = (foot - centre) * (1 / real(gores));
    sail.clear();
    developed.clear();

    for (unsigned int j = 0; j < 2 * gores; j++) {
        // Go from the centre to the foot on the luff side, then back on the leech side.
        const bool isLuffSide = j < gores;
        const CPoint3d corner = isLuffSide ? tack : clew;
        const CPoint3d start = centre + step * (isLuffSide ? j : 2 * gores - j);
        const CPoint3d end = isLuffSide ? start + step : start - step;

        CPanel panel;
        panel.left.fill(start, end);
        panel.right.fill(corner, corner);
        panel.bottom.fill(start, corner);
        panel.top.fill(end, corner);

        // The panels on either side of the foot's centre follow its round.
        if (j == gores - 1) {
            for (CPoint3d &point : panel.top)
                point = EdgeIntersect(FOOT_EDGE, point, footVP);
        } else if (j == gores) {
            for (CPoint3d &point : panel.bottom)
                point = EdgeIntersect(FOOT_EDGE, point, footVP);
        }

        sail.push_back(Zpanel(panel));

        CPanel flat = sail.back().develop(ALIGN_TOP);
        if (isLuffSide)
            flat.addHems(seamW, j == gores - 1 ? footHemW : seamW, 0, 0);
        else
            flat.addHems(0, seamW, 0, j == gores ? footHemW : 0);
        developed.push_back(flat);
    }
}
