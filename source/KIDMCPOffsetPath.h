//========================================================================================
//
//  KIDMCPOffsetPath.h - pageItem.kesOffsetPath(offset[, joins][, miterLimit]) and pageItem.kesOutlineStroke() (2026-11-08):
//  an item's outline offset and its stroke outlined, which InDesign has neither of.
//
//  WHAT A SCRIPT HAS INSTEAD: no offset and no outline of a stroke (the type library 21.0 names neither). An offset is had by a
//   trick - a contour text wrap given the offset, its textWrapPreferences.paths copied into a new polygon; a stroke's outline not
//   at all.
//  WHAT C++ HAS (measured 2026-11-08, a probe):
//   - the text wrap's own engine, IOffsetPath (kOffsetPathBoss, the "Text Wrap Path" plug-in). Its kOffsetArea moves the outline
//     of the area a closed path encloses out or in exactly (a rounded rectangle's box 10 pt out, its corners' radius 12 to 22),
//     curves kept as curves, a compound path's holes kept as holes. Its kOffsetPath is NOT a stroke's outline: it is the path
//     moved to one side (+ one side, - the other), left open.
//   - an item's outline with its corner options in it: IPathPageItem::GetOutlineInfo (IPathGeometry holds the corners' points
//     only - a rounded rectangle 4 points there, 8 curves here).
//  So an offset is kOffsetArea of the closed paths (an open path - a line - is given both sides and its own end caps, as a
//  stroke twice the offset wide would be), and a stroke's outline is the band between two kOffsetArea outlines - a centred stroke
//  +w/2 and -w/2, an inside one the path and -w, an outside one +w and the path - and an open path's the two sides kOffsetPath
//  gives joined by its end caps. The band is left to the nonzero rule InDesign fills by: every path turned by what it is, an
//  outline one way and a hole (inside an odd number of the others) the other, the inner set all turned round again.
//
//  The new item is a polygon in the spread layer or the group the item is in (an item anchored in text or held in a frame: next
//  to the frame it is in), in one undo step named "Offset Path" / "Outline Stroke". It takes the item's own graphic attributes
//  (fill, stroke, transparency, as the item has them from its object style and its own) without its corner options - the outline
//  it was made from has its corners in already; an outlined stroke's polygon is filled as the stroke was painted (its swatch,
//  tint and overprint) and has no stroke.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPOffsetPath_h__
#define __KIDMCPOffsetPath_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPOffsetPath
{
	/** pageItem.kesOffsetPath(offset[, joins][, miterLimit]): a new polygon, its outline the item's moved out (+) or in (-) by the
		offset (in the script's units), placed behind the item; joins "miter", "round" or "bevel" and the miter limit default to the
		item's own. Returns the new page item. */
	ErrorCode Offset(IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesOutlineStroke(): a new polygon, the shape the item's stroke paints, placed in front of the item, which is left
		as it is. A solid stroke only (no dashes, no arrowheads). Returns the new page item. */
	ErrorCode Outline(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPOffsetPath_h__
