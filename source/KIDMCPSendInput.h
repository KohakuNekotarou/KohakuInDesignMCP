//========================================================================================
//
//  KIDMCPSendInput.h
//
//  Real mouse and keyboard input - the last thing this server could not do, and the one it does
//  reluctantly.
//
//  WHAT IT IS FOR, all three measured rather than assumed (KIDMCPClick.h records them as the
//  limits of posted messages):
//
//    1. KEYSTROKES. InDesign hands keys to its own focus manager instead of letting the window
//       procedure see them, so a posted WM_KEYDOWN is swallowed. Stepping a tree with the arrow
//       keys, typing into a panel field, sending a shortcut - none of it is reachable any other
//       way.
//    2. DRAWING THAT NEEDS THE POINTER TO REALLY BE THERE. Another plug-in's press marks are drawn from the
//       cursor position, so a posted press looks unpressed. That reads as a bug in the panel.
//       another plug-in's peek and its CMYK sampler work only while a button is held down ON THE CANVAS, so
//       until this existed, two of that plug-in's main features could not be tested at all.
//    3. NOT A RIGHT CLICK ANY MORE - click_widget does that too since 2026-09-08, and this entry
//       is kept only because it was the reason for a whole paragraph that is now wrong. What used
//       to be said here is that a menu runs its own modal loop and is class #32768, which
//       list_modal_dialogs did not count, so a posted right click could wedge the application in a
//       state this server could not report. THAT WAS NEVER AN ARGUMENT ABOUT DELIVERY: the press
//       arrives perfectly well (measured), and the objection was entirely about the aftermath.
//       => The repair was to make the menu reportable and driveable - list_modal_dialogs prints it
//       with its items, click_widget menu_item chooses or dismisses - not to keep the press behind
//       this switch. Nothing here is needed for a context menu now.
//
//  AND WHY IT IS OFF UNTIL SOMEBODY TURNS IT ON. Everything else here is invisible to the
//  person at the machine. This is not: it takes the pointer away and brings a window forward, in
//  the middle of whatever they were doing. An argument on the call only proves that I MEANT to;
//  it gives them no way to say "not now". The rule came out of three real incidents in one day.
//  a harness that can disrupt the machine needs a switch
//  that is OFF by default. The switch is a menu item - see IKIDMCPInputControl.h.
//
//  AND IT REFUSES UNLESS INDESIGN IS IN FRONT (added 2026-08-27, after the first live test).
//  Real input is delivered by the OS to whatever holds focus and whatever lies under the pointer -
//  neither of which this plug-in owns. The first version brought InDesign forward, REPORTED that
//  the attempt had failed, and sent the input anyway; measured result: eight characters meant for
//  a text frame were typed into the user's terminal. That is not a degraded success, it is acting
//  on a different application, and it breaks the one promise the OFF-by-default switch makes -
//  that the disruption is bounded to InDesign.
//    So the foreground is now TAKEN (AttachThreadInput, which is what lets SetForegroundWindow
//     succeed for a process that does not already own the foreground), the result is READ BACK,
//     and a failure means NOTHING IS SENT and the pointer never moves.
//     MEASURED 2026-08-27, TWICE - with the UI thread attached and then with the calling thread
//      attached, which is the form the documentation describes. Both refused. So this is the
//      OS's answer and not a bug to keep chasing: A BACKGROUND PROCESS CANNOT TAKE THE FOREGROUND.
//    "Z ORDER IS NOT THE FOREGROUND, SO RAISING IS ALLOWED" WAS WRONG, and it was written
//     into the shipped refusal text before being measured. Windows keeps the FRONT window at the
//     top of the z order as well, so SetWindowPos(HWND_TOP, SWP_NOACTIVATE) returns success and
//     the point stays covered. => A click cannot be sneaked under the front window either, and
//     "click first, then send keys" does not rescue the case it was written for.
//     THE LESSON IS THE ORDER OF OPERATIONS: the claim went into a description that travels to
//      every client BEFORE one call had been made against it. A wrong sentence in a tool's own
//      answer is worse than no sentence - the reader has no way to doubt it.
//     **BUT DO NOT INVENT A CLICK TO STEAL FOCUS**: NOTHING in InDesign is safe to press without knowing the state.
//      The title bar is drawn by InDesign and carries tabs and buttons; empty pasteboard is
//      harmless with the selection tool and opens a dialog with the rectangle tool. => The click
//      that earns the foreground must be a click WORTH MAKING ANYWAY. Otherwise ask the user.
//    KEYS AND CLICKS HAVE DIFFERENT PRECONDITIONS, and treating them alike was wrong.
//     A KEY goes to the window with FOCUS, so the foreground is genuinely required.
//     A CLICK goes to the window UNDER THE POINTER - clicking a background window activates it
//     and the press lands there, exactly as it does for a person - so a click needs only that the
//     POINT be ours. Requiring the foreground for clicks refused work that was always safe.
//    AN ALWAYS-ON-TOP WINDOW IS MOVED ASIDE rather than refused around: it covers the point by
//     declaration, so raising InDesign cannot win. WS_EX_TOPMOST is dropped for the length of the
//     call and put back from a destructor (TopmostYield). Not minimised - that animates, changes
//     which window is active, and does not restore reliably.
//    A click is checked THREE TIMES, and each catches something the others cannot:
//       1. THE FOREGROUND - who receives input at all.
//       2. THE POINT, before moving - InDesign can be in front while THIS point is over the
//          desktop, a second monitor, or an always-on-top window. Passing 1 says nothing about 2.
//       3. THE POINT THE POINTER ACTUALLY REACHED - because SetCursorPos CLAMPS a coordinate
//          that lies off every screen to the nearest one that does not, AND REPORTS SUCCESS. With
//          only check 2, one location is approved and a different one is pressed. Reading the
//          result back also closes the gap between checking and pressing, in which a notification
//          or a tooltip can appear over the target.
//     A refusal at stage 3 puts the pointer back before returning; the caller is told the press
//      did not happen, and that has to remain true of the pointer as well.
//    **KIDMCPClick asks the opposite question on purpose** (its TopLevelAt walks OUR OWN windows,
//     ignoring what covers them) because a POSTED message reaches its window regardless - that is
//     the advantage posted messages have. **Do not unify the two.**
//
//  THE POINTER IS PUT BACK. Where it was is read before and restored after, so the damage is
//  bounded to the moment of the call. After a click, only once InDesign has TAKEN the release (up to
//  2s, and the answer says when it had not): put back at once, an idle InDesign lost the release of 3
//  clicks in 14 (2026-10-07, WatchRelease in the .cpp). The FOREGROUND WINDOW is not restored, and that is stated
//  rather than hidden: SetForegroundWindow is refused at random by Windows (measured repeatedly -
//  see indesign-live-test-harness), so an attempt to restore it would fail silently some of the
//  time, which is worse than not promising it.
//
//  ASCII ONLY. Characters are turned into keystrokes with VkKeyScan, which speaks the current
//  keyboard layout; Japanese needs the IME, and driving an IME is a different problem entirely.
//
//  MAIN THREAD NOT REQUIRED - this is pure Win32, like KIDMCPClick. It is registered on the fast
//  path for the same reason: input is most useful when something has gone wrong.
//
//========================================================================================

#ifndef __KIDMCPSendInput_h__
#define __KIDMCPSendInput_h__

#include <windows.h>
#include <string>
#include <utility>			// std::pair - a drag's points
#include <vector>

#include "KIDMCPCapture.h"	// Crop - capture_while_held's screen_rect (2026-10-28)

/** Synthesising real input. OFF unless a person has turned it on. */
namespace KIDMCPSendInput
{

	/** Whether the switch is on right now.

		ASKED THROUGH THE MODEL-SIDE BOSS, so the answer is the same one the menu item shows.
		Returns false when the boss cannot be reached at all, which is the safe direction.
	*/
	bool IsAllowed();

	/** Arms the switch at startup WITHOUT writing the settings file, from KIDMCPStartupShutdown when
		KIDMCPSettings::GetInputAtStartup() says the person left it on last session. Separate from the
		model boss's SetAllowed (which persists and reports) because this path has neither a menu to
		report to nor a new value to save - it is restoring one already on disk. */
	void ArmAtStartup();

	/** Turns the switch OFF from here, and says so.

		THE ASYMMETRY IS THE POINT. Turning it ON stays the user's alone - that is the whole
		reason the switch exists. Turning it OFF gives a capability up, so nobody needs to be asked
		and nothing can go wrong by allowing it.
		WRITTEN THE DAY IT WAS NEEDED AND MISSING. Real keystrokes had just reached another
		 application; the switch was still on; and the only way to reach it - invoke_action on the
		 menu item - refuses this plug-in's whole ActionID band, because the HTTP door lives in it.
		 So the one thing that had to happen immediately could not happen at all, and a person had
		 to be asked to do it. **A safety control that only somebody else can reach is not one.**
	*/
	void Disarm(std::string& note);

	/** Sends keystrokes to whatever has focus, after bringing InDesign forward.

		@param keys IN space-separated key names, each optionally prefixed with modifiers:
		       "DOWN DOWN ENTER", "CTRL+A", "SHIFT+TAB". Names: UP DOWN LEFT RIGHT ENTER TAB ESC SPACE
		       BACK DEL HOME END PGUP PGDN F1..F12. A single LETTER names its key in either case -
		       "CTRL+C" is Ctrl+C, and Shift is pressed only when SHIFT+ says so (until 2026-10-07 a
		       capital added Shift, and "CTRL+C" centred a paragraph). Any other single character is
		       the key that makes it, Shift included where the layout needs it. "*N" after a key
		       holds it down: "SHIFT+ENTER*3" = 3 key-downs and one key-up, at the pace Windows repeats
		       a key held down - the first repeat after 0.5 s, then 30 a second (2026-10-09 - another plug-in's
		       Return held; 2..30; sent at once, the repeats reached InDesign as one key-down).
		       Text between quotes is typed in its place (2026-10-25): "'10' TAB" types 1 and 0, then Tab
		       ('...' or "..."; a quote with no closing one is the key that makes it).
		@param text IN typed literally, character by character, after the keys. ASCII only.
		@param waitMs IN wait up to this long for InDesign to reach the front before sending; 0
		       sends now or refuses. It exists because a person cannot SAY they have brought
		       InDesign forward without leaving it to type, so the ask has to come AFTER the call.
		@param note OUT what was sent, or why nothing was.
		@param gate IN (2026-10-08, proposal B) asked once InDesign is in front and before anything is sent - after
		       every check of the keys themselves, so a call refused for its own arguments takes nothing from the
		       person at the machine. nil asks nothing.
		@return true when the input was sent.
	*/
	class KeysGate;
	bool Keys(const std::string& keys, const std::string& text, int waitMs, std::string& note, KeysGate* gate = nil,
			  int typeMs = 0);

	/** A last question before keys are sent (2026-10-08, proposal B - send_input require_focus: does the widget the
		keys are meant for hold InDesign's keyboard?). A bare abstract class, as IdleTimer is in the SDK
		(IIdleTask.h): one call, nothing to register. */
	class KeysGate
	{
	public:
		virtual ~KeysGate() {}
		/** @param why OUT, when false: why nothing was sent - it becomes the whole answer.
			@return true to send. */
		virtual bool MaySend(std::string& why) = 0;
	};

	/** Everything one press needs to know.

		WHY A STRUCT AND NOT SEVEN ARGUMENTS. Two of these are safety-relevant (the modifiers,
		which turn a click into something that also needs the foreground) and one changes what the
		call RETURNS (the capture). A positional list where the fifth and the seventh both take an
		int, and getting them the wrong way round means pressing for two seconds instead of
		photographing, is a mistake worth designing out rather than documenting.
	*/
	struct ClickRequest
	{
		int			x;					///< SCREEN pixels - the same numbers inspect_ui prints.
		int			y;
		bool		rightButton;		///< right button instead of left
		bool		middleButton;		///< the middle button instead of left (2026-12-11 - a person's middle click, Shift and the rest held)
		bool		doubleClick;		///< two presses in quick succession
		int			holdMs;				///< how long to hold the button down; 0 is a normal click

		/** Modifier keys held around the press: "alt", "ctrl+shift". Empty for none.

			ASKING FOR ONE MAKES THIS A CALL THAT NEEDS THE FOREGROUND, which a plain click does
			not. A modifier is delivered by the KEYBOARD, and the keyboard goes to whatever has
			focus - so with another application in front, the modifier is pressed into THAT
			application while the click lands here, and what InDesign receives is a plain click.
		*/
		std::string	modifiers;

		/** Wait up to this long for the call to become POSSIBLE, then send.

			IT WAITS FOR TWO DIFFERENT THINGS, one per obstacle: for the POINT to be InDesign's
			(which every click needs) and, when modifiers are asked for, for InDesign to be in
			front as well (which only the keystroke part needs).
			MEASURED 2026-08-28 - the point is the one that actually stops a session. Every real
			click attempted that day was refused with "what is on top there is a ConsoleWindowClass
			window": the terminal this conversation runs in covers InDesign, and the user cannot
			TELL me they have moved it without coming back to the terminal and putting it on top
			again. The first version of wait_ms waited only for the foreground - which a plain click
			does not need - so the argument existed and could not help the case it was written for.
		*/
		int			waitMs;

		/** A capture target ("app", "dialog", a handle, panel:) to photograph WHILE THE BUTTON IS DOWN ("screen" is refused:
			the screen is never copied, 2026-11-24).
			Empty for none.

			THE ONE THING THAT COULD NOT BE DONE IN TWO STEPS. holdMs presses and releases
			within the one call, so anything drawn ONLY while held - another plug-in's peek, its colour sampler,
			any press mark - had no moment at which a second call could photograph it. Measured
			2026-08-27: two of that plug-in's main features could not be tested at all, and the
			reason was not the pressing but the absence of a shutter in the middle of it.
			THE HOLD BECOMES AS LONG AS THE PHOTOGRAPH TAKES, which is longer than holdMs asks
			for. That is stated in the answer rather than hidden, because a press held for half a
			second is a different gesture from a click and something may react to the difference.
			(2026-10-11) THE SHUTTER WAITS FOR THE PRESS TO BE TAKEN. Until then it went off on the
			 line after SendInput, which returns once the press is QUEUED - so the picture could show
			 the screen before InDesign had read the press at all. Another plug-in's Track mode peek (Shift + press:
			 the original version laid over the page) was photographed that way on 2026-10-11 and came
			 back without the overlay. Now: the press taken off the queue (the release watch's hook,
			 counting presses too), the thread back for its next message (the press handled, or the
			 tracker it started is running its own loop), then captureAfterMs more - and the answer
			 says how long each took.
		*/
		std::string	capture;
		int			captureMaxBytes;	///< ceiling on the base64, as the capture tool's max_bytes
		int			captureMaxPixels;	///< longest edge, as the capture tool's max_pixels
		int			captureAfterMs;		///< capture_after_ms: more ms before the picture, still held (0 to 5000)
		/** screen_rect, scale and gray, as the capture tool reads them (2026-10-28, another plug-in's cat paw run of 10-27: the press
			was photographed whole and cut with PowerShell, because only the target could be given). */
		KIDMCPCapture::Crop	captureCrop;
		int			captureScale;		///< 1 to 4
		bool		captureGray;

		/** capture_at=end (2026-10-18): with a path, the picture is taken at the drag's END - its last move taken and
			handled, 100 ms for the paint, then captureAfterMs - instead of after the press. For what a drag draws only
			while held and only once it has moved: another plug-in's rectangle and lasso. */
		bool		captureAtEnd;

		/** A DRAG: screen points the pointer passes through, in order, AFTER the press at (x, y)
			and BEFORE the release - the release happens at the last of them. Empty for a click.

			ADDED 2026-09-06 FOR THE BLUE PENCIL, and it is the first gesture this tool could not
			make: a stroke is press - move - release, and click had no move in it. The pointer is
			moved in small steps (no step longer than about eight pixels) so that a tracker receives
			a stream of moves the way it does from a hand, not one jump; stepMs is slept between
			steps. The END point is checked to be InDesign's before anything is pressed, like the
			start; the points between are not - a captured drag goes to the capturer wherever the
			pointer wanders, exactly as a person's does.
		*/
		std::vector<std::pair<int, int> >	path;
		int			stepMs;				///< milliseconds between steps of a drag; default 15
		/** drag_ms (2026-10-31, for a recording): the whole drag takes this long, eased in and out on Glide's curve and paced
			by time, frame by frame - instead of stepMs's march, whose 8 pixels every 15 ms caps the speed (another plug-in's video worked
			the curve out in its own script and could not get past that cap). 0: stepMs, what a tracker wants. */
		int			dragMs;

		KIDMCPCapture::Bits* captureBits;	///< capture's pixels too, when not nil - read_text reads the words in them, on the worker (2026-10-31)

		/** (2026-11-04, proposal 10) A last question once the point is InDesign's - after wait_ms - and before anything is pressed,
			as Keys asks its gate: send_input passes one that refuses when the caller is gone (KIDMCPHttp::CallerGone). nil asks
			nothing. */
		KeysGate*	gate;

		ClickRequest()
			: x(0), y(0), rightButton(false), middleButton(false), doubleClick(false), holdMs(0), waitMs(0),
			  captureMaxBytes(200000), captureMaxPixels(1400), captureAfterMs(0), captureScale(1), captureGray(false),
			  captureAtEnd(false), stepMs(15), dragMs(0), captureBits(nullptr), gate(nullptr) {}
	};

	/** Moves the real pointer to a screen point and presses there.

		@param request IN where, which button, how long, with what held, and whether to photograph.
		@param pngBase64 OUT the picture taken during the press, when one was asked for and taken.
		@param note OUT what was done, or why nothing was.
		@return true when the input was sent.
	*/
	bool Click(const ClickRequest& request, std::string& pngBase64, std::string& note);

	/** (2026-10-25, proposal 10-18 A of another plug-in's live run) Moves the real pointer WITHOUT pressing - send_input
		action=move: to (x, y), then through `path` in small steps (no step longer than about eight pixels, 15 ms apart, as
		a drag moves). For a hover a control reads from the pointer (a tooltip, a highlight), which a posted press does not
		give. Counted as this plug-in's own input (SendOurInput), so it is not a person's to unless_person_within.
		Gated on the switch like every real input; no foreground is needed - moving the pointer reaches whatever is under it.
		@return false with nothing moved when a point is off the virtual desktop; note says what was done. */
	bool Move(int x, int y, const std::vector<std::pair<int, int> >& path, std::string& note);

	/** (2026-10-29, two other plug-ins' videos) Moves the real pointer from where it stands to (x, y) over durationMs, EASED IN
		AND OUT (smootherstep) - slow away, quick in the middle, settling on the target - so a screen recording shows a hand's
		move rather than a jump or a march at one speed. Paced by TIME, frame by frame, not by Move's 8 px steps (which cap
		the speed and leave only the very end eased). durationMs 0 = from the distance (about 0.35 s for 200 px, 0.7 s for
		1000 px); 120 to 3000. No button. Gated on the switch like every real input; counted as this plug-in's own input.
		@return false with nothing moved when the point is off the virtual desktop or input is off; note says what was done. */
	bool Glide(int x, int y, int durationMs, std::string& note);

	/** One line for ping: how long since somebody who is NOT this plug-in touched this machine.

		IT EXISTS BECAUSE OF A WRONG CONCLUSION, not a hunch (2026-09-07, twice in one day). An
		instrument that records only THE LAST ONE - a status line, undoName, a panel's own DOM - does
		not record WHO caused it, so while a person is working alongside this server every such
		reading is ambiguous. One of those readings said a modifier had been held; it had been, by
		the person, and a design change to "carry Shift over from the first press" was almost made on
		the strength of it. The trap was already written down in that morning's own notes and was
		walked into anyway => THE PLACE TO PUT THE DEFENCE IS THE INSTRUMENT, NOT THE INTENTION.

		AND IT SUBTRACTS OUR OWN INPUT. GetLastInputInfo counts events this plug-in synthesised
		exactly as it counts a hand, so a bare reading is at its most confidently wrong immediately
		after send_input - the one moment somebody is certain to be reading it. The line says "none
		since my own send_input" in that case, which is a different fact and the true one.

		"HUMAN" MEANS "NOT MINE", which is what can actually be measured: another program driving
		 this desktop counts as a person here, and it should - the question being asked is "is
		 something other than me moving this machine", not "is a hand on the mouse".
		IT IS THE WHOLE DESKTOP, not InDesign: typing in another application counts. That too is
		 the intended meaning - somebody at this machine may come back to InDesign at any moment.
		click_widget does NOT count - MEASURED 2026-09-07 rather than reasoned: the desktop was held
		 quiet for 35 seconds first (the precondition is checked, not assumed), and three posted
		 presses each ran beside a do-nothing control pass. The idle time grew straight through all
		 six readings, 34.7s to 39.2s. Posted messages never enter the input queue, so nothing this
		 server does through click_widget can dress itself up as a person.
		 THE FIRST ATTEMPT AT THIS MEASUREMENT SAID THE OPPOSITE, because a person typed a message
		  while it ran - which is exactly the confusion this line exists to prevent, and the new line
		  was the thing that caught it.

		@return the line, or an empty string when Windows would not answer - then nothing is printed,
		        because a reading nobody took is not a reading of zero.
	*/
	std::string DescribeLastHumanInput();

	/** (2026-10-08, proposal E - send_input unless_person_within) Has a PERSON touched this machine within the last
		windowMs? "Person" as DescribeLastHumanInput means it: any input that was not this plug-in's own. Their last
		touch is kept from every reading that was not ours, above all the one taken just before each send - after it,
		GetLastInputInfo shows ours and a touch just before would be lost.
		@param why OUT when true: what was seen ("a person used this machine 4.2s ago"), or that the clock could not be
		       read - which is answered true as well: a caller asking to send only when nobody is there is not told
		       "nobody" by a reading that failed.
		@return true when the send should not go. */
	bool PersonWithinMs(DWORD windowMs, std::string& why);

	/** (2026-11-30 - KIDMCPDocWatch: a document that opened while a call ran, whose hand it most likely was) The two last
		inputs as ages: a person's - any input that was not this plug-in's, as DescribeLastHumanInput means it - and this
		plug-in's own real input (send_input; a posted click_widget is no input). -1 for one not seen in this run.
		@param personMs OUT milliseconds since a person's last input, or -1.
		@param oursMs OUT milliseconds since this plug-in's own last input, or -1. */
	void InputAges(long long& personMs, long long& oursMs);

	/** Brings InDesign to the front - the seventh method, the foreground-lock rule: a zero-length
		mouse move sent through SendInput makes this process the origin of the last input event,
		which is what Windows requires of a SetForegroundWindow caller. Nothing else is sent. The
		result is read twice, 200ms and 500ms later, and `note` reports both readings; true only
		when both say InDesign. Gated on the switch like every real input. (2026-09-06, after
		the six methods of 2026-08-27 all failed to LAST.) */
	bool Front(std::string& note);

	/** (2026-11-14) Gives the front back to the window Front() took it from - after real input, so that what a person
		types next, meant for the window they were in, does not go to InDesign (a "U" chose the Gap tool during a
		regression run, and a defect of InDesign's own in that tool ended it). No input is made: the front application
		may hand the front on. Nothing is done, and note says so, when no window was remembered, when it is gone, or
		when InDesign is not in front any more. Read twice, as Front() reads; true unless Windows refused. */
	bool Back(std::string& note);

	/** (2026-10-07) Is this a key Windows sends with the EXTENDED-KEY flag - the arrows and the navigation block
		between the main keys and the keypad (Home, End, Page Up/Down, Insert, Delete), the right-hand Ctrl and Alt,
		the Windows and Menu keys, Num Lock, the keypad's Divide, Print Screen, Break.
		WITHOUT THE FLAG IT IS ANOTHER KEY. Measured 2026-10-06 on another plug-in's result tree: DOWN / UP / END sent with the
		 virtual key alone never moved the selection, while .NET's SendKeys (which sets the flag) moved it at once - an
		 arrow without the flag is the keypad's 2 / 8 / 1 with Num Lock off, and InDesign's tree reads it so. Windows'
		 own menus read the virtual key alone, which is why DOWN ENTER on a context menu had worked (2026-08-27).
		 Both ways a key goes out ask here: send_input's real keys (KEYEVENTF_EXTENDEDKEY) and win32_controls'
		 posted ones (bit 24 of the lParam). */
	bool IsExtendedKey(unsigned int vk);

	/** (2026-12-09 - another plug-in's use-it run: answer_modal_dialog type wrote a ScriptUI field's Edit and the script still read its
		old text) Types chars into a Windows edit control as characters, posted (WM_CHAR) as send_input's text= types into a
		field that has the keyboard, and waits up to 2 s till the field's thread has taken them - so what reads the field
		next reads them. A field's owner sees typing so (InDesign's own, a script's ScriptUI edittext), where WM_SETTEXT
		changes the control alone. No real input: the switch does not gate it. A character replaces the selection, as
		typing does; 0x08 (Backspace) deletes it.
		@param said OUT how many went and whether they were taken. @return true when all were taken. */
	bool TypeChars(HWND field, const std::wstring& chars, std::string& said);
}

#endif // __KIDMCPSendInput_h__

// End, KIDMCPSendInput.h.
