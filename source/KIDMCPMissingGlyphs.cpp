//========================================================================================
//
//  KIDMCPMissingGlyphs.cpp - the characters whose glyph is missing: see KIDMCPMissingGlyphs.h for what is read and what was measured.
//  The wax walk is KIDMCPRubyWhere's (after KFC's KFCJump): the strand of kFrameListBoss, a damaged frame list recomposed first,
//  GetFirstWaxLine and the runs' TextOrigin.
//
//========================================================================================

#include "VCPlugInHeaders.h"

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
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPTouchedPages.h"		// PageOfItem - on a page or the pasteboard

#include <algorithm>
#include <cctype>
#include <set>
#include <utility>

namespace
{
/* A text range [first, second). */
typedef std::pair<int32, int32> Span;

/* The wax: every glyph that is its run's font's notdef, by the text index of its character; and the text the walked lines hold. */
void ReadWax(ITextModel* model, int32 from, int32 to, std::set<int32>& missing, std::vector<Span>& lines)
{
	InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
	if (strand == nil)
		return;		// never composed: no line holds any of it
	// THE WAX IS THE COMPOSER'S LAST ANSWER, NOT THE TEXT NOW (KIDMCPRubyWhere::RecomposeIfDamaged): an edit since it composed
	//  leaves glyphs of text that is no longer there.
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
		//  !ParcelKey.IsValid() - and its run count 0): its text is left to the character map, as text no line holds. (Taking it
		//  for held lost an overset kanji: the first build of this answered 7 where 8 were missing.)
		if (!line->GetParcelKey().IsValid() || line->GetRunCount() == 0)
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

/* Text no line holds, by its font's character map: a character with no glyph of its own there, unless InDesign draws it itself -
   what missing glyph protection skips (ITextUtils::SkipTextCharForFontLocking: the tab, the return, the em space, the zero width
   space, U+FEFF, a variation selector - measured) and the C0 controls InDesign uses as markers (a table's, a footnote's, a page
   number's, a special glyph's place holder). */
void ReadCharacterMap(ITextModel* model, const Span& span, std::set<int32>& missing)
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
		InterfacePtr<IPMFont> font(owned != nil ? owned->QueryFont() : nil);
		if (font != nil)
		{
			const Text::GlyphID notdef = font->GetNotDefinedGlyph();
			TextIterator character(model, at);
			for (int32 k = 0; k < count && at + k < span.second; ++k, ++character)
			{
				const UTF32TextChar c = *character;
				if (c.GetValue() < 0x20 || textUtils->SkipTextCharForFontLocking(c))
					continue;
				if (font->GetGlyphID(c) == notdef)
					missing.insert(at + k);
			}
		}
		at += count;
	}
}

/* Whether the frame the character at `at` is composed in counts in the scope (Preflight Options' Include): its spread layer visible
   (and printable), it on a page, it not marked Nonprinting. A character no frame holds - overset, hidden conditional text, text
   deleted with Track Changes on - always counts: there is no frame to ask. The frame is found as KIDMCPRubyWhere's QueryColumnAt
   finds it (the parcel containing the text, its frame column) and walked up as KIDMCPCallValues' LayerOf walks to the layer. */
bool Counts(ITextModel* model, int32 at, const KIDMCPMissingGlyphs::Scope& scope)
{
	if (scope.layers == KIDMCPMissingGlyphs::Scope::kAllLayers && scope.pasteboard && scope.nonprinting)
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
			if (layer != nil && scope.layers != KIDMCPMissingGlyphs::Scope::kAllLayers && !layer->IsVisible())
				return false;
			if (layer != nil && scope.layers == KIDMCPMissingGlyphs::Scope::kVisiblePrintableLayers && !layer->IsPrintable())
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

/* The story a scripting object is - a Story itself, or the story of a text object - and the range it covers. */
bool StoryAndRange(IScript* script, InterfacePtr<ITextModel>& model, int32& from, int32& to)
{
	model.reset(static_cast<ITextModel*>(script->QueryInterface(IID_ITEXTMODEL)));
	if (model != nil)
	{
		from = 0;
		to = model->TotalLength();
		return true;
	}
	Utils<ITextScriptUtils> textScripts;
	if (!textScripts)
		return false;
	model.reset(textScripts->QueryTextModel(script));
	if (model == nil)
		return false;
	const RangeData range = textScripts->GetScriptTextRange(script);
	from = range.Start(nil);
	to = range.End();
	return true;
}

/* The missing characters of one story's [from, to), appended as Character objects. */
void AppendCharacters(IScriptRequestData* data, ITextModel* model, int32 from, int32 to, ScriptListData& list,
					  const KIDMCPMissingGlyphs::Scope& scope)
{
	std::vector<int32> found;
	KIDMCPMissingGlyphs::Find(model, from, to, found, scope);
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
}	// anonymous namespace


void KIDMCPMissingGlyphs::Find(ITextModel* model, int32 from, int32 to, std::vector<int32>& out, const Scope& scope)
{
	out.clear();
	if (model == nil)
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
		ReadCharacterMap(model, unheld[i], missing);
	for (std::set<int32>::const_iterator at = missing.begin(); at != missing.end(); ++at)
		if (Counts(model, *at, scope))
			out.push_back(*at);
}


namespace
{
/* The answer of the property and the method alike: on a document every story a person can reach (document.stories - IStoryList's
   other text models are InDesign's own: one held only U+FEFF markers, measured), else the story or the text's range. */
ErrorCode Answer(IScriptRequestData* data, IScript* script, const KIDMCPMissingGlyphs::Scope& scope, const ScriptID& answerID,
				 std::string& why)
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
		if (!StoryAndRange(script, model, from, to))
		{
			why = "kesMissingGlyphs is read of a story, a document or text (a character, a word, a paragraph, app.selection[0])";
			return kFailure;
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
