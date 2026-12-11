//========================================================================================
//
//  KIDMCPLabels.h - object.kesLabels (2026-11-05, UserVoice 32098792 "Script Label Manager": "a window like the Links panel that
//  lists every script label in a document"). Every label an object holds, as [key, value] pairs: the Script Label panel's own
//  (key "Label" - what .label reads and writes) and each one insertLabel(key, value) put there.
//
//  WHY A SCRIPT CANNOT: extractLabel(key) answers for a key it is given, and nothing in the DOM lists the keys (the type library
//   of 21.0 has label, insertLabel and extractLabel and no fourth). The keys are there to read - every scripting object is an
//   IScriptLabel (IScript.h:41, "class IScript : public IScriptLabel") and GetTags() is all of them (CScript.cpp:207) - and the DOM
//   hands them over only to INX: CScriptProvider's RepresentScriptProvider::AccessLabel returns the list of key/value pairs for an
//   INX request and the default label for everyone else (CScriptProvider.cpp:1139-1178). A script's way round is to export a
//   snippet or an IDML and read its <KeyValuePair> elements back.
//  A KEY SET TO "" IS GONE: CScript::SetTag erases an empty value's key (CScript.cpp:180-189) - insertLabel(key, "") removes it.
//  WHERE IT IS (the .fr): on kUIDBasedObjectScriptElement, the base InDesign's own label is on - and, named, on the objects named
//   by an id that are not built on it (measured on the first build, 2026-11-05: undefined on a Document, a Book, a Table, a Cell).
//   A table's and a cell's scripting objects are proxies: a cell's labels are a cell attribute (kCellAttrScriptLabelBoss),
//   a table's its table model's (KIDMCPLabels.cpp, TagsOf).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPLabels_h__
#define __KIDMCPLabels_h__

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPLabels
{
	/** object.kesLabels, read-only: [[key, value], ...] - the panel's own first when the object has one, then the others in the
		order the object keeps them. [] for an object with none. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPLabels_h__

// End, KIDMCPLabels.h.
