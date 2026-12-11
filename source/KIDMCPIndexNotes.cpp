//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP)
//
//  See KIDMCPIndexNotes.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IDocument.h"
#include "IItemStrand.h"				// CollectOwnedItems - a story's notes
#include "INoteData.h"					// a note's author, times and whether it is collapsed
#include "IParcelList.h"				// GetParcelFrameUID - the column a parcel is set in
#include "IStoryList.h"
#include "ITableTextContainer.h"		// GetAnchorTextIndex - where a cell's table stands
#include "ITextModel.h"
#include "ITextParcelList.h"			// GetParcelContaining - the parcel a character is set in
#include "ITextStoryThread.h"			// a note's own text; the thread a character stands in

#include "ConditionalTextID.h"			// kHiddenTextBoss
#include "IDTime.h"
#include "InCopySharedID.h"				// kNoteDataBoss, kDeletedTextBoss
#include "OwnedItemDataList.h"
#include "ParcelKey.h"
#include "PersistUtils.h"				// ::GetDataBase, ::GetUID
#include "TablesID.h"					// kTableModelBoss - a table's cells are threads of its model
#include "TextID.h"						// kOwnedItemStrandBoss, kFootnoteReferenceBoss
#include "TextIterator.h"
#include "WideString.h"

#include <cstdio>

#include "KIDMCPIndexNotes.h"
#include "KIDMCPTouchedPages.h"			// PageOfItem - a text column's page
#include "KIDMCPVerify.h"				// PageName - "p.3", "master A-Master"

namespace
{
typedef KIDMCPSqlite::Value KValue;

const char* const kColumns[] = { "id", "story", "at", "place", "hidden", "page", "author", "created", "modified", "collapsed", "chars", "text" };

std::string Utf8(const WideString& w)
{
	return std::string(PMString(w).GetUTF8String().c_str());
}

/** "2026-12-02 08:19:21", local time - or "" for no time. */
std::string TimeText(uint64 time)
{
	if (time == 0)
		return std::string();
	const IDTime when(time);
	int32 year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
	if (!when.GetTime(&year, &month, &day, &hour, &minute, &second))
		return std::string();
	char text[32] = { 0 };
	std::snprintf(text, sizeof(text), "%04d-%02d-%02d %02d:%02d:%02d", static_cast<int>(year), static_cast<int>(month), static_cast<int>(day),
				  static_cast<int>(hour), static_cast<int>(minute), static_cast<int>(second));
	return text;
}

/** Where the character at `at` stands: "body", "table cell" or "footnote" (the innermost thread it is in), and whether that, or
	the anchor of what holds it - a footnote's reference, a cell's table - stands in hidden conditional text or deleted text
	(KFCSearchEngine::StandsInSetAsideText's climb, bounded against a model that loops). */
void PlaceOf(ITextModel* model, TextIndex at, std::string& place, bool& hidden)
{
	place = "body";
	hidden = false;
	IDataBase* const db = (model != nil) ? ::GetDataBase(model) : nil;
	for (int32 climb = 0; db != nil && at >= 0 && climb < 16; ++climb)
	{
		InterfacePtr<ITextStoryThread> thread(model->QueryStoryThread(at, nil, nil));
		if (thread == nil)
			return;
		const ClassID kind = ::GetClass(thread);
		if (kind == kHiddenTextBoss || kind == kDeletedTextBoss)
		{
			hidden = true;
			return;
		}
		const UID dict = thread->GetDictUID();
		const ClassID owner = (dict != kInvalidUID && db->IsValidUID(dict)) ? db->GetClass(dict) : kInvalidClass;
		if (owner == kFootnoteReferenceBoss)
		{
			if (climb == 0)
				place = "footnote";
			InterfacePtr<IItemStrand> owned(static_cast<IItemStrand*>(model->QueryStrand(kOwnedItemStrandBoss, IItemStrand::kDefaultIID)));
			at = (owned != nil) ? owned->GetOwnedItemIndex(kFootnoteReferenceBoss, dict) : kInvalidTextIndex;
		}
		else if (owner == kTableModelBoss)
		{
			if (climb == 0)
				place = "table cell";
			InterfacePtr<ITableTextContainer> table(db, dict, UseDefaultIID());
			at = (table != nil) ? table->GetAnchorTextIndex() : kInvalidTextIndex;
		}
		else
			return;
	}
}

/** The page the character at `at` is set on, as the reports name it - "" when it is overset or set nowhere. The parcel route
	(KIDMCPRubyWhere's QueryColumnAt: no composing on to it - IFrameList::QueryFrameContaining did, and crashed KCM in a new
	table's first cell); the end of a story leans left. */
std::string PageOfText(ITextModel* model, TextIndex at)
{
	IDataBase* const db = (model != nil) ? ::GetDataBase(model) : nil;
	if (db == nil || at < 0 || at > model->TotalLength())
		return std::string();
	InterfacePtr<ITextParcelList> tpl(model->QueryTextParcelList(at));
	InterfacePtr<IParcelList> pl(tpl, UseDefaultIID());
	if (tpl == nil || pl == nil)
		return std::string();
	ParcelKey key = tpl->GetParcelContaining(at);
	if (!key.IsValid() && at > 0)
		key = tpl->GetParcelContainingLeanLeft(at);
	if (!key.IsValid())
		return std::string();
	const UID column = pl->GetParcelFrameUID(key);
	const UID page = (column != kInvalidUID) ? KIDMCPTouchedPages::PageOfItem(db, column) : kInvalidUID;
	return (page != kInvalidUID) ? KIDMCPVerify::PageName(db, page.Get()) : std::string();
}

/** A note's own words: its thread's text, the closing return left out (a story thread ends with one). */
std::string NoteText(ITextModel* model, ITextStoryThread* thread, int32& chars)
{
	chars = 0;
	int32 span = 0;
	const TextIndex start = (thread != nil) ? thread->GetTextStart(&span) : kInvalidTextIndex;
	if (model == nil || start < 0 || span <= 1)
		return std::string();
	WideString words;
	TextIterator it(model, start);
	for (TextIndex at = start; at < start + span - 1; ++at, ++it)
		words.Append(*it);
	chars = span - 1;
	return Utf8(words);
}
}	// anonymous namespace

KIDMCPIndexSchema::Table KIDMCPIndexNotes::Table()
{
	KIDMCPIndexSchema::Table t;
	t.fName = "notes";
	t.fObjects = "(read in C++ from every story's text - a table cell's, a footnote's and hidden text's notes too, which story.notes leaves out)";
	t.fKey.push_back("id");
	for (size_t i = 0; i < sizeof(kColumns) / sizeof(kColumns[0]); ++i)
	{
		KIDMCPIndexSchema::Column c;
		c.fName = kColumns[i];
		c.fPath = kColumns[i];
		t.fColumns.push_back(c);
	}
	t.fNative = true;
	return t;
}

bool KIDMCPIndexNotes::Read(IDocument* doc, std::vector<std::vector<KValue> >& rows, std::string& why)
{
	rows.clear();
	IDataBase* const db = ::GetDataBase(doc);
	InterfacePtr<IStoryList> stories(doc, UseDefaultIID());
	if (db == nil || stories == nil)
	{
		why = "the document's stories could not be read";
		return false;
	}
	for (int32 s = 0; s < stories->GetUserAccessibleStoryCount(); ++s)
	{
		const UIDRef storyRef = stories->GetNthUserAccessibleStoryUID(s);
		InterfacePtr<ITextModel> model(storyRef, UseDefaultIID());
		if (model == nil)
			continue;
		InterfacePtr<IItemStrand> items(static_cast<IItemStrand*>(model->QueryStrand(kOwnedItemStrandBoss, IItemStrand::kDefaultIID)));
		if (items == nil)
			continue;
		OwnedItemDataList owned;
		items->CollectOwnedItems(0, model->TotalLength(), &owned);
		for (size_t k = 0; k < owned.size(); ++k)
		{
			if (owned[k].fClassID != kNoteDataBoss || !db->IsValidUID(owned[k].fUID) || db->GetClass(owned[k].fUID) != kNoteDataBoss)
				continue;
			const UID note = owned[k].fUID;
			const TextIndex at = owned[k].fAt;
			InterfacePtr<INoteData> data(db, note, UseDefaultIID());
			InterfacePtr<ITextStoryThread> thread(db, note, UseDefaultIID());
			if (data == nil)
				continue;
			std::string place;
			bool hidden = false;
			PlaceOf(model, at, place, hidden);
			const std::string page = hidden ? std::string() : PageOfText(model, at);
			int32 chars = 0;
			const std::string text = NoteText(model, thread, chars);
			const std::string created = TimeText(data->GetCreationTime().GetTime());
			const std::string modified = TimeText(data->GetModifiedTime().GetTime());
			std::vector<KValue> row;
			row.push_back(KValue::Int(static_cast<int64_t>(note.Get())));
			row.push_back(KValue::Int(static_cast<int64_t>(storyRef.GetUID().Get())));
			row.push_back(KValue::Int(static_cast<int64_t>(at)));
			row.push_back(KValue::Text(place));
			row.push_back(KValue::Int(hidden ? 1 : 0));
			row.push_back(page.empty() ? KValue::Null() : KValue::Text(page));
			row.push_back(KValue::Text(Utf8(data->GetAuthor())));
			row.push_back(created.empty() ? KValue::Null() : KValue::Text(created));
			row.push_back(modified.empty() ? KValue::Null() : KValue::Text(modified));
			row.push_back(KValue::Int(data->GetCollapse() ? 1 : 0));
			row.push_back(KValue::Int(chars));
			row.push_back(KValue::Text(text));
			rows.push_back(row);
		}
	}
	return true;
}

// End, KIDMCPIndexNotes.cpp.
