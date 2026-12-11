//========================================================================================
//
//  KIDMCPLayoutWindowsDom.h - a layout window split, and a document's layout windows in the order opened, as the DOM (2026-11-03,
//  after KohakuExtendScript's isSplitLayoutViewShown, toggleSplitLayout and queryNthLayout):
//    layoutWindow.kesSplit           - true while the window is split (Window > Arrange > Split Window); set it to split or join
//    document.kesLayoutWindow(n)     - the n-th layout window in the order they were opened, from 0
//  and one the UserVoice Scripting category asks for (2026-11-05):
//    document.kesSelectedPages       - the pages selected in the Pages panel (37102387); set it to select them (2026-11-10)
//    document.kesSelectedLinks       - the links selected in the Links panel (2026-11-06)
//  (Two more asked for there needed nothing new: 45381406 "LayoutWindow to get and set view bounds" -
//   kesViewOrigin is the rectangle's top-left and kesViewCenter its centre - the corner across is 2 x centre - origin - and
//   zoomPercentage with kesViewCenter sets it; 41013220 "...also need a displayedPage field" - activePage follows the view in
//   21.0.2 (measured: a scroll by kesViewCenter and three PageDown keys both took it from page 1 to page 3). A kmcpViewBounds and a
//   kmcpVisiblePages written for them on the same morning were taken out.)
//  WHY THE SECOND ONE: the DOM's document.layoutWindows[n] puts the active window first, then the front of each tab group, then
//   the rest - the order changed when another document came to the front (measured 2026-11-03: A's [:2, :1] became [:1, :2]), and a
//   script cannot sort them back (a LayoutWindow has no id property). IPresentationList keeps the order opened.
//  The windows are the UI half's (IKIDMCPUiReader::SplitView / QueryLayoutWindowInOrder); this file reads the request and writes
//  the answer.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPLayoutWindowsDom_h__
#define __KIDMCPLayoutWindowsDom_h__

#include "ScriptData.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPLayoutWindowsDom
{
	/** layoutWindow.kesSplit, read and written. kInvalidParameterError / kFailure with `why`. */
	ErrorCode AccessSplit(IScriptRequestData* data, IScript* script, std::string& why);

	/** document.kesLayoutWindow(n), the window appended. kInvalidParameterError with `why` for an n it does not have. */
	ErrorCode LayoutWindowInOrder(IScriptRequestData* data, IScript* script, std::string& why);

	/** document.kesSelectedPages (2026-11-05, UserVoice 37102387 "More Scripting Control over Panels, MenuItems,
		MouseEvents/Selections"): read, the pages selected in the Pages panel while it shows this document, [] otherwise
		(IKIDMCPUiReader::PagesPanelSelection); written (2026-11-10), an array of this document's pages - its own or a parent
		spread's - selected there (SelectPagesInPanel) - this document in front. */
	ErrorCode SelectedPages(IScriptRequestData* data, IScript* script, std::string& why);

	/** document.kesSelectedLinks (2026-11-06 - asked in 2009 and 2024, "there's no method in the scripting API"): read, the links
		selected in the Links panel while it shows this document, in the panel's order, [] otherwise (IKIDMCPUiReader::LinksPanelSelection);
		written, an array of this document's links selected there (SelectLinksInPanel) - this document in front. */
	ErrorCode SelectedLinks(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPLayoutWindowsDom_h__

// End, KIDMCPLayoutWindowsDom.h.
