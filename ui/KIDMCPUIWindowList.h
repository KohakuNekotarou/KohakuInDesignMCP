//========================================================================================
//
//  KIDMCPUIWindowList.h - how many times InDesign's window list holds one of this plug-in's modeless dialogs' windows.
//
//  WHY IT IS ASKED (2026-11-17, measured): each CreateNewDialog of a cached dialog that is not followed by its window being
//  shown puts the window in the application's window list once more, and a window the list holds twice is one no close takes
//  away - and one InDesign ended on at quit. So a modeless dialog of this plug-in's asks this, with the window kept from its last
//  CreateNewDialog, before the next one (KIDMCPUILogDialog::Open; in the MCP edition the Last Action windows too).
//  (2026-12-13: taken out of KIDMCPUIRepeatWindow.cpp, so the command log's dialog has it in both editions.)
//
//========================================================================================

#pragma once
#ifndef __KIDMCPUIWindowList_h__
#define __KIDMCPUIWindowList_h__

class IWindow;

namespace KIDMCPUIWindowList
{
	/** How many times InDesign's window list holds this window now as the window of the dialog whose panel is itsPanel: 1 for
		an open dialog, 0 for a closed one - more for one put in it over itself; -1 when there is no list.
		A KEPT POINTER MAY BE ANOTHER WINDOW'S ONCE ITS OWN ENDED (2026-11-18, measured): the pointer kept from a dialog's last
		CreateNewDialog compared equal to another dialog's window, which had taken its freed address. So the kept pointer is never
		called: a list entry equal to it is asked whose window it is, and one that is another window's sets *another (when given)
		and is not counted - the caller forgets the pointer. Main thread. */
	int32 TimesListed(const IWindow* window, const WidgetID& itsPanel, bool* another);
}

#endif // __KIDMCPUIWindowList_h__
