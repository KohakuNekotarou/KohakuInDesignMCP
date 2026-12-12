//========================================================================================
//
//  KIDMCPItemSize.h - pageItem.kesWidth / kesHeight (2026-11-04 - UserVoice 33940285 "Expose a page item's height
//  and width to scripting", with the same meaning as the Transform panel's W and H).
//
//  MEASURED FIRST: the Transform panel's W
//   and H are the item's own box - its stroke too while Dimensions Include Stroke Weight is on - with its sides measured on the
//   pasteboard: rotating the item leaves them, its own and its groups' scaling is in them, a skewed item's H is its slanted side,
//   and Transformations are Totals does not move them (it moves the scale and rotation fields only). IGeometryFacade::
//   GetItemsDimensions(items, InnerCoordinates(), PreferredBoundsKind(), PasteboardCoordinates()) gave the panel's own numbers for
//   every placed item; an item anchored in overset text - which the panel cannot show, and whose geometricBounds throws - is
//   measured by the same rule from its own box and matrices (the facade is not asked of it: it is the facade of placed things).
//  WHY HERE, THOUGH A SCRIPT CAN DO IT (2026-11-04): resolve() gives the same numbers in six lines, but they are not
//   found - the obvious geometricBounds is wrong for a rotated item and throws for an overset one, and the request's author
//   (2018) knew no way but to bring the item out of overset first.
//  WRITTEN TOO (2026-11-10): the four as the panel's fields are typed - Set and SetXY below.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPItemSize_h__
#define __KIDMCPItemSize_h__

#include "IPMUnknown.h"
#include "PMPoint.h"
#include "PMReal.h"

#include <string>

class IScript;
class IScriptRequestData;
class UIDRef;

namespace KIDMCPItemSize
{
	/** The Transform panel's W and H of a page item, in points (see above). Main thread.
		@return false, with why, when it is no page item (it has no geometry). */
	bool Measure(const UIDRef& item, PMReal& width, PMReal& height, std::string& why);

	/** kesWidth (height false) or kesHeight of a page item; in the script's units, the horizontal one for the width
		and the vertical one for the height (app.scriptPreferences.measurementUnit, or the document's rulers - as geometricBounds). */
	ErrorCode Get(IScriptRequestData* data, IScript* script, bool height, std::string& why);

	/** (2026-11-05 - one a script can do, but badly) The Transform panel's X and Y of a page item - W and H's other
		two fields: the panel's reference point (one of nine, 0 top-left .. 8 bottom-right - IReferencePointData's order) on the same
		box W and H measure (the item's own, its stroke in while Dimensions Include Stroke Weight is on), taken to the pasteboard by
		its matrices and less the rulers' zero point there (ITransformUpdateUtils::PasteboardZeroPoint - the ruler origin and the
		zero point in), in points. A script can ask resolve([anchor, bounds, INNER], SPREAD, true) - if it knows the panel's
		reference point, the stroke setting and that geometricBounds is the box around a rotated item, not its corner.
		@return false, with why, when it is no page item or it stands nowhere (anchored in overset text). */
	bool Locate(const UIDRef& item, int32 referencePosition, PMPoint& rulerPoint, std::string& why);

	/** (2026-11-12, for pageItem.kesPointsAlong) Where the rulers' zero stands on the pasteboard for this item, taken at the
		top left of its path's box - so a point of the item, carried to the pasteboard, less this is the point as the rulers give
		it (Locate's arithmetic, for any number of points and one zero for them all).
		@return false, with why, when it is no page item or it stands nowhere (anchored in overset text). */
	bool RulersZero(const UIDRef& item, PMPoint& zero, std::string& why);

	/** RulersZero for a place the item does not stand at now (where it stood before a fall): the rulers' zero for `point`, a point
		on the pasteboard of the item's spread. Nothing is composed.
		@return false, with why, when the item stands on no spread. */
	bool RulersZeroAt(const UIDRef& item, const PMPoint& point, PMPoint& zero, std::string& why);

	/** (2026-11-12) The text an item hangs in composed as far as its anchor - before the item's place is read by its matrices.
		WHY: an item anchored in text stands where its text was LAST COMPOSED, and text is composed when InDesign is idle or
		something asks - not when a script changes it. Measured (InDesign 21.0.2, a script alone): an anchored frame just made
		answered kesX and kesPointsAlong as if it stood at 0, 0; text put in before it left it where it had been; kesMorph
		took its shape from where it no longer was. The DOM's own geometricBounds composes first, and so do Locate and RulersZero
		now, and whoever carries an item's points to the pasteboard (KIDMCPFormulaPath's Carry). An item not in text: nothing
		is done. An anchor inside a frame that is itself anchored: the outer text first. */
	void ComposeAnchor(const UIDRef& item);

	/** kesX (y false) or kesY of a page item; the reference point the Transform panel has for a window of the item's
		document (IKIDMCPUiReader::TransformReferencePosition - top-left with no window); in the script's units. */
	ErrorCode GetXY(IScriptRequestData* data, IScript* script, bool y, std::string& why);

	/** Why a page item may not be changed - its own lock (Object > Lock), its layer's, or that of what it stands in (a group, the
		frame its anchor stands in, their layer); "" when nothing is locked. InDesign's commands and facades do not all ask
		(ITransformFacade moves an item on a locked layer; kCurveFitCmdBoss fits a locked item's path - measured 2026-11-10), so
		what writes asks here first. */
	std::string WhyLocked(const UIDRef& item);

	/** Whether the item hangs in text - itself, or a group or a frame it is in, anchored there. InDesign places such an item from
		its anchor each time the text composes, so a place written for it does not stand (what kesX refuses); a member of an
		anchored group put elsewhere made the group larger than its frame and the text overset (measured 2026-12-13). */
	bool HangsInText(const UIDRef& item);

	/** Whether `what` is the item itself or something the item stands in: a group or a frame it is in, the anchor it hangs from
		(a kInlineBoss) and the frame that anchor stands in, and so on up. What is taken away takes with it all that stands in it. */
	bool StandsIn(const UIDRef& item, const UID& what);

	/** Whether a box at these corners - points on the pasteboard - is out of all measure for this item: a corner that is no
		number, or one more than a pasteboard beyond its spread's (the spread's bounds grown by their own width and height on each
		side - what kesWidth and kesX refuse). For the others that put a page item somewhere: kSetPMMatrixCmdBoss asks nothing
		(measured 2026-12-13: it put a rectangle at 1e300 pt). An item on no spread: false. */
	bool BeyondPasteboard(const UIDRef& item, const PMPoint* corners, int32 count);

	/** Whether a PATH whose box has these corners - points on the pasteboard - is out of all measure: a corner that is no number,
		or one more than InDesign's largest page side (15552 pt) past its spread's bounds. Wider than BeyondPasteboard on purpose:
		a shape may be far larger than its page and show a part of itself on it (the arc of a circle thousands of points across),
		and the DOM's own entirePath writes any number at all (measured 2026-12-13: 1e9 pt). An item on no spread (anchored in
		overset text): a box more than twice that side across or down. */
	bool PathOutOfMeasure(const UIDRef& item, const PMPoint* corners, int32 count);

	// ---- WRITTEN (2026-11-10), as the Transform panel's four fields are typed in.

	/** kesWidth = v (height false) or kesHeight = v: the item resized along its own sides about the panel's reference point -
		which stays where it stands - the other side kept, so that the box W and H measure (its stroke's while Dimensions Include
		Stroke Weight is on) measures v on the pasteboard: IGeometryFacade::ResizeItems (the facade "used by panels"), its bounds
		the item's own, the value measured on the pasteboard (measured 2026-11-10: a group scaled twice took 300 as 300). A frame's
		content is not scaled (ReframeItems' way), a group's items are; an item anchored in text - in overset text too - is
		resized where it stands. Refused before anything is written: locked (LockedWhy); a side InDesign cannot change
		(CanChangeItemsWidth / Height - a level line's height, which ResizeItems answers with an alert); 0 or less, not finite, a
		box beyond its spread's pasteboard by more than the pasteboard (Beyond) or, standing nowhere, past InDesign's largest
		page side. The size read back after.
		@return kInvalidParameterError or kFailure, with why. */
	ErrorCode Set(IScriptRequestData* data, IScript* script, bool height, std::string& why);

	/** kesX = v (y false) or kesY = v: the item moved on the pasteboard by what takes its reference point to v in the rulers'
		coordinates - the zero point taken where it stands before the move, as GetXY reads it (ITransformFacade::TransformItems,
		TranslateBy). Refused before anything is written: standing nowhere (anchored in overset text); anchored in text, itself or
		a group it is in (AnchoredInText - what was written would not stand); locked; a move InDesign does not make
		(CanChangeItemsTransformValues); not finite, wholly off the spread's pasteboard (OffPasteboard - InDesign's 0x2C01) or
		beyond it by more than the pasteboard.
		@return kInvalidParameterError or kFailure, with why. */
	ErrorCode SetXY(IScriptRequestData* data, IScript* script, bool y, std::string& why);
}

#endif // __KIDMCPItemSize_h__
