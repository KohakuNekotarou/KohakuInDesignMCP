//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the person's recent actions for scripts (2026-12-13). See KIDMCPRecentActions.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "ICallbackTimer.h"			// the dispatch at the next idle (memory icallbacktimer)
#include "IIdleTask.h"				// kEndOfTime - what a one-shot callback MUST return
#include "IScript.h"
#include "IScriptEventTarget.h"
#include "IScriptMutationData.h"	// InitMutationEventCallback - the event is InDesign's own MutationEvent
#include "IScriptRequestData.h"
#include "IScriptUtils.h"			// QueryApplicationScript - the event's target
#include "ISession.h"

// General includes:
#include "CmdUtils.h"				// ProcessScheduledCmds - what a listener asked for, done before the next event
#include "CreateObject.h"			// ::CreateObject - the timer
#include "ErrorUtils.h"
#include "ScriptData.h"
#include "ScriptingID.h"			// kInvalidParameterError
#include "ShuksanID.h"				// kCallbackTimerBoss, IID_ICALLBACKTIMER
#include "Utils.h"
#include <string>
#include <vector>

// Project includes:
#include "IKIDMCPRepeatControl.h"	// IsOn - the switch's kept state
#include "IKIDMCPUiReader.h"		// RecentActions / RepeatRecentAction / WatchActions - the recording is the UI half's
#include "KIDMCPCommandEvents.h"	// AtTheTop / Quitting - the command event's, shared
#include "KIDMCPCrossing.h"			// DispatchScope - a dispatch counted as a call is
#include "KIDMCPID.h"
#include "KIDMCPRecentActions.h"
#include "KIDMCPScriptingDefs.h"

namespace
{
bool				gWanted = false;		///< a change waits to be told
bool				gDispatching = false;	///< a listener of the event may be running
ICallbackTimer*		gTimer = nil;
const uint32		kLaterMs = 150;			///< not at the top yet: looked at again this much later

PMString EventType()
{
	PMString type("kesAfterRecentActionsChange");
	type.SetTranslatable(kFalse);
	return type;
}

/** The application's scripting object as an event target; nil when there is none. */
IScriptEventTarget* QueryTarget()
{
	Utils<IScriptUtils> utils;
	InterfacePtr<IScript> application(utils.Exists() ? utils->QueryApplicationScript() : nil);
	InterfacePtr<IScriptEventTarget> target(application, UseDefaultIID());
	return target.forget();
}

bool Listened()
{
	InterfacePtr<IScriptEventTarget> target(QueryTarget());
	return target != nil && target->WillTriggerEventListeners(EventType(), kFalse) != kFalse;
}

ScriptData Words(const std::string& utf8)
{
	PMString words;
	words.SetUTF8String(utf8);
	words.SetTranslatable(kFalse);
	ScriptData out;
	out.SetPMString(words);
	return out;
}

void Book(uint32 msecs);

void Dispatch()
{
	if (!gWanted)
		return;
	gWanted = false;
	InterfacePtr<IScriptEventTarget> target(QueryTarget());
	// Nobody listening any more (taken off since the change): nothing told.
	if (target == nil || !target->WillTriggerEventListeners(EventType(), kFalse))
		return;
	// COUNTED AS A CALL IS (KIDMCPCrossing::DispatchScope - the command event's reason): a listener that throws has InDesign show
	//  its warning inside this dispatch, and a call run inside that dialog must not close a document under the event.
	KIDMCPCrossing::DispatchScope scope("a kesAfterRecentActionsChange listener");
	gDispatching = true;
	const ErrorCode before = ErrorUtils::PMGetGlobalErrorCode();
	ScriptID prop(p_KIDMCPRecentActions);
	target->DispatchScriptEvent(kKIDMCPAfterRecentActionsChangeEventScriptElement, &IScriptMutationData::InitMutationEventCallback,
								&prop);
	// NOTHING A LISTENER LEFT STANDS: DispatchScriptEvent says a cancel or an error only through the global error code, and one
	//  left set rolls back the next command sequence.
	if (ErrorUtils::PMGetGlobalErrorCode() != before)
		ErrorUtils::PMSetGlobalErrorCode(before);
	// WHAT THE LISTENER ASKED FOR IS DONE BEFORE THE NEXT EVENT - only with no error set.
	if (before == kSuccess && ErrorUtils::PMGetGlobalErrorCode() == kSuccess)
	{
		CmdUtils::ProcessScheduledCmds();
		if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);
	}
	gDispatching = false;
	// A change the listener made (kesRepeatAction called from it) is told once more, at the next idle.
	if (gWanted)
		Book(0);
}

/** MUST RETURN kEndOfTime (a one-shot - memory icallbacktimer). */
uint32 Fired(void* /*refPtr*/)
{
	ICallbackTimer* const fired = gTimer;
	gTimer = nil;
	if (fired != nil)
		fired->Release();
	try
	{
		if (KIDMCPCommandEvents::Quitting())
		{
			gWanted = false;
			return IIdleTask::kEndOfTime;
		}
		if (gDispatching || !KIDMCPCommandEvents::AtTheTop())
		{
			Book(kLaterMs);
			return IIdleTask::kEndOfTime;
		}
		Dispatch();
	}
	catch (...)
	{
		gDispatching = false;
	}
	return IIdleTask::kEndOfTime;
}

void Book(uint32 msecs)
{
	if (gTimer != nil)
		return;
	gTimer = (ICallbackTimer*)::CreateObject(kCallbackTimerBoss, IID_ICALLBACKTIMER);
	if (gTimer != nil)
		gTimer->StartTimer(Fired, msecs, nil);	// 0 = the very next idle
}

/** The UI half's reader on the session; nil without it (InDesign without its user interface, or KohakuMCPforInDesignUI not loaded). */
IKIDMCPUiReader* QueryUi()
{
	InterfacePtr<IKIDMCPUiReader> ui(GetExecutionContextSession(), UseDefaultIID());
	return ui.forget();
}

bool WatchIsOn()
{
	InterfacePtr<IKIDMCPRepeatControl> control((IKIDMCPRepeatControl*)::CreateObject(kKIDMCPRepeatControlBoss,
		IKIDMCPRepeatControl::kDefaultIID));
	return control != nil && control->IsOn() != kFalse;
}

/** app.kesRecentActions: [name, kind, enabled, shortcut, number] each, newest first; empty while off or without the UI half. */
ScriptData RecentList()
{
	ScriptListData list;
	InterfacePtr<IKIDMCPUiReader> ui(QueryUi());
	std::vector<KIDMCPRecentAction> rows;
	if (ui != nil)
		ui->RecentActions(rows);
	for (size_t i = 0; i < rows.size(); ++i)
	{
		ScriptListData row;
		row.push_back(Words(rows[i].fName));
		row.push_back(Words(rows[i].fKind));
		ScriptData enabled;
		enabled.SetBoolean(rows[i].fEnabled ? kTrue : kFalse);
		row.push_back(enabled);
		row.push_back(Words(rows[i].fShortcut));
		ScriptData number;
		number.SetInt32(rows[i].fNumber);
		row.push_back(number);
		list.push_back(ScriptData(row));
	}
	return ScriptData(list);
}
}	// anonymous namespace


void KIDMCPRecentActions::Changed()
{
	if (KIDMCPCommandEvents::Quitting())
		return;
	if (!gDispatching && !Listened())
		return;		// nobody listening: no timer (a listener added later reads the list as it is)
	gWanted = true;
	if (!gDispatching)
		Book(0);
}

ErrorCode KIDMCPRecentActions::Access(ScriptID propID, IScriptRequestData* data, IScript* script, std::string& why)
{
	if (propID.Get() == p_KIDMCPRecentActions)
	{
		if (!data->IsPropertyGet())
			return kFailure;
		data->AppendReturnData(script, propID, RecentList());
		return kSuccess;
	}

	// app.kesWatchActions
	if (data->IsPropertyGet())
	{
		ScriptData out;
		out.SetBoolean(WatchIsOn() ? kTrue : kFalse);
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	ScriptData value;
	bool16 on = kFalse;
	if (data->ExtractRequestData(propID, value) != kSuccess || value.GetBoolean(&on) != kSuccess)
	{
		why = "give true to have the person's actions recorded (app.kesRecentActions), false to stop and forget them";
		return kInvalidParameterError;
	}
	InterfacePtr<IKIDMCPUiReader> ui(QueryUi());
	if (ui == nil)
	{
		why = "the person's actions are heard by KIDMCP's user-interface half (KohakuMCPforInDesignUI), and it is not here";
		return kFailure;
	}
	return ui->WatchActions(on != kFalse, why) ? kSuccess : kFailure;
}

ErrorCode KIDMCPRecentActions::Repeat(IScriptRequestData* data, IScript* script, std::string& why)
{
	int32 number = 0;		// left out: the newest
	ScriptData given;
	if (data->ExtractRequestData(p_KIDMCPNoteNumber, given) == kSuccess && given.GetType() != ScriptData::s_empty)
	{
		PMReal real = 0;
		const bool whole = (given.GetInt32(&number) == kSuccess)
			|| (given.GetPMReal(&real) == kSuccess && real == ::Round(real) && real > -2.0e9 && real < 2.0e9
				&& (number = ::ToInt32(real), true));
		if (!whole)
		{
			why = "give the number a row of app.kesRecentActions ends with, or leave it out for the newest";
			return kInvalidParameterError;
		}
	}
	bool done = false;
	InterfacePtr<IKIDMCPUiReader> ui(QueryUi());
	if (ui != nil && number >= 0)
	{
		std::string notDone;		// why it was not done - a false, not an error
		done = ui->RepeatRecentAction(number, notDone);
	}
	ScriptData out;
	out.SetBoolean(done ? kTrue : kFalse);
	data->AppendReturnData(script, ScriptID(e_KIDMCPRepeatAction), out);
	return kSuccess;
}

void KIDMCPRecentActions::Shutdown()
{
	if (gTimer != nil)
	{
		gTimer->StopTimer();
		gTimer->Release();
		gTimer = nil;
	}
	gWanted = false;
	gDispatching = false;
}

// End, KIDMCPRecentActions.cpp.
