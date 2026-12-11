//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  KIDMCPCaret.h - where a text's caret stands (2026-11-06): in layout coordinates, and the values the Info panel shows
//  with the caret placed.
//
//  text.kesCaretLine - [page, x1, y1, x2, y2]: the caret InDesign draws before this text (an insertion point: there) - its two ends
//   from that page's top-left, in the script's units: the form app.kesPointer gives a point in, so [page, x1, y1] goes to
//   layoutWindow.kesItemAt and pageItem.kesContains as it is. A script has no road to it - an insertion point's ascent and
//   descent are 0, vertical text's baseline stands off its caret, a path's text has a point and no direction (
//   measured 2026-11-04).
//   THE WAX ROAD, NOT THE DRAWN CARET: IWaxLineShape::GetCaretLineAt at the text's offset in its composed line answers in the
//    parcel's coordinates, and the parcel's matrix puts it where InDesign draws the caret - in fourteen scenes (2026-11-06), without
//    selecting anything: the drawn caret (ITextCaret::GetCaretBounds) is a UI part's, and only of the one caret there is.
//  text.kesCaret - [container, x, y]: the X and Y the Info panel shows with the caret placed there - the DOM's point (horizontalOffset,
//   baseline) in the axes of the parcel the text is laid out in, from its top-left: a frame's column, inside the frame's insets
//   (the second column's own left); turned with vertical text; a cell's text area, inside its insets; a path's top-left. The
//   container is the frame, the cell or the path. Matched to the thousandth in fourteen scenes (2026-11-06, a probe).
//  Both are null where the text is laid out nowhere (overset). Read-only. Composing to answer leaves a clean document clean.
//
//========================================================================================

#ifndef __KIDMCPCaret_h__
#define __KIDMCPCaret_h__

#include <string>
#include <vector>

class IScript;
class IScriptRequestData;
class ITextModel;

namespace KIDMCPCaret
{
	/** text.kesCaretLine into data's return data. kFailure with why when the object is not text. */
	ErrorCode Line(IScriptRequestData* data, IScript* script, std::string& why);

	/** text.kesCaret into data's return data. kFailure with why when the object is not text. */
	ErrorCode InfoPosition(IScriptRequestData* data, IScript* script, std::string& why);

	/** text.kesLineBoxes into data's return data (2026-11-08): [[page, [y1, x1, y2, x2]], ...] - for each line the text is laid out
		on, the box selecting it highlights there (the carets at its ends on that line, Line's road), in the rulers' coordinates as
		geometricBounds is written. kFailure with why when the object is not text. */
	ErrorCode LineBoxes(IScriptRequestData* data, IScript* script, std::string& why);

	/** Where one character stands (2026-11-12, for text.kesStyleEach's line, col, v, x and y). */
	struct Standing
	{
		int32	fLine = -1;			///< the number of its line among the lines the text is laid out on, from 0; -1: laid out nowhere (overset)
		int32	fColumn = 0;		///< its number among the text's characters on that line, from 0
		int32	fInLine = 0;		///< how many of the text's characters that line holds
		double	fX = 0.0, fY = 0.0;	///< the middle of the place it takes, on the pasteboard: between the caret before it and the caret after
		double	fAcross = 0.0, fDown = 0.0;	///< the size of the box round that place (the two carets), on the pasteboard
		int32	fIn = -1;			///< which of `columns` its line stands in (its number there); -1: laid out nowhere, or `columns` not asked for
		bool	fSlanted = false;	///< its carets stand neither upright nor level on the pasteboard: a frame that is turned, text on a curve, skewed text
		double	fCorners[8] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };	///< the place's four corners on the pasteboard, one after another round it: the caret before (top, bottom), the caret after (bottom, top) - x then y of each
	};

	/** Where each character of [start, start + count) stands: `out` one for each, `lines` how many lines they are laid out on,
		`box` the box round them all on the pasteboard (left, top, right, bottom). The carets are LineBoxes' (the line's caret in
		the parcel's coordinates, the parcel's matrix to the pasteboard), one before each character and one after a line's last.
		Composes the story first: the caller is writing, or keeps a clean document clean.
		@param columns when given: the frames (the columns' own items - a text frame's children) the lines stand in, each once.
		@return false, with why, when the story was never composed. */
	bool Standings(ITextModel* model, int32 start, int32 count, std::vector<Standing>& out, int32& lines, double box[4], std::string& why,
				   std::vector<UID>* columns = nullptr);
}

#endif // __KIDMCPCaret_h__
