//========================================================================================
//
//  KIDMCPLanguageWords.h - language.kesIsWordCorrect(word) / kesSpellingSuggestions(word) / kesSynonyms(word) /
//  kesAntonyms(word) (2026-11-07, from the capability catalogue, B-249 and B-250) and kesHyphenate(word) (2026-11-08 - where
//  the language's hyphenation breaks the word: IHyphenationService::Hyphenate, all four of its sources): any word - one the
//  document does not hold too - asked of the language's own spelling dictionary and thesaurus. A script has neither ask
//  (21.0: SpellPreference, UserDictionary, AutoCorrectTable and the vendors' names alone); text.appliedLanguage and
//  app.languagesWithVendors give the language to ask.
//
//  ON THE LANGUAGE, NOT ON app WITH A LANGUAGE ARGUMENT: text.appliedLanguage.kesSpellingSuggestions(word) asks the language the
//    text is set in, and nothing has to be spelled - a language's name is translated (app.languagesWithVendors[n].name is the
//    user interface's) while its untranslatedName is not.
//
//  MEASURED BEFORE IT WAS WRITTEN (a probe, InDesign 21.0.2):
//    ILinguisticMgr (kLinguisticManagerService) knows 66 languages; English: USA's spelling service gave "teh" incorrect with 12
//    alternatives (the, th, eh, tech...); its thesaurus (InCopy's panel's, answering in InDesign) gave "happy" 10 synonyms (glad,
//    cheerful, sunny...) and 1 antonym. A language with no service of the kind answers nil.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPLanguageWords_h__
#define __KIDMCPLanguageWords_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPLanguageWords
{
	/** One of the five on the Language or LanguageWithVendors script is called on: kesIsWordCorrect - Boolean;
		kesSpellingSuggestions / kesSynonyms / kesAntonyms - an array of strings (empty when there are none); kesHyphenate - the
		word with a hyphen at each break. A language with no spelling dictionary (or thesaurus, or hyphenation) is refused in
		words. */
	ErrorCode Ask(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPLanguageWords_h__

// End, KIDMCPLanguageWords.h.
