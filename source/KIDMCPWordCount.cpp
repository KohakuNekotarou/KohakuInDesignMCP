//========================================================================================
//
//  KIDMCPWordCount.cpp - the Info panel's counts of a document or of a story (KIDMCPWordCount.h: what it is and what was measured).
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IDataBase.h"
#include "IFrameList.h"				// IsInAFrame - the XML backing store has none, and GetWordCountInfo crashed on it
#include "IGlobalRecompose.h"		// ForceRecompositionToComplete - the composed and the overset parts are composition's
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IStoryList.h"				// the stories a person can reach
#include "ITextModel.h"
#include "ITextUtils.h"				// GetWordCountInfo - the Info panel's own count
#include "PersistUtils.h"			// ::GetDataBase
#include "ScriptData.h"
#include "TextStoryThreadHelper.h"	// what GetWordCountInfo asks of a story: its threads' composed and overset states
#include "Utils.h"

#include "KIDMCPScriptingDefs.h"
#include "KIDMCPWordCount.h"

namespace
{
	/** COMPOSED FIRST, as a page is drawn (KIDMCPPixelHash): which text is composed and which is overset is composition's, and
		text not composed yet would count as neither. Damaged stories only - nothing to do on a document composed already. */
	void Compose(IDataBase* db)
	{
		InterfacePtr<IGlobalRecompose> recompose(db, (db != nil) ? db->GetRootUID() : kInvalidUID, UseDefaultIID());
		if (recompose != nil)
			recompose->ForceRecompositionToComplete();
	}
}

/* IsInAFrame
*/
bool KIDMCPWordCount::IsInAFrame(const ITextModel* model)
{
	if (model == nil)
		return false;
	InterfacePtr<IFrameList> frames(model->QueryFrameList());
	return frames != nil && frames->GetFrameCount() > 0;
}

/* CountStory
*/
void KIDMCPWordCount::CountStory(const ITextModel* model, uint32 counts[kCount])
{
	for (int32 i = 0; i < kCount; ++i)
		counts[i] = 0;
	Utils<ITextUtils> textUtils;		// checked before use: QueryUtilInterface has no nil guard
	// IN A FRAME ONLY (2026-11-07 late night): GetWordCountInfo on the XML backing store - no frame list - read 0x0 in TEXT.RPLN and
	//  took InDesign down (KIDMCPWordCount.h).
	if (model == nil || !textUtils.Exists() || !IsInAFrame(model))
		return;
	// TO THE STORY'S END MARK (measured): with it left out, the last paragraph was not counted. A story of its end mark alone is
	//  empty, and counts nothing.
	const int32 length = model->TotalLength();
	if (length <= 1)
		return;
	const uint32 start = 0;
	bool16 wordStarted = kFalse, wordAcrossOverset = kFalse;
	uint32 full = 0, oFull = 0, half = 0, oHalf = 0, kana = 0, oKana = 0, kanji = 0, oKanji = 0;
	uint32 words = 0, oWords = 0, lines = 0, oLines = 0, paragraphs = 0, oParagraphs = 0, all = 0, oAll = 0;
	TextStoryThreadHelper helper(model);
	textUtils->GetWordCountInfo(model, start, length, ITextUtils::kUpdateAll, ITextUtils::kStartCounting, wordStarted,
								full, oFull, half, oHalf, kana, oKana, kanji, oKanji, words, oWords, lines, oLines,
								paragraphs, oParagraphs, all, oAll, wordAcrossOverset, helper);
	const uint32 composed[kOverset] = { words, all, lines, paragraphs, full, half, kana, kanji };
	const uint32 overset[kOverset]  = { oWords, oAll, oLines, oParagraphs, oFull, oHalf, oKana, oKanji };
	for (int32 i = 0; i < kOverset; ++i)
	{
		counts[i] = composed[i];
		counts[kOverset + i] = overset[i];
	}
}

/* Get
*/
ErrorCode KIDMCPWordCount::Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why)
{
	uint32 sum[kCount] = { 0 };
	InterfacePtr<ITextModel> story(script, UseDefaultIID());
	if (story != nil)
	{
		// A story in no frame - document.xmlStories, XML content not placed yet - is refused: the Info panel counts text that is laid
		// out, and 0 words would be untrue of it.
		if (!IsInAFrame(story))
		{
			why = "this story is in no text frame (an XML story not placed yet, for one) - only text that is laid out is counted";
			return kInvalidParameterError;
		}
		Compose(::GetDataBase(story));
		CountStory(story, sum);
	}
	else
	{
		InterfacePtr<IStoryList> stories(script, UseDefaultIID());
		if (stories == nil)
		{
			why = "kesWordCount and kesTextCounts are a document's or a story's";
			return kInvalidParameterError;
		}
		Compose(::GetDataBase(stories));
		for (int32 i = 0; i < stories->GetUserAccessibleStoryCount(); ++i)
		{
			InterfacePtr<ITextModel> model(stories->GetNthUserAccessibleStoryUID(i), UseDefaultIID());
			uint32 one[kCount];
			CountStory(model, one);
			for (int32 k = 0; k < kCount; ++k)
				sum[k] += one[k];
		}
	}

	ScriptData out;
	if (propID.Get() == p_KIDMCPWordCount)
		out.SetInt32(static_cast<int32>(sum[kWords] + sum[kOverset + kWords]));
	else
	{
		ScriptListData list;
		for (int32 k = 0; k < kCount; ++k)
		{
			ScriptData value;
			value.SetInt32(static_cast<int32>(sum[k]));
			list.push_back(value);
		}
		out = ScriptData(list);
	}
	data->AppendReturnData(script, propID, out);
	return kSuccess;
}
