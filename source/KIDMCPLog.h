//========================================================================================
//
//  KIDMCPLog.h - the command log's memory.
//
//  WHAT IT IS FOR: a log as a dialog - the commands the command interceptor sees, flowing past, and what a Python script
//  printed where nobody was reading, each kind shown or hidden, and a save. What happened, line by line: the commands InDesign
//  processed (KIDMCPCmdWatch's interceptor) and the output of Python scripts (KIDMCPPythonLang).
//
//  HELD WHETHER OR NOT THE DIALOG IS OPEN (2026-11-08): the last 2,000 lines, so what ran before it was opened
//  is in it when it opens. IN MEMORY ONLY: nothing here is written to the PC (the dialog's Save... writes where the person chooses).
//  The dialog (KIDMCPUI's KIDMCPUILogDialog) reads it through IKIDMCPLogReader.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPLog_h__
#define __KIDMCPLog_h__

#include <string>
#include <vector>

class ICommand;

namespace KIDMCPLog
{
	/** What a line is about. These numbers cross to the UI half (IKIDMCPLogReader): add new ones, never renumber. */
	enum Kind { kCommand = 1, kOutput = 5 };		// (2, 3, 4 and 6 are the MCP edition's)

	/** A command line's flags (Lines' `flags`). The dialog's main view shows a command with none of them; its All commands box
		shows every one. These numbers cross to the UI half: add new ones, never renumber. */
	enum Flag
	{
		kInner    = 1,	// processed inside another command's work (AddCommand says how that is told)
		kNameless = 2,	// it has no name of its own - nothing the Undo menu could call a step
		kListed   = 4	// one this plug-in hides from the main view (KIDMCPLog.cpp's kQuietClasses - grown as they are met)
	};

	/** Lines held: the oldest goes when one more comes. */
	const size_t kKeep = 2000;

	/** A command InDesign is about to process - from KIDMCPCmdWatch's interceptor, for every command that is not KIDMCP's own
		housekeeping. Its line: its undo name (translated) and its boss's name (KIDMCPCmdNames) - in the MCP edition indented
		under a tool call still running - and its Flags - inner when it runs inside another command's work (the .cpp says how that is told - with public
		calls only), nameless, listed. Reads the command and nothing else, never the document;
		a command arriving on any thread but the main one is not logged (that is a
		background export's copy of a document). Never throws. */
	void AddCommand(ICommand* cmd);


	/** What a script wrote where nobody was reading (2026-11-15): a Python script's print - a .py of the Scripts panel or of a
		menu, a script another language ran, a function InDesign called back - and, when it failed, its traceback. One line for the run (`head`: the language,
		the script, how it ended) and one for each line of `text`, all of the kind kOutput; of more than kOutputLines lines the
		first and the last halves are kept and how many went between them is said. Any thread. Never throws. */
	const size_t kOutputLines = 400;
	void AddOutput(const std::string& head, const std::string& text);


	/** Every line held, oldest first - when anything changed since `generation` (a line added, a tool ended, a Clear); otherwise
		nothing is copied. Each line is the whole of it as the dialog shows it, the time first.
		@param kinds OUT the Kind of each line. @param flags OUT a command line's Flags (0 for the other kinds).
		@param firstSeq OUT the first line's number (lines are numbered one after another from the start; the next line's
			   number when none is held) - how the dialog keeps a person's place while the oldest lines go.
		@return the generation now - `generation` itself when nothing changed. */
	uint64 Lines(uint64 generation, std::vector<std::string>& texts, std::vector<int32>& kinds, std::vector<int32>& flags,
				 uint64& firstSeq);

	/** How many lines are held (at most kKeep). */
	int32 Held();

	/** Forgets every line held (the dialog's Clear). Lines already on their way keep coming. */
	void Clear();

	/** Lets go of the command AddCommand holds to tell inner commands apart. Main thread, at the plug-in's shutdown. */
	void Shutdown();
}

#endif // __KIDMCPLog_h__
