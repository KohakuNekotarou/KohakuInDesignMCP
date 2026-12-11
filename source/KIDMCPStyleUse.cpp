//========================================================================================
//
//  KIDMCPStyleUse.cpp - paragraphStyle / characterStyle.kesUseCount: see KIDMCPStyleUse.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IAttributeStrand.h"		// GetStyleUID - the style of a run of paragraphs, or of characters
#include "IComposeScanner.h"		// FindSurroundingParagraph - one paragraph at a time
#include "IDataBase.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IStoryList.h"				// every text model of the document, framed or not
#include "IStyleInfo.h"				// GetStyleType - a paragraph style or a character style
#include "ITextModel.h"
#include "PersistUtils.h"			// ::GetUIDRef
#include "ScriptData.h"
#include "TextChar.h"				// kTextChar_ZeroSpaceNoBreak - an XML element's marker
#include "TextID.h"					// kParaAttrStrandBoss / kCharAttrStrandBoss
#include "TextIterator.h"
#include "textstoryaccesstypes.h"	// kUserAccessible

#include "KIDMCPStyleUse.h"

#include <algorithm>
#include <map>
#include <mutex>

namespace
{
/** One document's reading: paragraphs per paragraph style, characters per character style - and what it was read at. */
struct Reading
{
	IDataBase*				fDb = nil;
	uint64					fKey = 0;		///< the text models' fingerprint (Fingerprint)
	std::map<UID, int32>	fParagraphs;
	std::map<UID, int32>	fCharacters;
};

// THE LAST DOCUMENT ASKED, ONE READING: a script asks one document's styles in a row (everyItem() asks each style in turn), and a
//  book's chapters one after another. A model plug-in's state, so behind a lock - the DOM
//  asks on the main thread, the lock costs nothing there.
std::mutex gMutex;
Reading gLast;

void Mix(uint64& h, uint64 value)
{
	for (int i = 0; i < 8; ++i)
	{
		h ^= (value >> (i * 8)) & 0xff;
		h *= 1099511628211ULL;		// FNV-1a 64
	}
}

/** What the reading is keyed on: every text model's UID, change count and length. ITextModel::GetChangeCount moves "for any change
	... be it Text, Attribute or Other" (ITextModel.h) - a style applied is an attribute change - and an undo or a redo is a change
	too, which a command count would miss (no command passes on an undo: KIDMCPTextEvents.cpp, 2026-11-06). A story added or
	removed changes the count of them. Not unique across documents (two new documents can match), hence Forget at a close. */
uint64 Fingerprint(IStoryList* stories)
{
	uint64 h = 1469598103934665603ULL;
	const int32 n = stories->GetAllTextModelCount();
	Mix(h, static_cast<uint64>(n));
	for (int32 i = 0; i < n; ++i)
	{
		const UIDRef ref = stories->GetNthTextModelUID(i);
		InterfacePtr<ITextModel> model(ref, UseDefaultIID());
		Mix(h, static_cast<uint64>(ref.GetUID().Get()));
		Mix(h, (model != nil) ? static_cast<uint64>(model->GetChangeCount()) : 0);
		Mix(h, (model != nil) ? static_cast<uint64>(model->TotalLength()) : 0);
	}
	return h;
}

/** The characters of [from, to) that are text - an XML element's zero-width marker left out (the XML backing store's). */
int32 TextCharacters(ITextModel* model, TextIndex from, TextIndex to)
{
	int32 n = 0;
	if (from >= to)
		return 0;
	TextIterator it(model, from), end(model, to);
	for (; it != end; ++it)
		if ((*it).GetValue() != kTextChar_ZeroSpaceNoBreak)
			++n;
	return n;
}

/** Reads every text model's paragraph and character strands into r. */
void Read(IStoryList* stories, Reading& r)
{
	const int32 n = stories->GetAllTextModelCount();
	for (int32 i = 0; i < n; ++i)
	{
		InterfacePtr<ITextModel> model(stories->GetNthTextModelUID(i), UseDefaultIID());
		if (model == nil)
			continue;
		const int32 total = model->TotalLength();
		// THE STORY'S OWN END IS NOBODY'S CHARACTER (2026-11-10, a sample's check: a character style on a story's last five
		//  characters read 6): every text model ends in a paragraph mark nobody typed, which the DOM never shows - and which carries
		//  the attributes of the run before it. The character walk stops before it.
		const TextIndex last = total - 1;
		// THE XML BACKING STORE COUNTS ITS TEXT ONLY (same day: a new document with two frames read one [Basic Paragraph]
		//  paragraph and five [None] characters more than its stories hold). Every document has a text model no person reaches
		//  (IStoryList's kNotUserAccessible - the XML structure's store, document.xmlStories): a zero-width marker for each XML
		//  element and its own end, in one paragraph. Its markers are no characters and a paragraph of markers is no paragraph;
		//  unplaced XML text in it, styled, still counts.
		const bool person = (stories->GetNthTextModelAccess(i) == kUserAccessible);

		// Paragraphs: each run's style, then the run's paragraphs one by one - a run spans every paragraph in a row with the same
		// attributes (KIDMCPStyleUse.h). The paragraph is taken with the story's end counted in (kFalse), so the walk reaches the end.
		InterfacePtr<IAttributeStrand> paragraphs(static_cast<IAttributeStrand*>(model->QueryStrand(kParaAttrStrandBoss, IID_IATTRIBUTESTRAND)));
		InterfacePtr<IComposeScanner> scanner(model, UseDefaultIID());
		if (paragraphs != nil && scanner != nil)
		{
			TextIndex at = 0;
			while (at < total)
			{
				int32 runLength = 0;
				const UID style = paragraphs->GetStyleUID(at, &runLength);		// runLength: from at to the run's end
				if (runLength <= 0)
					break;
				const TextIndex runEnd = at + runLength;
				TextIndex p = at;
				while (p < runEnd)
				{
					int32 span = 0;
					const TextIndex start = scanner->FindSurroundingParagraph(p, &span, kFalse);
					if (person || TextCharacters(model, start, std::min<TextIndex>(start + span, last)) > 0)
						++r.fParagraphs[style];
					if (span <= 0 || start + span <= p)
						break;			// never round again at the same place
					p = start + span;
				}
				at = runEnd;
			}
		}

		// Characters: a run's length is its characters - up to the story's own end, and in the backing store its text only.
		InterfacePtr<IAttributeStrand> characters(static_cast<IAttributeStrand*>(model->QueryStrand(kCharAttrStrandBoss, IID_IATTRIBUTESTRAND)));
		if (characters != nil)
		{
			TextIndex at = 0;
			while (at < last)
			{
				int32 runLength = 0;
				const UID style = characters->GetStyleUID(at, &runLength);
				if (runLength <= 0)
					break;
				const TextIndex runEnd = std::min<TextIndex>(at + runLength, last);
				const int32 counted = person ? (runEnd - at) : TextCharacters(model, at, runEnd);
				if (counted > 0)
					r.fCharacters[style] += counted;
				at += runLength;
			}
		}
	}
}
}	// anonymous namespace


/* Count
*/
bool KIDMCPStyleUse::Count(const UIDRef& style, int32& count, std::string& why)
{
	count = 0;
	IDataBase* const db = style.GetDataBase();
	InterfacePtr<IStyleInfo> info(style, UseDefaultIID());
	const IStyleInfo::StyleType type = (info != nil) ? info->GetStyleType() : IStyleInfo::kTableStyle;
	if (db == nil || (type != IStyleInfo::kParagraphStyle && type != IStyleInfo::kCharacterStyle))
	{
		why = "kesUseCount is a paragraph style's or a character style's";
		return false;
	}
	InterfacePtr<IStoryList> stories(db, db->GetRootUID(), UseDefaultIID());
	if (stories == nil)
		return true;		// an application default style: no text is in the application's defaults

	const uint64 key = Fingerprint(stories);
	std::lock_guard<std::mutex> lock(gMutex);
	if (gLast.fDb != db || gLast.fKey != key)
	{
		Reading fresh;
		fresh.fDb = db;
		fresh.fKey = key;
		Read(stories, fresh);
		gLast.fDb = fresh.fDb;
		gLast.fKey = fresh.fKey;
		gLast.fParagraphs.swap(fresh.fParagraphs);
		gLast.fCharacters.swap(fresh.fCharacters);
	}
	const std::map<UID, int32>& counts = (type == IStyleInfo::kParagraphStyle) ? gLast.fParagraphs : gLast.fCharacters;
	const std::map<UID, int32>::const_iterator found = counts.find(style.GetUID());
	count = (found != counts.end()) ? found->second : 0;
	return true;
}


/* Get
*/
ErrorCode KIDMCPStyleUse::Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why)
{
	int32 count = 0;
	if (!Count(::GetUIDRef(script), count, why))
		return kInvalidParameterError;
	ScriptData out;
	out.SetInt32(count);
	data->AppendReturnData(script, propID, out);
	return kSuccess;
}


/* Forget
*/
void KIDMCPStyleUse::Forget(IDataBase* db)
{
	std::lock_guard<std::mutex> lock(gMutex);
	if (gLast.fDb != db)
		return;
	gLast.fDb = nil;
	gLast.fKey = 0;
	gLast.fParagraphs.clear();
	gLast.fCharacters.clear();
}

// End, KIDMCPStyleUse.cpp.
