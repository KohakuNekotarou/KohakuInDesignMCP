//========================================================================================
//
//  KIDMCPMasterOverride.cpp - pageItem.kesOverride(page): see KIDMCPMasterOverride.h for why and what was measured.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "ICommand.h"
#include "IHierarchy.h"
#include "IMasterOverrideable.h"		// allowOverrides - IsMasterNotOverrideable
#include "IMasterPage.h"				// a layout page has one - what tells a page
#include "IMasterSpreadUtils.h"			// CreateOverrideMasterPageItemsCmd, IsMasterItemOverriddenOnPage
#include "IOverrideMasterPageItemData.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IShape.h"						// kSkipChildren
#include "CmdUtils.h"
#include "ErrorUtils.h"
#include "LayerID.h"					// kSpreadLayerBoss
#include "MasterPageID.h"				// kMasterPagesBoss
#include "PersistUtils.h"
#include "ScriptData.h"
#include "Utils.h"

#include "KIDMCPMasterOverride.h"
#include "KIDMCPScriptingDefs.h"

namespace
{
const char* const kNotDrawn = "this master item is not drawn on that page - the page's master is another one, or the item lies off the page";
}


ErrorCode KIDMCPMasterOverride::Override(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	IDataBase* const db = item.GetDataBase();

	// The page: a layout page (it has an IMasterPage) of this document.
	ScriptData pageData;
	InterfacePtr<IScript> pageScript((data->ExtractRequestData(p_KIDMCPOverridePage, pageData) == kSuccess && pageData.GetType() == ScriptData::s_object)
									 ? pageData.QueryObject() : nil);
	const UIDRef page = (pageScript != nil) ? ::GetUIDRef(pageScript) : UIDRef(nil, kInvalidUID);
	InterfacePtr<IMasterPage> pageMaster(page, UseDefaultIID());
	if (db == nil || pageMaster == nil)
	{
		why = "give the page to override it onto - a page of this document (document.pages[n])";
		return kInvalidParameterError;
	}
	if (page.GetDataBase() != db)
	{
		why = "the page is of another document than this master item";
		return kInvalidParameterError;
	}

	// A master item, straight on a spread layer of a master spread: a group's child is not - the DOM's override() refuses it too.
	InterfacePtr<IHierarchy> hier(item, UseDefaultIID());
	const UID spread = (hier != nil) ? hier->GetSpreadUID() : kInvalidUID;
	if (spread == kInvalidUID || db->GetClass(spread) != kMasterPagesBoss)
	{
		why = "this is not a master page item - kesOverride is called on an item of a master spread (document.masterSpreads[n].pageItems)";
		return kInvalidParameterError;
	}
	const UID parent = hier->GetParentUID();
	if (parent == kInvalidUID || db->GetClass(parent) != kSpreadLayerBoss)
	{
		why = "this item is inside a group (or another item) on the master - override the group it is in, as the DOM's override() asks";
		return kInvalidParameterError;
	}
	InterfacePtr<IMasterOverrideable> overridable(item, UseDefaultIID());
	if (overridable != nil && overridable->IsMasterNotOverrideable())
	{
		why = "this master item does not allow overrides (its allowOverrides is false)";
		return kFailure;
	}
	Utils<IMasterSpreadUtils> utils;
	if (!utils.Exists())
	{
		why = "InDesign's master spread utilities could not be had";
		return kFailure;
	}
	if (utils->IsMasterItemOverriddenOnPage(item, page))
	{
		why = "this master item is overridden on that page already";
		return kFailure;
	}

	// NOTHING IS BEGUN UNDER A SET GLOBAL ERROR - a command processed under one ends in a protective shutdown (CmdUtils.h).
	if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
	{
		why = "InDesign has an error pending from something before this, so no command is run";
		return kFailure;
	}

	// INDESIGN'S OWN OVERRIDE ALL, CUT TO THIS ONE ITEM (measured 2026-11-07, a probe): the command the
	//  Pages panel menu's Override All Master Page Items runs, built for this page - the items it draws there, each with the shift
	//  the menu gives it - then only this item's entry kept. It lands where the menu puts it, the master's place; the DOM's
	//  override() and IMasterSpreadUtils::OverrideMasterPageItem land off by the page's masterPageTransform's translation.
	//  IShape::kSkipChildren alone: the menu also skips hidden and locked layers' items, which the DOM's override() takes - as this.
	UIDList pages(db);
	pages.Append(page.GetUID());
	InterfacePtr<ICommand> cmd(utils->CreateOverrideMasterPageItemsCmd(pages, nil, IShape::kSkipChildren));
	InterfacePtr<IOverrideMasterPageItemData> od(cmd, UseDefaultIID());
	// NO COMMAND = NOTHING OF THE PAGE'S MASTERS LEFT TO OVERRIDE THERE (2026-11-07, used as a script writer would: a page whose
	//  master items were all overridden already - or whose master has none - gave nil, and this said "the command could not be
	//  made"). The item asked is not drawn there, then: said in the words of the case below.
	if (cmd == nil)
	{
		why = kNotDrawn;
		return kFailure;
	}
	if (od == nil)
	{
		why = "InDesign's override command could not be made";
		return kFailure;
	}
	const UIDList items = od->GetMPItems();
	const UIDList hit = od->GetPagesHit();
	const PMMatrixCollection shifts = od->GetItemShifts();
	int32 k = -1;
	for (int32 i = 0; i < items.Length() && k < 0; ++i)
		if (items[i] == item.GetUID() && i < hit.Length() && hit[i] == page.GetUID() && i < static_cast<int32>(shifts.size()))
			k = i;
	if (k < 0)
	{
		why = kNotDrawn;
		return kFailure;
	}
	UIDList one(db), onePage(db);		// UIDList(db): appended to a default-made one, a Release build keeps nothing
	one.Append(items[k]);
	onePage.Append(hit[k]);
	PMMatrixCollection oneShift;
	oneShift.push_back(shifts[k]);
	od->SetOverrideMasterPageItemData(one, onePage, oneShift);
	// THIS COMMAND'S GetItemList() IS nil (the probe took InDesign down on ->Length()) - it carries everything in its data.
	if (CmdUtils::ProcessCommand(cmd) != kSuccess)
	{
		why = "InDesign's override command failed";
		return kFailure;
	}
	UIDRef masterItem(nil, kInvalidUID), pageHit(nil, kInvalidUID), made(nil, kInvalidUID);
	PMMatrix shift;
	if (!od->GetNthOverride(0, &masterItem, &pageHit, &made, &shift) || made.GetDataBase() == nil || made.GetUID() == kInvalidUID)
	{
		why = "InDesign's override command made no item";
		return kFailure;
	}
	InterfacePtr<IScript> out(made, UseDefaultIID());
	data->AppendReturnData(script, ScriptID(e_KIDMCPOverride), ScriptData(out));
	return kSuccess;
}

// End, KIDMCPMasterOverride.cpp.
