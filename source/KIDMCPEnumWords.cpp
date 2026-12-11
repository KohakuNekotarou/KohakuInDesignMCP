//========================================================================================
//
//  KIDMCPEnumWords.cpp - see KIDMCPEnumWords.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "GUID.h"					// DECLARE_GUID - KIDMCPScriptingDefs.h declares its objects' CLSIDs with it
#include "ScriptData.h"
#include "ScriptingDefs.h"			// en_MiterEndJoin ... en_UIGray - InDesign's own members

#include "KIDMCPScriptingDefs.h"	// en_KIDMCP... - this plug-in's members
#include "KIDMCPEnumWords.h"

namespace
{
using KIDMCPEnumWords::Word;

// InDesign's own, with the words the methods took before (2026-11-16: the codes as measured - see the header).
const Word kEndJoinWords[] = {
	{ en_MiterEndJoin, "miter" },
	{ en_RoundEndJoin, "round" },
	{ en_BevelEndJoin, "bevel" },
};
const Word kLocationWords[] = {
	{ en_Before, "before" },
	{ en_After, "after" },
};
const Word kExportLayersWords[] = {
	{ en_ExportAllLayers, "all" },
	{ en_ExportVisibleLayers, "visible" },
	{ en_ExportVisiblePrintableLayers, "visiblePrintable" },
};
const Word kColorSpaceWords[] = {
	{ en_RGBcolor, "rgb" },
	{ en_CMYKcolor, "cmyk" },
	{ en_UIGray, "gray" },
};

// This plug-in's, in the order of their Enum blocks in KIDMCP.fr.
const Word kShapeNameWords[] = {
	{ en_KIDMCPShapeCircle, "circle" },
	{ en_KIDMCPShapePolygon, "polygon" },
	{ en_KIDMCPShapeStar, "star" },
	{ en_KIDMCPShapeRose, "rose" },
	{ en_KIDMCPShapeSpirograph, "spirograph" },
	{ en_KIDMCPShapeEpitrochoid, "epitrochoid" },
	{ en_KIDMCPShapeLissajous, "lissajous" },
	{ en_KIDMCPShapeSuperformula, "superformula" },
	{ en_KIDMCPShapeSuperellipse, "superellipse" },
	{ en_KIDMCPShapeHeart, "heart" },
	{ en_KIDMCPShapeButterfly, "butterfly" },
	{ en_KIDMCPShapeSpiral, "spiral" },
	{ en_KIDMCPShapeLogSpiral, "logspiral" },
	{ en_KIDMCPShapeHelix, "helix" },
	{ en_KIDMCPShapeGoldenSpiral, "goldenspiral" },
	{ en_KIDMCPShapeGoldenRectangle, "goldenrectangle" },
	{ en_KIDMCPShapeSunflower, "sunflower" },
	{ en_KIDMCPShapeHarmonograph, "harmonograph" },
	{ en_KIDMCPShapeMaurer, "maurer" },
	{ en_KIDMCPShapeCycloid, "cycloid" },
	{ en_KIDMCPShapeWave, "wave" },
	{ en_KIDMCPShapeZigzag, "zigzag" },
	{ en_KIDMCPShapeGear, "gear" },
	{ en_KIDMCPShapeFlower, "flower" },
	{ en_KIDMCPShapeHypocycloid, "hypocycloid" },
	{ en_KIDMCPShapeEpicycloid, "epicycloid" },
	{ en_KIDMCPShapeLemniscate, "lemniscate" },
	{ en_KIDMCPShapeKnot, "knot" },
	{ en_KIDMCPShapeTeardrop, "teardrop" },
	{ en_KIDMCPShapeBlob, "blob" },
	{ en_KIDMCPShapeRings, "rings" },
	{ en_KIDMCPShapeGuilloche, "guilloche" },
	{ en_KIDMCPShapeKoch, "koch" },
	{ en_KIDMCPShapeSnowflake, "snowflake" },
	{ en_KIDMCPShapeDragon, "dragon" },
	{ en_KIDMCPShapeHilbert, "hilbert" },
	{ en_KIDMCPShapeSierpinski, "sierpinski" },
	{ en_KIDMCPShapeGosper, "gosper" },
	{ en_KIDMCPShapeTree, "tree" },
	{ en_KIDMCPShapeFern, "fern" },
	{ en_KIDMCPShapeCassini, "cassini" },
	{ en_KIDMCPShapeMetaballs, "metaballs" },
	{ en_KIDMCPShapeContours, "contours" },
};
const Word kMarkStyleWords[] = {
	{ en_KIDMCPMarkStyleWash, "wash" },
	{ en_KIDMCPMarkStyleWavy, "wavy" },
	{ en_KIDMCPMarkStyleStrike, "strike" },
	{ en_KIDMCPMarkStyleCaret, "caret" },
	{ en_KIDMCPMarkStyleBox, "box" },
	{ en_KIDMCPMarkStyleCircle, "circle" },
};
const Word kItemPartWords[] = {
	{ en_KIDMCPItemPartAny, "any" },
	{ en_KIDMCPItemPartFill, "fill" },
	{ en_KIDMCPItemPartStroke, "stroke" },
};
const Word kTightnessWords[] = {				// KIDMCPLineViolations.cpp's words
	{ en_KIDMCPTightnessVeryLoose, "veryLoose" },
	{ en_KIDMCPTightnessLoose, "loose" },
	{ en_KIDMCPTightnessNormal, "normal" },
	{ en_KIDMCPTightnessTight, "tight" },
	{ en_KIDMCPTightnessVeryTight, "veryTight" },
	{ en_KIDMCPTightnessUnknown, "unknown" },
};
const Word kKinsokuWords[] = {				// KIDMCPLineViolations.cpp's words
	{ en_KIDMCPKinsokuNone, "none" },
	{ en_KIDMCPKinsokuPushedIn, "pushedIn" },
	{ en_KIDMCPKinsokuPushedOut, "pushedOut" },
	{ en_KIDMCPKinsokuHanging, "hanging" },
	{ en_KIDMCPKinsokuUnknown, "unknown" },
};
const Word kDestinationStateWords[] = {		// KIDMCPXRefState.cpp's words
	{ en_KIDMCPDestinationStateOk, "ok" },
	{ en_KIDMCPDestinationStateMissing, "missing" },
	{ en_KIDMCPDestinationStateHiddenLayer, "hiddenLayer" },
	{ en_KIDMCPDestinationStateHiddenCondition, "hiddenCondition" },
	{ en_KIDMCPDestinationStateHiddenItem, "hiddenItem" },
	{ en_KIDMCPDestinationStateMasterPage, "masterPage" },
	{ en_KIDMCPDestinationStatePasteboard, "pasteboard" },
	{ en_KIDMCPDestinationStateOverset, "overset" },
	{ en_KIDMCPDestinationStateDeleted, "deleted" },
	{ en_KIDMCPDestinationStateNote, "note" },
	{ en_KIDMCPDestinationStateOtherLocation, "otherLocation" },
	{ en_KIDMCPDestinationStateUnknown, "unknown" },
};
const Word kPlugInStateWords[] = {			// KIDMCPPlugIns.cpp's words
	{ en_KIDMCPPlugInStateLoaded, "loaded" },
	{ en_KIDMCPPlugInStateNotForThisProduct, "not for this product" },
	{ en_KIDMCPPlugInStateNotForThisFeatureSet, "not for this feature set" },
	{ en_KIDMCPPlugInStateFailed, "failed" },
	{ en_KIDMCPPlugInStateNotLoaded, "not loaded" },
};
const Word kPlugInImportanceWords[] = {
	{ en_KIDMCPPlugInImportanceCritical, "critical" },
	{ en_KIDMCPPlugInImportanceDefault, "default" },
	{ en_KIDMCPPlugInImportanceIgnore, "ignore" },
};
const Word kSpellingErrorKindWords[] = {		// KIDMCPSpelling.cpp's words
	{ en_KIDMCPSpellingErrorKindMisspelled, "misspelled" },
	{ en_KIDMCPSpellingErrorKindRepeated, "repeated" },
	{ en_KIDMCPSpellingErrorKindUncapitalized, "uncapitalized" },
	{ en_KIDMCPSpellingErrorKindUncapitalizedSentence, "uncapitalized sentence" },
	{ en_KIDMCPSpellingErrorKindUnchecked, "unchecked" },
};
const Word kEpubPageBreakSourceWords[] = {	// KIDMCPEpubPrefs.cpp's words
	{ en_KIDMCPEpubPageBreakSourceNone, "none" },
	{ en_KIDMCPEpubPageBreakSourceIsbn, "isbn" },
	{ en_KIDMCPEpubPageBreakSourceOther, "other" },
};
const Word kPlugInKindWords[] = {			// KIDMCPPlugInManager.cpp's words (2026-11-25)
	{ en_KIDMCPPlugInKindRequired, "required" },
	{ en_KIDMCPPlugInKindAdobe, "adobe" },
	{ en_KIDMCPPlugInKindOther, "other" },
	{ en_KIDMCPPlugInKindThis, "this" },
};

ScriptData Text(const std::string& utf8)
{
	PMString text;
	text.SetUTF8String(utf8);
	text.SetTranslatable(kFalse);
	ScriptData value;
	value.SetPMString(text);
	return value;
}

}	// anonymous namespace

// Constant tables, each its words and their count: set before any code runs, in any order of the files.
#define KIDMCP_ENUM_TABLE(words) { words, sizeof(words) / sizeof(words[0]) }
const KIDMCPEnumWords::Table KIDMCPEnumWords::kEndJoin = KIDMCP_ENUM_TABLE(kEndJoinWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kLocation = KIDMCP_ENUM_TABLE(kLocationWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kExportLayers = KIDMCP_ENUM_TABLE(kExportLayersWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kColorSpace = KIDMCP_ENUM_TABLE(kColorSpaceWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kShapeName = KIDMCP_ENUM_TABLE(kShapeNameWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kMarkStyle = KIDMCP_ENUM_TABLE(kMarkStyleWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kItemPart = KIDMCP_ENUM_TABLE(kItemPartWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kTightness = KIDMCP_ENUM_TABLE(kTightnessWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kKinsoku = KIDMCP_ENUM_TABLE(kKinsokuWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kDestinationState = KIDMCP_ENUM_TABLE(kDestinationStateWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kPlugInState = KIDMCP_ENUM_TABLE(kPlugInStateWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kPlugInImportance = KIDMCP_ENUM_TABLE(kPlugInImportanceWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kSpellingErrorKind = KIDMCP_ENUM_TABLE(kSpellingErrorKindWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kEpubPageBreakSource = KIDMCP_ENUM_TABLE(kEpubPageBreakSourceWords);
const KIDMCPEnumWords::Table KIDMCPEnumWords::kPlugInKind = KIDMCP_ENUM_TABLE(kPlugInKindWords);
#undef KIDMCP_ENUM_TABLE

const char* const KIDMCPEnumWords::kNotAMember = "another enumeration's member";


/* AsWord
*/
void KIDMCPEnumWords::AsWord(ScriptData& value, const Table& table)
{
	if (value.GetType() != ScriptData::s_enumeration)
		return;
	ScriptID member;
	if (value.GetEnumeration(&member) != kSuccess)
		return;
	std::string word = KIDMCPEnumWords::kNotAMember;
	for (size_t i = 0; i < table.fCount; ++i)
		if (table.fWords[i].fID == member.Get())
		{
			word = table.fWords[i].fWord;
			break;
		}
	value = Text(word);
}


/* EnumOf
*/
ScriptData KIDMCPEnumWords::EnumOf(const Table& table, const std::string& word)
{
	for (size_t i = 0; i < table.fCount; ++i)
		if (word == table.fWords[i].fWord)
			return ScriptData(ScriptID(table.fWords[i].fID));
	return Text(word);
}

// End, KIDMCPEnumWords.cpp.
