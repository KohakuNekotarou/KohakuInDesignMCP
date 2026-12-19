//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign UI (KIDMCPUI) - Repeat Last Action's rules: what may be recorded, and the words the windows show.
//
//  NO SDK TYPE IN HERE, ON PURPOSE (2026-11-17), so the rules are tested outside InDesign
//   (a test program) - and since 2026-11-24 they are the Rust part's (rust/kid-repeat;
//   KIDMCPUIRepeatRules.cpp hands each question on). The callers turn the SDK's types into these - an ActionID's number, an IDataBase*'s
//   address - and do everything that talks to InDesign (KIDMCPUIRepeat.cpp).
//
//========================================================================================

#ifndef __KIDMCPUIRepeatRules_h__
#define __KIDMCPUIRepeatRules_h__

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace KIDMCPUIRepeatRules
{
	/** Where an action that was just done came from, as far as its post-notification tells. */
	struct Context
	{
		bool fWidgetGiven;		///< DoAction's widget was not nil: from a panel (its menu, a button, a right-click in it)
		bool fScriptActive;		///< a script is running (IScriptUtils::IsScriptActive): a script's action, not the person's
		bool fOwnCallOnMainThread;	///< a call of this plug-in's runs on the main thread (invoke_action, a script): the client's, not the
									///<  person's. Real input (send_input) is not one: InDesign takes it as a person's (2026-11-17)
		bool fNamed;			///< the action has words to show (a row with none would stand empty in a window)
		std::string fArea;		///< the action's area as InDesign keeps it - the key, untranslated ("KBSCE Object menu: Arrange: ",
								///<  ActionDefs.h's k...ActionArea): which menu or keyboard group it is the person's choice in
		bool fChangedNothing = false;	///< (2026-11-17) its front document's undo history the same after it as before it
										///<  (ChangedTheDocument): a save, a copy, a window opened, a dialog left without OK
	};

	/** What Judge made of an action just done - recorded, or the reason it was not (KIDMCP's inspect_ui heard=true says it). */
	enum Verdict
	{
		kRecorded = 0,
		kScripts,			///< a script was running
		kToolCall,			///< a call of this plug-in's on the main thread (the client's)
		kNoWords,			///< no name to show
		kMined,				///< one of the seven whose state read crashes InDesign
		kOwnBand,			///< this plug-in's own (either half)
		kRefused,			///< undo, redo, or one that runs without checking its target
		kTypingOrMoving,	///< typing and moving about - IsTypingOrMovingAbout (never watched, so normally never judged)
		kFromAPanel,		///< from a panel, neither made for the menu bar nor one of the panel items allowed
		kChangedNothing,	///< (2026-11-17) it changed nothing in the front document - Context::fChangedNothing
		kNoVerdict			///< (2026-11-24) the rules could not be asked at all (a fault of the Rust part, rust/kid-repeat, where
							///<  they are since that day): nothing is recorded. Judge alone gives it; the rules themselves never do
	};

	/** A verdict in words, for the heard listing. */
	const char* VerdictWords(Verdict v);

	/** The front document's undo history at one moment (ICmdHistory - KIDMCPHistorySeal's own, read by the UI half): which document
		(its database's address; 0 with none), how many undo steps, how many redo steps, the top undo step's name. */
	struct HistorySeal
	{
		std::uintptr_t	fDoc = 0;
		std::int32_t	fUndo = 0;
		std::int32_t	fRedo = 0;
		std::string		fTop;
	};

	/** (2026-11-17) Did what ran between before and after add a step to the front document's undo history - an edit, which is
		what Repeat Last Action records? The same document (none, or another in front - New, Open, Close - is no edit); a step
		there still; no more to redo than before (an Undo puts one there); and more steps, or another on top (a step added while
		a low-memory purge took old ones away keeps the count; a purge alone leaves the top as it was). A save, a copy, an export,
		a window opened, a dialog left without OK, File > Revert (its history let go of) add none. */
	bool ChangedTheDocument(const HistorySeal& before, const HistorySeal& after);

	/** A seal taken in an action's pre-notification, waiting for its post-notification. */
	struct Before
	{
		std::int32_t	fId = 0;
		HistorySeal		fSeal;
	};
	/** At most this many held: a pre-notification whose post never came (the action threw) goes with the oldest. */
	const std::size_t kBeforesKept = 16;
	/** Holds seal for id, the newest last. */
	void PushBefore(std::vector<Before>& befores, std::int32_t id, const HistorySeal& seal);
	/** The seal held for id (the newest such) into seal, taken out with everything held after it (an action run inside it whose
		post never came) - false, nothing taken, when none is held for id. */
	bool TakeBefore(std::vector<Before>& befores, std::int32_t id, HistorySeal& seal);

	/** Is this typing or moving about - Return, Backspace, the arrows in text, a cursor move or a select, a table cell's move,
		an object nudged, Select All, a tool chosen, a zoom or a scroll, a view or window menu's item? (2026-11-17: Return and
		Backspace were being recorded as the last action.) Never watched: nothing to do again, and a
		watch on every keystroke costs while a person types. By the area InDesign files it in (the Keyboard Shortcuts dialog's
		product areas) and, where one area holds commands too ("KBSCE Text and Tables"), by the bands of ids that move and select
		(InDesign 21's, read 2026-11-17 - a probe). */
	bool IsTypingOrMovingAbout(std::int32_t id, const std::string& area);

	/** Is the area a menu-bar menu's ("KBSCE Object menu", "KBSCE Table menu: Insert: ")? An action filed there is chosen on the
		menu bar with no widget at all, so it is made to run without one - and done again the same way it is safe, wherever the
		person chose it this time (a right-click menu's Arrange or Transform is the menu bar's own action). A panel's menu
		("KBSCE Palette Menus: ...") is not one. */
	bool MadeForTheMenuBar(const std::string& area);

	/** The seven actions whose state READ takes InDesign down - the Character panel's "set" entries 26996 to 27002 (2026-08-29,
		measured through eight entry points). Nothing may read their state, so nothing
		records them or fires them. */
	bool IsMinedAction(std::int32_t id);

	/** May the action just done be the last action? A person's only - not a script's, not a tool call's - with words to show;
		never one of refused (undo, redo, the Links properties panel's four), never
		this plug-in's own (both bands, inclusive), never a mined one, never typing or moving about. FROM A PANEL (a widget came
		with it) only when its area is a menu-bar menu's (MadeForTheMenuBar) or it is one of allowedFromPanel: done again it has no
		panel, and a panel's own item may take its target from the panel that fired it (2026-11-17, the re-check - each one allowed
		was done again without its panel and did what its panel does). */
	Verdict Judge(std::int32_t id, const Context& c, const std::vector<std::int32_t>& refused,
		const std::vector<std::int32_t>& allowedFromPanel, std::int32_t ownBandLo, std::int32_t ownBandHi, std::int32_t modelBandLo,
		std::int32_t modelBandHi);

	/** A menu item's words as a person reads them, from InDesign's name for it (UTF-8, translated already): a lone "&" (the
		keyboard accelerator) taken out and "&&" made one "&", a closing "..." or U+2026 taken off, the blanks at the ends too. */
	std::string CleanName(const std::string& utf8);

	/** One thing the person did that Repeat Last Action can do again. */
	struct Record
	{
		std::int32_t	fKind;			///< 0 = an action, 1 = a style applied
		std::int32_t	fActionId;		///< an action's id (fKind 0)
		std::uintptr_t	fDb;			///< a style's document: its IDataBase*'s address - compared, never followed (fKind 1)
		std::uint32_t	fStyleUid;		///< a style's UID (fKind 1)
		std::int32_t	fStyleKind;		///< 0 paragraph, 1 character, 2 object, 3 table, 4 cell; 5 a condition added to the text's, 6 a
									///< condition with the others taken off (fKind 1)
		bool			fOnASelection;	///< something was selected when it was done (MayDoAgain)
		std::string		fStyleKey;		///< a style's full path, untranslated (IStyleGroupHierarchy::GetFullPath(kFalse) - a group's
										///<  name, U+E00B, the style's), UTF-8: THE SAME STYLE IN EVERY DOCUMENT (2026-11-17). Empty until
										///<  the style is named (at the column's rebuild)
		std::string		fName;			///< the words its item shows
	};

	/** The text overrides a clear took off - kClearTextAttrCmdBoss's strand (IApplyStyleData::GetStrandID). */
	enum { kClearsParagraph = 1, kClearsCharacter = 2 };

	/** A person's clear of the text's overrides that came with no action (a style panel's Clear Overrides button runs its
		kClearTextAttrCmdBoss itself - measured 2026-11-17), held until the next idle: an action's post-notification that comes
		first says the clear was that action's own (the panel menu's Clear Overrides runs the same commands) and drops it. */
	struct PendingClear
	{
		int fMask = 0;		///< kClearsParagraph | kClearsCharacter
	};
	void NoteClear(PendingClear& p, int strand);
	void ActionHeard(PendingClear& p);
	/** What was cleared (0 = nothing held), and the hold let go. */
	int TakeClear(PendingClear& p);

	/** Puts r first in recent: the same thing earlier in the list is taken out (an action by its id; a style by its kind and
		full path when both are named - whichever document - else by its document, UID and kind), and the list keeps the newest
		most. */
	void Remember(std::vector<Record>& recent, const Record& r, std::size_t most = 10);

	/** Named at the rebuild, two records may turn out to be one style (applied in two documents): the newest is kept.
		@return whether any was taken out. */
	bool MergeSameStyles(std::vector<Record>& recent);

	/** A style's full path as a person reads it: the group separator (U+E00B) written ":" ("G1:Head"). */
	std::string ShownPath(const std::string& path);

	/** May r be done again now? One done on a selection only on a selection: with nothing selected InDesign's text and object
		commands set the DOCUMENT'S DEFAULTS instead (2026-11-17, measured: Paragraph Styles > Clear Overrides and Underline with
		nothing selected made the defaults [No Paragraph Style] and underlined) - "again" is not that. */
	bool MayDoAgain(const Record& r, bool selectionNow);

	/** A closing document's styles let go of it - at its close, not later: its database's address may be the next document's.
		and a record kept by it would name that one's style of the same UID. A named style
		stays, by its name only (address and UID 0 - another document may have it); one not named yet goes.
		@return whether any was changed or taken out. */
	bool ForgetDocument(std::vector<Record>& recent, std::uintptr_t db);

	/** What the column's slot n does: the record SHOWN there when the column was last put on the bar - not what recent holds
		now. Between a record and the column's rebuild (kQuietMs, longer while a menu is open) recent has moved on, and slot n of
		it is not what the person read in slot n. nullptr when slot n showed nothing. */
	const Record* InSlot(const std::vector<Record>& shown, std::int32_t slot);

	/** A style's words: Paragraph Style "X", Character Style "X", Object Style "X", Table Style "X", Cell Style "X" - and a
		condition's (2026-11-17, kinds 5 and 6): Condition "X" (added to the ones the text has), Condition "X" Only (the others
		removed - an Alt+click on the Conditional Text panel). */
	std::string StyleWords(std::int32_t styleKind, const std::string& styleName);

	/** (2026-11-17) The key a window's row shows beside its words, from its action's shortcuts (contexts[i] holds keys[i], as
		IShortcutManager lists them): the default context's first, else the first of any - empty when it has none. */
	std::string ShownShortcut(const std::vector<std::string>& contexts, const std::vector<std::string>& keys);
}

#endif // __KIDMCPUIRepeatRules_h__
