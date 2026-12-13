//========================================================================================
//
//  IKIDMCPPencilUndo.h
//
//  The Blue Pencil's place in the document's Undo/Redo: WHICH of the person's strokes are alive.
//
//  WHY A SET OF NUMBERS AND NOT THE STROKES (2026-09-06 - the Blue Pencil's lines undoable).
//  The ledger (KIDMCPMarkStore) keeps
//  every stroke's geometry as it always did, outside the database; what Undo has to move is only
//  the question "is stroke #N showing". So this interface, added to kDocBoss, holds the numbers of
//  the person's marks that are alive, and nothing else - a few bytes per stroke. Drawing a stroke
//  puts its number in; the eraser takes it out; Ctrl+Z reverses whichever happened last, and
//  Ctrl+Shift+Z does it again, because the geometry never left the ledger.
//
//  THE SHAPE IS gotolasttextedit's: a NON-PERSISTENT snapshot interface -
//  CREATE_SNAPSHOT_PMINTERFACE, PreDirty() before every change, SnapshotReadWrite to stream the
//  state. Nothing is written to the file (the marks are session adornments, spec decision table);
//  the database's own undo machinery restores the state on Undo/Redo and calls SnapshotReadWrite
//  reading, which is where the ledger is told (KIDMCPMark::SetUserAlive) and the windows repaint.
//
//  ONLY THE PERSON'S STROKES. The client's marks (mark add) are not here: a step of the client's in the
//  person's Edit menu would make Ctrl+Z mean two things (2026-09-06 evening).
//
//  PreDirty IS CALLED WITH allowModification = kFalse (PersistUtils.h). A snapshot interface that
//  never reaches the file must still say so, or the database counts the person's strokes as
//  changes to save - measured 2026-09-06 as a "*" in the title bar that came and went with undo.
//
//  THE COMMAND IS THE ONLY WRITER. kKIDMCPPencilAliveCmdBoss (KIDMCPPencilUndo.cpp) is what the
//  pencil bridge runs for a stroke and for an erase; calling SetAlive outside a command would change
//  the state without an undo step, which is the one thing this interface exists to prevent.
//
//========================================================================================

#ifndef __IKIDMCPPencilUndo_h__
#define __IKIDMCPPencilUndo_h__

#include "IPMUnknown.h"
#include "KIDMCPID.h"

#include <vector>

/** The numbers of the person's Blue Pencil marks that are alive in this document, on kDocBoss.
	@ingroup KIDMCP
*/
class IKIDMCPPencilUndo : public IPMUnknown
{
public:
	enum { kDefaultIID = IID_IKIDMCPPENCILUNDO };

	/** The alive numbers, ascending. */
	virtual void Alive(std::vector<int32>& out) = 0;

	/** Replaces the set (PreDirty first, so the change is undoable), tells the ledger, repaints.
		A call with the same set does nothing and dirties nothing.
		@return kTrue when the set changed. */
	virtual bool16 SetAlive(const std::vector<int32>& alive) = 0;
};

class IDataBase;

/** Free functions that keep a document's modified flag honest across the Undo/Redo of a Blue Pencil
	step, WITHOUT an inval handler. Measured 2026-09-06: an IInvalHandler/IInvalCookie in
	gotolasttextedit's shape corrupted the undo steps here, because a standalone snapshot-only command
	is not the case that machinery is written for (regression note kidmcp-blue-pencil-undo-regression).
	Instead: the forward stroke never dirties (PreDirty with allowModification = kFalse); the restore
	on the way back dirties on its own, which InDesign does for any snapshot, and that false "*" is
	corrected by a deferred, out-of-transaction follow-up (KIDMCPPencilUndo.cpp, ScheduleUndoFollowup
	-> ReconcileModified). */
namespace KIDMCPPencilUndo
{
	/** Drops the document's save point and any queued follow-up before it closes, so the follow-up
		timer does not reach a database that is gone. From kBeforeCloseDoc (KIDMCPDocWatch). Safe when
		nothing is held. */
	void DetachFromDocument(IDataBase* db);

	/** "This document is at its save point now": records the undo step count, from which
		ReconcileModified later decides whether every step between then and now is a Blue Pencil step -
		the modified flag's truth, computed from step names because the flag itself is what the
		snapshot restore pollutes. From the new / open / save / save-as signals (KIDMCPDocWatch). */
	void NoteSaved(IDataBase* db);

	/** "THE FLAG IS HONEST AT THIS INSTANT - REMEMBER IT" (the 2026-09-07 review, and it is what
		stops this machinery losing somebody's work).

		THE STEP NAMES ARE NOT ENOUGH, MEASURED: a document can be genuinely modified WITH NO UNDO
		 STEP AT ALL. A script running under UndoModes.AUTO_UNDO added a rectangle and left the
		 document modified with an empty undo history (measured 2026-09-07); the SDK's own
		 AutoUndoSequencePtr does the same for changes Adobe does not want in the Edit menu, and
		 composition dirties a document without a command. In that state every step back to the save
		 point IS a Blue Pencil step, so ReconcileModified concluded "clean" and cleared a "*" the
		 person needed - the rectangle stayed in the document and InDesign would have closed without
		 offering to save it.
		SO THE RULE IS NOW POSITIVE EVIDENCE, NOT INFERENCE: the "*" is cleared only when the flag
		 was seen to be FALSE at a moment when nothing of ours was in flight. This records such a
		 moment. No sample, or a sample that says dirty, means the flag is left exactly as it is -
		 a false "*" is a nuisance, a lost one is lost work, and the two are not weighed equally.
		IGNORED WHILE A RESTORE IS IN FLIGHT (between the snapshot being read back and the
		 follow-up putting the flag right): the flag is dishonest in that window by definition.
		Called where the plug-in already stands on the main thread with the document at rest: the
		Blue Pencil command itself, before it touches anything, and every tool call that names the
		active document (KIDMCPDocWatch::ActiveLine). Safe on nil. */
	void NoteHonestState(IDataBase* db);

	/** "A snapshot of ours is being restored into this document": from here until the follow-up has
		run, the modified flag is dishonest and NoteHonestState ignores what it says. Called from the
		snapshot's own read (KIDMCPPencilUndo.cpp). Safe on nil. */
	void NoteRestoreBegan(IDataBase* db);

	/** Puts the document's modified flag back to the truth after an Undo or a Redo: clears the false
		"*" InDesign leaves for restoring the non-persistent snapshot - but only when BOTH tests
		agree, and either one alone would be wrong:
		  1. every step back to the save point is a Blue Pencil step (a real edit in between keeps
		     its "*"), and
		  2. the flag was last SEEN false while nothing of ours was in flight (NoteHonestState) -
		     which is what catches a real change that pushed no step at all.
		Called from the deferred follow-up, never inside a transaction. Safe on nil. */
	void ReconcileModified(IDataBase* db);

	/** Plug-in shutdown: stops the follow-up timer if one is still armed and forgets every save
		point and queued follow-up. A one-shot ICallbackTimer holds a RAW function pointer into this
		plug-in (ICallbackTimer.h): one left armed across the unload is a call into code that is no
		longer there (the 2026-09-07 review; the UI half's note dialog had this teardown from the
		start, this side did not). From KIDMCPStartupShutdown::Shutdown. */
	void Shutdown();
}

#endif // __IKIDMCPPencilUndo_h__
