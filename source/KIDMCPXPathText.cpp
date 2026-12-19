//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the stories read for the tool xpath's tree. See KIDMCPXPathText.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPXPathText.h"
#include "KIDMCPWordCount.h"			// IsInAFrame - where text is set is asked of a story in a frame alone

// Interface includes:
#include "IAnchoredObjectData.h"		// GetPosition - how an object in the text is anchored
#include "IAttrReport.h"				// QueryAttributeAt - a ruby's reading
#include "IAttributeStrand.h"			// GetStyleUID - a paragraph's style, a run of a character style; GetLocalOverrides
#include "ICellStylesFacade.h"			// GetSelectedCellStyles - a cell's style
#include "IComposeScanner.h"			// GetCompleteStyleAt - what a run is set in
#include "IDataBase.h"
#include "IDocument.h"					// its workspace: the character styles' root
#include "IDrawingStyle.h"
#include "IFontFamily.h"				// a run's font family, by its name
#include "IHierarchy.h"					// what GetOwnerPageUID takes; GetChildUID - the object an anchor holds
#include "IItemStrand.h"				// CollectOwnedItems - the footnotes' references, the anchored objects' anchors
#include "ILayoutUtils.h"				// GetOwnerPageUID - a frame column's page
#include "IPageList.h"					// GetPageString - a page named as the Pages panel names it
#include "IParcelList.h"				// GetParcelFrameUID - the frame column a parcel is set in
#include "IRubyStrand.h"				// IRubyAttrStrand - where the ruby is on (the file is IRubyStrand.h, the class is not)
#include "IStyleGroupHierarchy.h"		// GetFullPath - a style's name
#include "IStyleGroupManager.h"			// GetRootStyleUID - [None], the character style a run of which is no span
#include "ISwatchUtils.h"				// GetSwatchName - a run's fill
#include "ITableModel.h"
#include "ITableStylesFacade.h"			// GetTableStyle
#include "ITableTextContainer.h"		// GetAnchorTextIndex - where a table's anchor stands
#include "ITableTextContent.h"			// GetTextChunk - a row's text
#include "ITextAttrUtils.h"				// GetTotalAttributesAtIndex - InDesign's own "is the style overridden here"
#include "ITextAttrWideString.h"		// a ruby's reading
#include "ITextModel.h"
#include "ITextParcelList.h"			// GetParcelContaining - the parcel a character is set in (none: overset)
#include "ITextStoryThread.h"			// GetTextStart - a cell's text
#include "ITextStoryThreadDict.h"		// GetThreadBlockTextRange - a footnote's text; QueryThread - a cell's
#include "ITextStoryThreadDictHier.h"	// NextUID - the story's tables, a table in a cell among them
#include "ITextUtils.h"					// GetPageUIDRef - the page of a frame outside the hierarchy
#include "IWaxIterator.h"
#include "IWaxLine.h"
#include "IWaxStrand.h"					// a paragraph's lines

// General includes:
#include "AttributeBossList.h"
#include "CJKID.h"						// kRubyAttrStrandBoss and ruby's thirty attributes
#include "ConditionalTextID.h"			// kConditionalTextAttributeBoss - the conditions applied to text
#include "K2SmartPtr.h"					// K2::scoped_ptr - the wax iterator is the caller's to delete
#include "OwnedItemDataList.h"
#include "ParcelKey.h"
#include "PMString.h"
#include "SpreadID.h"					// kPageBoss - what a frame's owner has to be to be a page
#include "TableTypes.h"					// GridArea, GridAddress, RowRange
#include "TextChar.h"					// kTextChar_CR, kTextChar_StyleGroupPathSeparator
#include "TextID.h"						// the strands' bosses; kFootnoteReferenceBoss, kInlineBoss, kFrameListBoss
#include "textiterator.h"				// AppendToStringAndIncrement - the story's text in one read
#include "UIDList.h"
#include "UIDRef.h"
#include "Utils.h"
#include "WideString.h"

#include <algorithm>
#include <charconv>
#include <map>
#include <string>
#include <vector>

namespace
{
	/** A table in a cell in a table ...: no deeper than this (the reading recurses a level a table or a footnote) - Find/Change's
		tree's depth. */
	const int32 kDeepest = 32;

	/** THE ATTRIBUTES INDESIGN DOES NOT COUNT AS AN OVERRIDE (another plug-in's code, measured there): the
		conditions applied to text, and ruby's thirty - the DOM's styleOverridden reads false for a word whose only own attributes
		are these. */
	const ClassID kNoOverride[] =
	{
		kConditionalTextAttributeBoss,
		kTARubyAttrBoss,			kTARubyStringBoss,			kTAMojiRubyBoss,
		kTARubyOTProBoss,			kTARubyPointSizeBoss,		kTARubyRelativeSizeBoss,
		kTARubyAlignmentBoss,		kTARubyFontUIDBoss,			kTARubyFontStyleBoss,
		kTARubyAdjustParentBoss,	kTARubyXScaleBoss,			kTARubyYScaleBoss,
		kTARubyXOffsetBoss,			kTARubyYOffsetBoss,			kTARubyPositionBoss,
		kTARubyEdgeSpaceBoss,		kTARubyOverhangBoss,		kTARubyOverhangFlagBoss,
		kTARubyAutoScalingBoss,		kTARubyAutoScaleMinBoss,	kTARubyColorBoss,
		kTARubyTintBoss,			kTARubyOverprintBoss,		kTARubyStrokeColorBoss,
		kTARubyStrokeTintBoss,		kTARubyStrokeOverprintBoss,	kTARubyOutlineBoss,
		kTARubyAutoTCYNumDigitsBoss,kTARubyAutoTCYIncludeRomanBoss,
		kTARubyAutoTCYAutoScaleBoss
	};

	bool IsNoOverride(ClassID attr)
	{
		for (size_t i = 0; i < sizeof(kNoOverride) / sizeof(kNoOverride[0]); ++i)
			if (kNoOverride[i] == attr)
				return true;
		return false;
	}

	std::string Utf8(const PMString& words)
	{
		PMString plain(words);
		plain.SetTranslatable(kFalse);
		return plain.GetUTF8String();
	}

	/** A code point added to UTF-8 text - one that is none (a lone surrogate, past U+10FFFF) as U+FFFD, so the text keeps one
		character a place. */
	void AppendUtf8(std::string& out, uint32 c)
	{
		if ((c >= 0xD800 && c <= 0xDFFF) || c > 0x10FFFF)
			c = 0xFFFD;
		if (c < 0x80)
			out.push_back(static_cast<char>(c));
		else if (c < 0x800)
		{
			out.push_back(static_cast<char>(0xC0 | (c >> 6)));
			out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
		}
		else if (c < 0x10000)
		{
			out.push_back(static_cast<char>(0xE0 | (c >> 12)));
			out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
		}
		else
		{
			out.push_back(static_cast<char>(0xF0 | (c >> 18)));
			out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
		}
	}

	/** A NUMBER AS THE TREE SAYS ONE: three decimals at most, no zeros after them, no "-0" - its point a '.' whatever the C
		library's locale is (that locale is the whole process's): std::to_chars asks no locale. Empty: it could not be written. */
	std::string NumberWords(double number)
	{
		char buffer[352];	// (the longest there is: a '-', 309 digits, the point and three digits more)
		const std::to_chars_result written = std::to_chars(buffer, buffer + sizeof(buffer), number, std::chars_format::fixed, 3);
		if (written.ec != std::errc())
			return std::string();
		std::string words(buffer, written.ptr);
		if (words.find('.') != std::string::npos)
		{
			while (!words.empty() && words.back() == '0')
				words.pop_back();
			if (!words.empty() && words.back() == '.')
				words.pop_back();
		}
		return (words == "-0") ? std::string("0") : words;
	}

	/** Can a person see anything of a reading? (A footnote's marker inherits a control character as its reading.) */
	bool HasVisible(const WideString& reading)
	{
		for (WideString::const_iterator c = reading.begin(); c != reading.end(); ++c)
		{
			const uint32 v = static_cast<uint32>(*c);
			if (v >= 0x20 && v != 0x7F)
				return true;
		}
		return false;
	}

	/** The frame column the character at `at` is set in - kInvalidUID when it is overset (composed into no frame). Asked of a
		story in a frame alone (KIDMCPWordCount::IsInAFrame). */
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
		so (another plug-in's GetFramePageString): GetOwnerPageUID first - ITextUtils::GetPageUIDRef counts a page's bleed as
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
				name = Utf8(words);
			}
		}
		known[column] = name;
		return name;
	}

	/** WHAT A RUN IS SET IN (StoryReader::LookAt reads it, RunAttrs says it): two stretches side by side of the same look are
		one run. */
	struct RunLook
	{
		UID			fontUID;	///< its font family
		PMString	fontStyle;
		double		size;		///< points
		UID			fill;		///< its fill swatch
		int32		position;	///< IDrawingStyle::PositionMode
		int32		caps;		///< IDrawingStyle::CapitalizeMode
		bool		underline;
		bool		strike;
		bool		missing;	///< its font is not there
		bool		overridden;	///< the text carries character attributes of its own
		RunLook() : fontUID(kInvalidUID), size(0.0), fill(kInvalidUID), position(0), caps(0), underline(false), strike(false), missing(false), overridden(false) {}
		bool Same(const RunLook& other) const
		{
			return fontUID == other.fontUID && size == other.size && fill == other.fill && position == other.position && caps == other.caps
				&& underline == other.underline && strike == other.strike && missing == other.missing && overridden == other.overridden
				&& fontStyle.IsEqual(other.fontStyle, kTrue) != kFalse;
		}
	};

	/** A RUBY WITH A READING A PERSON CAN SEE: a stretch of one reading. (Drawn under a Japanese composer alone - the ruby tool says
		whether: KIDMCPRuby::DrawsRubyAndKenten. The tree holds it as the text carries it.) */
	struct Ruby
	{
		TextIndex	start;
		TextIndex	end;
		std::string	reading;
	};

	/** ONE STORY READ INTO ROWS - another plug-in's StoryReader, element for element: its text read once as code points (a
		TextIndex a character), its strands, its rubies, and where its footnotes' references, its tables' anchors and the anchors
		of the objects anchored in it stand. */
	class StoryReader
	{
	public:
		StoryReader(IDocument* doc, const UIDRef& storyRef, ITextModel* model, int reads, std::map<UID, std::string>& pages,
			std::map<UID, std::string>& styles, std::vector<KIDMCPXPathText::Row>& out)
			: fDoc(doc), fStoryRef(storyRef), fDb(storyRef.GetDataBase()), fModel(model), fStory(std::to_string(storyRef.GetUID().Get())),
			  fReads(reads), fPages(pages), fStylePaths(styles), fOut(out), fTotal(0), fInFrame(false), fNoCharStyle(kInvalidUID)
		{
		}

		void Read();

	private:
		/** What an element stands for in place of its character: a footnote's reference, a table's anchor, the anchor of an object
			anchored in the text. */
		enum SpecialKind { kFootnote, kTable, kAnchored };
		struct Special
		{
			SpecialKind	kind;
			UID			uid;	///< the table's model, the footnote's reference, or the object's anchor (kInlineBoss)
			int32		span;	///< how many characters stand for it: one - or a table's GetAnchorSpan
		};

		void Row(const char* op, const char* what, TextIndex start, TextIndex end, const std::string& value)
		{
			KIDMCPXPathText::Row row;
			row.reserve(6);
			row.push_back(fStory);
			row.push_back(op);
			row.push_back(what);
			row.push_back(std::to_string(static_cast<long long>(start)));
			row.push_back(std::to_string(static_cast<long long>(end)));
			row.push_back(value);
			fOut.push_back(row);
		}
		void Open(const char* kind, TextIndex start, TextIndex end, const std::string& value = std::string()) { Row("o", kind, start, end, value); }
		void OpenNowhere(const char* kind) { Row("n", kind, 0, 0, std::string()); }
		void Attr(const char* name, const std::string& value) { Row("a", name, 0, 0, value); }
		void Attr(const char* name, int32 value) { Attr(name, std::to_string(static_cast<long long>(value))); }
		void Close() { Row("c", "", 0, 0, std::string()); }

		/** [start, end) of the story's text, as it stands. */
		void Text(TextIndex start, TextIndex end)
		{
			if (end <= start)
				return;
			std::string words;
			words.reserve(static_cast<size_t>(end - start));
			for (TextIndex at = start; at < end; ++at)
				AppendUtf8(words, fText[static_cast<size_t>(at)]);
			Row("t", "", start, end, words);
		}

		/** [start, end) less its last character when that is a return: a thread's, a paragraph's. */
		TextIndex LessReturn(TextIndex start, TextIndex end) const
		{
			return (end > start && fText[static_cast<size_t>(end - 1)] == kTextChar_CR) ? end - 1 : end;
		}

		/** Where a paragraph, a cell or a footnote stands, for [start, end) the characters of it with its last return left out:
			those characters - or, with none, the one at start, so a row has something to stand on. */
		static void PlaceOf(TextIndex start, TextIndex end, TextIndex& outStart, TextIndex& outEnd)
		{
			outStart = start;
			outEnd = (end > start) ? end : start + 1;
		}

		std::string StylePath(UID style);
		void PageAttrs(TextIndex at, TextIndex last);
		int32 LinesOf(TextIndex start, TextIndex end);
		bool HasOverrides(TextIndex start, TextIndex end);
		bool HasOwnCharAttributes(TextIndex at, int32& outCount);
		void ReadRubies();
		const Ruby* RubyAt(TextIndex at, TextIndex& outNextStart) const;

		void Thread(TextIndex start, TextIndex end, int32 depth);
		void Paragraph(TextIndex start, TextIndex end, int32 depth);
		void Stretch(TextIndex start, TextIndex end, int32 depth);
		void Anchored(TextIndex at, UID anchor);
		TextIndex LookAt(TextIndex at, TextIndex end, RunLook& out);
		void RunAttrs(const RunLook& look);
		void Runs(TextIndex start, TextIndex end);
		void Footnote(UID reference, int32 depth);
		void Table(TextIndex at, int32 span, UID tableUID, int32 depth);
		void CellAttrs(ITableModel* table, UID tableUID, const GridAddress& cell, TextIndex at);

		IDocument* const						fDoc;
		const UIDRef							fStoryRef;
		IDataBase* const						fDb;
		ITextModel* const						fModel;
		const std::string						fStory;
		const int								fReads;
		std::map<UID, std::string>&				fPages;			///< a frame column's page, read once a column
		std::map<UID, std::string>&				fStylePaths;	///< a style's name, read once a style
		std::vector<KIDMCPXPathText::Row>&		fOut;
		TextIndex								fTotal;
		bool									fInFrame;		///< where text is set can be asked
		std::vector<uint32>						fText;
		InterfacePtr<IAttributeStrand>			fPara;
		InterfacePtr<IAttributeStrand>			fChar;
		UID										fNoCharStyle;	///< [None] - a run of it is no span
		InterfacePtr<IComposeScanner>			fScanner;
		std::map<UID, std::string>				fFontNames;		///< a font family's name, read once
		std::map<UID, std::string>				fSwatchNames;	///< a swatch's
		std::vector<Ruby>						fRubies;		///< in rising order
		std::map<TextIndex, Special>			fSpecials;
	};

	std::string StoryReader::StylePath(UID style)
	{
		const std::map<UID, std::string>::const_iterator known = fStylePaths.find(style);
		if (known != fStylePaths.end())
			return known->second;
		const std::string path = KIDMCPXPathText::StyleName(fDb, style.Get());
		fStylePaths[style] = path;
		return path;
	}

	/** @page OF THE ELEMENT OPEN, for the text at `at` - the page it is set on, none on the pasteboard; @overset="true" for text
		composed into no frame - at `at`, or at `last` (a paragraph's last character): a paragraph that starts in a frame and
		ends past the last one is overset too, and keeps the page it starts on. A story in no frame at all is overset, asked
		nothing (the parcels are no story's without frames to ask). */
	void StoryReader::PageAttrs(TextIndex at, TextIndex last)
	{
		if ((fReads & KIDMCPXPathText::kPlaces) == 0)
			return;
		const UID column = fInFrame ? ColumnAt(fModel, at) : kInvalidUID;
		bool overset = (column == kInvalidUID);
		if (!overset)
		{
			const std::string page = PageOfColumn(fDoc, column, fPages);
			if (!page.empty())
				Attr("page", page);
			overset = (last > at && ColumnAt(fModel, last) == kInvalidUID);
		}
		if (overset)
			Attr("overset", "true");
	}

	/** HOW MANY LINES A PARAGRAPH IS SET IN - [start, end) its characters, its return at `end`: the composed lines that begin in it.
		One that runs past its story's last frame counts the lines set in a frame alone, up to the first that is not (overset text
		is composed with no frame to stand in, and the wax holds those lines all the same - another plug-in's
		StoryReader::LinesOf, measured there). 0: none to count. */
	int32 StoryReader::LinesOf(TextIndex start, TextIndex end)
	{
		if (!fInFrame)
			return 0;
		const TextIndex last = (end > start) ? end - 1 : start;
		const bool lastSet = ColumnAt(fModel, last) != kInvalidUID;
		if (!lastSet && ColumnAt(fModel, start) == kInvalidUID)
			return 0;
		InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(fModel->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
		if (strand == nil)
			return 0;
		const TextIndex past = (std::max)(end, start + 1);
		int32 count = 0;
		std::vector<TextIndex> origins;		// (where each line starts - for a paragraph that runs past the last frame)
		{
			K2::scoped_ptr<IWaxIterator> lines(strand->NewWaxIterator());
			if (lines == nil)
				return 0;
			// (the first line handed back is the one `start` stands in - or, where no line was made for it (a table's anchor has
			// none), one beside it: a line that ends at or before `start` is another paragraph's)
			for (IWaxLine* line = lines->GetFirstWaxLine(start); line != nil && line->TextOrigin() < past && count < 100000; line = lines->GetNextWaxLine())
			{
				if (line->TextOrigin() + line->GetTextSpan() <= start)
					continue;
				if (!lastSet)
				{
					if (line->IsDamaged())
						break;
					origins.push_back((std::max)(line->TextOrigin(), start));
				}
				++count;
			}
		}
		// (asked once the lines are let go: asking where text stands composes it where the story is damaged)
		if (!lastSet)
		{
			count = 0;
			while (static_cast<size_t>(count) < origins.size() && ColumnAt(fModel, origins[static_cast<size_t>(count)]) != kInvalidUID)
				++count;
		}
		return count;
	}

	/** Whether InDesign marks [start, end) overridden - its styles' "+": asked run by run (ITextAttrUtils's start and end). */
	bool StoryReader::HasOverrides(TextIndex start, TextIndex end)
	{
		Utils<ITextAttrUtils> attrUtils;
		if (!attrUtils.Exists() || start < 0 || end <= start || end > fTotal)
			return false;
		for (TextIndex at = start; at < end; )
		{
			AttributeBossList total;
			int32 runStart = at, runEnd = at;
			bool16 paraOverridden = kFalse, charOverridden = kFalse;
			attrUtils->GetTotalAttributesAtIndex(fModel, at, kFalse /*includeTextState*/, kFalse /*leanleft*/, total,
				&runStart, &runEnd, nil, nil, &paraOverridden, nil, nil, &charOverridden);
			if (paraOverridden || charOverridden)
				return true;
			// (one character on at least: whether runEnd is past the run's last character or that character ITextAttrUtils.h does
			// not say - one past it is the next run either way)
			at = (runEnd > at) ? runEnd : at + 1;
		}
		return false;
	}

	/** Whether the text at `at` carries character attributes of its own (ruby's and the conditions are none - kNoOverride), and
		how far the same goes (outCount: 1 at least). */
	bool StoryReader::HasOwnCharAttributes(TextIndex at, int32& outCount)
	{
		outCount = 1;
		if (fChar == nil || at < 0)
			return false;
		int32 count = 0;
		const DataWrapper<AttributeBossList> own = fChar->GetLocalOverrides(at, &count);
		if (count > 0)
			outCount = count;
		const AttributeBossList* const list = own.get();
		if (list == nil)
			return false;
		for (int32 n = 0; n < list->CountBosses(); ++n)
			if (!IsNoOverride(list->GetClassN(n)))
				return true;
		return false;
	}

	/** THE RUBIES WITH A READING A PERSON CAN SEE, as they stand: where the ruby strand has the ruby on, each stretch of one reading (Kohaku
		Find/Change's SeenRubies). No strand: no ruby anywhere in the story. */
	void StoryReader::ReadRubies()
	{
		fRubies.clear();
		InterfacePtr<IRubyAttrStrand> strand(static_cast<IRubyAttrStrand*>(fModel->QueryStrand(kRubyAttrStrandBoss, IRubyAttrStrand::kDefaultIID)));
		if (strand == nil || fScanner == nil)
			return;
		TextIndex at = 0;
		while (at < fTotal)
		{
			int32 len = 0;
			TextIndex runBegin = at;
			const bool16 on = strand->GetRubyRun(at, &len, &runBegin);
			if (len <= 0)
				return;
			const TextIndex runEnd = at + len;
			TextIndex part = at;
			while (on != kFalse && part < runEnd && part < fTotal)
			{
				int32 partLength = 0;
				InterfacePtr<const IAttrReport> attr(fScanner->QueryAttributeAt(part, runEnd, kTARubyStringBoss, &partLength));
				if (partLength <= 0)
					partLength = runEnd - part;
				InterfacePtr<const ITextAttrWideString> reading(attr, UseDefaultIID());
				if (reading != nil && HasVisible(reading->Get()))
				{
					Ruby ruby;
					ruby.start = part;
					ruby.end = (part + partLength < fTotal) ? part + partLength : fTotal;
					ruby.reading = Utf8(PMString(reading->Get()));
					fRubies.push_back(ruby);
				}
				part += partLength;
			}
			at = runEnd;
		}
	}

	/** The ruby `at` stands in, or nil - and then outNextStart = where the next one starts (kMaxInt32 for none). */
	const Ruby* StoryReader::RubyAt(TextIndex at, TextIndex& outNextStart) const
	{
		outNextStart = kMaxInt32;
		size_t low = 0;
		size_t high = fRubies.size();
		while (low < high)
		{
			const size_t mid = low + (high - low) / 2;
			if (fRubies[mid].start <= at)
				low = mid + 1;
			else
				high = mid;
		}
		if (low > 0 && fRubies[low - 1].end > at)
			return &fRubies[low - 1];
		if (low < fRubies.size())
			outNextStart = fRubies[low].start;
		return nil;
	}

	void StoryReader::Read()
	{
		fTotal = fModel->TotalLength();
		if (fDb == nil || fTotal <= 0)
			return;
		{
			WideString all;
			TextIterator it(fModel, 0);
			it.AppendToStringAndIncrement(&all, fTotal);
			fText.reserve(static_cast<size_t>(fTotal));
			for (WideString::const_iterator c = all.begin(); c != all.end(); ++c)
				fText.push_back(static_cast<uint32>(*c));
		}
		if (fText.size() != static_cast<size_t>(fTotal))
			return;		// (a reading of another length has not told each position's character)
		const TextIndex primary = fModel->GetPrimaryStoryThreadSpan();
		if (primary <= 0 || primary > fTotal)
			return;

		fPara.reset(static_cast<IAttributeStrand*>(fModel->QueryStrand(kParaAttrStrandBoss, IID_IATTRIBUTESTRAND)));
		fChar.reset(static_cast<IAttributeStrand*>(fModel->QueryStrand(kCharAttrStrandBoss, IID_IATTRIBUTESTRAND)));
		InterfacePtr<IStyleGroupManager> charStyles(fDoc->GetDocWorkSpace(), IID_ICHARSTYLEGROUPMANAGER);
		if (charStyles != nil)
			fNoCharStyle = charStyles->GetRootStyleUID();
		fScanner.reset(InterfacePtr<IComposeScanner>(fModel, UseDefaultIID()).forget());
		fInFrame = ((fReads & KIDMCPXPathText::kPlaces) != 0) && KIDMCPWordCount::IsInAFrame(fModel);
		ReadRubies();

		// WHERE THE FOOTNOTES' REFERENCES AND THE ANCHORED OBJECTS' ANCHORS STAND (the text's owned items of those classes - an
		// inline's and an anchored object's anchor are both a kInlineBoss) and the tables' anchors (each of the story's tables,
		// by its dictionary hierarchy - NextUID flattens it, so a table in a cell comes in the same walk).
		InterfacePtr<IItemStrand> items(static_cast<IItemStrand*>(fModel->QueryStrand(kOwnedItemStrandBoss, IItemStrand::kDefaultIID)));
		if (items != nil)
		{
			OwnedItemDataList owned;
			items->CollectOwnedItems(0, fTotal, &owned);
			for (size_t k = 0; k < owned.size(); ++k)
			{
				if (owned[k].fClassID != kFootnoteReferenceBoss && owned[k].fClassID != kInlineBoss)
					continue;
				const Special one = { (owned[k].fClassID == kInlineBoss) ? kAnchored : kFootnote, owned[k].fUID, 1 };
				fSpecials[owned[k].fAt] = one;
			}
		}
		InterfacePtr<ITextStoryThreadDictHier> hierarchy(fStoryRef, UseDefaultIID());
		for (UID next = (hierarchy != nil) ? fStoryRef.GetUID() : kInvalidUID; next != kInvalidUID; next = hierarchy->NextUID(next))
		{
			InterfacePtr<ITableTextContainer> container(fDb, next, UseDefaultIID());
			InterfacePtr<ITableModel> table(container, UseDefaultIID());
			if (container == nil || table == nil)
				continue;
			const Special one = { kTable, next, (std::max)(static_cast<int32>(1), container->GetAnchorSpan()) };
			fSpecials[container->GetAnchorTextIndex()] = one;
		}
		Thread(0, primary, 0);
	}

	/** ONE THREAD'S TEXT [start, end) - the story's own, a footnote's, a cell's - as its paragraphs: each runs to its return, the
		last to the thread's end. */
	void StoryReader::Thread(TextIndex start, TextIndex end, int32 depth)
	{
		if (depth > kDeepest || start < 0 || end > fTotal)
			return;
		TextIndex at = start;
		while (at < end)
		{
			TextIndex until = at;
			while (until < end && fText[static_cast<size_t>(until)] != kTextChar_CR)
				++until;
			Paragraph(at, until, depth);
			at = until + 1;
		}
	}

	/** A PARAGRAPH: [start, end) its characters, its return (at `end`) not among them. Its rubies are elements round their base
		text - one cut at the paragraph's end is the part in it. */
	void StoryReader::Paragraph(TextIndex start, TextIndex end, int32 depth)
	{
		TextIndex placeStart = 0;
		TextIndex placeEnd = 0;
		PlaceOf(start, end, placeStart, placeEnd);
		// THE ELEMENT IS ITS CHARACTERS, [start, end) - an empty paragraph none: its DOM path is the insertion point where it
		// stands, so text a script puts there goes into it (the door's Text before its return, as for every other paragraph). The
		// place, its return when it has no character, is only what the attributes below are read at.
		Open("paragraph", start, end);
		int32 count = 0;
		const UID style = (fPara != nil) ? fPara->GetStyleUID(start, &count) : kInvalidUID;
		if (style != kInvalidUID)
		{
			const std::string path = StylePath(style);
			if (!path.empty())
				Attr("style", path);
		}
		// WHAT COSTS TO READ, for an expression that can ask it: the page it starts on (or that it is overset), how many lines it
		// is set in, and whether InDesign marks it overridden.
		PageAttrs(placeStart, (end > start) ? end - 1 : placeStart);
		if ((fReads & KIDMCPXPathText::kPlaces) != 0)
		{
			const int32 lines = LinesOf(start, end);
			if (lines > 0)
				Attr("lines", lines);
		}
		if ((fReads & KIDMCPXPathText::kOverridden) != 0 && HasOverrides(placeStart, placeEnd))
			Attr("overridden", "true");
		TextIndex at = start;
		while (at < end)
		{
			TextIndex nextRuby = kMaxInt32;
			const Ruby* const ruby = RubyAt(at, nextRuby);
			const TextIndex until = (std::min)(end, (ruby != nil) ? ruby->end : nextRuby);
			if (ruby != nil)
			{
				Open("ruby", at, until);
				Attr("reading", ruby->reading);
			}
			Stretch(at, until, depth);
			if (ruby != nil)
				Close();
			at = until;
		}
		Close();
	}

	/** [start, end) OF A PARAGRAPH: its text, a run of a character style a span round it; a footnote's reference, a table's
		anchor and an anchored object's are the element they stand for (a span is cut there: the element stands between two
		spans). */
	void StoryReader::Stretch(TextIndex start, TextIndex end, int32 depth)
	{
		TextIndex at = start;
		while (at < end)
		{
			const std::map<TextIndex, Special>::const_iterator special = fSpecials.lower_bound(at);
			if (special != fSpecials.end() && special->first == at)
			{
				if (special->second.kind == kTable)
					Table(at, special->second.span, special->second.uid, depth);
				else if (special->second.kind == kFootnote)
					Footnote(special->second.uid, depth);
				else
					Anchored(at, special->second.uid);
				// (every character that stands for it is the element's, none of them text: a table of several rows is anchored by
				// several)
				at = (std::min)(end, at + special->second.span);
				continue;
			}
			TextIndex until = end;
			if (special != fSpecials.end() && special->first < until)
				until = special->first;
			int32 count = 0;
			const UID style = (fChar != nil) ? fChar->GetStyleUID(at, &count) : kInvalidUID;
			if (count > 0 && at + count < until)
				until = at + count;
			const std::string path = (style != kInvalidUID && style != fNoCharStyle) ? StylePath(style) : std::string();
			const bool span = !path.empty();
			if (span)
			{
				Open("span", at, until);
				Attr("style", path);
			}
			if ((fReads & KIDMCPXPathText::kRuns) != 0)
				Runs(at, until);
			else
				Text(at, until);
			if (span)
				Close();
			at = until;
		}
	}

	/** AN OBJECT ANCHORED IN THE TEXT AT `at`: what hangs from the anchor the text owns (kInlineBoss - an inline's and an anchored
		object's alike) by its id, and how it is anchored (Object > Anchored Object > Options' Position: inline, custom, above) -
		a row the tree makes its element of; the index's tables say the rest of it (another plug-in's SpreadReader::Anchored). */
	void StoryReader::Anchored(TextIndex at, UID anchor)
	{
		InterfacePtr<IHierarchy> wrapper(fDb, anchor, UseDefaultIID());
		if (wrapper == nil || wrapper->GetChildCount() < 1)
			return;
		InterfacePtr<IAnchoredObjectData> data(wrapper, UseDefaultIID());
		const char* how = "inline";
		if (data != nil && data->GetPosition() == IAnchoredObjectData::kAboveLine)
			how = "above";
		else if (data != nil && data->GetPosition() == IAnchoredObjectData::kAnchoredObject)
			how = "custom";
		const std::string item = std::to_string(static_cast<unsigned long long>(wrapper->GetChildUID(0).Get()));
		Row("i", item.c_str(), at, at + 1, how);
	}

	/** WHAT THE TEXT AT `at` IS SET IN, and where that stretch ends (`end` at most, one character on at least): the composer's
		own reading - the paragraph style's, the character style's and the text's own attributes together (IComposeScanner:
		the style is not AddRef'd). The text's own character attributes cut a stretch as a change of look does: they are its
		@overridden. */
	TextIndex StoryReader::LookAt(TextIndex at, TextIndex end, RunLook& out)
	{
		TextIndex until = end;
		int32 left = 0;
		IDrawingStyle* const style = (fScanner != nil) ? fScanner->GetCompleteStyleAt(at, &left) : nil;
		if (at + (std::max)(static_cast<int32>(1), left) < until)
			until = at + (std::max)(static_cast<int32>(1), left);
		if (style != nil)
		{
			out.fontUID = style->GetFontUID();
			out.fontStyle = style->GetFontStyleName();
			out.fontStyle.SetTranslatable(kFalse);
			out.size = ::ToDouble(style->GetPointSize());
			out.fill = style->GetColorUID(kFalse);
			out.position = static_cast<int32>(style->GetPositionMode());
			out.caps = static_cast<int32>(style->GetCapitalsMode());
			out.underline = style->GetUnderlineMode() != IDrawingStyle::kUnderlineNone;
			out.strike = style->GetStrikethruFlag() != kFalse;
			out.missing = style->IsFontMissing() != kFalse;
		}
		int32 own = 1;
		out.overridden = HasOwnCharAttributes(at, own);
		if (at + own < until)
			until = at + own;
		return (until > at) ? until : at + 1;
	}

	/** A RUN'S ATTRIBUTES: the font family by the name its own writing gives it (the roman one when it has none), the font's
		style, the size in points, the fill swatch's name as the document keeps it; what is not so is not written (@underline,
		@strike, @missing, @overridden: "true" or absent; @position and @case: absent for normal). */
	void StoryReader::RunAttrs(const RunLook& look)
	{
		static const char* const kPositions[] = { "", "superscript", "subscript", "superior", "inferior", "numerator", "denominator" };
		static const char* const kCaps[] = { "", "smallcaps", "allcaps", "allsmallcaps", "lowercase" };
		// (a word for each mode, at the mode's own number - IDrawingStyle's PositionMode and CapitalizeMode; none for normal)
		static_assert(IDrawingStyle::kPosNormal == 0 && IDrawingStyle::kPosSuperscript == 1
			&& IDrawingStyle::kPosSubscript == 2 && IDrawingStyle::kPosSuperior == 3 && IDrawingStyle::kPosInferior == 4
			&& IDrawingStyle::kPosNumerator == 5 && IDrawingStyle::kPosDenominator == 6
			&& sizeof(kPositions) / sizeof(kPositions[0]) == 7,
			"kPositions is read by IDrawingStyle::PositionMode's numbers");
		static_assert(IDrawingStyle::kCapNormal == 0 && IDrawingStyle::kCapSmallLowercase == 1
			&& IDrawingStyle::kCapAll == 2 && IDrawingStyle::kCapSmallEverything == 3 && IDrawingStyle::kCapLowercase == 4
			&& sizeof(kCaps) / sizeof(kCaps[0]) == 5, "kCaps is read by IDrawingStyle::CapitalizeMode's numbers");
		if (look.fontUID != kInvalidUID)
		{
			std::map<UID, std::string>::const_iterator known = fFontNames.find(look.fontUID);
			if (known == fFontNames.end())
			{
				PMString name;
				InterfacePtr<IFontFamily> family(fDb, look.fontUID, UseDefaultIID());
				if (family != nil)
				{
					name = family->GetFamilyNameNative();
					if (name.IsEmpty())
						name = family->GetFamilyName();
				}
				known = fFontNames.insert(std::make_pair(look.fontUID, Utf8(name))).first;
			}
			if (!known->second.empty())
				Attr("font", known->second);
		}
		if (!look.fontStyle.IsEmpty())
			Attr("fontstyle", Utf8(look.fontStyle));
		if (look.size > 0.0)
		{
			const std::string size = NumberWords(look.size);
			if (!size.empty())
				Attr("size", size);
		}
		if (look.fill != kInvalidUID)
		{
			std::map<UID, std::string>::const_iterator known = fSwatchNames.find(look.fill);
			if (known == fSwatchNames.end())
			{
				PMString name;
				Utils<ISwatchUtils> swatches;
				if (swatches.Exists())
					name = swatches->GetSwatchName(fDb, look.fill);
				known = fSwatchNames.insert(std::make_pair(look.fill, Utf8(name))).first;
			}
			if (!known->second.empty())
				Attr("fill", known->second);
		}
		if (look.underline)
			Attr("underline", "true");
		if (look.strike)
			Attr("strike", "true");
		if (look.position > 0 && look.position < static_cast<int32>(sizeof(kPositions) / sizeof(kPositions[0])))
			Attr("position", kPositions[look.position]);
		if (look.caps > 0 && look.caps < static_cast<int32>(sizeof(kCaps) / sizeof(kCaps[0])))
			Attr("case", kCaps[look.caps]);
		if (look.missing)
			Attr("missing", "true");
		if (look.overridden)
			Attr("overridden", "true");
	}

	/** [start, end) AS RUNS - text with no special character in it and of one character style: each stretch set alike a run
		element round its text. Stretches side by side that read the same are one run: the scanner's lengths are "not guaranteed
		to be precise ... due to the lazy combining that can occur" (IComposeScanner.h). */
	void StoryReader::Runs(TextIndex start, TextIndex end)
	{
		if (end <= start)
			return;
		RunLook look;
		TextIndex runStart = start;
		TextIndex at = LookAt(start, end, look);
		for (;;)
		{
			const bool more = (at < end);
			RunLook next;
			const TextIndex nextEnd = more ? LookAt(at, end, next) : at;
			if (more && look.Same(next))
			{
				at = nextEnd;
				continue;
			}
			Open("run", runStart, at);
			RunAttrs(look);
			Text(runStart, at);
			Close();
			if (!more)
				return;
			runStart = at;
			look = next;
			at = nextEnd;
		}
	}

	/** A FOOTNOTE, where its reference stands: its text is the thread block of its reference's dictionary (ITextStoryThreadDict.h:
		"stored contiguously within the ITextModel"). One that cannot be read stands for nothing. */
	void StoryReader::Footnote(UID reference, int32 depth)
	{
		InterfacePtr<ITextStoryThreadDict> dict(fDb, reference, UseDefaultIID());
		if (dict == nil)
			return;
		const Text::StoryRange block = dict->GetThreadBlockTextRange();
		const TextIndex start = block.Start(nil);
		const TextIndex end = block.End();
		if (start < 0 || end <= start || end > fTotal || depth >= kDeepest)
			return;
		TextIndex placeStart = 0;
		TextIndex placeEnd = 0;
		PlaceOf(start, LessReturn(start, end), placeStart, placeEnd);
		Open("footnote", placeStart, placeEnd);
		Thread(start, end, depth + 1);
		Close();
	}

	/** A CELL'S TEXT: its thread in the table's dictionary. False: it has none (a graphic cell's). */
	bool CellStretch(ITableModel* table, const GridAddress& anchor, TextIndex& outStart, TextIndex& outEnd)
	{
		InterfacePtr<ITextStoryThreadDict> threads(table, UseDefaultIID());
		InterfacePtr<ITextStoryThread> thread((threads != nil) ? threads->QueryThread(table->GetGridID(anchor)) : nil);
		if (thread == nil)
			return false;
		int32 span = 0;
		outStart = thread->GetTextStart(&span);
		outEnd = outStart + ((span > 0) ? span : 1);
		return true;
	}

	/** ONE ROW'S STRETCH OF TEXT: GetTextChunk over the row's every column - should it hand more than one stretch, the row's text
		from the first of them to the last. False: the row holds no cell of its own (every column covered from above). */
	bool RowStretch(ITableModel* table, int32 row, TextIndex& outStart, TextIndex& outEnd)
	{
		InterfacePtr<ITableTextContent> content(table, UseDefaultIID());
		if (content == nil)
			return false;
		GridArea area(RowRange(row, 1), table->GetTotalCols());
		bool any = false;
		for (int32 guard = 0; guard < 64; ++guard)		// (the area is the cookie GetTextChunk moves on: zero = no stretch left)
		{
			TextIndex at = 0;
			const int32 n = content->GetTextChunk(area, at);
			if (n <= 0)
				break;
			if (!any || at < outStart)
				outStart = at;
			if (!any || at + n > outEnd)
				outEnd = at + n;
			any = true;
		}
		return any;
	}

	/** A CELL'S @style - its cell style, when its area has that one alone - and its @page: asked only for an expression that can
		read them. */
	void StoryReader::CellAttrs(ITableModel* table, UID tableUID, const GridAddress& cell, TextIndex at)
	{
		if ((fReads & KIDMCPXPathText::kCellStyle) != 0)
		{
			Utils<Facade::ICellStylesFacade> facade;
			UIDList used(fDb);
			if (facade.Exists() && facade->GetSelectedCellStyles(UIDRef(fDb, tableUID), table->GetCellArea(cell), used) == kSuccess
				&& used.Length() == 1 && used[0] != kInvalidUID)
			{
				const std::string path = StylePath(used[0]);
				if (!path.empty())
					Attr("style", path);
			}
		}
		PageAttrs(at, at);
	}

	/** A TABLE, where its anchor stands: its columns, each an empty element standing on the text of its first cell; its rows, each
		standing on its own cells' text, and in each the cells whose top-left is in it, left to right - a cell's text a thread of
		its own. A row or a column no cell starts in stands nowhere. The table's value: its id. */
	void StoryReader::Table(TextIndex at, int32 span, UID tableUID, int32 depth)
	{
		InterfacePtr<ITableModel> table(fDb, tableUID, UseDefaultIID());
		if (table == nil || depth >= kDeepest)
			return;
		const int32 rows = table->GetTotalRows().count;
		const int32 columns = table->GetTotalCols().count;
		const RowRange header(table->GetHeaderRows());
		const RowRange footer(table->GetFooterRows());
		Open("table", at, at + span, std::to_string(static_cast<unsigned long long>(tableUID.Get())));
		UID style = kInvalidUID;
		Utils<Facade::ITableStylesFacade> tableStyles;
		if (tableStyles.Exists() && tableStyles->GetTableStyle(UIDRef(fDb, tableUID), style) == kSuccess && style != kInvalidUID)
		{
			const std::string path = StylePath(style);
			if (!path.empty())
				Attr("style", path);
		}
		Attr("rows", rows);
		Attr("columns", columns);
		PageAttrs(at, at);

		std::vector<std::vector<GridAddress> > byRow(static_cast<size_t>((rows > 0) ? rows : 0));
		const ITableModel::const_iterator cellsEnd(table->end());
		for (ITableModel::const_iterator cell(table->begin()); cell != cellsEnd; ++cell)
		{
			const GridAddress anchor = *cell;
			if (anchor.row >= 0 && anchor.row < rows && table->IsAnchor(anchor))
				byRow[static_cast<size_t>(anchor.row)].push_back(anchor);
		}
		for (int32 c = 0; c < columns; ++c)
		{
			// (its first cell with a top-left of its own, top to bottom)
			TextIndex start = kInvalidTextIndex;
			TextIndex end = kInvalidTextIndex;
			bool placed = false;
			for (int32 r = 0; r < rows && !placed; ++r)
			{
				const GridAddress anchor(r, c);
				placed = table->IsAnchor(anchor) && CellStretch(table, anchor, start, end) && start >= 0 && end > start && end <= fTotal;
			}
			if (placed)
				Open("column", start, end);
			else
				OpenNowhere("column");
			Attr("n", c + 1);
			Close();
		}
		for (int32 r = 0; r < rows; ++r)
		{
			std::vector<GridAddress>& cells = byRow[static_cast<size_t>(r)];
			std::sort(cells.begin(), cells.end(), [](const GridAddress& a, const GridAddress& b) { return a.col < b.col; });
			const bool inHeader = (header.count > 0 && r >= header.start && r < header.start + header.count);
			const bool inFooter = (footer.count > 0 && r >= footer.start && r < footer.start + footer.count);
			TextIndex rowStart = kInvalidTextIndex;
			TextIndex rowEnd = kInvalidTextIndex;
			if (RowStretch(table, r, rowStart, rowEnd) && rowStart >= 0 && rowEnd > rowStart && rowEnd <= fTotal)
				Open("row", rowStart, rowEnd);
			else
				OpenNowhere("row");
			Attr("n", r + 1);
			Attr("type", inHeader ? "header" : inFooter ? "footer" : "body");
			for (size_t c = 0; c < cells.size(); ++c)
			{
				TextIndex start = kInvalidTextIndex;
				TextIndex end = kInvalidTextIndex;
				if (!CellStretch(table, cells[c], start, end) || start < 0 || end <= start || end > fTotal)
					continue;
				const GridSpan cellSpan(table->GetCellSpan(cells[c]));
				TextIndex placeStart = 0;
				TextIndex placeEnd = 0;
				PlaceOf(start, LessReturn(start, end), placeStart, placeEnd);
				Open("cell", placeStart, placeEnd);
				Attr("row", cells[c].row + 1);
				Attr("column", cells[c].col + 1);
				Attr("rowspan", cellSpan.height);
				Attr("colspan", cellSpan.width);
				CellAttrs(table, tableUID, cells[c], placeStart);
				Thread(start, end, depth + 1);
				Close();
			}
			Close();
		}
		Close();
	}
}


void KIDMCPXPathText::Read(IDocument* doc, const std::vector<std::string>& stories, int reads, std::vector<Row>& out)
{
	out.clear();
	IDataBase* const db = ::GetDataBase(doc);
	if (db == nil)
		return;
	std::map<UID, std::string> pages;
	std::map<UID, std::string> styles;
	for (size_t s = 0; s < stories.size(); ++s)
	{
		const long long id = std::atoll(stories[s].c_str());
		if (id <= 0 || id > 0x7FFFFFFF)
			continue;
		const UID story(static_cast<uint32>(id));
		if (!db->IsValidUID(story))
			continue;
		InterfacePtr<ITextModel> model(db, story, UseDefaultIID());
		if (model == nil)
			continue;
		StoryReader reader(doc, UIDRef(db, story), model, reads, pages, styles, out);
		reader.Read();
	}
}

std::string KIDMCPXPathText::StyleName(IDataBase* db, uint32_t id)
{
	if (db == nil || id == 0 || id > 0x7FFFFFFF)
		return std::string();
	const UID uid(id);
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
	const std::string path = Utf8(PMString(words));
	// (InDesign's own styles: their untranslated names are keys its English string tables turn into these words - measured in
	// another plug-in, 2026-12-11)
	static const char* const kOwnStyles[][2] =
	{
		{ "NormalParagraphStyle",		"[Basic Paragraph]" },
		{ "[No paragraph style]",		"[No Paragraph Style]" },
		{ "[No character style]",		"[None]" },
		{ "[No table style]",			"[No Table Style]" },
		{ "[Normal Graphics Frame]",	"[Basic Graphics Frame]" },
		{ "[Normal Text Frame]",		"[Basic Text Frame]" },
		{ "[Normal Grid]",				"[Basic Grid]" },
	};
	for (size_t k = 0; k < sizeof(kOwnStyles) / sizeof(kOwnStyles[0]); ++k)
		if (path == kOwnStyles[k][0])
			return kOwnStyles[k][1];
	return path;
}

// End, KIDMCPXPathText.cpp.
