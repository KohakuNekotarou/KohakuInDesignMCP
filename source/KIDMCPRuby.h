//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP)
//
//  The `ruby` tool: reading a thread of text as HTML5 ruby notation, and applying an edited
//  notation back onto it.
//
//  WHAT THIS TOOL IS FOR, AND WHY IT EXISTS AT ALL. Putting ruby on text is something
//  run_extendscript can already do, so by this plug-in's own rule ("what a script can do is not
//  added") it should not be here. The exception was granted deliberately, and this is the reason:
//
//      Measured 2026-09-03, on the FIRST call of this feature's design session. Setting
//      rubyType = PER_CHARACTER_RUBY and rubyString = "U+3053U+306FU+304F" over the two characters U+7425U+73C0
//      put the WHOLE reading on U+7425 and left U+73C0 bare. The type was right. InDesign reported
//      nothing. Reading the attributes back could not tell it from the correct arrangement
//      except by whether the string happened to contain a space.
//
//  A per-character ruby with a reading for the whole word is not a mistake that might happen; it
//  is what happens. => THE VALUE HERE IS NOT THAT RUBY CAN BE APPLIED. It is that the mistake cannot.
//
//  THE SAFETY IS IN THREE PLACES, AND ONLY ONE OF THEM IS A CHECK:
//    1. THE NOTATION cannot express the wrong arrangements at all (KIDMCPRubyMarkup.h).
//    2. THE ROUND TRIP means the caller edits what was read rather than composing positions -
//       nothing is counted, so nothing is miscounted.
//    3. THE COMPARISON refuses any paragraph whose text is not already what the caller sent.
//       => THIS TOOL NEVER WRITES BODY TEXT. It carries none: the notation's plain form must
//         equal the document's, or the paragraph is left alone and reported.
//
//  THE THREAD IS THE UNIT, NOT THE STORY - the body, each table cell and each footnote alike.
//  They are the same shape in the text model (ITableTextContent.h), the walk that produces them
//  is one loop, and a cell counts its own characters from zero. Table ruby is therefore no harder
//  than body ruby, which is why it is here from the start rather than promised for later: the
//  address would have had to change to add it afterwards.
//
//
//========================================================================================

#ifndef __KIDMCPRuby_h__
#define __KIDMCPRuby_h__

#include <string>
#include <vector>

#include "TextRange.h"		// TextIndex
#include "UIDRef.h"			// UID

class ITextModel;

namespace KIDMCPRuby
{
	/** Lists the threads of the active document, with what each one holds.

		THE LISTING IS THE ADDRESS BOOK. Every id it prints can be handed straight back to
		Read and Apply, so a caller never builds one. It also says how many paragraphs each
		thread has and how many carry ruby, which is the answer to "where is there ruby at all"
		without reading anything.

		@param document IN which document: a 1-based index, part of its name, or empty for the
			ACTIVE one. THE SAME SPELLING capture AND twodoc TAKE (KIDMCPSnapshot::ChooseDocument),
			so "1" and "old.indd" mean the same thing wherever a document is named.
			WHY IT IS WORTH AN ARGUMENT: reading an old version beside a new one used to require
			 switching app.activeDocument, and the switch has consequences - another plug-in picks its
			 comparison Target from the active document, so moving it moves what is being compared
			 (measured 2026-09-03, where that was the thing in the way).
		@param out OUT the listing, or the reason there is none.
		@return false when there is no such document.
	*/
	bool List(const std::string& document, std::string& out);

	/** Reads one thread as numbered paragraphs of notation.

		@param id a thread id from List. An id naming nothing is refused rather than guessed at.
		@param paras "3-7", "3", "ruby" for only the paragraphs that carry some, or empty for the
			whole thread. Both ends are included. Anything else is refused rather than read as a
			number - ::atoi turns what it cannot read into 0, which would silently answer with
			paragraph 0.
		@param document IN which document; see List.
		(where - each ruby's place on the page, from the composed wax, with a capture rect - was an argument until
		 2026-10-13: unused for a month, it went in the tidy-up. KIDMCPRubyWhere stays: mark places text with it.)
		@param out OUT the paragraphs, each on its own line as "[n] <markup>".
		@return false when the id names nothing, or the range does not overlap the thread.
	*/
	bool Read(const std::string& id, const std::string& paras, const std::string& document, std::string& out);

	/** Applies edited notation to the thread it came from.

		PARAGRAPH BY PARAGRAPH, INDEPENDENTLY. Each one is parsed, compared against the
		document, and applied or refused on its own - so one paragraph the caller got wrong does
		not hold up the ninety-nine it got right (rather than all-or-nothing). The
		whole call is still ONE undo step, so a result that is not wanted goes back with one
		Ctrl+Z.

		A REFUSAL SAYS WHERE THE TEXT IS. When the paragraph at [n] does not match, the report
		 names the character that differs, and - if the sent text is elsewhere in the thread -
		 which paragraph it is actually in. A miscounted number then costs one more call rather
		 than putting ruby somewhere nobody asked for.

		@param id a thread id from List.
		@param document IN which document; see List. It must be the one the payload was READ from:
			the numbers in it are that thread's, and the text comparison is what catches the
			mistake if it is not.
		@param payload lines of "[n] <markup>". Only the paragraphs named are touched.
		@param out OUT what was applied and what was refused, with the reason for each refusal.
		@param undoName IN what the Edit menu should call this step. Empty takes a plain default.
			THE NAME WAS A LIE THE MOMENT THE FEATURE WORKED. A sequence with no name of its
			own is named after its FIRST command, and the first command here is the one that
			creates the ruby strand - so setting four readings left "Private Create Strand" in the
			Edit menu, naming an implementation detail of InDesign's rather than anything the
			caller did. Somebody looking for their own work would not find it, and somebody
			undoing blind would not know what they were undoing.
		@return false when nothing could be attempted at all (no such thread, unparseable
			payload). A payload where every paragraph was refused still returns true: the work
			was done, and its answer is that none of it matched.
	*/
	bool Apply(const std::string& id, const std::string& payload, const std::string& document,
			   const std::string& undoName, std::string& out);

	/** Where a piece of text is, in the story's own indices - for the mark tool, which lights it up.

		ASKED BY ITS WORDS FIRST, BY POSITION SECOND. When a client reads a paragraph and finds a
		doubtful phrase, what it holds is the paragraph number and the phrase, not a character
		offset - so `text` is the primary way, and a miscount cannot put the mark on the wrong
		characters. `at`/`length` (DOM characters within the paragraph, as ruby counts them) is
		for the mechanical case where a position is already known.

		THE DOM CHARACTER AND THE TextIndex PART COMPANY AT THE FIRST TABLE (KIDMCPTextRead), which
		 is why this goes through ReadParas' fCharAt table rather than adding an offset. */
	struct TextPlace
	{
		UID			fStory;
		TextIndex	fFrom;
		TextIndex	fTo;			// one past the last
		int			fPara;			// which paragraph it was found in
		int			fHits;			// how many times `text` occurred in the paragraphs searched
		std::string	fMatched;		// the characters covered, UTF-8

		TextPlace() : fStory(kInvalidUID), fFrom(0), fTo(0), fPara(-1), fHits(0) {}
	};

	/** @param id a thread id from List.
		@param document as List.
		@param para the paragraph to search, or -1 for every paragraph of the thread (text mode only).
		@param text what to find, UTF-8; empty means "use at/length".
		@param nth which occurrence when text occurs more than once, 1-based; 0 means the first.
		@param at, length DOM characters within `para`, when text is empty.
		@return false with `why` when nothing matched, the occurrence does not exist, or the
			position falls outside the paragraph. "not found" says how many hits there were and where,
			so the caller can correct the paragraph rather than guess. */
	bool Locate(const std::string& id, const std::string& document, int para, const std::string& text,
				int nth, int at, int length, TextPlace& out, std::string& why);

	/** A story's thread ids, as List prints them: its body (storyId itself) first, then each table cell's and each
		footnote's, in the order they stand in the story - for the mark tool, which looks for a phrase in a cell when no
		body has it (2026-12-15). false when the story's threads cannot be walked. */
	bool ThreadIds(ITextModel* model, const std::string& storyId, std::vector<std::string>& ids);

	/** text.kesClearRuby() (2026-10-05): all thirty ruby attributes off [at, at+len) - the clearing this tool's
		own Apply does (ClearOverridesCmd, through a command). kSuccess, or why InDesign refused. */
	ErrorCode ClearRuby(ITextModel* model, TextIndex at, int32 len);

	/** character.kesRubyOn / kesRubyBase (2026-10-05): whether a ruby a reader would SEE sits on the character at
		`at` - its reading holds something visible (a footnote marker carries rubyFlag with a control character as
		its reading, by InDesign's own doing) and its paragraph's composer draws ruby (DrawsRubyAndKenten: rubyFlag can be
		on with nothing drawn) - and, when it does, the base text its run covers, UTF-8. */
	bool RubyAt(ITextModel* model, TextIndex at, std::string& outBaseUtf8);

	/** Whether the paragraph at `at` is set by a composer that DRAWS ruby and kenten: InDesign's two Japanese composers
		(Adobe Japanese Paragraph / Single-line Composer) - the two SnpPerformTextAttrRuby.cpp refuses to run without.
		Under any other (the Adobe, Single-line and World-Ready composers - measured 2026-12-16 on 21.6.1: the page's
		pixels the same with ruby or kenten on and off) both are stored and nothing is drawn. true when it cannot be read
		(nothing is claimed); false with outComposer naming the composer when it is known. */
	bool DrawsRubyAndKenten(ITextModel* model, TextIndex at, std::string* outComposer);

	/** The sentence that says so, for an answer: why ruby or kenten in a paragraph shows nothing, and what to do. */
	extern const char* const kNotDrawnWhy;
}

#endif // __KIDMCPRuby_h__

// End, KIDMCPRuby.h.
