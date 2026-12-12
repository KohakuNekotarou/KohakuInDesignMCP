//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - text.kesPageReferences (2026-12-11). What and why: KIDMCPPageReferences.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IItemStrand.h"				// CollectOwnedItems - the markers' entries
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ITextModel.h"

#include "IndexingID.h"					// kIndexPageEntryBoss
#include "OwnedItemDataList.h"
#include "PersistUtils.h"				// ::GetDataBase
#include "ScriptData.h"
#include "TextID.h"						// kOwnedItemStrandBoss

#include <algorithm>
#include <utility>
#include <vector>

#include "KIDMCPPageReferences.h"
#include "KIDMCPScriptText.h"		// StoryAndRange - the story and the range a script object stands for
#include "KIDMCPScriptingDefs.h"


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

	std::vector<std::pair<TextIndex, UID> > found;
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
			found.push_back(std::make_pair(owned[k].fAt, uid));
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
