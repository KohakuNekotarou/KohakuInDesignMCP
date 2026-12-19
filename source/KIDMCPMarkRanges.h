//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP)
//
//  Character ranges a mark lights up, kept in the one shape the text adornment can draw straight
//  from: sorted, and fused wherever two pieces of the SAME mark in the SAME style overlap or touch.
//
//  COPIED FROM another plug-in's source (2026-09-05) AND WIDENED. Another plug-in's list carries
//  one kind of mark ("this changed"), so any two overlapping ranges could be fused. Here a range
//  carries the STYLE it is drawn in (wash / wavy / strike / caret) and the NUMBER of the mark it
//  belongs to, and only ranges that agree on both are fused: a wash and a strike over the same
//  characters are two different statements, and mark #1 and mark #2 over the same word are two
//  different answers to "which finding is this" - fusing either would erase a meaning.
//  => The list is therefore NOT free of overlaps across numbers/styles, only within one pair, and
//    the intersection below walks the list rather than binary-searching it. The lists are short
//    (a handful of findings per story), so the cost does not matter; the correctness does.
//
//  fFirst MARKS THE PIECE THAT CARRIES THE BADGE. A mark may cover several ranges (a group -
//  "these two spellings disagree"); the badge and label are drawn once, at the first range, and
//  this flag is how the drawing side knows which piece that is without a second lookup.
//
//  HEADER-ONLY AND FREE OF THE SDK EXCEPT FOR TextIndex/int32/bool16, so it is built and run
//  outside InDesign by a test program (a stub BaseType.h stands in for the SDK's).
//
//========================================================================================

#ifndef __KIDMCPMarkRanges_h__
#define __KIDMCPMarkRanges_h__

#include "BaseType.h"		// TextIndex, int32, bool16

#include <algorithm>
#include <vector>

namespace KIDMCPMark
{
	/** How a range is drawn. kPencil and kCircle are the page side's styles and never appear in a text list: kPencil is a
		free-hand stroke the PERSON drew with the blue pencil (2026-09-06), kCircle rings an item or a rectangle as a hand would
		(2026-11-02, for a recording). kBox frames an item or a rectangle - and, since 2026-11-07, text: one frame
		a line, open where the mark goes on into the next run of the same line (RunPiece::fOpenStart / fOpenEnd). */
	enum Style { kWash = 0, kWavy = 1, kStrike = 2, kCaret = 3, kBox = 4, kPencil = 5, kCircle = 6 };

	/** One stretch of characters of one story, belonging to one mark. */
	struct Range
	{
		TextIndex	fFrom;		// first character
		TextIndex	fTo;		// one PAST the last
		Style		fStyle;
		int32		fNumber;	// the mark this piece belongs to
		bool16		fFirst;		// the first piece of its mark - where the badge and label are drawn

		Range() : fFrom(0), fTo(0), fStyle(kWash), fNumber(0), fFirst(kFalse) {}
	};

	typedef std::vector<Range> RangeList;

	/** Reading order, then mark number, then style, then end - a total order so a merge is deterministic. */
	inline bool RangeIsBefore(const Range& a, const Range& b)
	{
		if (a.fFrom != b.fFrom)		return a.fFrom < b.fFrom;
		if (a.fNumber != b.fNumber)	return a.fNumber < b.fNumber;
		if (a.fStyle != b.fStyle)	return a.fStyle < b.fStyle;
		return a.fTo < b.fTo;
	}

	/** Sort, drop the empty ones, and fuse what overlaps or touches WITHIN one (number, style).

		@param ranges [in,out] rewritten in place: sorted, non-empty, fused per (number, style).
	*/
	inline void MergeRanges(RangeList& ranges)
	{
		RangeList kept;
		kept.reserve(ranges.size());
		for (RangeList::const_iterator it = ranges.begin(); it != ranges.end(); ++it)
			if (it->fFrom < it->fTo)
				kept.push_back(*it);

		std::sort(kept.begin(), kept.end(), RangeIsBefore);

		RangeList merged;
		merged.reserve(kept.size());
		for (RangeList::const_iterator it = kept.begin(); it != kept.end(); ++it)
		{
			// Fuse only with a piece of the SAME number and style; otherwise keep both, overlapping or not.
			// ">=" on fTo: a range that STARTS where the last one ended touches it, and touching fuses.
			bool fused = false;
			for (RangeList::iterator m = merged.begin(); m != merged.end(); ++m)
			{
				if (m->fNumber == it->fNumber && m->fStyle == it->fStyle
					&& it->fFrom <= m->fTo && it->fTo >= m->fFrom)
				{
					if (it->fFrom < m->fFrom) m->fFrom = it->fFrom;
					if (it->fTo   > m->fTo)   m->fTo   = it->fTo;
					if (it->fFirst)           m->fFirst = kTrue;
					fused = true;
					break;
				}
			}
			if (!fused)
				merged.push_back(*it);
		}

		std::sort(merged.begin(), merged.end(), RangeIsBefore);
		ranges.swap(merged);
	}

	/** The part of a merged list that falls inside [runStart, runEnd), as offsets into that run -
		the form the wax asks its questions in (a run reports its own characters from 0).

		fFirst travels only when the range BEGINS inside this run: the badge belongs at the start of
		its range, and a run that holds the middle of a range must not draw a second one.
	*/
	inline void IntersectRanges(const RangeList& merged, TextIndex runStart, TextIndex runEnd, RangeList& out)
	{
		out.clear();
		if (runEnd <= runStart || merged.empty())
			return;

		for (RangeList::const_iterator it = merged.begin(); it != merged.end() && it->fFrom < runEnd; ++it)
		{
			if (it->fTo <= runStart)
				continue;
			const TextIndex from = (it->fFrom > runStart) ? it->fFrom : runStart;
			const TextIndex to   = (it->fTo   < runEnd)   ? it->fTo   : runEnd;
			if (from < to)
			{
				Range piece = *it;
				piece.fFrom  = from - runStart;
				piece.fTo    = to - runStart;
				piece.fFirst = (it->fFirst && it->fFrom >= runStart) ? kTrue : kFalse;
				out.push_back(piece);
			}
		}
	}

	// (RangesTouchRun - does any of a merged list fall inside a run - stood here from 2026-09-05 to 2026-10-24 and was
	//  never called: GetCouldDraw asks KIDMCPMark::PiecesForRun, which cuts the pieces it then draws.)
}

#endif // __KIDMCPMarkRanges_h__

// End, KIDMCPMarkRanges.h.
