//========================================================================================
//
//  IKIDMCPWindowQuery - the document windows and the palette tree, which are UI work, for the
//  model half: the layout windows hidden and shown (layout_windows hide / show), a page brought into
//  view (goto), one document brought forward (Activate - invoke_action's document), a view's place
//  kept and given back (remember / recall), the Pages panel's icons rebuilt, and - since 2026-09-25 -
//  the panels' places, shown, sized, moved and placed (the panel tool).
//
//  ***** WHY IT BEGAN. ***** (2026-08-31) run_extendscript's verify then wound the document back one
//  undo step, read the state, and wound it forward again, and the layout view FLICKERED with every
//  call; hiding the windows hid that. The rewind went on 2026-09-02 (verify reads a copy of the
//  database now) and the automatic hiding with it; layout_windows hide stays for a long run nobody
//  needs to watch. (This header said the flicker was the purpose until 2026-10-12.)
//
//  MEASURED FIRST, BUILT SECOND (2026-08-31). Two cheaper answers were tried and both failed,
//  which is why this interface exists at all:
//    - app.scriptPreferences.enableRedraw = false, the documented way to stop redrawing during a
//      script (IScriptPreferences.h:105, IGlobalScriptPreferences::SetEnableRedraw). It made NO
//      visible difference, and the reason is structural: the rewind runs AFTER the script has
//      finished, so "while executing scripts" no longer covers it. The same setting had already
//      failed to change anything in another plug-in on 2026-07-31 (78.8s against 79.7s).
//    - the scripting DOM's own window controls. minimize() works; maximize() works; but
//      restore() and assigning bounds DO NOTHING AND THROW NOTHING, in every state tested. A DOM
//      minimise is therefore a ONE-WAY TRIP, which is no use to anybody.
//  => The SDK has what the DOM does not: IDocumentPresentation::Minimize is a TOGGLE (its own
//    header says so), so one call in each direction and the state is readable beforehand.
//
//  AND IT DOES NOT MAKE ANYTHING FASTER, which was the question that started this. Measured on
//  the same document with verify+pixels: 395ms minimised against 372ms visible. Drawing was never
//  the cost - the same conclusion another plug-in reached when hiding its window saved 6%. This interface
//  removes a DISTRACTION, not a delay. Anybody reaching for it to speed something up is in the
//  wrong file.
//
//  ***** WHY IT LIVES IN THE UI HALF. ***** The predicates that pick out the layout windows -
//  FindPresCriteria::is_layout and its siblings, DocumentPresFindCriteria.h:80-88 - are declared
//  WIDGET_DECL, so using them links WidgetBin.lib. MODEL_PLUGIN_LINKLIST does not carry it and
//  must not: the guide tells model plug-ins to remove that library, and the last time this
//  codebase ignored that it cost six crashes in one afternoon (see IKIDMCPActionQuery.h, which is
//  the same story with a different interface). So the work happens where the library already is,
//  and this interface is how the model half asks for it.
//
//  THE SHAPE IS COPIED FROM IKIDMCPActionQuery DELIBERATELY. The UI half adds an implementation
//  to kSessionBoss through the AddIn directive - "A UI interface implementation can be added to a
//  model boss only via the AddIn directive in a UI plugin resource" (vol1-07, Object-Model Rules)
//  - and the model half queries for it and accepts nil. Two interfaces solving one problem the
//  same way is worth more than two inventions.
//
//  nil IS AN ANSWER, NOT A FAILURE: either the UI plug-in is absent, or this is a background
//  thread, where there are no windows to mind anyway.
//
//  THIS CAN ONLY BE ASKED FROM THE MAIN THREAD, like the action query. Tools answered by
//  KIDMCPMcp::HandleWithoutMainThread stay on a background thread by design, and a UI
//  implementation does not exist there.
//
//========================================================================================

#pragma once
#ifndef __IKIDMCPWindowQuery__
#define __IKIDMCPWindowQuery__

#include "IPMUnknown.h"
#include "KIDMCPID.h"		// IID_IKIDMCPWINDOWQUERY

#include <string>
#include <vector>
#include "UIDRef.h"		// UID

class IControlView;
class IDataBase;
class UIDRef;

/** WHICH POINT goes to the centre of the view: a coordinate, or - when none is named - the centre of the page.
	(Which corner of the page went to which corner of the view - the anchor, "the top-right of page 1" of
	 2026-09-01 - was part of this until 2026-10-13: unused for a month, it went in the tidy-up. page_x and
	 page_y name a point from a page's corner, centred.)
*/
struct ViewTarget
{
	/** true when the caller named a coordinate instead of (or as well as) a page. */
	bool	fHaveXY;

	/** Content (pasteboard) coordinates, IN POINTS.
		POINTS, NOT THE DOCUMENT'S UNITS. This machine's documents are in millimetres, so a bare
		 number here means something different from the same number in the Control panel - which
		 is why every report prints "pt" beside it (a script's pointSize in document units
		 is the same trap one layer up). */
	double	fX, fY;

	ViewTarget() : fHaveXY(false), fX(0.0), fY(0.0) {}
};


/** The windows and the palette tree on behalf of the model half, from the UI half where the
	predicates can be linked. Queried from kSessionBoss; nil when the UI plug-in is absent or on a
	background thread. (This description stood above ViewTarget until 2026-10-12.)

	LAYOUT WINDOWS ONLY, WHICH IS ALSO THE BETTER CHOICE (2026-08-31).
	 Minimising InDesign itself works and is one line, but it takes the panels and the toolbox with
	 it, and the application has to be dug back out of the taskbar. Minimising just the document
	 leaves everything a person - or a capture - might want to look at exactly where it was.

	THE STRINGS ARE std::string, as in IKIDMCPActionQuery, and for the same reason: what crosses
	 this boundary is an answer already formatted for a caller outside InDesign.
*/
class IKIDMCPWindowQuery : public IPMUnknown
{
public:
	enum { kDefaultIID = IID_IKIDMCPWINDOWQUERY };

	/** Reports every layout window with its document, and whether it is floating and minimised - and each of its
		views (both panes of a split window, 2026-10-19): where it is looking, and what that pane has selected (each
		pane has a selection of its own).
		@param out receives the listing, or the reason there is none.
		@return false when nothing could be read. An empty list is TRUE - "no documents are open"
		        is an answer, and reporting it as a failure would send the caller looking for a
		        fault that is not there.
	*/
	virtual bool Status(std::string& out) = 0;

	/** Gets every layout window out of sight.

		TWO STEPS, AND THE FIRST ONE IS NOT OPTIONAL: a presentation embedded in the application
		 container CANNOT be minimised - IDocumentPresentation.h:89-96 says so in as many words -
		 so anything still docked as a tab is floated first - a layout window that is attached is
		 put in its own window, then minimised - and the header agrees with it.

		@param out receives what was done to each window, or why nothing was.
		(A second parameter, newlyMinimized, counted for run_extendscript's automatic hiding; it went with
		 that hiding - nothing had read it since 2026-09-02 - on 2026-10-12. Both halves are rebuilt together.)
		@return false when no window could be minimised at all.
	*/
	virtual bool Minimize(std::string& out) = 0;

	/** Brings the minimised layout windows back.

		IT PUTS THEM BACK IN THEIR TABS when that is where they came from, which is the ordinary
		 case: Minimize remembers whether EVERY layout window was tabbed, and Restore consolidates
		 only then. Float() has no opposite here, so the way back is the menu action that gathers
		 ALL windows into one group - harmless when they all started that way, and a rearrangement
		 of somebody's workspace when they did not. When even one window was already floating,
		 they are left floating and the answer says why.

		@param out receives what was restored, or why nothing was.
		@return false when nothing could be restored.
	*/
	virtual bool Restore(std::string& out) = 0;

	/** Brings a page into view, and optionally changes the magnification.

		WHY THIS IS HERE AND NOT IN A SCRIPT: the scripting DOM can set zoomPercentage and
		 nothing else - there is no way to say WHERE a view is looking. Measured - and a script cannot
		 set where a layout view looks either.
		TWO STEPS, BECAUSE ONE IS NOT ENOUGH. MakeScrollToSpreadCmd (the SDK's own route, used by
		 sdksamples/dynamicmenu) moves to a SPREAD; on a facing-pages document that leaves the
		 wrong half of the spread in the middle of the screen. So the spread command runs first and
		 IPanorama centres the PAGE afterwards - which is the shape another plug-in arrived at independently
		 and another plug-in before it.
		IT DOES NOT DIRTY THE DOCUMENT, and that is measured rather than assumed: another plug-in checked
		 exactly this pair of operations across two documents on 2026-08-18 and both stayed clean.
		 Scrolling and choosing a spread are view state, not model state.

		@param pageOrdinal 1-based, IN DOCUMENT ORDER - the same counting capture uses, and NOT the
		       number printed on the page. 0 leaves the position alone and applies only the zoom.
		@param zoom "" leaves the magnification alone; "fit-page", "fit-spread" and "fit-all" ask
		       for the obvious things; a bare number is a percentage ("200").
		@param out receives what was done, or why it was not.
		@return false when nothing could be moved.
		@param where the point to centre: a coordinate, or (none named) the centre of the page.
	*/
	virtual bool Goto(int32 pageOrdinal, const std::string& zoom, const ViewTarget& where,
					  std::string& out) = 0;

	/** Brings one document's layout window to the front, so that whatever is done next to "the
		active document" is done to THIS one.

		WHY A TOOL NEEDS THIS AT ALL. A menu action works on the ACTIVE document. That is not a
		 habit of the plug-ins here, it is the application's ordinary shape, and other plug-ins
		 all inherit it - so "run that menu item against this document" is two operations, and
		 until 2026-09-05 the first of them had to be a run_extendscript whose entire body was a
		 bringToFront. Measured across one session of another plug-in: starting a comparison cost five calls, two
		 of which were nothing but that, and the session did it six times over.

		IT IS THE UI HALF'S WORK, AND NOT BY CONVENTION. A presentation is a panel; the model
		 half must not drive one.

		TWO CALLS, NOT ONE. MakeActive on its own leaves a TABBED window behind its neighbours,
		 so MakeFrontmostInTabGroup follows it: using only one of
		 them cost a bug.

		A CALLER THAT ASKED FOR A DOCUMENT AND GOT false MUST DO NOTHING FURTHER. Menu
		 commands fired after a failed activation land on whatever IS frontmost, which is the one
		 outcome worse than not running them: the caller believes it acted on one document and it
		 acted on another. invoke_action refuses the whole call for exactly that reason.

		@param docRef IN the document to bring forward.
		@param out OUT what was done, naming the window - a heuristic that picks the wrong one and
		       says nothing produces a confident answer about the wrong document.
		@return false when no layout window for that document could be found.
	*/
	virtual bool Activate(const UIDRef& docRef, std::string& out) = 0;

	/** Remembers where every layout view is looking, so that Recall can put it back.

		WHAT IT IS FOR: showing the user something costs them their place. A tool that scrolls
		 to page 40 to prove a point, and leaves them there, has taken something away from them
		 while trying to help - so the position is taken first and handed back afterwards.
		IT IS ONE SLOT, NOT A STACK: a second Remember overwrites the first.
		WRITTEN BY HAND, NOT IPanorama::SavePerspective/RestorePerspective. Unmeasured when this was
		 first written (no caller anywhere in the SDK, so measured on the live application), and MEASURED 2026-09-01 they restore nothing - so the zoom, the centre and the page are
		 kept and put back through the calls goto uses (KIDMCPUIWindows.cpp, ViewMark). (This said
		 "unmeasured" until 2026-10-12.)
	*/
	virtual bool Remember(std::string& out) = 0;

	/** Puts the views back where Remember found them. See Remember for the warnings. */
	virtual bool Recall(std::string& out) = 0;

	/** Rebuilds the Pages panel's thumbnails of `pages` now - purge by page UID, then redraw the
		panel - so that the mark tool's red "!" appears or disappears the moment a mark does.

		THE UI HALF'S WORK for the usual reason: the panel manager and the sub-panel widgets are the
		 interface. What is DRAWN into the thumbnail is the model half's (KIDMCPMarkPageAdornment);
		 this only makes the panel ask for it again (KIDMCPUIThumbnails.h has the measured rules).
		@param db IN the document.
		@param pages IN the pages whose icons may have changed - the caller unions the set before and
		       after the change, so a page that LOST its mark is purged too.
		@param out OUT how many were purged, or why none could be.
		@return false when the image cache could not be reached. */
	virtual bool RefreshPageThumbnails(IDataBase* db, const std::vector<UID>& pages, std::string& out) = 0;

	/** Where a panel sits in the palette tree, as one short token for the panels listing:
		"float@0x3101e c1/1 g1/1 t2/2" - the floating dock by its window handle (a docked one by its
		edge, "dock:right"), then the column, the tab group and the tab, each as position/count.
		" icons" is added when its column is collapsed to icons; " concealed"/" revealed" when the dock is
		in that mode; and, since 2026-10-03, " dockvis=0" (PaletteRefUtils::IsPaletteVisible of the dock
		is false), " closed" (GetIsClosed of the panel's container) and " floating=N" (IsPaletteFloating
		of the container, only when it disagrees with the dock's kind) - the answers a plug-in that
		remembers a palette's place decides by, readable without a diagnostic build.

		WHY THE LISTING NEEDED IT (2026-09-25). A person tabbed the Book panel into the floating
		 another plug-in's panel, and the listing could not say so: the Book panel read shown=0 floating at the same
		 rectangle as another plug-in, and only a photograph showed the two tabs "another plug-in | Book 1".
		 Two panels with the same dock and the same group are tabs of ONE palette; the same dock and a
		 different group are stacked in it.
		THE UI HALF'S WORK because PaletteRefUtils is WIDGET_DECL (PaletteRefUtils.h:45) - the same
		 library the predicates above need, which the model half must not link.
		NO "FRONT TAB" HERE: PaletteRefUtils has no call that names the active tab of a group, and
		 the listing's shown column already answers it (a tab behind another reads shown=0).
		@return "-" when the panel is in no palette, "?" when it cannot be asked. */
	virtual std::string PalettePlace(IControlView* panel) = 0;

	/** Why NO panel can be on screen, whatever each one's own state says - for the head of the panels
		listing. Empty when nothing stands in the way.

		WHY THE LISTING NEEDED IT (2026-09-28, another plug-in's regression run). InDesign's main window had
		 been MINIMIZED, and the listing still printed the toolbox as shown=1 - at x=-31999, the place
		 Windows parks a minimised window's children. Every panel row looked like an ordinary "not
		 shown" and a whole run was lost looking for the fault inside another plug-in. The panel manager answers
		 for a panel inside its palettes; nothing it says covers the frame they all live in.
		THE FRAME IS FOUND THROUGH THE PALETTE TREE (the application container's window, then its
		 root) - not by the largest-unowned-window guess KIDMCPCapture has to make from the model half.
		THE PALETTE SYSTEM AS A WHOLE is PaletteRefUtils::IsEntirePaletteSystemHidden. Whether the Tab
		 key sets that same flag is NOT measured (the Tab key goes through ShowHidePalettes, a
		 different call); the line says only what the flag says. */
	virtual std::string PaletteSystemState() = 0;

	/** Puts one panel on screen BY ITSELF - the panel tool's action=show and action=fold (the show_panel
		tool until 2026-10-01) - and says every step it took.

		WHY A TOOL NEEDS THIS AT ALL (2026-09-28). A panel folded into a dock's icon column is not
		 on screen, and nothing a script or an action can do brings it out to stay: the Window menu's
		 own item (invoke_action) reads checked=false afterwards, the DOM's Panel.visible=true reads
		 false afterwards, and a click on the icon opens a DRAWER that folds again the moment
		 something else is clicked. The drawer is what misled a person and then me: while open it
		 lists as "float@..." like a floating palette.
		THE STEPS, EACH TAKEN ONLY WHEN ITS CONDITION HOLDS, IN THIS ORDER: InDesign's main window
		 restored (it was minimised); the whole palette system shown (it was hidden - but never on
		 the Home screen, where hiding the panels is InDesign's own doing); the panel's COLUMN
		 unfolded from icons (PaletteRefUtils::SetTabPaneMode - the call another plug-in's book-panel memory has
		 used since 2026-09-25); its palette un-minimised; the panel itself opened
		 (IPanelMgr::ShowPanelByWidgetID). Then the layout is forced and the panel asked again.
		UNFOLDING IS A CHANGE TO THE USER'S WORKSPACE, AND IT TAKES THE WHOLE COLUMN: the mode belongs
		 to the tab pane, so every panel in that column unfolds with it. The answer names them, and
		 action=fold puts the column back.
		@param widgetID IN the panel, as the panels listing prints it.
		@param fold IN false = bring it out (above); true = fold its column back into icons - the way
		       back from an unfold, and nothing else: a panel the unfold also had to OPEN stays open
		       (measured 2026-09-28 on the Pages panel - its palette was left on screen as an icon strip,
		       and the answer of the opening call says so).
		@param out OUT the panel's place before and after, and every step taken.
		@return true when the panel ends up shown (fold: when its column ends up in icons). */
	virtual bool ShowPanel(uint32 widgetID, bool fold, std::string& out) = 0;

	/** Sizes one panel - the panel tool's action=size - and says what size it ended up.

		WHY A TOOL NEEDS THIS AT ALL (2026-10-01, another plug-in's regression run). After another plug-in's model/UI
		 split its panel's widget id moved, so the panel was no longer in the saved workspace and came up
		 at its resource size - and a tree builds widgets for the rows on screen only, so three cases
		 read 15 rows where their golden answer had 27 (the 15 were the golden's first 15 exactly). The
		 Panel object of the DOM has no size, and the only other hand was a person's drag. A run that
		 sets the height first reads the same rows every time.
		THE ROUTE DEPENDS ON WHETHER THE PALETTE FLOATS - another plug-in's code (from linksui's
		 LinksUIUtils.cpp): floating, the panel's own view is resized, through ConstrainDimensions
		 (IControlView.h: the client asks first); docked, the palette is asked through
		 PaletteRefUtils::SetPaletteSize, after IOWLPaletteSizer::UpdateOWLPaletteSizes - its min/max are
		 otherwise those of the last resize.
		THE REQUEST IS THE PANEL'S SIZE - what decides how many rows are on screen. Floating, that is the
		 size the panel's view is given. Docked, the palette is asked by the CHANGE (a delta, as another plug-in
		 does): a docked palette is not the size of the panel inside it (it carries the tab strip), so the
		 panel's size given to SetPaletteSize would be off by that strip.
		A FLOATING PANEL THAT WOULD GROW OFF THE SCREEN IS MOVED UP (its floating window, as far as the
		 top of the screen's palette area) rather than shrunk as another plug-in does - the caller asked for a height.
		A REQUEST MAY NOT BE MET (PaletteRefUtils.h: "Due to layout constraints, the requested size may
		 not be possible"): the panel's own limits, a dock's column shared with other panels. The answer
		 gives the size before and after, and says so when the result is not what was asked.
		@param widgetID IN the panel, as the panels listing prints it.
		@param width IN the panel's new width in pixels; 0 = leave it.
		@param height IN the panel's new height in pixels; 0 = leave it.
		@param out OUT the panel's size and place before and after, and the route taken.
		@return true when the panel ends up the size asked for. */
	virtual bool SizePanel(uint32 widgetID, int32 width, int32 height, std::string& out) = 0;

	/** Moves one FLOATING panel - the panel tool's action=move (2026-10-01, the same day as size).

		WHAT MOVES IS THE PANEL'S FLOATING WINDOW (the floating dock, tab strip included), through
		 PaletteRefUtils::SetPalettePosition - whose precondition is a floating palette (Dock, Toolbar or
		 ControlBar, PaletteRefUtils.h:364). x and y are that window's top-left in screen pixels.
		A DOCKED PANEL IS REFUSED, NOT MOVED: its place is its dock's column, and "moving" it means
		 floating it or putting it in another dock or tab group - PlacePanel's actions (2026-10-03). The
		 refusal names where the panel is.
		A FLOATING PANEL FOLDED INTO ICONS IS MOVED (2026-10-03): it reads shown=0, but its floating window
		 is on screen as an icon strip - refusing it ("not on screen") cost a show, a move and a fold.
		THE SCREEN IS NOT ENFORCED: a place partly off the screen is done as asked (a caller may mean it -
		 a second monitor, a panel parked out of the way) and the answer says so.
		@param widgetID IN the panel, as the panels listing prints it.
		@param x IN the floating window's new left edge, screen pixels.
		@param y IN its new top edge, screen pixels.
		@param out OUT the window's rectangle before and after, and what was done.
		@return true when the window's top-left ends up where it was asked. */
	virtual bool MovePanel(uint32 widgetID, int32 x, int32 y, std::string& out) = 0;

	/** Places one panel in the palette tree - the panel tool's action=tab / stack / dock / float
		(2026-10-03, the placing actions this tool was waiting for; APPENDED LAST, the vtable rule).

		WHY IT EXISTS (another plug-in's block 16 recheck). Every arrangement a test needed - the Book panel
		 tabbed into another plug-in's floating panel, alone in a column of the right dock, folded into an icon
		 column - could only be made by writing another plug-in's own settings file and restarting InDesign (four
		 times that day), or by a person's drag. These are the four moves the palette tree has:
		   tab    into the tab group of the panel `with`, at tab position `at` (1-based; 0 = the end)
		   stack  as a tab group of its own just below the tab group of `with`, in that column
		   dock   as a column of its own in the dock on `side` (left / right / top / bottom), at column
		          position `at` (1-based; 0 = the end)
		   float  as a floating palette of its own, its window's top-left at x, y when they are given
		THE PALETTE TREE IS MOVED, THE WAY ANOTHER PLUG-IN'S BOOK PANEL PLACEMENT MOVES IT (measured there 09-25..27):
		 PaletteRefUtils::ReparentPalette for a tab or a tab group, NewTabPaneInDock for a column - and
		 when NewTabPaneInDock does not take the toolbox as "before" it is moved there afterwards (the
		 same fix-up). A panel sharing its tab group with others moves alone: a tab group is made for it
		 (NewTabGroupPalette). float uses NewFloatingTabGroupContainerPalette, and the answer says what
		 that call handed back - it had not been measured before this.
		REFUSED: a panel in no tab group (closed - panel action=show first; the toolbox; the Control
		 panel); tab/stack into the palette of a `with` that is not on screen (the panel would leave the
		 screen with it); a placement onto itself.
		A PLACEMENT THAT IS ALREADY SO IS LEFT ALONE - ReparentPalette is never asked to put a palette
		 before itself (PaletteRefUtils.h:203-210 promises nothing for that; another plug-in measured it happening).
		@param widgetID IN the panel to place, as the panels listing prints it.
		@param how IN "tab", "stack", "dock" or "float".
		@param withWidgetID IN tab / stack: the panel to go beside.
		@param at IN tab: the tab position, dock: the column position, both 1-based; 0 = at the end.
		@param side IN dock: "left", "right", "top" or "bottom".
		@param hasXY IN float: whether x and y were given.
		@param x IN float: the new floating window's left edge, screen pixels.
		@param y IN float: its top edge.
		@param out OUT the place before and after, every step taken, and NOT AS ASKED when it is not so.
		@return true when the panel ends up where it was asked to go. */
	virtual bool PlacePanel(uint32 widgetID, const std::string& how, uint32 withWidgetID, int32 at,
							const std::string& side, bool hasXY, int32 x, int32 y, std::string& out) = 0;

	/** Does this document have a window - any presentation at all (2026-10-10, APPENDED LAST, the vtable rule)?
		WHY IT EXISTS (another plug-in's test of the same day). A document open with NO window is invisible: nobody can see it,
		 close it by hand, or save it, and it keeps its .indd locked. A plug-in that reopens a closed document windowless
		 and fails to give it back leaves exactly that - another plug-in did, after a jump whose window would not come forward, and
		 nothing on screen said so. ping's documents line asks this of every open document (KIDMCPDocWatch::ActiveLine)
		 so a hidden document is named the moment one is there.
		The SDK's own "any presentation" predicate, FindPresCriteria::accept_all - the question another plug-in's and another plug-in's UI halves
		ask for the same reason; its implementation is in WidgetBin, which is why the model half cannot ask it itself.
		@param db IN the document's database (nil = false).
		@return true when the document has at least one presentation. */
	virtual bool DocumentHasWindow(IDataBase* db) = 0;

	/** Opens or closes panels by their widget ids (2026-10-23, the panel tool's action=uncover / restore -
		KIDMCPUncover.h; APPENDED LAST, the vtable rule). IPanelMgr::ShowPanelByWidgetID (without the keyboard - a
		person may be typing elsewhere) or HidePanelByWidgetID - the Window menu's own items; the layout is forced once
		after. HidePanelByWidgetID hides the palette that holds the panel (IPanelMgr.h): a panel sharing its tab group
		goes with it. Nothing else is moved.
		@param widgetIDs IN the panels.
		@param show IN true = open them, false = close them.
		@param out OUT one line a panel: its name, and shown before and after.
		@return true when every panel ends up as asked. */
	virtual bool ShowHidePanels(const std::vector<uint32>& widgetIDs, bool show, std::string& out) = 0;

	/** Draws a shown panel again, whole (2026-10-28, the panel tool's action=redraw - another plug-in's canvas run of 10-25
		hid and showed the panel to make it draw again, which moves the window; APPENDED LAST, the vtable rule).
		IControlView::Invalidate on the panel's view - what InDesign's widgets ask for themselves - so every widget in it
		draws at InDesign's next paint, which comes before the next call is answered.
		@param widgetID IN the panel.
		@param out OUT what was done, or why nothing was (no such panel; not shown).
		@return true when it was invalidated. */
	virtual bool RedrawPanel(uint32 widgetID, std::string& out) = 0;

	/** Brings one page item into view - zoomed in with the item at the view's centre (measured 2026-10-28: the centre
		layout_windows status reads is the item's, within a point; the header says "centered on the page") (the C++ strengths plan T4,
		layout_windows goto item=; APPENDED LAST, the vtable rule). InDesign's own "show this item" -
		IShowPageItemUtils::Show, the Layers panel's Select and Zoom. Show SELECTS the item (measured): the selection is
		put back after - nothing stays nothing, page items are selected again; text or cells cannot be, and it says so.
		@param db IN the active document's database. @param item IN a page item of it.
		@param out OUT what was shown, or why it could not be (InDesign names the reason: a hidden layer, overset text,
		       hidden conditional text, an inactive state, a hidden spread, ...).
		@return true when it was shown. */
	virtual bool ShowItem(IDataBase* db, UID item, std::string& out) = 0;

	// ---- A PANEL'S BOX AND ITS CLOSE BOX (2026-12-08, panel.kesScreenBounds and panel.kesClosed written). APPENDED LAST.

	/** Where a panel is drawn: its own view's rectangle in SCREEN pixels - the box the panels listing prints, the size
		SizePanel sets. Main thread only.
		@param widgetID IN the panel, as the panels listing prints it.
		@param why OUT when false: no such panel, or it is not on screen (closed, hidden, a tab behind another, its column
		       folded into icons).
		@return true when the panel is on screen and its box is known. */
	virtual bool PanelBox(uint32 widgetID, int32& left, int32& top, int32& right, int32& bottom, std::string& why) = 0;

	/** Gives a panel on screen a box: its width and height through SizePanel (the panel's own limits and its dock's column
		hold, as there - what it ended up as is PanelBox's to say), then, a floating panel, its window moved by as much as the
		panel's top-left stands from where it was asked (MovePanel). A DOCKED PANEL ASKED TO ANOTHER PLACE IS REFUSED BEFORE
		ANYTHING CHANGES: its place is its dock's column; given its present top-left it is sized.
		@param why OUT when false: why nothing was done.
		@return true when the panel was asked. */
	virtual bool SetPanelBox(uint32 widgetID, int32 left, int32 top, int32 right, int32 bottom, std::string& why) = 0;

	/** Closes one panel as the close box of its tab does, or opens it again: PaletteRefUtils::ChangeIsClosed of the panel's
		container. MEASURED 2026-12-08 (the Layers panel tabbed with Links):
		marked closed, the panel alone goes - its tab group's other panel stays, where HidePanelByWidgetID (ShowHidePanels)
		hides the palette with every tab in it - and GetIsClosed reads true; the mark taken off, the panel is not shown by that
		alone, so opening is the mark off and then IPanelMgr::ShowPanelByWidgetID (without the keyboard). Already as asked:
		nothing is done.
		@param why OUT when false: no such panel, one InDesign does not let be closed (CanClose), or the mark did not change.
		@return true when the mark ends as asked. */
	virtual bool ClosePanel(uint32 widgetID, bool closed, std::string& why) = 0;

	// ---- THE COMMAND LOG'S WINDOW (2026-12-13, app.kesShowCommandLog()). APPENDED LAST.

	/** Opens the command log's window (KIDMCPUILogDialog::Open) - or brings it to the front when it stands. Main thread only (a
		script's call).
		@param why OUT when false: why it is not open now - InDesign has no dialogs here (no user interface), its window is
		       closing at that moment, or InDesign did not make it.
		@return true when the window stands, opened now or open already. */
	virtual bool OpenCommandLog(std::string& why) = 0;
};

#endif // __IKIDMCPWindowQuery__

// End, IKIDMCPWindowQuery.h.
