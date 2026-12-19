//========================================================================================
//
//  KIDMCPAppWindow.cpp - app.kesWindowBounds / kesWindowState / kesRememberWindowPlace: see KIDMCPAppWindow.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISession.h"
#include "PMReal.h"
#include "ScriptData.h"
#include "ScriptingID.h"			// kInvalidParameterError

#include "IKIDMCPUiReader.h"		// AppWindow / SetAppWindowBounds / SetAppWindowState - the window is the UI half's
#include "KIDMCPAppWindowLabel.h"	// the switch: the application label kesWindowPlace
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPAppWindow.h"

#include <sstream>
#include <string>

namespace
{
const char* const kNoUiHalf = "InDesign's window is its user interface's, and KIDMCP's user-interface half (KohakuMCPforInDesignUI) is not here";

/* The state's enumerator, and back. */
ScriptID StateEnum(int32 state)
{
	return ScriptID(state == kKIDMCPWindowMaximized ? en_KIDMCPWindowStateMaximized
					: state == kKIDMCPWindowMinimized ? en_KIDMCPWindowStateMinimized : en_KIDMCPWindowStateNormal);
}

bool StateOfEnum(const ScriptData& value, int32& state)
{
	ScriptID given;
	if (value.GetEnumeration(&given) != kSuccess)
		return false;
	switch (given.Get())
	{
		case en_KIDMCPWindowStateNormal:		state = kKIDMCPWindowNormal; return true;
		case en_KIDMCPWindowStateMaximized:		state = kKIDMCPWindowMaximized; return true;
		case en_KIDMCPWindowStateMinimized:		state = kKIDMCPWindowMinimized; return true;
		default:								return false;
	}
}

ErrorCode Remember(IScriptRequestData* data, IScript* script, std::string& why)
{
	const std::string label = KIDMCPAppWindowLabel::Read();
	if (data->IsPropertyGet())
	{
		ScriptData out;
		out.SetBoolean(label.empty() ? kFalse : kTrue);
		data->AppendReturnData(script, ScriptID(p_KIDMCPRememberWindowPlace), out);
		return kSuccess;
	}
	ScriptData value;
	bool16 on = kFalse;
	if (data->ExtractRequestData(p_KIDMCPRememberWindowPlace, value) != kSuccess || value.GetBoolean(&on) != kSuccess)
	{
		why = "give true to have InDesign's window come back where it was at the next start, false to forget its place";
		return kInvalidParameterError;
	}
	// True keeps a place already written (the next start still has it); false takes the label away, place and all.
	if ((on != kFalse) == !label.empty())
		return kSuccess;
	if (!KIDMCPAppWindowLabel::Write(on != kFalse ? "on" : ""))
	{
		why = "InDesign did not write the application label kesWindowPlace";
		return kFailure;
	}
	return kSuccess;
}
}	// anonymous namespace


ErrorCode KIDMCPAppWindow::Access(ScriptID propID, IScriptRequestData* data, IScript* script, std::string& why)
{
	if (!data->IsPropertyGet() && !data->IsPropertyPut())
		return kFailure;
	if (propID.Get() == p_KIDMCPRememberWindowPlace)
		return Remember(data, script, why);

	InterfacePtr<IKIDMCPUiReader> ui(GetExecutionContextSession(), UseDefaultIID());
	if (ui == nil)
	{
		why = kNoUiHalf;
		return kFailure;
	}

	if (data->IsPropertyGet())
	{
		int32 left = 0, top = 0, right = 0, bottom = 0, state = kKIDMCPWindowNormal;
		if (!ui->AppWindow(left, top, right, bottom, state, why))
			return kFailure;
		ScriptData out;
		if (propID.Get() == p_KIDMCPWindowState)
			out.SetEnumeration(StateEnum(state));
		else
		{
			const int32 order[4] = { top, left, bottom, right };
			ScriptListData list;
			for (size_t i = 0; i < 4; ++i)
			{
				ScriptData edge;
				edge.SetInt32(order[i]);
				list.push_back(edge);
			}
			out = ScriptData(list);
		}
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}

	ScriptData value;
	if (data->ExtractRequestData(propID, value) != kSuccess)
	{
		why = "no value was given";
		return kInvalidParameterError;
	}
	if (propID.Get() == p_KIDMCPWindowState)
	{
		int32 state = kKIDMCPWindowNormal;
		if (!StateOfEnum(value, state))
		{
			why = "give KesWindowStateKind.KES_NORMAL, KES_MAXIMIZED or KES_MINIMIZED";
			return kInvalidParameterError;
		}
		return ui->SetAppWindowState(state, why) ? kSuccess : kFailure;
	}

	// kesWindowBounds written: four whole numbers, as kesScreenBounds takes them (a number the engine hands over as a real is
	//  rounded), checked here before the UI half moves anything.
	ScriptListData list;
	int32 edge[4] = { 0, 0, 0, 0 };		// top, left, bottom, right
	bool numbers = (value.GetType() == ScriptData::s_list && value.GetList(list) == kSuccess && list.size() == 4);
	for (size_t i = 0; numbers && i < 4; ++i)
	{
		PMReal real = 0;
		if (list[i].GetInt32(&edge[i]) == kSuccess)
			continue;
		numbers = (list[i].GetPMReal(&real) == kSuccess && real > -2.0e9 && real < 2.0e9);
		edge[i] = numbers ? ::ToInt32(::Round(real)) : 0;
	}
	if (!numbers || edge[2] <= edge[0] || edge[3] <= edge[1])
	{
		why = "give [top, left, bottom, right] - four whole numbers in screen pixels, as kesWindowBounds reads them: bottom below top and "
			  "right beyond left";
		return kInvalidParameterError;
	}
	// WITHIN THE SCREENS: each edge within Windows' reach (+-32000 px), at most 32000 wide and high, and some of it on the
	//  screens there are - kesScreenBounds' rule. The UI half also refuses a box between screens (on none of them).
	const int32 screenLeft = ::GetSystemMetrics(SM_XVIRTUALSCREEN), screenTop = ::GetSystemMetrics(SM_YVIRTUALSCREEN);
	const int32 screenRight = screenLeft + ::GetSystemMetrics(SM_CXVIRTUALSCREEN), screenBottom = screenTop + ::GetSystemMetrics(SM_CYVIRTUALSCREEN);
	if (!KIDMCPAppWindowLabel::WithinReach(edge[1], edge[0], edge[3], edge[2])
		|| !(edge[1] < screenRight && edge[3] > screenLeft && edge[0] < screenBottom && edge[2] > screenTop))
	{
		std::ostringstream o;
		o << "give a box within the screens - each edge within +-32000 px, at most 32000 px wide and high, and some of it on the "
			 "screens there are (now " << screenLeft << ", " << screenTop << " to " << screenRight << ", " << screenBottom
		  << " as left, top to right, bottom)";
		why = o.str();
		return kInvalidParameterError;
	}
	return ui->SetAppWindowBounds(edge[1], edge[0], edge[3], edge[2], why) ? kSuccess : kFailure;
}

// End, KIDMCPAppWindow.cpp.
