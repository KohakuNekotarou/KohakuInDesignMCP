//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the tool `sql`: the document index's door for this server's caller (2026-11-17).
//
//  THE EARS, AS capture IS THE EYES: one SQL statement on a document's index (KIDMCPIndex), its rows as a short table of
//   text - a line of how many, a line for each table it named (read again, and why, or as read so long ago), then the rows
//   separated by " | ", a value's returns and tabs written \r \n \t, a value cut at 200 characters. action=tables lists the
//   tables; define / drop make a table of the caller's from DOM paths. The DOM's door is document.kesQuery.
//  MAIN THREAD (the index reads the DOM): this tool is answered where the values tool is.
//
//========================================================================================

#ifndef __KIDMCPSqlTool_h__
#define __KIDMCPSqlTool_h__

#include <string>

class IDocument;

namespace KIDMCPSqlTool
{
	struct Request
	{
		std::string	fAction;		///< query (default), tables, define, drop
		std::string	fQuery;
		std::string	fDocument;		///< its name; empty: the one in front
		std::string	fTable;
		std::string	fObjects;
		std::string	fColumns;		///< paths separated by commas
		int			fMaxRows = 100;
		bool		fTamper = false;
		bool		fJson = false;		///< as=json (2026-12-17, query alone): the answer as one JSON object - Run's comment says its members
	};

	/** @return false when out is an error. */
	bool Run(const Request& request, std::string& out);

	/** The document a call means: by its name, or the one in front (the active context's); nil, and why, when none is.
		The tools that read the index share it (xpath). */
	IDocument* ChosenDocument(const std::string& name, std::string& why);
}

#endif // __KIDMCPSqlTool_h__

// End, KIDMCPSqlTool.h.
