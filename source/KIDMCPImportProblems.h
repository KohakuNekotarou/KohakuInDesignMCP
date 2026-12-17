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
//    - a script: app.kesImportProblems (the last import's lines) and app.kesCheckImport(file) (a file read and nothing kept);
//    - a person: one warning after an open or a placing by hand, shown by the UI half (app.kesImportAlert turns it off).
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
	/** The handler's creator installed in InDesign's INX manager, after the one already there. Main thread, at startup. */
	void Install();

	/** The creator found at Install put back, when ours is still the one installed. At shutdown. */
	void Shutdown();

	/** The imports not yet told in an answer, in words - "" when none. Said once: each is told at most one time. Any thread.
		(The MCP edition's answers - KIDMCPMcpNotices.) */
	std::string TakeNotice();

	/** app.kesImportProblems (read only) and app.kesImportAlert (read and write). */
	ErrorCode Access(ScriptID propID, IScriptRequestData* data, IScript* script, std::string& why);

	/** app.kesCheckImport(file): the file read as InDesign reads it - an IDML or INX opened without a window, a snippet imported
		into a document of its own - with nothing of it kept; the lines of what InDesign skipped returned. */
	ErrorCode Check(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPImportProblems_h__

// End, KIDMCPImportProblems.h.
