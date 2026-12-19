//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - THE text_focus TOOL (2026-10-28 - the C++ strengths plan):
//  named marks on text that follow it through typing,
//  deleting, a Change All, Undo and Redo - one text focus each, of KIDMCP's own class (KIDMCPTextFocus.h). Pin a range
//  by name (by its indexes, or by the text it holds), ask later where it is and what it covers, drop it.
//  WHY: a caller editing text by script points at it by position, and every edit before it shifts that - the commonest
//   way a several-step text job goes wrong. A mark moves with its text instead.
//  FOR THE CALLER, NOT THE DOCUMENT: nothing is saved, the document is not made modified, no undo step is added. A mark
//   lives while its document is open and this InDesign runs; a closing document takes its marks (kBeforeCloseDoc -
//   KIDMCPDocWatch), as every keyed-by-database thing here.
//  MAIN THREAD ONLY.
//
//========================================================================================

#ifndef __KIDMCPTextFoci_h__
#define __KIDMCPTextFoci_h__

#include <string>
#include <vector>
#include "UIDRef.h"			// PinRange / Where - a story

class IDataBase;

namespace KIDMCPTextFoci
{
	/** One call's arguments, as the tool's schema names them. */
	struct Request
	{
		std::string	action;		// pin | list | read | drop | drop_all
		std::string	name;
		std::string	story;		// pin: "u109", as text_attributes lists it
		std::string	document;	// pin: the document story and find look in - named as capture names one; empty = the active one
		std::string	range;		// pin: "from-to" (to excluded) or "from" (a caret)
		std::string	find;		// pin: the text to pin
		int			nth;		// pin with find: which occurrence, from 1
		bool		hasRange;
		bool		hasFind;
		bool		hasNth;
		Request() : nth(1), hasRange(false), hasFind(false), hasNth(false) {}
	};

	/** @return false when the call was refused or failed (out says why). */
	bool Run(const Request& request, std::string& out);

	/** THE DOM'S WAY IN (2026-11-03, text.kesPin / app.kesPinned / kesPins / kesUnpin - the tools' features a script user
		would find handy). The same marks as the tool's: one store, one set of names.
		PinRange: `name` on [from, to) of the story (to at most its last character but one); a mark of that name is moved, not
		refused. Where: where it is now - false when there is none, or its story or document went (it is let go then); lost set
		when an Undo or Redo it could not follow came (IsLost). Names: the marks there are, the gone ones let go. Unpin: the one
		named (1, or 0 when none), or - name empty - all (how many). */
	bool PinRange(const UIDRef& story, int32 from, int32 to, const std::string& name, std::string& why);
	bool Where(const std::string& name, UIDRef& story, int32& start, int32& end, bool& lost);
	void Names(std::vector<std::string>& out);
	int32 Unpin(const std::string& name);

	/** A document is closing (kBeforeCloseDoc, while it still stands): its marks are let go. */
	void ForgetDocument(IDataBase* closing);

	/** Every mark let go - at shutdown (a static container is emptied before the DLL goes). */
	void Shutdown();

	/** Characters [from, to) of a story's code points (KIDMCPTextRead::WholeCodePoints) as one line of UTF-8: a
		paragraph's end <para>, a tab <tab>, a forced line break <line>, every other invisible <U+XXXX>; `most` at most, cut
		says it was cut. (Shared with keep's describe, 2026-10-28 - one way of showing text, so the two say it alike.) */
	std::string ShownText(const std::vector<int32>& cps, int32 from, int32 to, size_t most, bool& cut);
}

#endif // __KIDMCPTextFoci_h__

// End, KIDMCPTextFoci.h.
