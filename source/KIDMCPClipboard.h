//========================================================================================
//
//  KIDMCPClipboard.h
//
//  The clipboard kept whole and given back - the clipboard tool (2026-10-28, proposal 5 of another plug-in's Help window run
//  of 10-26: a test that copied and compared kept the person's clipboard with PowerShell's Get-Clipboard, which holds text
//  only - a run that began from a picture could not put it back, and the person's clipboard was left holding Help's text).
//
//  WHY HERE AND NOT IN A SCRIPT: ExtendScript has no clipboard of its own beyond copy and paste of a selection, and
//   PowerShell's cmdlets carry text (or a file list) only. Every format the clipboard holds - an InDesign copy's private
//   ones, a picture's DIB - is kept here as bytes and set back.
//  ON THE WORKER, NEVER ON THE MAIN THREAD (2026-10-28): reading a format its owner renders on demand, and emptying the
//   clipboard, both SEND the owner a message and wait. The first build ran on the main thread, and an owner that did not
//   answer - a test script blocked waiting for this very call - held InDesign's main thread for a minute (and the person's
//   clipboard, saved first, was not put back when the stuck run was stopped). Now a stuck owner can hold only the worker,
//   and the owner is asked first (WM_NULL, half a second) - one that does not answer is refused with nothing done.
//   InDesign's own copy is rendered by its main thread when asked from here - while that thread is free.
//  WHAT IS SAID, NOT WHAT IS IN IT: format names and sizes - the person's clipboard may hold anything, and an answer is
//   logged and passed around. The one exception is action=read_text, which a caller asks for by name (a test reading
//   back what it copied).
//  set_text PUTS TEXT ON IT (for a test that pastes), and is refused while nothing is saved - so this tool never loses
//   the person's clipboard by itself. (A copy in InDesign still replaces it unasked: save first.) Two ways, the two paths
//   a paste into InDesign takes: from=indesign (the default) as InDesign's own copy, the official way - InDesign's
//   clipboard controller on the main thread (KIDMCPClipboardInDesign); from=another_app owned by nobody, set here - what
//   a copy in another program gives, and owned by no program of a test's that might stop answering.
//  peek (KIDMCPClipboardInDesign, the official half) says what InDesign would paste - its own copy or what came from
//   outside it, as its clipboard controller (IClipboardController) holds it.
//  NOT KEPT: formats that are GDI objects rather than memory (a bitmap handle - Windows makes it again from the DIB -, a
//   palette, an old metafile picture, owner display); an enhanced metafile is kept as its bits. What was not kept is named.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPClipboard_h__
#define __KIDMCPClipboard_h__

#include <string>

namespace KIDMCPClipboard
{
	/** status (what is on the clipboard now, and how many saves are kept) | read_text (its text, asked for by name) |
		set_text (text: nil for every other action - refused when given to one) | save (pushes, four deep) | restore (puts
		the newest save back and drops it) | forget. THE WORKER - never the main thread (see above).
		@return false when the action was refused or failed (out says why). */
	bool Run(const std::string& action, const std::string* text, std::string& out);

	/** Where a call is answered (2026-10-28): peek and set_text from=indesign (the default) need InDesign's clipboard
		controller on the main thread (KIDMCPClipboardInDesign, through clipboard_step); everything else here, by Run.
		The worker's checks come first either way - the arguments, set_text's saved-first rule, and whether the
		clipboard's owner answers (a copy empties the clipboard, which sends the owner a message; on the main thread a
		stuck owner would hold InDesign). THE WORKER.
		@param from nil when not given. @param out OUT the refusal, when kRefused. */
	enum Route { kRefused, kHere, kMainThread };
	Route Plan(const std::string& action, const std::string* text, const std::string* from, std::string& out);

	/** The main thread's answer finished here: set_text says how many saves stand below it. THE WORKER. */
	std::string AfterMainThread(const std::string& action, const std::string& answer);

	/** app.kesClipboardText, read (2026-11-06): ExtendScript
		has no clipboard of its own, and UXP's navigator.clipboard never answered from a script (measured). The text in full,
		UTF-8; outHadText false (and outUtf8 empty) when the clipboard holds no text.
		ON THE MAIN THREAD - a script's request - which the tool's actions keep away from: the owner is asked first
		(OwnerAnswers - WM_NULL, half a second; InDesign's own window answers at once, being this thread's), and one that
		does not answer is refused, nothing read.
		@return false (and why) when the clipboard could not be read. */
	bool ScriptReadText(std::string& outUtf8, bool& outHadText, std::string& why);

	/** app.kesClipboardText, set (2026-11-06): the person's clipboard replaced by this text, as a copy replaces it - and,
		unlike the tool's set_text, without a save first: it is what the script asked for. Owned by nobody once done (the
		window that set it is destroyed), so nothing of KIDMCP's stands as an owner that may stop answering. The main thread
		and the owner asked first, as ScriptReadText.
		@return false (and why) when it was not set - the clipboard as it was, or EMPTY when Windows refused the text after
			it was emptied (why says which). */
	bool ScriptSetText(const std::string& utf8, std::string& why);

	/** (2026-12-15, KIDMCPPasteGuard) What is on the clipboard now is one a call that came through the door may have: InDesign's
		own copy (the owner is a window of this process), or what this plug-in put there last - a text it set, or a save that was
		one of those when it was saved, restored. The one question app.kesClipboardText and a paste both ask. Any thread; asks
		nothing of the owner. */
	bool DoorMayHaveText();

	/** Drops a kept clipboard - at shutdown (a static container is emptied before the DLL goes). */
	void Shutdown();
}

#endif // __KIDMCPClipboard_h__
