//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - WHERE PAGE ITEMS STAND, ASKED OF MANY AT ONCE (2026-11-28): which overlap each other,
//  which overlap one of them, which stand nearest to one, which stand in the same place, which hang out of the page.
//
//  WHAT A SCRIPT HAS INSTEAD: geometricBounds / visibleBounds of one item at a time, compared in its own loops - every
//   item against every other - and no shape at all (pageItem.kesOverlaps answers one pair, KIDMCPGeometry).
//  WHAT THIS DOES: every item of a spread read once in C++ - its box and its path's points as they stand on the spread
//   (pasteboard points, InnerToPasteboardMatrix; no window needed) - and handed to the spatial index of the Rust parts
//   (rust/kid-spatial, through rust/include/kid/kid_spatial.h): a packed R-tree for the boxes, and for shapes the
//   outlines themselves, curves cut into short lines, holes by the nonzero rule, the stroke's width with them.
//
//  THE CALLER CHOOSES HOW IT IS JUDGED:
//   by      "shape" (default) - the paths themselves; "bounds" - the boxes that enclose them.
//   stroke  true (default) - the stroke's width counts: the box is the one visibleBounds reads, a shape reaches as far
//           outside its path as its stroke's weight and alignment put it; false - the path alone (geometricBounds).
//   touch   false (default) - an edge or a point in common is not an overlap; true - it is.
//
//  THE THINGS ARE the items of a spread that hold a path - a rectangle, an oval, a polygon, a line, a frame of text or of
//   a graphic. A group is looked into (it is no thing itself: its items are); a button, a multi-state object or a
//   form field is one thing, by its own box (its states are not looked into); what a frame holds (its graphic, its
//   text's anchored items) is not looked into. Guides are no things. Hidden and locked items and layers count as the
//   rest do. Items of different spreads are never compared.
//  Not counted in a shape: a dash's gaps, arrowheads, effects, a stroke's miter corners (joins are taken round) - as
//   KIDMCPGeometry says of its own.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPSpatial_h__
#define __KIDMCPSpatial_h__

#include <string>

class IScriptRequestData;
class IScript;

namespace KIDMCPSpatial
{
	/** document.kesOverlappingItems([by][, stroke][, touch]) -> [[a, b], ...]: every two items of a spread that overlap
		(spread / masterSpread.kesOverlappingItems: that spread's alone - so of the two below).
		pageItem.kesOverlappingItems(...) -> [item, ...]: the items of its spread this one overlaps (a group: any item of
		it; never its own items). */
	ErrorCode OverlappingItems(ScriptID methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesNearestItems([most][, reach]) -> [[item, distance], ...]: the items of its spread nearest to it, by the
		room between their boxes (visibleBounds), nearest first; reach and the distances in the script's units. */
	ErrorCode NearestItems(ScriptID methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** document.kesItemsLeaving([edge][, outsideToo][, stroke]) -> [item, ...]: the items not wholly inside their
		spread's pages ("page"), the pages with the bleed ("bleed") or with the slug ("slug"). */
	ErrorCode ItemsLeaving(ScriptID methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** document.kesDuplicateItems([tolerance]) -> [[item, item, ...], ...]: the items of a spread whose boxes
		(geometricBounds) stand in the same place, in groups of two or more. */
	ErrorCode DuplicateItems(ScriptID methodID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPSpatial_h__

// End, KIDMCPSpatial.h.
