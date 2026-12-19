//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - SVG MADE INDESIGN'S OWN PATHS (2026-11-16): the doors page.kesPlaceSVG(source[, origin]) and
//  svg.kesConvertToPaths() over KIDMCPSvg's tree. InDesign places an SVG as a picture and has no way to make it paths.
//
//  EVERY SHAPE A PATH ITEM OF INDESIGN'S OWN, made the way KIDMCPOffsetPath makes its new item (IPathUtils::CreateSpline, the
//   paths written by kSetSplineFramePointsCmdBoss), painted with IGraphicAttributeUtils' commands - fill, stroke, weight, cap,
//   join, miter and the even-odd fill rule, which a script cannot set (the DOM has no property for it) - and IXPAttributeFacade's
//   opacities; groups by kGroupCmdBoss. ONE COMMAND SEQUENCE: one undo step, and a fault anywhere takes all of it back.
//  COLOURS UNNAMED (KIDMCPColours): an SVG of a hundred colours leaves no swatch behind it.
//  WHAT IT DID NOT DRAW IS SAID: the made item's label kesSvgReport (KIDMCPSvg::Report::Words).
//  NOTHING OUT OF ALL MEASURE (2026-12-13): a drawing that would reach more than InDesign's largest page side past the spread
//   is refused whole before the first command (KIDMCPItemSize::PathOutOfMeasure, as every path this plug-in writes); a stroke
//   is no heavier than the Stroke panel's 800 pt, a miter limit within its 1 to 500.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPSvgPlace_h__
#define __KIDMCPSvgPlace_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID
#include "PMMatrix.h"
#include "UIDRef.h"

#include "KIDMCPSvg.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPSvgPlace
{
	/** How many points one px of an SVG is: one - the size InDesign itself places an SVG at (measured 2026-11-16, InDesign 21.0.2:
		an SVG of width 100, height 50 placed as a 100 x 50 point item, its own box 0, 0 - 100, 50 - the viewport, also when the
		drawing does not fill it; width="72pt" height="1in" as 72 x 72 points - a length with a unit its real size, KIDMCPSvg's
		UserUnits; measured with two probes). Not CSS's 0.75: what kesPlaceSVG draws is
		the size of the SVG placed, and kesConvertToPaths lays the drawing onto that box. */
	const double kPointsPerPx = 1.0;

	/** page.kesPlaceSVG(source[, origin]): `source` an SVG's text or its file (a File, or a full Windows path), drawn as
		InDesign's own paths on the page's spread, in the document's active layer, its viewport's top-left at `origin` ([x, y] as
		the rulers give it, in the script's units; the page's top-left when left out). One undo step, Place SVG as Paths. The answer is the made
		item - a group when there is more than one thing to draw - whose label kesSvgReport says what was drawn and what was not. */
	ErrorCode Place(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** svg.kesConvertToPaths(): a placed SVG (its file, through its link) drawn as InDesign's own paths where it stands - its
		place, size and turn, on its layer and in its place among its siblings - and the SVG with its frame taken away. One undo
		step, Convert SVG to Paths, which also brings the SVG back. The answer is the made item, its label kesSvgReport as
		Place's. A hidden SVG's paths are hidden. Refused in words: a link whose file is not there (an embedded SVG is not read),
		an SVG anchored in text, a frame that is locked (itself, its layer, a group it is in), a frame with text on its path -
		the frame is taken away, and what hangs from it would go too. */
	ErrorCode Convert(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** The tree made page items in `parentLayer` (a spread layer), `toPasteboard` taking the tree's points onto the pasteboard -
		inside the caller's command sequence. The made item: the root's one child alone, or a group of its children; a nil UIDRef
		and why when nothing was drawn or a command failed. */
	UIDRef Make(const KIDMCPSvg::Node& root, const PMMatrix& toPasteboard, const UIDRef& parentLayer, std::string& why);
}

#endif // __KIDMCPSvgPlace_h__

// End, KIDMCPSvgPlace.h.
