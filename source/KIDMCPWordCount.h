//========================================================================================
//
//  KIDMCPWordCount.h - document.kesWordCount / kesTextCounts and story.kesWordCount / kesTextCounts (2026-11-07, UserVoice
//  20357026 "a cross paragraph word count" - "a system by which one could simply and easily find out the total number of words
//  in the document"; the script side, not KFC): the counts InDesign's Info panel shows for a story -
//  ITextUtils::GetWordCountInfo, its J version (full-width, half-width, kana and kanji besides words, lines, paragraphs and
//  characters) - over every story of a document a person can reach, or of one story, the composed text and the overset apart.
//
//  MEASURED BEFORE IT WAS WRITTEN (a probe, InDesign 21.0.2 Japanese, set beside the Info
//  panel read from its picture): an English story with a footnote (23 words, 119 characters, 3 lines, 3 paragraphs, 1 full-width,
//  118 half-width, 0 kana, 1 kanji) and a Japanese one (2 words, 36 characters, 1 line, 1 paragraph, 28 full-width, 8 half-width,
//  12 kana, 7 kanji) matched the Info panel field for field, and an overset one its words and characters (3 + 15, 19 + 69). A
//  story's footnotes and table cells are counted with it. Counted to the story's end mark: left out, the last paragraph was not.
//  ONE DIFFERENCE, MEANT: a paragraph that runs on into the overset is counted once, where it ends - the Info panel shows it on
//  both sides ("1+1"), which a document's total would count twice. A script's words.length cuts only at spaces: the Japanese
//  sentence read as 2 words there too, and cells and footnotes are other collections.
//
//  ONLY A STORY IN A FRAME IS COUNTED (2026-11-07 late night, after it crashed InDesign): every document holds a story in no frame
//  - the XML backing store (a new document holding one rectangle: UID 208, TotalLength 5, no frame list, measured
//  with a probe) - and scripts see it as document.xmlStories[0], an XmlStory, which is a Story: the property
//  is its too. KIDMCP's all-values reader asked it, and GetWordCountInfo read 0x0 in TEXT.RPLN. The probe above had counted the
//  stories a person can reach only, and the backing store is not one. Such a story is refused (a count of 0 would be untrue of it)
//  and left out of a document's total.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPWordCount_h__
#define __KIDMCPWordCount_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;
class ITextModel;

namespace KIDMCPWordCount
{
	/** The order of the 16 numbers kesTextCounts gives: the composed text's eight, then the overset text's in the same order. */
	enum { kWords = 0, kCharacters, kLines, kParagraphs, kFullWidth, kHalfWidth, kKana, kKanji, kOverset = 8, kCount = 16 };

	/** A story laid out in a frame at least: what GetWordCountInfo can count. Not the XML backing store (no frame list). */
	bool IsInAFrame(const ITextModel* model);

	/** The Info panel's counts of one story, to its end mark, into counts[kCount] (all 0 for an empty story, for a story in no
		frame - IsInAFrame - or when the count cannot be had). The story is counted as composition left it - the caller composes first. */
	void CountStory(const ITextModel* model, uint32 counts[kCount]);

	/** kesWordCount (the words, the overset's too) or kesTextCounts (the 16 numbers) of a document - every story a person can
		reach that is in a frame - or of a story, refused when it is in no frame; the document composed first. Read-only. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why);
}

#endif
