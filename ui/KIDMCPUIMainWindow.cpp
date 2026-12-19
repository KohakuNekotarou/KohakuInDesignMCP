//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCPUI) - KIDMCPUIMainWindow.cpp: InDesign's own window (2026-12-11) - read, placed, maximized,
//  minimized and restored for the model half's app.kesWindowBounds / kesWindowState (IKIDMCPUiReader), and its place kept
//  over a restart for app.kesRememberWindowPlace: written to the application label at the quit, put back at the start.
//
//  THE WINDOW: the top-level window of this process whose class is "indesign" - the rule every finder of the main window in
//   KIDMCP keeps (KIDMCPTitle, KIDMCPMcpPing).
//  STATES BY WM_SYSCOMMAND, SENT: SC_MAXIMIZE / SC_MINIMIZE / SC_RESTORE - what the title bar's buttons send, so InDesign
//   handles each as a person's click and records the state (measured 2026-11-22: SetWindowPlacement left InDesign's own
//   record of the state unchanged, and SetWindowPos does not size a maximized window). Sent, not posted: the window is this
//   thread's, so it is handled before the call returns and the answer reads the result.
//  A BOX IS GIVEN TO A NORMAL WINDOW: from maximized or minimized it is restored first. From a minimized window that was
//   maximized, the first SC_RESTORE brings it back maximized (Windows keeps which), so up to two are sent. A box the window
//   cannot have (smaller or larger than it may be) is refused before that, with nothing moved; a placing that does not take
//   puts the window back as it was - its box, then its state - before the refusal.
//  MINIMIZED, THE BOX IS THE ONE IT COMES BACK TO: GetWindowPlacement's normal place, which is in workspace coordinates for a
//   window that is no tool window - moved by the work area's offset on its monitor into screen pixels.
//  THE PLACE OVER A RESTART (app.kesRememberWindowPlace): at the palette manager's shutdown (IPaletteMgrService - InDesign's
//   own Book panel hangs its start and quit off it; the session and the window still stand) the box the window is restored to
//   and whether it was maximized are written to the label (KIDMCPAppWindowLabel.h) when the switch is on. At the start the
//   place is put back once - at the palette manager's start when the window is shown by then, else at the first idle after the
//   start (a lazy startup service) - unless the box is on none of the screens there are then (a monitor taken away), the
//   window was started minimized, or the label holds no place.
//  MAIN THREAD ONLY, as all of the UI half is.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IPaletteMgrService.h"
#include "IStartupShutdownService.h"

// General includes:
#include "CPMUnknown.h"
#include "CServiceProvider.h"
#include "WorkspaceID.h"			// kPaletteMgrService, IID_IPALETTEMGRSERVICE

// Project includes:
#include "IKIDMCPUiReader.h"		// kKIDMCPWindowNormal / Maximized / Minimized
#include "KIDMCPAppWindowLabel.h"	// the label: Read / Write / ParsePlace / FormatPlace / WithinReach
#include "KIDMCPDiag.h"			// KIDMCP_DIAG_FAULT (the test build's switch window-place-fails)
#include "KIDMCPUIID.h"
#include "KIDMCPUIMainWindow.h"

#include <algorithm>
#include <sstream>
#include <string>

namespace
{
/** EnumWindows' callback: the top-level window of this process whose class is "indesign". */
BOOL CALLBACK FindFrame(HWND hwnd, LPARAM param)
{
	DWORD process = 0;
	::GetWindowThreadProcessId(hwnd, &process);
	if (process != ::GetCurrentProcessId())
		return TRUE;
	wchar_t cls[32] = { 0 };
	if (::GetClassNameW(hwnd, cls, 32) == 0 || ::_wcsicmp(cls, L"indesign") != 0)
		return TRUE;
	*reinterpret_cast<HWND*>(param) = hwnd;
	return FALSE;
}

HWND Frame()
{
	HWND frame = nil;
	::EnumWindows(FindFrame, reinterpret_cast<LPARAM>(&frame));
	return frame;
}

int32 StateOf(HWND frame)
{
	return ::IsIconic(frame) ? kKIDMCPWindowMinimized : ::IsZoomed(frame) ? kKIDMCPWindowMaximized : kKIDMCPWindowNormal;
}

const char* StateWord(int32 state)
{
	return state == kKIDMCPWindowMinimized ? "minimized" : state == kKIDMCPWindowMaximized ? "maximized" : "normal";
}

/** The box the window is restored to, in screen pixels, and whether it comes back maximized. */
RECT NormalPlace(HWND frame, bool& maximized)
{
	WINDOWPLACEMENT place = { 0 };
	place.length = sizeof(place);
	::GetWindowPlacement(frame, &place);
	RECT box = place.rcNormalPosition;
	if ((::GetWindowLongPtrW(frame, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) == 0)
	{
		MONITORINFO info = { 0 };
		info.cbSize = sizeof(info);
		const HMONITOR monitor = ::MonitorFromRect(&box, MONITOR_DEFAULTTONEAREST);
		if (monitor != nil && ::GetMonitorInfoW(monitor, &info))
			::OffsetRect(&box, info.rcWork.left - info.rcMonitor.left, info.rcWork.top - info.rcMonitor.top);
	}
	maximized = ::IsIconic(frame) ? (place.flags & WPF_RESTORETOMAXIMIZED) != 0 : ::IsZoomed(frame) != FALSE;
	return box;
}

void SysCommand(HWND frame, WPARAM command)
{
	::SendMessageW(frame, WM_SYSCOMMAND, command, 0);
}

/** Neither maximized nor minimized: SC_RESTORE, twice at most (a minimized window that was maximized comes back maximized). */
void ToNormal(HWND frame)
{
	for (int i = 0; i < 2 && (::IsIconic(frame) || ::IsZoomed(frame)); ++i)
		SysCommand(frame, SC_RESTORE);
}

/** A NORMAL window placed at a box until it stands there, four placings at most.
	FOR A FEW PLACINGS AFTER A RESTORE InDesign HOLDS ITS WINDOW TO ITS OWN RECORD OF THE NORMAL BOX (measured 2026-12-13,
	a probe) - not Windows' placement (a normal box given by SetWindowPlacement was not
	the one SC_RESTORE came back to) nor IWindowSettings' frame (it kept the maximized one throughout). After SC_RESTORE the
	first SetWindowPos kept the old size and the second took; just after the start the first put the window back to the
	record whole (0,0 at 584 x 281 - not even where the window stood), the second kept that size and the third took. Between
	two NORMAL boxes the first took.
	@return true when it stands at the box; else `now` is where it stands, and `windowsRefused` whether SetWindowPos failed. */
bool PlaceAt(HWND frame, const RECT& box, RECT& now, bool& windowsRefused)
{
	windowsRefused = false;
	for (int i = 0; i < 4; ++i)
	{
		if (!::SetWindowPos(frame, nil, box.left, box.top, box.right - box.left, box.bottom - box.top,
				SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE))
		{
			windowsRefused = true;
			break;
		}
		if (::GetWindowRect(frame, &now) && ::EqualRect(&now, &box))
			return true;
	}
	::GetWindowRect(frame, &now);
	return false;
}

/** The window put back as it was before a placing that did not take - `before` is a normal window's box, else the box it
	comes back to, and `wasMaximized` whether it came back maximized: the box first, then the state, by the title bar's own
	requests. @return the words that end the refusal - that it was put back, or where it stands when it could not be. */
std::string PutBack(HWND frame, int32 was, bool wasMaximized, const RECT& before)
{
	if (StateOf(frame) == kKIDMCPWindowNormal)
	{
		RECT now = { 0, 0, 0, 0 };
		bool windowsRefused = false;
		PlaceAt(frame, before, now, windowsRefused);
	}
	if ((was == kKIDMCPWindowMaximized || (was == kKIDMCPWindowMinimized && wasMaximized)) && !::IsZoomed(frame) && !::IsIconic(frame))
		SysCommand(frame, SC_MAXIMIZE);
	if (was == kKIDMCPWindowMinimized && !::IsIconic(frame))
		SysCommand(frame, SC_MINIMIZE);
	bool maximized = false;
	RECT box = { 0, 0, 0, 0 };
	if (StateOf(frame) == kKIDMCPWindowNormal)
		::GetWindowRect(frame, &box);
	else
		box = NormalPlace(frame, maximized);
	if (StateOf(frame) == was && ::EqualRect(&box, &before))
		return " - the window put back as it was";
	std::ostringstream o;
	o << " - and it could not be put back as it was: it is " << StateWord(StateOf(frame)) << ", its box [" << box.top << ", "
	  << box.left << ", " << box.bottom << ", " << box.right << "]";
	return o.str();
}

/** The place put back once a session: true when it is done or there is nothing to do; false to be tried again later (the
	window is not shown yet). */
bool gPlacePutBack = false;

void PutPlaceBack()
{
	if (gPlacePutBack)
		return;
	const HWND frame = Frame();
	if (frame == nil || !::IsWindowVisible(frame))
		return;
	gPlacePutBack = true;
	// Started minimized: left as it was started.
	if (::IsIconic(frame))
		return;
	int32 left = 0, top = 0, right = 0, bottom = 0;
	bool maximized = false;
	if (!KIDMCPAppWindowLabel::ParsePlace(KIDMCPAppWindowLabel::Read(), left, top, right, bottom, maximized)
		|| !KIDMCPAppWindowLabel::WithinReach(left, top, right, bottom))
		return;
	std::string why;
	if (KIDMCPUIMainWindow::SetBounds(left, top, right, bottom, why) && maximized)
		KIDMCPUIMainWindow::SetState(kKIDMCPWindowMaximized, why);
}

/** The place written to the label while the switch is on (the label not empty); not rewritten when it says the same. */
void WritePlace()
{
	const std::string label = KIDMCPAppWindowLabel::Read();
	const HWND frame = Frame();
	if (label.empty() || frame == nil)
		return;
	bool maximized = false;
	const RECT box = NormalPlace(frame, maximized);
	if (!KIDMCPAppWindowLabel::WithinReach(box.left, box.top, box.right, box.bottom))
		return;
	const std::string place = KIDMCPAppWindowLabel::FormatPlace(box.left, box.top, box.right, box.bottom, maximized);
	if (place != label)
		KIDMCPAppWindowLabel::Write(place);
}
}	// anonymous namespace


bool KIDMCPUIMainWindow::Read(int32& left, int32& top, int32& right, int32& bottom, int32& state, std::string& why)
{
	const HWND frame = Frame();
	if (frame == nil)
	{
		why = "InDesign's main window was not found";
		return false;
	}
	RECT box = { 0, 0, 0, 0 };
	state = StateOf(frame);
	if (state == kKIDMCPWindowMinimized)
	{
		bool maximized = false;
		box = NormalPlace(frame, maximized);
	}
	else
		::GetWindowRect(frame, &box);
	left = box.left;
	top = box.top;
	right = box.right;
	bottom = box.bottom;
	return true;
}


bool KIDMCPUIMainWindow::SetBounds(int32 left, int32 top, int32 right, int32 bottom, std::string& why)
{
	const HWND frame = Frame();
	if (frame == nil)
	{
		why = "InDesign's main window was not found";
		return false;
	}
	// A box in the gap between two screens touches the screens' whole rectangle but none of them.
	const RECT box = { left, top, right, bottom };
	if (::MonitorFromRect(&box, MONITOR_DEFAULTTONULL) == nil)
	{
		why = "give a box on one of the screens - this one is on none of them";
		return false;
	}
	// A BOX THE WINDOW CANNOT HAVE IS REFUSED BEFORE ANYTHING MOVES: no smaller and no larger than the window may be
	//  (WM_GETMINMAXINFO, InDesign's answer - 367 x 100 and 10000 x 10000 measured). Windows would size the window to that
	//  anyway, and it would stand at a box other than the one asked. Asked before a maximized window is restored, so that a
	//  refusal leaves it maximized.
	MINMAXINFO limits = {};
	::SendMessageW(frame, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&limits));
	const int32 wide = right - left, high = bottom - top;
	const int32 minWide = std::max<int32>(limits.ptMinTrackSize.x, ::GetSystemMetrics(SM_CXMINTRACK));
	const int32 minHigh = std::max<int32>(limits.ptMinTrackSize.y, ::GetSystemMetrics(SM_CYMINTRACK));
	const int32 maxWide = limits.ptMaxTrackSize.x > 0 ? std::max<int32>(limits.ptMaxTrackSize.x, minWide) : wide;
	const int32 maxHigh = limits.ptMaxTrackSize.y > 0 ? std::max<int32>(limits.ptMaxTrackSize.y, minHigh) : high;
	if (wide < minWide || high < minHigh || wide > maxWide || high > maxHigh)
	{
		const bool tooSmall = wide < minWide || high < minHigh;
		std::ostringstream o;
		o << "give a box at " << (tooSmall ? "least " : "most ") << (tooSmall ? minWide : maxWide) << " x "
		  << (tooSmall ? minHigh : maxHigh) << " px - InDesign's window is no " << (tooSmall ? "smaller" : "larger")
		  << " (this one is " << wide << " x " << high << ")";
		why = o.str();
		return false;
	}
	// Where the window stands before, to put it back if it cannot be placed: a normal window's box on the screen, else the box
	//  it comes back to and whether it comes back maximized.
	const int32 was = StateOf(frame);
	bool wasMaximized = false;
	RECT before = { 0, 0, 0, 0 };
	if (was == kKIDMCPWindowNormal)
		::GetWindowRect(frame, &before);
	else
		before = NormalPlace(frame, wasMaximized);
	ToNormal(frame);
	if (StateOf(frame) != kKIDMCPWindowNormal)
	{
		why = std::string("InDesign's window did not come back from ") + StateWord(StateOf(frame)) + " to be placed";
		if (StateOf(frame) != was)
			why += PutBack(frame, was, wasMaximized, before);
		return false;
	}
	RECT now = { 0, 0, 0, 0 };
	bool windowsRefused = false;
	// The test build's switch window-place-fails: the window placed, then answered as not standing there, so that it is put back.
	if (PlaceAt(frame, box, now, windowsRefused) && !KIDMCP_DIAG_FAULT("window-place-fails"))
		return true;
	std::ostringstream o;
	if (windowsRefused)
		o << "Windows did not place InDesign's window (SetWindowPos)";
	else
		o << "InDesign kept its window at [" << now.top << ", " << now.left << ", " << now.bottom << ", " << now.right
		  << "] after four placings at [" << top << ", " << left << ", " << bottom << ", " << right << "]";
	o << PutBack(frame, was, wasMaximized, before);
	why = o.str();
	return false;
}


bool KIDMCPUIMainWindow::SetState(int32 state, std::string& why)
{
	const HWND frame = Frame();
	if (frame == nil)
	{
		why = "InDesign's main window was not found";
		return false;
	}
	if (state == kKIDMCPWindowMaximized)
	{
		if (StateOf(frame) != kKIDMCPWindowMaximized)
			SysCommand(frame, SC_MAXIMIZE);
	}
	else if (state == kKIDMCPWindowMinimized)
	{
		if (!::IsIconic(frame))
			SysCommand(frame, SC_MINIMIZE);
	}
	else
		ToNormal(frame);
	if (StateOf(frame) != state)
	{
		why = std::string("InDesign's window did not become ") + StateWord(state) + " - it is " + StateWord(StateOf(frame));
		return false;
	}
	return true;
}


//========================================================================================
// The palette manager's start and quit: the place put back, and written.
//========================================================================================

/** Registers kKIDMCPUIMainWindowServiceBoss for kPaletteMgrService. A
	UI service: main-thread only by its base class's answer, so GetThreadingPolicy is not written. */
class KIDMCPUIMainWindowServiceProvider : public CServiceProvider
{
public:
	KIDMCPUIMainWindowServiceProvider(IPMUnknown* boss) : CServiceProvider(boss) {}
	virtual ~KIDMCPUIMainWindowServiceProvider() {}

	virtual ServiceID GetServiceID() { return kPaletteMgrService; }
	virtual bool16 IsDefaultServiceProvider() { return kFalse; }
	virtual InstancePerX GetInstantiationPolicy() { return IK2ServiceProvider::kInstancePerSession; }
	// An internal name, no string-table key.
	virtual void GetName(PMString* pName) { pName->SetCString("KIDMCPUIMainWindowService", PMString::kEncodingASCII); }
};

CREATE_PMINTERFACE(KIDMCPUIMainWindowServiceProvider, kKIDMCPUIMainWindowServiceProviderImpl)

class KIDMCPUIMainWindowService : public CPMUnknown<IPaletteMgrService>
{
public:
	explicit KIDMCPUIMainWindowService(IPMUnknown* boss) : CPMUnknown<IPaletteMgrService>(boss) {}

	// Called again when the palettes are laid out again in a session: the place is put back once (gPlacePutBack).
	virtual void PaletteMgrStarted() { PutPlaceBack(); }

	// "Called as Palette manager is shutting down just before the palettes are closed" (IPaletteMgrService.h): the window and
	//  the session still stand. Also when the palettes close in the middle of a session - the place written then is the
	//  window's place then.
	virtual void PaletteMgrAboutToShutdown() { WritePlace(); }
};

CREATE_PMINTERFACE(KIDMCPUIMainWindowService, kKIDMCPUIMainWindowServiceImpl)

/** The lazy startup service: the first idle after the start, for a window not yet shown at the palette manager's start. */
class KIDMCPUIMainWindowStartup : public CPMUnknown<IStartupShutdownService>
{
public:
	KIDMCPUIMainWindowStartup(IPMUnknown* boss) : CPMUnknown<IStartupShutdownService>(boss) {}
	virtual ~KIDMCPUIMainWindowStartup() {}

	virtual void Startup() { PutPlaceBack(); }
	virtual void Shutdown() {}
};

CREATE_PMINTERFACE(KIDMCPUIMainWindowStartup, kKIDMCPUIMainWindowStartupImpl)

// End, KIDMCPUIMainWindow.cpp.
