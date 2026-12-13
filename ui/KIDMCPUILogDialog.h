//========================================================================================
//
//  KIDMCPUILogDialog.h - the command log as a modeless dialog (2026-11-08): app.kesShowCommandLog() opens it, and in the MCP
//  edition the menu item KMCP > Command Log... too. KIDMCPUILogDialog.cpp has how it is made; the model half's KIDMCPLog.h has
//  what the log holds and why.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPUILogDialog_h__
#define __KIDMCPUILogDialog_h__

#include <string>

namespace KIDMCPUILogDialog
{
	/** Opens the log dialog - or brings the one open to the front (one copy only). Main thread.
		@param why OUT when false: why it is not open now (no dialogs here; its window closing at that moment; InDesign quitting).
		@return true when the dialog stands - opened now, or open already. */
	bool Open(std::string& why);

	/** At the UI half's Shutdown (2026-11-08): the timer stopped, the pointer's hook taken down and the window's procedure given
		back if the window still stands - each is a raw pointer into this DLL. Final: nothing is put up again. Main thread. */
	void Shutdown();
}

#endif // __KIDMCPUILogDialog_h__
