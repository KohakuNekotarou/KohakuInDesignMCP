//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - paths out of arithmetic, for a script (2026-11-12):
//
//    pageItem.kesPlot(formula[, scale][, stretch])          the item's path becomes the curve a formula draws
//    pageItem.kesShape(name[, values][, scale][, stretch])  ... or a named shape's (app.kesShapes lists them)
//    pageItem.kesDrawPart(from, to[, together])             only the part of the path between two fractions of its length
//    pageItem.kesPointsAlong(count)                         places spaced evenly along the path, and the way it goes there
//    pageItem.kesMorph(from, to, amount)                    the shape between two other items' paths
//    pageItem.kesRoundPath(radius[, of])                    its corners melted into curves, as a mesh is smoothed
//    pageItem.kesWarp(formula[, of])                        every place of the path moved by a formula of where it is
//    pageItem.kesTurn(angles[, zoom[, of[, distance]]])     its flat shape turned in space, as the eye sees it (2026-11-16)
//    group.kesSolid(of, thickness, angles[, zoom[, distance[, sides[, light[, tints]]]]]) another item's shape as a solid, drawn into
//                                    the group's items (2026-11-16; the last three, its look, the same evening)
//    app.kesWorkOut(formula[, count])                       a formula's values as a table, for a script to set anything by
//    app.kesShowNow([milliseconds])                         the front window drawn in the middle of a script, at a pace
//
//  WHY HERE AND NOT IN A SCRIPT. A script can work a formula out and set entirePath to the points - a polygon of thousands
//   of corners. What it has not is the fit (KIDMCPCurveMath::Fit: the few Bezier curves that follow the formula, its corners
//   kept as corners), a path's length point by point, the part of a Bezier path between two lengths, and a window that is
//   drawn before the script ends. The arithmetic is KIDMCPFormula and KIDMCPCurveMath, which know nothing of InDesign and
//   are tested outside it (a test program); this file is the path read and written, and what the item remembers.
//
//  THE ITEM IS THE FRAME. kesPlot does not make an item: it gives the path of the one it is called on - a line, a
//   rectangle, a text frame, a frame with a picture - the formula's shape, fitted into the box the item's path has, its
//   fill, stroke, text and picture left as they are. So a frame of any kind can have a formula's outline.
//
//  WHAT THE ITEM REMEMBERS, in labels of its own (item.extractLabel reads them; they travel with the document and its IDML):
//    kesFormula    the formula its path was last drawn from, as it was given (a named shape's written out).
//    kesPlotBox    the box the curve is fitted into, and a hash of the path the fit left. A SECOND kesPlot ON THE SAME ITEM
//                   FITS INTO THE SAME BOX - not into the box of the curve the first one left, which is another shape and
//                   would shrink plot after plot. Only while the path is still the one the last plot left (the hash): an
//                   item resized or redrawn since is taken as it stands.
//    kesWholePath  set by kesDrawPart: the whole path (KIDMCPCurveMath::Pack) and a hash of the part now in its place, so
//                   the next kesDrawPart takes its part of the WHOLE - 0 to 0.1, then 0 to 0.2, grows a line - and 0 to 1
//                   puts the whole back to the last bit. A path edited since (the hash) is its own whole.
//   All in the item's own coordinates, so an item moved, rotated or scaled as a whole takes its box and its whole path along.
//
//  TEXT ON THE ITEM'S PATH keeps its place on a path that takes another's place: its brackets are set again AFTER the
//   path's own sequence has ended (SettleText in the .cpp says why), in a command undone and redone with that step.
//
//  Every change is one undo step (Plot Formula / Draw Part of Path / Morph Path / Round Path / Warp Path / Turn Path / Solid /
//  Taper Line / Dots). A locked item is refused (the path command does not ask), and so is a path that would reach more than
//  InDesign's largest page side past the item's spread, or to what is no number (the command does not ask that either).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPFormulaPath_h__
#define __KIDMCPFormulaPath_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID
#include "PMPathPoint.h"		// PointOf
#include "UIDRef.h"

#include "KIDMCPCurveMath.h"		// Paths

#include <string>

class IScript;
class IScriptRequestData;
class ScriptData;

namespace KIDMCPFormulaPath
{
	/** pageItem.kesPlot(formula[, scale][, stretch]) and pageItem.kesShape(name[, values][, scale][, stretch]): the item's
		path replaced by the curve, one undo step. The answer is the number of points the path has afterwards. */
	ErrorCode Plot(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** app.kesShapes: [[name, values, formula, what it is], ...]. */
	void Shapes(ScriptData& out);

	/** pageItem.kesDrawPart(from, to[, together]): the part of the item's whole path between two fractions of its length put
		in the path's place, one undo step. The answer is the number of points the path has afterwards. */
	ErrorCode DrawPart(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesPointsAlong(count): [[x, y, angle], ...] - places evenly apart along the path as it stands now, as the
		rulers give them (pathPoint.anchor's way), and the way the path goes at each in degrees (rotationAngle's way). */
	ErrorCode PointsAlong(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** app.kesShowNow([milliseconds]): the front layout window composed and drawn now - once `milliseconds` have gone by
		since it last drew one, so a loop that calls it once a frame runs at that pace. The answer is how many milliseconds
		it waited. */
	ErrorCode ShowNow(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesMorph(from, to, amount): the item's path made the shape `amount` of the way from one item's path to
		another's (0 the first, 1 the second), where the two stand, one undo step. Each path is walked by its length and the
		places of the two matched one to one - a closed pair turned so they lie nearest - so any two shapes change into one
		another, whatever their points. The answer is the number of points the path has afterwards. */
	ErrorCode Morph(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesRoundPath(radius[, of]): the item's paths rounded - every corner melted into a curve of about `radius`
		(KIDMCPCurveMath::Round, the two-dimensional kin of smoothing a mesh) - or, with `of`, that item's paths rounded and
		given to this one, so a radius that grows call by call rounds the same shape more and more. Every path of a compound
		path (letters made into outlines, their holes) is rounded by itself. One undo step. The answer is the number of points
		the paths have afterwards. */
	ErrorCode RoundPath(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesWarp(formula[, of]): every place of the item's paths (or of another item's, given to this one) moved by a
		formula of where it is - dx across and dy up, in points, from x and y (its place in the shape's box, from the bottom
		left), u (how far along its path), w and h (the box's size) and p (its path's number): a line that sags, letters that
		drip, a shape that bulges. One undo step. The answer is the number of points the paths have afterwards. */
	ErrorCode Warp(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesTurn(angles[, zoom[, of[, distance]]]) (2026-11-16): the item's FLAT shape - or another item's, given to this one
		where it stands - turned in space and seen (KIDMCPTurn: spun round its upright axis, tipped round its level axis, rolled in
		its own plane, made `zoom` times as large, about the middle of its box; seen from endlessly far, or from `distance`). THE
		FLAT SHAPE IS KEPT in the item's label kesFlatPath, with a hash of the path the turn wrote: the next turn turns it again,
		not the last one - no drift however many turns - and a turn of whole turns at zoom 1 gives it back to the last bit and
		forgets it; a path changed since by anything else is the new flat shape. One undo step, Turn Path. The answer is the number
		of points the paths have afterwards. */
	ErrorCode Turn(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** group.kesSolid(of, thickness, angles[, zoom[, distance[, sides[, light[, tints]]]]]) (2026-11-16): `of`'s shape pushed back
		`thickness` - half before its plane, half behind - turned in space as kesTurn turns it, and seen (KIDMCPSolid): the walls that
		face the eye, far ones first, and the face. DRAWN INTO THE GROUP'S OWN PATH ITEMS, back to front, one part each (no item is
		made or reordered): the walls, then the face in front of them; the items left over get a path of no area at the middle. The
		face takes `of`'s fill and its tint; the walls the sides' colour - `of`'s stroke colour (its fill when it has none) unless
		`sides` names a swatch - at a tint from the light, which comes from `light` ([x, y, z]; the upper left before the page when
		left out): KIDMCPSolid::Tint between `tints` [with no light, facing it] - 100 and 30 when left out, in steps of 5. A group with
		fewer path items than the parts is refused in words. One undo step, Solid. The answer is the number of parts. */
	ErrorCode Solid(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesTaper(formula[, of]): the item's path made the outline of a line that follows its path (or another
		item's, given to this one) and is as wide at each place as the formula's `width` says - from u (how far along its
		path, 0 to 1), s and len (the length up to the place and the path's whole length) and p (its path's number): a stroke
		that swells and thins. One undo step. The answer is the number of points the path has afterwards. */
	ErrorCode Taper(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** pageItem.kesDots(places): the item's paths made a round dot for every [x, y, diameter] - its middle as the rulers
		give it, its width in the rulers' units: one compound path of any number of dots, in one call. One undo step. The
		answer is the number of dots. */
	ErrorCode Dots(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** app.kesWorkOut(formula[, count]): the formula's lines worked out `count` times, from i (0 to count - 1), n (count) and
		u (i / (n - 1)) - [[names...], [values of i = 0...], [values of i = 1...], ...], for a script to set anything by: an
		item's place, its turn, its opacity. Nothing in a document is read or changed. */
	ErrorCode WorkOut(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** How many points one of the script's units is, for a length of this kind (a ScriptData::UnitType: the rulers' across or
		down, a text size, a typographic length, a stroke's weight) - what ScriptData::GetUnit makes of the number 1, by the
		script's measurementUnit or the document's own units, as every property of the DOM. A LENGTH A FORMULA GIVES OR IS
		GIVEN IS TURNED BY IT, so that a formula's number is the number the DOM's own property takes: in a document that
		measures text in Q, pointSize = 12 is 12 Q - and "size = 12" must be too (until 2026-11-12 a formula's lengths were
		points whatever the document: 12 came back from pointSize as 16.93). 1 when it cannot be asked. */
	double PointsPerUnit(IScriptRequestData* data, IScript* script, int unitType);

	/** A length a script gave among many (a place of kesColorsAt, a dot of kesDots), in points: a plain number is in the
		script's unit - `perUnit` points each, asked once for them all with PointsPerUnit - and what comes with a unit of
		its own ("12mm") is asked for itself. false when it is no length, or no number. */
	bool Points(const ScriptData& value, double perUnit, int unitType, IScriptRequestData* data, IScript* script, double& points);
	/** (2026-11-15, for KIDMCPPutItems - an outlined line of text falling apart) An item's paths in its own frame, and paths
		written to it: the formula doors' own reading and writing (kSetSplineFramePointsCmdBoss, inside the caller's sequence). */
	void ReadItemPaths(const UIDRef& item, KIDMCPCurveMath::Paths& out);
	ErrorCode WriteItemPaths(const UIDRef& item, const KIDMCPCurveMath::Paths& paths, std::string& why);
	/** (2026-11-16, for KIDMCPSvgPlace - a shape of one path made by IPathUtils::CreateSpline alone) A knot as the point
		WriteItemPaths writes for it: its kind read from its handles - a line's point, a smooth point, a corner. */
	PMPathPoint PointOf(const KIDMCPCurveMath::Knot& knot);

}

#endif // __KIDMCPFormulaPath_h__

// End, KIDMCPFormulaPath.h.
