//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  KIDMCPScriptStop.h - the window a PERSON stops a runaway script with (2026-11-05).
//
//  WHY IT EXISTS. While a script holds InDesign's main thread nothing of InDesign's answers - no menu, no click, no key
//   (measured 2026-11-05: a real Esc during a loop the Scripts panel ran did nothing, and the loop ran its 20 s). A person
//   whose script never ends can only end InDesign, and loses what was unsaved. The client has cancel_script; a person has had
//   nothing since the busy progress bar went on 2026-09-10 (KIDMCPUIMenuBar.cpp, NoteBusyWait: "it has to be something that
//   does not depend on the queue being pumped, and that is not another bar"). This is that something: a window of this
//   plug-in's OWN thread, which the held main thread cannot hold.
//   Why (2026-11-05): with the ExtendScript Toolkit gone, things that make scripts easier for the people
//   who use them - people who may never have used AI, so it has to work with nothing set up and the HTTP door closed.
//
//  WHAT STOPS THE SCRIPT IS cancel_script's ROAD (KIDMCPCrossing::RequestCancel), measured 2026-11-05 on scripts the Scripts
//   panel ran (engine "main"): a busy loop, and one whose work sits in a try that swallows every error, both ended within 2 s
//   of the request; the script's catch did not run and no alert came. One left alone ran its 20,001 ms (the control).
//
//  WHEN IT STANDS: a script has run kShowAfterMs, the main thread takes no posted message (a script's own alert or dialog
//   pumps one, so a script waiting on its dialog shows nothing - measured the same day), and no dialog holds the person.
//   A script one of this server's own calls runs gets it later, past ten seconds (cancel_script is the client's road, and a
//   window over every test would be in the way - but a call that runs long leaves the person at the machine with nothing
//   to stop it by: 2026-11-14, a benchmark held InDesign for three minutes while a person watched). It says
//   "(a script run through KIDMCP)" for its name.
//   The window's button stops it; so does the KEY the person gave "Stop the Running Script" in Edit > Keyboard Shortcuts
//   (the person chooses it - none ships; a key with no Ctrl, Alt or Shift is pressed twice).
//  THE KEY IS TAKEN FROM WINDOWS (RegisterHotKey) only while the window stands, InDesign is in front and no dialog holds the
//   person - so the press never waits in InDesign's queue to run another shortcut once the script has stopped (a key
//   InDesign also uses, Escape among them, is safe this way). Read from InDesign's own reading
//   (IKIDMCPUiReader::StopScriptKeys, through the crossing's survey), so what the dialog shows is what works.
//
//  THE WINDOW IS NEVER INDESIGN'S: no owner on another thread (a cross-thread owner joins the two threads' input, and the
//   held main thread would then hold this window too), never activated (WS_EX_NOACTIVATE, and its button is painted rather
//   than a control that would take the focus), and owned by a hidden window of its own thread so that .NET's
//   Process.MainWindowHandle never takes it for InDesign's main window (KIDMCPTitle's lesson, 2026-10-29).
//  ITS NAME IS PAINTED (2026-11-06): "KIDMCP", small, above the button. The window's title says whose it
//   is, but a WS_POPUP shows no title - a person saw a Stop InDesign itself does not have, and nothing said where it came from.
//
//========================================================================================

#ifndef __KIDMCPScriptStop_h__
#define __KIDMCPScriptStop_h__

#include <string>

namespace KIDMCPScriptStop
{
	/** A script begins: kBeforeRunScriptSignalResponderService (KIDMCPDocWatch). Counts, wakes the window's thread (started
		here the first time) and returns at once. Any thread. */
	void ScriptBegins();

	/** A script ends: kAfterRunScriptSignalResponderService. The window goes when the outermost one has ended. Any thread. */
	void ScriptEnds();

	/** What runs, told by a runner the window cannot ask - Python's (KIDMCPPythonLang.cpp): while a Python script runs the
		main thread takes no sent message, so the question "what runs?" is never answered. The script's file name ("" for a
		script given as text) and the language's name, told after the script began (its kBeforeRunScript signal counted it)
		and kept until that script ends. Nothing is told while no script is counted. Any thread. */
	void Tell(const std::string& name, const std::string& engine);

	/** One line for ping, or empty when no window stands: what it says, and the screen point its button is pressed at - the
		way a test presses it, and the way the client knows a person can see it. Never needs the main thread. */
	std::string Status();

	/** The model half's shutdown: the window and its thread go, and nothing starts them again. */
	void Shutdown();

	/** (2026-11-05) Is this the stop window? By its class - this plug-in's own name. Any thread. FOR click_widget's AIM
		(KIDMCPClick::TopLevelAt): it passes over a top-level window with no child as a floating panel's shadow, and this window
		has none (its button is painted) - measured: a press aimed at its button was refused as COVERED by InDesign's main window,
		while a real click on the same point stopped the script. */
	bool IsStopWindow(void* hwnd);
}

#endif // __KIDMCPScriptStop_h__
