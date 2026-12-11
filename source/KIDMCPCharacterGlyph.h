//========================================================================================
//
//  KIDMCPCharacterGlyph.h - character.kesGlyphID and character.kesActualFont (2026-11-08): the glyph InDesign draws for a
//  character as composed - its GID - and the font it is drawn in, a composite font's component font for that character.
//
//  WHAT A SCRIPT HAS INSTEAD: the character's code (contents) and the font applied (appliedFont - a composite font names itself).
//   The glyph drawn - an alternate the Glyphs panel put there, an OpenType feature's substitute, a vertical form - has no
//   property: findGlyph can find a GID, but reading one means trying every GID of the font. Which of a composite font's fonts
//   draws a character, a script works out from the composite font's own entries and character sets.
//  WHAT C++ HAS: the composed lines (the wax) - each run's glyphs (IWaxGlyphs::MapCharsToGlyphs, GetGlyphAt) and the font it is
//   drawn in (IWaxRenderData::QueryFont): KIDMCPMissingGlyphs' walk (the frame list's strand, recomposed where damaged).
//  A character no composed line holds - overset, in hidden conditional text - has no glyph drawn: NothingEnum.NOTHING.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPCharacterGlyph_h__
#define __KIDMCPCharacterGlyph_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPCharacterGlyph
{
	/** character.kesGlyphID, read-only: the GID of the glyph drawn for the character - the number the Glyphs panel shows (GID, or
		CID for a CID font), findGlyph's glyphID and kesInsertGlyph take. Two characters drawn as one ligature give its GID both. */
	ErrorCode GetGlyphID(IScriptRequestData* data, IScript* script, std::string& why);

	/** character.kesActualFont, read-only: the font the character is drawn in as Font.name gives one - "family<tab>style" - which
		app.fonts.itemByName takes; for a composite font, the font of its that draws this character. */
	ErrorCode GetActualFont(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPCharacterGlyph_h__
