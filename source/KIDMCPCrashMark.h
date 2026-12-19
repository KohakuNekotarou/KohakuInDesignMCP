//========================================================================================
//
//  Kohaku MCP for Adobe InDesign (model half): did the previous run END, or did it DIE?
//
//  WHY THIS EXISTS. On 2026-08-29 InDesign was brought down five times by calls made through
//  this plug-in, and every time the evidence went with it: nothing in the Windows event log, no
//  WER dump, and an exit code of 1 rather than an exception code - because Adobe catches its own
//  crashes and ends the process itself (its reporter dialog was caught on screen by
//  list_modal_dialogs, which is how any of this was established). The plug-in lives INSIDE that
//  process, so it can never report its own death. There are exactly two ways to know: write
//  something down BEFORE it happens, and notice it AFTERWARDS on the next run. This does both.
//
//  IT ANSWERS ON THE NEXT CONNECTION RATHER THAN AT THE MOMENT OF DEATH, and that limit is not
//  technical. A server can push a notification over SSE, but the reader at the other end does not
//  act until it is next asked something - so the only useful place to say "the last run died" is
//  in the first answer of the next one, which is ping.
//
//  ONE INDESIGN AT A TIME. The marker is a single file in the temp directory, so two instances
//  running together would overwrite each other's. That is documented rather than guarded: keying
//  the file by process id would make it unfindable by the NEXT process, which is the entire point
//  of writing it. This is an instrument on a developer's machine, not a product feature.
//
//  AND IT CANNOT TELL A CRASH FROM A KILL. A marker left behind means "this process did not run
//  its shutdown", which covers Task Manager and a power cut as well as a crash. The wording of
//  what ping reports says exactly that, and no more.
//
//  (2026-10-27) "NOTHING IN THE WINDOWS EVENT LOG" WAS WRONG, AND A RUN CAN DIE AFTER ITS MARKER IS GONE.
//   That morning InDesign crashed at the very end of its shutdown - after exit(), while Windows let the DLLs go
//   (dvaclouddoc.dll's static destructors) - so KIDMCP's own Shutdown had already removed the marker, and the next
//   run's ping said "ended cleanly". And Windows' Application
//   log turned out to hold 59 of InDesign's crashes on this machine (Application Error 1000, 2026-04-23 to 10-27 - the
//   character panel's of 2026-08-29 among them): the 08-29 reading above was taken while Adobe's reporter still stood.
//   => Every start records this process's id and creation time (KIDMCPLastRun.txt, never removed), and the next run
//   looks that process up in the Application log (PreviousRunCrashLine) - for a run that left a marker, and for one
//   that did not.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPCrashMark__
#define __KIDMCPCrashMark__

#include <string>

namespace KIDMCPCrashMark
{

/** Reads whatever the previous run left behind, remembers it, and arms a fresh marker.
	Call once, from the model plug-in's Startup().
*/
void Startup();

/** Removes the marker, which is what makes the NEXT run's Startup say "ended cleanly".
	Call from Shutdown(). A shutdown that does not reach here is exactly the event this file is
	built to record, so there is deliberately no other way to clear it.
*/
void Shutdown();

/** Records that a tool call is in flight, so that a death during it names the call - and, when it runs
	inside another call's dialog, that call too (2026-10-12). Main thread only, as its one caller is.
	@param toolName which tool - kept short, because it is written on every call.
	@param head what the call was asked, on one short line - a script's first characters, an action (2026-10-28); "" for
	       none. Written after the time it started.
*/
void Begin(const std::string& toolName, const std::string& head = std::string());

/** Records that the call finished: "idle", or the call it was inside, which is still in flight. */
void End();

/** The innermost call in flight - "tool '<name>' started <time>[, <head>]" - or "" when none is (2026-10-28, proposal
	11). WHY: a call refused because an earlier one is stopped by a dialog was told "an earlier call", and a harness that
	sends a hundred had to find which by the clock in its own log. Asked before the refused call is recorded, so the
	innermost is the stopped one. Main thread only, as Begin and End. */
std::string InFlightNow();

/** The innermost call in flight's tool alone ("run_python"), with the clock time it began ("10:41:10") in began - or "" (and
	began "") when none is (2026-11-30 - KIDMCPDocWatch: a document that came while this call's own work held the main thread
	came from that work). Main thread only, as Begin and End. */
std::string InFlightToolNow(std::string& began);

/** What the previous run was doing when it stopped, or an empty string when it ended cleanly.
	READ AFTER Startup(), AND IT NEVER CHANGES AFTERWARDS - it describes a process that no longer
	exists, so a caller can report it whenever it becomes relevant rather than racing to read it.
*/
const std::string& PreviousSession();

/** The heading of the LAST entry of InDesign's protective-shutdown log, on one line ("<date> / <what stopped it> /
	... / <the detail>"), read at Startup - and only when PreviousSession() is not empty: it is what a person
	would otherwise go and find by hand after a run that did not end cleanly (2026-10-05, the proposal out of another plug-in's
	block [11]; a protective shutdown leaves no crash report and no
	Windows record, and this log is its only trace). Empty when the previous run ended cleanly, or the log is not
	there. IT BEGINS WITH WHOSE ENTRY IT IS (2026-11-23): "THAT RUN'S", "NOT THAT RUN'S - AN OLDER RUN'S" or "NOT KNOWN",
	from the log's last write against the previous process's start - the log's last entry is not the previous run's
	merely for being last, and the answer carried nothing to compare its date with.
	The log = <InDesign's local cache folder>\InDesign Recovery\ProtectiveShutdownLog
	(FileUtils::GetAppLocalCachedDataFolder).
*/
const std::string& LastProtectiveShutdown();

/** ping's line for a previous run that left NO marker - "ended cleanly", said rather than left to silence
	(2026-10-22, proposal K13-1: a script that closed and reopened InDesign to see whether its shutdown ran had to read
	the exit code itself, because a clean end was told only by the absence of a warning - and silence read as "clean"
	is a check that is not armed). Empty when the previous run did NOT end cleanly (PreviousSession says how) and when
	the marker could not be read at all - then nothing can be said either way.
	NO MARKER IS ALSO WHAT A FIRST RUN, OR A CLEANED TEMP FOLDER, LEAVES: the line says so.
	(2026-10-27) NOT "ended cleanly" WHEN WINDOWS RECORDED THE PREVIOUS PROCESS'S CRASH: a crash after KIDMCP's own
	 shutdown leaves no marker - the line then says KIDMCP's shutdown ran and InDesign crashed after it, with
	 PreviousRunCrashLine's record. */
std::string CleanEndLine();

/** (2026-10-27) The previous InDesign process's crash as Windows' Application log records it - "Application Error" 1000
	for InDesign.exe with that process's id and creation time (both written at its start into KIDMCPLastRun.txt, in the
	temp folder, and never removed): "<local time> in <module> at <offset> (exception <code>), process <pid>". Empty when
	the log has none for it, when the previous run's id is not known (a first run, a cleaned temp folder) or when the
	log cannot be read. Read once, on the first call, from whichever thread asks - Win32 only.
	A record exists for a crash Windows was handed: Adobe's own reporter, for one it handled, may leave none. */
std::string PreviousRunCrashLine();

}	// namespace KIDMCPCrashMark

#endif // __KIDMCPCrashMark__

// End, KIDMCPCrashMark.h.
