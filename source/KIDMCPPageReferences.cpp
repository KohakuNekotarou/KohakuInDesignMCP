//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - text.kesPageReferences (2026-12-11). What and why: KIDMCPPageReferences.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IItemStrand.h"				// CollectOwnedItems - the markers' entries; GetOwnedItemIndex - a footnote's reference
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ITableTextContainer.h"		// GetAnchorTextIndex - where a cell's table stands
#include "ITextModel.h"
#include "ITextStoryThread.h"			// GetDictUID - what holds the thread a marker stands in

#include "IndexingID.h"					// kIndexPageEntryBoss
#include "OwnedItemDataList.h"
#include "PersistUtils.h"				// ::GetDataBase
#include "ScriptData.h"
#include "TablesID.h"					// kTableModelBoss - a table's cells are threads of its model
#include "TextID.h"						// kOwnedItemStrandBoss, kFootnoteReferenceBoss

#include <algorithm>
#include <utility>
#include <vector>

#include "KIDMCPPageReferences.h"
#include "KIDMCPScriptText.h"		// StoryAndRange - the story and the range a script object stands for
#include "KIDMCPScriptingDefs.h"


namespace
{
/** Where the character at `at` stands in the story's text order, outermost first: the index of what holds it in the body - a
	footnote's reference, a cell's table - then each thread's own index inward. A footnote's and a cell's text are kept after the
	body in the text model, so their own indices alone sort after every marker of the body. (KIDMCPIndexNotes' PlaceOf climb,
	bounded against a model that loops.) */
std::vector<TextIndex> OrderOf(ITextModel* model, IDataBase* db, TextIndex at)
{
	std::vector<TextIndex> chain(1, at);
	for (int32 climb = 0; climb < 16; ++climb)
	{
		InterfacePtr<ITextStoryThread> thread(model->QueryStoryThread(at, nil, nil));
		if (thread == nil)
			break;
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
			break;
		if (at < 0)
			break;
		chain.insert(chain.begin(), at);
	}
	return chain;
}
}	// anonymous namespace


ErrorCode KIDMCPPageReferences::Get(IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<ITextModel> model;
	int32 from = 0, to = 0;
	if (!KIDMCPScriptText::StoryAndRange(script, model, from, to))
	{
		why = "kesPageReferences is read of a story or text (a character, a word, an insertion point, app.selection[0])";
		return kFailure;
	}
	IDataBase* const db = ::GetDataBase(model);
	const int32 total = model->TotalLength();
	// An insertion point: the marker standing at it - pageReference.sourceText is the insertion point before its marker.
	if (to <= from)
		to = from + 1;
	from = std::max<int32>(from, 0);
	to = std::min<int32>(to, total);

	std::vector<std::pair<std::vector<TextIndex>, UID> > found;	// in text order: OrderOf, then the entry
	if (db != nil && from < to)
	{
		InterfacePtr<IItemStrand> items(static_cast<IItemStrand*>(model->QueryStrand(kOwnedItemStrandBoss, IItemStrand::kDefaultIID)));
		OwnedItemDataList owned;
		if (items != nil)
			items->CollectOwnedItems(from, to - from, &owned);
		for (size_t k = 0; k < owned.size(); ++k)
		{
			const UID uid = owned[k].fUID;
			if (owned[k].fClassID != kIndexPageEntryBoss || !db->IsValidUID(uid) || db->GetClass(uid) != kIndexPageEntryBoss)
				continue;
			if (owned[k].fAt < from || owned[k].fAt >= to)
				continue;
			found.push_back(std::make_pair(OrderOf(model, db, owned[k].fAt), uid));
		}
		std::stable_sort(found.begin(), found.end());
	}

	ScriptListData list;
	for (size_t k = 0; k < found.size(); ++k)
	{
		InterfacePtr<IScript> object(UIDRef(db, found[k].second), UseDefaultIID());
		if (object == nil)
			continue;
		ScriptData one;
		one.SetObject(object);
		list.push_back(one);
	}
	data->AppendReturnData(script, ScriptID(p_KIDMCPPageReferences), ScriptData(list));
	return kSuccess;
}

// End, KIDMCPPageReferences.cpp.
