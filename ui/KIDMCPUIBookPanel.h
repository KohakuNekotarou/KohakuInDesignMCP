//========================================================================================
//
//  KIDMCPUIBookPanel.h - InDesign's Book panel READ, for app.kesFrontBook and book.kesSelectedBookContents (2026-11-02) -
//  and WRITTEN, the front tab and the chapters selected (2026-11-10).
//
//  another plug-in's code, the same walk (it searches the documents selected in the Book panel and remembers where the
//  panel stood): InDesign makes one book panel per open book and registers each with IPanelMgr, numbered at run time, so
//  the panels are found by walking the panel manager and recognised by the class a live one has (IBookUIUtils::
//  QueryActiveBookPanel) - never by a name or a number. UI half, main thread.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPUIBookPanel_h__
#define __KIDMCPUIBookPanel_h__

#include "IDFile.h"
#include "UIDRef.h"

#include <string>
#include <vector>

class IControlView;

namespace KIDMCPUIBookPanel
{
	/** The file of the book whose tab is in front in the Book panel - decided on the panel's container, which only the front
		tab has visible (another plug-in measured: every book panel reports itself visible). false: no book panel in front. */
	bool FrontBookFile(IDFile& outFile);

	/** The rows selected in the Book panel that shows this book, in front or not: their BookContent UIDs and the panel's row
		count. false: no book panel shows it, or its data could not be read. */
	bool BookSelection(const IDFile& bookFile, std::vector<UID>& outContents, int32& outTotal);

	/** The Book panel that shows the book of this file name ("bookA.indb" - what the scripting Panel of a book's panel is named:
		measured 2026-11-02, the panel list's names do not hold it), not AddRef'd; nil when none does. */
	IControlView* PanelOfBookNamed(const std::string& fileName);

	// ---- WRITTEN (2026-11-10, app.kesFrontBook and book.kesSelectedBookContents set) - as a person's click does it.

	/** That book's tab brought to the front of its palette (IPanelMgr::ShowPanelByWidgetID - its Window-menu item's way), then
		read back as FrontBookFile reads it. Refused in a column folded into icons: the Window menu opens the icon's drawer there,
		where FrontBookFile reads no front tab. false (and why) when it is not in front after. */
	bool BringToFront(const IDFile& bookFile, std::string& why);

	/** Those chapters selected in the Book panel that shows the book, its tab in front (a tab behind another has no chapter list
		built - measured) - its chapter list's own controller (IListBoxController::SetSelected, told as a click's change is), each
		one's row its place in the book (IBookContentMgr::GetContentIndex); none given, DeselectAll. Read back with BookSelection:
		false (and why) when the tab is not in front, or the panel holds other chapters after. */
	bool Select(const IDFile& bookFile, const std::vector<UID>& contents, std::string& why);
}

#endif // __KIDMCPUIBookPanel_h__

// End, KIDMCPUIBookPanel.h.
