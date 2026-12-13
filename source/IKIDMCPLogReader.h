//========================================================================================
//
//  IKIDMCPLogReader.h
//
//  What the UI half's log dialog (KIDMCPUILogDialog) reads the command log through (2026-11-08 - KIDMCPLog.h has what the
//  log is and what it keeps).
//
//  ***** WHY AN INTERFACE *****
//
//  The log lives in the model half (KIDMCPLog: the command interceptor writes it, and Python's output); the dialog lives in the
//  UI half; they are separate DLLs. The crossing is this interface, added by the model half to kSessionBoss - one log for the
//  application, found where the dialog finds the session (2026-12-13; until then on the door's crossing boss).
//  Only ever ADD a method, at the END: the UI half calls these through the vtable.
//
//========================================================================================
#pragma once
#ifndef __IKIDMCPLogReader_h__
#define __IKIDMCPLogReader_h__

#include <string>
#include <vector>

#include "IPMUnknown.h"
#include "KIDMCPID.h"

/** The command log, read. On kSessionBoss. Main thread (the dialog's). */
class IKIDMCPLogReader : public IPMUnknown
{
public:
	enum { kDefaultIID = IID_IKIDMCPLOGREADER };

	/** Every line held, oldest first, when anything changed since `generation` - otherwise nothing is copied. Each text is the
		whole line as it is shown, the time first (UTF-8).
		@param generation IN what the last call returned; 0 the first time.
		@param kinds OUT each line's kind (KIDMCPLog::Kind): 1 command, 5 output.
		@param flags OUT a command line's flags (KIDMCPLog::Flag): 1 inner, 2 nameless, 4 one this plug-in hides from the main
			   view - the dialog's main view shows a command with none; 0 for the other kinds.
		@param firstSeq OUT the first line's number - lines are numbered one after another, so the dialog can tell how many of
			   the oldest went since it last read, and keep a person's place.
		@return the generation now: `generation` itself when nothing changed. */
	virtual uint64 Lines(uint64 generation, std::vector<std::string>& texts, std::vector<int32>& kinds, std::vector<int32>& flags,
						 uint64& firstSeq) = 0;

	/** How many lines are held - at most 2,000 (KIDMCPLog::kKeep). */
	virtual int32 Held() = 0;

	/** Forgets every line held (the dialog's Clear). */
	virtual void Clear() = 0;


	/** Runs one line of Python a person typed into the dialog (2026-11-15); the names a line makes are kept for the next. The
		line and what it gave - what it printed, then its last expression's value, or its error - go into the log as output
		lines (kind 5). While a Python script is running the line is not run, and the log says so. Added at the end. */
	virtual void RunLine(const std::string& python) = 0;

	/** Puts text (UTF-8) on the clipboard for the dialog's Copy, through the model half's KIDMCPClipboard - the way
		app.kesClipboardText sets it. Added at the end.
		@param why OUT why not, when it answers kFalse - the clipboard is then as it was, or empty when Windows refused. */
	virtual bool16 Copy(const std::string& utf8, std::string& why) = 0;
};

#endif // __IKIDMCPLogReader_h__
