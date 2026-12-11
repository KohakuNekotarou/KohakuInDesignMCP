//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - the command event (2026-11-09 night): app.kesWatchCommand(names) / kesUnwatchCommand(names) /
//  kesWatchedCommands, the event kesAfterCommand and document.kesLastCommand - a script told when a command it named has run,
//  Maya's scriptJob for InDesign's commands.
//
//  WHAT A SCRIPT GETS: a MutationEvent named kesAfterCommand on the document, bubbling to the application, after a command it named
//   has run there - by its class name (kApplyObjectStyleCmdBoss, as KIDMCPCmdNames has it), by InDesign's own name for it ("Add New
//   Item" - untranslated, as ICommand::GetName gives it) or * (every command not inside another that makes an undo step of its
//   own - ICommand::kRegularUndo; InDesign's bookkeeping, undone with another step, is left out: four edits were told as ten
//   before, 2026-11-09). A watched name is told wherever it runs, inside another too. event.attributeName is kesLastCommand and
//   event.attributeValue is [class name, InDesign's name, [the objects its item list named that are still there], [those
//   objects as they were when it began], [the objects made while it ran that are still there]].
//   WHAT IT MADE (2026-11-15): a command that makes something often names no object - a new table's item list is empty, a
//    new style's is the workspace. A new object's id is made by a command of its own (kNewUIDCmdBoss, whose item list is the
//    new object), told on the same subject: the ids of those that finish inside a command to be told are kept for it. A new
//    table's command is asked for the object its own IUIDData names as well - taken only when that IS a table. Nothing is
//    looked up by a place in the text (a place holds another table, or none, once text has been put before it). Told are
//    the ones still there that the DOM has a class for.
//
//  THREE PARTS, AND WHY EACH:
//   1. THE OBSERVER - regular, on each document's subject, protocol IID_ICOMMANDMGR: the CommandMgr tells every command's Before Do
//      and After Do there, nested ones too, with the command itself as changedBy (
//      KT's docnotify, 2026-11-09: 220 calls for three plain jobs, never lazy). Before Do counts the document's depth up, After
//      Do down - "is a command running" by public means (ICommandProcessor::IsProcessorStackEmpty is for internal use only).
//      Recorded at its After Do, so told in the order the commands FINISHED: one inside another before it (a new frame's
//      default object style, applied inside kNewPageItemCmdBoss, comes first).
//   2. THE RECORD - at a watched command's After Do: its class name, its name and its item list (UIDs), kept for the document.
//      Nothing is read of the document there: an After Do comes in the middle of command processing.
//   3. THE DISPATCH - from an ICallbackTimer at the next idle once every document's depth is 0 (memory icallbacktimer) - so a
//      person's action is told at once, a script's own commands when it ends, in that order; a timer that comes inside
//      a nested message loop of a command still running (a progress bar) finds a depth above 0 and leaves it to the next one.
//      Commands run by a listener are not recorded (no loop); an undo or a redo runs no command's Do - it is told only while
//      undo or redo is watched, from the undo history (the rest, below).
//  MAIN THREAD ONLY: a background thread's command (an export's copy) is not counted.
//
//  THE REST (2026-11-16):
//   - UNDO AND REDO are names to watch: each step undone or redone is told on its document as [undo / redo, the step's name, [],
//     [], [], [undo / redo]]. Measured with KT's observer on the command processor's subject (IID_ICMDHISTORY): every step's undo
//     ends in kUndoHistoryItemMessage, its redo in kRedoHistoryItemMessage (a redo's step back only in a push after it) - which
//     document is read from each document's undo history (KIDMCPHistorySeal::StepMoved) against its seal taken where the
//     operation before ended (+31 Enable: inside an undo or a redo the newest step's name is not yet right), the message
//     saying no more.
//   - WHAT A COMMAND MADE also from its own data: a new paragraph or character style (IID_INEWLYCREATEDSTYLE), an object style
//     (its IUIDData), a table (the tables its story gained between the command's outermost Before Do and the next look).
//   - [5]: the watched names a command was told for.
//   - app.kesOnCommand(names, function): InDesign's own EventListener on the application whose function is a functor of this
//     plug-in's (kKIDMCPCommandJobBoss) - InDesign calls this plug-in's runner for it, and CallJob calls the person's function
//     only for the commands the job named. Its watch goes with the listener (looked for before each dispatch and each read).
//   - Who watches: each watch keeps the caller's engine and script file; kesUnwatchCommand takes the caller's own first.
//
//  A STEP THROWN AWAY IS NOT TOLD (2026-11-17 - until then a rectangle made in an ENTIRE_SCRIPT step that threw was told as
//   "kNewPageItemCmdBoss, made nothing", and the rectangle never stood). Measured with KT's observer on the command processor's
//   subject: every step that stands ends in +30 Disable, something (+32 AddUndo, +29 Remove, +27 / +28), +31 Enable; a step
//   InDesign rolls back as it ends - ENTIRE_SCRIPT or FAST_ENTIRE_SCRIPT that throws, an abortable sequence aborted, a Python
//   undo_step that raises - in +30 and +31 with NOTHING between. The commands recorded since the last end are then not told.
//   A step thrown away INSIDE another ends in no message of its own (measured): its commands are still told - and the outer
//   step's are never taken with them. A trial (KIDMCPTrial) says itself which go, and its own end is not read again.
//
//========================================================================================

#ifndef __KIDMCPCommandEvents_h__
#define __KIDMCPCommandEvents_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IDataBase;
class IScript;
class IScriptCoreFunctor;
class IScriptRequestData;
class RunScriptParams;
class ScriptData;

namespace KIDMCPCommandEvents
{
	/** A document made or opened (KIDMCPDocWatch): the observer attached, the document's depth 0. */
	void Attach(IDataBase* db);

	/** A document closing (KIDMCPDocWatch, kBeforeCloseDoc): the observer detached while it stands, what was kept of it let go
		(its address can be the next document's). */
	void Forget(IDataBase* db);

	/** app.kesWatchCommand(names) (watch true) / kesUnwatchCommand(names) (watch false): counted per name, each watch with the
		caller's engine and script file; an unwatch takes the caller's own first, else the newest - never a kesOnCommand's. */
	ErrorCode Watch(IScriptRequestData* data, bool watch, std::string& why);

	/** app.kesWatchedCommands: [[name, count, [[engine, script file, how], ...]], ...]. */
	void Watched(ScriptData& out);

	/** document.kesLastCommand: [class name, InDesign's name, [objects], [as they were], [objects made], [told for]] of the last
		command told of this document; ["none", "", [], [], [], []] before the first. */
	void LastCommand(IScriptRequestData* data, IScript* document, ScriptData& out);

	/** app.kesOnCommand(names, function) (2026-11-16): the job made, its listener made by InDesign's own addEventListener on the
		application and appended as the method's return; what is refused says why. */
	ErrorCode OnCommand(const ScriptID& methodID, IScriptRequestData* data, IScript* application, std::string& why);

	/** A job's functor called by InDesign (KIDMCPPythonRunner::InvokeFunction hands it here): the person's function called through
		its own language's runner when the command being told was told for one of the job's names; otherwise nothing. */
	ErrorCode CallJob(const IScriptCoreFunctor* job, const RunScriptParams& params);

	/** How many commands have been recorded to be told so far - a trial's mark (KIDMCPTrial::Step) for ThrowAwaySince. */
	uint64 Recorded();

	/** (2026-11-17) The commands recorded after `mark` are not told: a trial's step thrown away (KIDMCPTrial::Step) - its
		commands never stood. */
	void ThrowAwaySince(uint64 mark);

	/** Around a trial's abort (KIDMCPTrial::Step): the end of the history InDesign broadcasts for it (+30 and +31 with nothing
		between) is not read as another step thrown away - the trial says itself which commands go (ThrowAwaySince). */
	void Aborting(bool on);

	/** The timer stopped and let go, what is kept dropped - before this DLL goes (the timer holds a function of it). */
	void Shutdown();

	/** At the top of the event loop: no call of ours, dialog, menu, drag, progress bar or running script. Shared with the click
		events (KIDMCPClickEvents, 2026-12-11). Main thread only. */
	bool AtTheTop();

	/** InDesign on its way out. Shared with the click events. */
	bool Quitting();
}

#endif // __KIDMCPCommandEvents_h__

// End, KIDMCPCommandEvents.h.
