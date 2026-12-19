//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the stories read for the tool xpath's tree: the table text_nodes (2026-12-16).
//
//  FIND/CHANGE'S OWN READING OF A STORY, so the two trees hold the
//   same elements at the same places: paragraph > span, ruby, run, footnote > paragraph ..., table > column, row > cell >
//   paragraph ... A cell's and a footnote's text are threads of the story's text model after its own - the DOM's characters
//   of a story do not reach them, so they are read here through the SDK.
//  ROWS, NOT A TREE: each element opened ("o"; "n" a row or a column that stands nowhere), its attributes ("a"), its text
//   ("t") and its end ("c"), an object anchored there ("i": its id, how it is anchored), in the order they stand -
//   rust/kid-xpath replays them (kid_xpath.h says how).
//  MAIN THREAD. It reads only; where text is set is read as composition stands (the caller composes first).
//
//========================================================================================

#ifndef __KIDMCPXPathText_h__
#define __KIDMCPXPathText_h__

#include <cstdint>
#include <string>
#include <vector>

class IDataBase;
class IDocument;

namespace KIDMCPXPathText
{
	/** What is read beyond the text and its styles: kid_xpath_reads's number. */
	enum
	{
		kRuns = 1,			///< run elements - the text as stretches set alike
		kPlaces = 2,		///< @page, @overset, @lines - where a paragraph, a table, a cell is set
		kOverridden = 4,	///< a paragraph's @overridden (a run's is read with the runs)
		kCellStyle = 8		///< a cell's @style
	};

	/** One row of text_nodes: story, op, what, start, end, value. */
	typedef std::vector<std::string> Row;

	/** The stories - their UIDs as the index's stories table writes them - read into rows, in that order. A story that is no
		story of the document's now, or whose text cannot be read whole, gives no row: the tree holds it empty. */
	void Read(IDocument* doc, const std::vector<std::string>& stories, int reads, std::vector<Row>& out);

	/** A style's name in Find/Change's tree: its untranslated full path, its group and its name joined by ":" (GetFullPath
		joins them with a private-use character drawn as nothing), InDesign's own styles as the English InDesign's panels name
		them ([Basic Paragraph], [No Paragraph Style], [None], [Basic Graphics Frame] ...) - the same in every language of
		InDesign. Empty: no style of the document's. */
	std::string StyleName(IDataBase* db, uint32_t id);
}

#endif // __KIDMCPXPathText_h__

// End, KIDMCPXPathText.h.
