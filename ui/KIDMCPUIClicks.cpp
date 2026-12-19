//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCPUI) - the click events' watcher (2026-12-11): a person's double click and middle click on the
//  layout, heard here and handed to the model half (IKIDMCPClickControl - kesAfterDoubleClick / kesAfterMiddleClick).
//
//  AN IEventWatcher OF THE APPLICATION'S EVENT DISPATCHER: called with each event of the kinds it names BEFORE the event is
//   dispatched, and it eats nothing (the spell panel's DynamicSpellCheckKeyWatcher - open/components/spellpanel). The boss is
//   its own startup service, the spell panel's shape too: the scripts-only edition has no other startup service in this half.
//  WHAT IS A CLICK:
//   - a double click: kDoubleClick after a LEFT press (InDesign makes one of a right button's too; IEvent::LButtonDn is always
//     false on it - so the last press is remembered here). A triple click is a
//     double click and a plain press: told once.
//   - a middle click: kMButtonDn, then kMButtonUp within Windows' drag distance (SM_CXDRAG / SM_CYDRAG) of it; place and keys
//     are the press's. A kDoubleClick after a middle press is a quick second press.
//  WHERE IT FELL is read at the click, before InDesign handles it (a double click with the Hand tool scrolls the view), by
//   app.kesPointer's reading (IKIDMCPUiReader): PointOnLayout when one of InDesign's windows is in front at the point - a
//   person's click - and PointOnLayoutCovered when another application's is (only a posted click comes from there: a test's,
//   with the conversation's window over InDesign), unless InDesign has a panel or a dialog under the point - or, when none of
//   InDesign's windows is found there, unless the point is outside the front layout view's box (a ruler, a scroll bar).
//   Asked of the model first whether anyone listens: a click nobody listens for is read no further.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IApplication.h"
#include "IControlView.h"			// GetFrame / ViewToGlobal - the front layout view's box on the screen
#include "IDocumentPresentation.h"	// a document's window - anything else of InDesign's under the point is no layout
#include "ILayoutUIUtils.h"			// QueryFrontView
#include "IEvent.h"
#include "IEventDispatcher.h"
#include "IEventWatcher.h"
#include "ISession.h"
#include "IStartupShutdownService.h"
#include "IWindow.h"
#include "IWindowUtils.h"			// QueryWindowUnderPoint

// General includes:
#include "CPMUnknown.h"
#include "CreateObject.h"			// CreateObject2 - the model half's door
#include "Utils.h"
#include <cstdlib>
#include <string>

// Project includes:
#include "IKIDMCPClickControl.h"
#include "IKIDMCPUiReader.h"
#include "KIDMCPID.h"
#include "KIDMCPUIID.h"

namespace
{
enum Button { kNoButton, kLeftButton, kRightButton, kMiddleButton };

/** Where a click fell, and - for a middle press waiting for its release - where and when it was pressed. */
struct Place
{
	bool		fHeld = false;
	int32		fX = 0;
	int32		fY = 0;
	IDataBase*	fDb = nil;
	UID			fPage = kInvalidUID;
	PMReal		fPx = 0;
	PMReal		fPy = 0;
	UID			fItem = kInvalidUID;
	std::string	fKeys;
	uint32		fMs = 0;
};

Button			gLastDown = kNoButton;	///< the last press heard - kDoubleClick does not say its button
Place			gMiddle;				///< a middle press on the layout, until its release
IEventWatcher*	gHeld = nil;			///< the watcher registered with the dispatcher, held from Startup to Shutdown

IEventDispatcher::EventTypeList Interest()
{
	IEventDispatcher::EventTypeList interest(IEvent::kLButtonDn, IEvent::kRButtonDn, IEvent::kMButtonDn);
	interest.Add(IEvent::kMButtonUp).Add(IEvent::kDoubleClick);
	return interest;
}

std::string KeysOf(IEvent* e)
{
	std::string keys;
	if (e->ShiftKeyDown())
		keys = "shift";
	if (e->CmdKeyDown())
		keys += keys.empty() ? "ctrl" : "+ctrl";
	if (e->OptionAltKeyDown())
		keys += keys.empty() ? "alt" : "+alt";
	return keys;
}

/** IEvent::GetTime is the message's time in seconds: back to GetTickCount's milliseconds. */
uint32 MsOf(IEvent* e)
{
	const double seconds = ::ToDouble(e->GetTime());
	return (seconds > 0) ? static_cast<uint32>(static_cast<uint64>(seconds * 1000.0 + 0.5)) : 0;
}

/** The front layout view's box on the screen holds (x, y) - the box KIDMCPUIUiReader's ScreenRectOf gives (inspect_ui canvas). */
bool InFrontView(int32 x, int32 y)
{
	Utils<ILayoutUIUtils> layoutUiUtils;
	InterfacePtr<IControlView> view(layoutUiUtils.Exists() ? layoutUiUtils->QueryFrontView() : nil);
	if (view == nil)
		return false;
	const PMRect frame = view->GetFrame();
	const PMRect box = view->ViewToGlobal(PMRect(0, 0, frame.Width(), frame.Height()));
	return x >= ::ToInt32(::Round(box.Left())) && x < ::ToInt32(::Round(box.Right()))
		&& y >= ::ToInt32(::Round(box.Top())) && y < ::ToInt32(::Round(box.Bottom()));
}

/** Where screen (x, y) falls on the layout, read now; false for anything that is not a layout view. */
bool OnLayout(int32 x, int32 y, Place& out)
{
	InterfacePtr<IKIDMCPUiReader> ui(GetExecutionContextSession(), UseDefaultIID());
	if (ui == nil)
		return false;
	POINT point;
	point.x = x;
	point.y = y;
	const HWND front = ::WindowFromPoint(point);
	DWORD frontPid = 0;
	if (front != nil)
		::GetWindowThreadProcessId(front, &frontPid);
	if (front != nil && frontPid == ::GetCurrentProcessId())
		return ui->PointOnLayout(x, y, out.fDb, out.fPage, out.fPx, out.fPy, out.fItem);
	// Another application's window in front: a posted click (a test's, with the conversation's window over InDesign).
	Utils<IWindowUtils> windowUtils;
	GSysPoint global;
	global.x = x;
	global.y = y;
	InterfacePtr<IWindow> window(windowUtils.Exists() ? windowUtils->QueryWindowUnderPoint(global, kFalse) : nil);
	if (window != nil)
	{
		// One of InDesign's found there: a document's window (the reader tells its layout from its rulers), not a panel or a dialog.
		InterfacePtr<IDocumentPresentation> presentation(window, UseDefaultIID());
		if (presentation == nil)
			return false;
	}
	// None found (the other application's hides it from QueryWindowUnderPoint): the reader falls back to the front layout view and
	//  answers ANY point by it, a ruler's and a scroll bar's too (measured 2026-12-11: 8 px above the view, y -28 pt) - so the point
	//  must be inside that view's box.
	else if (!InFrontView(x, y))
		return false;
	return ui->PointOnLayoutCovered(x, y, out.fDb, out.fPage, out.fPx, out.fPy, out.fItem);
}

void DoubleClick(IEvent* e)
{
	InterfacePtr<IKIDMCPClickControl> control(CreateObject2<IKIDMCPClickControl>(kKIDMCPClickControlBoss));
	if (control == nil || !control->Wanted(kFalse))
		return;
	const GSysPoint where = e->GlobalWhere();
	Place at;
	if (!OnLayout(where.x, where.y, at))
		return;
	control->Clicked(at.fDb, at.fPage, at.fPx, at.fPy, at.fItem, kFalse, KeysOf(e), MsOf(e));
}

void MiddleDown(IEvent* e)
{
	gMiddle = Place();
	InterfacePtr<IKIDMCPClickControl> control(CreateObject2<IKIDMCPClickControl>(kKIDMCPClickControlBoss));
	if (control == nil || !control->Wanted(kTrue))
		return;
	const GSysPoint where = e->GlobalWhere();
	Place at;
	if (!OnLayout(where.x, where.y, at))
		return;
	at.fHeld = true;
	at.fX = where.x;
	at.fY = where.y;
	at.fKeys = KeysOf(e);
	at.fMs = MsOf(e);
	gMiddle = at;
}

void MiddleUp(IEvent* e)
{
	if (!gMiddle.fHeld)
		return;
	const Place pressed = gMiddle;
	gMiddle = Place();
	const GSysPoint where = e->GlobalWhere();
	if (std::abs(where.x - pressed.fX) > ::GetSystemMetrics(SM_CXDRAG) || std::abs(where.y - pressed.fY) > ::GetSystemMetrics(SM_CYDRAG))
		return;		// moved further than a click: a drag (a pan)
	InterfacePtr<IKIDMCPClickControl> control(CreateObject2<IKIDMCPClickControl>(kKIDMCPClickControlBoss));
	if (control != nil)
		control->Clicked(pressed.fDb, pressed.fPage, pressed.fPx, pressed.fPy, pressed.fItem, kTrue, pressed.fKeys, pressed.fMs);
}

void Heard(IEvent* e)
{
	switch (e->GetType())
	{
	case IEvent::kLButtonDn:
		gLastDown = kLeftButton;
		gMiddle = Place();
		break;
	case IEvent::kRButtonDn:
		gLastDown = kRightButton;
		gMiddle = Place();
		break;
	case IEvent::kMButtonDn:
		gLastDown = kMiddleButton;
		MiddleDown(e);
		break;
	case IEvent::kMButtonUp:
		MiddleUp(e);
		break;
	case IEvent::kDoubleClick:
		if (gLastDown == kLeftButton)
			DoubleClick(e);
		else if (gLastDown == kMiddleButton)
			MiddleDown(e);		// Windows makes a quick second middle press a double click
		break;
	default:
		break;
	}
}
}

/** IEventWatcher on kKIDMCPUIClickWatchBoss. */
class KIDMCPUIClickWatch : public CPMUnknown<IEventWatcher>
{
public:
	KIDMCPUIClickWatch(IPMUnknown* boss) : CPMUnknown<IEventWatcher>(boss), fWatching(false) {}
	virtual ~KIDMCPUIClickWatch() {}

	virtual IEventDispatcher::EventTypeList WatchEvent(IEvent* e)
	{
		// NOTHING THROWN OUT OF HERE: the dispatcher calls this for every press of every window.
		try
		{
			if (e != nil)
				Heard(e);
		}
		catch (...)
		{
		}
		return Interest();
	}

	virtual void StartWatching()
	{
		if (fWatching)
			return;
		ISession* const session = GetExecutionContextSession();
		InterfacePtr<IApplication> application((session != nil) ? session->QueryApplication() : nil);
		InterfacePtr<IEventDispatcher> dispatcher(application, UseDefaultIID());
		if (dispatcher == nil)
			return;
		dispatcher->AddEventWatcher(this, Interest());
		fWatching = true;
	}

	virtual void StopWatching()
	{
		if (!fWatching)
			return;
		fWatching = false;
		ISession* const session = GetExecutionContextSession();
		InterfacePtr<IApplication> application((session != nil) ? session->QueryApplication() : nil);
		InterfacePtr<IEventDispatcher> dispatcher(application, UseDefaultIID());
		if (dispatcher != nil)
			dispatcher->RemoveEventWatcher(this, IEventDispatcher::EventTypeList());
	}

private:
	bool fWatching;
};

CREATE_PMINTERFACE(KIDMCPUIClickWatch, kKIDMCPUIClickWatchImpl)

/** IStartupShutdownService on the same boss: the watcher registered at startup and taken off at shutdown, held between. */
class KIDMCPUIClickStartup : public CPMUnknown<IStartupShutdownService>
{
public:
	KIDMCPUIClickStartup(IPMUnknown* boss) : CPMUnknown<IStartupShutdownService>(boss) {}
	virtual ~KIDMCPUIClickStartup() {}

	virtual void Startup()
	{
		if (gHeld != nil)
			return;
		InterfacePtr<IEventWatcher> watcher(this, UseDefaultIID());
		if (watcher == nil)
			return;
		watcher->StartWatching();
		gHeld = watcher.forget();
	}

	virtual void Shutdown()
	{
		IEventWatcher* const watcher = gHeld;
		gHeld = nil;
		gMiddle = Place();
		gLastDown = kNoButton;
		if (watcher == nil)
			return;
		watcher->StopWatching();
		watcher->Release();
	}
};

CREATE_PMINTERFACE(KIDMCPUIClickStartup, kKIDMCPUIClickStartupImpl)

// End, KIDMCPUIClicks.cpp.
