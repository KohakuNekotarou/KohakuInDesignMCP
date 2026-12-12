//========================================================================================
//
//  KIDMCPMissingGlyphs.cpp - the characters whose glyph is missing: see KIDMCPMissingGlyphs.h for what is read and what was measured.
//  The wax walk: the strand of kFrameListBoss, a damaged frame list recomposed first, GetFirstWaxLine and the runs' TextOrigin.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "AttributeBossList.h"			// none - GetGlyphsForOverrides with no overrides
#include "IComposeScanner.h"
#include "IDocumentLayer.h"			// a layer visible / printable - the scope
#include "IGraphicAttributeUtils.h"	// GetNonPrint - a frame marked Nonprinting
#include "IGraphicStyleDescriptor.h"
#include "IHierarchy.h"
#include "IParcelList.h"				// GetParcelFrameUID - the frame a character is composed in
#include "ISpreadLayer.h"			// QueryDocLayer
#include "ITextParcelList.h"
#include "LayerID.h"				// kSpreadLayerBoss
#include "IDocument.h"
#include "IDrawingStyle.h"
#include "IFrameList.h"
#include "IFrameListComposer.h"
#include "IPMFont.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IStoryList.h"
#include "ITextModel.h"
#include "ITextScriptUtils.h"
#include "ITextUtils.h"
#include "IWaxGlyphs.h"
#include "IWaxIterator.h"
#include "IWaxLine.h"
#include "IWaxRenderData.h"
#include "IWaxRun.h"
#include "IWaxStrand.h"
#include "K2SmartPtr.h"				// K2::scoped_ptr - the wax iterator is the caller's to delete
#include "RangeData.h"
#include "ScriptData.h"
#include "ScriptingDefs.h"			// c_Character
#include "TextIterator.h"
#include "Utils.h"

#include "KIDMCPEnumWords.h"			// AsWord - ExportLayerOptions' members as the layers' words
#include "KIDMCPMissingGlyphs.h"
#include "KIDMCPScriptText.h"		// StoryAndRange - the story and the range a script object stands for
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPTouchedPages.h"		// PageOfItem - on a page or the pasteboard
#include "KIDMCPWordCount.h"			// IsInAFrame - a story with no frame list is passed over (Find) and refused (Answer)

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace
{
/* A text range [first, second). */
typedef std::pair<int32, int32> Span;

/* The glyphs made for a character, by its text index. */
typedef std::multimap<int32, Text::GlyphID> GlyphsAt;

/* Which frames' characters count - the preflight check's own three (Preflight Options' Include). Everything by default:
   kesMissingGlyphs. A character in no frame (overset, a note's, hidden conditional text, text deleted with Track Changes on)
   always counts - no frame to ask. */
struct Scope
{
	enum Layers { kAllLayers, kVisibleLayers, kVisiblePrintableLayers };
	Layers layers = kAllLayers;
	bool pasteboard = true;		// a frame on no page (the pasteboard) counts
	bool nonprinting = true;	// a frame marked Nonprinting (Attributes panel) counts
};

/* The wax: every glyph that is its run's font's notdef, by the text index of its character; and the text the walked lines hold. */
void ReadWax(ITextModel* model, int32 from, int32 to, std::set<int32>& missing, std::vector<Span>& lines)
{
	InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
	if (strand == nil)
		return;		// never composed: no line holds any of it
	// THE WAX IS THE COMPOSER'S LAST ANSWER, NOT THE TEXT NOW: an edit since it composed leaves glyphs of text that is no longer
	//  there.
	InterfacePtr<IFrameList> frames(strand, UseDefaultIID());
	if (frames != nil && frames->GetFirstDamagedFrameIndex() != -1)
	{
		InterfacePtr<IFrameListComposer> composer(frames, UseDefaultIID());
		if (composer != nil)
			composer->RecomposeThruLastFrame();
	}
	K2::scoped_ptr<IWaxIterator> iter(strand->NewWaxIterator());
	if (iter == nil)
		return;
	int32 offset = 0;
	for (IWaxLine* line = iter->GetFirstWaxLine(from, &offset); line != nil; line = iter->GetNextWaxLine())
	{
		const int32 lineFrom = line->TextOrigin();
		if (lineFrom >= to)
			break;
		// AN OVERSET LINE HOLDS NO GLYPHS (measured 2026-11-04, a probe: its parcel key invalid - IWaxLine.h: overset ==
		//  !ParcelKey.IsValid() - and its run count 0): its text is read as text no line holds (ReadUnheld). (Taking it for held
		//  lost an overset kanji: the first build of this answered 7 where 8 were missing.)
		// NOR IS A DAMAGED ONE (2026-12-11): the overset text past its first lines can stand as one damaged line to the story's end, its
		//  parcel key valid at times and its runs an older composition's - glyphs of text that
		//  may no longer be there. The damaged frames were recomposed above; a damaged line left is one recomposing does not mend, so its
		//  text is read as drawn as an overset line's is. KIDMCPCaret and KIDMCPAki skip it the same way.
		if (!line->GetParcelKey().IsValid() || line->IsDamaged() || line->GetRunCount() == 0)
			continue;
		lines.push_back(Span(lineFrom, lineFrom + line->GetTextSpan()));
		for (int32 r = 0; r < line->GetRunCount(); ++r)
		{
			InterfacePtr<IWaxRun> run(line->QueryRun(r));
			InterfacePtr<IWaxGlyphs> glyphs(run, UseDefaultIID());
			InterfacePtr<IWaxRenderData> render(run, UseDefaultIID());
			InterfacePtr<IPMFont> font(render != nil ? render->QueryFont() : nil);
			if (glyphs == nil || font == nil)
				continue;
			const Text::GlyphID notdef = font->GetNotDefinedGlyph();
			const int32 runFrom = line->TextOrigin(run);
			for (int32 g = 0; g < glyphs->GetGlyphCount(); ++g)
			{
				if (glyphs->GetGlyphAt(g) != notdef)
					continue;
				int32 charOffset = 0, charCount = 0;
				glyphs->MapGlyphsToChars(g, 1, &charOffset, &charCount);
				const int32 at = runFrom + charOffset;
				if (from <= at && at < to)
					missing.insert(at);
			}
		}
	}
}

/* Text no walked line holds, in [from, to): what is left of it after the lines. */
std::vector<Span> Unheld(int32 from, int32 to, std::vector<Span> lines)
{
	std::sort(lines.begin(), lines.end());
	std::vector<Span> out;
	int32 at = from;
	for (size_t i = 0; i < lines.size() && at < to; ++i)
	{
		if (lines[i].second <= at)
			continue;
		if (lines[i].first > at)
			out.push_back(Span(at, std::min(lines[i].first, to)));
		at = std::max(at, lines[i].second);
	}
	if (at < to)
		out.push_back(Span(at, to));
	return out;
}

/* Where GetGlyphsForOverrides is started for the body's text from `from` (2026-12-12): it makes no glyph at all for a range that
   starts inside a damaged wax line, and an edit leaves the overset text past its first lines as one damaged line to the story's
   end - a range read there answered nothing while the story's read found every one.
   Measured (a probe): from inside that line, a paragraph's start in it
   included, nothing; from inside the line before it or at its start, every glyph to the end, across paragraphs. So from the
   start of the last line at or before `from` that is not damaged - `from` itself when its own line is not. */
int32 GlyphStart(ITextModel* model, int32 from)
{
	InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
	if (strand == nil)
		return from;
	K2::scoped_ptr<IWaxIterator> iter(strand->NewWaxIterator());
	if (iter == nil)
		return from;
	IWaxLine* line = iter->GetFirstWaxLine(from);
	if (line == nil || !line->IsDamaged())
		return from;
	while (line != nil && line->IsDamaged())
		line = iter->GetPreviousWaxLine();
	return line != nil ? std::min<int32>(line->TextOrigin(), from) : 0;
}

/* Whether a glyph made for the character at `at` is `notdef`. A character no glyph is made for (inside a ligature) has none. */
bool MadeNotdef(const GlyphsAt& glyphsAt, int32 at, Text::GlyphID notdef)
{
	const std::pair<GlyphsAt::const_iterator, GlyphsAt::const_iterator> glyphs = glyphsAt.equal_range(at);
	for (GlyphsAt::const_iterator g = glyphs.first; g != glyphs.second; ++g)
		if (g->second == notdef)
			return true;
	return false;
}

/* The characters of [span.first, span.second) that are missing, by drawing style run against the notdef of the run's font: a
   glyph made for the character (`glyphsAt`) - or, with no glyphs given (nil), the character's own glyph in the font's character
   map. Left out, as InDesign draws them itself: what missing glyph protection skips (ITextUtils::SkipTextCharForFontLocking: the
   tab, the return, the em space, the zero width space, U+FEFF, a variation selector - measured) and the C0 controls InDesign
   uses as markers (a table's, a footnote's, a page number's, a special glyph's place holder). */
void Judge(ITextModel* model, const Span& span, const GlyphsAt* glyphsAt, std::set<int32>& missing)
{
	InterfacePtr<IComposeScanner> scanner(model, UseDefaultIID());
	Utils<ITextUtils> textUtils;
	if (scanner == nil || !textUtils)
		return;
	int32 at = span.first;
	while (at < span.second)
	{
		IDrawingStyle* style = nil;
		int32 count = 0;
		scanner->QueryDataAt(at, &style, &count);
		InterfacePtr<IDrawingStyle> owned(style);		// QueryDataAt hands it AddRef'd (SnpInsertGlyph.cpp)
		if (count <= 0)
			count = 1;
		const int32 runEnd = std::min<int32>(at + count, span.second);
		InterfacePtr<IPMFont> font(owned != nil ? owned->QueryFont() : nil);
		if (font != nil)
		{
			const Text::GlyphID notdef = font->GetNotDefinedGlyph();
			TextIterator character(model, at);
			for (int32 k = at; k < runEnd; ++k, ++character)
			{
				const UTF32TextChar c = *character;
				if (c.GetValue() < 0x20 || textUtils->SkipTextCharForFontLocking(c))
					continue;
				if (glyphsAt != nil ? MadeNotdef(*glyphsAt, k, notdef) : font->GetGlyphID(c) == notdef)
					missing.insert(k);
			}
		}
		at += count;
	}
}

/* The body's text no line holds, as InDesign would draw it (2026-12-11): the glyphs the composer makes for it - ITextUtils::
   GetGlyphsForOverrides with no overrides, once for the whole of it from where it makes glyphs (GlyphStart) - by the text index
   each glyph is made for. Not the font's character map, which is not what InDesign draws: Symbol's ASCII (drawn through the
   platform encoding) and the micro sign in a font without one (drawn all the same) are notdef in the map and drawn in a frame
   (measured, a probe: the glyphs made were the wax's, glyph for glyph, in three
   fonts). The map only when the composer makes no glyph at all - a range it does not start (GlyphStart): an empty answer would
   say none of it is missing. A character it makes no glyph for among others (inside a ligature) is not missing. */
void ReadAsDrawn(ITextModel* model, const Span& span, std::set<int32>& missing)
{
	Utils<ITextUtils> textUtils;
	if (!textUtils)
		return;
	AttributeBossList none;
	std::vector<std::pair<Text::GlyphID, TextIndex> > made;
	textUtils->GetGlyphsForOverrides(model, RangeData(GlyphStart(model, span.first), span.second), &none, &made, kFalse);
	if (made.empty())
	{
		Judge(model, span, nil, missing);
		return;
	}
	GlyphsAt glyphsAt;
	for (size_t g = 0; g < made.size(); ++g)
		if (span.first <= made[g].second && made[g].second < span.second)
			glyphsAt.insert(std::make_pair(static_cast<int32>(made[g].second), made[g].first));
	Judge(model, span, &glyphsAt, missing);
}

/* Text no line holds. THE COMPOSER IS GIVEN THE BODY'S TEXT ONLY (2026-12-12, a probe):
   GetGlyphsForOverrides of text in a footnote that stands in no frame - its anchor
   overset - took InDesign down in the paragraph composer, four times: a range that ran into it from the body, by one character,
   and a range inside it alike. (With the footnote's wax line damaged, a range inside it only made nothing; the line stood
   undamaged in the suite's document, and there InDesign went down.) The body's own text is safe with an anchor inside the
   overset - a footnote's, a table's, a note's, a deletion's, hidden conditional text's, an inline frame's, an endnote's: a glyph
   made for every character, and for the story of an inline frame anchored there. So the body's (the primary story thread's) is
   read as drawn, its final return not handed on (a return is never missing, and the range then ends short of the next
   thread) - and the other story threads' - a table's cells, a footnote, a note, deleted text, hidden conditional text - by the
   font's character map: an empty answer would say none of it is missing, and the map's error is to name a character InDesign
   would draw (Symbol's ASCII). */
void ReadUnheld(ITextModel* model, const Span& span, std::set<int32>& missing)
{
	const int32 bodyEnd = model->GetPrimaryStoryThreadSpan();
	const Span body(span.first, std::min<int32>(span.second, bodyEnd - 1));
	if (body.first < body.second)
		ReadAsDrawn(model, body, missing);
	const Span others(std::max<int32>(span.first, bodyEnd), span.second);
	if (others.first < others.second)
		Judge(model, others, nil, missing);
}

/* Whether the frame the character at `at` is composed in counts in the scope (Preflight Options' Include): its spread layer visible
   (and printable), it on a page, it not marked Nonprinting. A character no frame holds - overset, hidden conditional text, text
   deleted with Track Changes on - always counts: there is no frame to ask. The frame is the frame column of the parcel that
   contains the text, walked up to its spread layer. */
bool Counts(ITextModel* model, int32 at, const Scope& scope)
{
	if (scope.layers == Scope::kAllLayers && scope.pasteboard && scope.nonprinting)
		return true;
	InterfacePtr<ITextParcelList> parcels(model->QueryTextParcelList(at));
	InterfacePtr<IParcelList> list(parcels, UseDefaultIID());
	if (parcels == nil || list == nil)
		return true;
	const ParcelKey key = parcels->GetParcelContaining(at);
	IDataBase* const db = ::GetDataBase(model);
	const UID column = key.IsValid() ? list->GetParcelFrameUID(key) : kInvalidUID;
	if (column == kInvalidUID || db == nil)
		return true;
	Utils<IGraphicAttributeUtils> attrs;
	UID frame = kInvalidUID;
	UID up = column;
	for (int depth = 0; depth < 32 && up != kInvalidUID; ++depth)
	{
		if (db->GetClass(up) == kSpreadLayerBoss)
		{
			InterfacePtr<ISpreadLayer> spreadLayer(db, up, UseDefaultIID());
			InterfacePtr<IDocumentLayer> layer(spreadLayer != nil ? spreadLayer->QueryDocLayer() : nil);
			if (layer != nil && scope.layers != Scope::kAllLayers && !layer->IsVisible())
				return false;
			if (layer != nil && scope.layers == Scope::kVisiblePrintableLayers && !layer->IsPrintable())
				return false;
			break;
		}
		// Nonprinting is a graphic attribute of a frame (kGraphicStyleNonPrintAttrBoss) - of the text frame, or a group it is in.
		InterfacePtr<IGraphicStyleDescriptor> style(db, up, IID_IGRAPHICSTYLE_DESCRIPTOR);
		if (style != nil)
		{
			if (frame == kInvalidUID)
				frame = up;
			bool16 nonprint = kFalse;
			if (!scope.nonprinting && attrs.Exists() && attrs->GetNonPrint(nonprint, style) == kSuccess && nonprint)
				return false;
		}
		InterfacePtr<IHierarchy> hier(db, up, UseDefaultIID());
		if (hier == nil)
			break;
		up = hier->GetParentUID();
	}
	// On no page: the pasteboard (KIDMCPTouchedPages::PageOfItem answers a page or nothing - never the spread).
	if (!scope.pasteboard && KIDMCPTouchedPages::PageOfItem(db, frame != kInvalidUID ? frame : column) == kInvalidUID)
		return false;
	return true;
}

/* The characters of [from, to) of a story whose glyph is missing, as text indices in order: in a line composed in a frame each
   run's glyphs against its font's notdef - what InDesign draws; in overset text, a damaged line's and text no line holds, the
   glyphs the composer makes for the body's against its run's font's notdef and the font's character map for the other story
   threads' (ReadUnheld). A damaged frame list is recomposed first (the wax is the composer's last answer). Then the scope: the frame a
   character is composed in, by its layer, its page and its Nonprinting. Main thread. */
void Find(ITextModel* model, int32 from, int32 to, std::vector<int32>& out, const Scope& scope)
{
	out.clear();
	// IN A FRAME ONLY (2026-12-12): GetGlyphsForOverrides on a story with no frame list - the XML backing store (document.xmlStories),
	//  a story placed in no frame - read 0x0 in TEXT.RPLN and took InDesign down, twice (a probe), as
	//  GetWordCountInfo did (KIDMCPWordCount::IsInAFrame). Such text is drawn nowhere; a story asked for alone is refused (Answer).
	if (model == nil || !KIDMCPWordCount::IsInAFrame(model))
		return;
	const int32 total = model->TotalLength();
	from = std::max<int32>(from, 0);
	to = std::min<int32>(to, total);
	if (from >= to)
		return;
	std::set<int32> missing;
	std::vector<Span> lines;
	ReadWax(model, from, to, missing, lines);
	const std::vector<Span> unheld = Unheld(from, to, lines);
	for (size_t i = 0; i < unheld.size(); ++i)
		ReadUnheld(model, unheld[i], missing);
	for (std::set<int32>::const_iterator at = missing.begin(); at != missing.end(); ++at)
		if (Counts(model, *at, scope))
			out.push_back(*at);
}

/* The missing characters of one story's [from, to), appended as Character objects. */
void AppendCharacters(IScriptRequestData* data, ITextModel* model, int32 from, int32 to, ScriptListData& list,
					  const Scope& scope)
{
	std::vector<int32> found;
	Find(model, from, to, found, scope);
	Utils<ITextScriptUtils> textScripts;
	if (!textScripts)
		return;
	for (size_t i = 0; i < found.size(); ++i)
	{
		InterfacePtr<IScript> character(textScripts->QueryTextObject(data->GetRequestContext(), model, RangeData(found[i], found[i] + 1),
																	 ScriptID(c_Character)));
		if (character != nil)
			list.push_back(ScriptData(character));
	}
}

/* The answer of the property and the method alike: on a document every story a person can reach (document.stories - IStoryList's
   other text models are InDesign's own: one held only U+FEFF markers, measured), else the story or the text's range. */
ErrorCode Answer(IScriptRequestData* data, IScript* script, const Scope& scope, const ScriptID& answerID, std::string& why)
{
	ScriptListData list;
	InterfacePtr<IDocument> doc(script, UseDefaultIID());
	if (doc != nil)
	{
		InterfacePtr<IStoryList> stories(doc, UseDefaultIID());
		for (int32 i = 0; stories != nil && i < stories->GetUserAccessibleStoryCount(); ++i)
		{
			InterfacePtr<ITextModel> model(stories->GetNthUserAccessibleStoryUID(i), UseDefaultIID());
			if (model != nil)
				AppendCharacters(data, model, 0, model->TotalLength(), list, scope);
		}
	}
	else
	{
		InterfacePtr<ITextModel> model;
		int32 from = 0, to = 0;
		if (!KIDMCPScriptText::StoryAndRange(script, model, from, to))
		{
			why = "kesMissingGlyphs is read of a story, a document or text (a character, a word, a paragraph, app.selection[0])";
			return kFailure;
		}
		// A story in no frame - document.xmlStories, XML content not placed yet - is refused, as kesWordCount refuses it: an empty
		// array would say none of it is missing, and it is not drawn at all.
		if (!KIDMCPWordCount::IsInAFrame(model))
		{
			why = "this text is in no text frame (an XML story not placed yet, for one) - kesMissingGlyphs reads text that is laid out";
			return kInvalidParameterError;
		}
		AppendCharacters(data, model, from, to, list, scope);
	}
	data->AppendReturnData(script, answerID, ScriptData(list));
	return kSuccess;
}
}	// anonymous namespace


ErrorCode KIDMCPMissingGlyphs::Get(IScriptRequestData* data, IScript* script, std::string& why)
{
	return Answer(data, script, Scope(), ScriptID(p_KIDMCPMissingGlyphs), why);
}


ErrorCode KIDMCPMissingGlyphs::Call(IScriptRequestData* data, IScript* script, std::string& why)
{
	// The preflight's own defaults (Preflight Options' Include: Visible & Printable Layers, no pasteboard, no non-printing objects).
	Scope scope;
	scope.layers = Scope::kVisiblePrintableLayers;
	scope.pasteboard = false;
	scope.nonprinting = false;
	ScriptData value;
	PMString word;
	if (data->ExtractRequestData(p_KIDMCPGlyphLayers, value) == kSuccess)
	{
		KIDMCPEnumWords::AsWord(value, KIDMCPEnumWords::kExportLayers);	// ExportLayerOptions' member, or the word as before
		if (value.GetPMString(word) != kSuccess)
		{
			why = "layers is ExportLayerOptions.EXPORT_VISIBLE_PRINTABLE_LAYERS (the preflight's default), EXPORT_VISIBLE_LAYERS or EXPORT_ALL_LAYERS - or \"visiblePrintable\", \"visible\" or \"all\"";
			return kInvalidParameterError;
		}
		word.SetTranslatable(kFalse);
		const std::string given = word.GetUTF8String().c_str();
		std::string w;
		for (size_t i = 0; i < given.size(); ++i)
			if (given[i] != ' ' && given[i] != '&' && given[i] != '_')
				w += static_cast<char>(std::tolower(static_cast<unsigned char>(given[i])));
		if (w == "all")
			scope.layers = Scope::kAllLayers;
		else if (w == "visible")
			scope.layers = Scope::kVisibleLayers;
		else if (w == "visibleprintable")
			scope.layers = Scope::kVisiblePrintableLayers;
		else
		{
			why = "layers is ExportLayerOptions.EXPORT_VISIBLE_PRINTABLE_LAYERS (the preflight's default), EXPORT_VISIBLE_LAYERS or EXPORT_ALL_LAYERS - or \"visiblePrintable\", \"visible\" or \"all\" - not \"" + given + "\"";
			return kInvalidParameterError;
		}
	}
	bool16 flag = kFalse;
	if (data->ExtractRequestData(p_KIDMCPGlyphPasteboard, value) == kSuccess && value.GetBoolean(&flag) == kSuccess)
		scope.pasteboard = (flag != kFalse);
	if (data->ExtractRequestData(p_KIDMCPGlyphNonprinting, value) == kSuccess && value.GetBoolean(&flag) == kSuccess)
		scope.nonprinting = (flag != kFalse);
	return Answer(data, script, scope, ScriptID(e_KIDMCPFindMissingGlyphs), why);
}

// End, KIDMCPMissingGlyphs.cpp.
