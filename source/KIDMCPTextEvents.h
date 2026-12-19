//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the scripting event kesAfterTextChange and story.kesLastChange (2026-11-03 -
//  sorted against the DOM: a story's events are
//  beforePlace and afterPlace only, and afterAttributeChanged belongs to windows, links and the tool box).
//
//  WHAT A SCRIPT GETS: after a story's text or formatting changed - typing, a script, a paste, find/change, and an
//   undo or a redo of any of them - a MutationEvent named kesAfterTextChange on the story, bubbling to its document and
//   the application. event.attributeName is "kesLastChange" and event.attributeValue is [how, start, end, removed]:
//   how is edit, undo or redo; start and end, the characters of the story's body (story.characters) the change may have
//   touched in the text as it is now - a cell's or a footnote's change is the character that holds its table or its
//   reference; removed, how many characters went (-1 when not known). The event object is InDesign's own MutationEvent
//   (IScriptMutationData's callback - IScriptMutationData.h), so no event class of ours stands in the DOM.
//
//  THREE PARTS, AND WHY EACH:
//   1. THE RECORDER - an ITextCommandPostProcess (kEditCmdPostProcessService, a test plug-in measured it 2026-10-07): every text
//      command tells it where and how much, typing, a script's contents, a paste, find/change, a style. AN UNDO AND A
//      REDO NEVER COME THERE (measured), so it gives the ranges of edits only.
//   2. THE OBSERVER - lazy, on the DOCUMENT's subject, protocol IID_ITEXTMODELCHANGED (memory document-subject-text-
//      notifications, another plug-in's code): it comes after the change is complete, for a do, an undo and a
//      redo alike. It does not say which story: each story's change counter does (ITextModel::GetChangeCount) - and
//      ONLY THE STORIES EDITED SINCE THE DOCUMENT OPENED are counted (an undo or a redo can move nothing older), not
//      every story on every keystroke.
//   3. THE DISPATCH - from that LazyUpdate, never from inside a command (a document read in the middle of a command can
//      kill InDesign). How it changed is the recorder's (edit) or the
//      undo history's own word (HistoryIs): measured 2026-12-13 with every message of the history and every notification
//      written to a file, an undo is +30 Disable, +27 Undo, +31 Enable, THE NOTIFICATION, +35; a redo +30, +28, +31, the
//      notification, +36; an edit +30, the notification, +32 AddUndo, +31 - from a script, from Edit > Undo, with another
//      document in front, one step at a time.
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
	/** A document made or opened (KIDMCPDocWatch, kAfterNewDoc / kAfterOpenDoc): the observer attached and what is kept of the
		document begun anew. Nothing is read of it - its stories are counted as they are edited. */
	void Attach(IDataBase* db);

	/** A document closing (KIDMCPDocWatch, kBeforeCloseDoc): the observer detached while the document stands, and what is
		kept of it let go - its address can be handed to the next document opened. */
	void Forget(IDataBase* db);

	/** story.kesLastChange: [how, start, end, removed] of the last change told for this story; ["none", -1, -1, -1]
		before the first. */
	void LastChange(IScript* story, ScriptData& out);

	/** What the undo history is in the middle of, as its observer hears it (KIDMCPCommandEvents.cpp, KIDMCPHistoryObserver):
		undoing from kUndoCmdHistoryItemsMessage, redoing from kRedoCmdHistoryItemsMessage, idle again at the step's own
		kUndoHistoryItemMessage / kRedoHistoryItemMessage and at the next operation's kDisableCmdHistoryMessage. A change InDesign
		tells of meanwhile, and the recorder did not see, is that undo's or that redo's. MAIN THREAD. */
	// A LISTENER'S CHANGE INSIDE AN UNDO OR A REDO (2026-12-13, measured): the listeners of an undo are called before the undo
	//  ends, and what they change then is no step - InDesign's history takes it for a part of that undo, and the redo after it
	//  takes it back (typed "L" into another story while told of an undo: the undo side kept its four steps, and the redo
	//  left that story as it was before). Told in the event's description; nothing here stops it.
	enum History { kHistoryIdle, kHistoryUndoing, kHistoryRedoing };
	void HistoryIs(History now);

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
		notification of its own, and the next one - the undo after it - read the trial's edit as its own ("edit 7-7 removed 0").
		TrialAborting, before the step is rolled back (2026-12-13): what InDesign tells of while it goes - it does when the
		function read what is composed after typing - is looked at only at TrialThrownAway or TrialKept, when the recorder no
		longer holds the trial's edits. */
	void TrialBegan();
	void TrialAborting();
	void TrialThrownAway();
	void TrialKept();
}

#endif // __KIDMCPTextEvents_h__

// End, KIDMCPTextEvents.h.
