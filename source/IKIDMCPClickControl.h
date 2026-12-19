//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a person's double click and middle click on the layout, handed from the UI half to the model
//  half (2026-12-11): the events kesAfterDoubleClick / kesAfterMiddleClick and app.kesLastClick (KIDMCPClickEvents.cpp).
//
//  THE UI HALF HEARS, THIS HALF TELLS. The click is an event of the UI's (ui/KIDMCPUIClicks.cpp - an IEventWatcher of the
//   application's event dispatcher); where it fell is read there, at the click, by the same reading as app.kesPointer
//   (IKIDMCPUiReader). The script event is the model's, told at the top of the event loop. Reached like the other model halves:
//   CreateObject2<IKIDMCPClickControl>(kKIDMCPClickControlBoss), UI -> model only.
//  APPEND ONLY: the UI half calls these through the vtable.
//
//========================================================================================

#ifndef __IKIDMCPClickControl_h__
#define __IKIDMCPClickControl_h__

#include "IPMUnknown.h"
#include "KIDMCPID.h"
#include <string>

class IDataBase;

/** A person's double click and middle click on the layout, for the model half to tell. Main thread only. */
class IKIDMCPClickControl : public IPMUnknown
{
public:
	enum { kDefaultIID = IID_IKIDMCPCLICKCONTROL };

	/** Whether a script listens on the application for that event now - asked before the click is read, so a click nobody
		listens for costs this and nothing more.
		@param middle IN kesAfterMiddleClick, else kesAfterDoubleClick. */
	virtual bool16 Wanted(bool16 middle) const = 0;

	/** A click on the layout: kept, and told at the next idle at the top of the event loop.
		@param db IN the document, one open now. @param page IN the page under the point (over the pasteboard, the nearest).
		@param x IN @param y IN from that page's top-left, in pasteboard points.
		@param item IN the frontmost page item there, the innermost; kInvalidUID for none.
		@param middle IN a middle click, else a double click.
		@param keys IN "shift", "ctrl" and "alt" as held at the click, joined by "+" in that order; "" for none.
		@param clickMs IN when the click was made, GetTickCount's milliseconds (IEvent::GetTime) - a click made while a listener
		       of these events ran waited in the queue until it ended, and is not told. */
	virtual void Clicked(IDataBase* db, UID page, PMReal x, PMReal y, UID item, bool16 middle, const std::string& keys,
						 uint32 clickMs) = 0;
};

#endif // __IKIDMCPClickControl_h__

// End, IKIDMCPClickControl.h.
