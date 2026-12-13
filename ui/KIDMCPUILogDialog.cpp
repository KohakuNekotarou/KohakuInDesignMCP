//========================================================================================
//
//  KIDMCPUILogDialog.cpp - the command log, a modeless dialog (2026-11-08): app.kesShowCommandLog() opens it.
//
//  WHAT IT IS: the commands InDesign runs, flowing past as they run, and what Python scripts printed where no caller reads it -
//  each kind shown or hidden - with a line where Python is typed and run, and a save. In this layout:
//      Show: [x] Commands [x] Output [ ] All commands                  [ ] Translucent
//      <the log, newest at the bottom, following along>
//      Python: [ one line - Enter runs it                                            ]
//      [Pause] [Clear] [Copy] [Save...]                              1,204 / 2,000 lines
//
//  THE LOG ITSELF IS THE MODEL HALF'S (KIDMCPLog - held whether or not this dialog is open, in memory only). This file only reads
//  it, through IKIDMCPLogReader on kSessionBoss - every line, when its generation has moved - and shows the kinds the boxes say.
//  Nothing here writes to the PC but Save..., to the file the person chooses.
//
//  THE ROWS SHOWN ARE ALL THE WIDGETS HOLD (2026-11-08, measured). One multi-line text widget given the whole log each time it
//  moved cost the main thread about 0.7 s a time with 2,000 lines (20 calls: 16.2 s with the dialog open, 2.3 s closed) - the
//  widget lays the whole text out again. So the log is one-line rows (KIDMCPUI.fr) set from the lines in view, and the scroll
//  bar is this file's to drive - the SDK sample cellpanel's shape (TableCellObserver.cpp): the bar's value says which line is
//  in the top row. At the bottom, new lines scroll in; a person who scrolled up is left where they were reading, by the line's
//  NUMBER (IKIDMCPLogReader::Lines' firstSeq), so the oldest lines going does not move what they read.
//
//  THE SHAPES. The dialog: kDialogBoss with this observer standing in for its stock CDialogObserver and calling it (the close
//  box), opened kModeless with Open(nil, kFalse). The boxes and buttons: the SDK sample basicdialog's observer
//  (BscDlgDialogObserver.cpp) - AttachToWidget, and CDialogObserver::Update first. The save: InDesign's ISaveFileDialog.
//
//  FOLLOWING ALONG ON A TIMER, AND ONLY WHILE OPEN: an ICallbackTimer every 300 ms, re-armed the official way - a new one each
//  tick, the fired one released inside its own callback (HTTPAssetLinkResourceHandler.cpp) - not by the callback's return value,
//  which no Adobe code relies on.
//
//  IT GROWS (2026-11-08 - at the fixed width one long line read the same as the next, its head cut where its boilerplate ended).
//  kAllowUserResize gives the window a sizing frame, but a modeless dialog's panel does not follow its window (measured), so the
//  window's procedure is taken: WM_SIZE fits the panel to the client area and the widgets follow by their bindings (KIDMCPUI.fr)
//  - the rows widen, and as many rows show as the rows' panel holds (120 are made). WM_GETMINMAXINFO and WM_WINDOWPOSCHANGING
//  hold the .fr's size as the least. A maximize box, so Windows snaps it (dragged to the top of a screen, maximized; to a side,
//  half of it - PrepareWindow). Where the window stood restored is kept for the session, and the next open goes there
//  (in memory only: this edition writes no file of its own).
//
//  TRANSLUCENT (2026-11-08), on this dialog's own window: the box ticked, WS_EX_LAYERED goes on (the window does not carry it -
//  ours to take off again) and the alpha is 77 - about 30% - while the pointer is elsewhere, 255 while it is on the dialog (in
//  its rectangle, over a window of this process: its own menu or a tooltip counts). The pointer's moves come from a WinEvent hook
//  on this process's cursor (up only while the box is ticked and the window stands), and the timer's tick looks as well: a
//  pointer that leaves straight onto another application's window raises no event in this process. Unticked: opaque, and the
//  style taken off. For the session, as the Show: boxes.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include <windows.h>
#include <shobjidl.h>		// FOS_* - the save dialog's options

#include <algorithm>		// lower_bound - a line by its number
#include <cmath>			// floor / ceil - the wheel's lines
#include <cstdio>			// sprintf_s
#include <string>
#include <vector>

// Interface includes:
#include "IApplication.h"
#include "ICallbackTimer.h"
#include "IControlView.h"
#include "ICounterControlData.h"
#include "IDialog.h"
#include "IEvent.h"					// GetMouseScrollDelta - the wheel over the rows
#include "IDialogMgr.h"
#include "IIdleTask.h"				// kEndOfTime - what a timer's callback returns
#include "IEventHandler.h"			// the line's own handler, against the keyboard's holder (TakeKeyboardForLine)
#include "IKeyBoard.h"				// GetKeyFocus - who holds the keyboard (TakeKeyboardForLine)
#include "IPanelControlData.h"
#include "ISaveFileDialog.h"		// (and DocumentID.h - kSaveFileDialogBoss)
#include "ISession.h"
#include "ISubject.h"
#include "ITextControlData.h"
#include "ITriStateControlData.h"
#include "IWindow.h"				// GetSysWindow - the dialog's platform window (its procedure, its alpha)

// General includes:
#include "CAlert.h"
#include "CDialogObserver.h"
#include "CoreResTypes.h"			// kViewRsrcType
#include "CreateObject.h"			// ::CreateObject / CreateObject2
#include "DVHostedWidgetEH.h"		// the rows panel's event handler - the wheel
#include "DocumentID.h"				// kSaveFileDialogBoss
#include "FileUtils.h"
#include "IDFile.h"
#include "LocaleSetting.h"
#include "PMString.h"
#include "RsrcSpec.h"
#include "ShuksanID.h"				// kCallbackTimerBoss / IID_ICALLBACKTIMER
#include "WidgetID.h"				// IID_IBOOLEANCONTROLDATA, kTrueStateMessage / kFalseStateMessage, kCounterChangeStateMessage

// Project includes:
#include "IKIDMCPLogReader.h"		// the model half's log (its folder is on the include path)
#include "KIDMCPLog.h"				// Kind and kKeep only - the constants; nothing of it is called from this DLL
#include "KIDMCPUIID.h"
#include "KIDMCPUILogDialog.h"
#include "KIDMCPUIWindowList.h"		// TimesListed - opened again only where that is safe (2026-11-17, Open)

namespace
{
	// MAIN THREAD ONLY (UI code), so nothing here is locked.
	IControlView*		gPanel      = nil;	// not owned: the dialog's panel while it is open (AutoAttach / AutoDetach)
	IKIDMCPLogReader*	gReader     = nil;	// owned while the dialog is open: the model half's log
	ICallbackTimer*		gTimer      = nil;	// owned: the next tick (Arm) - a timer holds a pointer into this DLL, so it is let go
	uint64				gGeneration = 0;	//  of when the dialog closes (AutoDetach). gGeneration: the log's, as last shown
	bool				gPaused     = false;
	// What the Show: boxes say - kept for the session, so the dialog opened again shows the kinds it showed.
	bool				gShowCommands = true;
	bool				gShowAll      = false;	// All commands: the inner, nameless and listed ones too (KIDMCPLog::Flag)
	bool				gShowOutput   = true;	// what a script printed where nobody was reading (2026-11-15)
	// The lines last read, every kind: what a box ticked again shows at once, and what Copy and Save... write.
	std::vector<std::string>	gTexts;
	std::vector<int32>			gKinds;
	std::vector<int32>			gFlags;
	uint64						gFirstSeq = 0;	// gTexts[0]'s number (lines are numbered one after another)

	// THE VIEW: the rows of the log's panel (KIDMCPUI.fr - KIDMCPUI_LOG_ROW).
	std::vector<size_t>			gShown;			// indexes into gTexts of the lines the boxes show, oldest first
	int32						gTop     = 0;	// the shown line in the top row
	uint64						gTopSeq  = 0;	// ...and its number - what keeps a person's place while the oldest lines go
	bool						gFollow  = true;	// at the bottom: new lines scroll in
	bool						gSetting = false;	// the scroll bar is being set here, not moved by a person
	bool						gRowsKnown = false;	// gRowText says what the rows hold (not after the dialog opens again)
	std::vector<std::string>	gRowText;		// what each row holds now - a row is set again only when it changes

	// THE WINDOW (2026-11-08): its procedure taken while it stands (the head of this file).
	HWND		gWindow       = nullptr;	// the dialog's platform window - made at each open, destroyed at each close
	WNDPROC		gPreviousProc = nullptr;
	bool		gRestoredKept = false;		// where the window stood this session (screen coordinates), for the next open
	RECT		gRestored     = {};
	bool		gShutDown     = false;		// the UI half is going (KIDMCPUILogDialog::Shutdown): nothing is put up again
	IWindow*	gLogIWindow   = nil;		// (2026-11-17) the dialog's IWindow from the last CreateNewDialog - asked of the window list
											//  before the next one (KIDMCPUILogDialog::Open), called only while the list holds it


	// TRANSLUCENT (2026-11-08): the box for the session, the window WE put WS_EX_LAYERED on, and the pointer's hook.
	bool			gTranslucent = false;
	HWND			gStyled      = nullptr;
	HWINEVENTHOOK	gPointerHook = nullptr;

	// AN EMPTY LINE'S RETURN (2026-12-13, measured with real keys and the keyboard's holder read back): the box tells no
	//  change for Return on an empty line, nor on one typed and taken back to empty - a line of spaces told one - yet it lets
	//  InDesign's keyboard go all the same: the next line's Return did nothing, and a click on the box did not give the
	//  keyboard back. So the Return key itself is watched while the dialog's window stands (LineKeyTaken).
	HHOOK			gLineKeyHook      = nullptr;
	bool			gReturnDownInLine = false;	// a Return went down in the line's Edit and has not come up yet

	const uint32 kTickMs = 300;
	// The least size - KIDMCPUI.fr's frame for the dialog, in panel units - and the rows: 18 high, 19 at the least size (20 where
	// the Show: boxes are one line; 120 are made - a window maximized or snapped to a screen's height fills with rows; taller than
	// 120 rows, the rest stays empty).
	const int	kLeastWidth  = 680;
	const int	kLeastHeight = 464;
	const int	kRowHeight   = 18;
	const int	kLeastRows   = 20;		// the Show: boxes on one line (KIDMCPUI.fr)
	// The faint alpha: about 30%. Never near 0: where a layered
	// window's alpha is 0 the pointer goes through it, and the dialog could not be brought back by the pointer arriving.
	const BYTE	kFaintAlpha  = 77;

	/** One of the dialog's widgets, while it is open. */
	IControlView* Widget(const WidgetID& id)
	{
		InterfacePtr<IPanelControlData> controls(gPanel, UseDefaultIID());
		return (controls != nil) ? controls->FindWidget(id) : nil;
	}

	/** Is line i of a kind the boxes show? A command with any flag (inner, nameless, listed) only with All commands ticked. */
	bool Shown(size_t i)
	{
		switch (gKinds[i])
		{
			case KIDMCPLog::kCommand:	return gShowCommands && (gFlags[i] == 0 || gShowAll);
			case KIDMCPLog::kOutput:	return gShowOutput;
			default:					return false;			// a kind this window does not show
		}
	}

	/** Line i as shown - in the MCP edition a call's line with its script after it while Scripts is ticked. */
	std::string TextOf(size_t i)
	{
		return gTexts[i];
	}

	/** The lines shown, joined by `lineEnd` (none after the last). UTF-8. */
	std::string ShownText(const char* lineEnd)
	{
		std::string all;
		for (size_t i = 0; i < gTexts.size(); ++i)
		{
			if (!Shown(i))
				continue;
			if (!all.empty())
				all += lineEnd;
			all += TextOf(i);
		}
		return all;
	}

	/** 1204 as "1,204". */
	std::string Grouped(size_t n)
	{
		std::string digits = std::to_string(n);
		for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3)
			digits.insert(static_cast<size_t>(i), ",");
		return digits;
	}

	std::wstring Wide(const std::string& utf8)
	{
		if (utf8.empty())
			return std::wstring();
		const int n = ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nil, 0);
		std::wstring out(static_cast<size_t>(n > 0 ? n : 0), L'\0');
		if (n > 0)
			::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &out[0], n);
		return out;
	}

	/** A warning, in English as everything KIDMCP says (KIDMCPLoc.h). */
	void Alert(const std::string& text)
	{
		PMString said;
		said.SetUTF8String(text);
		said.SetTranslatable(kFalse);
		CAlert::WarningAlert(said);
	}

	/** gShown from the lines and the boxes. */
	void Collect()
	{
		gShown.clear();
		gShown.reserve(gTexts.size());
		for (size_t i = 0; i < gTexts.size(); ++i)
		{
			if (Shown(i))
				gShown.push_back(i);
		}
	}

	/** The first shown line numbered `seq` or later - where the top row goes back to when the lines or the boxes changed. */
	int32 ShownAtOrAfter(uint64 seq)
	{
		const size_t wanted = (seq > gFirstSeq) ? static_cast<size_t>(seq - gFirstSeq) : 0;
		return static_cast<int32>(std::lower_bound(gShown.begin(), gShown.end(), wanted) - gShown.begin());
	}

	/** How many rows the rows' panel holds at its height now (2026-11-08 - the window grows): at least one, at most the rows made. */
	int32 RowsInView(IPanelControlData* rows)
	{
		const int32 made = rows->Length();
		InterfacePtr<IControlView> view(rows, UseDefaultIID());
		if (view == nil)
			return (made < kLeastRows) ? made : kLeastRows;
		// 342 / 18 is 19, not 18.999... - the little added keeps a whole row whole.
		int32 fit = static_cast<int32>(std::floor(ToDouble(view->GetFrame().Height()) / kRowHeight + 0.01));
		if (fit < 1)
			fit = 1;
		return (fit > made) ? made : fit;
	}

	/** The rows, from gTop - or from the bottom while following - and the scroll bar to match. Only a row whose line changed is
		set: following along, a new line moves every row; reading, a new line moves none. The rows below the panel's height are
		hidden, and empty: nothing is read from a row the person cannot see. */
	void RenderRows()
	{
		InterfacePtr<IPanelControlData> rows(Widget(kKIDMCPUILogTextWidgetID), UseDefaultIID());
		if (rows == nil)
			return;
		const int32 made = rows->Length();
		const int32 count = RowsInView(rows);
		const int32 total = static_cast<int32>(gShown.size());
		const int32 most = (total > count) ? total - count : 0;
		if (gFollow || gTop > most)
			gTop = most;
		if (gTop < 0)
			gTop = 0;
		gTopSeq = gFirstSeq + ((gTop < total) ? gShown[static_cast<size_t>(gTop)] : gTexts.size());

		InterfacePtr<ICounterControlData> bar(Widget(kKIDMCPUILogScrollBarWidgetID), UseDefaultIID());
		if (bar != nil)
		{
			gSetting = true;		// what follows is not a person's scroll (Update)
			bar->SetMinimum(0);
			bar->SetMaximum(most);
			bar->SetPageSize(count);
			bar->SetIncrementMultiple(count > 1 ? count - 1 : 1);
			bar->SetValue(gTop, kTrue, kFalse);
			gSetting = false;
		}

		if (!gRowsKnown || gRowText.size() != static_cast<size_t>(made))
		{
			gRowText.assign(static_cast<size_t>(made), std::string());
			gRowsKnown = false;
		}
		for (int32 i = 0; i < made; ++i)
		{
			IControlView* const row = rows->GetWidget(i);
			if (row == nil)
				continue;
			const bool inView = (i < count);
			if ((row->GetVisibleState() != kFalse) != inView)
			{
				if (inView)
					row->ShowView();
				else
					row->HideView();
			}
			const int32 at = gTop + i;
			const std::string want = (inView && at < total) ? TextOf(gShown[static_cast<size_t>(at)]) : std::string();
			if (gRowsKnown && gRowText[static_cast<size_t>(i)] == want)
				continue;
			gRowText[static_cast<size_t>(i)] = want;
			InterfacePtr<ITextControlData> text(row, UseDefaultIID());
			if (text == nil)
				continue;
			PMString line;
			line.SetUTF8String(want);
			line.SetTranslatable(kFalse);
			text->SetString(line, kTrue, kFalse);
		}
		gRowsKnown = true;
	}

	/** A person's wheel over the rows: `rows` lines on (positive, towards the newest) or back (negative). Reaching the bottom, it
		follows again - as the scroll bar does. */
	void ScrollBy(int32 rows)
	{
		InterfacePtr<IPanelControlData> panel(Widget(kKIDMCPUILogTextWidgetID), UseDefaultIID());
		if (panel == nil)
			return;
		const int32 count = RowsInView(panel);
		const int32 total = static_cast<int32>(gShown.size());
		const int32 most = (total > count) ? total - count : 0;
		int32 top = (gFollow ? most : gTop) + rows;
		if (top < 0)
			top = 0;
		if (top > most)
			top = most;
		gTop = top;
		gFollow = (top >= most);
		RenderRows();
	}

	/** The lines the boxes ask for, kept in place while reading, and the count held. */
	void Render()
	{
		Collect();
		if (!gFollow)
			gTop = ShownAtOrAfter(gTopSeq);
		RenderRows();

		InterfacePtr<ITextControlData> count(Widget(kKIDMCPUILogCountWidgetID), UseDefaultIID());
		if (count != nil)
		{
			PMString said;
			said.SetUTF8String(Grouped(gTexts.size()) + " / " + Grouped(KIDMCPLog::kKeep) + " lines");
			said.SetTranslatable(kFalse);
			count->SetString(said, kTrue, kFalse);
		}
	}

	/** Reads the log - every line, when it has moved since it was last shown (always, with `all`) - and shows it. */
	void Refresh(bool all)
	{
		if (gReader == nil || gPanel == nil)
			return;
		std::vector<std::string> texts;
		std::vector<int32> kinds;
		std::vector<int32> flags;
		uint64 firstSeq = 0;
		const uint64 now = gReader->Lines(all ? 0 : gGeneration, texts, kinds, flags, firstSeq);
		if (!all && now == gGeneration)
			return;
		gGeneration = now;
		gTexts.swap(texts);
		gKinds.swap(kinds);
		gFlags.swap(flags);
		gFirstSeq = firstSeq;
		Render();
	}

	// ---- The window: it grows (the head of this file) -------------------------------------------------------------------------

	/** Window pixels per panel unit, read from the panel itself - its box in the window against its frame - so an interface drawn
		larger is followed (1:1 at 100%). */
	double Scale()
	{
		if (gPanel == nil)
			return 1.0;
		const PMRect frame = gPanel->GetFrame();
		const SysRect box = gPanel->GetBBox();
		const double frameWidth = ToDouble(frame.Width());
		const double boxWidth = static_cast<double>(SysRectRight(box) - SysRectLeft(box));
		return (frameWidth > 0.0 && boxWidth > 0.0) ? boxWidth / frameWidth : 1.0;
	}

	/** The least window - the .fr's size - as a window size for this window's frame. No most: maximized or snapped to a screen's
		edge it is as big as Windows makes it. */
	SIZE LeastSize(HWND hwnd)
	{
		const double scale = Scale();
		const DWORD style = static_cast<DWORD>(::GetWindowLongPtrW(hwnd, GWL_STYLE));
		const DWORD exStyle = static_cast<DWORD>(::GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
		// (Not "small": windows.h makes that word a macro.)
		RECT leastRect = { 0, 0, static_cast<LONG>(kLeastWidth * scale + 0.5), static_cast<LONG>(kLeastHeight * scale + 0.5) };
		::AdjustWindowRectEx(&leastRect, style, FALSE, exStyle);
		SIZE least;
		least.cx = leastRect.right - leastRect.left;
		least.cy = leastRect.bottom - leastRect.top;
		return least;
	}

	/** The panel fitted to the window's client area; its widgets follow by their bindings (KIDMCPUI.fr), and as many rows as fit
		are shown. */
	void Fit(HWND hwnd)
	{
		if (gPanel == nil || ::IsIconic(hwnd))
			return;
		const double scale = Scale();
		RECT client = {};
		::GetClientRect(hwnd, &client);
		gPanel->Resize(PMPoint(static_cast<double>(client.right - client.left) / scale,
							   static_cast<double>(client.bottom - client.top) / scale), kTrue);
		RenderRows();
	}

	// ---- Translucent (the head of this file) ----------------------------------------------------------------------------------

	/** Is the pointer on the dialog - in its window's rectangle, over a window of this process (the dialog, or a menu or a tooltip
		it put up over itself)? Measured each time it is asked, never kept. The rectangle first: most
		moves end there, at the cost of a few comparisons; then what is under the pointer, so another application's window over the
		dialog does not count as the dialog. */
	bool PointerOn(HWND target)
	{
		POINT pt;
		if (target == nullptr || !::GetCursorPos(&pt))
			return false;
		RECT rc;
		if (!::GetWindowRect(target, &rc) || !::PtInRect(&rc, pt))
			return false;
		const HWND under = ::WindowFromPoint(pt);
		if (under == nullptr)
			return false;
		const HWND root = ::GetAncestor(under, GA_ROOT);
		if (root == target)
			return true;
		DWORD pid = 0;
		::GetWindowThreadProcessId(root, &pid);
		return pid == ::GetCurrentProcessId();
	}

	/** What the Translucent box says, on the dialog's window. Ticked: WS_EX_LAYERED on (the window does not carry it - ours to take
		off), faint unless the pointer is on the dialog - written only when it differs, as this is asked at every pointer move.
		Unticked: opaque, and our style taken off, told to the window by SetWindowPos's Remarks' flags, and a redraw. */
	void ApplyTranslucency()
	{
		HWND h = gWindow;
		if (h == nullptr || !::IsWindow(h))
			return;
		const LONG_PTR ex = ::GetWindowLongPtrW(h, GWL_EXSTYLE);
		if (!gTranslucent)
		{
			if ((ex & WS_EX_LAYERED) != 0)
				::SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA);
			if (gStyled == h && (ex & WS_EX_LAYERED) != 0)
			{
				::SetWindowLongPtrW(h, GWL_EXSTYLE, ex & ~static_cast<LONG_PTR>(WS_EX_LAYERED));
				::SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
				::RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME | RDW_UPDATENOW);
			}
			gStyled = nullptr;
			return;
		}
		const BYTE want = PointerOn(h) ? 255 : kFaintAlpha;
		if ((ex & WS_EX_LAYERED) == 0)
		{
			// No SetWindowPos on the way on: SetLayeredWindowAttributes commits the style (measured), and a frame change on a
			// window open in front of the person buys nothing.
			::SetWindowLongPtrW(h, GWL_EXSTYLE, ex | WS_EX_LAYERED);
			gStyled = h;
			::SetLayeredWindowAttributes(h, 0, want, LWA_ALPHA);
			return;
		}
		BYTE now = 0;
		DWORD flags = 0;
		if (::GetLayeredWindowAttributes(h, nullptr, &now, &flags) == FALSE || (flags & LWA_ALPHA) == 0 || now != want)
			::SetLayeredWindowAttributes(h, 0, want, LWA_ALPHA);
	}

	/** The pointer moved over one of this process's windows: the alpha looked at. */
	void CALLBACK PointerMoved(HWINEVENTHOOK /*hook*/, DWORD /*event*/, HWND /*hwnd*/, LONG idObject, LONG /*idChild*/,
							   DWORD /*thread*/, DWORD /*time*/)
	{
		if (idObject != OBJID_CURSOR || !gTranslucent || gWindow == nullptr)
			return;
		try
		{
			ApplyTranslucency();
		}
		catch (...)
		{
			// Nothing may leave a hook's callback.
		}
	}

	/** The pointer's hook, up while the box is ticked and the window stands: this process only, nothing injected
		(WINEVENT_OUTOFCONTEXT), the cursor's moves (EVENT_OBJECT_LOCATIONCHANGE with OBJID_CURSOR). Forgotten only when it really
		came down (a hook still up must stay findable). Main thread - the thread that put it up. */
	void SetPointerHook(bool up)
	{
		if (up && gPointerHook == nullptr && !gShutDown)
		{
			gPointerHook = ::SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, nullptr, &PointerMoved,
											 ::GetCurrentProcessId(), 0, WINEVENT_OUTOFCONTEXT);
		}
		else if (!up && gPointerHook != nullptr)
		{
			if (::UnhookWinEvent(gPointerHook))
				gPointerHook = nullptr;
		}
	}

	// THE LINE OF PYTHON KEEPS THE KEYBOARD (2026-11-15, measured with real keys and a trace). An edit box handles its own
	//  Return: it tells the text change - the observer runs the line - and then gives InDesign's keyboard up. What is typed
	//  next still lands in the box, but a second Return does nothing, so every line would need a click first. A handler
	//  pushed on the application's dispatcher does not help: a box's Return never passes it (the arrows reached such a
	//  handler only once the box had let go). So the observer posts this message to the dialog's own window, and the box is
	//  given the keyboard again when it comes: after that Return's handling, before the next key is read (a posted message
	//  goes before input in the queue). No timer. A registered message: the window is InDesign's, and its WM_APP numbers too.
	//  (2026-12-13) The key hook posts it too, as a Return in the line comes up - an empty line's tells no change (LineKeyTaken).
	UINT LineRefocusMessage()
	{
		static const UINT id = ::RegisterWindowMessageW(L"KohakuInDesignMCP.LogLineRefocus");
		return id;
	}

	/** InDesign's keyboard to the line's box again - while the dialog is still the window a person is working in: a keyboard
		taken from wherever they went next would be theirs, stolen. */
	void TakeKeyboardForLine()
	{
		if (gPanel == nil || gWindow == nullptr || ::GetActiveWindow() != gWindow)
			return;
		InterfacePtr<IPanelControlData> controls(gPanel, UseDefaultIID());
		if (controls == nil)
			return;
		// Already the line's (the key hook and the observer can both ask after one Return): nothing given again.
		//  GetKeyFocus hands the holder over without an AddRef (a Get, not a Query) - compared here, kept nowhere.
		InterfacePtr<IEventHandler> lineHandler(controls->FindWidget(kKIDMCPUILogLineWidgetID), UseDefaultIID());
		ISession* const session = GetExecutionContextSession();
		InterfacePtr<IApplication> app(session != nil ? session->QueryApplication() : nil);
		InterfacePtr<IKeyBoard> keyboard(app, UseDefaultIID());
		if (lineHandler != nil && keyboard != nil && keyboard->GetKeyFocus() == lineHandler.get())
			return;
		controls->SetKeyboardFocus(kKIDMCPUILogLineWidgetID);
	}

	/** Is `w` the line's Edit? InDesign's text boxes hold a real Windows Edit, and the line is this dialog's one text box. */
	bool IsLineEdit(HWND w)
	{
		wchar_t cls[8] = { 0 };
		return w != nullptr && gWindow != nullptr && ::IsChild(gWindow, w) != FALSE && ::GetClassNameW(w, cls, 8) != 0
			&& ::lstrcmpiW(cls, L"Edit") == 0;
	}

	/** The line's Return, seen as a key message is taken off this thread's queue - a WH_GETMESSAGE hook: Windows calls it at
		the taking, however InDesign hands the key on (a peek that leaves the message is no taking). Down in the line's Edit,
		it is remembered; up again, LineRefocusMessage is posted - after the key's down and its character, wherever in the
		key the box lets go. A key the IME takes comes as VK_PROCESSKEY, so an Enter that ends a conversion is not counted
		(and TakeKeyboardForLine gives nothing to a line that holds the keyboard). Nothing here throws: nothing may leave a
		hook's callback. */
	LRESULT CALLBACK LineKeyTaken(int code, WPARAM wParam, LPARAM lParam)
	{
		if (code == HC_ACTION && wParam == PM_REMOVE && lParam != 0)
		{
			const MSG* const taken = reinterpret_cast<const MSG*>(lParam);
			if (taken->message == WM_KEYDOWN && taken->wParam == VK_RETURN)
				gReturnDownInLine = IsLineEdit(taken->hwnd);
			else if (taken->message == WM_KEYUP && taken->wParam == VK_RETURN && gReturnDownInLine)
			{
				gReturnDownInLine = false;
				if (gWindow != nullptr && LineRefocusMessage() != 0)
					::PostMessageW(gWindow, LineRefocusMessage(), 0, 0);
			}
		}
		return ::CallNextHookEx(gLineKeyHook, code, wParam, lParam);
	}

	/** The line's key hook, up while the dialog's window stands (PrepareWindow; WM_NCDESTROY and Shutdown take it down) - for
		this thread only, the main thread, the dialog's. Forgotten only when it really came down (a hook still up must stay
		findable). */
	void SetLineKeyHook(bool up)
	{
		if (up && gLineKeyHook == nullptr && !gShutDown)
			gLineKeyHook = ::SetWindowsHookExW(WH_GETMESSAGE, &LineKeyTaken, nullptr, ::GetCurrentThreadId());
		else if (!up && gLineKeyHook != nullptr && ::UnhookWindowsHookEx(gLineKeyHook))
			gLineKeyHook = nullptr;
		if (!up)
			gReturnDownInLine = false;
	}

	/** The dialog's window procedure, taken while it stands (the head of this file). */
	LRESULT CALLBACK LogWindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
	{
		const WNDPROC previous = gPreviousProc;
		if (previous == nullptr)
			return ::DefWindowProcW(hwnd, message, wParam, lParam);		// (never: it is taken only with one to give back)
		if (message == LineRefocusMessage() && message != 0)
		{
			try
			{
				TakeKeyboardForLine();
			}
			catch (...)
			{
			}
			return 0;
		}
		if (message == WM_NCDESTROY)
		{
			// The window goes (another is made at the next open): its procedure given back, and what was ours on it forgotten.
			::SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
			gPreviousProc = nullptr;
			gWindow = nullptr;
			if (gStyled == hwnd)
				gStyled = nullptr;
			SetPointerHook(false);
			SetLineKeyHook(false);
			return ::CallWindowProcW(previous, hwnd, message, wParam, lParam);
		}
		if (message == WM_WINDOWPOSCHANGING && lParam != 0 && !::IsIconic(hwnd))
		{
			// A size set by a program (SetWindowPos) is held to the least too, not only a person's drag (WM_GETMINMAXINFO).
			WINDOWPOS* const pos = reinterpret_cast<WINDOWPOS*>(lParam);
			if ((pos->flags & SWP_NOSIZE) == 0)
			{
				const SIZE least = LeastSize(hwnd);
				if (pos->cx < least.cx)
					pos->cx = least.cx;
				if (pos->cy < least.cy)
					pos->cy = least.cy;
			}
		}
		const LRESULT result = ::CallWindowProcW(previous, hwnd, message, wParam, lParam);
		try
		{
			if (message == WM_GETMINMAXINFO && lParam != 0)
			{
				// Over InDesign's own answer: the least only.
				const SIZE least = LeastSize(hwnd);
				MINMAXINFO* const info = reinterpret_cast<MINMAXINFO*>(lParam);
				info->ptMinTrackSize.x = least.cx;
				info->ptMinTrackSize.y = least.cy;
				return 0;
			}
			if (message == WM_SIZE && wParam != SIZE_MINIMIZED)
				Fit(hwnd);
			// Where it stands, neither minimized nor maximized, is where the next open puts it.
			if ((message == WM_SIZE || message == WM_MOVE) && !::IsIconic(hwnd) && !::IsZoomed(hwnd))
				gRestoredKept = (::GetWindowRect(hwnd, &gRestored) != FALSE);
		}
		catch (...)
		{
			// Out of memory with the rows: nothing to show this time. Nothing may leave a window procedure.
		}
		return result;
	}

	/** The dialog's window, just opened: its procedure taken, put where it stood this session (a new open only), and the
		Translucent box's look on it - after Open(), when the window stands. */
	void PrepareWindow(IDialog* dialog, bool wasOpen)
	{
		if (gShutDown)
			return;
		InterfacePtr<IWindow> window(dialog, IID_IWINDOW);
		HWND hwnd = (window != nil) ? (HWND)window->GetSysWindow() : nullptr;
		if (hwnd == nullptr || !::IsWindow(hwnd))
			return;
		if (gWindow != hwnd)
		{
			gPreviousProc = reinterpret_cast<WNDPROC>(::SetWindowLongPtrW(hwnd, GWLP_WNDPROC,
																		  reinterpret_cast<LONG_PTR>(&LogWindowProc)));
			gWindow = (gPreviousProc != nullptr) ? hwnd : nullptr;
		}
		// SNAPPED TO A SCREEN'S EDGE (2026-11-08).
		//  Windows snaps - dragged to the top, maximized; to a side, half the screen - only a window that can be maximized, and draws
		//  no maximize box on a tool window (measured: InDesign made this one style 0x94cc0000, WS_EX_TOOLWINDOW in 0x180). So the
		//  maximize box goes on and the tool window's style comes off (SetWindowPos's Remarks' flags for a style change). No
		//  minimize box: minimized, a modeless dialog goes to a stub at the screen's bottom left unless it is put on the taskbar -
		//  not wanted for a log.
		{
			const LONG_PTR style = ::GetWindowLongPtrW(hwnd, GWL_STYLE);
			const LONG_PTR exStyle = ::GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
			const LONG_PTR wantStyle = style | WS_MAXIMIZEBOX | WS_THICKFRAME;
			const LONG_PTR wantExStyle = exStyle & ~static_cast<LONG_PTR>(WS_EX_TOOLWINDOW);
			if (wantStyle != style || wantExStyle != exStyle)
			{
				::SetWindowLongPtrW(hwnd, GWL_STYLE, wantStyle);
				::SetWindowLongPtrW(hwnd, GWL_EXSTYLE, wantExStyle);
				::SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
				// The caption is taller now, so the client area smaller: the same size asked again is held to the least
				// (WM_WINDOWPOSCHANGING), and the panel fitted (WM_SIZE).
				RECT now = {};
				if (::GetWindowRect(hwnd, &now))
					::SetWindowPos(hwnd, nullptr, 0, 0, now.right - now.left, now.bottom - now.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
			}
		}
		if (!wasOpen && gRestoredKept && ::MonitorFromRect(&gRestored, MONITOR_DEFAULTTONULL) != nullptr)
			::SetWindowPos(hwnd, nullptr, gRestored.left, gRestored.top, gRestored.right - gRestored.left,
						   gRestored.bottom - gRestored.top, SWP_NOZORDER | SWP_NOACTIVATE);
		else if (gWindow != nullptr)
			Fit(gWindow);		// the panel and the window agree, whatever size the window was made at
		ApplyTranslucency();
		SetPointerHook(gTranslucent && gWindow != nullptr);
		SetLineKeyHook(gWindow != nullptr);
	}

	void StopTimer()
	{
		if (gTimer != nil)
		{
			gTimer->StopTimer();
			gTimer->Release();
			gTimer = nil;
		}
	}

	uint32 Tick(void* refPtr);

	/** The next tick, kTickMs from now: a timer of its own each time (the official re-arming - see the head of this file). */
	void Arm()
	{
		StopTimer();
		if (gShutDown)
			return;		// a timer's callback is a raw pointer into this DLL: none is booked once the UI half is going
		gTimer = static_cast<ICallbackTimer*>(::CreateObject(kCallbackTimerBoss, IID_ICALLBACKTIMER));
		if (gTimer != nil)
			gTimer->StartTimer(Tick, kTickMs, nil);
	}

	/** The timer's callback: what the log gained since the last tick, unless paused - and the next tick, while the dialog is open.
		RETURNS kEndOfTime, ALWAYS: 0 means "again at once" and froze InDesign once (memory icallbacktimer). */
	uint32 Tick(void* /*refPtr*/)
	{
		ICallbackTimer* const fired = gTimer;
		gTimer = nil;		// so Arm below does not stop the one running now
		try
		{
			if (gPanel != nil)
			{
				if (!gPaused)
					Refresh(false);
				// The pointer's hook hears this process's windows only: one that left the dialog straight onto another
				// application's window is seen here, within a tick.
				if (gTranslucent)
					ApplyTranslucency();
				Arm();
			}
		}
		catch (...)
		{
			// Out of memory in a copy of the log: nothing to show this tick. Nothing may leave a callback of InDesign's idle loop.
			if (gPanel != nil && gTimer == nil)
				Arm();
		}
		if (fired != nil)
			fired->Release();		// inside its own callback - the official form (HTTPAssetLinkResourceHandler.cpp)
		return IIdleTask::kEndOfTime;
	}

	void SetBox(const WidgetID& id, bool on)
	{
		InterfacePtr<ITriStateControlData> box(Widget(id), UseDefaultIID());
		if (box != nil)
			box->SetState(on ? ITriStateControlData::kSelected : ITriStateControlData::kUnselected, kTrue, kFalse);
	}

	void SetLabel(const WidgetID& id, const char* key)
	{
		InterfacePtr<ITextControlData> text(Widget(id), UseDefaultIID());
		if (text != nil)
			text->SetString(PMString(key, PMString::kTranslateDuringCall), kTrue, kFalse);
	}

	/** A Windows error in words a person can act on, and its number. */
	std::string ErrorText(DWORD code)
	{
		std::string words;
		switch (code)
		{
			case ERROR_ACCESS_DENIED:		words = "this place may not be written to";				break;
			case ERROR_SHARING_VIOLATION:	words = "another program has the file open";			break;
			case ERROR_PATH_NOT_FOUND:		words = "the folder is not there";						break;
			case ERROR_DISK_FULL:			words = "the disk is full";								break;
			case ERROR_WRITE_PROTECT:		words = "the disk is write-protected";					break;
			default:						words = "Windows refused it";							break;
		}
		return words + " (Windows error " + std::to_string(code) + ")";
	}

	bool WriteFileWhole(const std::wstring& path, const std::string& bytes, std::string& why)
	{
		HANDLE file = ::CreateFileW(path.c_str(), GENERIC_WRITE, 0, nil, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nil);
		if (file == INVALID_HANDLE_VALUE)
		{
			why = ErrorText(::GetLastError());
			return false;
		}
		DWORD written = 0;
		const BOOL ok = ::WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nil);
		const DWORD error = ok ? 0 : ::GetLastError();
		::CloseHandle(file);
		if (ok == FALSE)
		{
			why = ErrorText(error);
			return false;
		}
		if (written != bytes.size())
		{
			why = "not every byte was written";
			return false;
		}
		return true;
	}

	/** "KIDMCP-log-20261108-013005.txt" - the name the save dialog starts with. */
	std::string DefaultName()
	{
		SYSTEMTIME t;
		::GetLocalTime(&t);
		char name[64];
		sprintf_s(name, "KIDMCP-log-%04u%02u%02u-%02u%02u%02u.txt", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
		return name;
	}

	/** Copy: the lines shown, Windows' line ends between them. */
	void CopyShown()
	{
		// (Through the model half, which remembers the text as this plug-in's own - IKIDMCPLogReader::Copy, 2026-11-24.)
		std::string why = "the log cannot be reached";
		if (gReader == nil || gReader->Copy(ShownText("\r\n"), why) != kTrue)
			Alert("The log could not be copied: " + why + ".");
	}

	/** Save...: the lines shown, to the file the person chooses - UTF-8 with a BOM, Windows' line ends. */
	void SaveShown()
	{
		// kDefaultIID is missing on ISaveFileDialog, so the IID is named.
		InterfacePtr<ISaveFileDialog> dialog(::CreateObject2<ISaveFileDialog>(kSaveFileDialogBoss, IID_ISAVEFILEDIALOG));
		if (dialog == nil)
			return;
		PMString type("Text");
		type.SetTranslatable(kFalse);
		PMString extension("txt");
		extension.SetTranslatable(kFalse);
		dialog->AddFileTypeInfo(type, extension);
		// The name ends in .txt (FOS_STRICTFILETYPES), a read-only file is not offered (FOS_NOREADONLYRETURN), and a file there
		// is asked about before it is replaced (FOS_OVERWRITEPROMPT) - this writes.
		dialog->SetAdditionalFOSFlags(FOS_NOREADONLYRETURN | FOS_STRICTFILETYPES | FOS_OVERWRITEPROMPT);
		PMString start;
		start.SetUTF8String(DefaultName());
		start.SetTranslatable(kFalse);
		const IDFile defaultFile(FileUtils::PMStringToSysFile(start));
		IDFile chosen;
		PMString title("Save Log");
		title.SetTranslatable(kFalse);
		// useSystemDefaultDir kTrue: where Windows last saved; no type menu worth showing for one type.
		if (dialog->DoDialog(&defaultFile, &chosen, nil, kTrue, kFalse, &title) == kFalse)
			return;		// cancelled
		PMString path;
		FileUtils::IDFileToPMString(chosen, path);
		const std::string where = path.GetUTF8String();
		std::string bytes;
		bytes += static_cast<char>(0xEF);		// the BOM, so Windows' tools read it as UTF-8
		bytes += static_cast<char>(0xBB);
		bytes += static_cast<char>(0xBF);
		bytes += ShownText("\r\n");
		bytes += "\r\n";
		std::string why;
		if (!WriteFileWhole(Wide(where), bytes, why))
			Alert("The log could not be saved to " + where + ": " + why + ".");
	}
}

/** The log dialog's observer: the Show: boxes, the four buttons, the scroll bar, and the timer while it is open. It stands in for
	the stock CDialogObserver kDialogBoss carries and calls it first in Update (basicdialog's shape) and in AutoAttach /
	AutoDetach - the close box keeps working. */
class KIDMCPUILogDialogObserver : public CDialogObserver
{
public:
	KIDMCPUILogDialogObserver(IPMUnknown* boss) : CDialogObserver(boss) {}
	virtual ~KIDMCPUILogDialogObserver() {}

	virtual void AutoAttach();
	virtual void AutoDetach();
	virtual void Update(const ClassID& theChange, ISubject* theSubject, const PMIID& protocol, void* changedBy);
};

CREATE_PMINTERFACE(KIDMCPUILogDialogObserver, kKIDMCPUILogDialogObserverImpl)

void KIDMCPUILogDialogObserver::AutoAttach()
{
	CDialogObserver::AutoAttach();
	InterfacePtr<IControlView> panel(this, UseDefaultIID());
	gPanel = panel;		// not counted: the dialog's own, for as long as it is open (AutoDetach lets go)

	// The boxes as this session left them - set before attaching, so setting them is not heard as a press.
	SetBox(kKIDMCPUILogCommandsWidgetID, gShowCommands);
	SetBox(kKIDMCPUILogInnerWidgetID, gShowAll);		// the box says All commands since 2026-11-08 (its id kept)
	SetBox(kKIDMCPUILogTranslucentWidgetID, gTranslucent);
	SetBox(kKIDMCPUILogOutputWidgetID, gShowOutput);
	gPaused = false;
	SetLabel(kKIDMCPUILogPauseWidgetID, kKIDMCPUILogPauseKey);
	// Opened, it shows the newest lines (the rows of a cached dialog still hold what they held when it closed).
	gFollow = true;
	gRowsKnown = false;

	InterfacePtr<IPanelControlData> controls(this, UseDefaultIID());
	if (controls != nil)
	{
		AttachToWidget(kKIDMCPUILogCommandsWidgetID, IID_ITRISTATECONTROLDATA, controls);
		AttachToWidget(kKIDMCPUILogInnerWidgetID, IID_ITRISTATECONTROLDATA, controls);
		AttachToWidget(kKIDMCPUILogTranslucentWidgetID, IID_ITRISTATECONTROLDATA, controls);
		AttachToWidget(kKIDMCPUILogOutputWidgetID, IID_ITRISTATECONTROLDATA, controls);
		AttachToWidget(kKIDMCPUILogLineWidgetID, IID_ITEXTCONTROLDATA, controls);		// the line of Python: Enter runs it
		AttachToWidget(kKIDMCPUILogPauseWidgetID, IID_IBOOLEANCONTROLDATA, controls);
		AttachToWidget(kKIDMCPUILogClearWidgetID, IID_IBOOLEANCONTROLDATA, controls);
		AttachToWidget(kKIDMCPUILogCopyWidgetID, IID_IBOOLEANCONTROLDATA, controls);
		AttachToWidget(kKIDMCPUILogSaveWidgetID, IID_IBOOLEANCONTROLDATA, controls);
		AttachToWidget(kKIDMCPUILogScrollBarWidgetID, IID_ICOUNTERCONTROLDATA, controls);	// the person's scroll (cellpanel)
	}

	// The model half's log, on the session (2026-12-13; until then on the door's crossing boss): what ran before the dialog
	// opened is in it (KIDMCPLog.h). Held while the dialog is open (AutoDetach lets go).
	if (gReader == nil)
	{
		InterfacePtr<IKIDMCPLogReader> reader(GetExecutionContextSession(), UseDefaultIID());
		gReader = reader.forget();
	}
	try
	{
		Refresh(true);
	}
	catch (...)
	{
	}
	Arm();
}

void KIDMCPUILogDialogObserver::AutoDetach()
{
	StopTimer();
	SetPointerHook(false);		// the window is closing: nothing to make faint or solid
	InterfacePtr<IPanelControlData> controls(this, UseDefaultIID());
	if (controls != nil)
	{
		DetachFromWidget(kKIDMCPUILogCommandsWidgetID, IID_ITRISTATECONTROLDATA, controls);
		DetachFromWidget(kKIDMCPUILogInnerWidgetID, IID_ITRISTATECONTROLDATA, controls);
		DetachFromWidget(kKIDMCPUILogTranslucentWidgetID, IID_ITRISTATECONTROLDATA, controls);
		DetachFromWidget(kKIDMCPUILogOutputWidgetID, IID_ITRISTATECONTROLDATA, controls);
		DetachFromWidget(kKIDMCPUILogLineWidgetID, IID_ITEXTCONTROLDATA, controls);
		DetachFromWidget(kKIDMCPUILogPauseWidgetID, IID_IBOOLEANCONTROLDATA, controls);
		DetachFromWidget(kKIDMCPUILogClearWidgetID, IID_IBOOLEANCONTROLDATA, controls);
		DetachFromWidget(kKIDMCPUILogCopyWidgetID, IID_IBOOLEANCONTROLDATA, controls);
		DetachFromWidget(kKIDMCPUILogSaveWidgetID, IID_IBOOLEANCONTROLDATA, controls);
		DetachFromWidget(kKIDMCPUILogScrollBarWidgetID, IID_ICOUNTERCONTROLDATA, controls);
	}
	gPanel = nil;
	if (gReader != nil)
	{
		gReader->Release();
		gReader = nil;
	}
	gGeneration = 0;
	gTexts.clear();
	gKinds.clear();
	gFlags.clear();
	gShown.clear();
	gRowText.clear();
	gRowsKnown = false;
	CDialogObserver::AutoDetach();
}

void KIDMCPUILogDialogObserver::Update(const ClassID& theChange, ISubject* theSubject, const PMIID& protocol, void* changedBy)
{
	CDialogObserver::Update(theChange, theSubject, protocol, changedBy);
	InterfacePtr<IControlView> view(theSubject, UseDefaultIID());
	if (view == nil)
		return;
	const WidgetID id = view->GetWidgetID();
	try
	{
		if (protocol == IID_ICOUNTERCONTROLDATA && theChange == kCounterChangeStateMessage && id == kKIDMCPUILogScrollBarWidgetID)
		{
			if (gSetting)
				return;		// RenderRows setting the bar, not a person scrolling
			InterfacePtr<ICounterControlData> bar(theSubject, UseDefaultIID());
			if (bar == nil)
				return;
			// A person's scroll: the line they moved to stays in the top row; at the bottom, new lines scroll in again.
			gTop = bar->GetValue();
			gFollow = (gTop >= bar->GetMaximum());
			RenderRows();
			return;
		}
		if (protocol == IID_ITEXTCONTROLDATA && theChange == kTextChangeStateMessage && id == kKIDMCPUILogLineWidgetID)
		{
			// ONLY ENTER RUNS THE LINE. The box tells a change when Enter is pressed in it AND when it loses the keyboard with
			//  a text typed (a click on another widget, a Tab) - a line run by a click elsewhere would be a surprise that changes
			//  documents. The key's own state says which this is.
			if ((::GetKeyState(VK_RETURN) & 0x8000) == 0)
				return;
			InterfacePtr<ITextControlData> line(theSubject, UseDefaultIID());
			if (line == nil || gReader == nil)
				return;
			std::string typed = line->GetString().GetUTF8String();
			const size_t first = typed.find_first_not_of(" \t\r\n");
			if (first != std::string::npos)
			{
				typed = typed.substr(first, typed.find_last_not_of(" \t\r\n") - first + 1);
				// Emptied for the next line before the line runs (not told: this is no line of the person's).
				PMString none;
				none.SetTranslatable(kFalse);
				line->SetString(none, kTrue, kFalse);
				gReader->RunLine(typed);
				// What it gave is shown at once, at the bottom - paused or not: the person asked for it. (The line may have closed
				// the dialog: then there is nothing to show it in.)
				if (gPanel != nil)
				{
					gFollow = true;
					Refresh(true);
				}
			}
			// The box gives the keyboard up as this Return ends: it is given it again once that is over (LogWindowProc). The key
			// hook asks for the same as the key comes up (LineKeyTaken), for every Return in the line - an empty line's tells no
			// change and never comes here. This one stays for a line whose run opens a loop of its own (an alert): the key can
			// come up inside it, while the line cannot be given the keyboard.
			if (gWindow != nullptr && LineRefocusMessage() != 0)
				::PostMessageW(gWindow, LineRefocusMessage(), 0, 0);
			return;
		}
		if (protocol == IID_ITRISTATECONTROLDATA && (theChange == kTrueStateMessage || theChange == kFalseStateMessage))
		{
			const bool on = (theChange == kTrueStateMessage);
			if (id == kKIDMCPUILogCommandsWidgetID)
				gShowCommands = on;
			else if (id == kKIDMCPUILogInnerWidgetID)
				gShowAll = on;
			else if (id == kKIDMCPUILogOutputWidgetID)
				gShowOutput = on;
			else if (id == kKIDMCPUILogTranslucentWidgetID)
			{
				// The window's look, not the rows': ticked by a person, the pointer is on the dialog - solid until it leaves.
				gTranslucent = on;
				ApplyTranslucency();
				SetPointerHook(gTranslucent && gWindow != nullptr);
				return;
			}
			else
				return;
			Render();		// from the lines already read - a box shows or hides at once, paused or not
			return;
		}
		if (protocol == IID_IBOOLEANCONTROLDATA && theChange == kTrueStateMessage)
		{
			if (id == kKIDMCPUILogPauseWidgetID)
			{
				// The VIEW holds; the log goes on in the model half, and Resume catches up with it.
				gPaused = !gPaused;
				SetLabel(kKIDMCPUILogPauseWidgetID, gPaused ? kKIDMCPUILogResumeKey : kKIDMCPUILogPauseKey);
				if (!gPaused)
					Refresh(false);
			}
			else if (id == kKIDMCPUILogClearWidgetID)
			{
				if (gReader != nil)
					gReader->Clear();		// the log itself, not only the view (the plan's Clear)
				gFollow = true;
				Refresh(true);
			}
			else if (id == kKIDMCPUILogCopyWidgetID)
				CopyShown();
			else if (id == kKIDMCPUILogSaveWidgetID)
				SaveShown();
		}
	}
	catch (...)
	{
		// Out of memory with the log's lines: the press does nothing. Nothing may leave an observer.
	}
}

/** The log's rows panel's event handler (2026-11-08 - measured: the wheel over the rows did nothing, and it is where a person
	reaches first). The rows are static texts, which hear no mouse (measured): the panel holding them hears it (a DVHostedWidgetEH
	on a kGenericPanelWidgetBoss - the Links panel's LinkInfoPanelEH shape). Everything but the wheel is the stock behaviour. */
class KIDMCPUILogRowsEH : public DVHostedWidgetEH
{
	typedef DVHostedWidgetEH inherited;
public:
	KIDMCPUILogRowsEH(IPMUnknown* boss) : inherited(boss) {}
	virtual ~KIDMCPUILogRowsEH() {}

	virtual bool16 MouseWheel(IEvent* e)
	{
		if (e == nil || gPanel == nil)
			return inherited::MouseWheel(e);
		// In lines as Windows counts them (the notches times the system's lines per notch): turned away from the person is
		// positive, and goes back towards the older lines.
		const double lines = ToDouble(e->GetMouseScrollDelta(IEvent::kLines).Y());
		const int32 rows = static_cast<int32>(lines > 0.0 ? std::floor(lines + 0.5) : std::ceil(lines - 0.5));
		if (rows == 0)
			return kTrue;
		try
		{
			ScrollBy(-rows);
		}
		catch (...)
		{
			// Nothing may leave an event handler.
		}
		return kTrue;
	}
};

CREATE_PMINTERFACE(KIDMCPUILogRowsEH, kKIDMCPUILogRowsEHImpl)

/* Open
*/
bool KIDMCPUILogDialog::Open(std::string& why)
{
	why.clear();
	if (gShutDown)
	{
		why = "InDesign is quitting";
		return false;
	}
	ISession* const session = GetExecutionContextSession();
	InterfacePtr<IApplication> application(session != nil ? session->QueryApplication() : nil);
	InterfacePtr<IDialogMgr> dialogMgr(application, UseDefaultIID());
	if (dialogMgr == nil)
	{
		why = "InDesign has no dialogs here (no user interface)";
		return false;
	}
	// CreateNewDialog ONLY FOR AN OPEN, AND ONLY ON A WINDOW THE LIST DOES NOT HOLD (2026-11-17, measured - KIDMCPUIWindowList.h):
	//  each CreateNewDialog of a cached dialog not followed by its window being shown puts it in the application's window list
	//  once more, and a window the list holds twice is one no close takes away, and one InDesign ended on at quit. Asked with the
	//  window kept from the last CreateNewDialog: held once and shown - open: brought to the front; held otherwise - hidden, or a
	//  close on its way - left as it is; not held - CreateNewDialog and Open.
	//  (2026-11-18) ASKED FOR AS ITSELF: a pointer kept after its window ended may be another window's by then (measured: another
	//  of this plug-in's dialogs had taken its freed address), and this one calls IsVisible and BringToFront on what it finds. An
	//  entry at its address that is not the log's dialog's window: the kept one ended - forgotten, and the log opened anew.
	if (gLogIWindow != nil)
	{
		bool another = false;
		const int32 held = KIDMCPUIWindowList::TimesListed(gLogIWindow, kKIDMCPUILogDialogWidgetID, &another);
		if (another)
			gLogIWindow = nil;
		else if (held < 0)
		{
			why = "InDesign's list of its windows could not be read";
			return false;
		}
		else if (held != 0)
		{
			if (held == 1 && gLogIWindow->IsVisible())
			{
				gLogIWindow->BringToFront();		// the list holds it, so it stands: safe to call
				return true;
			}
			why = "the command log's window is closing - ask again once it has closed";
			return false;
		}
	}
	RsrcSpec spec
	(
		LocaleSetting::GetLocale(),		// Locale index
		kKIDMCPUIPluginID,				// This plug-in
		kViewRsrcType,
		kKIDMCPUILogDialogRsrcID,		// The dialog's view resource
		kTrue							// Initially visible
	);
	// kModeless. One copy, and kCacheDialog with it: with kDontCacheDialog a dialog standing open was answered with a second one
	// beside it (measured). kAllowUserResize (2026-11-08): the sizing frame - the panel is fitted by the window's procedure
	// (PrepareWindow), not by InDesign; KIDMCPUI.fr's frames are the least size.
	IDialog* const dialog = dialogMgr->CreateNewDialog(spec, IDialog::kModeless, IDialogMgr::kDontAllowMultipleCopies,
		IDialogMgr::kCacheDialog, IDialogMgr::kAllowUserResize);
	if (dialog == nil)
	{
		why = "InDesign did not make the command log's window";
		return false;
	}
	{
		InterfacePtr<IWindow> window(dialog, IID_IWINDOW);
		gLogIWindow = window.get();
	}
	if (dialog->IsOpen())
		return true;		// not met while the list did not hold it - never opened over itself
	dialog->SetDialogFocusingAlgorithm(IDialog::kNoAutoFocus);	// nothing in it takes the keyboard by itself
	// doWait = kFalse: Open() waits by default (IDialog.h), which would make a modeless dialog behave as a modal one.
	dialog->Open(nil, kFalse);
	PrepareWindow(dialog, false);
	return true;
}

/* Shutdown
*/
void KIDMCPUILogDialog::Shutdown()
{
	gShutDown = true;		// first: from here no timer, hook or procedure is put up again
	StopTimer();
	SetPointerHook(false);
	SetLineKeyHook(false);
	// The window, if it still stands: its procedure given back - a raw pointer into this DLL must not outlive it.
	if (gWindow != nullptr && gPreviousProc != nullptr && ::IsWindow(gWindow))
		::SetWindowLongPtrW(gWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(gPreviousProc));
	gWindow = nullptr;
	gPreviousProc = nullptr;
	gLogIWindow = nil;
}

// End, KIDMCPUILogDialog.cpp.
