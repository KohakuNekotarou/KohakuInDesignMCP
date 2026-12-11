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
#include "KIDMCPValuesTool.h"	// ComposeWhatEditsLeftDamaged - where a paragraph is set is read composed
#include "kid/kid_xpath.h"

// Interface includes:
#include "IApplication.h"			// QueryDocumentList - is the document still open
#include "IDataBase.h"				// SaveRestoreModifiedState - a read leaves a clean document clean
#include "IDocument.h"
#include "IDocumentList.h"
#include "IHierarchy.h"				// what GetOwnerPageUID takes
#include "ILayoutUtils.h"			// GetOwnerPageUID - a frame column's page
#include "IPageList.h"				// GetPageString - a page named as the Pages panel names it
#include "IParcelList.h"			// GetParcelFrameUID - the frame column a parcel is set in
#include "ISession.h"
#include "IStyleGroupHierarchy.h"
#include "IStyleGroupManager.h"		// GetRootStyleUID - [None], the character style a run of which is no span
#include "ITextModel.h"
#include "ITextParcelList.h"		// GetParcelContaining - the parcel a character is set in (none: overset)
#include "ITextUtils.h"				// GetPageUIDRef - the page of a frame outside the hierarchy
#include "IWaxIterator.h"
#include "IWaxLine.h"
#include "IWaxStrand.h"				// a story's composed lines

// General includes:
#include "CmdUtils.h"				// ProcessScheduledCmds - what InDesign does after a command, done before composing
#include "ErrorUtils.h"				// PMGetGlobalErrorCode - no scheduled command is run under a set error
#include "K2SmartPtr.h"				// K2::scoped_ptr - the wax iterator is the caller's to delete
#include "ParcelKey.h"
#include "PMString.h"
#include "SpreadID.h"				// kPageBoss - what a frame's owner has to be to be a page
#include "TextID.h"					// kFrameListBoss - the strand a story's lines are in
#include "TextChar.h"			// kTextChar_StyleGroupPathSeparator
#include "WideString.h"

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

	/** A style's name in Find/Change's tree: its untranslated full path, its groups joined by ":" (GetFullPath joins them
		with a private-use character drawn as nothing), InDesign's own NormalParagraphStyle named as the Help names it -
		the same in every language of InDesign. Empty: no style of the document's. */
	std::string TreeName(IDataBase* db, int64_t id)
	{
		if (db == nil || id <= 0 || id > 0x7FFFFFFF)
			return std::string();
		const UID uid(static_cast<uint32>(id));
		if (!db->IsValidUID(uid))
			return std::string();
		InterfacePtr<IStyleGroupHierarchy> hierarchy(db, uid, UseDefaultIID());
		if (hierarchy == nil)
			return std::string();
		const WideString raw(hierarchy->GetFullPath(kFalse));
		WideString words;
		for (WideString::const_iterator at = raw.begin(); at != raw.end(); ++at)
		{
			const uint32 c = static_cast<uint32>(*at);
			words.Append(UTF32TextChar((c == static_cast<uint32>(kTextChar_StyleGroupPathSeparator)) ? static_cast<uint32>(kTextChar_Colon) : c));
		}
		PMString path(words);
		path.SetTranslatable(kFalse);
		std::string out = path.GetUTF8String();
		return (out == "NormalParagraphStyle") ? std::string("[Basic Paragraph]") : out;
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
		// tree's builder takes for "no span" - found by its UID, as Kohaku Find/Change's tree finds it.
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
				const std::string path = none ? std::string("[None]") : TreeName(db, id);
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

	/** The places UTF-8 text stands in, as InDesign counts them: one a character - one for a character outside the BMP too, as
		TextIndex and the DOM's index count it. */
	int32 PlacesOf(const std::string& utf8)
	{
		int32 places = 0;
		for (size_t i = 0; i < utf8.size(); ++i)
			if ((static_cast<unsigned char>(utf8[i]) & 0xC0) != 0x80)
				++places;
		return places;
	}

	/** The frame column the character at `at` is set in - kInvalidUID when it is overset (composed into no frame) or the story
		has no parcels. Read as the composition stands (ParagraphPlaces composes what edits left damaged first). */
	UID ColumnAt(ITextModel* model, TextIndex at)
	{
		if (model == nil || at < 0 || at >= model->TotalLength())
			return kInvalidUID;
		InterfacePtr<ITextParcelList> tpl(model->QueryTextParcelList(at));
		InterfacePtr<IParcelList> pl(tpl, UseDefaultIID());
		if (tpl == nil || pl == nil)
			return kInvalidUID;
		const ParcelKey key = tpl->GetParcelContaining(at);
		return key.IsValid() ? pl->GetParcelFrameUID(key) : kInvalidUID;
	}

	/** The page a frame column stands on, named as the Pages panel names it - "" on the pasteboard. Find/Change's tree reads it
		so (Kohaku Find/Change's GetFramePageString): GetOwnerPageUID first - ITextUtils::GetPageUIDRef counts a page's bleed as
		the page, where the DOM's parentPage says pasteboard -, GetPageUIDRef for a frame outside the hierarchy. Read once a
		column. */
	std::string PageOfColumn(IDocument* doc, UID column, std::map<UID, std::string>& known)
	{
		const std::map<UID, std::string>::const_iterator seen = known.find(column);
		if (seen != known.end())
			return seen->second;
		std::string name;
		IDataBase* const db = ::GetDataBase(doc);
		InterfacePtr<IHierarchy> placed(db, column, UseDefaultIID());
		// (not yet under a spread: asked nothing - GetOwnerPageUID walked a half-built hierarchy into an access violation once)
		if (placed == nil || placed->GetSpreadUID() != kInvalidUID)
		{
			UID page = kInvalidUID;
			Utils<ILayoutUtils> layout;
			if (placed != nil && layout.Exists())
				page = layout->GetOwnerPageUID(placed);
			Utils<ITextUtils> text;
			if (page == kInvalidUID && text.Exists())
				page = text->GetPageUIDRef(UIDRef(db, column)).GetUID();
			// (GetOwnerPageUID answers the SPREAD for a frame on no page: the pasteboard, said by no @page)
			InterfacePtr<IPageList> pages(doc, UseDefaultIID());
			if (page != kInvalidUID && pages != nil && db->GetClass(page) == kPageBoss)
			{
				PMString words;
				pages->GetPageString(page, &words, kTrue /*the section's name*/, kFalse /*the section's own style*/);
				words.SetTranslatable(kFalse);
				name = words.GetUTF8String();
			}
		}
		known[column] = name;
		return name;
	}

	/** How many lines a paragraph is set in - [start, end) its characters, its return at `end`: the composed lines that stand
		in it, as Find/Change's tree counts them (Kohaku Find/Change's StoryReader::LinesOf). */
	int32 LinesOf(ITextModel* model, TextIndex start, TextIndex end)
	{
		InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
		if (strand == nil)
			return 0;
		K2::scoped_ptr<IWaxIterator> lines(strand->NewWaxIterator());
		if (lines == nil)
			return 0;
		const TextIndex past = (std::max)(end, start + 1);
		int32 count = 0;
		// (the first line handed back is the one `start` stands in - or, where no line was made for it, one beside it: a line
		// that ends at or before `start` is another paragraph's)
		for (IWaxLine* line = lines->GetFirstWaxLine(start); line != nil && line->TextOrigin() < past && count < 100000; line = lines->GetNextWaxLine())
			if (line->TextOrigin() + line->GetTextSpan() > start)
				++count;
		return count;
	}

	/** paragraph_places (story, start, page, overset, lines) - WHERE EACH PARAGRAPH IS SET, for an expression that asks it
		(kid_xpath_tables names it then): of each row of the paragraphs table read, the page it starts on ("" on the pasteboard
		or overset), overset ("1") when its start or its last character is composed into no frame - it keeps the page it starts
		on -, and the lines it is set in (0 for none). Find/Change's tree reads them so. Composing dirties a document: a clean one
		is left clean. */
	bool ParagraphPlaces(IDocument* doc, const std::vector<Table>& read, Table& out, std::string& why)
	{
		out = Table();
		out.fName = "paragraph_places";
		static const char* const kColumns[] = { "story", "start", "page", "overset", "lines" };
		out.fColumns.assign(kColumns, kColumns + 5);
		const Table* paragraphs = nil;
		for (size_t t = 0; t < read.size() && paragraphs == nil; ++t)
			if (read[t].fName == "paragraphs")
				paragraphs = &read[t];
		const std::vector<std::string>* const c = (paragraphs != nil) ? &paragraphs->fColumns : nil;
		const size_t storyAt = (c != nil) ? static_cast<size_t>(std::find(c->begin(), c->end(), "story") - c->begin()) : 0;
		const size_t startAt = (c != nil) ? static_cast<size_t>(std::find(c->begin(), c->end(), "start") - c->begin()) : 0;
		const size_t contentsAt = (c != nil) ? static_cast<size_t>(std::find(c->begin(), c->end(), "contents") - c->begin()) : 0;
		if (c == nil || storyAt >= c->size() || startAt >= c->size() || contentsAt >= c->size())
		{
			why = "where the paragraphs are set is read off the paragraphs table (story, start, contents), and it was not read";
			return false;
		}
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
		IDataBase* const db = ::GetDataBase(doc);
		if (db == nil)
		{
			why = "the document's database could not be reached";
			return false;
		}
		IDataBase::SaveRestoreModifiedState keepClean(db);
		std::map<UID, std::string> pages;
		for (size_t r = 0; r < paragraphs->fRows.size(); ++r)
		{
			const std::vector<std::string>& row = paragraphs->fRows[r];
			if (storyAt >= row.size() || startAt >= row.size() || contentsAt >= row.size())
				continue;
			const long long id = std::atoll(row[storyAt].c_str());
			const long long from = std::atoll(row[startAt].c_str());
			if (id <= 0 || id > 0x7FFFFFFF || from < 0 || from > 0x7FFFFFFF)
				continue;
			const UID story(static_cast<uint32>(id));
			if (!db->IsValidUID(story))
				continue;
			InterfacePtr<ITextModel> model(db, story, UseDefaultIID());
			if (model == nil)
				continue;
			// [start, end) its characters, its return (if it ends with one) at end.
			const TextIndex start = static_cast<TextIndex>(from);
			const std::string& contents = row[contentsAt];
			const int32 places = PlacesOf(contents);
			const TextIndex end = start + places - ((!contents.empty() && contents[contents.size() - 1] == '\r') ? 1 : 0);
			const TextIndex last = (end > start) ? end - 1 : start;
			const UID first = ColumnAt(model, start);
			std::string page;
			bool overset = (first == kInvalidUID);
			if (!overset)
			{
				page = PageOfColumn(doc, first, pages);
				overset = (last > start && ColumnAt(model, last) == kInvalidUID);
			}
			const int32 lines = (first != kInvalidUID) ? LinesOf(model, start, end) : 0;
			std::vector<std::string> placed;
			placed.push_back(row[storyAt]);
			placed.push_back(row[startAt]);
			placed.push_back(page);
			placed.push_back(overset ? "1" : "0");
			placed.push_back(std::to_string(static_cast<long long>(lines)));
			out.fRows.push_back(placed);
		}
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

		// THE TABLES the expression needs (the stories always; the pages and objects, the runs, for an expression that names them),
		// then the styles' names as the tree writes them.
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
			// (where the paragraphs are set is no table of the index's: read here, off the paragraphs read before it)
			const bool read = (wanted.Text(i) == "paragraph_places") ? ParagraphPlaces(doc, tables, table, why)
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
	KIDMCPRust::Answer answer(::kid_xpath_answer(held.fQuestion, static_cast<size_t>(shown)));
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
