//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - model half
//
//  THE WORDS OF AN ALERT - in English, whatever language InDesign's interface speaks.
//
//  ENGLISH ONLY (2026-10-12): every alert either half raises speaks English, as do the
//    menus, the answers, and it goes on
//    Adobe Exchange. Until then an alert's lead-in was switched to Japanese on a Japanese UI (KIDMCPJa
//    here, KIDMCPUIJa in the UI half's KIDMCPUILoc.h - both gone), so one dialog spoke two languages:
//    a Japanese lead-in over the English detail the model half writes.
//  Text() STAYS THE ONE DOOR an alert's words go through, used by both halves (the UI project has this
//    folder on its include path): finished text, marked untranslatable, so InDesign never looks it up in
//    a string table. (There is no Japanese table either: the LocaleIndex points every locale at the enUS
//    one - KIDMCPUI.fr.)
//  This file is ASCII on purpose (no BOM needed). And the tools' answers must stay ASCII besides: they
//    travel to an MCP client, and a non-ASCII byte in that path becomes '?' at run time with no
//    compiler warning.
//
//  ONE EXCEPTION (2026-11-24): the few alerts a new user acts on first speak Japanese on a Japanese UI - each
//    alert WHOLE in one language, so the mixed dialog that ENGLISH ONLY removed does not come back. The Japanese
//    is passed alongside the English at the call site (Text(english, japanese) below).
//
//========================================================================================

#ifndef __KIDMCPLoc_h__
#define __KIDMCPLoc_h__

#include <string>

#include "LocaleSetting.h"
#include "PMLocaleIds.h"
#include "PMString.h"

namespace KIDMCPLoc
{
	/** An alert's words: the English literal as finished text (marked untranslatable). */
	inline PMString Text(const char* english)
	{
		PMString s;
		s.SetCString(english);
		s.SetTranslatable(kFalse);
		return s;
	}

	/** Is InDesign's interface Japanese? */
	inline bool JapaneseUI()
	{
		return LocaleSetting::GetLocale().GetUserInterfaceId() == k_jaJP;
	}

	/** The Japanese on a Japanese UI, the English otherwise - finished text (marked untranslatable). Only for the
	    exception above: the caller's file is UTF-8 with BOM, so its u"..." literals are read as written. */
	inline PMString Text(const char* english, const char16_t* japanese)
	{
		if (!JapaneseUI())
			return Text(english);
		PMString s;
		s.SetXString(reinterpret_cast<const UTF16TextChar*>(japanese),
			static_cast<int32>(std::char_traits<char16_t>::length(japanese)));
		s.SetTranslatable(kFalse);
		return s;
	}
}

#endif // __KIDMCPLoc_h__

// End, KIDMCPLoc.h.
