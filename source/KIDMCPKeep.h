//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - THE keep TOOL (2026-10-28 - the C++ strengths plan T2: several pieces of InDesign
//  information kept at once): copies of page items and of
//  text held aside under names, each in a private scrap of its own - a data exchange controller of this plug-in's
//  (CDataExchangeController). Not the clipboard (the person's), not the selection, not
//  a document (a hidden one shows in app.documents and sends the open and close events). take / list / describe /
//  put_back / drop / drop_all.
//  HOW - the measured ways of copy-mechanism-research and KIDMCPTaskStore: IN, page items by ONE kCopyCmdBoss into the
//   store's page item handler, text by ITextUtils::QueryCopyStoryToEndCommand into a new story of the store; OUT, page
//   items by kDuplicateCmdBoss onto a spread layer of the active document (offset 0: they land where they stood on their
//   spread), text by QueryCopyStoryCommand into a story at an index - one command, one undo step of the person's.
//   kDuplicateCmdBoss INTO a store crashed InDesign (KIDMCPTaskStore.h) - never used that way. A text range must lie in
//   one story thread (a copy across threads crashed - copy-mechanism-research rule 2): checked before the copy.
//  ONE STORE A COPY, its scrap named "temp": InDesign makes that scrap's file as a temporary one of a unique name and
//   deletes it when the store is let go (any other name's file stays in InDesign's Caches folder after InDesign quits -
//   KIDMCPKeep.cpp, GetScrapDBFileName). A copy outlives the document it
//   came from (measured, copy-mechanism-research) - a closing document takes nothing here.
//  In memory only (kNoUndoSupport scraps): a restart drops them. MAIN THREAD ONLY.
//
//========================================================================================

#ifndef __KIDMCPKeep_h__
#define __KIDMCPKeep_h__

#include <string>
#include <vector>
#include "UIDRef.h"			// UID, IDataBase - what put_back placed

namespace KIDMCPKeep
{
	/** One call's arguments, as the tool's schema names them. */
	struct Request
	{
		std::string	action;		// take | list | describe | put_back | drop | drop_all
		std::string	name;
		std::string	items;		// take: page item ids, "12,34" (the DOM's pageItem.id), of the active document
		std::string	story;		// take / put_back text: "u109", as text_attributes lists it
		std::string	range;		// take text: "from-to" (to excluded), in one thread
		std::string	layer;		// put_back items: the layer's name (default: the layer they were taken from)
		int			page;		// put_back items: the page (from 1, document order; default: the page taken from)
		int			at;			// put_back text: the text index to insert at
		bool		hasPage;
		bool		hasAt;
		// (2026-11-03, the DOM's app.kesKeep / kesPutBack used as a script writer would - a document held by name, not in front)
		IDataBase*	db;			// take / put_back items: the document to take from or put into; nil = the active document (the tool's)
		UIDRef		storyRef;	// take / put_back text: the story itself; invalid = story above, by its id in the active document
		// take: the DOM's same name again - the new copy stands beside the one it replaces until that goes, one over the most
		// (2026-11-03, the re-check: with twenty kept, replacing one was refused as a twenty-first)
		bool		replacing;
		Request() : page(0), at(0), hasPage(false), hasAt(false), db(nil), storyRef(nil, kInvalidUID), replacing(false) {}
	};

	/** What put_back placed (2026-11-03 - app.kesPutBack returns it): the new page items, or the story and range of the text
		inserted. */
	struct Placed
	{
		IDataBase*			db;
		std::vector<UID>	items;
		UID					story;
		int32				at;
		int32				length;
		Placed() : db(nil), story(kInvalidUID), at(0), length(0) {}
	};

	/** @return false when the call was refused or failed (out says why). placed, when given, is filled by a put_back. */
	bool Run(const Request& request, std::string& out, Placed* placed = nil);

	/** The copies kept, by name, in the order taken (2026-11-03 - app.kesKept). */
	void Names(std::vector<std::string>& out);

	/** A copy's name changed (2026-11-03 - app.kesKeep taking a name again takes under another first). false when none is so named. */
	bool Rename(const std::string& from, const std::string& to);

	/** Every copy let go - at shutdown (the stores are this DLL's). */
	void Shutdown();
}

#endif // __KIDMCPKeep_h__

// End, KIDMCPKeep.h.
