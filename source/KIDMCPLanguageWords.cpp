//========================================================================================
//
//  KIDMCPLanguageWords.cpp - language.kesIsWordCorrect / kesSpellingSuggestions / kesSynonyms / kesAntonyms / kesHyphenate:
//  see KIDMCPLanguageWords.h for why and what was measured.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IK2ServiceProvider.h"
#include "IK2ServiceRegistry.h"
#include "ILanguage.h"
#include "ILinguisticMgr.h"				// the spelling and thesaurus services of a language
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISession.h"
#include "ISpellingService.h"			// Spell - correct or not, and the alternatives
#include "IThesaurusService.h"			// GetSynonyms / GetAntonyms
#include "IHyphenationService.h"		// Hyphenate - where a word breaks
#include "IHyphenatedWord.h"
#include "TextCharBuffer.h"
#include "LinguisticID.h"				// kLinguisticManagerService / IID_ILINGUISTICMGR
#include "PersistUtils.h"				// ::GetUIDRef
#include "ScriptData.h"
#include "WideString.h"

#include "KIDMCPLanguageWords.h"
#include "KIDMCPScriptingDefs.h"

#include <algorithm>
#include <vector>

namespace
{
/** The linguistic manager, AddRef'ed - reached as SDK sample chlinguistic does. */
ILinguisticMgr* QueryLinguisticMgr()
{
	InterfacePtr<IK2ServiceRegistry> registry(GetExecutionContextSession(), UseDefaultIID());
	if (registry == nil)
		return nil;
	InterfacePtr<IK2ServiceProvider> service(registry->QueryDefaultServiceProvider(kLinguisticManagerService));
	if (service == nil)
		return nil;
	return static_cast<ILinguisticMgr*>(service->QueryInterface(IID_ILINGUISTICMGR));
}

ScriptData ListOf(const WideStringList& words)
{
	ScriptListData list;
	for (size_t i = 0; i < words.size(); ++i)
		list.push_back(ScriptData(words[i]));
	return ScriptData(list);
}
}	// anonymous namespace


ErrorCode KIDMCPLanguageWords::Ask(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<ILanguage> asked(::GetUIDRef(script), UseDefaultIID());
	if (asked == nil)
	{
		why = "this is not a language (text.appliedLanguage, app.languagesWithVendors[n])";
		return kInvalidParameterError;
	}
	ScriptData wordData;
	PMString wordText;
	if (data->ExtractRequestData(p_KIDMCPWord, wordData) != kSuccess || wordData.GetPMString(wordText) != kSuccess || wordText.IsEmpty())
	{
		why = "give the word to ask, as a string";
		return kInvalidParameterError;
	}
	InterfacePtr<ILinguisticMgr> linguistics(QueryLinguisticMgr());
	if (linguistics == nil)
	{
		why = "InDesign's linguistic manager could not be had";
		return kFailure;
	}
	// The linguistic manager's own language of the same ID (the probe asked its services with these); the object itself when it
	// has none.
	InterfacePtr<ILanguage> known(linguistics->QueryLanguageByID(asked->GetLanguageID()));
	const ILanguage* const language = (known != nil) ? known.get() : asked.get();
	const std::string name(language->GetLanguageName().GetUTF8String().c_str());
	const WideString word(wordText);

	ScriptData out;
	const int32 asking = methodID.Get();
	if (asking == e_KIDMCPIsWordCorrect || asking == e_KIDMCPSpellingSuggestions)
	{
		InterfacePtr<ISpellingService> spelling(linguistics->QuerySpellingService(language));
		if (spelling == nil)
		{
			why = "InDesign has no spelling dictionary for " + name;
			return kFailure;
		}
		// Whether it is right: IsCorrect, which looks for no alternatives - Spell finds them all for a word spelled wrong (the
		// header), and a script asking word by word would pay for that each time.
		bool16 endsWithPeriod = kFalse;
		if (asking == e_KIDMCPIsWordCorrect)
			out.SetBoolean(spelling->IsCorrect(word, &endsWithPeriod) == ISpellingService::kCorrect ? kTrue : kFalse);
		else
		{
			WideStringList alternatives;
			(void)spelling->Spell(word, &alternatives, &endsWithPeriod);		// none for a word spelled right
			out = ListOf(alternatives);
		}
	}
	else if (asking == e_KIDMCPHyphenate)
	{
		// Where the language's hyphenation breaks the word - its dictionary, the user dictionary and the hyphenation exceptions,
		// and its algorithm for a word no dictionary has (kLinguisticService_Algorithm: all four) - with no minimum before or after
		// a break: a paragraph's Hyphenate After First / Before Last are its own to apply. A point is the index of the character
		// before the break ("ser-vice" gives 2 - IHyphenatedWord.h); a hyphen the word holds already is not doubled.
		InterfacePtr<IHyphenationService> hyphenation(linguistics->QueryHyphenationService(language));
		if (hyphenation == nil)
		{
			why = "InDesign has no hyphenation for " + name;
			return kFailure;
		}
		InterfacePtr<IHyphenatedWord> hyphenated(hyphenation->Hyphenate(TextCharBuffer(word), kLinguisticService_Algorithm));
		// The word as it was asked - its capitals kept - unless the hyphenation's own copy of it is another length (a spelling change
		// at a break: the header says the linguistic systems may translate characters), whose points are that copy's.
		WideString result = word;
		if (hyphenated != nil && hyphenated->GetWord().CharCount() != word.CharCount())
			result = hyphenated->GetWord();
		if (hyphenated != nil)
		{
			std::vector<int32> breaks;
			for (int32 n = 0; n < hyphenated->GetPointCount(); ++n)
				breaks.push_back(hyphenated->GetIndexOfPoint(n) + 1);
			std::sort(breaks.begin(), breaks.end());
			WideString built;
			const int32 count = result.CharCount();
			size_t k = 0;
			for (int32 i = 0; i < count; ++i)
			{
				built.Append(result[i]);
				const int32 next = i + 1;
				while (k < breaks.size() && breaks[k] < next)
					++k;
				if (k < breaks.size() && breaks[k] == next && next < count && result[i].GetValue() != 0x2D && result[next].GetValue() != 0x2D)
					built.Append(UTF32TextChar(0x2D));
			}
			result = built;
		}
		out.SetWideString(result);
	}
	else
	{
		InterfacePtr<IThesaurusService> thesaurus(linguistics->QueryThesaurusService(language));
		if (thesaurus == nil)
		{
			why = "InDesign has no thesaurus for " + name;
			return kFailure;
		}
		WideStringList words;
		if (asking == e_KIDMCPSynonyms)
			(void)thesaurus->GetSynonyms(wordText, words);		// false = none: the empty list says it
		else
			(void)thesaurus->GetAntonyms(wordText, words);
		out = ListOf(words);
	}
	data->AppendReturnData(script, methodID, out);
	return kSuccess;
}

// End, KIDMCPLanguageWords.cpp.
