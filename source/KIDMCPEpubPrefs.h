//========================================================================================
//
//  KIDMCPEpubPrefs.h - document.kesEpubCoverAltText / kesEpubPageBreakSource / kesEpubPageBreakSourceText (2026-11-10, from
//  the capability catalogue: B-254) - three settings of the EPUB export that the scripting DOM has no name for
//  (document.epubExportPreferences holds the others): the cover picture's alternative text, and where the page breaks of the
//  print edition come from - what an accessible EPUB says of itself.
//
//  WHERE: IEPubExportPrefs on the document's workspace (IDocument::GetDocWorkSpace). Read there; written through
//    kSetEBookExportPrefsCmdBoss - its own IEPubExportPrefs a Copy of the workspace's with the one value changed, its item
//    list the workspace.
//  THAT COMMAND ALSO CARRIES IID_IEPUBEXPORTPREFS_2 / _3 / _4, of types the SDK has no header for (
//    taken as IEPubExportPrefs and called, InDesign crashed). THEY ARE NOT TOUCHED.
//    MEASURED BEFORE THIS WAS WRITTEN (a probe, InDesign 21.0.2):
//    with 64 of a document's EPUB and HTML export preferences set away from their defaults (reflowable, fixed layout, HTML),
//    the three written through the command, all 118 values the DOM reads were as before - leaving the other three interfaces
//    as the command makes them resets nothing.
//  A new document: the alternative text "", the source not set (kPageBreakSourceInvalid), its text "".
//
//========================================================================================

#pragma once
#ifndef __KIDMCPEpubPrefs_h__
#define __KIDMCPEpubPrefs_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPEpubPrefs
{
	/** One of the three on a Document, read or written. The source is "none", "isbn" or "other", and "" while it is not set. */
	ErrorCode Access(const ScriptID& propID, IScriptRequestData* data, IScript* document, std::string& why);
}

#endif // __KIDMCPEpubPrefs_h__

// End, KIDMCPEpubPrefs.h.
