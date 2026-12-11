//========================================================================================
//
//  KIDMCPRunInStyles.h - text / story .kesRunInStyles (2026-11-08): which character style a paragraph's nested styles, nested line
//  styles and GREP styles give which of its characters - the runs a person sees formatted by them, read as InDesign composes them.
//
//  WHAT A SCRIPT HAS INSTEAD: nothing that names them. appliedCharacterStyle and textStyleRanges show only the character styles
//   applied by hand (forum answers: "that formatting does not show in textStyleRanges"; no answer gives the range a GREP style
//   took); a script has to search again with each GREP style's own expression, and to imitate each nested style's rule ("through
//   the first tab", "up to 2 sentences") itself.
//  WHAT C++ HAS: IRunInStylesUtils::ParseParagraphForRunInStyles (kUtilsBoss) - "calculate the Run-In style transition points
//   for the given paragraph": an ordered list of runs, each with the character styles on it (more than one where they stack), its
//   length in characters, and the nested line style's rule and lines it came from. No use of it anywhere in the SDK.
//  A nested line style counts composed lines, so the story is composed first where it is damaged (KIDMCPMissingGlyphs' way).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPRunInStyles_h__
#define __KIDMCPRunInStyles_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPRunInStyles
{
	/** text / story .kesRunInStyles, read-only: [[text, [characterStyle, ...]], ...] - each run of the text a nested, nested line
		or GREP style gives a character style, as a Text object, with the styles on it in the order they apply ([None] left out);
		[] when none does. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPRunInStyles_h__
