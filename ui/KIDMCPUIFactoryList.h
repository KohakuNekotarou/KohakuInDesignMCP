REGISTER_PMINTERFACE(KIDMCPUIStartupShutdown, kKIDMCPUIStartupShutdownImpl)
REGISTER_PMINTERFACE(KIDMCPUIActionQuery, kKIDMCPUIActionQueryImpl)
REGISTER_PMINTERFACE(KIDMCPUIWindowQuery, kKIDMCPUIWindowQueryImpl)
REGISTER_PMINTERFACE(KIDMCPUIUiReader, kKIDMCPUIUiReaderImpl)
// The click events' watcher (2026-12-11, KIDMCPUIClicks.cpp) - its own startup service, so both editions.
REGISTER_PMINTERFACE(KIDMCPUIClickWatch, kKIDMCPUIClickWatchImpl)
REGISTER_PMINTERFACE(KIDMCPUIClickStartup, kKIDMCPUIClickStartupImpl)
// InDesign's own window (2026-12-11, KIDMCPUIMainWindow.cpp) - its place over a restart, so both editions.
REGISTER_PMINTERFACE(KIDMCPUIMainWindowServiceProvider, kKIDMCPUIMainWindowServiceProviderImpl)
REGISTER_PMINTERFACE(KIDMCPUIMainWindowService, kKIDMCPUIMainWindowServiceImpl)
REGISTER_PMINTERFACE(KIDMCPUIMainWindowStartup, kKIDMCPUIMainWindowStartupImpl)
REGISTER_PMINTERFACE(KIDMCPUILogDialogObserver, kKIDMCPUILogDialogObserverImpl)		// the command log's dialog (2026-11-08)
REGISTER_PMINTERFACE(KIDMCPUILogRowsEH, kKIDMCPUILogRowsEHImpl)		// ...and its rows' wheel
REGISTER_PMINTERFACE(KIDMCPUIRepeatWatch, kKIDMCPUIRepeatWatchImpl)		// the person's recent actions (2026-11-17): every action's post-notify
REGISTER_PMINTERFACE(KIDMCPUIRepeatPaletteServiceProvider, kKIDMCPUIRepeatPaletteServiceProviderImpl)	// ...the watch taken back before the palettes close (2026-12-13)
REGISTER_PMINTERFACE(KIDMCPUIRepeatPaletteService, kKIDMCPUIRepeatPaletteServiceImpl)
REGISTER_PMINTERFACE(KIDMCPUIRepeatObserver, kKIDMCPUIRepeatObserverImpl)	// ...and the session's observer of a style applied
