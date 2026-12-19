//========================================================================================
//
//  Kohaku MCP for Adobe InDesign: the state behind the menu-bar column. THE MODEL HALF'S SIDE OF IT.
//
//  ***** WHAT THIS FILE IS, AND WHAT IT DELIBERATELY IS NOT. *****
//
//  It holds four facts - is the HTTP door open, is anybody connected (asked of
//  KIDMCPClientWatch), is a request taking a long time, and (since 2026-10-07) is a piece of
//  testing going on - and it SAYS SO when they change. It does not touch a menu. Menus are UI (guide vol1-06, "UI component
//  content"), and the column is rebuilt by KIDMCPUIMenuBar over in the UI half, which hears the
//  notification and asks IKIDMCPMenuBarState what to write.
//
//  THE FIRST VERSION OF THIS FILE CALLED IMenuManager FROM HERE, and it worked - the column
//   appeared, changed, and behaved correctly. That is precisely why the rule is worth writing
//   down: "it works" and "it is allowed" came apart, and only reading the guide separated them
//   (vol1-07 says a model plug-in must expect nil when it queries anything a UI plug-in provides;
//   vol1-06 says reusing UI implementations from the model half causes crashes and document
//   corruption that InDesign Server cannot even detect).
//
//  ***** WHAT THE COLUMN SAYS - THREE WORDS, AND THE THIRD IS ABOUT A CLIENT AGAIN (2026-09-02); *****
//  *****                       A FOURTH SINCE 2026-10-07, ABOUT A TEST IN PROGRESS.          *****
//
//      KMCP Off            the door is shut
//      KMCP Not Connected  the door is open and no client counts as connected
//      KMCP Connected      a client's PROCESS is alive and it holds an event stream, or has
//                          sent a request and not since given up (2026-09-07)
//      KMCP Operating      a tool call is running, or one ended less than three seconds ago - the client
//                          is driving InDesign; back to the line above by itself (2026-10-07,
//                          NoteToolCallStarted - in Japanese for its first afternoon, then in English)
//  ("KohakuMCP_..." until 2026-10-03 - shortened for the room on the menu bar, KIDMCPBoundaryID.h.)
//  The fourth passes the rule below: whether the client is driving InDesign RIGHT NOW is what the person
//   at the machine most needs and cannot see from InDesign - it is the column saying "hands off".
//
//  "Connected" is decided by KIDMCPClientWatch, not by the stream alone - see below for why the
//   stream alone was wrong three days running, and that header for what changed.
//
//  A THIRD, KohakuMCP_ON_Working_<N>s, STOOD HERE FOR HALF OF 2026-08-30 AND WAS REMOVED THE
//   SAME DAY - and it was removed for the OPPOSITE reason to the client states below. It
//   was not wrong. It worked, and it counted, and it was seen to. It went because a
//   PROGRESS BAR said the same thing better (a bar that went in its turn on 2026-09-10 - see
//   KIDMCPUIMenuBar.cpp, NoteBusyWait). Two instruments for one fact is one too many, and this was
//   the expensive one - the token changed every second, and each change rebuilds the column at
//   about 25ms on a main thread that is already busy, with a flicker each time.
//   THE NOTIFICATION IT RODE ON IS STILL LIVE AND MUST NOT FOLLOW IT OUT. NoteBusy and PokeBusy
//    still fire and the UI half still wakes on them - that keeps the job note's seconds current
//    (ping reads it). Removing the pokes as "unused" would freeze the note, silently.
//
//  THE RULE THAT DECIDES WHAT BELONGS HERE (2026-08-30): THE COLUMN SAYS ONLY WHAT
//   THE PERSON AT THE KEYBOARD CANNOT SEE FOR THEMSELVES. They can see whether the MCP client is
//   running - they started it, it is in front of them, and it lists this server itself.
//   What they cannot see is whether the door is open, and whether InDesign is sitting still
//   because of US rather than for some reason of its own. So those were the two facts, and the
//   third - who is connected - was removed. SUPERSEDED ON 2026-09-02: the third
//   fact is back, because the signal changed (the peer PROCESS, below) and an MCP client that
//   shows this server as failed is something the person cannot see from InDesign.
//
//  IT USED TO NAME THE CLIENT, AND IT WAS WRONG THREE TIMES IN THREE DAYS - EVERY ONE OF THEM
//   FOUND BY A PERSON RATHER THAN BY A TEST. The states were _NotConnected / _Connected /
//   _<name>Connected / _<name>Idle, and they failed like this:
//
//      2026-08-28  said _<name>Connected with nobody on the other end, until the door was shut.
//                  Fixed by watching the event stream, which is where a departure shows.
//      2026-08-29  said _NotConnected while it was answering ping and run_extendscript.
//                  Fixed by adding _Idle, a third state meaning "somebody asked, at some point".
//      2026-08-30  announced a departure THAT NEVER HAPPENED, over and over, all day.
//
//   THE LAST ONE IS WHAT SETTLED IT, because it showed THE SIGNAL ITSELF IS NOT STABLE. Measured
//    with an MCP client (2.1.251) connected and idle, the door untouched and the client never going
//    anywhere: streams went 1 -> 0 at 01:22:16.459 and back at 01:22:17.504, then 1 -> 0 at
//    01:28:16.655 and back at 01:28:17.696. SIX MINUTES APART TO A FIFTH OF A SECOND, with a gap
//    of just over a second - which makes it a TIMER somewhere in the client, not a fault and not
//    something a server can talk it out of. Ten false departures an hour. Every drop
//    ran the "the client has gone" path, which forgets the name; every reconnect carries NO
//    handshake, so the name never came back. Seven minutes after the client introduced itself,
//    the column called it _Connected - and that is the GOOD case. Let one reconnect fail to
//    arrive and the column reaches _Idle, from which a real departure is INVISIBLE: with no
//    stream there is nothing left to drop. That is the state actually reached in use, and it is why
//    closing the client changed nothing on the menu bar.
//
//  IT COULD NOT BE FIXED FROM THE STREAM ALONE, AND THAT IS STILL TRUE. Over stateless HTTP,
//   "gone quiet" and "died" look the same from in here, and the one live signal - the event stream
//   - is the CLIENT's to drop on its own schedule.
//  WHAT CHANGED ON 2026-09-02 IS THE SIGNAL, NOT THE EFFORT (the aim: NotConnected when
//   the client is closed, or when it shows this server as failed). The door is LOOPBACK, so the TCP table
//   names the PROCESS on the other end, and a process can be waited on. KIDMCPClientWatch does that:
//   connected = the peer process is alive AND it holds a stream, with a ten-second grace on the
//   second half so the stream renewal above cannot flicker it. A closed client is a process
//   exit - immediate and unambiguous; a client that gave up on us closes its stream and does
//   not reopen it - visible after the grace. The 08-30 record above stays because it is why the
//   PROCESS is the primary signal and the stream only the secondary one.
//  AND SINCE 2026-09-07 A REQUEST IS AS GOOD AS A STREAM (while the communication is alive the
//   column says Connected): a live process that has sent POST
//   /mcp counts until it exits or gives up its stream - see KIDMCPClientWatch.h for the table.
//
//  NOTHING WAS LOST, ONLY TAKEN OFF THE MENU BAR. GET /status and app.kmcpHttp still report
//   streams= from the same atomic, and GetLastHandshake below still says who introduced
//   themselves and what they claimed to be able to do. Those facts stopped being DISPLAYED in the
//   one place that kept getting them wrong; they did not stop being measured.
//
//  MAIN THREAD ONLY for the notification. Raising it from a worker would run the UI half's
//   observer there, which is the thing this whole arrangement exists to prevent. The Note*
//   functions are still safe to call from anywhere: off the main thread they record the change and
//   SEND it, and the main thread raises it on their behalf (KIDMCPCrossing::RaiseMenuBarChanged).
//   SEND, NOT POST, SINCE 2026-08-30, AND THE DIFFERENCE IS NOT A DETAIL: a POSTED message is
//    never delivered while ExtendScript holds the main thread (measured, 0 of 20), which is why
//    neither the column nor the bar was ever seen during the wait they exist to describe. The
//    price is that a Note* called off the main thread now BLOCKS until the far side has drawn -
//    about 25ms, capped at kMenuBarSendMs. => Safe from the WORKER, which is waiting anyway.
//    NOT safe from the LISTENING thread, whose value is that it answers while the main thread
//    does not. See KIDMCPCrossing.h.
//
//  THEY USED TO STAY SILENT INSTEAD, ON THE GROUND THAT "THE NEXT MAIN-THREAD CHANGE CARRIES
//   EVERYTHING FORWARD" - AND THAT SENTENCE WAS THE BUG (found 2026-08-28). It holds
//   only while another change is coming, and the changes that matter most are precisely the ones
//   after which nothing else arrives. It cost a column that went on naming a client who had closed
//   the client hours before. That state is gone now, but the rule outlived it and still has a
//   reader: NoteBusy(false) is raised by the worker as its LAST act on a request, so dropping it
//   would leave the job note saying "waiting" over an application that had finished (a progress
//   bar standing, until the bar went on 2026-09-10).
//   => A notification that is dropped when the caller is on the wrong thread is not a notification.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPMenuBar_h__
#define __KIDMCPMenuBar_h__

#include <string>

namespace KIDMCPMenuBar
{
	/** The door opened. */
	void NoteDoorOpened();

	/** The door closed, so whoever was connected no longer is. */
	void NoteDoorClosed();

	/** Whether anybody counts as connected changed. Raised by KIDMCPClientWatch::Settle, from a
		thread-pool thread, never from the listening thread (see that header). The column asks
		KIDMCPClientWatch::IsConnected when it redraws; nothing travels in this call.

		FOUR FUNCTIONS STOOD HERE UNTIL 2026-08-30 - NoteClientGone / NoteClientArrived /
		 NoteStreamOpened / NoteClient - and fed four client states from the STREAM. They were
		 deleted with those states (the essay at the top). This one is not their return: it
		 carries no name, no count, and no conclusion of its own. */
	void NoteClientsChanged();

	/** How long after the last tool call ENDED the column goes on saying Operating (2026-10-07). THREE SECONDS since
		the same evening - when the operation is over, the name changes. It was two minutes, chosen to cover the pauses inside a piece of testing, and read as a
		column stuck at Operating long after anything was being done. Three seconds still keeps a run of calls fired
		back to back (a regression harness, a probe) at one title instead of flickering per call. */
	const int kTestingWindowMs = 3000;

	/** A TOOL CALL BEGAN (2026-10-07) - any tools/call; the
		handshake and the catalogue do not count. From now until kTestingWindowMs after the last call has ENDED
		(NoteToolCallFinished), the column says kKIDMCPMenuBarOperatingTitle ("KMCP Operating").
		IT CHANGES THE TITLE TWICE PER PIECE OF TESTING - when it starts and when it ends - and never per call: a call
		 inside the window asks for nothing. That is the difference from "_Working_<N>s", which was removed on
		 2026-08-30 for changing every second (the essay at the top): the column is rebuilt once at the start and
		 once at the end.
		A CALL STILL RUNNING IS TESTING HOWEVER LONG IT RUNS - the window counts from the END. Counted from the start,
		 a three-minute run would hand the title back to Connected half-way through it: the busy pokes rebuild the
		 column every second while a call waits on the main thread, and each rebuild asks GetTitleToken again.
		THE END IS A TIMER ON THE LISTENING THREAD (KIDMCPHttp::ArmTestingTimer), re-armed by every finished call;
		 its firing calls TestingWindowElapsed. Nothing counts the seconds.
		PAIRED BY KIDMCPHttp's ToolCallMark, never by hand: a begun call that is never finished would hold the title
		 at TESTING until the door closes, and a destructor is the only thing that sees every way out of a call.
		Called on the LISTENING thread (a call answered without the main thread) and on the WORKER, so neither half
		 ever waits for the column: the redraw is asked for through KIDMCPClientWatch::Announce's pool thread.
		@param tool IN the tool's name ("ping") - kept with the clock time it began, for ToolCallsRunningNow (2026-11-30).
		@return the ticket NoteToolCallFinished is given back. */
	unsigned long long NoteToolCallStarted(const std::string& tool);

	/** That tool call has ended, however it ended. Starts the kTestingWindowMs countdown again. Never blocks.
		@param ticket IN what NoteToolCallStarted returned for it. */
	void NoteToolCallFinished(unsigned long long ticket);

	/** Whether a tool call is running now - begun and not yet finished (not the three seconds after). For KIDMCPDocWatch: a
		document that comes while one runs was made or opened by it, most likely (2026-11-03, ping's "open still"). */
	bool ToolCallRunning();

	/** The tool calls running now, the first begun first, each with the clock time it began - "ping (began 10:41:11),
		click_widget (began 10:41:09)" - or "" when none is (2026-11-30, another plug-in's regression:
		a document opened while a call ran, and ping could not say which call, nor whether the call had done it). For
		KIDMCPDocWatch's record of a document that came. Any thread. */
	std::string ToolCallsRunningNow();

	/** The tool call that ended last: its tool ("run_python"), and in agoMs how long ago it ended - "" (and agoMs -1) when
		none has ended since the door opened (2026-12-08, another plug-in's full regression: a document
		of an earlier run stood open, in a window, that had not been open at the case's head, and nothing kept said when it
		came or what had just ended). For KIDMCPDocWatch's record of a document that came while no call ran. Any thread. */
	std::string LastToolCallEnded(long long& agoMs);

	/** The testing window ran out with no tool call: asks for a redraw, and GetTitleToken works out that the
		window has passed. Called by the listening thread's timer. Never blocks. */
	void TestingWindowElapsed();

	/** Takes the column off the menu bar, or puts it back (2026-10-29 - title own_ui, for a screenshot or a recording).
		While it is off, GetTitleToken answers kKIDMCPMenuBarHiddenToken and
		the UI half clears the column without adding it back - and hides the Blue Pencil in the toolbox with it (the
		same evening).
		TEMPORARY BY DESIGN: the column is the person's "hands off" (the rule at the top), so a hide never outlives the
		 client that asked for it - the door closing puts it back (NoteDoorClosed), and so does the palettes' closing at
		 quit (the UI half's PaletteMgrAboutToShutdown, KIDMCPUIMenuBar.cpp), because the menu bar is kept in SavedData
		 and a column missing at quit could be missing at the next start. Nothing remembers it across a restart.
		 NOT the UI half's Shutdown: putting the pencil back from there crashed InDesign at quit (2026-10-29).
		Safe from any thread; never blocks - the redraw is asked for through KIDMCPClientWatch::Announce's pool thread.
		@return true when the state changed, false when it already stood that way. */
	bool SetColumnHidden(bool hidden);

	/** Whether the column is off the menu bar now (SetColumnHidden). For ping and title action='status'. */
	bool IsColumnHidden();

	/** Records the handshake in full, for GetLastHandshake below.

		IT IS NOT FOR THE COLUMN, AND SINCE 2026-08-30 NOTHING IS. This is what app.kmcpHttp
		 reports - name, version, protocol and claimed capabilities - which is the one place the
		 handshake was ever read without being wrong about it.
		Raises no notification: nothing on the menu bar shows this. */
	void NoteHandshake(const std::string& wholeHandshake);

	/** The token the column should carry right now. This is what IKIDMCPMenuBarState hands to the
		UI half; it is here as well so the two cannot disagree. */
	void GetTitleToken(std::string& out);

	/** Everything the last client said in its handshake - name, title, version, protocol version
		and the capabilities it claims - for the app.kmcpHttp report rather than for the menu bar.

		A COLUMN HAS ROOM FOR A WORD; THIS IS WHERE THE REST GOES. The capabilities are the part
		worth reading: 'sampling' means the client will let a SERVER ask the model a question,
		which would let InDesign put a question back to the client rather than only answer one.
		MEASURED 2026-08-27: the MCP client in use (2.1.247) announces roots and elicitation, NOT sampling.

		Empty until somebody connects, and cleared when the door closes. */
	void GetLastHandshake(std::string& out);

	/** A request has been in the main thread's hands long enough to be worth saying so.

		(Its history, kept short: it was written on 2026-08-28 to settle whether the UI half can run
		 at all while a script holds the main thread - SENT messages arrive, POSTED ones do not
		 - and GetBusyState below reports both
		 halves of that. It drove a progress bar from then until 2026-09-10; it drives the job note now.)

		Called from the WORKER thread. Like every Note* here it is safe from anywhere.
		@param busy IN true when the wait has passed the threshold, false when the work ended.
	*/
	void NoteBusy(bool busy);

	/** Still busy - give the UI half a turn.

		NoteBusy CHANGES A STATE AND THEREFORE FIRES ONCE; this fires every time, and it has to:
		 each one is the UI half's chance to bring the job note's seconds up to date while the main
		 thread is inside a script. (Until 2026-09-10 it also moved a progress bar, and moving the bar
		 pumped the event queue so that its Cancel button could be seen; the bar went that day.)

		Called from the WORKER thread, a few times a second, only while a request is already
		 running long. It does nothing when nobody is waiting.
	*/
	void PokeBusy();

	// (NoteCancelReport / GetCancelReport - what the busy bar's Cancel did, for GET /status - stood here
	//  until 2026-10-12, written by nothing since the bar went on 2026-09-10. A lesson of theirs is worth
	//  keeping: a diagnostic that lives on the thing being diagnosed disappears exactly when it is needed,
	//  so it is read through the listening thread, which survives everything.)

	/** Records what the UI half says a long job is doing (the bar's state until the bar went on
		2026-09-10). See IKIDMCPMenuBarState::SetBarState. */
	void NoteBarState(const std::string& state);

	/** Hands back the last thing the UI half said about a long job, for ping and GET /status. Empty
		when it has never said anything - which is itself an answer: no long job this session. */
	void GetBarState(std::string& out);

	/** Both halves of the busy flag, for GET /status - which is answered by the LISTENING thread
		and therefore still answers while the main thread is inside a script. That is the whole
		reason this is readable at all.

		A DIFFERENCE BETWEEN THE TWO IS THE MEASUREMENT: requested but not applied means the
		 posted message has not been delivered.
		@param requested OUT what the worker asked for.
		@param applied OUT what the main thread has taken delivery of.
	*/
	void GetBusyState(bool& requested, bool& applied);

	/** How long the current wait has been showing, in milliseconds, or -1 when nothing is.

		IT EXISTS FOR THE SECONDS (2026-08-30): the UI half writes "waiting for the main thread, Ns"
		 into the job note, so it needs the elapsed time rather than the yes/no that GetBusyState
		 gives it - one clock, here, rather than a second copy over there. (It first served the
		 progress bar's threshold; the bar went on 2026-09-10.)
		Counted from the moment the wait was ANNOUNCED, not from when the request arrived.
	*/
	int32 GetBusyMs();

	/** Raises the notification the UI half listens for, right now.

		MAIN THREAD ONLY, and there is exactly one caller: KIDMCPCrossing, delivering a change
		 that was recorded on another thread. Everything else calls a Note* function and lets this
		 happen by itself. */
	void RaiseNotification();
}

#endif // __KIDMCPMenuBar_h__

// End, KIDMCPMenuBar.h.
