//========================================================================================
//
//  Kohaku MCP for Adobe InDesign (model half): startup and shutdown.
//
//  Everything that has to be standing before anybody asks starts here, and everything that must
//  not outlive this DLL stops here (the two lists are on Startup and Shutdown below).
//
//  THE LISTENER STARTS HERE RATHER THAN WHEN A SCRIPT ASKS FOR IT. The pipe's whole value is
//  being reachable while the main thread is stuck behind a modal - and by the time that has
//  happened, no script can run to send "start". A listener that has to be armed in advance is a
//  listener that will one day not have been (2026-08-25). app.kmcpPipe = "stop"
//  remains, so it can still be turned off.
//
//  ***** THE THREADING DECLARATION IS IN KIDMCP.fr, NOT HERE. ***** A startup/shutdown boss in a
//  model plug-in is called on the startup and shutdown of every background thread as well, so a
//  Shutdown() that stops a listening thread would stop it the first time any background work
//  finished. The resource says kCMainThreadStartupShutdownProviderImpl for that reason. Do not
//  add an "am I on the main thread" guard in here instead: a guard can also skip the real
//  shutdown, and the SDK gives a threading policy precisely so this can be said properly.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IStartupShutdownService.h"

// General includes:
#include "CPMUnknown.h"
#include "PMString.h"			// the "start" command Run takes

// Project includes:
#include "KIDMCPID.h"
#include "KIDMCPCmdWatch.h"
#include "KIDMCPClickEvents.h"			// Shutdown - the click events' timer (2026-12-11)
#include "KIDMCPRecentActions.h"		// Shutdown - the recent actions' event timer (2026-12-13)
#include "KIDMCPCommandEvents.h"		// Shutdown - the command event's timer (2026-11-09)
#include "KIDMCPLog.h"			// Shutdown - the command log's held command (2026-11-08)
#include "KIDMCPValuesTool.h"	// Shutdown / TaskReleased - what the values tool and the task start hold
#include "KIDMCPIndex.h"
#include "KIDMCPPurgeWatch.h"	// InDesign's memory purges, counted - a low-memory one trims every undo history (kesTrial reads them too)
#include "KIDMCPDefaultsSize.h"	// the Defaults' size at startup, for ping
#include "KIDMCPClipboard.h"	// Shutdown - a kept clipboard
#include "KIDMCPTextFoci.h"		// Shutdown - text_focus's marks (story.kesPin's)
#include "KIDMCPKeep.h"			// Shutdown - keep's stores (app.kesKeep's)
#include "KIDMCPImageExport.h"	// Shutdown - a recording left going (kesRecordWebP), and the file it last wrote
#include "KIDMCPPythonLang.h"	// Shutdown - a Python that scripts started: what its scripts left to be done at the end (2026-11-13)
#include "KIDMCPImportProblems.h"	// Install / Shutdown - what InDesign skipped reading an IDML or a snippet: the INX error handler (2026-12-17)

/** Implements IStartupShutdownService for the model half of Kohaku MCP for Adobe InDesign. */
class KIDMCPStartupShutdown : public CPMUnknown<IStartupShutdownService>
{
public:
	KIDMCPStartupShutdown(IPMUnknown* boss) : CPMUnknown<IStartupShutdownService>(boss) {}
	virtual ~KIDMCPStartupShutdown() {}

	/** Starts what has to be standing before anybody asks. In the MCP edition: the file gate, the crash
	    marker and the crash watch, the thread crossing and the named-pipe listener - and, when this
	    machine has asked for them, the HTTP door and the input switch. In both editions: the command
	    watcher's guard, the Defaults' size and the purge watch.

	    THE HTTP DOOR OPENS HERE ONLY WHEN THIS MACHINE'S SETTINGS FILE ASKS FOR IT. The default is
	    OFF: leaving a port open on every machine that installs this plug-in needs a better reason
	    than convenience. What the file records is narrower than that - "the person at THIS machine
	    has ticked the menu item". A missing file, an unreadable one, or one that does not name the
	    setting all mean NO (KIDMCPSettings.h): the safe direction is the door staying shut.

	    KIDMCPCrashMark GOES FIRST, and the order is the design. It reads what the previous run
	    left behind before anything else in this plug-in can be the reason a new marker is written,
	    so what it reports is always about the process that is gone rather than this one.

	    KIDMCPCmdWatch::Install() PUTS AN INTERCEPTOR ON THE PATH OF EVERY COMMAND, FOR THE
	    WHOLE SESSION, and that is deliberate rather than an oversight - see rule 3 in
	    KIDMCPCmdWatch.h. What is resident is the guard (one flag per database, set from a callback
	    that runs anyway); the RECORDER, which copies an item list per command, stays opt-in and is
	    still switched on by verify action="watch". The guard has to be in place before the event
	    it reports, because that event is a person typing into the document and they do not arm
	    instruments first. It returns kCmdNotHandled for every command but the two it refuses (a paste from the
	    clipboard through the door, a save inside a trial's or a read's step - KIDMCPCmdWatch.h rule 1), so any
	    other command's fate is the same as if this plug-in were absent. */
	virtual void Startup()
	{
		KIDMCPCmdWatch::Install();
		// (2026-12-17) What InDesign skipped reading an IDML or a snippet - its reader's error handler installed, after the one
		//  there (KIDMCPImportProblems). Both editions.
		KIDMCPImportProblems::Install();
		// (2026-10-28) The Defaults' size as InDesign started - what ping measures its growth against (KIDMCPDefaultsSize) - and
		//  where the file is, which app.kesDefaultsSize reads in both editions.
		KIDMCPDefaultsSize::Remember();
		// (2026-10-17) Counting from the start: a purge before anybody connects trims histories a later reading meets - and
		//  one in the middle of app.kesTrial trims the undo history the trial compares (KIDMCPTrial), in both editions.
		KIDMCPPurgeWatch::Startup();
	}

	/** Stops BOTH listeners and WAITS for their threads to finish, then lets every instrument go.
	    Waiting is the point: a thread of ours still inside this DLL's code when the DLL unloads is a
	    crash whose visible symptom turns up much later, as a .pln that cannot be overwritten.

	    KIDMCPHttp::Stop() is called unconditionally even though the HTTP door is normally shut. It
	    is written to be safe when nothing is listening, and "only stop it if we started it" is
	    the shape of bug this whole arrangement exists to avoid.

	    KIDMCPVerify::Clear() lets go of what verify holds between calls, so that its buffers do not
	    outlive the document. The task start's clone (or, in a build without it, the private scrap)
	    is let go below (KIDMCPTaskSource::Drop - a clone is deleted only while its document still
	    answers; the scrap's Cleanup removes the scrap's file).

	    THE CRASH WATCH AND THE MARKER GO LAST, the mirror of Startup: a fault anywhere above is
	    still recorded, and the marker that says "this run ended cleanly" is removed only once
	    everything else has stopped. */
	virtual void Shutdown()
	{
		KIDMCPPythonLang::Shutdown();	// Python, when a script started it (2026-11-13) - after the door, so no script can start: atexit functions, files left open
		KIDMCPIndex::Shutdown();		// the document indexes' databases (2026-11-17) - after the door, so no statement can come
		KIDMCPImportProblems::Shutdown();	// the INX error handler's creator - a function of this DLL's - taken out (2026-12-17)
		KIDMCPCmdWatch::Shutdown();
		KIDMCPLog::Shutdown();			// the command log's held outer command (2026-11-08) - after the interceptor is gone
		KIDMCPCommandEvents::Shutdown();	// the command event's timer (2026-11-09) - it holds a function of this DLL's
		KIDMCPClickEvents::Shutdown();		// the click events' timer (2026-12-11) - the same
		KIDMCPRecentActions::Shutdown();	// the recent actions' event timer (2026-12-13) - the same
		KIDMCPPurgeWatch::Shutdown();	// before this DLL goes: InDesign's next purge would call into it
		KIDMCPClipboard::Shutdown();	// a kept clipboard (2026-10-28) - its bytes are this DLL's
		KIDMCPTextFoci::Shutdown();		// text_focus's marks (2026-10-28) - a focus of this DLL's class must not outlive it
		KIDMCPKeep::Shutdown();			// keep's stores (2026-10-28) - their controllers are this DLL's class
		KIDMCPImageExport::Shutdown();	// a recording left going, and the file the last one wrote (2026-11-13) - fresh values
	}
};

/* CREATE_PMINTERFACE
   Binds the C++ implementation class onto its ImplementationID.
*/
CREATE_PMINTERFACE(KIDMCPStartupShutdown, kKIDMCPStartupShutdownImpl)

// End, KIDMCPStartupShutdown.cpp.
