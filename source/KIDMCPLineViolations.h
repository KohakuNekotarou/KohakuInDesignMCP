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
//  The values are there with the highlights off, and no violation is judged of an overset line (suite hjviolation). NOT MEASURED:
//   how the amount maps to the highlight's three shades, and Japanese composition.
//  A FIFTH (2026-11-05): line.kesEndsWithHyphen - IWaxLine::LineEndsWithHyphen, which the composer sets (SetHyphenState). Measured
//   the same day on 21.0.2 (Minion Pro 12 pt, frames 45-50 pt wide): true for a line the composer broke inside a word with its own
//   hyphen (its last character a letter - "internation|alization" with English: USA), for a discretionary hyphen used (last character
//   DISCRETIONARY_HYPHEN, hyphenation on or off) and for a hard hyphen ("-"); false for the last line. A Japanese paragraph (the
//   Japanese edition's default language) hyphenates no English word. A script can only guess the composer's hyphen from the words
//   either side of the break; Find cannot find it.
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

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPLineViolations
{
	/** One of the seven properties of a Line (propID says which) - read-only; the line is the one its first character is in.
		A damaged frame list is recomposed first (the wax is the composer's last answer). Main thread. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why);
}

#endif // __KIDMCPLineViolations_h__
