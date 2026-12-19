//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the person's recent actions, the model half, for the UI half (2026-11-17; for scripts since
//  2026-12-13 - app.kesWatchActions, app.kesRecentActions, app.kesRepeatAction, kesAfterRecentActionsChange).
//
//  WHAT LIVES ON WHICH SIDE. The UI half watches the actions (menus and actions are UI work),
//   keeps the recent ones and does one again. This half keeps what is the model's: the switch's
//   kept state (the application label kesWatchActions - 2026-12-13; KIDMCPSettings.json's switches before), whether a call of
//   this plug-in's is running on the main thread, the style a person applied - heard where every document's commands are heard,
//   KIDMCPCommandEvents - and the event that tells scripts the list changed (KIDMCPRecentActions).
//  REACHED LIKE THE OTHER SWITCHES: CreateObject2<IKIDMCPRepeatControl>(kKIDMCPRepeatControlBoss), UI -> model only. When
//   a style is recorded this half says so on the session's ISubject - kKIDMCPRepeatChangedMessage, under this interface's
//   IID as the protocol - and the UI half asks back here; the message carries nothing (one source for each fact). A document
//   closing is said the same way (kKIDMCPRepeatClosingMessage, 2026-11-17): changedBy is its IDataBase*, only to compare.
//  APPEND ONLY: the UI half calls these through the vtable. (2026-12-13: the Last
//   Action windows' four - IsRecentOn, SetRecentOn, IsTranslucent, SetTranslucent - taken out with the windows; both halves
//   are built together.).
//
//========================================================================================

#ifndef __IKIDMCPRepeatControl_h__
#define __IKIDMCPRepeatControl_h__

#include "IPMUnknown.h"
#include "KIDMCPID.h"

class IDataBase;
class PMString;

/** The recent actions' switch, the last style a person applied, the list's change. Main thread only. */
class IKIDMCPRepeatControl : public IPMUnknown
{
public:
	enum { kDefaultIID = IID_IKIDMCPREPEATCONTROL };

	/** Whether the person's actions are watched - app.kesWatchActions, kept from the last session in the application label
		kesWatchActions ("on"; none = off). Read from the label once, then kept here. */
	virtual bool16 IsOn() const = 0;

	/** Turns the watch on or off and keeps the choice in the label (off takes the label away).
		@param on IN the new state.
		@param report OUT why the choice could not be kept, or empty.
		@return kTrue when it was kept. The state turns whatever the label says. */
	virtual bool16 SetOn(bool16 on, PMString& report) = 0;

	/** Whether a call of this plug-in's own runs on the main thread now: what it fires then is not the person's. This edition
		has no such call - always false. */
	virtual bool16 CallOnMainThread() const = 0;

	/** Goes up by one each time a style a person applied is recorded (0 = none yet). */
	virtual uint32 StyleSeq() const = 0;

	/** The last style a person applied: its document, its UID and its kind (0 paragraph, 1 character, 2 object, 3 table,
		4 cell) - or, since 2026-11-17, the last condition a person applied to text: 5 added to the text's conditions, 6 alone
		(the others removed - an Alt+click); style is then the condition's UID. The document may have closed since - db is an
		address to compare with, not to follow, until the caller finds it among the open documents.
		@return kFalse when none has been recorded. */
	virtual bool16 LastStyle(IDataBase*& db, UID& style, int32& styleKind) const = 0;

	// ---- appended 2026-11-17 (a style panel's Clear Overrides button, heard from its commands)

	/** Goes up by one each time a person's clear of the text's overrides is heard (kClearTextAttrCmdBoss, outermost - a style
		panel's Clear Overrides button runs it with no action); said by kKIDMCPRepeatClearedMessage. */
	virtual uint32 ClearSeq() const = 0;

	/** That clear's strand: 1 paragraph, 2 character (KIDMCPUIRepeatRules::kClearsParagraph / kClearsCharacter), 0 none. */
	virtual int32 LastClearStrand() const = 0;

	// ---- appended 2026-11-17 (where this plug-in's windows stood - since 2026-12-13 the command log's alone, with its size -
	//  KIDMCPSettings::WindowPlaces; kept while Remember KIDMCP Dialogs is on - the two below)

	/** A window's kept place - which: KIDMCPSettings::WindowPlaces::kCommandLog - in screen pixels; right and bottom are 0 for a
		window whose size is its own.
		@return kFalse when none is kept, and always while Remember KIDMCP Dialogs is off. */
	virtual bool16 GetWindowPlace(int32 which, int32& left, int32& top, int32& right, int32& bottom) const = 0;

	/** Keeps a window's place for the next start - nothing is written when the place is the one kept already, or while
		Remember KIDMCP Dialogs is off.
		@return kTrue when it was written. */
	virtual bool16 SetWindowPlace(int32 which, int32 left, int32 top, int32 right, int32 bottom, PMString& report) = 0;

	// ---- appended 2026-11-18 (Remember KIDMCP Dialogs back, on the KMCP column: the windows' places, kept for the next start -
	//  default off)

	/** Whether Remember KIDMCP Dialogs is on - kept from the last session, off when it was never chosen. Off: the windows open
		where InDesign puts them. */
	virtual bool16 RemembersPlaces() const = 0;

	/** Turns Remember KIDMCP Dialogs on or off and keeps the choice (SetOn's contract). Off forgets every place kept. */
	virtual bool16 SetRemembersPlaces(bool16 on, PMString& report) = 0;

	// ---- appended 2026-12-13 (the recent actions for scripts)

	/** The recent ones changed - a record taken in, one done again moved to the top, a document's styles gone, emptied by the
		switch: the event kesAfterRecentActionsChange booked for the next idle (KIDMCPRecentActions - one telling however many
		changes come before it). Not for whether a row can be done now. */
	virtual void RecentChanged() = 0;
};

#endif // __IKIDMCPRepeatControl_h__
