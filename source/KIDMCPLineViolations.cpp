//========================================================================================
//
//  KIDMCPLineViolations.cpp - what the composer said of a line: see KIDMCPLineViolations.h. The wax walk is KIDMCPMissingGlyphs':
//  the strand of kFrameListBoss, a damaged frame list recomposed first, GetFirstWaxLine. The kinsoku reading
//  (2026-12-10) is the one measured with a probe.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IComposeScanner.h"			// QueryDataAt - the paragraph's settings at a line's first character
#include "ICompositionStyle.h"			// the indents and the alignment - the measure
#include "IDrawingStyle.h"
#include "IFrameList.h"
#include "IFrameListComposer.h"
#include "IKinsokuTable.h"				// which characters may not be parted at a break, which may hang
#include "IMojikumiStyle.h"				// the paragraph's kinsoku table and its hanging type
#include "IParcelList.h"				// GetParcelBounds - the column a line is set in
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ITextModel.h"
#include "ITextParcelList.h"
#include "ITextScriptUtils.h"
#include "IWaxGlyphs.h"					// GetCharWidthAt - the width a character was set at
#include "IWaxIterator.h"
#include "IWaxLine.h"
#include "IWaxRun.h"
#include "IWaxStrand.h"
#include "K2SmartPtr.h"				// K2::scoped_ptr - the wax iterator is the caller's to delete
#include "RangeData.h"
#include "ScriptData.h"
#include "ScriptingDefs.h"			// en_Nothing - what a line not composed, or overset, answers
#include "TextChar.h"
#include "TextID.h"					// kFrameListBoss
#include "TextIterator.h"
#include "Utils.h"

#include "KIDMCPEnumWords.h"			// EnumOf - the tightness as KesTightness's member, the kinsoku as KesKinsoku's
#include "KIDMCPLineViolations.h"
#include "KIDMCPScriptingDefs.h"

namespace
{
/* What the composer said of a line. */
struct Facts
{
	int32 justification = 0;		// 0 no violation .. 100 complete violation
	bool hyphenation = false;		// an unwanted hyphen had to be used
	bool keeps = false;				// a keeps violation
	int32 tightness = 0;			// IWaxLine::LineTightness
	bool overset = false;			// the line is in no frame (its parcel key invalid, or its text past the story's first overset index)
	bool endsWithHyphen = false;	// the composer broke the line with a hyphen of its own (IWaxLine::LineEndsWithHyphen)
	bool composed = true;			// false: the line is damaged - not composed again since its text changed (seen past the first
									//  overset line) - and the values above say nothing of it (Get answers NOTHING / UNKNOWN)
};

/* What kinsoku did to a line - KesKinsoku's members. */
enum Kinsoku
{
	kKinsokuNone = 0,		// nothing: a natural break, or no kinsoku table
	kKinsokuPushedIn,		// set tighter than its natural width, ending in a unit that may not be parted at its end
	kKinsokuPushedOut,		// set looser: the next line opens with a kinsoku unit whose first character would have fitted here
	kKinsokuHanging,		// its last character, one the table lets hang, set past the measure
	kKinsokuUnknown			// not judged: ReadKinsoku said why not (the script property answers this, not an error - 2026-12-10)
};

/* IWaxLine::LineTightness as a script reads it. */
const char* TightnessWord(int32 tightness)
{
	switch (tightness)
	{
		case IWaxLine::kVeryLoose:			return "veryLoose";
		case IWaxLine::kLoose:				return "loose";
		case IWaxLine::kNormal:				return "normal";
		case IWaxLine::kTight:				return "tight";
		case IWaxLine::kVeryTight:			return "veryTight";
		case IWaxLine::kTooLoose_Obsolete:	return "veryLoose";
		case IWaxLine::kTooTight_Obsolete:	return "veryTight";
		default:							return "unknown";
	}
}

/* Kinsoku as a script reads it. */
const char* KinsokuWord(Kinsoku kinsoku)
{
	switch (kinsoku)
	{
		case kKinsokuPushedIn:	return "pushedIn";
		case kKinsokuPushedOut:	return "pushedOut";
		case kKinsokuHanging:	return "hanging";
		case kKinsokuUnknown:	return "unknown";
		default:				return "none";
	}
}

/* Within this of a measure counts as on it: the composer's widths and the measure's sum are reals. */
const PMReal kSlack(0.05);

/* WHY A DAMAGED LINE IS NOT READ: a damaged line (IWaxLine::IsDamaged) is wax InDesign has not composed again since its text
   changed - an older composition's, which may still name a frame - and the DOM's lines count it too. Its widths and its break are
   no composition of this text. Where it stands, measured: 2026-12-10, the overset text past the first overset line of a 53-character
   story was one such line (12.5 pt on a frame of 12 pt text left [33+20] with a valid parcel key), and 15 s of idle,
   RecomposeThruLastFrame and RecomposeThruTextIndex(kInvalidTextIndex) left it damaged; 2026-12-11, in another story every overset
   line was composed (18 lines, none damaged), set on the last column's measure. So overset says nothing of damaged: an overset
   line is read as composed (InDesign records no violation of it - see Get), a damaged one not at all. */
const char* const kNotComposed = "this line is overset text InDesign has not composed again since its text changed - what it holds is an older composition's, so nothing is read of it";

/* True when the text from 'at' on is overset - past the last frame. A line's own parcel key cannot say it alone: a line left over
   from before a change still names a frame. */
bool OversetFrom(ITextModel* model, TextIndex at)
{
	InterfacePtr<ITextParcelList> textParcels(model->QueryTextParcelList(at));
	TextIndex firstOverset = kInvalidTextIndex;
	return textParcels != nil && textParcels->GetIsOverset(&firstOverset) && firstOverset != kInvalidTextIndex && at >= firstOverset;
}

/* The story's wax strand, a damaged frame list recomposed first (the wax is the composer's last answer); nil, with why, when the
   story has none. */
IWaxStrand* QueryComposedStrand(ITextModel* model, std::string& why)
{
	IWaxStrand* const strand = static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND));
	if (strand == nil)
	{
		why = "this story has no wax strand - it has never been composed";
		return nil;
	}
	InterfacePtr<IFrameList> frames(strand, UseDefaultIID());
	// Asked whatever the frame list says of its damage: inside an abortable step it says none after a frame was resized
	// (KIDMCPMissingGlyphs.cpp, StoryToRead).
	if (frames != nil)
	{
		InterfacePtr<IFrameListComposer> composer(frames, UseDefaultIID());
		if (composer != nil)
			composer->RecomposeThruLastFrame();
	}
	return strand;
}

/* The composed line holding one text index: the story's wax strand (QueryComposedStrand), an iterator of it, and the line the
   iterator stands on - the iterator's, alive as long as this is. line nil, with why: the story has no wax strand, or no line of it
   holds the index. */
struct LineAt
{
	InterfacePtr<IWaxStrand>		strand;
	K2::scoped_ptr<IWaxIterator>	iterator;
	IWaxLine*						line = nil;

	LineAt(ITextModel* model, TextIndex index, std::string& why) : strand(QueryComposedStrand(model, why))
	{
		if (strand == nil)
			return;
		iterator.reset(strand->NewWaxIterator());
		if (iterator != nil)
			line = iterator->GetFirstWaxLine(index);
		if (line == nil)
			why = "no composed line holds this text";
	}
};

/* The character at 'at', 0 outside the story. */
UTF32TextChar CharAt(ITextModel* model, TextIndex at)
{
	if (at < 0 || at >= model->TotalLength())
		return UTF32TextChar(0);
	TextIterator it(model, at);
	return *it;
}

/* A character that ends a paragraph: a return, a paragraph separator, a break character (column, frame, page, odd, even). */
bool EndsParagraph(UTF32TextChar c)
{
	const uint32 v = c.GetValue();
	return v == kTextChar_CR || v == kTextChar_ParagraphSeparator || (v >= kTextChar_ColumnBreak && v <= kTextChar_EvenPageBreak);
}

/* A character that ends a line where it stands: one that ends a paragraph, or a forced line break. */
bool EndsLine(UTF32TextChar c)
{
	const uint32 v = c.GetValue();
	return EndsParagraph(c) || v == kTextChar_LF || v == kTextChar_LineSeparator;
}

/* True when a line may not break between a and b, as the kinsoku table says: a may not end a line, b may not start one, the pair
   may not be parted, or both are characters that may not be separated (two ellipses). */
bool Unparted(IKinsokuTable* table, UTF32TextChar a, UTF32TextChar b)
{
	return table->NoBreakAfter(a) || table->NoBreakBefore(b) || table->NoBreakBetween(a, b)
		|| (table->IsNotSeparateCharacter(a) && table->IsNotSeparateCharacter(b));
}

/* The width the composer gave the character at 'at', as set (its glyphs; no justification in it). */
bool CharWidth(IWaxStrand* strand, TextIndex at, PMReal& width)
{
	K2::scoped_ptr<IWaxIterator> it(strand->NewWaxIterator());
	int32 offset = 0;
	IWaxLine* const line = (it != nil) ? it->GetFirstWaxLine(at, &offset) : nil;
	if (line == nil || line->IsDamaged())
		return false;					// not composed again since its text changed: its widths are no composition of this text
	int32 glyph = -1;
	InterfacePtr<IWaxRun> run(line->QueryRunByTextOffset(offset, &glyph));
	InterfacePtr<IWaxGlyphs> glyphs(run, UseDefaultIID());
	if (glyphs == nil)
		return false;
	const int32 inRun = at - run->TextOrigin();
	if (inRun < 0 || inRun >= glyphs->GetCharCount())
		return false;
	width = glyphs->GetCharWidthAt(inRun);
	return true;
}

/* Where the line's first run starts, relative to the line's x (an indent-to-here, a drop cap's tile, an opening bracket pulled into
   the margin), and whether the line is set vertically. */
void FirstRun(IWaxLine* line, PMReal& firstX, bool& vertical)
{
	firstX = 0;
	vertical = false;
	InterfacePtr<IWaxRun> run(line->GetRunCount() > 0 ? line->QueryRun(0) : nil);
	if (run != nil)
	{
		firstX = run->GetXPosition();
		vertical = (run->IsVerticalWritingMode() != kFalse);
	}
}

/* The facts of the wax line holding text index `index` of the story `model`. @return false, with why, when no line holds it (the
   story was never composed). */
bool Read(ITextModel* model, TextIndex index, Facts& out, std::string& why)
{
	LineAt found(model, index, why);
	IWaxLine* const line = found.line;
	if (line == nil)
		return false;
	// A damaged line keeps the values of a composition before its text changed - seen in overset text past the first overset line,
	// read in the script that changed it (the measures above kNotComposed).
	if (line->IsDamaged())
	{
		out.composed = false;
		return true;
	}
	out.justification = line->GetJustificationViolationAmt();
	out.hyphenation = (line->GetHyphenationViolation() != kFalse);
	out.keeps = (line->GetKeepsViolation() != kFalse);
	out.tightness = static_cast<int32>(line->GetLineTightness());
	out.overset = !line->GetParcelKey().IsValid() || OversetFrom(model, line->TextOrigin());
	out.endsWithHyphen = (line->LineEndsWithHyphen() != kFalse);
	return true;
}


/* What kinsoku did to the line holding text index `index` of the story `model`. @return false, with why, when it is not known: no
   line holds it, the line is set in more than one tile (a drop cap beside it, a text wrap splitting it), the line is damaged (not
   composed again since its text changed), the paragraph's settings cannot be read, the next line has no runs (the first overset line
   keeps its widths but none) - Get answers kKinsokuUnknown for all of these. */
bool ReadKinsoku(ITextModel* model, TextIndex index, Kinsoku& out, std::string& why)
{
	out = kKinsokuNone;
	LineAt found(model, index, why);
	IWaxLine* const line = found.line;
	if (line == nil)
		return false;
	if (line->IsDamaged())
	{
		why = kNotComposed;
		return false;
	}
	// ONE TILE: a line set in pieces (a drop cap beside its first line, a text wrap splitting it) has a measure per piece and a
	//  natural width that does not add up across them (a drop cap's line measured 138 natural in its 30-wide first tile and 0 in the
	//  second) - not judged.
	if (line->GetNumberOfTiles() != 1)
	{
		why = "this line is set in " + std::to_string(line->GetNumberOfTiles())
			+ " tiles (a drop cap beside it, or a text wrap splitting it) - kinsoku is read of a line of one tile; kesOverhang still answers";
		return false;
	}
	const TextIndex from = line->TextOrigin();
	const int32 span = line->GetTextSpan();
	// The last character set on the line, before what ends it there (a return, a forced line break, a break character).
	TextIndex last = from + span - 1;
	bool endsHard = false, endsParagraph = false;
	while (last >= from && EndsLine(CharAt(model, last)))
	{
		endsHard = true;
		endsParagraph = endsParagraph || EndsParagraph(CharAt(model, last));
		--last;
	}
	if (last < from)
		return true;							// nothing set on it: none
	const bool storyEnd = (from + span >= model->TotalLength());
	const bool firstOfParagraph = (from == 0) || EndsParagraph(CharAt(model, from - 1));
	const bool lastOfParagraph = endsParagraph || storyEnd;
	// The paragraph's settings at the line's first character.
	InterfacePtr<IComposeScanner> scanner(model, UseDefaultIID());
	IDrawingStyle* style = nil;
	if (scanner != nil)
		TextIterator place = scanner->QueryDataAt(from, &style, nil);
	InterfacePtr<IDrawingStyle> styleHolder(style);	// QueryDataAt hands it over referenced
	InterfacePtr<ICompositionStyle> composition(style, UseDefaultIID());
	InterfacePtr<IMojikumiStyle> mojikumi(style, UseDefaultIID());
	if (composition == nil || mojikumi == nil)
	{
		why = "the paragraph settings of this line cannot be read";
		return false;
	}
	InterfacePtr<IKinsokuTable> table(mojikumi->QueryKinsokuTable());
	if (table == nil)
		return true;							// the kinsoku set "none": no character is kept from a break
	// The measure: the tile less the paragraph's indents (the first line's and the last line's own too); where the text starts
	// later than the indent in a line set from its start (an indent-to-here), from there.
	PMReal firstX = 0;
	bool vertical = false;
	FirstRun(line, firstX, vertical);
	const PMReal x = line->GetXPosition(0);
	const PMReal endX = x + line->GetWidth(kTrue);
	const PMReal measureRight = x + line->GetTargetWidth(0) - composition->IndentRightBody() - (lastOfParagraph ? composition->IndentRightLast() : PMReal(0));
	PMReal measureLeft = x + composition->IndentLeftBody() + (firstOfParagraph ? composition->IndentLeftFirst() : PMReal(0));
	const ICompositionStyle::TextAlignment align = composition->GetParagraphAlignment();
	const bool fromStart = (align == ICompositionStyle::kTextAlignLeft || align == ICompositionStyle::kTextAlignJustifyFull
							|| align == ICompositionStyle::kTextAlignJustifyLeft || align == ICompositionStyle::kTextAlignJustifyCenter
							|| align == ICompositionStyle::kTextAlignJustifyRight);
	if (fromStart && x + firstX > measureLeft)
		measureLeft = x + firstX;
	const PMReal available = measureRight - measureLeft;
	// The natural width: the line as its characters were set before justification - a character that may hang is not in it.
	const UTF32TextChar endChar = CharAt(model, last);
	const bool hangs = (mojikumi->GetKinsokuHangType() != IMojikumiStyle::kKinsokuHang_None);
	const bool endMayHang = hangs && table->IsHangingCharacter(endChar);
	PMReal natural = line->GetUnjustifiedTextWidthInTile(0);
	PMReal endWidth = 0;
	if (endMayHang && CharWidth(found.strand, last, endWidth))
		natural += endWidth;
	if (endMayHang && endX > measureRight + kSlack)
	{
		out = kKinsokuHanging;
		return true;
	}
	// Pushed in: more than fits, ending where the line could not have been broken before its last character - a character of this
	// line too (a line of one character was broken before it: nothing was pushed in, and the character before is another line's).
	if (last > from && natural > available + kSlack && Unparted(table, CharAt(model, last - 1), endChar))
	{
		out = kKinsokuPushedIn;
		return true;
	}
	// Pushed out: the next line opens where it could not have been broken after its first character, and that character would
	// have fitted here - the composer sent it on. Not after a forced end (the line ends there whatever fits).
	if (endsHard || storyEnd)
		return true;
	const TextIndex next = from + span;
	const UTF32TextChar next0 = CharAt(model, next), next1 = CharAt(model, next + 1);
	if (!Unparted(table, next0, next1))
		return true;
	// The first overset line keeps its widths but no runs (measured 2026-12-10: target 138.189, natural 132, runs 0 - the line in a
	//  frame before it had one run of 11 characters): its first character's width is not known there.
	PMReal nextWidth = 0;
	if (!CharWidth(found.strand, next, nextWidth))
	{
		why = "the next line has no character widths (the first overset line keeps none), so whether its first character would have fitted here is not known";
		return false;
	}
	if (natural + nextWidth <= available + kSlack)
		out = kKinsokuPushedOut;
	return true;
}


/* How far the characters of the line holding `index` stand outside its column, at its start and at its end, in points along the
   line (0 where they do not) - optical margin alignment, a hanging character. vertical says the line runs down the page. unset: the
   line is overset (in no column) or not composed - there is nothing to measure, and Get answers NOTHING. @return false, with why,
   when no line holds it or its column cannot be read; true with unset for an overset line. */
bool ReadOverhang(ITextModel* model, TextIndex index, PMReal& start, PMReal& end, bool& vertical, bool& unset, std::string& why)
{
	start = 0;
	end = 0;
	vertical = false;
	unset = false;
	LineAt found(model, index, why);
	IWaxLine* const line = found.line;
	if (line == nil)
		return false;
	// An overset line has no column to stand outside of, and a damaged one was not composed: nothing to measure (NOTHING, not an
	// error - a refusal stopped a whole lines.everyItem().kesOverhang at the first overset line).
	if (!line->GetParcelKey().IsValid() || OversetFrom(model, line->TextOrigin()) || line->IsDamaged())
	{
		unset = true;
		return true;
	}
	InterfacePtr<ITextParcelList> textParcels(model->QueryTextParcelList(line->TextOrigin()));
	InterfacePtr<IParcelList> parcels(textParcels, UseDefaultIID());
	if (parcels == nil)
	{
		why = "the column this line is set in cannot be read";
		return false;
	}
	// The column (the parcel) and the line share the frame's inner coordinates, along the line - across it in vertical text too.
	const PMRect column = parcels->GetParcelBounds(line->GetParcelKey());
	PMReal firstX = 0;
	FirstRun(line, firstX, vertical);
	const PMReal x = line->GetXPosition(0);
	const PMReal startX = x + firstX, endX = x + line->GetWidth(kTrue);
	if (startX < column.Left() - kSlack)
		start = column.Left() - startX;
	if (endX > column.Right() + kSlack)
		end = endX - column.Right();
	return true;
}
}	// anonymous namespace


ErrorCode KIDMCPLineViolations::Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why)
{
	Utils<ITextScriptUtils> textScripts;
	InterfacePtr<ITextModel> model(textScripts.Exists() ? textScripts->QueryTextModel(script) : nil);
	if (model == nil)
	{
		why = "these values are read of a line (story.lines[n], a paragraph's lines)";
		return kFailure;
	}
	const RangeData range = textScripts->GetScriptTextRange(script);
	ScriptData out;
	if (propID.Get() == p_KIDMCPKinsoku)
	{
		// NOT JUDGED IS AN ANSWER (2026-12-10, the use-it round): a refusal here stopped a whole lines.everyItem().kesKinsoku - a
		//  1,034-line story two lines overset gave nothing, and one drop cap stopped every story's lines. (kesOverhang refused an
		//  overset line, as InDesign's own horizontalOffset and baseline do, until 2026-12-11: it answers NOTHING now, for the same
		//  reason.)
		Kinsoku kinsoku = kKinsokuNone;
		if (!ReadKinsoku(model, range.Start(nil), kinsoku, why))
			kinsoku = kKinsokuUnknown;
		out = KIDMCPEnumWords::EnumOf(KIDMCPEnumWords::kKinsoku, KinsokuWord(kinsoku));
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	if (propID.Get() == p_KIDMCPOverhang)
	{
		PMReal start = 0, end = 0;
		bool vertical = false, unset = false;
		if (!ReadOverhang(model, range.Start(nil), start, end, vertical, unset, why))
			return kFailure;
		if (unset)
		{
			out.SetEnumeration(ScriptID(en_Nothing));
			data->AppendReturnData(script, propID, out);
			return kSuccess;
		}
		// In the script's units, along the line: the horizontal unit for a horizontal line, the vertical one for a vertical line.
		const ScriptData::UnitType along = vertical ? ScriptData::kYCoordinate : ScriptData::kXCoordinate;
		ScriptListData pair;
		ScriptData one;
		one.SetUnit(start, along, script, data->GetRequestContext());
		pair.push_back(one);
		one.SetUnit(end, along, script, data->GetRequestContext());
		pair.push_back(one);
		out = ScriptData(pair);
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	Facts facts;
	if (!Read(model, range.Start(nil), facts, why))
		return kFailure;
	if (!facts.composed)
	{
		// Not judged: the tightness is KesTightness's UNKNOWN, the others NOTHING - so lines.everyItem() reads the composed ones.
		if (propID.Get() == p_KIDMCPHJViolation || propID.Get() == p_KIDMCPHyphenationViolation || propID.Get() == p_KIDMCPKeepsViolation
			|| propID.Get() == p_KIDMCPEndsWithHyphen)
			out.SetEnumeration(ScriptID(en_Nothing));
		else
			out = KIDMCPEnumWords::EnumOf(KIDMCPEnumWords::kTightness, "unknown");
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	// NO VIOLATION IS JUDGED OF AN OVERSET LINE (2026-12-11, measured): InDesign sets overset text on the last column's measure and
	//  breaks it as ever, but records no violation of it - the same 21 characters, 95.6 pt natural on a 120 pt measure, read 60 in
	//  the frame and 0 overset. A 0 there would read as "no violation": NOTHING says it was not judged. The line's tightness and its
	//  break are the composer's own, read as ever.
	if (facts.overset && (propID.Get() == p_KIDMCPHJViolation || propID.Get() == p_KIDMCPHyphenationViolation
						  || propID.Get() == p_KIDMCPKeepsViolation))
	{
		out.SetEnumeration(ScriptID(en_Nothing));
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	switch (propID.Get())
	{
		case p_KIDMCPHJViolation:			out.SetInt32(facts.justification); break;
		case p_KIDMCPHyphenationViolation:	out.SetBoolean(facts.hyphenation ? kTrue : kFalse); break;
		case p_KIDMCPKeepsViolation:		out.SetBoolean(facts.keeps ? kTrue : kFalse); break;
		case p_KIDMCPEndsWithHyphen:		out.SetBoolean(facts.endsWithHyphen ? kTrue : kFalse); break;
		default:
		{
			out = KIDMCPEnumWords::EnumOf(KIDMCPEnumWords::kTightness, TightnessWord(facts.tightness));	// KesTightness's member (2026-11-16)
			break;
		}
	}
	data->AppendReturnData(script, propID, out);
	return kSuccess;
}
