//========================================================================================
//
//  KIDMCPMasterOverride.h - pageItem.kesOverride(page) (2026-11-07 - UserVoice 38904757 "Bug When Overriding
//  Master Page Items: Unexpected Shift of Master Page Objects"). A master
//  page item overridden onto a page the way InDesign's own UI does it: where the master shows it.
//
//  MEASURED FIRST (2026-11-07, InDesign 21.0.2, a probe):
//   - the DOM's pageItem.override(page) lands off by the page's masterPageTransform's translation, the opposite way (a facing
//     document made in Letter and turned A4: page 3 translates 16.72, -24.94 pt - the item came 5.9 mm left and 8.8 mm down);
//     plain A4, portrait turned landscape and one page resized have no translation and no shift;
//   - InDesign's own Pages panel menu "Override All Master Page Items" (ActionID 6164) puts it at the master's place;
//   - IMasterSpreadUtils::OverrideMasterPageItem lands where the DOM's does (the DOM's way, it seems); the command
//     CreateOverrideMasterPageItemsCmd builds for the page - the menu's - cut to the one item, lands where the menu does;
//   - that command's GetItemList() is nil (->Length() on it took InDesign down - the probe's fault).
//  The DOM's edges, measured the same night and kept: overridden already, a group's child, allowOverrides false, a page another
//  master draws - refused; a hidden or a locked layer's item - overridden; a threaded frame - overridden alone.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPMasterOverride_h__
#define __KIDMCPMasterOverride_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPMasterOverride
{
	/** pageItem.kesOverride(page): the master item overridden onto the page by InDesign's own Override All command, cut to this
		item - the new page item returned. Main thread; one command (one undo step).
		@return kInvalidParameterError / kFailure with why when it is refused (see the header's edges). */
	ErrorCode Override(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPMasterOverride_h__
