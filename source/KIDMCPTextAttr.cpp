//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP)
//
//  See KIDMCPTextAttr.h for what this answers and why the DOM cannot answer it.
//
//  THE FIRST VERSION FOLDED NOTHING OUT OF THE XML, DELIBERATELY. The plan was to drop the
//  branches that "do not matter" - and the plan was already wrong once, in conversation, before a
//  line was written: StoryPreference was on the list until it was asked whether it was useless,
//  and it carries StoryOrientation, which is whether the story is set vertically.
//  => A BRANCH DROPPED IS A BRANCH NOBODY CAN NOTICE THE LOSS OF. What goes and what stays was
//   decided AFTER reading real output (ShouldFold - six elements, none with a path to the text),
//   and what goes is FOLDED - named and counted - rather than deleted, the same rule this server
//   keeps everywhere else: what is cut is said rather than dropped in silence. (This paragraph said
//   "nothing is folded" until 2026-10-12, long after the fold had arrived.)
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IActiveContext.h"
#include "IDataBase.h"
#include "IDocument.h"
#include "IPMStream.h"
#include "ISession.h"
#include "ISnippetExport.h"
#include "IStoryList.h"			// GetUserAccessibleStoryCount / GetNthUserAccessibleStoryUID
#include "ITextModel.h"			// TotalLength - how long each story is
#include "IItemStrand.h"		// what the text owns at an index (Chars)
#include "ITextStoryThread.h"	// which thread an index is in - a footnote's own number (Chars)
#include "IAttrReport.h"		// what QueryAttributeAt hands back (Chars - a special glyph)
#include "IComposeScanner.h"	// a character's attribute at an index (Chars - a special glyph)
#include "ITextAttrSpecialGlyph.h"	// which glyph a U+FFFD / U+001A draws (Chars)
#include "TextAttrID.h"			// kTextAttrSpecialGlyphBoss
#include "TextID.h"				// kOwnedItemStrandBoss, IID_IITEMSTRAND

// General includes:
#include "StreamUtil.h"
#include "UIDList.h"
#include "UIDRef.h"
#include "Utils.h"

#include <atomic>		// the legend's once-a-session flags
#include <cctype>		// isalpha / isalnum - reading tag and attribute names
#include <cstdlib>
#include <map>			// what was folded, counted by element name
#include <sstream>
#include <string>

// Project includes:
#include "KIDMCPTextAttr.h"
#include "KIDMCPTextRead.h"		// WholeCodePoints / OwnedName - one reading of a story's characters (Chars)

namespace
{

/** The document this works on.
	THE ACTIVE ONE, ASKED THROUGH IActiveContext. GetNthDoc(0) is the first document in the LIST
	 and has nothing to do with the one in front; this plug-in has already undone a change in the
	 wrong document by confusing the two.
*/
IDocument* FrontDocument(std::string& why, const std::string& wanted = std::string())
{
	// document= (2026-12-02): the document the caller named - a name, part of one, or its number from 1, read as capture,
	//  sql and values read it. With two open, the front one is not always the one a script meant.
	if (!wanted.empty())
	{
		why = "a document is not chosen by name in the scripts-only edition";		// its DOM never names one (KIDMCPTextFoci, KIDMCPKeep)
		return nil;
	}

	ISession* const       session = GetExecutionContextSession();
	IActiveContext* const active  = (session != nil) ? session->GetActiveContext() : nil;
	IDocument* const      doc     = (active != nil) ? active->GetContextDocument() : nil;

	if (doc == nil)
		why = "no document is active, so there are no stories to read. Open one, or click into "
			  "the document you mean - with several open, this works on the ACTIVE one.";

	return doc;
}

/** A document's name as a person reads it - the answer's head says which document it read. */
std::string DocumentNameOf(IDocument* doc)
{
	PMString name;
	doc->GetName(name);
	name.SetTranslatable(kFalse);
	return name.GetUTF8String();
}


/** The story list of one document, or nil.
	FETCHED FROM THE DATABASE ROOT, which is where it lives - another plug-in's code takes it the
	 same way. */
IStoryList* QueryStoryList(IDocument* doc)
{
	IDataBase* const db = ::GetDataBase(doc);
	if (db == nil)
		return nil;

	InterfacePtr<IStoryList> list(db, db->GetRootUID(), UseDefaultIID());
	if (list == nil)
		return nil;

	list->AddRef();				// the caller takes ownership, as the name says
	return list;
}




/** "u109" (or "109") to a UID value.
	HEX, BECAUSE THAT IS HOW THE SNIPPET WRITES Self. The listing prints what the XML will call
	 the same story, so the two line up without the caller converting anything.
	@param text IN the id as printed.
	@param valueOut OUT the number.
	@return false when it is not an id at all.
*/
bool ParseStoryId(const std::string& text, uint32& valueOut)
{
	// u109 IS HEX, AND 265 IS WHAT A SCRIPT'S story.id SAYS (2026-11-01, used for real: story=297, the id a script had just answered, was read as hex 0x297 - and refused, or it would have named another story).
	std::string digits = text;
	const bool hex = !digits.empty() && (digits[0] == 'u' || digits[0] == 'U');
	if (hex)
		digits.erase(0, 1);

	if (digits.empty())
		return false;

	char*             end   = nil;
	const unsigned long value = ::strtoul(digits.c_str(), &end, hex ? 16 : 10);
	if (end == nil || *end != 0 || value == 0)
		return false;

	valueOut = static_cast<uint32>(value);
	return true;
}


/** The element a line opens, or empty when it opens none.
	@param line IN one line of the snippet.
	@return the element name, without brackets. */
std::string OpenTagOf(const std::string& line)
{
	const size_t lt = line.find('<');
	if (lt == std::string::npos || lt + 1 >= line.size())
		return std::string();

	if (::isalpha(static_cast<unsigned char>(line[lt + 1])) == 0)
		return std::string();			// <?xml, <!--, </Close

	size_t end = lt + 1;
	while (end < line.size()
		   && (::isalnum(static_cast<unsigned char>(line[end])) != 0 || line[end] == '_'))
		++end;

	return line.substr(lt + 1, end - lt - 1);
}


/** Whether this element says anything about the TEXT.

	WHAT IS FOLDED WAS DECIDED BY READING REAL OUTPUT, NOT BEFOREHAND - and the list was wrong
	twice while it was still being guessed at (2026-09-01):
	  - StoryPreference was on it, until it was asked whether it was useless. It carries
	    StoryOrientation, which is whether the story is set VERTICALLY. Not folded.
	  - FontFamily was on it, "name only". Then a capture showed a run with the Emph character
	    style NOT LOOKING BOLD, and the reason was in the FontFamily block: the family has one
	    face, R, so there is no Bold to apply. => THE ONE BRANCH THAT EXPLAINED "the style is
	    applied but does nothing" was the one about to be thrown away. NOT FOLDED.
	=> A FOLDED BRANCH IS A BRANCH NOBODY CAN NOTICE THE LOSS OF, so the ONLY things folded here
	 are the ones with no path to the text at all: ink separations, the composite-font character
	 lists, the kinsoku and mojikumi tables (which arrive empty - names only), cross-reference
	 FORMATS (not the references themselves), and the gaiji blob.
	AND THE FOLD IS REPORTED, with counts, so what was dropped can be asked for with fold=false.
*/
bool ShouldFold(const std::string& element)
{
	return element == "Ink"
		|| element == "CompositeFont"
		|| element == "KinsokuTable"
		|| element == "MojikumiTable"
		|| element == "CrossReferenceFormat"
		|| element == "TinDocumentDataObject";
}


/** Counts what is in the story, without deciding what any of it means.

	WHY A TALLY AND NOT A HIGHLIGHT (2026-09-01 - colours make things stand out in a terminal).
	Colour is nothing to this reader: an ANSI
	escape arrives as characters and is noise. What works is POSITION, WORDS and NUMBERS - and of
	those, numbers are the one thing not yet used. A line saying "PointSize x2" means the reader
	does not have to FIND the overrides to know there are two; today's miss happened because
	nothing was searched for at all.
	AND IT COUNTS RATHER THAN SELECTS, deliberately. Marking "the important attributes" needs a
	 judgement about which ones matter, and that judgement has been wrong twice today already
	 (StoryPreference, FontFamily) - both times by dropping the thing that turned out to explain
	 what was on screen. Counting cannot drop anything.
	THE ONLY ATTRIBUTES LEFT OUT ARE THE ONES THAT POINT AT SOMETHING ELSE - Self and Applied* -
	 because they name a target rather than set a value, and the tally says so out loud.
	@param xml IN the snippet.
	@param out OUT the tally, ending in a newline, or empty when there is nothing to count.
*/
void Tally(const std::string& xml, std::string& out)
{
	out.clear();

	int paragraphRanges = 0;
	int characterRanges = 0;
	int tables          = 0;
	int cells           = 0;

	std::map<std::string, int> attributes;
	std::map<std::string, int> styles;

	std::istringstream in(xml);
	std::string        line;

	while (std::getline(in, line))
	{
		if (line.find("<ParagraphStyleRange") != std::string::npos)	++paragraphRanges;
		if (line.find("<CharacterStyleRange") != std::string::npos)	++characterRanges;
		if (line.find("<Table ") != std::string::npos)				++tables;
		if (line.find("<Cell ") != std::string::npos)				++cells;

		// Only ranges carry the attributes worth tallying; a font's own record is not an override
		// of anything, and counting it would drown the ones that are.
		const bool isRange = (line.find("<ParagraphStyleRange") != std::string::npos)
							 || (line.find("<CharacterStyleRange") != std::string::npos);
		if (!isRange)
			continue;

		// Walk NAME="VALUE" pairs.
		size_t at = 0;
		while ((at = line.find('=', at)) != std::string::npos)
		{
			if (at + 1 >= line.size() || line[at + 1] != '"')
			{
				++at;
				continue;
			}

			size_t nameEnd   = at;
			size_t nameStart = at;
			while (nameStart > 0
				   && (::isalnum(static_cast<unsigned char>(line[nameStart - 1])) != 0
					   || line[nameStart - 1] == '_'))
				--nameStart;

			const std::string name = line.substr(nameStart, nameEnd - nameStart);

			const size_t valueStart = at + 2;
			const size_t valueEnd   = line.find('"', valueStart);
			if (valueEnd == std::string::npos)
				break;

			const std::string value = line.substr(valueStart, valueEnd - valueStart);
			at = valueEnd + 1;

			if (name.empty())
				continue;

			// Applied* AND Self POINT AT SOMETHING; everything else SETS something.
			if (name == "Self")
				continue;
			if (name.compare(0, 7, "Applied") == 0)
			{
				styles[value] += 1;
				continue;
			}

			attributes[name] += 1;
		}
	}

	if (paragraphRanges == 0 && characterRanges == 0)
		return;

	std::ostringstream o;
	o << "THIS STORY AT A GLANCE (counted, not judged)\n"
	  << "  paragraph ranges: " << paragraphRanges
	  << "    character ranges: " << characterRanges;
	if (tables > 0)
		o << "    tables: " << tables << " (" << cells << " cells)";
	o << "\n";

	if (!attributes.empty())
	{
		o << "  attributes set on ranges: ";
		bool first = true;
		for (std::map<std::string, int>::const_iterator it = attributes.begin();
			 it != attributes.end(); ++it)
		{
			if (!first)
				o << ", ";
			first = false;
			o << it->first << " x" << it->second;
		}
		// HOW TO FIND THEM, so no marker is needed in the text itself.
		o << "\n    (search below for an attribute's name to see which ranges carry it - an\n"
			 "     attribute appearing here at all means somebody overrode the style)\n";
	}

	if (!styles.empty())
	{
		o << "  styles named: ";
		bool first = true;
		for (std::map<std::string, int>::const_iterator it = styles.begin();
			 it != styles.end(); ++it)
		{
			if (!first)
				o << ", ";
			first = false;
			o << it->first << " x" << it->second;
		}
		o << "\n";
	}

	o << "  (Self and Applied* are left out of the attribute count: they name a target rather\n"
		 "   than set a value. Nothing else is filtered.)\n";

	out = o.str();
}


/** Removes the branches ShouldFold names, puts the STORY FIRST, and says what it removed.

	THE ORDER IS CHANGED ON PURPOSE, AND THE XML STOPS BEING WELL-FORMED. That is a real cost
	and it is paid knowingly: the exporter writes the story LAST - line 146 of 166 in the first
	one measured - and everything before it is context. On 2026-09-01 the reader of this output
	(this model) read the story, skipped the rest, and MISSED THE ONE FACT THAT MATTERED: the
	character style asked for Bold and the family it lands on has only a Regular face, so the
	style was applied and did nothing. It took a picture to notice, and the answer had been in
	the text all along, 130 lines above where the reading stopped.
	=> THE TEXT COMES FIRST, THE CONTEXT FOLLOWS UNDER A HEADING THAT SAYS WHAT IT IS FOR.
	Nothing is dropped by the reordering - see ShouldFold for the only things that are, and for
	 the two times that list was wrong before it was measured. Pass fold=false for the exporter's
	 own output, in its own order, when something needs to be checked against the raw form.

	@param xml IN the snippet as the exporter wrote it.
	@param out OUT the story first, then the context, then a line naming what was folded.
*/
void Fold(const std::string& xml, std::string& out)
{
	std::istringstream in(xml);
	std::ostringstream kept;
	std::string        line;

	std::map<std::string, int> howMany;
	std::map<std::string, int> howManyLines;
	int                        linesFolded = 0;

	while (std::getline(in, line))
	{
		const std::string tag = OpenTagOf(line);
		if (!tag.empty() && ShouldFold(tag))
		{
			int lines = 1;

			// A SELF-CLOSING ELEMENT ENDS ON ITS OWN LINE. Looking for </Name> after one would
			//  swallow everything up to the next unrelated element of the same name - or, when
			//  there is none, the rest of the document.
			if (line.find("/>") == std::string::npos)
			{
				const std::string closing = "</" + tag + ">";
				while (std::getline(in, line))
				{
					++lines;
					if (line.find(closing) != std::string::npos)
						break;
				}
			}

			howMany[tag]      += 1;
			howManyLines[tag] += lines;
			linesFolded       += lines;
			continue;
		}

		kept << line << "\n";
	}

	// THE STORY MOVES TO THE FRONT - see the comment above this function for the measured reason.
	const std::string all        = kept.str();
	const size_t      storyBegin = all.find("<Story ");
	const size_t      storyEnd   = all.find("</Story>");

	if (storyBegin != std::string::npos && storyEnd != std::string::npos && storyEnd > storyBegin)
	{
		const size_t after = storyEnd + 8;			// past "</Story>"

		// THE LEGEND IS PART OF THE ANSWER, and it is here because of a question the user
		//  asked (2026-09-01): "you have SDK knowledge, but an AI without it would go ???".
		//  Correct - and measured against this very output: Self="u100" is a UID in hex, $ID/ is
		//  an untranslated internal name, every number is points whatever the document's unit
		//  says, and a cell is COLUMN:ROW rather than the other way round. None of that is
		//  guessable, and all of it is needed to read a single line of what follows.
		// THE TABLE PARAGRAPH APPEARS ONLY WHEN THERE IS A TABLE. A legend printed in full on
		//  every call is a legend that stops being read, which costs exactly the calls where it
		//  mattered - the same argument that keeps "input: off" out of ping.
		const bool hasTable = (all.find("<Table ") != std::string::npos);

		// COUNTED OVER THE STORY ALONE, not the whole snippet: the style definitions below carry
		//  the same attribute names, and counting those would report every style's PointSize as
		//  though somebody had overridden it.
		std::string glance;
		Tally(all.substr(storyBegin, after - storyBegin), glance);

		std::ostringstream ordered;
		if (!glance.empty())
			ordered << glance << "\n";

		// THE LEGEND IN FULL ONCE A SESSION, THEN ONE LINE (2026-10-12, a usability run): fifteen lines stood above
		//  every story, read the first time and skipped after - the same rule ON SCREEN's explanation follows
		//  (KIDMCPUiWatch). The one line keeps the four facts no reader can guess; the table paragraph, which only a
		//  table needs, is said in full the first time a table is shown. ATOMIC: the tool can answer on more than
		//  one thread over a session.
		static std::atomic<bool> legendTold(false);
		static std::atomic<bool> tableTold(false);
		ordered << "===== THE TEXT, AND HOW THE ATTRIBUTES SIT ON IT =====\n";
		if (!legendTold.exchange(true))
			ordered << "HOW TO READ THIS (said in full once a session)\n"
					<< "  An attribute WRITTEN on a range is an override. One that is ABSENT is\n"
					<< "  inherited from the style that range names - so the presence of the\n"
					<< "  attribute is the answer to \"style, or leftover local override?\".\n"
					<< "  Every number is in POINTS, whatever unit the document is set to. A value\n"
					<< "  read back from the scripting DOM will NOT match: ask it for pointSize on a\n"
					<< "  Q-based document and it answers in Q.\n"
					<< "  Self=\"u10a\" is an object's id, in hex - the story's own is what the listing\n"
					<< "  prints. $ID/... is one of InDesign's internal names before translation;\n"
					<< "  $ID/[No character style] means none is applied.\n";
		else
			ordered << "(written = override, absent = from the style; numbers are POINTS; Self is hex; $ID/ is untranslated"
					<< (hasTable ? "; a cell is COLUMN:ROW" : "") << ")\n";

		if (hasTable && !tableTold.exchange(true))
			ordered << "  A <Table> sits at its real place in the text, between the <Content>\n"
					   "  before it and the one after. Its cells are Name=\"COLUMN:ROW\" - THE\n"
					   "  COLUMN FIRST - and each carries paragraph and character ranges of its\n"
					   "  own, so an override inside a cell is visible here like any other.\n"
					   "  [!] Positions counted through this XML are NOT TextIndexes when a table\n"
					   "  is present: the text model keeps cell text PAST THE END of the body,\n"
					   "  while this shows it in place. The totals still add up, so a length check\n"
					   "  cannot catch the difference.\n";

		ordered << all.substr(storyBegin, after - storyBegin)
				<< "\n\n===== CONTEXT: what the text above refers to =====\n"
				<< "(the styles it names, and the font families those land on. THIS IS WHERE A\n"
				<< " STYLE THAT IS APPLIED BUT DOES NOTHING GETS EXPLAINED - a family with no\n"
				<< " Bold face cannot honour a style asking for one.)\n"
				<< all.substr(0, storyBegin)
				<< all.substr(after);

		out = ordered.str();
	}
	else
	{
		// SAID RATHER THAN SILENTLY LEFT ALONE. A snippet with no <Story> is not impossible -
		//  and a reader who expected the heading and did not get it should know why.
		out = "[!] no <Story> element was found in this snippet, so it is printed as the exporter "
			  "wrote it.\n" + all;
	}

	if (howMany.empty())
		return;

	std::ostringstream summary;
	summary << "\n[FOLDED - " << linesFolded << " line(s) that say nothing about the text: ";

	bool first = true;
	for (std::map<std::string, int>::const_iterator it = howMany.begin(); it != howMany.end(); ++it)
	{
		if (!first)
			summary << ", ";
		first = false;
		summary << it->first << " x" << it->second << " (" << howManyLines[it->first] << " lines)";
	}

	// NAMED, SO THE DECISION CAN BE DISAGREED WITH. FontFamily and the style groups are kept on
	//  purpose - see ShouldFold for the two times this list was wrong before anything was measured.
	summary << ". FontFamily and the style groups are NOT folded: they are what explains a style "
			   "that is applied and does nothing. Pass fold=false for the whole thing.]";

	out += summary.str();
}

} // anonymous namespace


bool KIDMCPTextAttr::List(std::string& out, const std::string& document)
{
	std::string why;
	IDocument* doc = FrontDocument(why, document);
	if (doc == nil)
	{
		out = why;
		return false;
	}

	InterfacePtr<IStoryList> stories(QueryStoryList(doc));
	if (stories == nil)
	{
		out = "this document has no story list, which should not happen - nothing can be read";
		return false;
	}

	const int32 count = stories->GetUserAccessibleStoryCount();

	std::ostringstream o;
	o << "stories in \"" << DocumentNameOf(doc) << "\"" << (document.empty() ? " (the active document)" : "") << ": " << count;

	// "NONE" IS AN ANSWER. An empty listing that says nothing reads as a broken tool.
	if (count == 0)
	{
		o << " - there is no text in this document yet.";
		out = o.str();
		return true;
	}

	// THE COUNT IS OF USER-ACCESSIBLE STORIES, WHICH IS NOT ALL TEXT MODELS. The XML backing
	//  store is a text model too, and exporting it CRASHES INDESIGN (a test plug-in measured that the hard way -
	//  "another plug-in" stood here until 2026-10-12, the very attribution the header corrects).
	//  GetNthUserAccessibleStoryUID leaves it out, which is the whole reason this walk uses that
	//  call and not GetNthTextModelUID.
	o << "\n(user-accessible stories only: the XML backing store is deliberately not among them.)";
	o << "\nPass an id back as story=<id> - u109 (hex) or 265 (decimal, a script's story.id) - for that story's snippet.";

	// MEASURED, AND IT LOOKS LIKE A BUG UNTIL IT IS EXPLAINED (2026-09-01): a story whose
	//  scripting length was 35 is listed here as 49. TotalLength counts the text inside TABLE
	//  CELLS and footnotes, which the text model keeps past the end of the body text; the DOM's
	//  story.length does not. Both numbers are right about different things, and a caller
	//  comparing them without being told would conclude one of them is broken.
	o << "\n(chars counts table cells and footnotes too, so it can be larger than the scripting"
		 " DOM's story.length for the same story - the text model keeps that text past the end"
		 " of the body.)";
	o << "\nid\tchars";

	for (int32 i = 0; i < count; ++i)
	{
		const UIDRef ref = stories->GetNthUserAccessibleStoryUID(i);

		InterfacePtr<ITextModel> model(ref, UseDefaultIID());
		const int32 length = (model != nil) ? model->TotalLength() : -1;

		// (2026-12-16, the usability round) The decimal beside the hex - what sql, xpath and a script's story.id print.
		o << "\nu" << std::hex << ref.GetUID().Get() << std::dec << " (id " << ref.GetUID().Get() << ")\t";
		if (length >= 0)
			o << length;
		else
			o << "?";			// an honest gap: the story is listed but would not answer
	}

	out = o.str();
	return true;
}


/** The story an id names, in the active document's USER-ACCESSIBLE list - or false with `out` saying why. One check for
	Read and Chars (2026-10-28): see Read for why an id outside the list is refused before anything touches it. */
bool FindListedStory(const std::string& storyId, UIDRef& found, std::string& out, const std::string& document = std::string())
{
	found = UIDRef(nil, kInvalidUID);
	uint32 value = 0;
	if (!ParseStoryId(storyId, value))
	{
		out = "\"" + storyId + "\" is not a story id. They look like \"u109\" - hex, the way the "
			  "snippet writes Self - or 265, a script's story.id; this tool with no story at all lists the ones that exist.";
		return false;
	}
	std::string why;
	IDocument* doc = FrontDocument(why, document);
	if (doc == nil)
	{
		out = why;
		return false;
	}
	InterfacePtr<IStoryList> stories(QueryStoryList(doc));
	if (stories == nil)
	{
		out = "this document has no story list, so the id cannot be checked - and an unchecked id is not read";
		return false;
	}
	const int32 count = stories->GetUserAccessibleStoryCount();
	for (int32 i = 0; i < count; ++i)
	{
		const UIDRef ref = stories->GetNthUserAccessibleStoryUID(i);
		if (static_cast<uint32>(ref.GetUID().Get()) == value)
		{
			found = ref;
			return true;
		}
	}
	std::ostringstream bad;
	bad << "there is no user-accessible story " << storyId << " in \"" << DocumentNameOf(doc) << "\". This tool with no story at all "
		   "lists the " << count << " there are. [!] An id that exists in the document but not in that list is refused on "
		   "purpose: the XML backing store is one such, and exporting it crashes InDesign.";
	out = bad.str();
	return false;
}

bool KIDMCPTextAttr::FindStory(const std::string& storyId, UIDRef& found, std::string& why, const std::string& document)
{
	return FindListedStory(storyId, found, why, document);
}

bool KIDMCPTextAttr::ListedStories(std::vector<std::string>& ids, std::string& why, const std::string& document)
{
	ids.clear();
	IDocument* doc = FrontDocument(why, document);
	if (doc == nil)
		return false;
	InterfacePtr<IStoryList> stories(QueryStoryList(doc));
	if (stories == nil)
	{
		why = "this document has no story list.";
		return false;
	}
	const int32 count = stories->GetUserAccessibleStoryCount();
	for (int32 i = 0; i < count; ++i)
	{
		std::ostringstream id;
		id << "u" << std::hex << static_cast<uint32>(stories->GetNthUserAccessibleStoryUID(i).GetUID().Get());
		ids.push_back(id.str());
	}
	return true;
}

bool KIDMCPTextAttr::Chars(const std::string& storyId, const std::string& range, std::string& out, const std::string& document)
{
	UIDRef found(nil, kInvalidUID);
	if (!FindListedStory(storyId, found, out, document))
		return false;

	// "from-to" (to excluded) or "from" (the 200 from there); 500 at most a call.
	const int32 kMost = 500;
	int32 from = 0, to = -1;
	{
		char dash = 0;
		std::istringstream in(range);
		if (!(in >> from) || from < 0)
		{
			out = "chars is 'from-to' (to excluded) or 'from' - text indexes of the story, from 0; '" + range + "' is neither";
			return false;
		}
		if (in >> dash)
		{
			if (dash != '-' || !(in >> to) || to <= from)
			{
				out = "chars is 'from-to' with to beyond from (to excluded), or 'from' alone; '" + range + "' is neither";
				return false;
			}
		}
	}
	if (to < 0)
		to = from + 200;

	IDataBase* const db = found.GetDataBase();
	IDataBase::SaveRestoreModifiedState keepClean(db);		// reading must not dirty the document (KIDMCPTextRead.h)
	InterfacePtr<ITextModel> model(found, UseDefaultIID());
	if (model == nil)
	{
		out = "the story " + storyId + " has no text model, which should not happen";
		return false;
	}
	std::vector<int32> cps;
	KIDMCPTextRead::WholeCodePoints(model, cps);
	const int32 total = static_cast<int32>(cps.size());
	const int32 body = model->GetPrimaryStoryThreadSpan();
	InterfacePtr<IItemStrand> items(static_cast<IItemStrand*>(model->QueryStrand(kOwnedItemStrandBoss, IID_IITEMSTRAND)));

	std::ostringstream o;
	o << "story " << storyId << ": " << total << " character(s) - its body is 0.." << (body - 1)
	  << (total > body ? ", then its table cells, footnotes and other threads to " + std::to_string(total - 1) : std::string())
	  << ". One line a character: index, code point, the character (- when it draws nothing), and what an invisible one IS - "
		 "by what the text owns at that index (a footnote's reference and an endnote's are both U+0004).\r\n";
	if (from >= total)
	{
		o << "nothing from " << from << ": the story ends at " << (total - 1) << ".";
		out = o.str();
		return true;
	}
	if (to > total)
		to = total;
	const bool cut = (to - from > kMost);
	if (cut)
		to = from + kMost;
	o << "index\tcode\tchar\twhat\r\n";
	for (int32 i = from; i < to; ++i)
	{
		if (i == body && body < total)
			o << "---- past the body: table cells, footnotes and other threads ----\r\n";
		const int32 cp = cps[static_cast<size_t>(i)];
		char code[16] = { 0 };
		std::snprintf(code, sizeof(code), "U+%04X", static_cast<unsigned int>(cp));
		std::string glyph = "-";
		if (cp >= 0x20 && cp != 0x7F && !(cp >= 0xD800 && cp <= 0xDFFF) && cp != 0xFEFF && cp != 0xFFFC)
		{
			glyph.clear();
			const uint32 c = static_cast<uint32>(cp);
			if (c < 0x80)			glyph += static_cast<char>(c);
			else if (c < 0x800)		{ glyph += static_cast<char>(0xC0 | (c >> 6)); glyph += static_cast<char>(0x80 | (c & 0x3F)); }
			else if (c < 0x10000)	{ glyph += static_cast<char>(0xE0 | (c >> 12)); glyph += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
									  glyph += static_cast<char>(0x80 | (c & 0x3F)); }
			else					{ glyph += static_cast<char>(0xF0 | (c >> 18)); glyph += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
									  glyph += static_cast<char>(0x80 | ((c >> 6) & 0x3F)); glyph += static_cast<char>(0x80 | (c & 0x3F)); }
		}
		const char* what = KIDMCPTextRead::OwnedName(items, i, cp);
		if (what == nil && cp == 0x0D)	what = "paragraph break";
		if (what == nil && cp == 0x09)	what = "tab";
		// A SPECIAL GLYPH SAYS WHICH (2026-11-02, another plug-in's M9 round): U+FFFD (a glyph with no character of its own, put in from the
		//  Glyphs panel) and U+001A (the non-Roman one) are drawn as the glyph their character attribute names - kTextAttrSpecialGlyphBoss,
		//  its glyph ID and, when the font has names, its name. No script reads it: what is drawn there could only be seen.
		std::string special;
		if (cp == 0xFFFD || cp == 0x001A)
		{
			InterfacePtr<IComposeScanner> scanner(model, UseDefaultIID());
			InterfacePtr<const IAttrReport> report(scanner != nil ? scanner->QueryAttributeAt(i, i + 1, kTextAttrSpecialGlyphBoss) : nil);
			InterfacePtr<const ITextAttrSpecialGlyph> glyphAttr(report, UseDefaultIID());
			if (glyphAttr != nil)
			{
				std::ostringstream g;
				g << "special glyph - glyph ID " << static_cast<unsigned long>(glyphAttr->GetGlyphID());
				const char* const glyphName = glyphAttr->Get();
				if (glyphName != nil && glyphName[0] != 0)
					g << ", named " << glyphName;
				g << " of the font applied there";
				special = g.str();
			}
			else if (cp == 0xFFFD)
				special = "U+FFFD with no special glyph on it - a character that could not be represented";
			if (!special.empty())
				what = special.c_str();
		}
		// A FOOTNOTE'S OWN NUMBER IS NOT ITS REFERENCE: its text begins with the same U+0004 as the reference in the body
		//  (KIDMCPCallValues' ReadThreads has the same rule) - at the first index of a footnote's thread it is said as such.
		if (i >= body && cp == 0x0004)
		{
			TextIndex start = 0;
			int32 span = 0;
			InterfacePtr<ITextStoryThread> thread(model->QueryStoryThread(i, &start, &span));
			if (thread != nil && start == i && db->GetClass(thread->GetDictUID()) == kFootnoteReferenceBoss)
				what = "footnote's own number (its text begins here)";
		}
		o << i << "\t" << code << "\t" << glyph << "\t" << (what != nil ? what : "") << "\r\n";
	}
	if (cut)
		o << "(cut at " << kMost << " characters - ask from " << to << " for the rest)\r\n";
	out = o.str();
	return true;
}


// End, KIDMCPTextAttr.cpp.
