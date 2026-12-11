//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  KIDMCPMiniSave.h - how often InDesign writes a document's recovery data (its mini-save), read and set (2026-11-08 -
//  capability catalogue B-259): the interval InDesign works by, which neither the Preferences dialog nor the DOM offers.
//    document.kesMiniSaveInterval - this document's, in milliseconds: IDataBase::GetMiniSaveInterval. Set through
//        kSetDocMiniSavePrefsCmdBoss, which moves the document's preference (IDocMiniSavePrefs on its workspace) and the
//        database's interval together - one undo step of the document.
//    app.kesMiniSaveInterval - the application's default (IDocMiniSavePrefs on the session's workspace), what a document made
//        from now on starts with. Set through the same command with no document.
//  MEASURED BEFORE IT WAS WRITTEN (a probe, 2026-11-08 - the SDK has no example and the two headers no
//   comment): a new document and the default both 60000 (one minute); the command's data allows 0 to 300000 (five minutes) -
//   GetMinInterval / GetMaxInterval - and the command refuses more with kFailure, changing nothing; the default set to 90000, the
//   next new document began at 90000. 0 is taken (the database says 0 after it); whether InDesign then writes no recovery data at
//   all was not measured.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPMiniSave_h__
#define __KIDMCPMiniSave_h__

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPMiniSave
{
	/** document / app.kesMiniSaveInterval, read or written (whole milliseconds). @return kInvalidParameterError, with why, for
		a value the command does not allow (why names the range); kFailure, with why, when InDesign's own parts cannot be had. */
	ErrorCode Access(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPMiniSave_h__

// End, KIDMCPMiniSave.h.
