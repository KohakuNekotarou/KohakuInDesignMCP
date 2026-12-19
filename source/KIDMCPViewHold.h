//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - an export through the door opens nothing afterwards.
//
//  WHY (2026-12-18, the destructive test's P1-48): a script that came through the door set
//   app.pdfExportPreferences.viewPDF = true and exported a PDF, and InDesign opened it in the PC's PDF viewer - a
//   browser started, outside InDesign (KIDMCPOutside.h: a script that came through the door stays inside InDesign). The
//   person's own "View PDF after Exporting" does the same to every PDF a client exports, unasked.
//  WHAT, while KIDMCPOutside::HeldBack():
//   - A PDF: the workspace's view after export (IPDFPostProcessPrefs) is turned off with InDesign's own command - as the
//     export dialog's checkbox does - at the START OF EVERY CALL (Call) when it is on, and put back once the call is over
//     and no held export is still on its way (an asynchronous one outlives its call: paired by the file it writes, given
//     up on after 30 minutes). A script of the call turning it on is kept off until then (the command watcher), and what
//     a script sets is what it goes back to. The hold's command leaves no step of its own on the application's undo
//     history (kAutoUndo) - else every call would read as a change of the defaults.
//     WHY THE WHOLE CALL (measured 2026-12-18, 21.6.1): the export reads the setting BEFORE its before-export signal and
//      its command - turned off at the signal, read back off inside the call, the viewer still started with the file;
//      the export command's own IPDFExportPrefs said not to launch one, and it carries no IPDFPostProcessPrefs.
//   - An interactive PDF: its export command carries its own IInteractivePDFExportPrefs, turned off on the command
//     in front of it (the command watcher) - the person's setting is not touched at all.
//   Each held export is counted, and the next answer says so (Since).
//  THE SIGNALS: both on the main thread, synchronous and asynchronous; the format is "Adobe PDF" for the one and
//   "Adobe PDF (Print)" for the other (customconditionaltext).
//  A SCRIPT OF A CALL READS IT OFF while it is held: app.pdfExportPreferences.viewPDF is false inside the call even when
//   the person has it on.
//  NOT MEASURED YET:
//   - EPUB and HTML (viewDocumentAfterExport, the document's own) and XML (viewAfterExport): not held - whether a
//     script's export of them opens another program is still to be measured;
//   - an export whose end never comes: the setting is put back 30 minutes after its start (PutBack) - none has been seen.
//
//========================================================================================
#ifndef __KIDMCPViewHold_h__
#define __KIDMCPViewHold_h__

#include <string>

class ICommand;

namespace KIDMCPViewHold
{
	/** The before-export signal (KIDMCPDocWatch), with the signal's format and file: a PDF a held call exports is counted
		and kept on its way until it ends - too late to turn anything off (the export has read the setting). Main thread;
		never throws. */
	void BeforeExport(const std::string& format, const std::string& file);

	/** The after- and failed-export signals (KIDMCPDocWatch): the held export writing that file is no longer on its way - and
		with no call running and none on its way, the setting is put back. Paired by the file, not counted: an export that
		began before the hold ends unheld. Main thread; never throws. */
	void ExportEnded(const std::string& format, const std::string& file);

	/** The command watcher, in front of every command on the main thread (KIDMCPCmdWatch): an interactive PDF's export
		command is told not to open what it writes, and a script's own setting of the PDF's view after export is kept
		as the value to put back - turned off on the command while a call runs. Reads the command's own data only - nothing of a document. Never throws. */
	void BeforeCommand(ICommand* cmd);

	/** A tools/call on the main thread. HandleToolsCall holds one inside its KIDMCPBetweenCalls::Call, so what the end
		puts back is part of how the call leaves InDesign's settings. The outermost one's start turns the PDF's view after
		export off (and first puts back a setting an export that ended after the last call still held); its end puts a held
		setting back when no held export is still on its way. */
	class Call
	{
	public:
		Call();
		~Call();
	private:
		Call(const Call&);
		Call& operator=(const Call&);
	};

	/** What was held since the previous answer that said it - said once, at the end of an answer. Any thread. */
	void Since(std::string& text);
}

#endif // __KIDMCPViewHold_h__
