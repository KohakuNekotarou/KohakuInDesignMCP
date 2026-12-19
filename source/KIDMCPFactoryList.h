//========================================================================================
//
//  Kohaku MCP for Adobe InDesign (model half): the implementation factory list.
//
//  A LINE ADDED HERE RE-RUNS THE RESOURCE COMPILER BY ITSELF: both copies of the vcxproj list this
//  file in the .fr's AdditionalInputs. (Without that the compiler looks at the .fr's timestamp only,
//  a new REGISTER_PMINTERFACE alone leaves the built resource stale, and the symptom is
//  ::CreateObject returning nil with a clean build and no warning at all.)
//
//========================================================================================
REGISTER_PMINTERFACE(KIDMCPStartupShutdown, kKIDMCPStartupShutdownImpl)
REGISTER_PMINTERFACE(KIDMCPScriptProvider, kKIDMCPScriptProviderImpl)
REGISTER_PMINTERFACE(KIDMCPCmdWatchImpl, kKIDMCPCmdWatchImpl)
REGISTER_PMINTERFACE(KIDMCPDocWatchServiceProvider, kKIDMCPDocWatchServiceProviderImpl)
REGISTER_PMINTERFACE(KIDMCPDocWatchResponder, kKIDMCPDocWatchResponderImpl)
REGISTER_PMINTERFACE(KIDMCPClickControlImpl, kKIDMCPClickControlImpl)	// the click events' door for the UI half (2026-12-11) - both editions
REGISTER_PMINTERFACE(KIDMCPRepeatControlImpl, kKIDMCPRepeatControlImpl)	// Repeat Last Action's model half (2026-11-17)
REGISTER_PMINTERFACE(KIDMCPLogReader, kKIDMCPLogReaderImpl)		// the command log, for the UI half's dialog (2026-11-08)
// A text_focus mark's text focus (2026-10-28, KIDMCPTextFocus.cpp) - a snapshot view interface.
REGISTER_PMINTERFACE(KIDMCPTextFocusImpl, kKIDMCPTextFocusImpl)
// A keep store's controller (2026-10-28, KIDMCPKeep.cpp).
REGISTER_PMINTERFACE(KIDMCPKeepStoreController, kKIDMCPKeepStoreImpl)
// Caption Setup in the DOM (2026-11-01, KIDMCPCaptionPrefs.cpp).
REGISTER_PMINTERFACE(KIDMCPCaptionPrefsProvider, kKIDMCPCaptionPrefsProviderImpl)
REGISTER_PMINTERFACE(KIDMCPCaptionLinesProvider, kKIDMCPCaptionLinesProviderImpl)
REGISTER_PMINTERFACE(KIDMCPCaptionLineScript, kKIDMCPCaptionLineScriptImpl)
REGISTER_PMINTERFACE(KIDMCPSetCaptionPrefsCmd, kKIDMCPSetCaptionPrefsCmdImpl)
// A date text variable's Japanese era calendar (2026-11-03, KIDMCPDomGaps.cpp).
REGISTER_PMINTERFACE(KIDMCPSetEmperorDateCmd, kKIDMCPSetEmperorDateCmdImpl)
// A placed Photoshop file's applied layer comp (2026-11-08, KIDMCPLayerComps.cpp).
REGISTER_PMINTERFACE(KIDMCPSetLayerCompCmd, kKIDMCPSetLayerCompCmdImpl)
REGISTER_PMINTERFACE(KIDMCPSetPathTextEndsCmd, kKIDMCPSetPathTextEndsCmdImpl)
// Python as a scripting language (2026-11-13, KIDMCPPythonLang.cpp): its script manager, its engine, its runner.
REGISTER_PMINTERFACE(KIDMCPPythonManager, kKIDMCPPythonManagerImpl)
REGISTER_PMINTERFACE(KIDMCPPythonEngine, kKIDMCPPythonEngineImpl)
REGISTER_PMINTERFACE(KIDMCPPythonRunner, kKIDMCPPythonRunnerImpl)
// ... and a function of a Python script's as InDesign holds one (2026-11-14): IScriptCoreFunctor.
REGISTER_PMINTERFACE(KIDMCPPythonFunctor, kKIDMCPPythonFunctorImpl)
// A font's measures in the DOM (2026-11-01, KIDMCPFontMetrics.cpp).
REGISTER_PMINTERFACE(KIDMCPFontMetricsProvider, kKIDMCPFontMetricsProviderImpl)
// kesAfterTextChange (2026-11-03, KIDMCPTextEvents.cpp): the document's observer and the edits' recorder.
REGISTER_PMINTERFACE(KIDMCPTextEventsObserver, kKIDMCPTextEventsObserverImpl)
REGISTER_PMINTERFACE(KIDMCPCommandEventsObserver, kKIDMCPCommandEventsObserverImpl)	// kesAfterCommand (2026-11-09)
REGISTER_PMINTERFACE(KIDMCPHistoryObserver, kKIDMCPHistoryObserverImpl)	// ... its undo and redo (2026-11-16)
REGISTER_PMINTERFACE(KIDMCPCommandJobFunctor, kKIDMCPCommandJobFunctorImpl)	// ... and kesOnCommand's jobs (2026-11-16)
REGISTER_PMINTERFACE(KIDMCPTextEditRecorder, kKIDMCPTextEditRecorderImpl)
// What InDesign skipped reading an IDML or a snippet (2026-12-17, KIDMCPImportProblems.cpp): the INX manager's error handler.
REGISTER_PMINTERFACE(KIDMCPINXErrorHandler, kKIDMCPINXErrorHandlerImpl)
