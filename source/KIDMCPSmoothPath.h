//========================================================================================
//
//  KIDMCPSmoothPath.h - pageItem.kesSmoothPath([fidelity][, corner angle][, smoothing][, noise level]) (2026-11-10, from the
//  capability catalogue: B-219) - a jagged path fitted with a smooth curve of fewer points: the Pencil tool's curve fitting,
//  for a path that is already there. A script has pathPoints and nothing that fits a curve through them.
//
//  HOW: kCurveFitCmdBoss (SplineID.h; ICurveFitCmdData.h - public, and used by no sample). The command's own IPathGeometry is
//    the INPUT - the points to fit, in the item's own coordinates - and ICurveFitCmdData names the item whose path the result
//    replaces, with four numbers: the point tolerance, the corner angle, the smoothing and the noise filter's passes.
//
//  MEASURED BEFORE IT WAS WRITTEN (a probe, InDesign 21.0.2),
//  on a sine of 61 points with up to 3 pt of jitter and a ring of 48:
//   - 61 points without handles became 22 with handles, in place; Edit > Undo gives the 61 back.
//   - THE RESULT BEGINS AT THE INPUT'S SECOND POINT - whatever the four numbers (six runs). The first point given twice,
//     the fitted line begins where the path began and ends where it ended.
//   - what the four do there: the noise filter's passes 4 -> 0: 22 -> 25 points; the point tolerance 0.5 / 2 / 6: 23 / 22 / 22
//     (the filter leaves it little to do); the corner angle 180 -> 30: 22 -> 6.
//   - THE CORNER ANGLE WORKS THE OTHER WAY ROUND FROM ICurveFitCmdData.h's WORDS ("180 turns off corner finding"). Measured
//     on a zigzag of seven real corners: at 180, 150, 120 and 90 all seven stayed corners; at 60, 30 and 0 none did - the line
//     became one wave. So a turn sharper than the angle is kept as a corner, 180 keeps every one, 0 none.
//   - A PATH OF FEW POINTS COLLAPSED: a rectangle of four, given by its corners, came back as three points in a smaller box
//     (100 x 60 -> 88 x 53). The line given to the fit has no stretch longer than 10 pt now (kLongestPiece).
//   - A LOCKED ITEM'S PATH WAS FITTED ALL THE SAME: the command does not ask. Asked here first (KIDMCPItemSize::WhyLocked).
//   - A PATH OF NO LENGTH COMES BACK AS NO PATH (measured 2026-12-13: three points on one spot - the item was left with none).
//     What came back is counted, and fewer points than a path has takes everything back.
//   - A LONG LINE TAKES LONG, AND NOTHING STOPS IT (measured 2026-12-13, a zigzag with sides of 700 pt): 42,000 points given
//     to the fit 0.6 s, 210,000 points 30 s. More than 100,000 are refused (kMostFitted).
//   - A CLOSED PATH COMES BACK OPEN. Given its first point once more at the end, the result is an open path whose last point
//     lies on its first: here that last point is folded into the first (its incoming handle kept) and the path closed again.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPSmoothPath_h__
#define __KIDMCPSmoothPath_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPSmoothPath
{
	/** pageItem.kesSmoothPath(...): the item's one path replaced with the fitted curve, one undo step ("Smooth Path"). The answer
		is the number of points the path has afterwards. An item of several paths, of fewer than three points, of no length or too long to
		fit at once is refused. */
	ErrorCode Smooth(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPSmoothPath_h__

// End, KIDMCPSmoothPath.h.
