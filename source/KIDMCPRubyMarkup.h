//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP)
//
//  The ruby tool's NOTATION: HTML5 <ruby>/<rt> markup, built from what a paragraph holds and
//  parsed back into what to apply to it.
//
//  WHY HTML5 AND NOT A FORMAT OF OUR OWN. Mono ruby and group ruby are the same three
//  attributes wearing different values, and telling them apart is exactly where the caller gets
//  it wrong. Measured 2026-09-03, on the FIRST call of this feature's own design session: asking
//  for PER_CHARACTER_RUBY with the reading "kohaku" (in kana) over two kanji X and Y puts the WHOLE
//  reading on X and leaves Y bare - and InDesign reports nothing at all. The type was right;
//  the contents were wrong. This notation cannot express that mistake:
//
//      <ruby>XY<rt>kyou</rt></ruby>              one parent, one reading  -> GROUP
//      <ruby>X<rt>ko</rt>Y<rt>haku</rt></ruby>   parents split            -> PER CHARACTER
//
//  THE TYPE IS NEVER PASSED. The nesting decides it, so it cannot be forgotten or contradicted.
//  Three of the measured ways to get ruby wrong - no separator, too many segments, too few -
//  become unwriteable here rather than uncaught there. What remains is whether the READING is
//  right (the same kanji can read "itta" or "okonatta"), which no tool can decide and a person must read.
//
//  WHY THIS FILE TOUCHES NO SDK HEADER. The same line KIDMCPStoryDiff draws: strings in,
//  strings out, so the judgement can be built and run outside InDesign (a test program).
//  Everything needing the SDK - walking threads, reading the ruby strand, applying attributes -
//  lives in KIDMCPRuby. Keep decisions on this side of that line, and reading on the other.
//
//  @warning EVERY MESSAGE PRODUCED HERE IS ASCII. These strings travel to an MCP client, and a
//   non-ASCII literal in this plug-in's sources builds cleanly and then garbles at run time when
//   the character exists in CP932. Quoted DOCUMENT TEXT is different:
//   it arrives as UTF-8 data and is passed through untouched.
//
//
//========================================================================================

#ifndef __KIDMCPRubyMarkup_h__
#define __KIDMCPRubyMarkup_h__

#include <string>
#include <vector>

namespace KIDMCPRubyMarkup
{
	/** One run of ruby inside ONE PARAGRAPH: the base characters it sits on, and what they read.

		POSITIONS ARE COUNTED WITHIN THE PARAGRAPH, in characters, from its first one. They are
		deliberately NOT story positions: this file never sees a story, and the paragraph is the
		unit the whole tool works in - it is what is compared, what is applied, and what is
		reported (one unit, not three). KIDMCPRuby adds the
		paragraph's own start when it talks to the SDK.

		A MONO RUN COVERS EXACTLY ONE CHARACTER. InDesign pairs one segment with one parent
		character (measured: two segments over X and Y land as ko/haku; one segment over three kanji puts
		the lot on the first), so a mono run of two characters has no representation in the document.
		Parse refuses it and says how to write it instead. A GROUP run covers as many as it likes.

		fGroup MEANS NOTHING WHEN fLen IS 1, AND THAT IS NOT A DETAIL. Over a single parent
		character the two types compose identically - there is nothing to distribute - so the
		notation cannot tell them apart and does not try: <ruby>X<rt>okona</rt></ruby> parses as
		mono, InDesign's own default. But the ATTRIBUTE still differs, and the story diff calls a
		difference in it a change on purpose (KIDMCPStoryDiff.h: "fGroup IS NOT COSMETIC"). Reading
		a document and writing it straight back would therefore report a change nobody made.
		=> KIDMCPRuby DOES NOT WRITE kTAMojiRubyBoss FOR A ONE-CHARACTER RUN. It writes the reading
		  and leaves the type as the document has it, and the round trip stays still.
		Found while writing the parser, not while designing it: "one character means mono and
		 group are the same" is true of the COMPOSITION and false of the ATTRIBUTES, and looking
		 at either one alone misses it.
	*/
	struct Run
	{
		int			fAt;		///< base text start, in CHARACTERS from the start of the paragraph
		int			fLen;		///< how many base characters it covers. 1 for every mono run
		std::string	fReading;	///< UTF-8. @warning never empty - an empty reading IS no ruby,
								///< which is the SDK's own rule (IRubyStyle.h:108)
		bool		fGroup;		///< group ruby, against mono. @warning meaningless when fLen == 1

		Run() : fAt(0), fLen(0), fGroup(false) {}
		Run(int at, int len, const std::string& reading, bool group)
			: fAt(at), fLen(len), fReading(reading), fGroup(group) {}
	};

	/** One paragraph with the number the tool prints beside it.

		THE NUMBER IS PRINTED SO THAT NOBODY HAS TO COUNT. Counting paragraphs is the one
		step this design removed on purpose - a number that is copied cannot be miscounted - and
		it is also why a caller may send back ONLY the paragraphs it changed.

		THE NUMBER IS NOT THE PROOF. Paragraph numbers move when paragraphs are added, so the
		number only says where to look; whether it is the right place is settled by comparing the
		text itself. Same shape as the measurement this whole file exists for: the type said
		PER_CHARACTER and the contents were still wrong, so check the contents.
	*/
	struct Numbered
	{
		int			fIndex;		///< the number printed as [n]
		std::string	fMarkup;	///< that paragraph in the notation

		Numbered() : fIndex(0) {}
		Numbered(int index, const std::string& markup) : fIndex(index), fMarkup(markup) {}
	};

	/** Writes one paragraph as notation: its text with <ruby> wrapped around the runs.

		@param text the paragraph's text, UTF-8, WITHOUT the trailing break character.
		@param runs its ruby, in any order - they are sorted here. Runs that overlap, that
			run past the end of the text, or that carry an empty reading are dropped rather
			than written, because a notation that cannot be parsed back is worse than a
			missing mark: the round trip is the whole safety argument.
		@return the paragraph in notation. Text outside every run is copied through with
			'<' and '&' escaped.
	*/
	std::string Build(const std::string& text, const std::vector<Run>& runs);

	/** Reads one paragraph of notation back into plain text and the ruby to apply.

		THE PLAIN TEXT IS THE POINT. What comes out in text is what the document must
		already say for the ruby to be applied at all; KIDMCPRuby compares it character by
		character and refuses the paragraph when it differs. That is what makes it impossible
		for this tool to write body text: it never carries any.

		@param markup one paragraph, as Build wrote it or as a caller edited it.
		@param text OUT the base text with every tag removed and entities decoded.
		@param runs OUT its ruby, in reading order, positions counted in the text just returned.
		@param error OUT ASCII, set only on failure, naming what is wrong and where.
		@return false on malformed markup, on a mono segment covering more than one character,
			on an empty reading, or on a <ruby> with no base text. **Nothing is applied when
			this returns false** - the caller reports the paragraph and moves to the next one.
	*/
	bool Parse(const std::string& markup, std::string& text, std::vector<Run>& runs,
			   std::string& error);

	/** Splits an apply payload - "[0] ...\n[2] ..." - into the paragraphs it names.

		ONE LINE IS ONE PARAGRAPH. A paragraph cannot contain a line break (that break is what
		ends it), so the payload needs no escaping and no continuation rule.

		@param payload the caller's text. Blank lines are skipped; the numbers need not be
			contiguous or in order, which is what lets a caller return only what it changed.
		@param out OUT one entry per line, in the order given.
		@param error OUT ASCII, set only on failure.
		@return false when a line does not begin with [n], or when a number is repeated -
			two edits of one paragraph cannot both be right, and picking one silently is
			the kind of guess this tool exists to avoid.
	*/
	bool SplitNumbered(const std::string& payload, std::vector<Numbered>& out, std::string& error);

	/** How many characters (code points, not bytes) a UTF-8 string holds.

		WHAT A SURROGATE PAIR COUNTS AS IS NOT SETTLED YET. TextIndex counts code points.
		whether the scripting DOM's characters[n] agrees is
		listed as unmeasured in the design document, and it matters because a name written with
		a plane-2 kanji is a real thing to put ruby on. This function counts code points.
	*/
	int CountChars(const std::string& utf8);
}

#endif // __KIDMCPRubyMarkup_h__

// End, KIDMCPRubyMarkup.h.
