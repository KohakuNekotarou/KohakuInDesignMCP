//========================================================================================
//
//  KIDMCPStoryLock.h - story.kesLocked (2026-11-07, from the capability catalogue, B-226):
//  a story's text locked against editing - the lock InCopy puts on a story checked in, put on without exporting anything to
//  InCopy (no .icml, no link). The DOM has Story.lockState, read-only and InCopy's state alone (NONE for this lock); a script
//  can lock a story only by exporting it to InCopy (exportFile with INCOPY_MARKUP, which makes a file and a link).
//
//  MEASURED BEFORE IT WAS WRITTEN (a probe, lock, InDesign 21.0.2):
//    Facade::IWorkgroupStoryFacade::PreventUserEditing in an abortable sequence (its header asks for one) - ErrorCode 0, and
//    the story's IItemLockData has its insert lock AND its attribute lock set; one undo step (named by the sequence).
//    A script's text edits are refused - insertionPoints[-1].contents = ..., contents = ... - with error 11274 ("the object is
//    locked"); changeText() finds nothing there. Formatting by a script (pointSize) and the frames (geometricBounds) are NOT
//    held. Story.lockState stays NONE. IT IS SAVED WITH THE DOCUMENT: saved, closed and opened again, the lock was there and
//    the edit was refused again - and InDesign's own user interface has no command to take it off (an IDML has no place for
//    it: saving as IDML and opening that leaves the story unlocked). The help text says both.
//    The facade's lock state of a story InCopy does not manage is enUndefined (0) before and after - what tells the two apart.
//  A PERSON'S EDITING IS HELD, A SCRIPT'S DELETING IS NOT (measured 2026-11-07, used as a script writer would: real keys with
//    KIDMCP send_input on a word selected, an unlocked story the control): Delete, a typed letter, Backspace, Ctrl+X and Ctrl+V
//    did nothing to the locked story (each changed the control). A script's remove() of characters, words, paragraphs or all of
//    it, changecase() and paragraphs' duplicate() went through - InDesign's commands for those do not look at the lock; the
//    insert and replace ones do. The help text says both.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPStoryLock_h__
#define __KIDMCPStoryLock_h__

#include "IPMUnknown.h"
#include "UIDRef.h"

class IDataBase;

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPStoryLock
{
	/** story.kesLocked - read: whether the story's text is locked against editing (its insert lock - this plug-in's or
		InCopy's); write true / false: locks / unlocks it, in one undo step ("Lock Story" / "Unlock Story"). A story InCopy
		manages is refused (its lock is InCopy's workflow's). Writing what it is already does nothing. What cannot be done is
		said in why. */
	ErrorCode Access(IScriptRequestData* data, IScript* script, std::string& why);

	/** Whether this story's text is locked against editing - by story.kesLocked or by InCopy (its insert lock).
		THIS PLUG-IN'S OWN WAYS OF CHANGING A STORY'S TEXT ASK IT FIRST (2026-11-07 - can a locked story be edited from a
		script?): rows and columns moved or copied, a glyph put in, kept text put back, an internal story removed (that one left with the internal stories the same night) - all six went
		through the lock, as InDesign's own remove(), changecase() and others do (measured by
		two scripts). They refuse with kObjectIsLockedError - InDesign's own "Object is locked" - and HeldWords(). */
	bool Held(const UIDRef& story);

	/** The words of that refusal, without "kes: ". */
	const char* HeldWords();

	/** (run_extendscript's LockedStoryNote, 2026-11-07) The stories kesLocked = false unlocked since the call began: a script's
		own unlock, its edit and its lock again are its own business, not a change through the lock. ForgetUnlocked() at the
		start of each call; Unlocked() asks. Main thread only (the scripting DOM's). */
	void ForgetUnlocked();
	bool Unlocked(IDataBase* db, const UID& story);
}

#endif // __KIDMCPStoryLock_h__

// End, KIDMCPStoryLock.h.
