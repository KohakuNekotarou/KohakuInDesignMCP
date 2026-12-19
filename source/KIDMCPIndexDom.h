//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the document index's door for scripts: document.kesQuery and document.kesIndexTable
//  (2026-11-17). The index itself is KIDMCPIndex; the tool `sql` is its other door (KIDMCPSqlTool). document.kesXPath
//  (2026-12-09) asks its tables as the tool xpath does (KIDMCPXPathTool), and hands back what it finds as the document's objects.
//
//  WHAT A SCRIPT GETS: [[column names], [row], ...] - an integer as a number (past 32 bits, a real: a 64-bit integer handed
//   back failed in ExtendScript with only the method's name), a real, a string, and
//   NothingEnum.NOTHING for NULL. At most 20,000 rows (ExtendScript slows past that):
//   more is refused with how many, so nothing comes back cut short.
//
//========================================================================================

#ifndef __KIDMCPIndexDom_h__
#define __KIDMCPIndexDom_h__

#include "IPMUnknown.h"		// ErrorCode
#include "OMTypes.h"		// ScriptID

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPIndexDom
{
	/** document.kesQuery(sql[, parameters]). */
	ErrorCode Query(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
	/** document.kesIndexTable(table[, objects][, columns]) - no columns: a table of the caller's dropped. */
	ErrorCode IndexTable(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
	/** document.kesXPath(expression) - what it finds: a Text for a stretch of a story, an object itself; then its values. */
	ErrorCode XPath(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPIndexDom_h__

// End, KIDMCPIndexDom.h.
