//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the document index: a document's numbers as SQL tables, kept fresh in memory (2026-11-17).
//
//  WHY: the ears - capture is how a document is seen; this is how its numbers are heard: one SQL statement, its rows (about a
//   millisecond once a table is read, against one
//   to two and a half seconds a question walking the DOM - the spike).
//   The tool `sql` (KIDMCPSqlTool) and document.kesQuery / kesIndexTable (KIDMCPScriptProvider) are its two doors.
//  WHAT IT HOLDS: KIDMCPIndexSchema's tables (or a caller's own), each read through the DOM's providers the way
//   KIDMCPAllValues reads (AccessProperties, the engine told a script is running, the document kept clean) into a database of
//   its own in memory (KIDMCPSqlite: SQLite from the carried CPython; nothing on disk). Schema "before": each table as it was
//   before its last read; "meta": tables, columns, changes.
//  NEVER STALE: a table a statement names is read again first when the document's seal moved since its read - the command
//   watcher's generation and the undo history's seal (KIDMCPValuesTool's StillTrue): a command, an undo, a redo, a step thrown
//   away, a trial (measured 2026-11-17: each moves it). What it names is taken from the statement's text (KIDMCPSqlite::NamesIn).
//  CHECKED: each read is compared, for some parents' counts and a dozen cells, with the handler's way - what a script gets; a
//   table that disagrees answers nothing until a read of it agrees.
//  MAIN THREAD ONLY (the DOM; the guide's rule). One index for each open document, let go when it closes (KIDMCPDocWatch).
//
//========================================================================================

#ifndef __KIDMCPIndex_h__
#define __KIDMCPIndex_h__

#include "KIDMCPSqlite.h"

#include <string>
#include <vector>

class IDataBase;
class IDocument;

namespace KIDMCPIndex
{
	/** What a statement answered. */
	struct Answer
	{
		std::vector<std::string>							fColumns;
		std::vector<std::vector<KIDMCPSqlite::Value> >		fRows;
		size_t												fTotal = 0;		///< every row, those beyond the rows kept too
		std::vector<std::string>							fReads;			///< a line for each table it named: read again, and why - or as read so long ago
		/** check_tamper: the tables whose changed cell the check caught, those it missed, and those it could change none in
			(read from the text itself, or no cell to change). The changed cell is put back either way. */
		std::vector<std::string>							fTamperCaught;
		std::vector<std::string>							fTamperMissed;
		std::vector<std::string>							fTamperNone;
	};

	/** One statement of a caller's, on this document's index. @param maxRows IN at most this many rows kept (fTotal counts all).
		@param tamper IN KIDMCP's own self-test: each table it names is read again, one cell the check re-reads changed in the table
		first and put back once compared - Answer's fTamper* say whether the check caught it; the statement is answered as ever. */
	bool Query(IDocument* doc, const std::string& sql, const std::vector<KIDMCPSqlite::Value>& parameters, size_t maxRows, bool tamper,
			   Answer& out, std::string& why);

	/** A table of this document's index defined - or a default one redefined - from what a caller writes: its objects
		("stories/tables/cells") and its columns ("contents", "row=parentRow.index"). Columns empty: a table of the caller's
		dropped (a default one put back). @param names OUT the columns' names now. */
	bool Define(IDocument* doc, const std::string& table, const std::string& objects, const std::vector<std::string>& columns,
				std::vector<std::string>& names, std::string& why);

	/** The tables of this document's index, a line each: name, objects, columns, rows, how old. */
	bool Describe(IDocument* doc, std::string& out, std::string& why);

	/** (2026-11-17) One table of this document's index as it stands now - read again first when the document moved since its last
		read, within `maxSeconds` - for the ear of a document too big to read every value of (KIDMCPValuesTool). Its columns, then
		its rows in the order the read made them. @param readAgain OUT it was read now (first, or again). false (and why) when it
		could not be read in time, has no such table, or does not agree with the DOM. */
	bool TableRows(IDocument* doc, const std::string& table, int maxSeconds, std::vector<std::string>& columns,
				   std::vector<std::vector<KIDMCPSqlite::Value> >& rows, bool& readAgain, std::string& why);

	/** A document closing: its index let go (KIDMCPDocWatch, beside KIDMCPValuesTool::Forget - the same address hazard). */
	void Forget(IDataBase* db);
	/** Every index let go (the session ending). */
	void Shutdown();
}

#endif // __KIDMCPIndex_h__

// End, KIDMCPIndex.h.
