//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCPUI) - startup/shutdown service for the UI half.
//
//  At shutdown it takes down what the command log's dialog put up - its timer, its pointer hook, its window's procedure, each a
//  raw pointer into this DLL (KIDMCPUILogDialog.h). It starts and stops the record of the person's recent actions
//  (KIDMCPUIRepeat.h - app.kesWatchActions, both editions).
//
//  ***** THIS IS THE UI HALF'S SERVICE, AND kLazyStartupShutdownProviderImpl IS RIGHT HERE. *****
//  The model half (KIDMCPStartupShutdown.cpp) says kCMainThreadStartupShutdownProviderImpl instead,
//  because a startup/shutdown boss in a MODEL plug-in is called on the startup and shutdown of
//  every background thread as well. A UI plug-in is never loaded on one, so the plain lazy
//  provider is right here.
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IStartupShutdownService.h"

// General includes:
#include "CPMUnknown.h"

// Project includes:
#include "KIDMCPUIID.h"
#include "KIDMCPUILogDialog.h"		// the command log's timer, pointer hook and window procedure - taken down at shutdown (2026-11-08)
#include "KIDMCPUIRepeat.h"			// the person's recent actions (2026-11-17): the watch and its observer, when the switch was left on

/** Implements IStartupShutdownService for the UI half of Kohaku MCP for Adobe InDesign. */
class KIDMCPUIStartupShutdown : public CPMUnknown<IStartupShutdownService>
{
public:
	KIDMCPUIStartupShutdown(IPMUnknown* boss) : CPMUnknown<IStartupShutdownService>(boss) {}
	virtual ~KIDMCPUIStartupShutdown() {}

	/** The record of the person's recent actions, when app.kesWatchActions was left on; the command log's dialog puts up what
		it needs when it opens. */
	virtual void Startup()
	{
		KIDMCPUIRepeat::Startup();			// every action's watch - only when app.kesWatchActions was left on
	}

	/** Takes down what was put up: each is a raw pointer into this DLL, which must not outlive the plug-in. */
	virtual void Shutdown()
	{
		KIDMCPUILogDialog::Shutdown();		// the command log's timer, its pointer hook, its window's procedure
		KIDMCPUIRepeat::Shutdown();			// the recent actions' timers and observer (the watch went at PalettesClosing)
	}
};

/* CREATE_PMINTERFACE
   Binds the C++ implementation class onto its ImplementationID.
*/
CREATE_PMINTERFACE(KIDMCPUIStartupShutdown, kKIDMCPUIStartupShutdownImpl)

// End, KIDMCPUIStartupShutdown.cpp.
