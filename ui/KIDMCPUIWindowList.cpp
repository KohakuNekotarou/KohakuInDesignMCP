//========================================================================================
//
//  KIDMCPUIWindowList.cpp - KIDMCPUIWindowList.h: how many times InDesign's window list holds a dialog's window.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IApplication.h"
#include "IControlView.h"
#include "IDialog.h"
#include "ISession.h"
#include "IWindow.h"
#include "IWindowList.h"			// the application's list of its windows

// Project includes:
#include "KIDMCPUIWindowList.h"

namespace
{
	/** Whether a window the list holds now is the window of the dialog whose panel is itsPanel - or a dialog's window with no
		panel now, taken for its own (left alone). Asked only of an entry the list holds - a window InDesign keeps. */
	bool IsDialogWindowOf(IWindow* entry, const WidgetID& itsPanel)
	{
		InterfacePtr<IDialog> dialog(entry, UseDefaultIID());
		if (dialog == nil)
			return false;		// not a dialog's window
		IControlView* const panel = dialog->GetDialogPanel();
		return panel == nil || panel->GetWidgetID() == itsPanel;
	}
}

int32 KIDMCPUIWindowList::TimesListed(const IWindow* window, const WidgetID& itsPanel, bool* another)
{
	if (another != nullptr)
		*another = false;
	if (window == nil)
		return 0;
	ISession* const session = GetExecutionContextSession();
	InterfacePtr<IApplication> application(session != nil ? session->QueryApplication() : nil);
	InterfacePtr<IWindowList> windows(application, IID_IWINDOWLIST);
	if (windows == nil)
		return -1;
	int32 n = 0;
	const int32 count = windows->WindowCount();
	for (int32 i = 0; i < count; ++i)
	{
		IWindow* const entry = windows->GetNthWindow(i);
		if (entry == nil || entry != window)
			continue;		// compared only: an entry is called once it is the kept pointer's address
		if (IsDialogWindowOf(entry, itsPanel))
			++n;
		else if (another != nullptr)
			*another = true;
	}
	return n;
}

// End, KIDMCPUIWindowList.cpp.
