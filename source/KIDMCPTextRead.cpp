//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP)
//
//  See KIDMCPTextRead.h for why the text is read from the model rather than from the snippet.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IAttrReport.h"			// what QueryAttributeAt hands back, and what describes an attribute
#include "IAttributeStrand.h"	// GetStyleUID - which paragraph style a run carries
#include "IComposeScanner.h"		// the way to an attribute's value at a position
#include "IDocument.h"			// GetDocWorkSpace - where the character style set lives (NoCharacterStyle)
#include "IStyleGroupManager.h"	// GetRootStyleUID - the "[None]" character style
#include "IItemStrand.h"		// what a text position OWNS - the way to a table from its anchor
#include "IObjectModel.h"		// GetIDName - tier two, when an attribute says nothing about itself
#include "IRubyStrand.h"		// IRubyAttrStrand - the file is IRubyStrand.h, the class is not
#include "IStyleInfo.h"			// and its name
#include "ITADataPosition.h"		// ITextAttrDataPosition - what a page number marker shows (2026-10-13)
#include "ITableFrame.h"		// GetModelRef - the anchor's frame knows its model
#include "ITableModel.h"		// GetTotalCols / IsAnchor / GetCellSpan
#include "ITextAttrBoolean.h"	// kTAMojiRubyBoss - mono against group
#include "ITextAttrWideString.h"	// kTARubyStringBoss - the reading itself
#include "ITextModel.h"

// General includes:
#include "AttributeBossList.h"	// the overrides on one run, and the way through them
#include "CJKID.h"				// kRubyAttrStrandBoss and the two ruby attributes
#include "TableTypes.h"			// GridAddress, GridSpan, RowRange, ColRange
#include "TablesID.h"			// kTableFrameBoss
#include "TextChar.h"			// kTextChar_CR - the paragraph boundary
#include "TextID.h"				// IID_ICHARSTYLEGROUPMANAGER
#include "TextIterator.h"
#include "UIDRef.h"
#include "WideString.h"
#include "ConditionalTextID.h"		// kHiddenTextBoss - OwnedName
#include "HyperlinkID.h"			// kHyperlinkTextDestinationMarkerBoss - OwnedName
#include "IndexingID.h"				// kIndexPageEntryBoss - OwnedName
#include "InCopySharedID.h"			// kNoteDataBoss - OwnedName

// Project includes:
#include "KIDMCPTextRead.h"

namespace
{


/* DescribeOverrides
   What one run's overrides say about themselves, as UTF-8.

   THE ATTRIBUTES DESCRIBE THEMSELVES, which is the whole reason this is worth reading in C++
   at all: IAttrReport::AppendDescription is the API behind the "Settings" list in Style Options
   and the tooltip on the "+" beside an overridden style name, so what comes back is the wording
   InDesign already shows the user - localized - instead of an IDML attribute name. It also means
   this file does not have to know what attributes exist: a new one describes itself too.

   THREE TIERS, WRITTEN OUT BECAUSE "NOTHING AT ALL" IS NOT AN ACCEPTABLE ANSWER: some
    attributes append nothing, so fall back to the object model's name for the boss, and then to
    its ClassID in hex. Copied in shape from the official recipe (SnpInspectTextStyles::
    reportAttribute), which exists precisely because the first tier is allowed to stay silent.

   THE LIST IS PASSED BACK IN as the third argument: some attributes cannot format themselves
    without seeing their neighbours (IAttrReport.h says so).
*/
/** Which ruby attributes DescribeOverrides leaves out (2026-10-13). */
enum RubyFilter
{
	kKeepRuby,			///< a style's settings: everything it holds
	kWithoutRubyCore,	///< a run of text: not the reading, the flag nor mono/group - the ruby pass compares those
	kWithoutAnyRuby		///< a run of control markers alone (a footnote's reference): InDesign's own ruby, none of it the user's
};

/** Any ruby attribute (CJKID.h: kTARubyOTProBoss .. kTARubyOutlineBoss, and the three auto tate-chu-yoko ones). */
bool IsRubyAttribute(const ClassID& cls)
{
	const uint32 v = cls.Get();
	return (v >= static_cast<uint32>(kTARubyOTProBoss) && v <= static_cast<uint32>(kTARubyOutlineBoss))
		|| v == static_cast<uint32>(kTARubyAutoTCYNumDigitsBoss) || v == static_cast<uint32>(kTARubyAutoTCYIncludeRomanBoss)
		|| v == static_cast<uint32>(kTARubyAutoTCYAutoScaleBoss);
}

std::string DescribeOverrides(IDataBase* db, const AttributeBossList* list, RubyFilter ruby = kWithoutRubyCore)
{
	std::string out;
	if (list == nil)
		return out;

	const int32 count = list->CountBosses();
	for (int32 n = 0; n < count; ++n)
	{
		PMString piece;
		const ClassID cls = list->GetClassN(n);
		// RUBY'S READING, ITS FLAG AND MONO/GROUP ARE THE RUBY PASS'S (2026-10-13): applying group ruby read 'ruby added
		//  on "<two kanji>" (group) {+<reading>+}' and then 'attr added on "<two kanji>" {+...; attr 0x422d; attr 0x422e; Ruby Type : Group Ruby+}'.
		//  Ruby's other settings (its size, alignment, colour) stay - nothing else says them.
		if (ruby != kKeepRuby && (cls == kTARubyAttrBoss || cls == kTARubyStringBoss || cls == kTAMojiRubyBoss))
			continue;
		if (ruby == kWithoutAnyRuby && IsRubyAttribute(cls))
			continue;

		InterfacePtr<const IAttrReport> report(
			(const IAttrReport*)list->QueryBossN(n, IID_IATTRREPORT));
		if (report != nil)
			report->AppendDescription(&piece, db, list);

		// WHAT A MARKER SHOWS (2026-10-13, the wide sweep): kTextAttrPageNumberTypeBoss describes nothing of itself, and a
		//  text variable put into a story read 'attr added on "?" {+attr 0x1b09+}'. Its value is which of the four things
		//  the character stands for (IDrawingStyle::PositionIndicator, ITADataPosition.h).
		if (piece.CharCount() == 0 && cls == kTextAttrPageNumberTypeBoss)
		{
			InterfacePtr<const ITextAttrDataPosition> position(
				(const ITextAttrDataPosition*)list->QueryBossN(n, IID_ITEXTATTRDATAPOSITION));
			if (position != nil)
			{
				const IDrawingStyle::PositionIndicator v = position->Get();
				piece.Append(v == IDrawingStyle::kDataPosition_ThisPage       ? "marker kind : current page number"
							 : v == IDrawingStyle::kDataPosition_PreviousPage ? "marker kind : previous page number"
							 : v == IDrawingStyle::kDataPosition_NextPage     ? "marker kind : next page number"
							 : v == IDrawingStyle::kDataPosition_TextVariable ? "marker kind : text variable"
																			   : "marker kind : (unknown)");
			}
		}

		if (piece.CharCount() == 0)
		{
			// Tier two: what the object model calls this boss.
			InterfacePtr<IObjectModel> om(GetExecutionContextSession(), IID_IOBJECTMODEL);
			const char* const name = (om != nil) ? om->GetIDName(kClassIDSpace, cls.Get()) : nil;
			if (name != nil)
				piece.Append(name);
			else
			{
				// Tier three: the number itself. Ugly, and it is still an answer.
				char buf[24];
				::sprintf(buf, "attr 0x%x", (unsigned int)cls.Get());
				piece.Append(buf);
			}
		}

		// NOT TRANSLATED AGAIN. The attribute already handed back the user's language; looking
		//  the result up in the string tables is how a short word comes back as something else.
		piece.SetTranslatable(kFalse);

		// THE LEADING "+" IS DROPPED, AND ONLY THAT. Attributes describe themselves the way the
		// override tooltip shows them - " + Size : 24 Q" - where the plus means "this is an
		// override". Everything in this list IS an override, so the marker repeats on every
		// attribute of every entry and says nothing that the words "attr on" have not already
		// said. Measured: three overrides on one run came out as
		//   " + Size : 18 Q;  + Tracking : 50;  + Underline".
		// NOTHING ELSE IS TOUCHED. The rest is InDesign's own wording, in the user's language and
		//  IN THE DOCUMENT'S UNITS (Q here, where the scripting DOM only ever says "24") - and
		//  rewriting any of that would put this tool's words in place of the application's.
		std::string text = piece.GetUTF8String();
		size_t from = 0;
		while (from < text.size() && text[from] == ' ')
			++from;
		if (from < text.size() && text[from] == '+')
		{
			++from;
			while (from < text.size() && text[from] == ' ')
				++from;
		}

		if (!out.empty())
			out += "; ";
		out += text.substr(from);
	}

	return out;
}


}	// anonymous namespace


/* WholeCodePoints (KIDMCPRevert's CodePointsOf until 2026-10-12, moved here so that the text form's gate reads the
   same count the range is mapped in)
*/
void KIDMCPTextRead::WholeCodePoints(ITextModel* model, std::vector<int32>& into)
{
	into.clear();
	if (model == nil)
		return;
	const int32 n = model->TotalLength();
	into.reserve(n);
	TextIterator it(model, 0);
	for (int32 i = 0; i < n; ++i, ++it)
		into.push_back(static_cast<int32>((*it).GetValue()));
}




/* DescribeAttributes
*/
std::string KIDMCPTextRead::DescribeAttributes(IDataBase* db, const AttributeBossList* list)
{
	return DescribeOverrides(db, list, kKeepRuby);		// a style's settings: all of them
}


/* InvisibleName
   THE "?" OF A DIFF, NAMED (2026-10-13, the wide sweep): a footnote and a text variable put into a story each read
   "{+?+}", and which one it was had to be remembered by the reader. The names are TextChar.h's, in the words of the
   Type menu where it has them; 0x18 is three things at once (kTextChar_PageNumber and kTextChar_AutoText share it), and
   saying all three is the honest answer - the marker's own attribute ("marker kind", DescribeOverrides) says which.
   kTextChar_TableContinued answers nil: ReadParas skips it, as the DOM does, and a table holds one for every row but
    the last - counted, a row added would read as a character added.
*/
const char* KIDMCPTextRead::InvisibleName(int32 cp)
{
	switch (cp)
	{
		case kTextChar_TableContinued:				return nil;
		case kTextChar_BreakRunInStyle:				return "end nested style here";
		case kTextChar_FootnoteMarker:				return "footnote reference";
		case kTextChar_EndnoteMarker:				return "endnote reference";
		case kTextChar_IndentToHere:				return "indent to here";
		case kTextChar_RightAlignedTab:				return "right indent tab";
		case kTextChar_LF:							return "forced line break";
		case kTextChar_Table:						return "table";
		case kTextChar_PageNumber:					return "page number, auto text or text variable";
		case kTextChar_SectionName:					return "section marker";
		case kTextChar_NonRomanSpecialGlyph:		return "special glyph";
		case kTextChar_ObjectReplacementCharacter:	return "anchored object";
		case kTextChar_ZeroSpaceNoBreak:			return "zero-width anchor (U+FEFF)";
		default:									break;
	}
	return (cp < 0x20 && cp != kTextChar_Tab && cp != kTextChar_CR) ? "control character" : nil;
}

const char* KIDMCPTextRead::OwnedName(IItemStrand* items, int32 at, int32 cp)
{
	const char* const generic = InvisibleName(cp);
	if (generic == nil || items == nil)
		return generic;
	if (cp != kTextChar_FootnoteMarker && cp != kTextChar_ZeroSpaceNoBreak && cp != kTextChar_ObjectReplacementCharacter
		&& cp != kTextChar_PageNumber)
		return generic;
	const int32 count = items->CountOwnedItems(static_cast<TextIndex>(at));
	for (int32 n = 0; n < count; ++n)
	{
		ClassID cls = kInvalidClass;
		(void)items->GetNthOwnedUID(static_cast<TextIndex>(at), n, &cls);
		if (cls == kEndnoteAnchorBoss)						return "endnote reference";
		if (cls == kFootnoteReferenceBoss)					return "footnote reference";
		if (cls == kHiddenTextBoss)							return "hidden text (a hidden condition's place)";
		if (cls == kIndexPageEntryBoss)						return "index marker";
		if (cls == kHyperlinkTextDestinationMarkerBoss)		return "hyperlink destination";
		if (cls == kInlineBoss)								return "anchored object";
		if (cls == kCalculatedTextVariableBoss)				return "text variable";
		if (cls == kNoteDataBoss)							return "note";
	}
	return generic;
}

// End, KIDMCPTextRead.cpp.
