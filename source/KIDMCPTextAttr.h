//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP)
//
//  One story, handed over as the snippet XML that describes it - which is the only form in
//  which HOW THE ATTRIBUTES SIT ON THE TEXT can be read at all.
//
//  WHY THIS EXISTS, AND WHY THE DOM IS NOT ENOUGH (2026-09-01): a person judges text attributes
//  by looking at the text, while how the attributes SIT on it could only be found through the DOM -
//  could the story's snippet, handed over as it is, be read at a glance? Three things were then measured, in that order, and
//  each one turned out to be a different reason:
//
//    1. THE NESTING IS THE ANSWER. <ParagraphStyleRange> encloses <CharacterStyleRange> encloses
//       <Content>, so the range an attribute covers is the element it is written on. The DOM
//       hands back numbered ranges instead, and the enclosure - which is the part a reader wants
//       - is exactly what the numbering loses.
//    2. ONLY OVERRIDES ARE WRITTEN. A style range carries an attribute ONLY where it differs
//       from the style, so "is the style doing the work, or is a local override left behind?"
//       is answered by the attribute BEING THERE. This is not a thing this code computes - it
//       is what Adobe's exporter already does, which is why it cannot be got wrong here. Doing
//       the same through the DOM would mean walking the inheritance for every attribute (ruby
//       alone has 29 of them on Text) and getting all of them right.
//    3. THE UNITS ARE REAL POINTS. Measured the same day: pointSize=14 set through the DOM
//       came back from the snippet as PointSize="9.921259842519685", because this machine's text
//       size unit is Q - 14Q = 3.5mm = 9.92pt. THE DOM ANSWERS "14" WHEN ASKED AGAIN, so from
//       the DOM alone the discrepancy is invisible for ever.
//
//  AND IT IS NOT REACHABLE FROM A SCRIPT AT ALL: exportFile demands a path on disk and the
//   scripting DOM has no stream form (measured, and recorded in verify's own description).
//
//  THE XML BACKING STORE MUST NOT BE EXPORTED. Asking the snippet API for it crashed
//   InDesign outright the first time it was tried - in a test plug-in, whose code carried
//   the record (it went with that plug-in's experiments on 2026-10-05) and
//   named ISnippetExport.h:73-76 as the gentler warning ("returns kFailure"). IStoryList's
//   GetNthUserAccessibleStoryUID does not include the backing store, which is why the walk goes
//   through that and not through GetNthTextModelUID.
//   This used to say "when another plug-in first tried it" and to send the reader to
//   another plug-in's source. Both halves were wrong: a test plug-in ran the experiment that crashed, another plug-in
//   ported the export from a test plug-in the day AFTER (2026-08-20, whose subject line calls
//   it a port), and another plug-in then deleted its copy on 2026-09-03 when it dropped
//   the snippet route.
//
//  THE EXPORT ITSELF IS a test plug-in's shape, re-implemented rather than shared:
//   a test plug-in, another plug-in and this are separate plug-ins, so there is nothing to share across. Another plug-in held the
//   middle copy from 2026-08-20 until it dropped the snippet route on
//   2026-09-03, and a test plug-in's went on 2026-10-05 - so this is the one standing now. The one choice that
//   came with the shape is ExportInCopyInterchange rather than ExportPageitems - the InCopy form is
//   the one that gives a story's text as <Content> elements.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPTextAttr_h__
#define __KIDMCPTextAttr_h__

#include <string>
#include <vector>

#include "UIDRef.h"		// FindStory

/** Reading how attributes sit on the text of one story.
	@ingroup KIDMCP
*/
namespace KIDMCPTextAttr
{
	/** Lists the stories in the front document, with the id each one answers to.

		WHY A LISTING EXISTS AT ALL, AND IT IS THE SAME LESSON AS action='actions' (2026-09-01).
		A story id is useless to somebody who has no way to learn one: asking a caller for "u109"
		when nothing tells them u109 exists is the chicken-and-egg that made invoke_action
		unreachable without the source. => THE ENTRY POINT TAKES NO ARGUMENTS.
		(An origin flag - list the task-start copy's stories instead - stood here and on Read from
		2026-09-03 to 2026-10-12; retired with the copy's other readers. What changed
		since task start is verify's since-task-start.)
		@param out OUT the listing, or the reason there is none.
		@return false when no document could be reached.
	*/
	bool List(std::string& out, const std::string& document = std::string());


	/** One story's CHARACTERS, one line each - index, code point, the character, and what an invisible one is by what the
		text owns at that index (KIDMCPTextRead::OwnedName) - text_attributes chars= (2026-10-28, proposal 4 of another plug-in's page
		tables and notes run of 10-26: another plug-in took an endnote's reference for U+0005 and missed it; the DOM says
		FOOTNOTE_SYMBOL for a footnote's and an endnote's alike, and the answer - U+0004 and what is owned there - was found
		by reading this plug-in's source). Main thread; nothing is written.
		@param storyId IN as Read's - only a story of the user-accessible list.
		@param range IN "from-to" (to excluded) or "from" (200 from there) - the story's text indexes; 500 at most a call.
		@return false when the story or the range is refused (out says why). */
	bool Chars(const std::string& storyId, const std::string& range, std::string& out, const std::string& document = std::string());

	/** The story an id names, as Read and Chars find it - "u109" (hex, as the snippet writes Self), in the active
		document's user-accessible list only (an id outside it is refused: the XML backing store is one such, and exporting
		it crashes InDesign). (2026-10-28, for text_focus - one check, so the tools cannot come to accept different ids.)
		@return false when the id is refused (why says so). */
	bool FindStory(const std::string& storyId, UIDRef& found, std::string& why, const std::string& document = std::string());

	/** The ids of the active document's user-accessible stories, as FindStory takes them ("u109") - the list FindStory checks an
		id against. (2026-11-03, for text_focus pin's find with no story, which looks in each.) document: FindStory's and this
		one's - a document named as capture names one (2026-12-02, text_focus document=); empty = the active one.
		@return false when there is no active document or no list (why says so). */
	bool ListedStories(std::vector<std::string>& ids, std::string& why, const std::string& document = std::string());
}

#endif // __KIDMCPTextAttr_h__

// End, KIDMCPTextAttr.h.
