//========================================================================================
//
//  KIDMCPMissingGlyphs.cpp - the characters whose glyph is missing: see KIDMCPMissingGlyphs.h for what is read and what was measured.
//  The wax walk: the strand of kFrameListBoss, a damaged frame list recomposed first, GetFirstWaxLine and the runs' TextOrigin.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "TextID.h"					// kFrameListBoss, kTextAdornmentRubyBoss, IID_IWAXSTRAND
#include "IDocument.h"
#include "IEndnoteSettings.h"
#include "IFootnoteSettings.h"
#include "IFrameList.h"
#include "IFrameListComposer.h"
#include "IItemStrand.h"			// GetOwnedItemIndex - where a footnote's reference stands
#include "IPMFont.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ITableModel.h"
#include "ITableModelList.h"		// a story's tables, a nested one too
#include "ITableTextContainer.h"	// GetAnchorTextIndex - where a table stands
#include "ITextAdornmentData.h"
#include "ITextModel.h"
#include "ITextParcelList.h"		// GetIsOverset - a cell's text that does not fit
#include "ITextScriptUtils.h"
#include "ITextStoryThread.h"
#include "ITextStoryThreadDict.h"	// a cell's own text, on the table
#include "ITextUtils.h"				// IsOverset - the story's red plus
#include "IWaxGlyphs.h"
#include "IWaxIterator.h"
#include "IWaxLine.h"
#include "IWaxRenderData.h"
#include "IWaxRun.h"
#include "IWaxRunIterator.h"
#include "IWaxStrand.h"
#include "ConditionalTextID.h"		// kHiddenTextBoss
#include "InCopySharedID.h"			// kDeletedTextBoss, kNoteDataBoss
#include "K2SmartPtr.h"				// K2::scoped_ptr - the wax iterator is the caller's to delete
#include "PersistUtils.h"			// ::GetDataBase, ::GetClass
#include "RangeData.h"
#include "ScriptData.h"
#include "ScriptingDefs.h"			// c_Character
#include "TablesID.h"				// kTableModelBoss - a cell is a thread of its table's model
#include "TextChar.h"				// kTextChar_FootnoteMarker, kTextChar_EndnoteMarker
#include "TextIterator.h"
#include "Utils.h"

#include "KIDMCPMissingGlyphs.h"
#include "KIDMCPScriptText.h"		// StoryAndRange - the story a script object stands for
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPWordCount.h"			// IsInAFrame - a story with no frame list is refused (Answer)

#include <algorithm>
#include <set>
#include <vector>

namespace
{
/* Whether the document sets a footnote's - `endnote`: an endnote's - reference number as ruby (Footnote / Endnote Options,
   Position). */
bool NumberSetAsRuby(ITextModel* model, bool endnote)
{
	IDataBase* db = ::GetDataBase(model);
	if (db == nil)
		return false;
	InterfacePtr<IDocument> doc(db, db->GetRootUID(), UseDefaultIID());
	if (doc == nil)
		return false;
	if (endnote)
	{
		InterfacePtr<IEndnoteSettings> settings(doc->GetDocWorkSpace(), UseDefaultIID());
		return settings != nil && settings->GetMarkerPositioning() == IEndnoteSettings::kPositionRuby;
	}
	InterfacePtr<IFootnoteSettings> settings(doc->GetDocWorkSpace(), UseDefaultIID());
	return settings != nil && settings->GetMarkerPositioning() == IFootnoteSettings::kPositionRuby;
}

/* Whether the run at `at` draws a footnote's or an endnote's reference number as ruby with a glyph its font lacks (2026-12-12).
   A reference number set as ruby - the position a Japanese InDesign sets by default - stands in no run: the marker's character
   holds the space glyph in its own, and the number's glyphs are those of that run's ruby adornment, whose data holds them and
   their font. The marker was in no answer with its number drawn as a pink box, and the preflight lists it (as ruby); at the
   other positions - superscript, subscript, normal - the number's glyphs stand in the run itself. Ruby on text is not read:
   it is no character of the text. A RUBY PUT BY HAND ON A MARKER IS RUBY ON TEXT: with the number at superscript and a ruby
   with a kanji on the marker's character, the marker had been answered missing in Minion Pro for the ruby's glyph. So the
   adornment is read only where the document sets that kind of note's number as ruby (NumberSetAsRuby); there it holds what
   is drawn in the number's place, a ruby put by hand included. */
bool NumberAsRubyMissing(ITextModel* model, const IWaxRun* run, int32 at)
{
	int32 count = 0;
	const ClassID* ids = nil;
	const Text::DrawPriority* priorities = nil;
	const ITextAdornmentData** data = nil;
	run->GetAdornments(&count, &ids, &priorities, &data);
	for (int32 i = 0; ids != nil && data != nil && i < count; ++i)
	{
		if (data[i] == nil || !(ids[i] == kTextAdornmentRubyBoss))
			continue;
		TextIterator character(model, at);
		const UTF32TextChar c = *character;
		if (!(c == kTextChar_FootnoteMarker || c == kTextChar_EndnoteMarker) || !NumberSetAsRuby(model, c == kTextChar_EndnoteMarker))
			return false;
		// Querying is no write: the run hands its adornments' data as const.
		IPMUnknown* ruby = const_cast<IPMUnknown*>(static_cast<const IPMUnknown*>(data[i]));
		InterfacePtr<IWaxGlyphs> glyphs(ruby, UseDefaultIID());
		InterfacePtr<IWaxRenderData> render(ruby, UseDefaultIID());
		InterfacePtr<IPMFont> font(render != nil ? render->QueryFont() : nil);
		if (glyphs == nil || font == nil)
			continue;
		const Text::GlyphID notdef = font->GetNotDefinedGlyph();
		for (int32 g = 0; g < glyphs->GetGlyphCount(); ++g)
			if (glyphs->GetGlyphAt(g) == notdef)
				return true;
	}
	return false;
}

/* The wax: every glyph that is its run's font's notdef, by the text index of its character - in the lines set in a frame. */
void ReadWax(ITextModel* model, int32 from, int32 to, std::set<int32>& missing)
{
	InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
	if (strand == nil)
		return;		// never composed: no line holds any of it
	// THE WAX IS THE COMPOSER'S LAST ANSWER, NOT THE TEXT NOW: an edit since it composed leaves glyphs of text that is no longer
	//  there.
	// THE COMPOSER IS ASKED WHATEVER THE FRAME LIST SAYS OF ITS DAMAGE (2026-12-12): inside an abortable step (app.kesTrial) a
	//  frame a script has just resized leaves IFrameList::GetFirstDamagedFrameIndex at -1 - and its parcel list's first damaged
	//  parcel invalid - until the composer is asked, and the wax read at once was the composition before the resize: a frame
	//  made large enough inside a trial, and its text still read as not set (after the DOM's overflows, which composes, as
	//  set). Asked with nothing to compose it returns in 1 to 40 microseconds (a story of 130,000 characters).
	InterfacePtr<IFrameList> frames(strand, UseDefaultIID());
	if (frames != nil)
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
		// ONLY A LINE SET IN A FRAME IS READ. An overset line holds no glyphs (measured 2026-11-04: its parcel key invalid - IWaxLine.h:
		//  overset == !ParcelKey.IsValid() - and its run count 0), and the overset text past its first lines can stand as one damaged
		//  line to the story's end, its parcel key valid at times and its runs an older composition's
		//  - glyphs of text that may no longer be there. The damaged frames were recomposed above; a
		//  damaged line left is one recomposing does not mend. Text that is not set is not judged (the header's note). KIDMCPCaret and
		//  KIDMCPAki skip such a line the same way.
		if (!line->GetParcelKey().IsValid() || line->IsDamaged() || line->GetRunCount() == 0)
			continue;
		// THE LEAF RUNS, NOT THE LINE'S OWN (2026-12-12): warichu and tate-chu-yoko stand in the line as one run with no glyphs of its
		//  own, their text runs under it (a warichu set, its lines, the text runs; a tate-chu-yoko line, the text runs). The line's
		//  own runs had been walked: a missing glyph composed in either was in no answer -
		//  it was read nowhere - and the preflight lists it. IWaxLine::QueryWaxRunIterator "only iterates the leaf waxRuns"; a run
		//  of its is not reference counted and stands until the next is asked for (IWaxRunIterator.h). Ruby and kenten are no
		//  part of the hierarchy (IWaxRun::GetOwner) and are not walked, as before.
		K2::scoped_ptr<IWaxRunIterator> leaves(line->QueryWaxRunIterator());
		for (IWaxRun* run = (leaves != nil) ? leaves->GetFirstRun() : nil; run != nil; run = leaves->GetNextRun())
		{
			const int32 runFrom = line->TextOrigin(run);
			// A reference number set as ruby stands in no run: in the ruby of its marker's.
			if (from <= runFrom && runFrom < to && NumberAsRubyMissing(model, run, runFrom))
				missing.insert(runFrom);
			InterfacePtr<IWaxGlyphs> glyphs(run, UseDefaultIID());
			InterfacePtr<IWaxRenderData> render(run, UseDefaultIID());
			InterfacePtr<IPMFont> font(render != nil ? render->QueryFont() : nil);
			if (glyphs == nil || font == nil)
				continue;
			const Text::GlyphID notdef = font->GetNotDefinedGlyph();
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

/* The characters of [from, to) of a story whose glyph is missing, as text indices in order: in each line set in a frame, every
   run's glyphs against its font's notdef - what InDesign draws as a pink box (ReadWax). A damaged frame list is recomposed first
   (the wax is the composer's last answer). Text that is drawn nowhere - a note's, hidden conditional text - is not read (the header's
   note). Main thread. */
void Find(ITextModel* model, int32 from, int32 to, std::vector<int32>& out)
{
	out.clear();
	if (model == nil)
		return;
	from = std::max<int32>(from, 0);
	to = std::min<int32>(to, model->TotalLength());
	if (from >= to)
		return;
	std::set<int32> missing;
	ReadWax(model, from, to, missing);
	out.assign(missing.begin(), missing.end());
}

/* Whether the character at `at` stands in text the page does not set - hidden by a condition, deleted with Track Changes on, a
   note's - itself or through the anchor of what holds it, a cell's table or a footnote's reference (KIDMCPIndexNotes' PlaceOf's
   climb, bounded against a model that loops). */
bool IsSetAside(ITextModel* model, TextIndex at)
{
	IDataBase* const db = ::GetDataBase(model);
	for (int32 climb = 0; db != nil && at >= 0 && climb < 16; ++climb)
	{
		InterfacePtr<ITextStoryThread> thread(model->QueryStoryThread(at, nil, nil));
		if (thread == nil)
			return false;
		const ClassID kind = ::GetClass(thread);
		if (kind == kHiddenTextBoss || kind == kDeletedTextBoss || kind == kNoteDataBoss)
			return true;
		const UID dict = thread->GetDictUID();
		const ClassID owner = (dict != kInvalidUID && db->IsValidUID(dict)) ? db->GetClass(dict) : kInvalidClass;
		if (owner == kFootnoteReferenceBoss)
		{
			InterfacePtr<IItemStrand> owned(static_cast<IItemStrand*>(model->QueryStrand(kOwnedItemStrandBoss, IItemStrand::kDefaultIID)));
			at = (owned != nil) ? owned->GetOwnedItemIndex(kFootnoteReferenceBoss, dict) : kInvalidTextIndex;
		}
		else if (owner == kTableModelBoss)
		{
			InterfacePtr<ITableTextContainer> table(db, dict, UseDefaultIID());
			at = (table != nil) ? table->GetAnchorTextIndex() : kInvalidTextIndex;
		}
		else
			return false;
	}
	return false;
}

/* What of a story's text does not fit, in words - empty when all of it is set: overset text past the last frame (the red plus -
   ITextUtils::IsOverset), a table cell's (the red dot: a cell is a thread of its own in the story's text model, the frame
   list's IsOverset does not see it, its own parcel list's GetIsOverset does; only the anchor cell of a merged cell has a
   thread, and a table nested in a cell is in the story's list - KIDMCPPageWatch's ReadOversetCells), or a footnote or other
   content that does not fit where it is placed (ITextParcelList::GetParcelContainsOversetContent - "Tables and Footnotes ... can
   be overset without this TextParcelList itself being overset"). The composer is asked first, as ReadWax asks it. A table that
   stands in text the page does not set - hidden by a condition, deleted with Track Changes on - is passed by: its cells are
   drawn nowhere, and a script does not meet them in the story (story.tables leaves the table out while it is hidden - it
   stands in story.hiddenTexts, where its cell still says overflows; measured). */
std::string NotSet(ITextModel* model)
{
	InterfacePtr<IFrameList> frames(model->QueryFrameList());
	Utils<ITextUtils> textUtils;
	if (frames == nil || !textUtils.Exists())
		return std::string();
	InterfacePtr<IFrameListComposer> composer(frames, UseDefaultIID());
	if (composer != nil)
		composer->RecomposeThruLastFrame();
	if (textUtils->IsOverset(frames))
		return "this story has overset text";
	InterfacePtr<ITableModelList> tables(model, UseDefaultIID());
	for (int32 t = 0; tables != nil && t < tables->GetModelCount(); ++t)
	{
		InterfacePtr<ITableModel> table(tables->QueryNthModel(t));
		InterfacePtr<ITextStoryThreadDict> dict(table, UseDefaultIID());
		InterfacePtr<ITableTextContainer> container(table, UseDefaultIID());
		if (table == nil || dict == nil || container == nil || IsSetAside(model, container->GetAnchorTextIndex()))
			continue;
		for (ITableModel::const_iterator it(table->begin()), end(table->end()); it != end; ++it)
		{
			const GridAddress at = *it;
			if (!table->IsAnchor(at))
				continue;
			InterfacePtr<ITextStoryThread> thread(dict->QueryThread(table->GetGridID(at)));
			if (thread == nil)
				continue;
			InterfacePtr<ITextParcelList> cellParcels(model->QueryTextParcelList(thread->GetTextStart()));
			if (cellParcels != nil && cellParcels->GetIsOverset())
				return "a table cell of this story has overset text";
		}
	}
	InterfacePtr<ITextParcelList> parcels(model->QueryTextParcelList(0));
	int32 guard = 0;
	for (ParcelKey key = (parcels != nil) ? parcels->GetFirstLogicalParcelKey() : ParcelKey(); key.IsValid() && guard < 10000;
		 key = parcels->GetNextLogicalParcelKey(key), ++guard)
		if (parcels->GetParcelContainsOversetContent(key) != kFalse)
			return "a footnote or other content of this story does not fit where it is placed";
	return std::string();
}
}	// anonymous namespace


ErrorCode KIDMCPMissingGlyphs::Get(IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<ITextModel> model;
	int32 from = 0, to = 0;
	if (!KIDMCPScriptText::StoryAndRange(script, model, from, to))
	{
		why = "kesMissingGlyphs is read of a story";
		return kFailure;
	}
	// A story in no frame - document.xmlStories, XML content not placed yet - is refused, as kesWordCount refuses it: an empty
	// array would say none of it is missing, and it is not drawn at all.
	if (!KIDMCPWordCount::IsInAFrame(model))
	{
		why = "this text is in no text frame (an XML story not placed yet, for one) - kesMissingGlyphs reads text that is laid out";
		return kInvalidParameterError;
	}
	// A story with text that does not fit is refused: an answer is the whole story's (the header's note).
	const std::string notSet = NotSet(model);
	if (!notSet.empty())
	{
		why = notSet + " - kesMissingGlyphs answers for a story whose text is all set (see overflows), so that its answer is the whole story's";
		return kInvalidParameterError;
	}
	std::vector<int32> found;
	Find(model, from, to, found);
	ScriptListData list;
	Utils<ITextScriptUtils> textScripts;
	for (size_t i = 0; textScripts && i < found.size(); ++i)
	{
		InterfacePtr<IScript> character(textScripts->QueryTextObject(data->GetRequestContext(), model, RangeData(found[i], found[i] + 1),
																	 ScriptID(c_Character)));
		if (character != nil)
			list.push_back(ScriptData(character));
	}
	data->AppendReturnData(script, ScriptID(p_KIDMCPMissingGlyphs), ScriptData(list));
	return kSuccess;
}

// End, KIDMCPMissingGlyphs.cpp.
