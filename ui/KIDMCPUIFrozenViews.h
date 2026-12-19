//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP), the UI half - THE LAYOUT WINDOWS' DRAWING KEPT OFF THE SCREEN while a script's function
//  runs (app.kesWithViewsHeld, 2026-11-28). *Windows only.
//
//  Why Win32. The views held the SDK's way (ILayoutUIUtils::DisableUpdateAllDocumentViews - what InDesign's own trackers
//  do) do not keep everything off the screen: a spread change, a zoom and a scroll InDesign makes on its own still show
//  (measured in another plug-in, where this was first built for InDesign's colour search: 10 steps of 14 moved). So
//  the window itself is told not to draw: each layout window shown (the DroverLord "OS_ViewContainer" an OWL.Document
//  holds - IWindow::GetSysWindow has no handle for a document window) gets WM_SETREDRAW FALSE - its pixels stay as they
//  were - and, thawed, WM_SETREDRAW TRUE and one RedrawWindow of it and its children that asks for a paint and does not
//  paint there (the .cpp says what painting at once did).
//
//  Counted: a freeze inside a freeze thaws with the outer one. On the main thread only - a window of another thread is
//  left as it is - and only a window shown by its own style (WM_SETREDRAW TRUE sets WS_VISIBLE again).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPUIFrozenViews_h__
#define __KIDMCPUIFrozenViews_h__

namespace KIDMCPUIFrozenViews
{
	/** Every layout window's drawing kept off the screen, until the matching Thaw. The windows are the ones open now: a
		window opened inside the freeze draws as usual. And (2026-12-02) where every layout view is looking, kept for the
		matching Thaw (KIDMCPUIViewPlaces::Take). Returns how many are held. */
	int Freeze();

	/** The freeze's matching end: the views its Freeze kept are put back (KIDMCPUIViewPlaces::PutBack - still held, so the
		moves are not seen), and the outermost one lets each window draw again and has it drawn once. Returns how many are
		still held (0 after the outermost). */
	int Thaw();
}

/** (2026-12-02) WHERE THE LAYOUT VIEWS ARE LOOKING, KEPT AND PUT BACK - for the freeze above: a script's function walked
	through pages and zoomed with its views held, and they ended where the function left them (page 8 at 150% of a person
	who was on page 1 at 52%) - the one jump the holding was there to spare them. Built in KIDMCPUIWindows.cpp, from the
	steps layout_windows' remember / recall take (and kept apart from their one slot). Main thread only. */
namespace KIDMCPUIViewPlaces
{
	struct Places;

	/** Every layout view of every open document: its page, zoom and centre. Never nil unless out of memory. */
	Places* Take();

	/** Each view kept that is still open - the same view of the same document - is put back where it was looking; one
		opened since is left. Deletes `kept`. Returns how many were moved. */
	int PutBack(Places* kept);
}

#endif // __KIDMCPUIFrozenViews_h__

// End, KIDMCPUIFrozenViews.h.
