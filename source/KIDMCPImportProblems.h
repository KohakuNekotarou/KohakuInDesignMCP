//========================================================================================
//
//  KIDMCPImportProblems.h - what InDesign skipped reading an IDML or a snippet (2026-12-17)
//
//  InDesign's INX reader (IDML, INX, IDMS snippets) is lenient: an element or a property it does not know, a reference to
//  nothing, a value it refuses - it leaves each out and opens or places the rest without a word (measured 2026-12-17: only
//  XML that does not parse stops it, error 97447). This file listens to what the reader itself reports, through the one
//  official way in: IINXErrorHandler, installed with IINXManager::SetINXErrorHandler (sample source/sdksamples/inxerrorlogging).
//
//  Told to:
//    - a script: app.kesImportProblems (the last import's lines) and app.kesCheckFile(file) (a file read and nothing kept);
//    - a person: one warning after an open or a placing - by hand, by a script or by a call of the door's (2026-12-18), not under
//      a script's userInteractionLevel NEVER_INTERACT - shown by the UI half once nothing runs (app.kesImportAlert turns it off).
//
//  NOTHING THE READER SAYS IS THROWN AWAY (2026-12-18): what is harmless - what InDesign's own export writes and its own
//   reading refuses, and the errors IINXErrorHandler.h lists as no problem - is kept apart, marked, and left out of the three
//   above unless asked for: app.kesImportMessages (every line of the last reading), app.kesCheckFile(file, true), and the
//   person's warning with app.kesImportAlertHarmless (KMCP > Preferences, as app.kesImportAlert is). A list of what is
//   harmless, hidden for good, would leave a person no way to see what the plug-in judged for them.
//
//  ONE SLOT: InDesign keeps a single creator. The one installed before this plug-in's is read at startup, every handler of
//   ours makes one of it too and passes each call on, and it is put back at shutdown.
//  THE CREATOR IS CALLED FOR IMPORTS AND EXPORTS IN OTHER THREADS TOO (IINXManager.h): a handler keeps its own session and
//   only collects text; what it hands on goes under a mutex. Exports are not reported.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPImportProblems_h__
#define __KIDMCPImportProblems_h__

#include <string>
#include "ScriptingDefs.h"

class IScript;
class IScriptRequestData;

namespace KIDMCPImportProblems
{
	/** The application labels (KIDMCPAppLabel) the person's two choices are kept in - written by the script properties and by
		the UI half's items under KMCP > Preferences, so the names stand here once. */
	const char* const kAlertLabel = "kesImportAlert";					///< "off": no warning. None (on) by default.
	const char* const kAlertHarmlessLabel = "kesImportAlertHarmless";	///< "on": the warning lists the harmless lines too. None (off) by default.

	/** The handler's creator installed in InDesign's INX manager, after the one already there. Main thread, at startup. */
	void Install();

	/** The creator found at Install put back, when ours is still the one installed. At shutdown. */
	void Shutdown();

	/** The imports not yet told in an answer, in words - "" when none. Said once: each is told at most one time. Any thread.
		(The MCP edition's answers - KIDMCPMcpNotices.) */
	std::string TakeNotice();

	/** app.kesImportProblems and app.kesImportMessages (read only), app.kesImportAlert and app.kesImportAlertHarmless (read and
		write). */
	ErrorCode Access(ScriptID propID, IScriptRequestData* data, IScript* script, std::string& why);

	/** app.kesCheckFile(file): the file read as InDesign reads it - an IDML or INX opened without a window, a snippet imported
		into a document of its own - with nothing of it kept; the lines of what InDesign skipped returned, and the harmless ones
		too, marked, when its second argument is true. */
	ErrorCode Check(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPImportProblems_h__

// End, KIDMCPImportProblems.h.
