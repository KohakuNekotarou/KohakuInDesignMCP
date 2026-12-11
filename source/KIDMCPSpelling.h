//========================================================================================
//
//  KIDMCPSpelling.h - story.kesSpellingErrors, document.kesSpellingErrors and text.kesSpellingErrors (2026-11-06 - the words
//  with the wavy line, which scripting did not have). The words InDesign's spelling record marks - what
//  Dynamic Spelling draws a wavy line under - as [text, kind] pairs, and "unchecked" for text InDesign has not checked.
//
//  WHAT A SCRIPT HAS INSTEAD: nothing - the DOM's SpellPreference holds the settings alone (dynamicSpellCheck, the four checks,
//   the line colours: the type library 21.0, every member), and Edit > Spelling > Check Spelling is a dialog. InDesign's record is
//   ISpellingDataStrand (kSpellingStrandBoss, a public header); its own drawing (open/components/spellpanel/
//   DynamicSpellCheckAdornment.cpp) and KFC's Spelling kind (KFCSpellingSearch.cpp) read it run by run, as this does.
//
//  MEASURED FIRST (2026-11-06, a probe;
//   and KFC's):
//   - a run's count is what is left of it FROM THE POSITION ASKED (the run ends at at + count); a run in error is its word
//     exactly; a repeated pair is one run, both words and the space between;
//   - InDesign checks when it is idle - never while a script runs: text a script typed is unchecked in that script;
//   - DYNAMIC SPELLING OFF FROM THE START (as many keep it) - a story has NO spelling strand at all, with a window or
//     without: nothing checked. Turned on, InDesign checks every open document within seconds; turned off again after, text
//     typed was still checked (the strand made goes on);
//   - Japanese text is recorded correct - a Japanese-language paragraph whole (a Latin "teh" in it too), and Japanese characters
//     inside English text: no dictionary to check them in, and nothing left "unchecked" for them;
//   - the record is saved with the document (a document saved after the check reads it at once when opened).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPSpelling_h__
#define __KIDMCPSpelling_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPSpelling
{
	/** kesSpellingErrors on a story (every thread of it - its tables and footnotes - but those the page does not set: notes,
		hidden conditional text, text deleted with Track Changes on), a document (every story a person can reach - IStoryList's
		user-accessible ones) or a text object (its range: a run in error that touches it counts whole - a word the text begins
		inside, an insertion point inside a word): an array of [text, kind] in text order. kind: "misspelled", "repeated",
		"uncapitalized", "uncapitalized sentence", or "unchecked" (text InDesign has not checked, cut to what was asked, one entry
		per story thread). Read-only. Main thread. @return kFailure with why when the object is none of those. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPSpelling_h__
