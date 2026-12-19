//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the document index's notes table (2026-12-02): every note of the document's text a row, read
//  in C++ from the text itself.
//
//  WHY NOT A TABLE OF DOM PATHS like the others (KIDMCPIndexSchema): the DOM's story.notes leaves out a note in a table cell and
//   one in hidden conditional text (another plug-in's note kind, measured 2026-12-01).
//   Each story's notes are its owned items of class kNoteDataBoss (IItemStrand::CollectOwnedItems over the whole text - its
//   table cells and footnotes are threads of the same model), as another plug-in's code reads them.
//  A ROW: the note's id (Note.id - its UID), the story its anchor is in and the anchor's index there, the place (body, table
//   cell, footnote), hidden (1 in hidden conditional text or deleted text, on no page), the page the anchor is set on (NULL when
//   overset or hidden), the author, created and modified (local time, YYYY-MM-DD HH:MM:SS), collapsed, chars and its text.
//  NOTHING IS WRITTEN and nothing composed beyond what KIDMCPIndex's read composes first; the page comes by the parcel route
//   (no IFrameList::QueryFrameContaining - KIDMCPRubyWhere's QueryColumnAt says why). The main thread only.
//
//========================================================================================

#ifndef __KIDMCPIndexNotes_h__
#define __KIDMCPIndexNotes_h__

#include "KIDMCPIndexSchema.h"
#include "KIDMCPSqlite.h"

#include <string>
#include <vector>

class IDocument;

namespace KIDMCPIndexNotes
{
	/** The table as the index lists it: "notes", what it holds, its key (id) and its columns - marked native (fNative). */
	KIDMCPIndexSchema::Table Table();

	/** Every note of the document's text, a row each, in Table()'s columns. False (and why) when the stories cannot be read. */
	bool Read(IDocument* doc, std::vector<std::vector<KIDMCPSqlite::Value> >& rows, std::string& why);
}

#endif // __KIDMCPIndexNotes_h__

// End, KIDMCPIndexNotes.h.
