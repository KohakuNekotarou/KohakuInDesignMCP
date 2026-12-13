REGISTER_PMINTERFACE(KIDMCPUIStartupShutdown, kKIDMCPUIStartupShutdownImpl)
REGISTER_PMINTERFACE(KIDMCPUIActionQuery, kKIDMCPUIActionQueryImpl)
REGISTER_PMINTERFACE(KIDMCPUIWindowQuery, kKIDMCPUIWindowQueryImpl)
REGISTER_PMINTERFACE(KIDMCPUIUiReader, kKIDMCPUIUiReaderImpl)
// The click events' watcher (2026-12-11, KIDMCPUIClicks.cpp) - its own startup service, so both editions.
REGISTER_PMINTERFACE(KIDMCPUIClickWatch, kKIDMCPUIClickWatchImpl)
REGISTER_PMINTERFACE(KIDMCPUIClickStartup, kKIDMCPUIClickStartupImpl)
REGISTER_PMINTERFACE(KIDMCPUILogDialogObserver, kKIDMCPUILogDialogObserverImpl)		// the command log's dialog (2026-11-08)
REGISTER_PMINTERFACE(KIDMCPUILogRowsEH, kKIDMCPUILogRowsEHImpl)		// ...and its rows' wheel
