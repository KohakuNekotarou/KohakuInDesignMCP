//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  KIDMCPPathPoints.cpp - app.kesSelectedPathPoints / pathPoint.kesSelected: see KIDMCPPathPoints.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IPathGeometry.h"
#include "IPathPointScriptUtils.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISession.h"

// General includes:
#include "PersistUtils.h"			// ::GetUIDRef
#include "ScriptData.h"
#include "UIDRef.h"
#include "Utils.h"

#include <vector>

// Project includes:
#include "IKIDMCPUiReader.h"
#include "KIDMCPPathPoints.h"
#include "KIDMCPScriptingDefs.h"	// p_KIDMCPSelectedPathPoints, p_KIDMCPPathPointSelected

namespace
{

// One anchor point: the page item, the path's index in it and the point's in the path (IPathGeometry's numbering, which the
// DOM's paths[] and pathPoints[] use - IPathPointScriptUtils makes its proxies from them).
struct Anchor
{
	UID		item = kInvalidUID;
	int32	path = -1;
	int32	point = -1;
};

const char* const kNoUiHalf = "the UI half (KohakuMCPforInDesignUI) is not loaded - there is no layout selection to ask";

// A PathPoint object given by a script, as (item, path, point) - nil, false, when it is not one.
bool AnchorOf(IScriptRequestData* data, IScript* point, IDataBase*& db, Anchor& out)
{
	Utils<IPathPointScriptUtils> pathUtils;
	if (point == nil || !pathUtils.Exists())
		return false;
	// THE PAGE ITEM IS THE POINT'S PARENT WITH A PATH (IPathPointScriptUtils::QueryParentForInterface - the DOM's own way up
	//  from its proxies; the point's parent is the Path proxy, whose parent is the item).
	InterfacePtr<IPathGeometry> geometry(static_cast<IPathGeometry*>(
		pathUtils->QueryParentForInterface(point, IID_IPATHGEOMETRY, data->GetRequestContext())));
	if (geometry == nil)
		return false;
	const UIDRef item = ::GetUIDRef(geometry);
	out.item = item.GetUID();
	out.path = pathUtils->GetPathIndex(point);
	out.point = pathUtils->GetPointIndex(point);
	db = item.GetDataBase();
	return db != nil && out.item != kInvalidUID && out.path >= 0 && out.point >= 0;
}

// The anchors selected now (the UI half's answer). @return false, with why, when there is no layout selection to ask.
bool Selected(IDataBase*& db, std::vector<Anchor>& out, std::string& why)
{
	out.clear();
	db = nil;
	// The UI half - the one that reads and selects (KIDMCPPathPoints.h).
	InterfacePtr<IKIDMCPUiReader> ui(GetExecutionContextSession(), UseDefaultIID());
	if (ui == nil)
	{
		why = kNoUiHalf;
		return false;
	}
	std::vector<UID> items;
	std::vector<int32> paths, points;
	if (!ui->PathPointSelection(db, items, paths, points, why))
		return false;
	for (size_t i = 0; i < items.size() && i < paths.size() && i < points.size(); ++i)
	{
		Anchor a;
		a.item = items[i];
		a.path = paths[i];
		a.point = points[i];
		out.push_back(a);
	}
	return true;
}

// Selects these anchors (mode as IKIDMCPUiReader::SelectPathPoints takes it: 0 replace, 1 add, 2 take away).
bool Select(IDataBase* db, const std::vector<Anchor>& anchors, int32 mode, std::string& why)
{
	InterfacePtr<IKIDMCPUiReader> ui(GetExecutionContextSession(), UseDefaultIID());
	if (ui == nil)
	{
		why = kNoUiHalf;
		return false;
	}
	std::vector<UID> items;
	std::vector<int32> paths, points;
	for (size_t i = 0; i < anchors.size(); ++i)
	{
		items.push_back(anchors[i].item);
		paths.push_back(anchors[i].path);
		points.push_back(anchors[i].point);
	}
	return ui->SelectPathPoints(db, items, paths, points, mode, why);
}

} // namespace


ErrorCode KIDMCPPathPoints::AccessSelectedPoints(IScriptRequestData* data, IScript* script, std::string& why)
{
	Utils<IPathPointScriptUtils> pathUtils;
	if (!pathUtils.Exists())
	{
		why = "InDesign's path point scripting could not be had";
		return kFailure;
	}
	if (data->IsPropertyPut())
	{
		// Written: these points' anchors are the selection - every one of the same document, the front one (the UI half says so).
		ScriptData value;
		ScriptListData given;
		if (data->ExtractRequestData(p_KIDMCPSelectedPathPoints, value) != kSuccess || value.GetList(given) != kSuccess)
		{
			why = "give an array of PathPoints (polygon.paths[0].pathPoints[1], ...) - [] leaves no point selected";
			return kInvalidParameterError;
		}
		IDataBase* db = nil;
		std::vector<Anchor> anchors;
		for (size_t i = 0; i < given.size(); ++i)
		{
			InterfacePtr<IScript> one(given[i].GetType() == ScriptData::s_object ? given[i].QueryObject() : nil);
			IDataBase* itsDb = nil;
			Anchor a;
			if (!AnchorOf(data, one, itsDb, a))
			{
				why = "each one a PathPoint (polygon.paths[0].pathPoints[1]) - the one at " + std::to_string(i) + " (from 0) is not";
				return kInvalidParameterError;
			}
			if (db != nil && itsDb != db)
			{
				why = "the points are all of one document's items - the one at " + std::to_string(i) + " (from 0) is another's";
				return kInvalidParameterError;
			}
			db = itsDb;
			anchors.push_back(a);
		}
		if (db == nil)
		{
			// [] - none: the front document's points let go. No layout selection to ask, or none selected: nothing to let go.
			std::vector<Anchor> now;
			if (!Selected(db, now, why) || now.empty())
			{
				why.clear();
				return kSuccess;
			}
		}
		return Select(db, anchors, 0, why) ? kSuccess : kFailure;
	}

	IDataBase* db = nil;
	std::vector<Anchor> anchors;
	// No layout selection to ask (no document window in front, or no UI half): none selected - an empty answer, not an error, as
	// document.kesSelectedLinks gives (measured 2026-11-08: thrown, it stopped a script that only looked).
	if (!Selected(db, anchors, why))
	{
		why.clear();
		anchors.clear();
	}
	ScriptListData list;
	for (size_t i = 0; i < anchors.size() && db != nil; ++i)
	{
		InterfacePtr<IScript> item(UIDRef(db, anchors[i].item), UseDefaultIID());
		InterfacePtr<IScript> path(item != nil ? pathUtils->QueryNthPath(data, item, anchors[i].path) : nil);
		InterfacePtr<IScript> point(path != nil ? pathUtils->QueryNthPoint(data, path, anchors[i].point) : nil);
		if (point != nil)
			list.push_back(ScriptData(point));
	}
	data->AppendReturnData(script, ScriptID(p_KIDMCPSelectedPathPoints), ScriptData(list));
	return kSuccess;
}


ErrorCode KIDMCPPathPoints::AccessPointSelected(IScriptRequestData* data, IScript* script, std::string& why)
{
	IDataBase* db = nil;
	Anchor me;
	if (!AnchorOf(data, script, db, me))
	{
		why = "kesSelected is a PathPoint's (polygon.paths[0].pathPoints[1])";
		return kFailure;
	}
	if (data->IsPropertyPut())
	{
		ScriptData value;
		bool16 on = kFalse;
		if (data->ExtractRequestData(p_KIDMCPPathPointSelected, value) != kSuccess || value.GetBoolean(&on) != kSuccess)
		{
			why = "kesSelected is true or false";
			return kInvalidParameterError;
		}
		return Select(db, std::vector<Anchor>(1, me), on ? 1 : 2, why) ? kSuccess : kFailure;
	}
	IDataBase* selectedDb = nil;
	std::vector<Anchor> anchors;
	bool selected = false;
	// No layout selection to ask (no layout window in front): not selected - as kesSelectedLinks answers none, not an error.
	if (Selected(selectedDb, anchors, why) && selectedDb == db)
	{
		for (size_t i = 0; i < anchors.size() && !selected; ++i)
			selected = (anchors[i].item == me.item && anchors[i].path == me.path && anchors[i].point == me.point);
	}
	why.clear();
	ScriptData out;
	out.SetBoolean(selected ? kTrue : kFalse);
	data->AppendReturnData(script, ScriptID(p_KIDMCPPathPointSelected), out);
	return kSuccess;
}

// End, KIDMCPPathPoints.cpp.
