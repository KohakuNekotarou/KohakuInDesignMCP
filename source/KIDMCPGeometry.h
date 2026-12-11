//========================================================================================
//
//  KIDMCPGeometry.h -- pageItem.kesContains(point[, part]) and pageItem.kesOverlaps(other): hit tests and geometry
//  without drawing, for a script.
//
//  (2026-11-06 - drawing nothing, computing geometry and hit tests, as NonMarkingAGMGraphicsContext does, for scripts.)
//  FROM THE PATH ITSELF, NO VIEW: an item's IPathGeometry, its curves cut into short lines, in pasteboard points
//   (InnerToPasteboardMatrix) - so a document with no window answers too. NonMarkingAGMGraphicsContext needs a layout view
//   and answers in its pixels; the hit test of the selection tool (layoutWindow.kesItemAt)
//   takes a pixel or two around the point. These are exact.
//  MEASURED BEFORE IT WAS BUILT (measured with probes):
//   against InDesign's own hit test, a rectangle, an oval, a compound path's hole, a
//   rotated rectangle and a 10 pt line agreed, point by point. THE FILL RULE IS NONZERO: the inner path of a compound path
//   reversed (Path.reverse()) and InDesign hit the hole - nonzero said inside (winding -2), even-odd outside.
//  OVERLAP FROM THE SAME LINES, NOT IPathFinder: InDesign's pathfinder (Utils<IPathFinder>, kIntersect) answered too - a meeting
//   pair one path, a pair whose bounding boxes alone meet nothing (measured; it consumes its inputs at Combine) - but a line has
//   no area to intersect, and a script asking whether a line crosses a frame means its path. One way for both methods.
//  Not drawn, so not counted: a dash's gaps, arrowheads, effects (drop shadows), a stroke's miter corners (joins are taken
//   round), text inside a frame (its frame's path is the shape).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPGeometry_h__
#define __KIDMCPGeometry_h__

#include <string>

class IScriptRequestData;
class IScript;

namespace KIDMCPGeometry
{
	/** pageItem.kesContains(point[, part]) -> Boolean. point as kesItemAt takes it (KIDMCPDomGaps::PointArgument); part "fill"
		(the area the path encloses), "stroke" (the band its stroke paints) or "any" (default). A group: any item in it. */
	ErrorCode Contains(IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesOverlaps(other) -> Boolean: the two shapes meet - the areas their paths enclose (an open path, the path
		itself), not their bounding boxes; strokes' widths not counted. Groups: any item of one with any of the other. */
	ErrorCode Overlaps(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPGeometry_h__
