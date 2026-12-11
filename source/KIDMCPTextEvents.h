//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - the scripting event kesAfterTextChange and story.kesLastChange (2026-11-03 -
//  ChatGPT's observe / onTextChange, sorted against the DOM: a story's events are
//  beforePlace and afterPlace only, and afterAttributeChanged belongs to windows, links and the tool box).
//
//  WHAT A SCRIPT GETS: after a story's text or formatting changed - typing, a script, a paste, find/change, and an
//   undo or a redo of any of them - a MutationEvent named kesAfterTextChange on the story, bubbling to its document and
//   the application. event.attributeName is "kesLastChange" and event.attributeValue is [how, start, end, removed]:
//   how is edit, undo or redo; start and end, the characters the change may have touched in the text as it is now;
//   removed, how many characters went (-1 when not known). The event object is InDesign's own MutationEvent
//   (IScriptMutationData's callback - IScriptMutationData.h), so no event class of ours stands in the DOM.
//
//  THREE PARTS, AND WHY EACH:
//   1. THE RECORDER - an ITextCommandPostProcess (kEditCmdPostProcessService, KT measured it 2026-10-07): every text
//      command tells it where and how much, typing, a script's contents, a paste, find/change, a style. AN UNDO AND A
//      REDO NEVER COME THERE (measured), so it gives the ranges of edits only.
//   2. THE OBSERVER - lazy, on the DOCUMENT's subject, protocol IID_ITEXTMODELCHANGED (memory document-subject-text-
//      notifications, KCM's KCMStoryFollowObserver): it comes after the change is complete, for a do, an undo and a
//      redo alike. It does not say which story: each story's change counter does (ITextModel::GetChangeCount) - and
//      ONLY THE STORIES EDITED SINCE THE DOCUMENT OPENED are counted (an undo or a redo can move nothing older), not
//      every story on every keystroke.
//   3. THE DISPATCH - from that LazyUpdate, never from inside a command (a document read in the middle of a command can
//      kill InDesign). How it changed is the recorder's (edit) or the
//      undo history's (a step moved to the redo side = undo; back = redo - KIDMCPHistorySeal).
//  A LISTENER THAT CHANGES THE TEXT gets an event for that too (looked at once the dispatch is over, eight rounds at
//   most - a listener that always writes cannot spin InDesign for ever).
//  MAIN THREAD ONLY: the recorder ignores a background thread (an export's copy), the observer is attached at run time.
//
//========================================================================================

#ifndef __KIDMCPTextEvents_h__
#define __KIDMCPTextEvents_h__

class IDataBase;
class IScript;
#include "ScriptData.h"
#include "UIDRef.h"		// UID - StoryVersion

namespace KIDMCPTextEvents
{
	/** A document made or opened (KIDMCPDocWatch, kAfterNewDoc / kAfterOpenDoc): the observer attached, its stories'
		counters and its undo history read, so the first change is known as one. */
	void Attach(IDataBase* db);

	/** A document closing (KIDMCPDocWatch, kBeforeCloseDoc): the observer detached while the document stands, and what is
		kept of it let go - its address can be handed to the next document opened. */
	void Forget(IDataBase* db);

	/** story.kesLastChange: [how, start, end, removed] of the last change told for this story; ["none", -1, -1, -1]
		before the first. */
	void LastChange(IScript* story, ScriptData& out);

	/** story.kesChangeCount (2026-11-06, the dogfood): a number that only goes up and moves whenever the story's text or
		formatting changed - a do, an undo or a redo - since a reading. InDesign's own counters (kesChangeCounts) go back with an
		undo, so two readings could match across a change. The story's counter is accounted here (DocState::Version) and after
		every change the observer is told of (Collect). MAIN THREAD. A document not attached (a background copy) answers the
		counter itself.
		@param changeCountNow IN ITextModel::GetChangeCount() now. */
	uint32 StoryVersion(IDataBase* db, UID story, uint32 changeCountNow);

	/** document.kesChangeCount (2026-11-06, the dogfood): the same for a document - moved at a reading when a command named the
		document since the last one (KIDMCPCmdWatch::Generation) or its undo history moved otherwise than a low-memory purge
		prunes it (KIDMCPHistorySeal::Same: an undo or a redo passes no command). MAIN THREAD. A document not attached answers
		the command generation itself. */
	uint32 DocumentVersion(IDataBase* db);

	/** A TRIAL'S STEP (KIDMCPTrial::Step - 2026-11-17): what the recorder holds as it begins (TrialBegan) is put back when the
		step is thrown away (TrialThrownAway), and let be when it stands (TrialKept). What a trial typed is rolled back with no
		notification of its own, and the next one - the undo after it - read the trial's edit as its own ("edit 7-7 removed 0"). */
	void TrialBegan();
	void TrialThrownAway();
	void TrialKept();
}

#endif // __KIDMCPTextEvents_h__

// End, KIDMCPTextEvents.h.
