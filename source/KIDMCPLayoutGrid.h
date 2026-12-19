//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - page.kesUseMasterGrid and page.kesGridStartingPoint (2026-11-09, the second net of IDML
//  against the scripting DOM).
//
//  WHAT A SCRIPT GETS: a page's layout grid - whether it is its master's, and where it starts - which an IDML writes as the
//   page's UseMasterGrid and GridStartingPoint and the scripting DOM has no name for (the DOM's page.gridData is the grid's
//   font, size and spacing; LayoutGridDataInformation is the application's and the document's defaults).
//  HOW: the page's own ICJKLayoutGridData read; set through kSetCJKLayoutGridDataCmdBoss, as SnpModifyLayoutGrid.cpp does -
//   the command carries both values, so the one not given is the page's own and stays as it was. One undo step, InDesign's
//   own ("Apply Layout Grid Settings" - the step IDML's import makes for the same two, measured 2026-11-09 with
//   a probe).
//  Not in IDML themselves (KIDMCP.fr: kNotSupported for the INX script managers) - InDesign writes the two there already.
//
//========================================================================================

#ifndef __KIDMCPLayoutGrid_h__
#define __KIDMCPLayoutGrid_h__

#include <string>
#include "ScriptData.h"		// ScriptID

class IScript;
class IScriptRequestData;

namespace KIDMCPLayoutGrid
{
	/** page.kesUseMasterGrid (true or false) / page.kesGridStartingPoint (IDML's spelling): read, or set by
		kSetCJKLayoutGridDataCmdBoss. What is refused is said in `why`.
		@param propID IN p_KIDMCPUseMasterGrid or p_KIDMCPGridStartingPoint. */
	ErrorCode Access(ScriptID propID, IScriptRequestData* data, IScript* page, std::string& why);
}

#endif // __KIDMCPLayoutGrid_h__

// End, KIDMCPLayoutGrid.h.
