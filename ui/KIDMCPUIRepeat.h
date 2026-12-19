//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign UI (KIDMCPUI) - the person's recent actions (2026-11-17; for scripts from 2026-12-13): the person's last
//  menu items and shortcuts, and the last styles they applied, read by a script (app.kesRecentActions) and done again from one
//  (app.kesRepeatAction) - a script given a shortcut, or a palette a script makes.
//
//  OFF UNLESS A SCRIPT TURNED IT ON (app.kesWatchActions; the state is kept by the model half, IKIDMCPRepeatControl, in
//   InDesign's own settings). OFF MEANS NOTHING: no action is watched and nothing is kept.
//  HOW IT HEARS AN ACTION: while on, every action InDesign knows gets kKIDMCPUIRepeatWatchBoss as its kPostNotify
//   (IActionManager::AddAction - ActionDefs.h: called after the action's own component), and KIDMCPUIRepeatWatch.cpp passes
//   each to NoteAction - all but typing and moving about and the scripts' own actions, which are never watched. What may be
//   recorded is KIDMCPUIRepeatRules::Judge: a person's, from the menu bar, a shortcut, a right-click menu's menu-bar item, or one
//   of the panel items allowed (2026-11-17, the re-check) - never while a script runs.
//  HOW IT HEARS A STYLE: the model half records a person's style application from the command that made it and says so on the
//   session (kKIDMCPRepeatChangedMessage); the observer passes it to NoteStyleChanged.
//  DOING IT AGAIN: an action through IActionManager::PerformAction, only while it is enabled (a greyed action is not a no-op
//   - KIDMCPUIAction.cpp's Invoke); a style through the suite the style panels use, on the selection.
//  TELLING SCRIPTS: when the list a script reads changes (Settle), the model half is told (IKIDMCPRepeatControl::RecentChanged)
//   and sends the application's kesAfterRecentActionsChange once InDesign is free.
//  Main thread only, all of it. (the windows
//  before it: 2026-11-17-kidmcp-repeat-last-action-design.md).
//
//========================================================================================

#ifndef __KIDMCPUIRepeat_h__
#define __KIDMCPUIRepeat_h__

#include "ActionID.h"

#include <cstdint>
#include <string>
#include <vector>

class IActionManager;
class IPMUnknown;
class PMString;
struct KIDMCPRecentAction;

namespace KIDMCPUIRepeat
{
	/** The most kept: app.kesRecentActions has this many rows at most. */
	enum { kSlots = 10 };

	/** The UI half's start (KIDMCPUIStartupShutdown): watches the actions when the switch was left on. */
	/** (2026-12-17) Whether an action's state is not to be read: the seven of KIDMCPUIRepeatRules::IsMinedAction and the rest of
		the plug-in that owns them (the Character panel's). Its component is asked its class alone - no state is read. The one
		definition for the UI half (KIDMCPUIAction.cpp too). Main thread. */
	bool IsMinedForState(IActionManager* mgr, int32 id);

	void Startup();

	/** The UI half's end: every watch taken back, the timers stopped. */
	void Shutdown();

	/** Whether the actions are watched (app.kesWatchActions, as this half applied it). */
	bool IsOn();

	/** app.kesWatchActions set: kept by the model half, the actions watched from the next idle on (or no longer), the recent ones
		forgotten at once when off. false, why said, when it could not be kept for the next start (it is turned all the same) or
		InDesign is closing. */
	bool Turn(bool on, std::string& why);

	/** app.kesRecentActions: newest first - its name, kind, whether it can be done now, its shortcut, its number. Empty while off. */
	void Recent(std::vector<KIDMCPRecentAction>& out);

	/** app.kesRepeatAction: the record of that number (0: the newest) done again and moved to the top - false, why said, while
		off, when no record has the number now, or when it cannot be done now. */
	bool RepeatNumber(int32 number, std::string& why);

	/** An action just done (the post-notify's DoAction). Recorded when KIDMCPUIRepeatRules::Judge says so, and kept in the heard
		listing whatever it says. mouseGiven: DoAction's mousePoint was a place - said in the listing only (what each way of
		choosing hands over, measured rather than guessed). */
	void NoteAction(ActionID id, IPMUnknown* widget, bool mouseGiven);

	/** An action about to be done (the pre-notify's DoAction, 2026-11-17): the front document's undo history read now and held,
		for NoteAction to ask whether the action changed the document. */
	void NoteBefore(ActionID id);

	/** A document is closing (the model half's kKIDMCPRepeatClosingMessage, at its kBeforeCloseDoc): its styles go from the
		recent ones AT ONCE - its database's address may be the next document's. */
	void NoteDocumentClosing(std::uintptr_t db);

	/** What the watch heard lately and what it made of each - recorded, or why not (KIDMCP's inspect_ui action=actions
		heard=true, through IKIDMCPActionQuery::Heard). */
	void Heard(std::string& out);

	/** The model half recorded a style a person applied (the session's kKIDMCPRepeatChangedMessage). */
	void NoteStyleChanged();

	/** A person cleared the text's overrides with a command of no action - a style panel's Clear Overrides button (the session's
		kKIDMCPRepeatClearedMessage). Held to the next idle and recorded as the action that does the same (Clear All Overrides,
		Clear Character Overrides, Clear Paragraph Overrides), unless an action's post-notification comes first: then it was
		that action's own (the panel menu's Clear Overrides). 2026-11-17. */
	void NoteTextCleared();

	/** The palettes are about to close at quit (PaletteMgrAboutToShutdown of KIDMCPUIRepeatWatch.cpp's service, both editions - the
		application still stands): every watch taken
		back - not as a script's off: the switch stays on for the next start. The UI half's Shutdown is too late (the application
		is gone there). Nothing is added again until PalettesStarted. */
	void PalettesClosing();

	/** The palettes are laid out again after they closed (PaletteMgrStarted): the watch back, if the switch is on. */
	void PalettesStarted();

	/** (2026-11-17) A window's place kept for the next start by the model half (IKIDMCPRepeatControl) - which:
		KIDMCPSettings::WindowPlaces::kCommandLog - in screen pixels, with its size. false when none is - and while Remember
		KIDMCP Dialogs is off. */
	bool KeptPlace(int32 which, int32& left, int32& top, int32& right, int32& bottom);

	/** Keeps a window's place for the next start (nothing written when it is kept already, or while Remember KIDMCP Dialogs is
		off). */
	void KeepPlace(int32 which, int32 left, int32 top, int32 right, int32 bottom);

	/** (2026-11-18) KMCP > Remember KIDMCP Dialogs - the command log's place kept for the next start (default off;
		IKIDMCPRepeatControl). Turning it says where it is kept (the action's alert). */
	bool RemembersPlaces();
	void SetRemembersPlaces(bool on, PMString& report);
}

#endif // __KIDMCPUIRepeat_h__
