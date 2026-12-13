//========================================================================================
//
//  KIDMCPModals.h
//
//  What dialogs are on screen right now, and what they say.
//
//  WHY THIS IS A BETTER ANSWER THAN INTERCEPTION, WHICH THIS PLUG-IN HAD UNTIL 2026-10-11
//
//  KIDMCPAlertState and KIDMCPUI's IAlertHandler answered alerts before they were ever shown (both retired in
//  the tidy-up of 2026-10-11 - nothing had armed them since 2026-09-11). Three things measured on 2026-08-25
//  put a ceiling on that, and they are why this file is the way dialogs are answered:
//
//    - it only works while a SCRIPT is running. Armed, a menu command's alert box appeared on
//      screen and the handler was never consulted. userInteractionLevel applies "for the duration
//      of a script call", and a click is not inside one.
//    - it only sees CAlert. A dialog with controls in it - a plug-in's settings window, a
//      Save-changes prompt - goes through a different mechanism entirely and is invisible to it.
//    - it costs the person at the keyboard something real: alerts off means their alerts are
//      answered too, and the progress bars go with them.
//
//  Counting windows has none of those limits, because a dialog is a window whatever raised it and
//  whatever it is made of. It changes no setting, so it takes nothing away from anybody, and it
//  answers for both families in one reading.
//
//  READING A DIALOG IS NOT ANSWERING IT: a script of ours that opens one still blocks until somebody
//  answers - answer_modal_dialog, through KIDMCPDismiss. What this file gives is the thing that was
//  missing first - knowing, rather than sitting in a silence that looks identical to a crash.
//
//  AND KNOWING IS ENOUGH MORE OFTEN THAN IT SOUNDS, because a modal blocks only the call that
//  raised it (KIDMCPMcp.h). A dialog the user opened does not stop these tools at all, and one our own
//  call opened can still be read by anything else - another client, a shell, the pipe.
//
//  WHAT IT NAMES
//
//  Nothing of InDesign's. Win32 and std::string only - the same boundary KIDMCPCapture keeps, and for
//  a harder reason here: the pipe thread calls this, and that thread may not touch the object
//  model at all. Window enumeration is an OS service, which is exactly why it is the one useful
//  observation that thread is allowed to make.
//
//========================================================================================

#ifndef __KIDMCPModals_h__
#define __KIDMCPModals_h__

#include <windows.h>

#include <string>
#include <vector>

/** Dialog reporting. Free functions: there is one desktop and one process, and what the rest of
	the plug-in needs is a description of what is standing on it.
*/
namespace KIDMCPModals
{
	/** Describes every visible dialog belonging to this process.

		@param withText IN also read each dialog's message. THE TEXT IS NOT IN THE TITLE and is
		       not returned by GetWindowText either - it lives in a child the dialog never shows,
		       and only WM_GETTEXT gets it out (measured; the whole About text came back that way).
		       It costs a message per child, so the pipe's cheap "how many" report leaves it off.
		@return one line per dialog: handle, size, title, and - with withText - the message. The
		        first line is always the count, so "none" is a positive answer rather than an
		        empty string that could equally mean the call failed.
	*/
	std::string Describe(bool withText);

	/** (2026-11-15) The same dialogs for a SCRIPT to read: one JSON object (UTF-8, one line).
		WHY: a regression cut Describe's lines apart with regular expressions - the "hwnd=... modal=yes" row, and under it
		 the "text: Address: ..." line of Windows' file dialog - and every word added to a row for a person's sake was a
		 pattern that stopped matching without saying so (another plug-in's run, twice in one week).
		THE PROMISE: members are ADDED, never renamed or removed, and a value never changes its type - what the tool's
		 description says of it, and what makes this the reading a script may lean on.
		   {"dialogs": n, "modal": n, "crashed": bool, "windows": [{"hwnd": "0x...", "modal": bool, "title": text or null
		   (unreadable; a title whose thread did not answer is the caption Windows keeps for it, "responding" false),
		   "class": text, "kind": "file_dialog" | "crash_reporter" | "indesign_widgets" | "dialog",
		   "rect": [left, top, right, bottom], "responding": bool, "message": text or null, "texts": [text, ...],
		   "buttons": [{"label", "id", "hwnd", "kind": "push" | "check" | "radio" | "other", "enabled", "default",
		   "checked" (check and radio only), "rect", "center": [x, y]}], and for a file dialog "address" (its address bar's
		   words), "folder" (the path in them), "name" (its file name field) and "default_button" (what Enter presses)}],
		   "menus_open": n} followed by moreMembers.
		 "indesign_widgets": the dialog is built of InDesign's own widgets - its words and buttons are no windows, and
		 inspect_ui action='tree' target='dialog' reads them. Screen pixels throughout, as inspect_ui prints them.
		Needs no main thread: every text is asked with Describe's 200 ms patience.
		@param moreMembers IN more members of the same object, each written ',"name": value' - or empty. */
	std::string DescribeJson(const std::string& moreMembers);

	/** (2026-11-15) The first visible Edit under a dialog, depth first, or nil: the field answer_modal_dialog action='type'
		writes - a save dialog's file name is an Edit inside a ComboBoxEx32, and it is the first the walk reaches - and the
		one DescribeJson reads as a file dialog's "name". One function, so that the two never mean different fields. */
	HWND FirstVisibleEdit(HWND dialog);

	/** How many dialogs are standing open, and nothing else.

		WHY A COUNT EXISTS SEPARATELY FROM THE LISTING. A dialog nobody mentions is the failure
		mode this whole plug-in keeps running into: on 2026-08-26 an alert stood open for several
		minutes and the caller only found out because a PERSON said so. Asking `list_modal_dialogs` finds it,
		but only somebody who already suspects it asks. So the count is cheap enough to attach to
		OTHER tools' answers - it turns "you have to suspect it" into "you are told".

		IT CANNOT CATCH THE WORST CASE, and that is worth being honest about. A script that raises
		a modal and waits BLOCKS ITS OWN CALL, so no return value comes back to carry a warning.
		That case is covered by the call never returning, which the server's instructions name as
		the signal it is. What this catches is the other one: a dialog left standing by something
		else - the user, a previous run, another connection - which would otherwise be discovered
		only when something mysteriously stopped working.
	*/
	int32 Count();

	/** How many POPUP MENUS of this process are standing open, and what they look like.

		A MENU IS NOT A DIALOG, AND UNTIL 2026-09-08 THIS FILE REPORTED NEITHER IT NOR ANYTHING
		 IN ITS PLACE. A context menu, a menu pulled down from the bar, a widget's own popup - all
		 of them are class #32768 rather than #32770, so IsOurDialog rejects every one, and
		 list_modal_dialogs answered "dialogs=0 modal=0" while the application sat there unable to
		 do anything. That is the worst answer available: it is not merely silent, it is wrong in
		 the reassuring direction.
		 => A MENU IS AS MODAL AS A DIALOG - more so in one respect, because it runs its own
		  message loop on the main thread, so a script cannot even be dispatched to notice it.
		  MainThreadIsHung() does go true, but "hung" and "waiting on a menu" want different
		  answers from the person reading it, and only this tells them apart.

		WHY THIS IS A SEPARATE WALK rather than a case inside CollectDialog. Everything that walk
		 produces feeds the crash verdict and the modality count, both of which are load-bearing
		 and both of which reason about #32770 specifically. Admitting a second class into it would
		 mean re-deciding what every line downstream means; a second walk decides nothing but its
		 own answer. The cost is one extra EnumWindows, which is Win32 and needs no main thread -
		 which is the whole reason any of this works while the menu is up.

		@param lines OUT one line per menu, in the form the window listing uses. Untouched when none. With a submenu open
		       (2026-10-18) the first is the submenu, its items listed and said to be the one menu_item chooses on; the
		       menus it opened from follow with their size alone - their items not listed, so none of their indexes is
		       taken for the submenu's.
		@return how many there are.
	*/
	int32 PopupMenus(std::vector<std::string>& lines);

	/** The popup menu in front, or nil when none is open.

		FOR THE HALF THAT ACTS. Reading a menu is this file's business; driving one is
		KIDMCPClick's, and it needs the handle rather than the printed line. EnumWindows walks in
		z-order from the top, so the first is the one a person would be looking at - the same rule
		Frontmost() uses for dialogs, for the same reason.
	*/
	HWND FrontmostMenu();

	/** Is this dialog of ours HOLDING THE USER (2026-10-05, for answer_modal_dialog action='cancel')? The very
		judgement the count makes in CollectDialog - owner disabled = modal - asked of one window, so "cancel"
		and "dialogs=N" cannot disagree about it. A progress bar answers false while nothing else holds the user.
	*/
	bool IsModal(HWND dialog);

	/** How many items one open menu has, separators included - the same count PopupMenus prints.

		WHAT IT IS FOR IS REFUSING, not reporting. Stepping a menu with DOWN keys WRAPS at the
		 bottom, so an index one too large does not fail - it silently lands on an item near the
		 top and fires it. On a context menu that is how a test ends up having deleted something.
		 => The count is asked for so an out-of-range choice can be turned away before a key is sent.
		@return 0 when the menu cannot be asked, which callers must treat as "do not proceed".
	*/
	int32 MenuItemCount(HWND menu);

	/** How many DOWN presses reach the item at this index - which is NOT index + 1.

		THE ARROW KEYS SKIP SEPARATORS, AND THAT MAKES THE OBVIOUS ARITHMETIC FIRE THE WRONG
		 ITEM. The Pages panel's context menu is [0] Insert Pages, [1] ---, [2] Apply Master,
		 [3] ---, [4] Page Display, [5] Panel Options: six positions, four of them reachable. Six
		 DOWN presses aimed at [5] walk 0, 2, 4, 5, then WRAP to 0 and 2, and Return fires Apply
		 Master. Nothing about that failure looks like a failure - a menu item runs, and it is the
		 wrong one, on the user's document.
		 => The steps are counted from what is actually reachable, not from the printed index.
		THE PRINTED INDEX STAYS THE CALLER'S UNIT. It is what they can see and count on screen;
		 turning it into keystrokes is this file's job, because this file is the one holding the
		 HMENU that knows which positions are separators.

		2026-10-05: DriveMenu NO LONGER SENDS THIS MANY PRESSES BLIND - it steps until MenuHighlight
		 says the item is reached. This count is what refuses an index before any key is sent.

		@param menu IN the open menu window.
		@param index IN the position as PopupMenus prints it.
		@return the number of DOWN presses, or -1 when the index is out of range or names a
		        separator - both of which callers must refuse rather than round to something near.
	*/
	int32 MenuStepsTo(HWND menu, int32 index);

	/** Which item of one open menu is HIGHLIGHTED right now - the one Return would choose (2026-10-05).

		ASKED, BECAUSE COUNTING FROM "NOTHING HIGHLIGHTED" WAS WRONG ONCE AND SAID NOTHING. In another plug-in's
		 regression run DriveMenu answered "chose item 0" (Reject Change) and the undo step InDesign
		 recorded was Accept Change, item 1: the DOWN presses had started from a highlight that was
		 already there, or one was taken twice, and the count had no way to know. The highlight is
		 the menu's own state - MF_HILITE on the item, read through MN_GETHMENU like the items - so
		 DriveMenu now reads where it stands instead of assuming it.
		@param menu IN the open menu window.
		@return the position as PopupMenus prints it; -1 when no item is highlighted; -2 when the
		        menu did not answer (gone, or its HMENU could not be read).
	*/
	int32 MenuHighlight(HWND menu);

	/** (2026-10-28, another plug-in's full test of 10-26) Which item of this open menu the REAL pointer stands on - MenuItemFromPoint at
		the cursor. WHY: a menu opened by a posted press opens under the real pointer, and a mouse move there highlights the
		item under it - another plug-in chose item 1 by keys twice and item 0 ran. DriveMenu asks this before it presses.
		@return the position as PopupMenus prints it; -1 when the pointer is on no item; -2 when it cannot be told. */
	int32 MenuItemUnderPointer(HWND menu);

	/** The screen centre of one item of this open menu (GetMenuItemRect) - where DriveMenu puts the real pointer when the
		pointer stood on another item. @return false when the menu or the item cannot be read. */
	bool MenuItemCentre(HWND menu, int32 index, POINT& centre);

	/** Does the item at this index of one open menu open a SUBMENU (2026-10-19)? DriveMenu opens such an item with the
		right arrow instead of choosing it with Return - on InDesign's panel flyout, Return on "Add Node >" (another plug-in's
		editor) opened nothing and left the menu standing. Read as PopupMenus prints "(submenu)" (ItemFacts).
		@return false when it does not, or when the menu or the item could not be read. */
	bool MenuItemOpens(HWND menu, int32 index);

	/** (2026-10-29, send_input action=menu - two other plug-ins' videos) The item of this open menu whose name is `label`, as the
		menu shows it: "&" mnemonics, a Japanese menu's "(&F)", a trailing "..." and what follows a tab (the shortcut) are
		ignored, and ASCII case. Separators are never matched. BY NAME, NOT BY PLACE: another plug-in's row menus are in abc order and
		2.1.1 moved Replace to the top - a position or a count of arrow presses picks another item the day one comes or goes.
		@param greyed OUT the item is disabled.
		@return its position as PopupMenus prints it; -1 when no item has that name; -2 when the menu cannot be read. */
	int32 MenuItemIndex(HWND menu, const std::string& label, bool& greyed);

	/** (2026-12-09, click_widget menu_label with widget) Do these two name the same item, compared as MenuItemIndex compares
		a menu's items - "&" mnemonics, a Japanese menu's "(&F)", a trailing "..." and ASCII case ignored? For a drop-down's
		entry, which is no Windows menu. */
	bool SameMenuLabel(const std::string& shown, const std::string& asked);

	/** The items of one open menu as PopupMenus lists them ("[0] name ... (disabled)"), for an answer that names what was
		there instead. Empty when the menu cannot be read. */
	std::string MenuItemsText(HWND menu);

	/** Is user input actually being held by something? THIS, NOT A WINDOW COUNT, IS WHAT
		"STUCK" MEANS.

		Counting windows asks what SHAPE something has; this asks what it is DOING. The two come
		apart exactly where it matters, and it was measured on 2026-08-28 with both on screen:

		    a real modal (an About box)      main window IsWindowEnabled = FALSE
		    a progress bar                   main window IsWindowEnabled = TRUE

		Both are class #32770, so nothing about the window itself tells them apart - but only one
		is waiting for a person. The SDK says the same thing in words: IDialog.h calls a modal one
		that "stops all user action until dismissed", and a disabled main window is that sentence
		as something a program can read.

		A PROGRESS BAR IS NOT A DIALOG WE ARE STUCK BEHIND (user's observation, and the reason
		 this exists): it is not waiting for an answer, nobody has to do anything, and it will end
		 on its own. Treating it as a blockage abandons work that was progressing normally.

		Win32 for now, and DELIBERATELY SO: it must answer while the main thread is inside a
		 modal loop, and every SDK route needs that thread. IDialogMgr::IsModalDialogOpen() says
		 the same thing portably and would be the Mac answer, but it is a UI-plug-in interface and
		 it cannot be asked at the one moment the question matters. If this is ever ported, this
		 function is the whole surface to port.
		@return kTrue when the application's own top-level window is disabled.
	*/
	bool16 IsInputBlocked();

	/** (2026-10-28) Does a dialog hold the user now: the application window disabled (IsInputBlocked) - or a modal dialog
		standing that disabled another window of ours instead (Count, which asks each dialog about its own owner). WHY
		BOTH: an alert() raised while InDesign is not in front is owned by a hidden window and leaves the application window
		ENABLED (measured 2026-10-12, KIDMCPCrossing's Wait). On 2026-10-28 the crossing's Drain, asking IsInputBlocked
		alone, took such an alert for a progress bar's loop and kept a call that may change a document waiting behind it for
		the whole 50 s - where it was meant to be refused at once ("answer the dialog first") - and HandleToolsCall's
		refusal named the wrong one of its two reasons. A progress bar still answers false: it holds nobody. Win32, any
		thread. */
	bool DialogHoldsUser();

	/** Whether one window is a dialog of this process - visible, ours, the standard dialog class (#32770). THE one test:
		counting, listing, capturing and dismissing all ask it. */
	bool IsOurDialog(HWND hwnd, DWORD ownPid);

	/** Whether this dialog holds the user: its owner disabled - which is how a modal dialog is made - or it has none. A
		progress bar leaves its owner enabled and holds nobody. */
	bool IsModalDialog(HWND hwnd);

	/** The application's own window - the visible top-level window of this process with no owner, not the title or the
		effects drawn over InDesign - or nil. What MainThreadIsHung and IsInputBlocked ask about. Any thread. */
	HWND ApplicationWindow();

	/** Whether Windows has decided our own main thread has stopped answering.

		IT CANNOT BLOCK, WHICH IS THE WHOLE POINT. IsHungAppWindow reads the state the window
		manager already keeps - the one it uses to put "(Not Responding)" in a title bar - instead
		of sending a message and waiting for a reply that may never come. So a thread that is NOT
		the main one can ask this while the main one is wedged, and get an answer immediately.

		"HUNG" IS NOT "DEAD". Windows calls a window hung when it has not pumped its queue for
		about five seconds, which a long legitimate operation also does. It means "stopped
		answering", not "broken" - and that is exactly what a caller needs to distinguish slow
		from stuck.
	*/
	bool MainThreadIsHung();

	/** A window's title, asked with a timeout (WM_GETTEXT through SendMessageTimeout, 200ms,
		SMTO_ABORTIFHUNG) - the ONLY way a thread other than the owner may ask for it.
		GetWindowText IS SendMessage IN DISGUISE FOR A WINDOW OF THIS PROCESS: it waits on the
		owning thread, and the listening thread that answers capture and click_widget was measured
		waiting in it for good on 2026-09-13 (the main thread had hung inside Adobe's crash
		reporter); the accept loop sat behind that one call, and ping - which has an answer for
		exactly that state - could not be reached. Every title read off the listening thread goes
		through here now.
		@param responded OUT false when the window did not answer in time (the title is then empty
		       and the caller should say so rather than print an empty title as "no title"). */
	std::wstring TitleOf(HWND hwnd, bool& responded);

	/** (2026-10-31) Tells a dialog the application has gone and come back - WM_ACTIVATEAPP false, then true: what an alt-tab delivers - so that an alert InDesign paints draws its
		default button in the accent blue again before it is read.
		WHY: an alert that has LOST the activation paints its default without the accent: its 1,777 blue pixels were gone after WM_ACTIVATE(0). So with a person working in another
		window, enter found no default button, nor did inspect_ui tree or a label's turned-over reading - the bundle's enter-painted-N fell about one press in twelve for that, in runs
		with somebody at the machine. NOT "IT IS NOT IN FRONT": one that came up behind the person's window is blue all the same (measured in the same run); it is the losing that
		takes it. MEASURED, THE ONE THAT WORKS: of WM_ACTIVATE(1), WM_NCACTIVATE(1), WM_SETFOCUS and WM_ACTIVATEAPP(1) only the last brought it back - and only as a change: sent a
		second time it did nothing, and WM_ACTIVATE(1) after it took the blue away again. False then true: blue in 15 of 15, from each way of losing it.
		NOT FROM THE MAIN THREAD, AND ONLY WHEN THE BLUE IS MISSING (KIDMCPDismiss::PaintedDefaultOf holds to both). Sent from inside a call on the main thread it took the blue from an alert
		that had it (inspect_ui tree, measured: nothing it is told is painted until that call returns), and the next reading did not get it back either.
		NOTHING IS TAKEN FROM THE PERSON: messages to the dialog, not the foreground. Timed, and at once for a thread Windows knows to be hung. */
	void TellAppCameBack(HWND dialog);

	/** Whether the window's thread answers a message at all right now: WM_NULL with a 300ms
		timeout. NOT IsHungAppWindow: Windows calls a window hung only after ~5 seconds without
		pumping, and a PrintWindow sent in those five seconds blocks just the same. Ask this before
		anything that sends the window a message from the listening thread (PrintWindow is one:
		WM_PRINT). */
	bool Responds(HWND hwnd);

	/** Whether a dialog has to be READ WITHOUT the main thread: the main thread is hung, the
		dialog's thread does not answer a message, its title cannot be read in time, or it looks like
		Adobe's crash reporter (by its controls - KIDMCPCrashReporter - or its caption, LooksLikeCrashReporter
		in the .cpp).

		WHAT IT IS FOR (2026-09-25). inspect_ui target='dialog' used to read EVERY frontmost dialog
		 as Win32 controls first, and the Win32 reading answers for an InDesign dialog too - it finds
		 no Button and calls it "an alert drawn by InDesign itself". So a plug-in's EVE dialog (another plug-in's
		 replace confirmation) was never read through the dialog manager, where its widgets and their
		 labels are. The Win32-first order exists for one reason - on 2026-08-29 reading the crash
		 reporter through the object model took the connection down - and this is that reason, asked
		 on its own, so a healthy InDesign dialog can go to the main thread and a dying one cannot.
		A SUSPICION, LIKE THE CRASH TEST IT RESTS ON: a true here only means "do not risk the main
		 thread", never "InDesign has crashed". */
	bool MustReadWithoutMainThread(HWND dialog);

	/** (2026-12-13) Whether InDesign builds this dialog of its own widgets: a child answers with one of the names InDesign gives the
		windows it builds its dialogs from ("OS_ViewContainer", "OS_EditTextContainer" - IsInDesignContainerName in the .cpp). Such a
		dialog keeps its words in widgets, which the window listing cannot read: its text: line is then a field's value (Margins and
		Columns was listed "text: 457.2 Q") or a remark that inspect_ui reads them. Sends each child WM_GETTEXT, timed (TextOf). */
	bool BuiltOfWidgets(HWND dialog);

	/** The dialogs themselves, in the order the desktop enumerates them - which puts the topmost
		first, so the last one raised is at index 0.

		PUBLISHED SO THAT "WHAT COUNTS AS A DIALOG" STAYS ONE ANSWER. Capturing one and
		dismissing one both need a handle, and either could have walked the windows itself; then
		three walks would disagree the first time one of them learned something the others did not.
	*/
	std::vector<HWND> Handles();

	/** The dialog a caller means when they name none, or nil when there is none.

		Convenience over Handles(), because "the dialog that is blocking me" is what almost every
		caller means and spelling that out at three call sites is three chances to spell it
		differently.
	*/
	HWND Frontmost();

	/** Parses a handle the way list_modal_dialogs PRINTS one - "0x507ae" - and refuses anything that is not a
		live dialog of this process.

		THE CHECK IS THE POINT. A handle is just a number, and posting a click to a number that
		happens to name somebody else's window is the kind of mistake that is invisible until it
		is spectacular. Anything this returns has been through the same test as Handles().
		@return the window, or nil when the text does not name a dialog of ours.
	*/
	HWND Resolve(const std::string& text);

	/** One visible top-level window of this process, as KIDMCPUiWatch compares them. */
	struct WindowInfo
	{
		std::string	fHandle;	///< "0x507ae" - the key a window is followed by
		std::string	fClass;		///< "#32770", "OWL.Dock", ...
		std::string	fTitle;		///< what it says, or empty
		bool		fDialog;	///< a #32770 that is a dialog of ours (IsOurDialog), rather than a bar

		WindowInfo() : fDialog(false) {}
	};

	/** Every visible top-level window of this process, structured - the same walk as
		DescribeWindows, for a caller that wants to COMPARE two readings rather than print one.
		THE SAME WALK, deliberately: two walks would be two answers to "what windows does this
		 process have". */
	void TopLevelWindows(std::vector<WindowInfo>& out);

	/** Every visible top-level window of this process, dialogs and everything else.

		WHY THIS LIVES BESIDE THE DIALOG WALK RATHER THAN IN ITS OWN FILE: a dialog IS one of
		these, filtered by class. Two walks would be two answers to "what windows does this process
		have", and they would drift the first time one of them learned something the other did not.
		Describe() is this list with a filter on it.

		WHAT IT IS FOR: a floating panel is a top-level window of its own - class OWL.Dock, not
		#32770 - so it cannot be photographed without a way to find its handle first. This is that
		way. It is NOT for dismissing: posting clicks at arbitrary windows is a different risk
		from answering a dialog, and Resolve() stays dialog-only on purpose.

		@return one line per window: handle, class, size, title.
	*/
	std::string DescribeWindows();

	/** Any visible top-level window of this process, by the handle DescribeWindows prints.

		STILL CHECKED, exactly as Resolve is: the handle must name a live, visible, top-level
		window belonging to THIS process. What it does not require is that the window be a dialog.
	*/
	HWND ResolveAnyWindow(const std::string& text);

	/** Why ResolveAnyWindow refused this text, in words (2026-10-18): not a number, no such window (closed), a window
		of another application, or one of ours that is NOT VISIBLE RIGHT NOW (a panel hidden, collapsed or being moved -
		measured: a floating panel's window was refused for one capture and photographed a minute later, and the old
		"unknown target" read as if the handle were wrong). */
	std::string WhyNotResolved(const std::string& text);

	/** WINDOWS' OWN ERROR POPUPS FOR ANOTHER PROGRAM (2026-10-22 - a "CEPHtmlEngine.exe - Application Error"
		box had stood on screen for nearly four hours, unseen by every check).

		NOT INDESIGN'S WINDOW, WHICH IS WHY NOTHING HERE SAW IT. When a program dies of an unhandled exception and a debugger
		 is registered to be offered, Windows shows "<program> - <Application Error>" (OK ends the program, Cancel starts the
		 debugger) - and the box belongs to csrss.exe, the Windows subsystem process, not to the program that died (measured:
		 class #32770, no owner, csrss's process). Every other walk in this file keeps to this process's windows, so the box
		 was invisible to list_modal_dialogs, ping and the on-screen diff alike. InDesign's own helpers die this way: its HTML
		 panels run in CEPHtmlEngine.exe processes, and one fell over at 04:32 and another at 05:00 that day, nobody told.
		IT HOLDS NOTHING OF INDESIGN'S: no input is blocked and no call waits on it. It is said because something died, and
		 because a person comes back to a box on the screen.
		NEVER Cancel: that starts the registered debugger. OK ends the dead program.
		INDESIGN'S FAMILY ONLY (2026-11-24 - for what goes to the Exchange: what could be a security problem is
		 taken out): a box whose caption names InDesign itself, CEPHtmlEngine.exe, or a process descended from this one now.
		 Another program's box - which program a person runs, and what its error says - is not told, nor counted; its caption is
		 read here only to decide that. The same holds for the event log's record below and the on-screen diff's popup lines.

		@param lines OUT one line per popup standing now - handle, size, its caption and its message - untouched when none.
		@return how many are standing. */
	int32 SystemErrorPopups(std::vector<std::string>& lines);

	/** The same popups, as the on-screen diff compares windows (KIDMCPUiWatch): handle, class, caption. Appended to out. */
	void SystemErrorPopupWindows(std::vector<WindowInfo>& out);

	/** The same popups as Windows RECORDED them since this process started: the System event log's "Application Popup"
		entries (event 26 - one each time such a box is shown, its caption and its text). A box closed before anybody
		looked is in here and nowhere else.
		@param lines OUT "HH:MM:SS <caption> - <text>", oldest first, appended; untouched when none.
		@return how many. */
	int32 SystemErrorPopupsSinceStart(std::vector<std::string>& lines);

	/** ping's line about both - empty when none stands and none was shown since InDesign started. One wording for the
		ordinary ping and the one served without the main thread. */
	std::string SystemErrorPopupNotice();

	/** (2026-12-02) What holds InDesign when its main window is disabled and NO dialog of its own stands: visible windows of
		ANOTHER process whose owner is a window of InDesign's - Adobe's sign-in / licensing window (adobe_licensing_wf.exe),
		which list_modal_dialogs counted as nothing while every action was greyed (2026-11-30). Each window's handle, class
		and place; its process named only when it is InDesign's own or an Adobe program. EMPTY when nothing such holds it.
		Win32 only - answers without the main thread. */
	std::string HeldByAnotherProcess();

	// (2026-10-27, the shutdown crash) A DIALOG THAT HID WITHOUT
	//  CLOSING. A Return posted by answer_modal_dialog enter hid another plug-in's cat paw box and left it a window; InDesign stayed
	//  modal under it (every menu greyed) while this file counted no dialog, the answer said "gone", and closing InDesign
	//  from there crashed it at the very end (dvaclouddoc.dll). The three below let the answers say so.

	/** Whether a window is one InDesign built - it has a "DroverLord - Window Class" child: an IDialog's widgets, or an
		alert InDesign draws - rather than an operating-system box. Win32 only; no message is sent. */
	bool HoldsInDesignWidgets(HWND window);

	/** A handle naming a dialog of this process that InDesign built (HoldsInDesignWidgets), shown OR HIDDEN - Resolve
		takes shown dialogs only, and a half-closed one is hidden. For answer_modal_dialog enter with a target, which then
		presses such a dialog's default button through the dialog manager. That does NOT finish a half-closed dialog
		(measured 2026-10-27, case R9: it stayed open, the menus greyed) - the answer says so. nil when the handle is not
		one. */
	HWND ResolveInDesignDialog(const std::string& text);

	/** Remembers a dialog an answer left HIDDEN BUT NOT DESTROYED, for HalfClosedNotice. Any thread. */
	void NoteHalfClosed(HWND dialog, const std::string& title);

	/** The notice for the remembered dialogs that are still hidden windows - empty when none. Said by list_modal_dialogs,
		ping and the answer that left one. A remembered dialog shown again or destroyed is forgotten. Any thread. */
	std::string HalfClosedNotice();
}

#endif // __KIDMCPModals_h__
