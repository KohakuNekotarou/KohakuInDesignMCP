//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - text.kesAki (2026-12-11): each character's aki as composed - the space InDesign set before
//  and after its body, with tracking, kerning and tsume taken off - as a percentage of its em along the line.
//
//      var aki = story.texts[0].kesAki;     // [[0, 0], [0, 50], [50, 0], ...]
//
//  WHY HERE AND NOT IN A SCRIPT: the DOM gives what was asked (leadingAki, trailingAki, the mojikumi set) and where each
//  character's caret stands, never which part of the step from one caret to the next is the glyph's body, which is
//  tracking or kerning and which is the aki the composer set. That is read here from the wax (IWaxGlyphs: the selection
//  width, where the glyph is drawn in it), the font (the advance, the ink, CID tsume data) and the attributes in force; the
//  arithmetic is rust/kid-aki's (kid_aki.h).
//
//  WHAT CANNOT BE TOLD APART IS SAID SO - NothingEnum.NOTHING for that side (measured 2026-12-10 and 11):
//  a character laid out nowhere (overset, hidden); one that is not
//  exactly one glyph of its own (a ligature, a tab, a return, InDesign's marks); proportional metrics; Metrics kerning on a
//  side a non-Roman character takes part in (InDesign moves them by amounts IPairKernDict, the font's kern lookups and the
//  DOM's kerningValue all answer 0 for); ruby's base, warichu, tatechuyoko, a drop cap; a Roman character in vertical text;
//  tsume on a glyph with no ink; a full-width body on a glyph whose advance is not an em.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPAki_h__
#define __KIDMCPAki_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPAki
{
	/** text.kesAki (read-only): for each character of the text a script object stands for - a story's own text, a paragraph,
		a line, a cell's text, any run of characters - [before, after] as percentages of its em along the line, rounded to
		two places; NothingEnum.NOTHING for a side that cannot be told apart. The story is composed first where an edit left
		it; the document is not marked changed. */
	ErrorCode Read(const ScriptID& propID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPAki_h__

// End, KIDMCPAki.h.
