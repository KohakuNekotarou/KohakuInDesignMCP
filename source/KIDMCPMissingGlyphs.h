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
//   !ParcelKey.IsValid() - and run count 0), so it is read by the character map (IPMFont::GetGlyphID == GetNotDefinedGlyph), which
//   gave the composed text's characters too; missing glyph protection's skip list (ITextUtils::SkipTextCharForFontLocking) left out
//   the tab, the return, the em space, the zero width space, U+FEFF and the variation selector - InDesign draws those itself.
//   Kozuka Mincho: the emoji missing, Omega and U+2603 there. INDESIGN'S OWN MISSING GLYPH PREFLIGHT CHECK LISTS THE COMPOSED ONES ONLY -
//   the same five, the variation selector included, and none of the overset three (measured the same day): overset text is what
//   only this answer has.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPMissingGlyphs_h__
#define __KIDMCPMissingGlyphs_h__

#include "IPMUnknown.h"

#include <string>
#include <vector>

class IScript;
class IScriptRequestData;
class ITextModel;

namespace KIDMCPMissingGlyphs
{
	/** Which frames' characters count (2026-11-04 - hidden layers and the pasteboard as options: the
		preflight check's own three, Preflight Options' Include). Everything by default: kesMissingGlyphs. A character in no
		frame (overset, hidden conditional text, text deleted with Track Changes on) always counts - no frame to ask. */
	struct Scope
	{
		enum Layers { kAllLayers = 0, kVisibleLayers, kVisiblePrintableLayers };
		Layers layers;
		bool pasteboard;		// a frame on no page (the pasteboard) counts
		bool nonprinting;		// a frame marked Nonprinting (Attributes panel) counts
		Scope() : layers(kAllLayers), pasteboard(true), nonprinting(true) {}
	};

	/** The characters of [from, to) of a story whose glyph is missing, as text indices in order: in a line composed in a frame each
		run's glyphs against its font's notdef - what InDesign draws; in overset text and text no line holds, by the font the
		compose scanner gives it (its character map), leaving out what missing glyph protection leaves out and the C0 controls
		InDesign uses as markers. A damaged frame list is recomposed first (the wax is the composer's last answer). Then the
		scope: the frame a character is composed in, by its layer, its page and its Nonprinting. Main thread. */
	void Find(ITextModel* model, int32 from, int32 to, std::vector<int32>& out, const Scope& scope = Scope());

	/** kesMissingGlyphs on a story, a document (every story a person can reach - IStoryList's user-accessible ones) or a text
		object (its range): an array of Character. Read-only. @return kFailure with why when the object is none of those. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, std::string& why);

	/** kesFindMissingGlyphs([layers][, pasteboard][, nonprinting]) on the same objects: the scope of Preflight Options' Include -
		layers "visiblePrintable" (the default, as the preflight's), "visible" or "all"; pasteboard and nonprinting false by
		default. @return kInvalidParameterError with why for a layers word it does not know. */
	ErrorCode Call(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPMissingGlyphs_h__
