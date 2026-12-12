//========================================================================================
//
//  KIDMCPMissingGlyphs.h - story.kesMissingGlyphs, document.kesMissingGlyphs and text.kesMissingGlyphs (2026-11-04 -
//  UserVoice 33285634 "Expose missing glyphs to scripting" - "myStory.missingGlyphs returns an array of glyphs missing in a story").
//  The characters whose glyph the font lacks - the ones InDesign draws as a pink box - as Character objects.
//
//  WHAT A SCRIPT HAS INSTEAD, and why neither is enough (the request's own words): a findGlyph
//   of glyph ID 0 font by font, which misses overset text; createOutlines of one character at a time. The C++ way InDesign itself
//   takes - the pink highlight (IGlobalTextAdornment::GetCouldDraw, kTAPriMissingGlyphs) and the Missing Glyph preflight rule
//   (IPreflightWaxInfo) both look at the wax runs - is the composed glyphs against the run's font's notdef.
//
//  MEASURED FIRST (a probe, 2026-11-04, InDesign 21.0.2): Minion Pro with three kanji (one with VS17) and an
//   emoji in a frame that overflows - the composed lines' runs held glyph 0 (the font's notdef) for each of them, the variation
//   selector included; OVERSET TEXT HAS WAX LINES WITH NO RUNS (their parcel key invalid - IWaxLine.h: overset ==
//   !ParcelKey.IsValid() - and run count 0), so it was read by the character map (IPMFont::GetGlyphID == GetNotDefinedGlyph), which
//   gave the composed text's characters too; missing glyph protection's skip list (ITextUtils::SkipTextCharForFontLocking) left out
//   the tab, the return, the em space, the zero width space, U+FEFF and the variation selector - InDesign draws those itself.
//   Kozuka Mincho: the emoji missing, Omega and U+2603 there. INDESIGN'S OWN MISSING GLYPH PREFLIGHT CHECK LISTS THE COMPOSED ONES ONLY -
//   the same five, the variation selector included, and none of the overset three (measured the same day): overset text is what
//   only this answer has.
//  TEXT NO LINE HOLDS IS READ AS DRAWN (2026-12-11, a probe): the character map
//   is not what InDesign draws - Symbol's ASCII (the platform encoding) and BIZ UDPGothic's micro sign, notdef in the map, are
//   drawn in a frame (Symbol's 193 overset letters of 200 were all answered missing) - so it is given the glyphs the composer makes
//   for it (ITextUtils::GetGlyphsForOverrides, no overrides), which were the wax's glyph for glyph in three fonts.
//  A DAMAGED LINE IS READ AS DRAWN TOO (2026-12-11): the overset text past its first lines can stand as one damaged line, its
//   runs an older composition's. AND GetGlyphsForOverrides MAKES NOTHING FOR A RANGE
//   THAT STARTS INSIDE A DAMAGED LINE (2026-12-12, a probe): after an edit, a
//   range read in the overset answered nothing while the story's read found them all - so it is started at the last line before
//   that is not damaged (GlyphStart). The suite "missingglyphs", overset-range and overset-range-paragraphs.
//  THE COMPOSER IS GIVEN THE BODY'S TEXT ONLY (2026-12-12, a probe): the
//   body, each table cell, each footnote, each note and each stretch of deleted or hidden conditional text is a story thread, and
//   GetGlyphsForOverrides of text in a footnote that stands in no frame (its anchor overset) took InDesign down in the paragraph
//   composer, four times - a range that ran into it from the body and a range inside it alike. The body's own text is safe
//   with an anchor inside the overset (a footnote's, a table's, a note's, a deletion's, hidden conditional text's, an inline
//   frame's, an endnote's - a glyph made for every character). So in the other threads text no line holds is read by its
//   font's character map - which can name a character InDesign would draw. The suite's overset-footnote, overset-table,
//   unlaid-threads and overset-body-anchors.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPMissingGlyphs_h__
#define __KIDMCPMissingGlyphs_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPMissingGlyphs
{
	/** kesMissingGlyphs on a story, a document (every story a person can reach - IStoryList's user-accessible ones) or a text
		object (its range): an array of Character, every frame's counted. Read-only. A story in no frame is passed over in a
		document and refused when asked for alone (KIDMCPWordCount::IsInAFrame - GetGlyphsForOverrides took InDesign down on the
		XML backing store, 2026-12-12). @return kFailure with why when the object is none of those. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, std::string& why);

	/** kesFindMissingGlyphs([layers][, pasteboard][, nonprinting]) on the same objects: the scope of Preflight Options' Include -
		layers "visiblePrintable" (the default, as the preflight's), "visible" or "all"; pasteboard and nonprinting false by
		default. @return kInvalidParameterError with why for a layers word it does not know. */
	ErrorCode Call(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPMissingGlyphs_h__
