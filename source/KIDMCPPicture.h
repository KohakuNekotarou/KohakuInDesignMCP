//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - WHAT A TEXT DRAWS, whichever kind it is (2026-11-15): the one door pageItem.kesPlot
//  goes through for
//      a formula      x = cos(3t); y = sin(2t)                      its curves, fitted            (KIDMCPFormula, Fit)
//      an equation    x^2 + y^2 = 1                                 the lines where it holds      (TraceLines, FitTraced)
//      rules          start: F--F--F; F -> F+F--F+F; angle = 60     the picture they grow         (KIDMCPGrow)
//  and for what any of them may add:
//      fold = 6       the picture six times, each turned a sixth of the way round 0, 0 from the last
//      mirror = 1     the picture and its image across the x axis (before the fold) - an arm and its two sides, six
//                     times: a snowflake.
//  A FORMULA'S CURVE IN SPACE (2026-11-16 - KIDMCPFormula::Program::Deep: it gives z, toward the eye) is drawn as the eye sees
//   it, held about its own middle as pageItem.kesTurn holds a shape (KIDMCPTurn::See) by four plain values of the formula:
//      spin = 30      degrees round the upright axis        tip = -20      round the level axis, the top going away
//      roll = 10      round the line of sight                distance = 8   how far the eye is from the middle (0: endlessly far)
//   Without z those four are plain names (no formula before 2026-11-16 gave z, spin, tip, roll or distance). ITS BACK, when a
//   caller asks for it, is drawn apart: the runs behind the curve's own upright axis - the line through its middle along y; a
//   place is behind when its offset from that line across x and z, turned as the curve is, points away from the eye. For a
//   spring standing upright, the far half of every turn (not "behind the middle's plane": a spring seen from a little above
//   would then be all back at its top and all front at its foot).
//
//  The standard library only - no SDK header - so a test program builds and runs it outside InDesign.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPPicture_h__
#define __KIDMCPPicture_h__

#include "KIDMCPCurveMath.h"

#include <cstddef>
#include <functional>
#include <string>

namespace KIDMCPPicture
{
	/** How near a fit keeps to its curve, for a picture `width` by `height` in its own units - asked once what is drawn has
		been measured, since how large one unit comes out on the page depends on that. */
	typedef std::function<double(double width, double height)> Tolerance;

	/** The most values of its stepped ranges an equation is drawn at (contours). Past it the text is refused in words. */
	const size_t kMostValues = 100;

	/** What `utf8` draws, ADDED to `out` in the text's own units, y up.
		@param mostKnots the ceiling on the points of the paths added by this call (`back`'s with them).
		@param back when given: a curve in space's runs behind its own upright axis are added here, not to `out` - every other
			picture adds nothing here.
		@return false with `why` in words a person can act on; nothing is added then. */
	bool Draw(const std::string& utf8, const Tolerance& tolerance, size_t mostKnots, KIDMCPCurveMath::Paths& out, std::string& why,
			  KIDMCPCurveMath::Paths* back = nullptr);

	/** (2026-11-16 night) What `utf8` draws, its depth in steps - a gradient by depth, since InDesign has none along a stroke: a
		curve in space's places parted into levels.size() bands of how far they stand before or behind its own upright axis, level
		0 the nearest, each band's runs ADDED to its level. Every other picture - and a curve in space given one level - is all
		level 0; two levels are Draw's out and back. levels.size() 0 is taken as 1.
		@return false with `why`; nothing is added then. */
	bool Draw(const std::string& utf8, const Tolerance& tolerance, size_t mostKnots, std::vector<KIDMCPCurveMath::Paths>& levels, std::string& why);
}

#endif // __KIDMCPPicture_h__
