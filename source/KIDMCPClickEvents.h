//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the click events (2026-12-11): kesAfterDoubleClick and kesAfterMiddleClick on the application,
//  and app.kesLastClick - a person's double click and middle click on the layout, told to a script after InDesign handled them.
//
//  WHAT A SCRIPT GETS: a MutationEvent on the application, event.attributeName kesLastClick, event.attributeValue
//   [page, x, y, item, how, keys] - where the click fell when it was made (the UI half reads it then: a double click with the
//   Hand tool scrolls the view before InDesign is idle again), x and y in the script's units as app.kesPointer has them.
//
//  WHEN: the UI half hands a click here (IKIDMCPClickControl - only when the application has a listener for that event); it is
//   kept and a one-shot timer is booked (0 ms, the next idle). The timer tells it at the top of the event loop only - the
//   command event's AtTheTop: no call of ours, dialog, menu, drag, progress bar or running script - else looks again in 150 ms.
//   While InDesign is busy one click of each kind waits and later ones are dropped (a burst of clicks is told once). A click
//   made while a listener of these events runs is not told: in a loop inside the listener (an alert) it comes while the
//   dispatch runs; queued behind it, it was made before the dispatch ended (its time, IEvent::GetTime, against GetTickCount
//   at the end).
//  A DOCUMENT CLOSING (KIDMCPDocWatch, kBeforeCloseDoc - Forget): its clicks are dropped, app.kesLastClick is [] - a listener
//   that closes the clicked document is told nothing more of it (the command event's way: ProcessScheduledCmds after each
//   listener ends the close it asked for).
//
//========================================================================================

#ifndef __KIDMCPClickEvents_h__
#define __KIDMCPClickEvents_h__

#include <string>

class IDataBase;
class IScriptRequestData;
class ScriptData;

namespace KIDMCPClickEvents
{
	/** IKIDMCPClickControl::Wanted - false while quitting or while a listener of these events runs. */
	bool Wanted(bool middle);

	/** IKIDMCPClickControl::Clicked - kept and the timer booked, or dropped as the head of this file says. */
	void Clicked(IDataBase* db, UID page, PMReal x, PMReal y, UID item, bool middle, const std::string& keys, uint32 clickMs);

	/** app.kesLastClick: [page, x, y, item, how, keys] of the last click told, or an empty array. A page or an item deleted
		since is null. */
	void LastClick(IScriptRequestData* data, ScriptData& out);

	/** A document closing (KIDMCPDocWatch, kBeforeCloseDoc): its clicks dropped, the last click let go if it was its. */
	void Forget(IDataBase* db);

	/** The timer stopped and let go, what is kept dropped - before this DLL goes (the timer holds a function of it). */
	void Shutdown();
}

#endif // __KIDMCPClickEvents_h__

// End, KIDMCPClickEvents.h.
