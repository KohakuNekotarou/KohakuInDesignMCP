//========================================================================================
//
//  KIDMCPTableWhere.h - where a table's cell or row stands: the text frame it is laid out in, and that frame's page
//  (cell.kesParentTextFrame / cell.kesParentPage, and the same pair on a row - 2026-11-02).
//
//  WHY: the scripting DOM gives a page item its parentPage and a text its parentTextFrames, but a Cell and a Row
//   neither (asked for in 2022, with no answer from
//   Adobe). What a script has instead is cell.insertionPoints[0].parentTextFrames (measured 2026-11-02 in 21.0: right
//   for every cell placed, empty for a row pushed out of the last frame), which the request calls clumsy.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPTableWhere_h__
#define __KIDMCPTableWhere_h__

#include "PMRect.h"
#include "UIDRef.h"

#include <vector>

class IScript;
class ITextModel;			// ComposeThrough (TextIndex comes with UIDRef.h's BaseType.h)

namespace KIDMCPTableWhere
{
	/** The text frame (the scripting TextFrame: the spline item, not its columns) a cell or a row of a table is laid out
		in, and the page that frame's column stands on.

		THE PLACE'S OWN PARCEL, NOT THE TABLE'S ANCHOR (another plug-in's measured rule, another plug-in's code): asked by the anchor, a row
		 on the table's second page names the first page's frame, and a row pushed out of the last frame is "in" the frame
		 the table starts in. Asked of the cell's own text, a pushed-out row is nowhere - what a person sees.
		COMPOSED FIRST, AS another plug-in's ComposeThrough DOES: the story's frame list as a whole (where a row goes, or whether it is
		 pushed out, is decided there), then the cell's own parcel list through the cell. Under SaveRestoreModifiedState:
		 a read leaves a clean document clean.
		A row answers for its first cell's anchor; a header or footer row, drawn again in every frame the table runs
		through, answers the first frame its cells are laid out in. A cell merged across rows answers for its anchor.

		@param cellOrRow the script object of a Cell or a Row (kScriptCellRefBoss - IScriptCellRef).
		@param outFrame [out] the text frame, or UIDRef::gNull when the cell is overset (its row pushed out, or the whole
			table overset).
		@param outPage [out] the page, or UIDRef::gNull when there is no frame or the frame stands on the pasteboard.
		@return false when the object is not a cell or row of a table this can read; both outs are then gNull. */
	bool Locate(IScript* cellOrRow, UIDRef& outFrame, UIDRef& outPage);

	/** The story composed through `at`, as another plug-in's ComposeThrough does it: outside the body the frame list as
		a whole first, then the place's own parcel list through the place - each only while damaged. (A footnote's number
		reads it too - KIDMCPDomGaps::NoteNumber: a reference pushed to another page is numbered again only once composed,
		measured.) The caller keeps a clean document clean (SaveRestoreModifiedState). */
	void ComposeThrough(ITextModel* model, TextIndex at);

	/** The text frame (the spline item) the character at `at` is laid out in - body, cell or footnote alike - composed through
		it first as Locate does; kInvalidUID where it is overset. What is anchored in a text is drawn by that frame (2026-11-10,
		KIDMCPSvgExport: an anchored frame is no child of the frame in the hierarchy, and its holder has no parent to climb to). */
	UID TextFrameAt(ITextModel* model, TextIndex at);

	/** (2026-12-19, Show Where - KIDMCPVerify::ChangedSinceStart) The text frames a story's text stands in, in its frame list's
		order, each once (a frame of several columns once); none for a story with no frame. Appended to out. */
	void FramesOfStory(ITextModel* model, std::vector<UID>& out);

	/** cell.kesGeometricBounds (2026-11-05 - one a script can do, but badly: a script
		duplicates the frame and turns the cell into a graphic cell to measure it): the cell's box as
		geometricBounds gives a rectangle's - [top, left, bottom, right] in the rulers' coordinates, points. The box is ITableLayout's
		path bounds of the cell's parcel (along its strokes' centres - cell.width by cell.height), through GetParcelToTextFrameMatrix
		and the column's InnerToPasteboardMatrix, boxed as geometricBounds boxes a rotated item, less the rulers' zero point on the
		pasteboard (ITransformUpdateUtils::PasteboardZeroPoint at its centre - the ruler origin and zeroPoint settings in). Measured
		with a probe: a 100 x 30 cell at a frame's corner [100, 100] read [100.354, 100.354, 130.354,
		200.354] - 0.354 the table border's half (0.25 mm) - and a frame turned 30 degrees boxed 111.6 x 93.3. The cell's text is
		composed first, as Locate does (a clean document left clean). A merged cell answers for its anchor.
		@return false when it is no cell this can read, or the cell is laid out nowhere (its row pushed out). */
	bool RulerBox(IScript* cell, PMRect& out);
}

#endif // __KIDMCPTableWhere_h__

// End, KIDMCPTableWhere.h.
