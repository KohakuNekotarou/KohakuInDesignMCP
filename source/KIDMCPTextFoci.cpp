//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the text_focus tool. See KIDMCPTextFoci.h.
//
//  another plug-in's code is the model for making a focus and letting one go - Let, the usable-model
//  check and InManager are theirs, with KIDMCP's names: what they measured is kept as they measured it.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IApplication.h"
#include "IDataBase.h"
#include "IDocument.h"
#include "IDocumentList.h"
#include "ISession.h"
#include "ITextFocus.h"
#include "ITextFocusManager.h"
#include "ITextModel.h"
#include "IViewObjectChanges.h"		// a focus's target database (KIDMCPTextFocus.h)

// General includes:
#include "PersistUtils.h"			// ::GetDataBase
#include "PMString.h"
#include "RangeData.h"

#include <cstdio>
#include <map>
#include <sstream>
#include <vector>
#include <windows.h>				// MultiByteToWideChar - find's text as code points

// Project includes:
#include "KIDMCPID.h"				// kKIDMCPTextFocusBoss
#include "KIDMCPTextAttr.h"			// FindStory - the same ids text_attributes accepts
#include "KIDMCPTextFoci.h"
#include "KIDMCPTextFocus.h"		// IsLost
#include "KIDMCPTextRead.h"			// WholeCodePoints - one entry a text index

namespace
{
	struct Mark
	{
		std::string	name;
		ITextFocus*	focus;			// AddRef'd (NewFocus)
		IDataBase*	db;				// compared against the open documents' databases, never followed before that
		UID			story;
		std::string	document;		// its name when the mark was pinned
		TextIndex	pinnedStart;
		TextIndex	pinnedEnd;
		Mark() : focus(nil), db(nil), story(kInvalidUID), pinnedStart(0), pinnedEnd(0) {}
	};
	std::vector<Mark> gMarks;		// in the order pinned
	const size_t kMostMarks = 100;
	// A CEILING OF THEIR OWN FOR A SCRIPT MARK'S FOCI (2026-11-07 night, the re-check): counted with the pins, a document with many
	//  script marks had the person's and the client's own pins refused. Past it, a script mark stays where it was put.
	const size_t kMostMarkFoci = 1000;

	/** (2026-11-07 night) A name of this plug-in's own - a script mark's (KIDMCPScriptMarks): "\x01mark:<n>". Not listed, not
		among the names, not let go by drop_all or kesUnpin() - its mark lets it go - and not counted with the pins. */
	bool Reserved(const std::string& name)
	{
		return !name.empty() && name[0] == '\x01';
	}

	size_t VisibleCount()
	{
		size_t n = 0;
		for (size_t i = 0; i < gMarks.size(); ++i)
			if (!Reserved(gMarks[i].name))
				++n;
		return n;
	}

	size_t ReservedCount()
	{
		return gMarks.size() - VisibleCount();
	}
	const size_t kShownInList = 60;
	const size_t kMostRead = 4000;

	/** The open document whose database db is - a place, not the pointer: compared, never followed. nil when none is. */
	IDocument* OpenDocumentOf(IDataBase* db)
	{
		if (db == nil)
			return nil;
		ISession* const session = GetExecutionContextSession();
		InterfacePtr<IApplication> application((session != nil) ? session->QueryApplication() : nil);
		InterfacePtr<IDocumentList> documents((application != nil) ? application->QueryDocumentList() : nil);
		if (documents == nil)
			return nil;
		for (int32 i = 0; i < documents->GetDocCount(); ++i)
		{
			IDocument* const doc = documents->GetNthDoc(i);
			if (doc != nil && ::GetDataBase(doc) == db)
				return doc;
		}
		return nil;
	}

	std::string NameOf(IDocument* doc)
	{
		if (doc == nil)
			return std::string();
		PMString name;
		doc->GetName(name);
		name.SetTranslatable(kFalse);
		return name.GetUTF8String();
	}

	// Is f one of the foci this manager holds now? Its list walked, the pointer compared, nothing else read (another plug-in's).
	bool InManager(ITextFocusManager* mgr, const ITextFocus* f)
	{
		if (mgr == nil || f == nil)
			return false;
		const int32 n = mgr->GetFocusCount();
		for (int32 i = 0; i < n; ++i)
		{
			InterfacePtr<ITextFocus> nth(mgr->QueryNthFocus(i));
			if (nth.get() == f)
				return true;
		}
		return false;
	}

	// Let one go (another plug-in's LetKept): its target database cleared, then out of its story's manager, then our reference - the
	// last two only while it is still in that manager's list. Otherwise it is dropped untouched: a leak beats a call into
	// what may be gone.
	void Let(Mark& m)
	{
		if (m.focus == nil)
			return;
		if (OpenDocumentOf(m.db) != nil)
		{
			InterfacePtr<IViewObjectChanges> view(m.focus, UseDefaultIID());
			if (view != nil)
				view->SetTargetDB(nil);
			if (m.db->IsValidUID(m.story))
			{
				InterfacePtr<ITextModel> model(m.db, m.story, UseDefaultIID());
				InterfacePtr<ITextFocusManager> mgr(model, UseDefaultIID());
				if (mgr != nil && InManager(mgr, m.focus))
				{
					mgr->RemoveFocus(m.focus);
					m.focus->Release();
				}
			}
		}
		m.focus = nil;
	}

	// The model of a mark that is still usable - its document open, its story there, the focus in that story's manager and
	// on that story's model - AddRef'd; nil otherwise.
	ITextModel* QueryUsableModel(const Mark& m)
	{
		if (m.focus == nil || OpenDocumentOf(m.db) == nil || !m.db->IsValidUID(m.story))
			return nil;
		InterfacePtr<ITextModel> model(m.db, m.story, UseDefaultIID());
		InterfacePtr<ITextFocusManager> mgr(model, UseDefaultIID());
		InterfacePtr<ITextModel> focusModel(m.focus->QueryModel());
		if (model == nil || mgr == nil || !InManager(mgr, m.focus) || focusModel.get() != model.get())
			return nil;
		return model.forget();
	}

	void AppendUtf8(std::string& s, uint32 cp)
	{
		if (cp < 0x80)
			s += static_cast<char>(cp);
		else if (cp < 0x800)
		{
			s += static_cast<char>(0xC0 | (cp >> 6));
			s += static_cast<char>(0x80 | (cp & 0x3F));
		}
		else if (cp < 0x10000)
		{
			s += static_cast<char>(0xE0 | (cp >> 12));
			s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
			s += static_cast<char>(0x80 | (cp & 0x3F));
		}
		else if (cp < 0x110000)
		{
			s += static_cast<char>(0xF0 | (cp >> 18));
			s += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
			s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
			s += static_cast<char>(0x80 | (cp & 0x3F));
		}
	}

	/** The text of [from, to) as one line: a paragraph's end <para>, a tab <tab>, a forced line break <line>, every other
		invisible <U+XXXX> (text_attributes chars= says what one is). At most `most` characters; cut says it was cut. */
	std::string Shown(const std::vector<int32>& cps, TextIndex from, TextIndex to, size_t most, bool& cut)
	{
		std::string s;
		cut = false;
		TextIndex stop = to;
		if (stop - from > static_cast<TextIndex>(most))
		{
			stop = from + static_cast<TextIndex>(most);
			cut = true;
		}
		for (TextIndex i = from; i < stop && i < static_cast<TextIndex>(cps.size()); ++i)
		{
			const uint32 cp = static_cast<uint32>(cps[i]);
			if (cp == 0x0D)
				s += "<para>";
			else if (cp == 0x09)
				s += "<tab>";
			else if (cp == 0x0A)
				s += "<line>";
			else if (cp < 0x20 || cp == 0xFEFF || cp == 0xFFFC || cp == 0x2028 || cp == 0x2029 || (cp >= 0xD800 && cp <= 0xDFFF))
			{
				char hex[16] = { 0 };
				std::snprintf(hex, sizeof(hex), "<U+%04X>", static_cast<unsigned int>(cp));
				s += hex;
			}
			else
				AppendUtf8(s, cp);
		}
		return s;
	}

	std::string Where(TextIndex start, TextIndex end)
	{
		std::ostringstream o;
		if (start == end)
			o << "a caret at " << start;
		else
			o << "[" << start << "-" << end << ")";
		return o.str();
	}

	std::string StoryId(UID story)
	{
		std::ostringstream o;
		o << "u" << std::hex << story.Get();
		return o.str();
	}

	/** find's text as code points (UTF-8 in, through UTF-16 - surrogate pairs joined). */
	std::vector<int32> CodePoints(const std::string& utf8)
	{
		std::vector<int32> cps;
		if (utf8.empty())
			return cps;
		const int n = ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nil, 0);
		std::wstring w(static_cast<size_t>(n > 0 ? n : 0), L'\0');
		if (n > 0)
			::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &w[0], n);
		for (size_t i = 0; i < w.size(); ++i)
		{
			const uint32 u = static_cast<uint32>(w[i]);
			if (u >= 0xD800 && u <= 0xDBFF && i + 1 < w.size())
			{
				const uint32 low = static_cast<uint32>(w[i + 1]);
				if (low >= 0xDC00 && low <= 0xDFFF)
				{
					cps.push_back(static_cast<int32>(0x10000 + ((u - 0xD800) << 10) + (low - 0xDC00)));
					++i;
					continue;
				}
			}
			cps.push_back(static_cast<int32>(u));
		}
		return cps;
	}

	/** How often `needle` stands in a story's code points - the story's end (the last) not counted, as pin's own search. */
	int Occurrences(const std::vector<int32>& cps, const std::vector<int32>& needle)
	{
		if (needle.empty())
			return 0;
		const TextIndex last = static_cast<TextIndex>(cps.size()) - 1;
		int seen = 0;
		for (TextIndex i = 0; i + static_cast<TextIndex>(needle.size()) <= last; ++i)
		{
			bool same = true;
			for (size_t k = 0; k < needle.size() && same; ++k)
				same = (cps[i + k] == needle[k]);
			if (same)
				++seen;
		}
		return seen;
	}

	Mark* Find(const std::string& name)
	{
		for (size_t i = 0; i < gMarks.size(); ++i)
			if (gMarks[i].name == name)
				return &gMarks[i];
		return nil;
	}

	/** A mark named `name` on [from, to) of the story, appended to gMarks - the one way a mark is made (the tool's pin and the
		DOM's text.kesPin, 2026-11-03). false, `why` saying so, when InDesign makes no focus. */
	bool NewMark(const UIDRef& found, TextIndex from, TextIndex to, const std::string& name, std::string& why)
	{
		IDataBase* const db = found.GetDataBase();
		InterfacePtr<ITextModel> model(found, UseDefaultIID());
		InterfacePtr<ITextFocusManager> mgr(model, UseDefaultIID());
		if (mgr == nil)
		{
			why = "the story has no focus manager, which should not happen. Nothing was pinned.";
			return false;
		}
		// another plug-in's MakeFocus: a focus of our own class, its target the document's database (KIDMCPTextFocus.h - without a
		// target its snapshots go nowhere, and an Undo leaves it behind as InDesign's own focus is left). AddRef'd.
		ITextFocus* const focus = mgr->NewFocus(RangeData(from, to, RangeData::kLeanForward), kKIDMCPTextFocusBoss);
		if (focus == nil)
		{
			why = "InDesign made no focus for that range. Nothing was pinned.";
			return false;
		}
		InterfacePtr<IViewObjectChanges> view(focus, UseDefaultIID());
		if (view != nil)
			view->SetTargetDB(db);

		Mark m;
		m.name = name;
		m.focus = focus;
		m.db = db;
		m.story = found.GetUID();
		m.document = NameOf(OpenDocumentOf(db));
		m.pinnedStart = from;
		m.pinnedEnd = to;
		gMarks.push_back(m);
		return true;
	}

	bool Pin(const KIDMCPTextFoci::Request& r, std::string& out)
	{
		if (r.name.empty() || r.name.size() > 64)
		{
			out = "pin needs name - the mark's name, 64 characters at most. Nothing was pinned.";
			return false;
		}
		if (const Mark* had = Find(r.name))
		{
			out = "a mark named \"" + r.name + "\" is pinned already (on story " + StoryId(had->story) + " of " + had->document
				+ ") - drop it first, or choose another name. Nothing was pinned.";
			return false;
		}
		if (VisibleCount() >= kMostMarks)
		{
			out = "a hundred marks are pinned already - drop some first. Nothing was pinned.";
			return false;
		}
		if (r.hasRange == r.hasFind)
		{
			out = "pin needs range (the story's text indexes) or find (the text to pin) - one of them. Nothing was pinned.";
			return false;
		}
		if (r.hasNth && !r.hasFind)
		{
			out = "nth goes with find (which occurrence of its text). Nothing was pinned.";
			return false;
		}
		UIDRef found(nil, kInvalidUID);
		std::string why;
		std::string storyId = r.story;
		// FIND WITH NO STORY (2026-11-03; the usability round of the same day had to learn a
		//  story's id first): looked for in every story of the active document, as mark text= is. In one story it is that one; in
		//  several, nothing is pinned and the answer names them with how often - story chooses.
		if (storyId.empty() && r.hasFind)
		{
			std::vector<std::string> ids;
			if (!KIDMCPTextAttr::ListedStories(ids, why, r.document))
			{
				out = why + " Nothing was pinned.";
				return false;
			}
			const std::vector<int32> needle = CodePoints(r.find);
			std::vector<std::pair<std::string, int> > hits;
			for (size_t s = 0; s < ids.size() && !needle.empty(); ++s)
			{
				UIDRef ref(nil, kInvalidUID);
				std::string skipped;
				if (!KIDMCPTextAttr::FindStory(ids[s], ref, skipped, r.document))
					continue;
				IDataBase::SaveRestoreModifiedState keep(ref.GetDataBase());		// reading must not dirty the document
				InterfacePtr<ITextModel> text(ref, UseDefaultIID());
				if (text == nil)
					continue;
				std::vector<int32> held;
				KIDMCPTextRead::WholeCodePoints(text, held);
				const int n = Occurrences(held, needle);
				if (n > 0)
					hits.push_back(std::make_pair(ids[s], n));
			}
			if (hits.size() != 1)
			{
				std::ostringstream o;
				if (hits.empty())
					o << "find's text is in no story of " << (r.document.empty() ? "the active document" : "the document named") << " (" << ids.size() << " searched, matched character by "
						 "character). Nothing was pinned.";
				else
				{
					o << "find's text is in " << hits.size() << " stories - give story to say which. Nothing was pinned:";
					for (size_t i = 0; i < hits.size(); ++i)
						o << (i ? "," : "") << " " << hits[i].first << " (" << hits[i].second << " time(s))";
				}
				out = o.str();
				return false;
			}
			storyId = hits.front().first;
		}
		if (storyId.empty())
		{
			out = "pin needs story - the story's id as text_attributes lists it (u109) - or find, which alone looks in every story. "
				  "Nothing was pinned.";
			return false;
		}
		if (!KIDMCPTextAttr::FindStory(storyId, found, why, r.document))
		{
			out = why;
			return false;
		}
		IDataBase* const db = found.GetDataBase();
		IDataBase::SaveRestoreModifiedState keepClean(db);		// reading must not dirty the document (KIDMCPTextRead.h)
		InterfacePtr<ITextModel> model(found, UseDefaultIID());
		InterfacePtr<ITextFocusManager> mgr(model, UseDefaultIID());
		if (model == nil || mgr == nil)
		{
			out = "the story " + storyId + " has no text model or focus manager, which should not happen. Nothing was pinned.";
			return false;
		}
		std::vector<int32> cps;
		KIDMCPTextRead::WholeCodePoints(model, cps);
		// The story's last character - its end - is not pinned: a range reaches to it, not past it.
		const TextIndex last = static_cast<TextIndex>(cps.size()) - 1;
		TextIndex from = 0, to = 0;
		if (r.hasRange)
		{
			char dash = 0;
			std::istringstream in(r.range);
			if (!(in >> from) || from < 0)
			{
				out = "range is 'from-to' (to excluded) or 'from' alone for a caret - the story's text indexes, from 0; '" + r.range
					+ "' is neither. Nothing was pinned.";
				return false;
			}
			to = from;
			if (in >> dash)
			{
				if (dash != '-' || !(in >> to) || to < from)
				{
					out = "range is 'from-to' with to at or beyond from (to excluded), or 'from' alone; '" + r.range
						+ "' is neither. Nothing was pinned.";
					return false;
				}
			}
			if (to > last)
			{
				std::ostringstream bad;
				bad << "range " << r.range << " runs past the story: its text indexes are 0.." << last
					<< " (the last is the story's end, reached but not taken). Nothing was pinned.";
				out = bad.str();
				return false;
			}
		}
		else
		{
			const std::vector<int32> needle = CodePoints(r.find);
			if (needle.empty())
			{
				out = "find is the text to pin - it is empty. Nothing was pinned.";
				return false;
			}
			const int wanted = r.hasNth ? r.nth : 1;
			if (wanted < 1)
			{
				out = "nth counts the occurrences from 1. Nothing was pinned.";
				return false;
			}
			int seen = 0;
			bool got = false;
			for (TextIndex i = 0; i + static_cast<TextIndex>(needle.size()) <= last && !got; ++i)
			{
				bool same = true;
				for (size_t k = 0; k < needle.size() && same; ++k)
					same = (cps[i + k] == needle[k]);
				if (same && ++seen == wanted)
				{
					from = i;
					to = i + static_cast<TextIndex>(needle.size());
					got = true;
				}
			}
			if (!got)
			{
				std::ostringstream bad;
				bad << "find's text is in story " << storyId << " " << seen << " time(s)"
					<< (seen > 0 ? " - fewer than nth" : "") << ". Nothing was pinned. (It is matched character by character "
					   "as the story holds its text; a character beyond U+FFFF was not measured.)";
				out = bad.str();
				return false;
			}
		}

		if (!NewMark(found, from, to, r.name, out))
			return false;
		const Mark& m = gMarks.back();

		bool cut = false;
		const std::string shown = Shown(cps, from, to, kShownInList, cut);
		std::ostringstream o;
		o << "pinned \"" << r.name << "\" on story " << StoryId(m.story) << " of " << m.document << ": " << Where(from, to)
		  << (from == to ? std::string() : " \"" + shown + (cut ? "...\"" : "\"")) << ". It follows typing, deleting, a "
			 "Change All, Undo and Redo; text_focus list says where it is now. Nothing was saved in the document.";
		out = o.str();
		return true;
	}

	/** One mark's line, or "" with gone set when it can no longer be read. */
	std::string Line(const Mark& m, size_t most, bool& gone)
	{
		gone = false;
		InterfacePtr<ITextModel> model(QueryUsableModel(m));
		if (model == nil)
		{
			gone = true;
			return m.name + "\tGONE - its story or its document went (it was on " + m.document + "); let go";
		}
		IDataBase::SaveRestoreModifiedState keepClean(m.db);
		std::vector<int32> cps;
		KIDMCPTextRead::WholeCodePoints(model, cps);
		const RangeData now = m.focus->GetCurrentRange();
		const TextIndex start = now.Start(nil);
		const TextIndex end = now.End();
		bool cut = false;
		const std::string shown = Shown(cps, start, end, most, cut);
		std::ostringstream o;
		o << m.name << "\t" << StoryId(m.story) << "\t" << Where(start, end) << "\t";
		if (start == end)
			o << (m.pinnedStart == m.pinnedEnd ? "(a caret)" : "(EMPTY - its text was deleted)");
		else
			o << "\"" << shown << (cut ? "...\"" : "\"");
		const int32 moved = start - m.pinnedStart;
		const int32 grew = (end - start) - (m.pinnedEnd - m.pinnedStart);
		o << "\t";
		if (moved == 0 && grew == 0)
			o << "where it was pinned";
		else
		{
			if (moved != 0)
				o << "moved " << (moved > 0 ? "+" : "") << moved;
			if (grew != 0)
				o << (moved != 0 ? ", " : "") << (grew > 0 ? "grew by " : "shrank by ") << (grew > 0 ? grew : -grew);
			o << " since pinned at " << Where(m.pinnedStart, m.pinnedEnd);
		}
		if (KIDMCPTextFocus::IsLost(m.focus))
			o << "\tLOST - an Undo or Redo it holds no snapshot of (of an edit older than the mark) came: the range above is "
				 "where it stopped, not to be trusted - drop it and pin again";
		return o.str();
	}

	/** Lets every mark go but the reserved ones; how many went. */
	size_t LetVisible()
	{
		size_t went = 0;
		for (std::vector<Mark>::iterator it = gMarks.begin(); it != gMarks.end(); )
		{
			if (Reserved(it->name))
			{
				++it;
				continue;
			}
			Let(*it);
			it = gMarks.erase(it);
			++went;
		}
		return went;
	}

	bool List(std::string& out)
	{
		if (VisibleCount() == 0)
		{
			out = "no marks - text_focus pin makes one";
			return true;
		}
		std::ostringstream o;
		o << VisibleCount() << " mark(s) - name, story, where it is now, its text (<para> a paragraph's end, <U+XXXX> another "
			 "invisible), how far it moved:";
		for (std::vector<Mark>::iterator it = gMarks.begin(); it != gMarks.end(); )
		{
			if (Reserved(it->name))
			{
				++it;
				continue;
			}
			bool gone = false;
			o << "\n" << Line(*it, kShownInList, gone);
			if (gone)
			{
				Let(*it);
				it = gMarks.erase(it);
			}
			else
				++it;
		}
		out = o.str();
		return true;
	}

	bool Read(const std::string& name, std::string& out)
	{
		Mark* const m = Find(name);
		if (m == nil)
		{
			out = "no mark is named \"" + name + "\" - text_focus list names them";
			return false;
		}
		bool gone = false;
		const std::string line = Line(*m, kMostRead, gone);
		if (gone)
		{
			Let(*m);
			gMarks.erase(gMarks.begin() + (m - &gMarks[0]));
		}
		out = line;
		return !gone;
	}

	bool Drop(const std::string& name, std::string& out)
	{
		for (std::vector<Mark>::iterator it = gMarks.begin(); it != gMarks.end(); ++it)
		{
			if (it->name != name)
				continue;
			Let(*it);
			gMarks.erase(it);
			out = "dropped \"" + name + "\" - " + std::to_string(VisibleCount()) + " mark(s) left";
			return true;
		}
		out = "no mark is named \"" + name + "\" - text_focus list names them";
		return false;
	}

	void LetAll()
	{
		for (size_t i = 0; i < gMarks.size(); ++i)
			Let(gMarks[i]);
		std::vector<Mark>().swap(gMarks);
	}
}

bool KIDMCPTextFoci::PinRange(const UIDRef& story, int32 from, int32 to, const std::string& name, std::string& why)
{
	if (name.empty() || name.size() > 64)
	{
		why = "a pin needs a name, 64 characters at most";
		return false;
	}
	InterfacePtr<ITextModel> model(story, UseDefaultIID());
	// The story's last character - its end - is not pinned: a range reaches to it, not past it (as the tool's pin).
	const int32 last = (model != nil) ? model->TotalLength() - 1 : -1;
	if (model == nil || from < 0 || to < from || to > last)
	{
		why = "the text is not in a story this can pin (its end, the story's last character, cannot be taken)";
		return false;
	}
	// THE SAME NAME AGAIN MOVES IT (the DOM's way - a script pins in a loop without keeping count; the tool refuses instead).
	//  THE NEW ONE MADE FIRST, THE OLD LET GO AFTER (2026-11-06, the 11-03 re-check's point 1): let go first, a pin that
	//  could not be made left the name with no pin at all - KIDMCPKeep replaces its stores in this order for that reason.
	const bool moving = (Find(name) != nil);
	const bool reserved = Reserved(name);
	if (!moving && (reserved ? ReservedCount() >= kMostMarkFoci : VisibleCount() >= kMostMarks))
	{
		why = reserved ? "a thousand script marks follow their text already - this one stays where it is put"
					   : "a hundred pins are made already - app.kesUnpin() some first";
		return false;
	}
	IDataBase::SaveRestoreModifiedState keepClean(story.GetDataBase());		// pinning must not dirty the document
	if (!NewMark(story, from, to, name, why))
		return false;		// (the old pin, if any, stands as it was)
	if (moving)
	{
		// The new one is the last (NewMark appends); the old one is the other of that name - found again, the append may
		// have moved the list.
		for (size_t i = 0; i + 1 < gMarks.size(); ++i)
		{
			if (gMarks[i].name != name)
				continue;
			Let(gMarks[i]);
			gMarks.erase(gMarks.begin() + i);
			break;
		}
	}
	return true;
}

bool KIDMCPTextFoci::Where(const std::string& name, UIDRef& story, int32& start, int32& end, bool& lost)
{
	lost = false;
	Mark* const m = Find(name);
	if (m == nil)
		return false;
	InterfacePtr<ITextModel> model(QueryUsableModel(*m));
	if (model == nil)
	{
		// Its story or its document went: let go, as the tool's list does.
		Let(*m);
		gMarks.erase(gMarks.begin() + (m - &gMarks[0]));
		return false;
	}
	const RangeData now = m->focus->GetCurrentRange();
	story = UIDRef(m->db, m->story);
	start = now.Start(nil);
	end = now.End();
	lost = KIDMCPTextFocus::IsLost(m->focus);
	return true;
}

void KIDMCPTextFoci::Names(std::vector<std::string>& out)
{
	out.clear();
	for (std::vector<Mark>::iterator it = gMarks.begin(); it != gMarks.end(); )
	{
		InterfacePtr<ITextModel> model(QueryUsableModel(*it));
		if (model == nil)
		{
			Let(*it);
			it = gMarks.erase(it);
			continue;
		}
		if (!Reserved(it->name))
			out.push_back(it->name);
		++it;
	}
}

int32 KIDMCPTextFoci::Unpin(const std::string& name)
{
	if (name.empty())
		return static_cast<int32>(LetVisible());		// a script mark's foci stay: their marks let them go
	std::string said;
	return Drop(name, said) ? 1 : 0;
}

bool KIDMCPTextFoci::Run(const Request& r, std::string& out)
{
	// THE OTHER TOOLS' WORDS FOR LETTING GO (2026-11-03, the usability round): mark clears, clipboard and find_change_prefs forget -
	//  "clear" here was refused. clear / remove / forget / delete: drop with a name, drop_all without.
	std::string a = r.action;
	if (a == "clear" || a == "remove" || a == "forget" || a == "delete")
		a = r.name.empty() ? "drop_all" : "drop";
	if (a != "pin" && a != "list" && a != "read" && a != "drop" && a != "drop_all")
	{
		out = "text_focus's action is pin, list (default), read, drop or drop_all";
		return false;
	}
	// What only pin takes is refused elsewhere rather than ignored.
	if (a != "pin" && (!r.story.empty() || r.hasRange || r.hasFind || r.hasNth))
	{
		out = "story, range, find and nth are for action=pin only - nothing was done";
		return false;
	}
	if ((a == "list" || a == "drop_all") && !r.name.empty())
	{
		out = "name is for pin, read and drop - " + a + " takes none. Nothing was done.";
		return false;
	}
	if ((a == "read" || a == "drop") && r.name.empty())
	{
		out = a + " needs name - text_focus list names the marks. Nothing was done.";
		return false;
	}
	if (a == "pin")
		return Pin(r, out);
	if (a == "list")
		return List(out);
	if (a == "read")
		return Read(r.name, out);
	if (a == "drop")
		return Drop(r.name, out);
	const size_t had = LetVisible();
	out = "dropped all " + std::to_string(had) + " mark(s)";
	return true;
}

void KIDMCPTextFoci::ForgetDocument(IDataBase* closing)
{
	if (closing == nil)
		return;
	for (std::vector<Mark>::iterator it = gMarks.begin(); it != gMarks.end(); )
	{
		if (it->db == closing)
		{
			Let(*it);		// the document still stands at kBeforeCloseDoc
			it = gMarks.erase(it);
		}
		else
			++it;
	}
}

void KIDMCPTextFoci::Shutdown()
{
	LetAll();
}

std::string KIDMCPTextFoci::ShownText(const std::vector<int32>& cps, int32 from, int32 to, size_t most, bool& cut)
{
	return Shown(cps, from, to, most, cut);
}

// End, KIDMCPTextFoci.cpp.
