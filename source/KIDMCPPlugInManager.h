//========================================================================================
//
//  KIDMCPPlugInManager.h - what each plug-in does, read from inside InDesign without taking it out (2026-11-25), and
//  whether InDesign loads it at its next start. Nothing here changes a plug-in or a file: PluginConfig.txt, which says what
//  InDesign leaves out, is a text file, and a script that wants a plug-in left out writes the line itself.
//
//  app.kesPlugInList: every plug-in there is - [[name, file, kind, nextStart, loadedNow, summary], ...]. Made of
//    InDesign's own list (IPlugInList), the files on disk (InDesign's Plug-Ins and Required folders, and each =Path folder of
//    PluginConfig.txt) and PluginConfig.txt's =Exclude lines: a plug-in left out is in none of InDesign's lists (measured
//    2026-11-25), so the file and the disk are what keep it listed. kind (KesPlugInKind) is read from the file: .rpln REQUIRED,
//    .apln ADOBE, .pln OTHER, KIDMCP's own two THIS; anything else (ObjectModel.dll) REQUIRED.
//  app.kesPlugInDetails(name): one plug-in's [[what, words], ...] - "classes", "menu" and "panel" (the UI half's - the model
//    half drives no UI: IKIDMCPActionQuery::UiByPlugIn), "script" (what it defines and provides of the DOM), "document data"
//    (what it adds to other plug-ins' bosses that is kept - written into documents or InDesign's settings), "service" (by name,
//    and in plain English for the common ones - kid_service_name / kid_service_words: a Release InDesign names none), "needs",
//    "needed by", "not loaded".
//  THE FILE IS FOUND AS INDESIGN FINDS IT: FileUtils::GetAppRoamingDataFolder (where InDesign Defaults is). A TEST BUILD reads
//    the fault switch plugcfg-path (KIDMCPDiag.h) first: the regress suite plugins-manage points every read at a copy.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPPlugInManager_h__
#define __KIDMCPPlugInManager_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;
class ScriptData;

namespace KIDMCPPlugInManager
{
	/** app.kesPlugInList. */
	void List(ScriptData& out);

	/** app.kesPlugInDetails(name): its argument read from data, its rows given back on it. Not kSuccess, with why, for a name no
		plug-in has. */
	ErrorCode Details(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPPlugInManager_h__

// End, KIDMCPPlugInManager.h.
