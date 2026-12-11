//========================================================================================
//
//  KIDMCPXRefState.h - crossReferenceSource.kesOutOfDate / kesDestinationState / kesUpdatedContents (2026-11-07, from the
//  capability catalogue, B-208): whether a cross-reference is out of date, where its destination stands, and
//  what update() would write - read without updating. The DOM's CrossReferenceSource has update() and no state (21.0, every
//  member): a script can only update and compare, which changes the document.
//
//  MEASURED BEFORE IT WAS WRITTEN (a probe, xref, InDesign 21.0.2):
//    Right after the destination's text changed, IXRefInfoData::IsOutOfDate() still said 0 and NeedStatusCheck() 1 - InDesign
//    had not looked yet (its Hyperlinks panel looks when idle). CheckXRefStatus() then gave out of date 1, need check 0 -
//    and it did NOT mark a saved document modified, nor add an undo step (a saved document, its destination changed and saved
//    again: modified false and the same undoName after the call). So the state is read as InDesign's own: checked first when
//    it needs a check.
//    GetXRefSourceContent() gave the paragraph's new text ("NEW Destination heading"), and for a page-number format an empty
//    text with one page-number place - filled here with the page string IHyperlinkUtils::GetXRefPageString gives ("2").
//
//========================================================================================

#pragma once
#ifndef __KIDMCPXRefState_h__
#define __KIDMCPXRefState_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPXRefState
{
	/** kesOutOfDate (true when update() would change it - InDesign's own verdict on the text, the Hyperlinks panel's warning, a
		missing destination - and a page or chapter number the source shows that the destination's would replace: InDesign notices a
		moved page only when idle), kesDestinationState ("ok", "missing", "hiddenLayer", "hiddenCondition", "hiddenItem",
		"masterPage", "pasteboard", "overset", "deleted", "note", "otherLocation") or kesUpdatedContents (the text update() would
		write, its page and chapter numbers as they would read; empty for a destination in another document) - read-only. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why);
}

#endif // __KIDMCPXRefState_h__

// End, KIDMCPXRefState.h.
