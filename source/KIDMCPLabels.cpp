//========================================================================================
//
//  KIDMCPLabels.cpp - object.kesLabels: see KIDMCPLabels.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IScript.h"				// GetTags - every key's (IScript is an IScriptLabel)
#include "IScriptLabel.h"			// kDefaultScriptLabelKey - the Script Label panel's own key, "Label"
#include "IScriptRequestData.h"
#include "IScriptCellRef.h"			// the table and the cells a Cell or a Table scripting object stands for
#include "ITableAttrAccessor.h"		// QueryCellAttribute - a cell's labels are a cell attribute
#include "ITableModel.h"			// FindCellAnchor
#include "PersistUtils.h"			// ::GetClass
#include "ScriptData.h"
#include "TablesID.h"				// kScriptCellRefBoss / kScriptTableRefBoss / kCellAttrScriptLabelBoss
#include "WideString.h"

#include "KIDMCPLabels.h"
#include "KIDMCPScriptingDefs.h"

namespace
{
ScriptData TextOf(const PMString& s)
{
	PMString text(s);
	text.SetTranslatable(kFalse);
	ScriptData d;
	d.SetWideString(WideString(text));
	return d;
}

/* The labels a scripting object stands for. Most keep them on themselves (IScript is an IScriptLabel). A TABLE'S AND A CELL'S
   SCRIPTING OBJECTS ARE PROXIES (kScriptTableRefBoss / kScriptCellRefBoss, both with IScriptCellRef - the iid-boss dictionary):
   a cell's labels are a cell attribute (kCellAttrScriptLabelBoss, IScriptLabel - the dictionary's only boss for IID_ISCRIPTLABEL),
   read at the cell's anchor as KIDMCPTableWhere finds it; a table's are its table model's own. */
IScriptLabel::ScriptLabelKeyValueList TagsOf(IScript* script)
{
	const ClassID kind = ::GetClass(script);
	InterfacePtr<IScriptCellRef> ref(script, UseDefaultIID());
	if (ref != nil && (kind == kScriptCellRefBoss || kind == kScriptTableRefBoss))
	{
		InterfacePtr<ITableModel> table(ref->QueryModel());
		if (table == nil)
			return IScriptLabel::ScriptLabelKeyValueList();
		if (kind == kScriptTableRefBoss)
		{
			InterfacePtr<IScript> model(table, UseDefaultIID());
			return (model != nil) ? model->GetTags() : script->GetTags();
		}
		GridArea area;
		InterfacePtr<ITableAttrAccessor> attrs(table, UseDefaultIID());
		if (attrs == nil || ref->GetRange(area) != kSuccess || area.IsEmpty())
			return IScriptLabel::ScriptLabelKeyValueList();
		const GridAddress anchor = table->FindCellAnchor(area.GetTopLeft());
		InterfacePtr<const IScriptLabel> labels(static_cast<const IScriptLabel*>(attrs->QueryCellAttribute(anchor, kCellAttrScriptLabelBoss, IID_ISCRIPTLABEL)));
		return (labels != nil) ? labels->GetTags() : IScriptLabel::ScriptLabelKeyValueList();
	}
	return script->GetTags();
}
}	// anonymous namespace


ErrorCode KIDMCPLabels::Get(IScriptRequestData* data, IScript* script, std::string& why)
{
	if (script == nil)
	{
		why = "kesLabels is read of an object that can hold labels";
		return kFailure;
	}
	const IScriptLabel::ScriptLabelKeyValueList all(TagsOf(script));
	ScriptListData list;
	// The panel's own first (the order a person meets them in: the Script Label panel shows that one), then the others as kept.
	for (int32 pass = 0; pass < 2; ++pass)
	{
		for (size_t i = 0; i < all.size(); ++i)
		{
			const bool panels = (all[i].Key().IsEqual(IScriptLabel::kDefaultScriptLabelKey) != kFalse);	// another plug-in's IsPanelKey
			if (panels != (pass == 0))
				continue;
			ScriptListData pair;
			pair.push_back(TextOf(all[i].Key()));
			pair.push_back(TextOf(all[i].Value()));
			list.push_back(ScriptData(pair));
		}
	}
	data->AppendReturnData(script, ScriptID(p_KIDMCPLabels), ScriptData(list));
	return kSuccess;
}

// End, KIDMCPLabels.cpp.
