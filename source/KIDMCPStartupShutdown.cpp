//========================================================================================
//
//  Kohaku InDesign MCP (model half): startup and shutdown.
//
//  Everything that has to be standing before anybody asks starts here, and everything that must
//  not outlive this DLL stops here (the two lists are on Startup and Shutdown below). It began for
//  the pipe's listening thread - the one thing KT never solved, because KT had no shutdown service
//  when the pipe was written there, so forgetting to send "stop" left a thread standing (KT's
//  KTPipeProbe.h said so in its own comment; it went with KT's experiments on 2026-10-05, tag
//  kt-experiments-2026-10-05).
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
#include "KIDMCPCommandEvents.h"		// Shutdown - the command event's timer (2026-11-09)
#include "KIDMCPValuesTool.h"	// Shutdown / TaskReleased - what the values tool and the task start hold
#include "KIDMCPIndex.h"
#include "KIDMCPPurgeWatch.h"	// InDesign's memory purges, counted - a low-memory one trims every undo history (kesTrial reads them too)
#include "KIDMCPDefaultsSize.h"	// the Defaults' size at startup, for ping
#include "KIDMCPClipboard.h"	// Shutdown - a kept clipboard
#include "KIDMCPTextFoci.h"		// Shutdown - text_focus's marks (story.kesPin's)
#include "KIDMCPKeep.h"			// Shutdown - keep's stores (app.kesKeep's)
#include "KIDMCPImageExport.h"	// Shutdown - a recording left going (kesRecordWebP), and the file it last wrote

/** Implements IStartupShutdownService for the model half of Kohaku InDesign MCP. */
class KIDMCPStartupShutdown : public CPMUnknown<IStartupShutdownService>
{
public:
	KIDMCPStartupShutdown(IPMUnknown* boss) : CPMUnknown<IStartupShutdownService>(boss) {}
	virtual ~KIDMCPStartupShutdown() {}

	/** Starts what has to be standing before anybody asks: the crash marker and the crash watch, the
	    thread crossing, the named-pipe listener and the command watcher's guard - and, when this
	    machine has asked for them, the HTTP door and the input switch.

	    AND THE HTTP DOOR, BUT ONLY WHEN THIS MACHINE'S SETTINGS FILE ASKS FOR IT (2026-09-04).
	    The default is still OFF and the reason it is OFF has not changed: leaving a port open on
	    every machine that installs this plug-in needs a better reason than convenience (user's
	    decision, 2026-08-25). What the file records is narrower than that - "the person at THIS
	    machine has ticked the menu item" - so the two are not in conflict. A missing file, an
	    unreadable one, or one that does not name the setting all mean NO (KIDMCPSettings.h): the
	    safe direction is the door staying shut.
	    WHY HERE AND NOT LATER: the pipe already listens from Startup, so a listener starting at
	    this point is a shape this plug-in has run with since 2026-08-25 rather than a new risk.

	    KIDMCPCrashMark GOES FIRST, and the order is the design. It reads what the previous run
	    left behind before anything else in this plug-in can be the reason a new marker is written,
	    so what it reports is always about the process that is gone rather than this one.

	    KIDMCPCmdWatch::Install() PUTS AN INTERCEPTOR ON THE PATH OF EVERY COMMAND, FOR THE
	    WHOLE SESSION, and that is deliberate rather than an oversight - see rule 3 in
	    KIDMCPCmdWatch.h. What is resident is the guard (one flag per database, set from a callback
	    that runs anyway); the RECORDER, which copies an item list per command, stays opt-in and is
	    still switched on by verify action="watch". The guard has to be in place before the event
	    it reports, because that event is a person typing into the document and they do not arm
	    instruments first. It never returns anything but kCmdNotHandled, so a command's fate is
	    the same as if this plug-in were absent. */
	virtual void Startup()
	{
		KIDMCPCmdWatch::Install();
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
	    (Alert interception's release and app.kmcpDefer's stood on this line until both were retired
	    on 2026-10-11.)

	    KIDMCPHttp::Stop() is called unconditionally even though the HTTP door is normally shut. It
	    is written to be safe when nothing is listening, and "only stop it if we started it" is
	    the shape of bug this whole arrangement exists to avoid.

	    KIDMCPVerify::Clear() WAS MISSING FROM THIS LIST AND ITS HEADER SAID OTHERWISE. That
	    header has always read "Called at shutdown so the buffers do not outlive the document", and
	    a grep on 2026-08-30 found the function had NO CALLER AT ALL - so the sentence was never
	    true rather than having gone stale. It holds two whole-document snippets (tens of kilobytes
	    each) and, since the pixel instrument, page rasters that are megabytes apiece. The repair
	    is to give it the caller it advertises rather than to soften the claim: every sibling
	    module on this line is here for the same reason.

	    THE A/B PAIR USED TO BE CLEANED UP HERE TOO - it wrote a second document to disk, so a
	    crash-restarted session had to remove a file it could not otherwise know about. That route
	    is gone (2026-09-02): the previous state is whole-document INX held in memory (KIDMCPInxCache,
	    a database clone until 2026-10-12), so there is nothing left on disk. The task start's clone (or, in
	    a build without it, the private scrap) is let go below (KIDMCPTaskSource::Drop - a clone is deleted
	    only while its document still answers; the scrap's Cleanup removes the scrap's file).

	    THE CRASH WATCH AND THE MARKER GO LAST, the mirror of Startup: a fault anywhere above is
	    still recorded, and the marker that says "this run ended cleanly" is removed only once
	    everything else has stopped. */
	virtual void Shutdown()
	{
		KIDMCPIndex::Shutdown();		// the document indexes' databases (2026-11-17) - after the door, so no statement can come
		KIDMCPCmdWatch::Shutdown();
		KIDMCPCommandEvents::Shutdown();	// the command event's timer (2026-11-09) - it holds a function of this DLL's
		KIDMCPClickEvents::Shutdown();		// the click events' timer (2026-12-11) - the same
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
