//========================================================================================
//
//  KIDMCPPlugIns.h - app.kesPlugIns and document.kesPlugInsWithData (2026-11-10, from the capability catalogue: B-10
//  and B-76) - what "this document needs a plug-in that is missing" is about, readable before the alert.
//
//  app.kesPlugIns: every plug-in InDesign knows of (IPlugInList on the session - SDK sample diagnosticlog reads it so):
//    [[name, version, file, state, company, why], ...]. state is KesPlugInState.LOADED, or why not - NOT_FOR_THIS_PRODUCT,
//    NOT_FOR_THIS_FEATURE_SET, FAILED or NOT_LOADED; why is what InDesign says of it ("" when nothing). (Until 2026-11-16 the
//    state was a word, "failed", and InDesign's words followed it after ": " - five values a row.)
//    MEASURED (a probe, InDesign 21.0.2): 258 plug-ins, 253 loaded; the five not loaded are InCopy's and the Middle East's
//    (LoadFailed answers true for them, with no error string). Adobe's own have no company; a third party's has (the
//    PluginVersion resource's). IsStandardComponent answered false for every one, Adobe's included - it is not used.
//
//  document.kesPlugInsWithData: the plug-ins that wrote into the document (IContentMgr, through the document's
//    IContentMgrAccess): [[name, version, missing, importance, company], ...]. missing: the plug-in is not running here.
//    importance: KesPlugInImportance.CRITICAL (InDesign will not open the document without it), DEFAULT_VALUE (it warns) or
//    IGNORE (ITagRegistry::TagPriority; words until 2026-11-16). The member is named "default" in KIDMCP.fr - InDesign gives a
//    script an enumerator called "default" as DEFAULT_VALUE (measured 2026-11-16, ExtendScript and Python alike). version is the plug-in's data format in the document, not the plug-in's own.
//    MEASURED: a new document names 49, none missing, all "default".
//
//  document.kesObjectCounts (2026-11-21, capability catalogue B-265):
//    every kind of object the document's database holds, those the DOM never shows too (InDesign's inner objects,
//    what another plug-in - or a missing one - left): [[class, classId, count, plugIn, missing], ...], the most first. Walked with
//    IDataBase::NewUIDIterator and GetClass alone: no object is made. class is the boss's name (KIDMCPClassNames; "0x" and its
//    number for one the table lacks); plugIn the class's owner as the document's content manager records it (IContentMgr::
//    GetPluginForClass, GetPluginInfo - kesPlugInsWithData's names), else as the object model has it (IClassInfo::
//    GetOwnerComponent, IPlugInList's name), "" when neither knows; missing is the content manager's word that the plug-in is not
//    running here.
//    MEASURED (2026-11-21, InDesign 21.0.2, a probe - a new document holding a
//    text frame and a rectangle): 280 objects of 78 classes. The content manager named the owner of 77 - not of itself,
//    kContentMgrBoss - the object model of all 78, the same plug-in and the same name where both did. The walk took 0.11 ms.
//  document.kesListObjects([kind][, includeDeleted]): those objects one by one, [[id, class, plugIn], ...] by id - of one class (its
//    name or number) or one plug-in (its name), or every one. includeDeleted: the objects deleted but still held (for undo) too,
//    with class and plugIn "": a deleted UID's class is not kept - GetClass answers kInvalidClass for it (measured, as
//    IDataBase.h says; UndeleteUID takes the class from its caller). At most kMaxObjectRows rows. IDS, NO OBJECTS OF THE DOM: an
//    inner story handed to a script crashes InDesign when its table's cells are read
//    (why kmcpInternalStories was taken out on 2026-11-07); a page item's id finds it (pageItems.itemByID).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPPlugIns_h__
#define __KIDMCPPlugIns_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID (a typedef - not to be declared as a class)

#include <string>

class IScript;
class IScriptRequestData;
class ScriptData;

namespace KIDMCPPlugIns
{
	/** app.kesPlugIns. */
	void All(ScriptData& out);

	/** document.kesPlugInsWithData. False, with why, when the document's content manager cannot be had. */
	bool WithData(IScript* document, ScriptData& out, std::string& why);

	/** The most rows document.kesListObjects gives a script (ExtendScript is slow with large arrays:
		100,000 rows took 22 s). */
	const size_t kMaxObjectRows = 20000;

	/** document.kesObjectCounts. False, with why, when the document's database or content manager cannot be had. */
	bool ObjectCounts(IScript* document, ScriptData& out, std::string& why);

	/** document.kesListObjects([kind][, includeDeleted]): its arguments read from data, its rows given back on it. Not kSuccess, with
		why, for what it refuses: a kind no class or plug-in is called, more than kMaxObjectRows rows. */
	ErrorCode ListObjects(const ScriptID& methodID, IScriptRequestData* data, IScript* document, std::string& why);
}

#endif // __KIDMCPPlugIns_h__

// End, KIDMCPPlugIns.h.
