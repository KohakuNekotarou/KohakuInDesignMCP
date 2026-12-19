//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the click events (2026-12-11). See KIDMCPClickEvents.h and IKIDMCPClickControl.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IApplication.h"			// QueryDocumentList - a click's document is one open now
#include "ICallbackTimer.h"			// the dispatch at the next idle (memory icallbacktimer)
#include "IDataBase.h"
#include "IDocument.h"
#include "IDocumentList.h"
#include "IIdleTask.h"				// kEndOfTime - what a one-shot callback MUST return
#include "IScript.h"
#include "IScriptEventTarget.h"
#include "IScriptMutationData.h"	// InitMutationEventCallback - the event is InDesign's own MutationEvent
#include "IScriptRequestData.h"
#include "IScriptUtils.h"			// QueryApplicationScript - the events' target
#include "ISession.h"

// General includes:
#include "CmdUtils.h"				// ProcessScheduledCmds - what a listener asked for, done before the next event
#include "CPMUnknown.h"
#include "CreateObject.h"			// ::CreateObject - the timer
#include "ErrorUtils.h"
#include "PersistUtils.h"			// ::GetDataBase
#include "ScriptData.h"
#include "ShuksanID.h"				// kCallbackTimerBoss, IID_ICALLBACKTIMER
#include "Utils.h"
#include <algorithm>
#include <string>
#include <vector>

// Project includes:
#include "IKIDMCPClickControl.h"
#include "KIDMCPClickEvents.h"
#include "KIDMCPCommandEvents.h"	// AtTheTop / Quitting - the command event's, shared
#include "KIDMCPCrossing.h"			// DispatchScope - a dispatch counted as a call is
#include "KIDMCPID.h"
#include "KIDMCPScriptingDefs.h"

namespace
{
/** One click: waiting to be told, being told, or the last told. fDb nil once its document closed (Forget). */
struct Click
{
	IDataBase*	fDb = nil;
	UID			fPage = kInvalidUID;
	PMReal		fX = 0;
	PMReal		fY = 0;
	UID			fItem = kInvalidUID;
	bool		fMiddle = false;
	std::string	fKeys;
};

std::vector<Click>	gPending;				///< waiting for the top of the event loop - at most one of each kind
std::vector<Click>	gNow;					///< being told by Dispatch
Click				gLast;					///< app.kesLastClick, when gHasLast
bool				gHasLast = false;
bool				gDispatching = false;	///< a listener of these events may be running
bool				gEnded = false;			///< a dispatch has ended, at gEndMs
uint32				gEndMs = 0;
ICallbackTimer*		gTimer = nil;
const uint32		kLaterMs = 150;			///< not at the top yet: looked at again this much later

/** The type addEventListener takes. */
PMString TypeOf(bool middle)
{
	PMString type(middle ? "kesAfterMiddleClick" : "kesAfterDoubleClick");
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

bool Listened(bool middle)
{
	InterfacePtr<IScriptEventTarget> target(QueryTarget());
	return target != nil && target->WillTriggerEventListeners(TypeOf(middle), kFalse) != kFalse;
}

/** db is an open document's - a pointer the UI half held from a press to its release is compared, never read. */
bool IsOpen(IDataBase* db)
{
	ISession* const session = GetExecutionContextSession();
	InterfacePtr<IApplication> application((session != nil) ? session->QueryApplication() : nil);
	InterfacePtr<IDocumentList> documents((application != nil) ? application->QueryDocumentList() : nil);
	const int32 count = (documents != nil) ? documents->GetDocCount() : 0;
	for (int32 i = 0; i < count; ++i)
	{
		IDocument* const document = documents->GetNthDoc(i);
		if (document != nil && ::GetDataBase(document) == db)
			return true;
	}
	return false;
}

ScriptData ObjectOf(IDataBase* db, UID uid)
{
	if (db == nil || uid == kInvalidUID || !db->IsValidUID(uid))
		return ScriptData((IScript*) nil);
	InterfacePtr<IScript> script(UIDRef(db, uid), UseDefaultIID());
	return ScriptData(script);
}

ScriptData Words(const char* text)
{
	PMString words(text);
	words.SetTranslatable(kFalse);
	ScriptData out;
	out.SetPMString(words);
	return out;
}

void Book(uint32 msecs);

void Dispatch()
{
	if (gPending.empty())
		return;
	gNow.swap(gPending);
	// COUNTED AS A CALL IS (KIDMCPCrossing::DispatchScope - the command event's reason): a listener that throws has InDesign show
	//  its warning inside this dispatch, and a call run inside that dialog must not close a document under the event.
	KIDMCPCrossing::DispatchScope scope("a kesAfterDoubleClick or kesAfterMiddleClick listener");
	gDispatching = true;
	for (size_t i = 0; i < gNow.size(); ++i)
	{
		if (gNow[i].fDb == nil)
			continue;		// its document closed before it was told (Forget - a listener of the one before closed it)
		const Click click = gNow[i];
		InterfacePtr<IScriptEventTarget> target(QueryTarget());
		// Nobody listening any more (a listener taken off since the click): not told, and not kept as the last.
		if (target == nil || !target->WillTriggerEventListeners(TypeOf(click.fMiddle), kFalse))
			continue;
		gLast = click;
		gHasLast = true;
		const ErrorCode before = ErrorUtils::PMGetGlobalErrorCode();
		ScriptID prop(p_KIDMCPLastClick);
		target->DispatchScriptEvent(click.fMiddle ? kKIDMCPAfterMiddleClickEventScriptElement : kKIDMCPAfterDoubleClickEventScriptElement,
									&IScriptMutationData::InitMutationEventCallback, &prop);
		// NOTHING A LISTENER LEFT STANDS: DispatchScriptEvent says a cancel or an error only through the global error code, and
		//  one left set rolls back the next command sequence.
		if (ErrorUtils::PMGetGlobalErrorCode() != before)
			ErrorUtils::PMSetGlobalErrorCode(before);
		// WHAT THE LISTENER ASKED FOR IS DONE BEFORE THE NEXT EVENT - a close of a document is put off until the event is over.
		//  Only with no error set: a command run under one ends in a protective
		//  shutdown.
		if (before == kSuccess && ErrorUtils::PMGetGlobalErrorCode() == kSuccess)
		{
			CmdUtils::ProcessScheduledCmds();
			if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
				ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		}
	}
	gNow.clear();
	gDispatching = false;
	gEndMs = ::GetTickCount();
	gEnded = true;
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
			return IIdleTask::kEndOfTime;
		if (!KIDMCPCommandEvents::AtTheTop())
		{
			Book(kLaterMs);
			return IIdleTask::kEndOfTime;
		}
		Dispatch();
	}
	catch (...)
	{
		gNow.clear();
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
}

bool KIDMCPClickEvents::Wanted(bool middle)
{
	if (gDispatching || KIDMCPCommandEvents::Quitting())
		return false;
	return Listened(middle);
}

void KIDMCPClickEvents::Clicked(IDataBase* db, UID page, PMReal x, PMReal y, UID item, bool middle, const std::string& keys, uint32 clickMs)
{
	// Made while a listener ran: inside it (a loop of its own - an alert), or queued behind it and made before it ended.
	if (gDispatching)
		return;
	if (gEnded && clickMs != 0 && static_cast<int32>(clickMs - gEndMs) < 0)
		return;
	if (db == nil || page == kInvalidUID || KIDMCPCommandEvents::Quitting() || !IsOpen(db))
		return;
	for (size_t i = 0; i < gPending.size(); ++i)
		if (gPending[i].fMiddle == middle)
			return;		// one of each kind while InDesign is busy: the first
	Click click;
	click.fDb = db;
	click.fPage = page;
	click.fX = x;
	click.fY = y;
	click.fItem = item;
	click.fMiddle = middle;
	click.fKeys = keys;
	gPending.push_back(click);
	Book(0);
}

void KIDMCPClickEvents::LastClick(IScriptRequestData* data, ScriptData& out)
{
	ScriptListData list;
	if (gHasLast && gLast.fDb != nil)
	{
		IDataBase* const db = gLast.fDb;
		const bool pageAlive = db->IsValidUID(gLast.fPage);
		list.push_back(ObjectOf(db, gLast.fPage));
		// X AND Y IN THE SCRIPT'S UNITS, as app.kesPointer gives them (ScriptData::SetUnit against the page); pasteboard points,
		//  to a thousandth, when the page has gone.
		ScriptData sx, sy;
		bool inUnits = false;
		if (pageAlive && data != nil)
		{
			InterfacePtr<IScript> pageScript(UIDRef(db, gLast.fPage), UseDefaultIID());
			if (pageScript != nil)
			{
				sx.SetUnit(gLast.fX, ScriptData::kXCoordinate, pageScript, data->GetRequestContext());
				sy.SetUnit(gLast.fY, ScriptData::kYCoordinate, pageScript, data->GetRequestContext());
				inUnits = true;
			}
		}
		if (!inUnits)
		{
			sx.SetPMReal(::Round(gLast.fX * 1000) / 1000);
			sy.SetPMReal(::Round(gLast.fY * 1000) / 1000);
		}
		list.push_back(sx);
		list.push_back(sy);
		list.push_back(ObjectOf(db, gLast.fItem));
		list.push_back(Words(gLast.fMiddle ? "middle" : "double"));
		list.push_back(Words(gLast.fKeys.c_str()));
	}
	out = ScriptData(list);
}

void KIDMCPClickEvents::Forget(IDataBase* db)
{
	if (db == nil)
		return;
	gPending.erase(std::remove_if(gPending.begin(), gPending.end(), [db](const Click& c) { return c.fDb == db; }), gPending.end());
	for (size_t i = 0; i < gNow.size(); ++i)
		if (gNow[i].fDb == db)
			gNow[i].fDb = nil;		// Dispatch is going through gNow: marked, not erased
	if (gHasLast && gLast.fDb == db)
	{
		gHasLast = false;
		gLast = Click();
	}
}

void KIDMCPClickEvents::Shutdown()
{
	if (gTimer != nil)
	{
		gTimer->StopTimer();
		gTimer->Release();
		gTimer = nil;
	}
	// Emptied with new values.
	std::vector<Click>().swap(gPending);
	std::vector<Click>().swap(gNow);
	gLast = Click();
	gHasLast = false;
	gDispatching = false;
}

/** IKIDMCPClickControl on kKIDMCPClickControlBoss - the UI half's door. */
class KIDMCPClickControlImpl : public CPMUnknown<IKIDMCPClickControl>
{
public:
	KIDMCPClickControlImpl(IPMUnknown* boss) : CPMUnknown<IKIDMCPClickControl>(boss) {}
	virtual ~KIDMCPClickControlImpl() {}

	virtual bool16 Wanted(bool16 middle) const
	{
		try
		{
			return KIDMCPClickEvents::Wanted(middle != kFalse) ? kTrue : kFalse;
		}
		catch (...)
		{
			return kFalse;
		}
	}

	virtual void Clicked(IDataBase* db, UID page, PMReal x, PMReal y, UID item, bool16 middle, const std::string& keys, uint32 clickMs)
	{
		try
		{
			KIDMCPClickEvents::Clicked(db, page, x, y, item, middle != kFalse, keys, clickMs);
		}
		catch (...)
		{
		}
	}
};

CREATE_PMINTERFACE(KIDMCPClickControlImpl, kKIDMCPClickControlImpl)

// End, KIDMCPClickEvents.cpp.
