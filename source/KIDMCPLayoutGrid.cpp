//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  KIDMCPLayoutGrid.cpp - page.kesUseMasterGrid / kesGridStartingPoint: see KIDMCPLayoutGrid.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "ICJKLayoutGridData.h"
#include "ICommand.h"
#include "IScript.h"
#include "IScriptRequestData.h"

// General includes:
#include "CJKGridID.h"			// kSetCJKLayoutGridDataCmdBoss, IID_ICJKLAYOUTGRIDDATA
#include "CmdUtils.h"
#include "ErrorUtils.h"
#include "ScriptData.h"
#include "UIDList.h"

// Project includes:
#include "KIDMCPLayoutGrid.h"
#include "KIDMCPScriptingDefs.h"	// p_KIDMCPUseMasterGrid, p_KIDMCPGridStartingPoint

namespace
{
/* IDML's spellings of the starting points (datatype.rnc's GridStartingPointOptions_EnumValue), in the order of
   ICJKLayoutGridData::GridStartingPoint - kTopOutside to kCenter, which IDML calls CenterCompletely. */
const char* const kStartingPoints[] = { "TopOutside", "TopInside", "BottomOutside", "BottomInside", "CenterVertical", "CenterHorizontal", "CenterCompletely" };
const int32 kStartingPointCount = static_cast<int32>(sizeof(kStartingPoints) / sizeof(kStartingPoints[0]));

std::string AllStartingPoints()
{
	std::string all;
	for (int32 i = 0; i < kStartingPointCount; ++i)
		all += std::string(i == 0 ? "" : (i == kStartingPointCount - 1 ? " or " : ", ")) + kStartingPoints[i];
	return all;
}

std::string U8(const PMString& s)
{
	PMString copy(s);
	copy.SetTranslatable(kFalse);
	return copy.GetUTF8String().c_str();
}
}	// anonymous namespace

ErrorCode KIDMCPLayoutGrid::Access(ScriptID propID, IScriptRequestData* data, IScript* page, std::string& why)
{
	const bool master = (propID.Get() == p_KIDMCPUseMasterGrid);
	// The page's OWN grid data (SnpInspectLayoutGrid.cpp: nil when there is none to report) - not ICJKGridUtils::QueryLayoutGrid,
	// which follows the masters to the grid shown.
	InterfacePtr<ICJKLayoutGridData> grid(page, UseDefaultIID());
	if (grid == nil)
	{
		why = std::string("this page holds no layout grid data of its own, so it has no ") + (master ? "kesUseMasterGrid" : "kesGridStartingPoint");
		return kFailure;
	}
	if (!data->IsPropertyPut())
	{
		ScriptData out;
		if (master)
			out.SetBoolean(grid->GetUseMaster());
		else
		{
			const int32 point = static_cast<int32>(grid->GetGridStartingPoint());
			PMString name((0 <= point && point < kStartingPointCount) ? kStartingPoints[point] : "");
			name.SetTranslatable(kFalse);
			out.SetPMString(name);
		}
		data->AppendReturnData(page, propID, out);
		return kSuccess;
	}

	ScriptData given;
	bool16 useMaster = grid->GetUseMaster();
	ICJKLayoutGridData::GridStartingPoint start = grid->GetGridStartingPoint();
	if (data->ExtractRequestData(propID, given) != kSuccess)
	{
		why = master ? "kesUseMasterGrid is true or false" : "kesGridStartingPoint takes " + AllStartingPoints();
		return kInvalidParameterError;
	}
	if (master)
	{
		if (given.GetType() != ScriptData::s_boolean || given.GetBoolean(&useMaster) != kSuccess)
		{
			why = "kesUseMasterGrid is true or false";
			return kInvalidParameterError;
		}
	}
	else
	{
		PMString text;
		int32 found = -1;
		if (given.GetType() == ScriptData::s_string && given.GetPMString(text) == kSuccess)
		{
			const std::string word = U8(text);
			for (int32 i = 0; i < kStartingPointCount && found < 0; ++i)
				if (word == kStartingPoints[i])
					found = i;
		}
		if (found < 0)
		{
			why = "kesGridStartingPoint takes " + AllStartingPoints() + (text.IsEmpty() ? std::string() : " - \"" + U8(text) + "\" is none of them");
			return kInvalidParameterError;
		}
		start = static_cast<ICJKLayoutGridData::GridStartingPoint>(found);
	}

	// THE COMMAND CARRIES BOTH VALUES (SnpModifyLayoutGrid.cpp sets both on its data): the page's own first, then the one given.
	InterfacePtr<ICommand> cmd(CmdUtils::CreateCommand(kSetCJKLayoutGridDataCmdBoss));
	InterfacePtr<ICJKLayoutGridData> cmdData(cmd, IID_ICJKLAYOUTGRIDDATA);
	if (cmd == nil || cmdData == nil)
	{
		why = "InDesign's command that sets a page's layout grid could not be made";
		return kFailure;
	}
	cmdData->CopyFrom(grid, kFalse);
	cmdData->SetUseMaster(useMaster);
	cmdData->SetGridStartingPoint(start);
	cmd->SetItemList(UIDList(::GetUIDRef(page)));
	if (CmdUtils::ProcessCommand(cmd) != kSuccess)
	{
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		why = "InDesign did not set the page's layout grid";
		return kFailure;
	}
	return kSuccess;
}

// End, KIDMCPLayoutGrid.cpp.
