//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the tool xpath: XPath 3.1 asked of a document (2026-12-09).
//
//  THE TREE IS ANOTHER PLUG-IN'S (Find: XPath), BY THE SAME NAMES - document > spread > page > item > image, pasteboard;
//   story > paragraph > span > run - so an expression written for one is read the same by the other. It is built from the
//   document index's tables (KIDMCPIndex: the DOM's values, read again when the document moved and checked against the DOM -
//   what sql reads) and the styles named as Find/Change names them (their untranslated paths, read here through the SDK).
//   The tree and the evaluation are rust/kid-xpath's (Kohaku XSLT's kx): this file reads the tables, hands them over, waits.
//  WHAT SQL IS NOT GOOD AT: order and nesting - a heading straight after a heading, the pictures inside groups.
//  MAIN THREAD (the index reads the DOM). The evaluation runs on its own thread; the main thread waits for it a slice at a
//   time, answering what is sent to it between two slices, and stops it at its time limit.
//
//========================================================================================

#ifndef __KIDMCPXPathTool_h__
#define __KIDMCPXPathTool_h__

#include <cstddef>
#include <string>
#include <vector>

class IDocument;

namespace KIDMCPXPathTool
{
	struct Request
	{
		std::string	fExpression;
		std::string	fDocument;		///< its name; empty: the one in front
		int			fMaxNodes = 50;		///< nodes listed, at most kMostNodes
		int			fTimeLimit = 20;	///< seconds the evaluation may run, at most kMostSeconds
		bool		fJson = false;		///< as=json (2026-12-17): the answer as one JSON object (kid_xpath_answer_json), and "read_again"
	};

	/** @return false when out is an error. */
	bool Run(const Request& request, std::string& out);

	/** What an expression found, for a script (document.kesXPath - KIDMCPIndexDom). */
	struct Found
	{
		std::vector<std::string>	fTargets;			///< its first nodes: "t story start end", "o id" or "-" (kid_xpath.h)
		size_t						fNodes = 0;			///< how many nodes it found
		size_t						fPlaceless = 0;		///< of them, how many are none of the document's (never handed)
		std::vector<std::string>	fValues;			///< the values kept
		size_t						fValueCount = 0;	///< how many values it gave
	};

	/** The expression asked of doc, waited for (seconds its time): at most most nodes handed. @return false when why says why. */
	bool Find(IDocument* doc, const std::string& expression, int seconds, size_t most, Found& found, std::string& why);
}

#endif // __KIDMCPXPathTool_h__

// End, KIDMCPXPathTool.h.
