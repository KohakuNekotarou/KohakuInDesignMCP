//========================================================================================
//
//  KIDMCPXPathTool.cpp
//
//  See KIDMCPXPathTool.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPXPathTool.h"
#include "KIDMCPIndex.h"
#include "KIDMCPRust.h"
#include "KIDMCPSqlTool.h"		// ChosenDocument - the document a call means
#include "KIDMCPValuesTool.h"	// ComposeWhatEditsLeftDamaged - where text is set is read composed
#include "KIDMCPXPathText.h"	// the stories as Find/Change reads them (text_nodes); the styles' names as its tree writes them
#include "kid/kid_xpath.h"

// Interface includes:
#include "IApplication.h"			// QueryDocumentList - is the document still open
#include "IDataBase.h"				// SaveRestoreModifiedState - a read leaves a clean document clean
#include "IDocument.h"
#include "IDocumentList.h"
#include "ISession.h"
#include "IStyleGroupManager.h"		// GetRootStyleUID - [None], the character style a run of which is no span

// General includes:
#include "CmdUtils.h"				// ProcessScheduledCmds - what InDesign does after a command, done before composing
#include "ErrorUtils.h"				// PMGetGlobalErrorCode - no scheduled command is run under a set error
#include "PMString.h"
#include "TextID.h"					// IID_ICHARSTYLEGROUPMANAGER - the character styles' root

#include <windows.h>			// GetTickCount64, GetTimeZoneInformation, PeekMessageW
#include <algorithm>
#include <cstdio>
#include <map>
#include <vector>

namespace
{
	const int kMostNodes = 1000;		///< nodes one answer lists, whatever max_nodes asks
	const int kMostSeconds = 120;		///< an evaluation's time, whatever time_limit asks
	const int kReadSeconds = 60;		///< a table's read - the index's own for a statement (KIDMCPIndex)
	const uint32 kSliceMs = 50;			///< the main thread's wait between two looks at what was sent to it

	/** A table as the Rust side takes it: its name, its columns, its rows of text. */
	struct Table
	{
		std::string								fName;
		std::vector<std::string>				fColumns;
		std::vector<std::vector<std::string> >	fRows;
	};

	/** A value as text: a whole number as it is, a real one with six decimals at most and no zeros after them, null empty. */
	std::string TextOf(const KIDMCPSqlite::Value& v)
	{
		switch (v.fKind)
		{
			case KIDMCPSqlite::Value::kInt:
				return std::to_string(static_cast<long long>(v.fInt));
			case KIDMCPSqlite::Value::kReal:
			{
				char buf[64];
				std::snprintf(buf, sizeof(buf), "%.6f", v.fReal);
				std::string s(buf);
				while (!s.empty() && s[s.size() - 1] == '0')
					s.erase(s.size() - 1);
				if (!s.empty() && s[s.size() - 1] == '.')
					s.erase(s.size() - 1);
				return (s == "-0") ? std::string("0") : s;
			}
			case KIDMCPSqlite::Value::kText:
				return v.fText;
			default:
				return std::string();
		}
	}

	/** One table of the index, as it stands now (read again first when the document moved). */
	bool ReadTable(IDocument* doc, const std::string& name, Table& out, bool& readAgain, std::string& why)
	{
		out = Table();
		out.fName = name;
		std::vector<std::vector<KIDMCPSqlite::Value> > rows;
		if (!KIDMCPIndex::TableRows(doc, name, kReadSeconds, out.fColumns, rows, readAgain, why))
		{
			why = "the table " + name + " could not be read: " + why;
			return false;
		}
		out.fRows.reserve(rows.size());
		for (size_t r = 0; r < rows.size(); ++r)
		{
			std::vector<std::string> row;
			row.reserve(rows[r].size());
			for (size_t c = 0; c < rows[r].size(); ++c)
				row.push_back(TextOf(rows[r][c]));
			out.fRows.push_back(row);
		}
		return true;
	}

	/** style_names (kind, display, path): each style the DOM names in the index's style tables, with its name in the tree. */
	bool StyleNames(IDocument* doc, Table& out, std::string& again, std::string& why)
	{
		out = Table();
		out.fName = "style_names";
		out.fColumns.push_back("kind");
		out.fColumns.push_back("display");
		out.fColumns.push_back("path");
		static const char* const kTables[3][2] = { { "paragraph_styles", "paragraph" }, { "character_styles", "character" }, { "object_styles", "object" } };
		IDataBase* const db = ::GetDataBase(doc);
		// [None]: the root character style is named so (its own untranslated name is "[No character style]"), the name the
		// tree's builder takes for "no span" - found by its UID, as another plug-in's tree finds it.
		UID noCharStyle = kInvalidUID;
		{
			InterfacePtr<IStyleGroupManager> charStyles(doc->GetDocWorkSpace(), IID_ICHARSTYLEGROUPMANAGER);
			if (charStyles != nil)
				noCharStyle = charStyles->GetRootStyleUID();
		}
		for (int t = 0; t < 3; ++t)
		{
			Table styles;
			bool readAgain = false;
			if (!ReadTable(doc, kTables[t][0], styles, readAgain, why))
				return false;
			if (readAgain)
				again += (again.empty() ? "" : ", ") + styles.fName;
			const std::vector<std::string>::const_iterator idAt = std::find(styles.fColumns.begin(), styles.fColumns.end(), "id");
			const std::vector<std::string>::const_iterator nameAt = std::find(styles.fColumns.begin(), styles.fColumns.end(), "name");
			if (idAt == styles.fColumns.end() || nameAt == styles.fColumns.end())
				continue;
			const size_t idColumn = static_cast<size_t>(idAt - styles.fColumns.begin());
			const size_t nameColumn = static_cast<size_t>(nameAt - styles.fColumns.begin());
			for (size_t r = 0; r < styles.fRows.size(); ++r)
			{
				const std::vector<std::string>& row = styles.fRows[r];
				if (idColumn >= row.size() || nameColumn >= row.size())
					continue;
				const int64_t id = std::atoll(row[idColumn].c_str());
				const bool none = (t == 1 && noCharStyle != kInvalidUID && id == static_cast<int64_t>(noCharStyle.Get()));
				const std::string path = none ? std::string("[None]")
					: (id > 0 && id <= 0x7FFFFFFF) ? KIDMCPXPathText::StyleName(db, static_cast<uint32_t>(id)) : std::string();
				if (path.empty())
					continue;
				std::vector<std::string> named;
				named.push_back(kTables[t][1]);
				named.push_back(row[nameColumn]);
				named.push_back(path);
				out.fRows.push_back(named);
			}
		}
		return true;
	}

	/** Whether doc is still among the open documents - its pointer compared, never followed: what InDesign had scheduled may close
		it (a File > Revert answered by the previous call finishes there). */
	bool StillOpen(IDocument* doc)
	{
		ISession* const session = GetExecutionContextSession();
		InterfacePtr<IApplication> application((session != nil) ? session->QueryApplication() : nil);
		InterfacePtr<IDocumentList> documents((application != nil) ? application->QueryDocumentList() : nil);
		const int32 count = (documents != nil) ? documents->GetDocCount() : 0;
		for (int32 i = 0; i < count; ++i)
			if (documents->GetNthDoc(i) == doc)
				return doc != nil;
		return false;
	}

	/** text_nodes (story, op, what, start, end, value) - THE STORIES AS FIND/CHANGE READS THEM, through the SDK
		(KIDMCPXPathText): each story of the stories table read before it, in its order, as much of it as the expression can
		ask (kid_xpath_reads). Where text is set is read composed - what InDesign had scheduled run and the stories an edit left
		damaged composed first, as the index does before a read. Composing dirties a document: a clean one is left clean. */
	bool TextNodes(IDocument* doc, const std::string& expression, const std::vector<Table>& read, Table& out, std::string& why)
	{
		out = Table();
		out.fName = "text_nodes";
		static const char* const kColumns[] = { "story", "op", "what", "start", "end", "value" };
		out.fColumns.assign(kColumns, kColumns + 6);
		KIDMCPRust::Answer reads(::kid_xpath_reads(KIDMCPRust::Bytes(expression), expression.size()));
		if (!reads.Ok())
		{
			why = reads.Why();
			return false;
		}
		const int how = static_cast<int>(reads.Int(0));
		const Table* stories = nil;
		for (size_t t = 0; t < read.size() && stories == nil; ++t)
			if (read[t].fName == "stories")
				stories = &read[t];
		const size_t idAt = (stories != nil)
			? static_cast<size_t>(std::find(stories->fColumns.begin(), stories->fColumns.end(), "id") - stories->fColumns.begin()) : 0;
		if (stories == nil || idAt >= stories->fColumns.size())
		{
			why = "the stories are read off the stories table (id), and it was not read";
			return false;
		}
		std::vector<std::string> ids;
		ids.reserve(stories->fRows.size());
		for (size_t r = 0; r < stories->fRows.size(); ++r)
			if (idAt < stories->fRows[r].size())
				ids.push_back(stories->fRows[r][idAt]);
		if ((how & KIDMCPXPathText::kPlaces) != 0)
		{
			// What InDesign does after a command, then the stories an edit left damaged composed - as the index does before a read.
			// Never under a set global error: a command processed under one ends in a protective shutdown (CmdUtils.h).
			if (ErrorUtils::PMGetGlobalErrorCode() == kSuccess)
				CmdUtils::ProcessScheduledCmds();
			if (!StillOpen(doc))
			{
				why = "the document closed as InDesign ran what it had scheduled";
				return false;
			}
			KIDMCPValuesTool::ComposeWhatEditsLeftDamaged(doc);
		}
		IDataBase* const db = ::GetDataBase(doc);
		if (db == nil)
		{
			why = "the document's database could not be reached";
			return false;
		}
		IDataBase::SaveRestoreModifiedState keepClean(db);
		KIDMCPXPathText::Read(doc, ids, how, out.fRows);
		return true;
	}

	/** The implicit timezone of the PC, in minutes east of UTC (daylight saving as it stands now). */
	int32 TimezoneMinutes()
	{
		TIME_ZONE_INFORMATION zone;
		const DWORD which = ::GetTimeZoneInformation(&zone);
		long bias = zone.Bias;
		if (which == TIME_ZONE_ID_DAYLIGHT)
			bias += zone.DaylightBias;
		else if (which == TIME_ZONE_ID_STANDARD)
			bias += zone.StandardBias;
		return static_cast<int32>(-bias);
	}

	/** A question of the Rust side's, given back when this goes (a running one is stopped first). */
	struct Held
	{
		KidXPath* fQuestion;
		explicit Held(KidXPath* question) : fQuestion(question) {}
		~Held() { ::kid_xpath_free(fQuestion); }
	private:
		Held(const Held&);
		Held& operator=(const Held&);
	};

	/** The tables expression needs read from doc, handed to a new question, and its evaluation waited for - seconds its time,
		past which it is asked to stop. again: the tables read from the DOM now. @return the question, ended, or nullptr when why
		says why. */
	KidXPath* Asked(IDocument* doc, const std::string& expression, int seconds, std::string& again, std::string& why)
	{
		PMString docName;
		doc->GetName(docName);
		docName.SetTranslatable(kFalse);

		// THE TABLES the expression needs (the stories and what stands in them always; the pages and objects, how a person reads
		// them, for an expression that names them), then the styles' names as the tree writes them.
		KIDMCPRust::Answer wanted(::kid_xpath_tables(KIDMCPRust::Bytes(expression), expression.size()));
		if (!wanted.Ok())
		{
			why = wanted.Why();
			return nullptr;
		}
		std::vector<Table> tables;
		for (size_t i = 0; i < wanted.Texts(); ++i)
		{
			Table table;
			bool readAgain = false;
			// (the stories as Find/Change reads them are no table of the index's: read here, through the SDK, off the stories
			// table read before them)
			const bool read = (wanted.Text(i) == "text_nodes") ? TextNodes(doc, expression, tables, table, why)
														   : ReadTable(doc, wanted.Text(i), table, readAgain, why);
			if (!read)
				return nullptr;
			if (readAgain)
				again += (again.empty() ? "" : ", ") + table.fName;
			tables.push_back(table);
		}
		Table styles;
		if (!StyleNames(doc, styles, again, why))
			return nullptr;
		tables.push_back(styles);

		// Laid out as kid_xpath.h says: the shape, then each table's name, columns and cells as spans of one pool.
		std::vector<size_t> shape(1, tables.size());
		KIDMCPRust::Strings strings;
		for (size_t t = 0; t < tables.size(); ++t)
		{
			const Table& table = tables[t];
			shape.push_back(table.fColumns.size());
			shape.push_back(table.fRows.size());
			strings.Add(table.fName);
			for (size_t c = 0; c < table.fColumns.size(); ++c)
				strings.Add(table.fColumns[c]);
			for (size_t row = 0; row < table.fRows.size(); ++row)
				for (size_t c = 0; c < table.fColumns.size(); ++c)
					strings.Add(c < table.fRows[row].size() ? table.fRows[row][c] : std::string());
		}
		const std::string name = docName.GetUTF8String();
		KidXPath* const question = ::kid_xpath_start(KIDMCPRust::Bytes(name), name.size(), KIDMCPRust::Bytes(expression), expression.size(),
			&shape[0], shape.size(), strings.Spans(), strings.Count(), strings.Pool(), strings.PoolSize(),
			static_cast<uint32_t>(seconds) * 1000u, TimezoneMinutes());
		if (question == nullptr)
		{
			why = "the XPath tool had no memory for the question";
			return nullptr;
		}

		// THE WAIT, a slice at a time: what is sent to this thread meanwhile is answered between two slices (PM_QS_SENDMESSAGE
		// delivers the sent messages alone - nothing posted runs here). Past its time the evaluation is asked to stop; kx stops
		// at its own limit first.
		const ULONGLONG deadline = ::GetTickCount64() + static_cast<ULONGLONG>(seconds) * 1000ull + 2000ull;
		bool stopped = false;
		while (::kid_xpath_wait(question, kSliceMs) == 0)
		{
			MSG unused;
			::PeekMessageW(&unused, nil, 0, 0, PM_NOREMOVE | PM_QS_SENDMESSAGE);
			if (!stopped && ::GetTickCount64() > deadline)
			{
				::kid_xpath_cancel(question);
				stopped = true;
			}
		}
		return question;
	}

	/** What a KXLM fault (a limit) says beside its code. */
	std::string Limits(int seconds)
	{
		return " - the limits: time_limit " + std::to_string(seconds) + " s, 2,000,000 items in a sequence, 1,000 calls deep, 512 MiB";
	}
}


bool KIDMCPXPathTool::Run(const Request& r, std::string& out)
{
	out.clear();
	if (r.fExpression.empty())
	{
		out = "give expression - XPath 3.1 over the document's tree: //paragraph[@style = 'Heading 2'][following-sibling::paragraph[1]/@style = 'Heading 2']";
		return false;
	}
	std::string why;
	IDocument* const doc = KIDMCPSqlTool::ChosenDocument(r.fDocument, why);
	if (doc == nil)
	{
		out = why;
		return false;
	}
	const int seconds = (std::max)(1, (std::min)(r.fTimeLimit, kMostSeconds));
	std::string again;
	Held held(Asked(doc, r.fExpression, seconds, again, why));
	if (held.fQuestion == nullptr)
	{
		out = why;
		return false;
	}
	const int shown = (std::max)(0, (std::min)(r.fMaxNodes, kMostNodes));
	KIDMCPRust::Answer answer(r.fJson ? ::kid_xpath_answer_json(held.fQuestion, static_cast<size_t>(shown))
									  : ::kid_xpath_answer(held.fQuestion, static_cast<size_t>(shown)));
	if (!answer.Ok())
	{
		out = answer.Why();
		if (out.compare(0, 4, "KXLM") == 0)
			out += Limits(seconds);
		return false;
	}
	out = answer.Text(0);
	if (!again.empty())
		out += "\nread from the DOM now (the document changed since): " + again;
	return true;
}

bool KIDMCPXPathTool::Find(IDocument* doc, const std::string& expression, int seconds, size_t most, Found& found, std::string& why)
{
	found = Found();
	if (doc == nil || expression.empty())
	{
		why = "give the expression - XPath 3.1 over the document's tree: //paragraph[@style = 'Heading 2']";
		return false;
	}
	seconds = (std::max)(1, (std::min)(seconds, kMostSeconds));
	std::string again;
	Held held(Asked(doc, expression, seconds, again, why));
	if (held.fQuestion == nullptr)
		return false;
	KIDMCPRust::Answer answer(::kid_xpath_found(held.fQuestion, most));
	if (!answer.Ok())
	{
		why = answer.Why();
		if (why.compare(0, 4, "KXLM") == 0)
			why += Limits(seconds);
		return false;
	}
	// (the texts: the nodes handed, then the values kept; the numbers: how many handed, how many nodes, how many values, how
	// many of the nodes are none of the document's)
	const size_t handed = static_cast<size_t>(answer.Int(0));
	for (size_t i = 0; i < answer.Texts(); ++i)
		(i < handed ? found.fTargets : found.fValues).push_back(answer.Text(i));
	found.fNodes = static_cast<size_t>(answer.Int(1));
	found.fValueCount = static_cast<size_t>(answer.Int(2));
	found.fPlaceless = static_cast<size_t>(answer.Int(3));
	return true;
}

// End, KIDMCPXPathTool.cpp.
