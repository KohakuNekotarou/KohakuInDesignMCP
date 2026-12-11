//========================================================================================
//
//  KIDMCPEnumWords.h - the enumerations of this plug-in's DOM additions (2026-11-16): each member with the word its method
//  or property worked with before. InDesign's own enumeration where one fits (EndJoin, LocationOptions, ExportLayerOptions,
//  the export colour spaces); this plug-in's where none does (en_KIDMCP... in KIDMCPScriptingDefs.h, the Enum blocks at the
//  end of KIDMCP.fr's first resource).
//
//  A METHOD TAKES THE MEMBER OR ITS OLD WORD: AsWord turns a member into its word, so the code after it reads the word as it
//   always did - and refuses, in its own words, what it always refused. A member the table has no word for becomes kNotAMember,
//   a word no method takes, so that code refuses it too (LocationOptions.AT_END to kesMove, EPSColorSpace.UNCHANGED_COLOR_SPACE
//   to kesExportTIFF). Not "": kmcpMark reads "" as its default style, and would have drawn one without a word.
//  A PROPERTY GIVES THE MEMBER: EnumOf turns the word the code worked out into the member - or keeps the word, a string, when
//   the table has none (nothing is lost; the suite "enumerations" fails on it).
//  MEASURED (InDesign 21.0.2, 2026-11-16): the colour spaces of
//   the EPS, PNG and JPEG exports share their codes - RGB 'cRGB' (en_RGBcolor), CMYK 'CMYK' (en_CMYKcolor), GRAY 'iGry'
//   (en_UIGray) - so one table answers for each of them; and the other members are ScriptingDefs.h's.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPEnumWords_h__
#define __KIDMCPEnumWords_h__

#include "IPMUnknown.h"

#include <cstddef>
#include <string>

class ScriptData;

namespace KIDMCPEnumWords
{
	struct Word
	{
		uint32		fID;		// the member's four characters
		const char*	fWord;		// the word the code works with
	};
	struct Table
	{
		const Word*	fWords;
		size_t		fCount;
	};

	// InDesign's own.
	extern const Table kEndJoin;				// EndJoin - kesOffsetPath's joins: miter, round, bevel
	extern const Table kLocation;				// LocationOptions - kesMove's and kesDuplicate's position: before, after
	extern const Table kExportLayers;			// ExportLayerOptions - kesFindMissingGlyphs' layers: all, visible, visiblePrintable
	extern const Table kColorSpace;				// EPSColorSpace / PNGColorSpaceEnum (JpegColorSpaceEnum alike) - kesExportTIFF's: rgb, cmyk, gray
	// This plug-in's.
	extern const Table kShapeName;				// KesShapeName - kesShape's name
	extern const Table kMarkStyle;				// KmcpMarkStyle - kmcpMark's and kmcpPrintMark's style
	extern const Table kItemPart;				// KesItemPart - kesContains' part
	extern const Table kTightness;				// KesTightness - line.kesTightness
	extern const Table kKinsoku;				// KesKinsoku - line.kesKinsoku (2026-12-10)
	extern const Table kDestinationState;		// KesDestinationState - crossReferenceSource.kesDestinationState
	extern const Table kPlugInState;			// KesPlugInState - app.kesPlugIns' state
	extern const Table kPlugInImportance;		// KesPlugInImportance - document.kesPlugInsWithData's importance
	extern const Table kSpellingErrorKind;		// KesSpellingErrorKind - kesSpellingErrors' kind
	extern const Table kEpubPageBreakSource;	// KesEpubPageBreakSource - document.kesEpubPageBreakSource
	extern const Table kPlugInKind;				// KesPlugInKind - app.kesPlugInList's kind (2026-11-25)

	/** The word a member of another enumeration becomes in AsWord: "another enumeration's member" - no method takes it. */
	extern const char* const kNotAMember;

	/** `value` as its word when it holds a member: one of `table`'s becomes its word, a string; any other becomes kNotAMember. A
		value that holds no member is left as it is. */
	void AsWord(ScriptData& value, const Table& table);

	/** The member of `table` whose word is `word`, compared as given; `word` itself, a string, when the table has none. */
	ScriptData EnumOf(const Table& table, const std::string& word);
}

#endif // __KIDMCPEnumWords_h__

// End, KIDMCPEnumWords.h.
