//========================================================================================
//
//  KIDMCPSpelling.cpp - the words InDesign's spelling record marks: see KIDMCPSpelling.h for what is read and what was measured.
//  The run walk is KFC's (KFCSpellingSearch.cpp's WalkSpelling): the run ends at the position asked plus count; a run in error is
//  one entry; the threads the page does not set are left out of a story's answer.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IDocument.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISpellingDataStrand.h"		// GetSpellingDataRun - what the spelling check found; SpellingState
#include "IStoryList.h"
#include "ITextModel.h"
#include "ITextScriptUtils.h"
#include "ITextStoryThread.h"
#include "ConditionalTextID.h"			// kHiddenTextBoss
#include "InCopySharedID.h"				// kDeletedTextBoss, kNoteDataBoss
#include "LinguisticID.h"				// kSpellingStrandBoss, IID_ISPELLINGDATASTRAND
#include "RangeData.h"
#include "ScriptData.h"
#include "Utils.h"

#include "KIDMCPEnumWords.h"				// EnumOf - a word's kind as KesSpellingErrorKind's member
#include "KIDMCPSpelling.h"
#include "KIDMCPScriptingDefs.h"

#include <algorithm>

namespace
{
const char* const kUnchecked = "unchecked";

/* A story thread the page does not set - hidden by a condition, deleted with Track Changes on, a note (KFCSpellingSearch.cpp's
   StandsInSetAsideText): left out of a story's and a document's answer, as no wavy line of it is on the page. */
bool IsSetAside(ITextStoryThread* thread)
{
	const ClassID kind = (thread != nil) ? ::GetClass(thread) : kInvalidClass;
	return kind == kHiddenTextBoss || kind == kDeletedTextBoss || kind == kNoteDataBoss;
}

/* The word for a state InDesign draws a wavy line for (KFC's words - KFCSpellingSearch::KindWord), "unchecked" for text not
   checked yet, nil for the rest (correct, a grammar error's start, a note's anchor, deleted text). */
const char* KindWord(SpellingState state)
{
	switch (state)
	{
		case kSpellingError:					// "the beginning of spelling errors" (ISpellingService.h) - read as misspelled, as KFC does
		case kIncorrectWord:					return "misspelled";
		case kRepeatedWord:						return "repeated";
		case kUncapitalizedWord:				return "uncapitalized";
		case kUncapitalizedStartOfSentence:		return "uncapitalized sentence";
		case kSpellingUnchecked:				return kUnchecked;
		default:								return nil;
	}
}

/* One entry: [the text of [start, end), the kind] - the text of the kind InDesign makes for the range (kesPinned's way), the kind
   KesSpellingErrorKind's member (2026-11-16). */
void AppendPair(IScriptRequestData* data, ITextModel* model, TextIndex start, TextIndex end, const char* kind, ScriptListData& list)
{
	Utils<ITextScriptUtils> textScripts;
	if (!textScripts.Exists())
		return;
	InterfacePtr<IScript> text(textScripts->QueryTextObject(data->GetRequestContext(), model, RangeData(start, end, RangeData::kLeanForward),
															 kInvalidScriptID));
	if (text == nil)
		return;
	ScriptListData pair;
	pair.push_back(ScriptData(text));
	pair.push_back(KIDMCPEnumWords::EnumOf(KIDMCPEnumWords::kSpellingErrorKind, kind));
	list.push_back(ScriptData(pair));
}

/* Text not checked, [from, to), one entry per story thread it crosses (a DOM text lies in one thread - a table cell's, a
   footnote's), each without the return that closes its thread; of a story or a document a thread the page does not set is left
   out. An insertion point asked (from == to) is one entry of itself. */
void AppendUnchecked(IScriptRequestData* data, ITextModel* model, TextIndex from, TextIndex to, bool wholeStory, ScriptListData& list)
{
	if (from == to)
	{
		AppendPair(data, model, from, to, kUnchecked, list);
		return;
	}
	TextIndex at = from;
	while (at < to)
	{
		TextIndex threadStart = 0;
		int32 threadSpan = 0;
		InterfacePtr<ITextStoryThread> thread(model->QueryStoryThread(at, &threadStart, &threadSpan));
		if (thread == nil || threadSpan <= 0)
			break;
		// Its closing return is at threadEnd - 1 (a thread's span is always more than 0 - ITextStoryThread.h).
		const TextIndex threadEnd = threadStart + threadSpan;
		const TextIndex pieceEnd = std::min<TextIndex>(to, threadEnd - 1);
		if (pieceEnd > at && !(wholeStory && IsSetAside(thread)))
			AppendPair(data, model, at, pieceEnd, kUnchecked, list);
		at = threadEnd;
	}
}

/* The marked runs of [from, to) of one story, in text order. A run in error that touches the text counts whole (a word the text
   begins inside, an insertion point inside a word); unchecked text is cut to the text. wholeStory: a story's or a document's
   answer - the threads the page does not set left out. */
void Walk(IScriptRequestData* data, ITextModel* model, TextIndex from, TextIndex to, bool wholeStory, ScriptListData& list)
{
	InterfacePtr<ISpellingDataStrand> strand(static_cast<ISpellingDataStrand*>(model->QueryStrand(kSpellingStrandBoss, IID_ISPELLINGDATASTRAND)));
	if (strand == nil)
	{
		// NO RECORD AT ALL (measured 2026-11-06, a probe): a story made while Dynamic Spelling is off
		//  has no spelling strand, with a window or without - InDesign has checked none of it.
		AppendUnchecked(data, model, from, to, wholeStory, list);
		return;
	}
	const TextIndex total = model->TotalLength();
	// ONE ENTRY FOR ONE STRETCH NOT CHECKED (2026-11-06, the suite's first green run: the word before and the words a script typed
	//  were two unchecked runs side by side, and came as two entries) - runs of it side by side are joined, then cut by thread.
	bool pending = false;
	TextIndex pendingFrom = 0, pendingTo = 0;
	TextIndex at = from;
	do
	{
		if (at >= total)
			break;
		int32 count = 0;
		TextIndex runBegin = at;
		const SpellingState state = strand->GetSpellingDataRun(at, &count, &runBegin);
		// A POSITION WITH NO RUN IS ONE CHARACTER PASSED, as InDesign's own walk of the strand passes it - the one that draws the
		//  wavy lines (open/components/spellpanel/DynamicSpellCheckAdornment.cpp's CoreDraw): the runs after it are still listed.
		if (count <= 0)
		{
			++at;
			continue;
		}
		// COUNT IS WHAT IS LEFT FROM THE POSITION ASKED (measured: asked one character into a run, the same begin and count less
		//  one) - the run ends at at + count, not runBegin + count.
		const TextIndex runEnd = at + count;
		const TextIndex begin = (runBegin >= 0 && runBegin <= at) ? runBegin : at;
		if (state == kSpellingUnchecked)
		{
			const TextIndex a = std::max<TextIndex>(begin, from);
			const TextIndex b = std::min<TextIndex>(runEnd, to);
			if (pending && pendingTo == a)
				pendingTo = b;
			else
			{
				if (pending)
					AppendUnchecked(data, model, pendingFrom, pendingTo, wholeStory, list);
				pending = true;
				pendingFrom = a;
				pendingTo = b;
			}
		}
		else
		{
			if (pending)
				AppendUnchecked(data, model, pendingFrom, pendingTo, wholeStory, list);
			pending = false;
			const char* const kind = KindWord(state);
			if (kind != nil)
			{
				InterfacePtr<ITextStoryThread> thread(wholeStory ? model->QueryStoryThread(begin, nil, nil) : nil);
				if (!(wholeStory && IsSetAside(thread)))
					AppendPair(data, model, begin, runEnd, kind, list);
			}
		}
		at = runEnd;
	} while (at < to);
	if (pending)
		AppendUnchecked(data, model, pendingFrom, pendingTo, wholeStory, list);
}
}	// anonymous namespace


ErrorCode KIDMCPSpelling::Get(IScriptRequestData* data, IScript* script, std::string& why)
{
	ScriptListData list;
	InterfacePtr<IDocument> doc(script, UseDefaultIID());
	if (doc != nil)
	{
		// Every story a person can reach (document.stories - IStoryList's others are InDesign's own: an XML store held U+FEFF
		// markers and no record, measured).
		InterfacePtr<IStoryList> stories(doc, UseDefaultIID());
		for (int32 i = 0; stories != nil && i < stories->GetUserAccessibleStoryCount(); ++i)
		{
			InterfacePtr<ITextModel> model(stories->GetNthUserAccessibleStoryUID(i), UseDefaultIID());
			if (model != nil)
				Walk(data, model, 0, model->TotalLength(), true, list);
		}
	}
	else
	{
		InterfacePtr<ITextModel> story(static_cast<ITextModel*>(script->QueryInterface(IID_ITEXTMODEL)));
		if (story != nil)
			Walk(data, story, 0, story->TotalLength(), true, list);
		else
		{
			Utils<ITextScriptUtils> textScripts;
			InterfacePtr<ITextModel> model(textScripts.Exists() ? textScripts->QueryTextModel(script) : nil);
			if (model == nil)
			{
				why = "kesSpellingErrors is read of a story, a document or text (a word, a paragraph, app.selection[0])";
				return kFailure;
			}
			const RangeData range = textScripts->GetScriptTextRange(script);
			Walk(data, model, range.Start(nil), range.End(), false, list);
		}
	}
	data->AppendReturnData(script, ScriptID(p_KIDMCPSpellingErrors), ScriptData(list));
	return kSuccess;
}

// End, KIDMCPSpelling.cpp.
