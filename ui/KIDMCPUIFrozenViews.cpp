//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP), the UI half - the layout windows' drawing kept off the screen. KIDMCPUIFrozenViews.h
//  says why.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPUIFrozenViews.h"

#include <windows.h>

#include <vector>

namespace
{
	int gFreezeDepth = 0;				// the freezes standing - the outermost one freezes and thaws
	std::vector<HWND> gFrozen;			// the windows the outermost freeze told not to draw, not yet thawed
	std::vector<KIDMCPUIViewPlaces::Places*> gPlaces;	// one for each freeze standing: where the views were looking

	bool HasClass(HWND hwnd, const wchar_t* name)
	{
		wchar_t cls[64] = { 0 };
		::GetClassNameW(hwnd, cls, 63);
		return ::wcscmp(cls, name) == 0;
	}

	// A DOCUMENT WINDOW'S LAYOUT WINDOW: the DroverLord "OS_ViewContainer" an OWL.Document holds as its own child (docked
	// or floating).
	BOOL CALLBACK OnChild(HWND hwnd, LPARAM lp)
	{
		if (!HasClass(hwnd, L"OWL.Document"))
			return TRUE;
		for (HWND c = ::GetWindow(hwnd, GW_CHILD); c != nullptr; c = ::GetWindow(c, GW_HWNDNEXT))
		{
			wchar_t title[32] = { 0 };
			::GetWindowTextW(c, title, 31);
			if (HasClass(c, L"DroverLord - Window Class") && ::wcscmp(title, L"OS_ViewContainer") == 0)
				reinterpret_cast<std::vector<HWND>*>(lp)->push_back(c);
		}
		return TRUE;
	}

	BOOL CALLBACK OnTopLevel(HWND hwnd, LPARAM lp)
	{
		DWORD pid = 0;
		::GetWindowThreadProcessId(hwnd, &pid);
		if (pid == ::GetCurrentProcessId())
			::EnumChildWindows(hwnd, OnChild, lp);
		return TRUE;
	}
}	// anonymous namespace

int KIDMCPUIFrozenViews::Freeze()
{
	// Kept at EVERY freeze, the inner ones too: an inner function's moves are put back at its own end.
	gPlaces.push_back(KIDMCPUIViewPlaces::Take());
	if (gFreezeDepth++ > 0)
		return static_cast<int>(gFrozen.size());
	std::vector<HWND> windows;
	::EnumWindows(OnTopLevel, reinterpret_cast<LPARAM>(&windows));
	const DWORD thread = ::GetCurrentThreadId();
	for (size_t i = 0; i < windows.size(); ++i)
	{
		if (::GetWindowThreadProcessId(windows[i], nullptr) != thread)
			continue;
		// ONLY A WINDOW THAT IS SHOWN, by its own style: WM_SETREDRAW TRUE sets WS_VISIBLE again (DefWindowProc) - told to
		// a window that was hidden, the thaw would show it.
		if ((::GetWindowLongW(windows[i], GWL_STYLE) & WS_VISIBLE) == 0)
			continue;
		::SendMessageW(windows[i], WM_SETREDRAW, FALSE, 0);
		gFrozen.push_back(windows[i]);
	}
	return static_cast<int>(gFrozen.size());
}

int KIDMCPUIFrozenViews::Thaw()
{
	if (gFreezeDepth <= 0)
		return 0;
	// PUT BACK WHILE STILL HELD: the page, zoom and scroll go back unseen, and the one draw below shows where they stand.
	if (!gPlaces.empty())
	{
		KIDMCPUIViewPlaces::Places* const kept = gPlaces.back();
		gPlaces.pop_back();
		KIDMCPUIViewPlaces::PutBack(kept);
	}
	if (--gFreezeDepth > 0)
		return static_cast<int>(gFrozen.size());
	std::vector<HWND> frozen;
	frozen.swap(gFrozen);
	const DWORD thread = ::GetCurrentThreadId();
	for (size_t i = 0; i < frozen.size(); ++i)
	{
		// A window gone inside the freeze (its document closed) is left - and a handle given again since to another window
		// is told nothing: the same thread's layout window only.
		if (!::IsWindow(frozen[i]) || ::GetWindowThreadProcessId(frozen[i], nullptr) != thread
			|| !HasClass(frozen[i], L"DroverLord - Window Class"))
			continue;
		::SendMessageW(frozen[i], WM_SETREDRAW, TRUE, 0);
		// ASKED TO DRAW, NOT DRAWN HERE (no RDW_UPDATENOW - measured 2026-11-28): the function had closed the document, and a
		// script's close inside a call from C++ leaves the document half closed until the call ends; drawn at once, its
		// window's rulers read what was gone and InDesign crashed (RULERS.RPLN, access violation). Left to InDesign's own
		// next paint, the window is drawn when the close is done - or is gone.
		::RedrawWindow(frozen[i], nullptr, nullptr, RDW_ERASE | RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN);
	}
	return 0;
}

// End, KIDMCPUIFrozenViews.cpp.
