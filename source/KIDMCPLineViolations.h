//========================================================================================
//
//  KIDMCPLineViolations.h - line.kesHjViolation / kesHyphenationViolation / kesKeepsViolation / kesTightness (2026-11-04,
//  UserVoice 38758576 "Add a H&J violation property to InDesign Script" - "read the amount of H&J violation on a given
//  line ... better ways to trim the text").
//
//  What the composer said of a composed line, as IWaxLine keeps it: GetJustificationViolationAmt ("0 = no violation, 100 ==
//   complete violation"), GetHyphenationViolation ("an unwanted hyphen had to be used"), GetKeepsViolation and GetLineTightness
//   ("considered in order to favor justification consistency"). InDesign's H&J Violations and Keeps Violations highlights are
//   drawn from these (IGlobalTextAdornment.h). The DOM has the highlights' on/off only - document.textPreferences.
//   highlightHjViolations / highlightKeeps (the type library of 21.0, searched whole).
//  NOT YET MEASURED (2026-11-04, compiled only): whether the values are there with the highlights off, how the amount maps to the
//   highlight's three shades, Japanese composition, overset lines - suite hjviolation asks the first and the last.
//  A FIFTH (2026-11-05): line.kesEndsWithHyphen - IWaxLine::LineEndsWithHyphen, which the composer sets (SetHyphenState). Measured
//   the same day on 21.0.2 (Minion Pro 12 pt, frames 45-50 pt wide): true for a line the composer broke inside a word with its own
//   hyphen (its last character a letter - "internation|alization" with English: USA), for a discretionary hyphen used (last character
//   DISCRETIONARY_HYPHEN, hyphenation on or off) and for a hard hyphen ("-"); false for the last line. A Japanese paragraph (the
//   Japanese edition's default language) hyphenates no English word. A script can only guess the composer's hyphen from the words
//   either side of the break (Peter Kahrel's get_hyphens.jsx, gappy by its own account); Find cannot find it.
//  AND KINSOKU (2026-12-10): line.kesKinsoku - what kinsoku did to the line (pushed a character in, pushed one out, hung one past
//   the measure) - and line.kesOverhang - how far its characters stand outside the column at each end. Nothing in the wax says the
//   first: the run flags IWaxRun::kRunKinsoku_PushIn / PushOut were 0 on every run measured, and InDesign's kinsoku highlight colours
//   a unit by where it stands, not by what the composer did. It is read from the line's natural width against the measure and the
//   paragraph's kinsoku table at the break - checked against the composer itself.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPLineViolations_h__
#define __KIDMCPLineViolations_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID
#include "PMReal.h"

#include <string>

class IScript;
class IScriptRequestData;
class ITextModel;

namespace KIDMCPLineViolations
{
	/** What the composer said of the line holding one text index. */
	struct Facts
	{
		int32 justification;	// 0 no violation .. 100 complete violation
		bool hyphenation;		// an unwanted hyphen had to be used
		bool keeps;				// a keeps violation
		int32 tightness;		// IWaxLine::LineTightness
		bool overset;			// the line is in no frame (its parcel key invalid, or its text past the story's first overset index)
		bool endsWithHyphen;	// the composer broke the line with a hyphen of its own (IWaxLine::LineEndsWithHyphen)
		bool composed;			// false: the line is damaged - not composed again since its text changed (seen past the first
								//  overset line) - and the values above say nothing of it (Get answers NOTHING / UNKNOWN)
		Facts() : justification(0), hyphenation(false), keeps(false), tightness(0), overset(false), endsWithHyphen(false), composed(true) {}
	};

	/** The facts of the wax line holding text index `index` of the story `model` - a damaged frame list recomposed first (the wax
		is the composer's last answer). Main thread. @return false, with why, when no line holds it (the story was never composed). */
	bool Read(ITextModel* model, int32 index, Facts& out, std::string& why);

	/** What kinsoku did to a line - KesKinsoku's members. */
	enum Kinsoku
	{
		kKinsokuNone = 0,		// nothing: a natural break, or no kinsoku table
		kKinsokuPushedIn,		// set tighter than its natural width, ending in a unit that may not be parted at its end
		kKinsokuPushedOut,		// set looser: the next line opens with a kinsoku unit whose first character would have fitted here
		kKinsokuHanging,		// its last character, one the table lets hang, set past the measure
		kKinsokuUnknown			// not judged: ReadKinsoku said why not (the script property answers this, not an error - 2026-12-10)
	};

	/** What kinsoku did to the line holding text index `index` of the story `model` (recomposed first as Read does). Main thread.
		@return false, with why, when it is not known: no line holds it, the line is set in more than one tile (a drop cap beside it,
		a text wrap splitting it), the line is damaged (not composed again since its text changed), the paragraph's settings cannot be read, the
		next line has no runs (the first overset line keeps its widths but none) - Get answers kKinsokuUnknown for all of these. */
	bool ReadKinsoku(ITextModel* model, int32 index, Kinsoku& out, std::string& why);

	/** How far the characters of the line holding `index` stand outside its column, at its start and at its end, in points along the
		line (0 where they do not) - optical margin alignment, a hanging character. vertical says the line runs down the page.
		unset: the line is overset (in no column) or not composed - there is nothing to measure, and Get answers NOTHING.
		@return false, with why, when no line holds it or its column cannot be read; true with unset for an overset line. */
	bool ReadOverhang(ITextModel* model, int32 index, PMReal& start, PMReal& end, bool& vertical, bool& unset, std::string& why);

	/** One of the seven properties of a Line (propID says which) - read-only; the line is the one its first character is in. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why);
}

#endif // __KIDMCPLineViolations_h__
