//========================================================================================
//
//  IKIDMCPActionQuery - reading and firing MENU ACTIONS, which is UI work.
//
//  WHY THIS INTERFACE EXISTS AT ALL, AND IT IS NOT ABOUT TIDINESS. Until 2026-08-29 the model
//  half did this itself, calling IActionManager::UpdateActionStates directly. That call runs the
//  IActionComponent belonging to whichever plug-in owns each action - and action components are UI
//  components. The guide says what happens: "Model plug-ins that attempt to reuse UI
//  implementations" cause "severe runtime problems, including crashes or corrupt documents"
//  (vol1-06, Problems when mixing model and UI). It did. Reading the state of the Character
//  panel's own menu entries took InDesign down six times in one afternoon, and the crash left
//  nothing in the Windows event log because Adobe handles its own crashes.
//
//  WHAT WAS TRIED FIRST AND DID NOT WORK, so that nobody spends the afternoon again:
//  the engine (UXP -> ExtendScript), the volume (one id is enough), the thread (measured: main),
//  the route (HTTP, crossing and a direct in-process call all die), the execution context (a real
//  menu action dies too), and the state list implementation (Adobe's own ActionStateList dies as
//  well - and linking it pulled in WidgetBin.lib, which the guide tells model plug-ins to REMOVE).
//  => The question was never "how do I make this work in the model half". It was "why is it in
//    the model half".
//
//  HOW THE HALVES MEET. The UI half adds an implementation of this interface to kSessionBoss -
//  the one direction the object-model rules allow: "A UI interface implementation can be added to
//  a model boss only via the AddIn directive in a UI plugin resource" (vol1-07, Object-Model
//  Rules). The model half QUERIES for it and must accept nil, which the same guide requires of all
//  model code: "It is critical that you write model code that expects to be able to receive nil
//  pointers if it queries bosses that are provided by a UI plug-in."
//
//  nil IS NOT A FAILURE HERE, IT IS AN ANSWER. It means either the UI half is not installed, or
//  this is a background thread - where there are no menus to ask about in the first place.
//
//  WHICH THREAD ASKS, AND WHY IT MATTERS MORE THAN IT LOOKS (2026-08-29: does
//  the MCP part run on a background thread?). This server has TWO layers:
//    - the HTTP listener and its worker run on BACKGROUND threads, and the tools answered by
//      KIDMCPMcp::HandleWithoutMainThread stay there - list_modal_dialogs, capture, click_widget,
//      send_input. That is exactly why they keep answering while the main thread is stuck.
//    - every other tool is handed across to the MAIN thread by KIDMCPCrossing before it runs.
//      Measured 2026-08-29: the action listing reports thread=main.
//  => THIS INTERFACE CAN ONLY BE QUERIED FROM THE SECOND GROUP. A UI implementation does not
//    exist on a background thread, so asking for it there returns nil - correctly.
//  => AND IT FOLLOWS THAT inspect_ui action='actions' AND invoke_action CAN NEVER BE MOVED TO THE
//    FAST PATH. Whatever the appeal of answering them while the main thread is busy, they reach
//    the application's own action components, and those need the main thread. They are the side
//    that cannot move. (2026-10-08: invoke_action's WAITING did move, to the worker - each of its
//    steps still crosses to the main thread on its own; KIDMCPMcp.cpp, InvokeActionFromWorker.)
//
//========================================================================================

#pragma once
#ifndef __IKIDMCPActionQuery__
#define __IKIDMCPActionQuery__

#include "IPMUnknown.h"
#include "KIDMCPID.h"		// IID_IKIDMCPACTIONQUERY

#include <string>
#include <utility>
#include <vector>

/** Reads and fires menu actions on behalf of the model half, from the UI half where that is
	allowed. Queried from kSessionBoss; nil when the UI plug-in is absent or on a background
	thread.

	THE STRINGS ARE std::string, NOT PMString, and that is deliberate at this boundary: what
	crosses is an ANSWER already formatted for a caller outside InDesign, not a piece of the object
	model. It keeps the translating and the accelerator-stripping on the UI side, where the names
	come from (KIDMCPUIAction.cpp).
*/
class IKIDMCPActionQuery : public IPMUnknown
{
public:
	enum { kDefaultIID = IID_IKIDMCPACTIONQUERY };

	/** Lists the actions in a band of ActionIDs with each one's name, enabled and checked.
		@param lo   first ActionID in the band, inclusive.
		@param hi   last ActionID in the band, inclusive.
		@param out  receives the listing, or the reason there is none.
		@return false when nothing could be read at all, which is different from an empty band.
	*/
	virtual bool List(int32 lo, int32 hi, std::string& out) = 0;

	/** The whole action list as a TABLE OF CONTENTS, grouped by the area each action sits on.

		WHY IT EXISTS: A CALLER WITHOUT THE SOURCE CANNOT FIND AN ActionID AT ALL (2026-09-01):
		a caller of the MCP has no SDK to look one up in. List() above needs a band, and a band is a
		plug-in's PREFIX, which is written in a header. => Until this existed, the only way in was to
		already be inside. Measured the same day: neither IPlugIn nor IPlugInList publishes a
		prefix, and DebugClassUtils::GetPrefix runs the other way (id -> prefix) and is for debug
		builds - so the SDK does not answer it either.

		IT READS NO STATE, WHICH IS WHAT MAKES WALKING ALL OF THEM SAFE. GetNumActions,
		GetNthAction, GetActionName and GetActionArea are all const and none of them reaches
		UpdateActionStates - the call that took InDesign down six times on 2026-08-29 when the
		state of 2,889 actions was read one at a time.
		THE SEVEN MINED IDS ARE STILL SKIPPED. "Reading only the name of 26996-27002 is safe" is a
		 reasonable guess and it has NOT been measured; finding out costs a crash in somebody's
		 working session, so this counts them and says so instead.

		AND THE GROUPING IS THE ANSWER, NOT DECORATION - it is what a caller holding no ids can
		read. List() deliberately does NOT print area as a column, for a measured reason: it is
		translated, and on another plug-in's 35 actions 30 of them said the same word. => THAT IS THE OPPOSITE
		SITUATION AND THE SAME FACT: a column repeating one word 30 times is noise; the same word
		collecting 30 rows into one line is an index. Reading a band and finding a band are
		different questions.
		SO THE NUMBER IS WHAT A CALLER PASSES BACK, NEVER THE NAME. Areas are ordered by their
		 lowest id, which no UI language can move.

		@param areaIndex  -1 for the list of areas; otherwise one area, by the number printed there.
		@param out        receives the answer.
		@return false when the action manager could not be reached, or the index does not exist.
	*/
	virtual bool Index(int32 areaIndex, std::string& out) = 0;

	/** Fires one action by ActionID, and reports its name and state before and after.
		@param actionId which action.
		@param want     0 fires it. 1 fires it only when it reads UNCHECKED (so that it ends up
		                checked); 2 only when it reads CHECKED. A toggle already in the wanted
		                state is left alone and the answer says so - which is what makes "make
		                sure the panel is open" an idempotent request rather than a coin toss.
		@param out      receives what became of it, or why it was refused.
		@return false when it was not fired - including when it was disabled, which is reported
		        rather than treated as an error. "already as wanted" returns TRUE: nothing was
		        fired, and nothing needed to be.
	*/
	virtual bool Invoke(int32 actionId, int32 want, std::string& out) = 0;

	/** Whether one action is enabled RIGHT NOW - the same bit Invoke refuses on, as a bool.

		WHY A SEPARATE CALL RATHER THAN READING INVOKE'S SENTENCE. The caller that wants this is
		 the one deciding whether to WAIT AND TRY AGAIN, and it lives in the model half. Invoke
		 already says "is DISABLED" in prose, and matching that text across the plug-in boundary
		 would make a rename in the UI half silently turn the retry off - a failure with no symptom
		 (the check would go on
		 passing while checking nothing). A bool cannot rot that way.

		AND WHY THE WAITING CANNOT HAPPEN INSIDE Invoke. Action states are recomputed BY THE
		 MAIN THREAD, and Invoke runs on it. A sleep in there would hold the very thread whose work
		 is being waited for, so the state could never change and the retry would be a slower way of
		 getting the same answer. The waiting belongs to the caller's thread, which is why this
		 exists at all.
		 AND THE CALLER'S THREAD MUST NOT BE THE MAIN THREAD EITHER - which until 2026-10-08 it
		  was: invoke_action's handler, the caller, ran there too (the crossing hands the whole call
		  over), so its sleep held the main thread after all (measured: WM_NULL to the main window
		  unanswered for 1,163 ms of a 1,200 ms wait). The waiting is now the worker's, between steps
		  that each cross on their own (KIDMCPMcp.cpp, InvokeActionFromWorker).

		@param actionId which action.
		@param enabled OUT true when it is enabled. Untouched when this returns false.
		@return false when there is no action with that id - which is NOT the same as disabled, and
		        is the case a caller must stop retrying on.
	*/
	virtual bool IsEnabled(int32 actionId, bool& enabled) = 0;

	/** The actions whose NAME holds every one of `words` - ids, names and areas, no state (2026-10-22, proposal 10-18 B:
		another plug-in's Document > Rebuild was found by its band, which a caller without the source does not have, or by
		reading the index area by area).
		THE SAME WALK AS Index - all of them, no state read, the seven mined ids skipped - so asking about every action
		 is as safe here as there. NAMES ARE TRANSLATED: InDesign's own items match in the UI's language (Japanese
		 here), a plug-in's in its own; the answer is for finding the id, which is what is passed on.
		APPENDED LAST, as every new method of this interface is: the model
		 half calls through the vtable, so a method put in the middle would land calls on its neighbour.
		@param words IN one or more words, space separated; case and the accelerator's & do not count.
		@param out   receives the answer.
		@return false when the action manager could not be reached. */
	virtual bool Match(const std::string& words, std::string& out) = 0;

	/** What Show Last Action on Menu Bar heard lately (2026-11-17, the re-check): the last menu items and shortcuts done, newest
		first, each with where it came from (a panel or the menu bar and keys) and what was made of it - recorded in the Last
		column, or why not - and what the column holds now. For "why was this not remembered?", which had no answer short of a
		test build's trace. Reads no action's state.
		APPENDED LAST.
		@param out receives the listing.
		@return false when the UI half could not answer. */
	virtual bool Heard(std::string& out) = 0;

	/** (2026-11-18 - another plug-in's block 4: the ticks of seven toggles read one by one with a script after a restart) Actions by id with
		their state - List's columns, one row each - read in one pass as List reads a band: ids scattered over the bands, no band
		between them read. The seven mined ids are left out and said; an id no action has is said. An id asked twice is listed
		once. APPENDED LAST.
		@param ids IN the ActionIDs, in the order to list them.
		@param out receives the listing.
		@return false when the action manager could not be reached. */
	virtual bool ListIds(const std::vector<int32>& ids, std::string& out) = 0;

	/** (2026-11-25, app.kesPlugInDetails - KIDMCPPlugInManager) Every menu action and every panel by the plug-in that owns it: an
		action's owner is the plug-in of its action component's class (IActionManager::QueryActionComponent, ::GetClass,
		IClassInfo::GetOwnerComponent), a panel's the plug-in of its view's class. Each action as "area > name" (the accelerator's
		& taken out), each panel by its name - InDesign's words, in the UI's language. The seven mined ids are left out; no
		action's state is read. APPENDED LAST.
		@param menus  OUT (owner PluginID, "area > name") for each action.
		@param panels OUT (owner PluginID, name) for each panel.
		@return false when the action manager could not be reached. */
	virtual bool UiByPlugIn(std::vector<std::pair<uint32, std::string>>& menus, std::vector<std::pair<uint32, std::string>>& panels) = 0;
};

#endif // __IKIDMCPActionQuery__

// End, IKIDMCPActionQuery.h.
