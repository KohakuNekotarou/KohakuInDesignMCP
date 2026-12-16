//========================================================================================
//
//  KIDMCPUIWindows.cpp
//
//  The layout windows and the palette tree, for the model half (IKIDMCPWindowQuery): hidden and
//  shown, a page brought into view, a document brought forward, a view's place kept and given back,
//  the Pages panel's icons rebuilt, the panels shown, sized, moved and placed. See
//  IKIDMCPWindowQuery.h for why this is here rather than in the model half, and for the two cheaper
//  answers that were measured and rejected first. (The first line here said the purpose was verify's
//  rewind flicker - a route deleted on 2026-09-02 - until 2026-10-12.)
//
//  THE ONE THING TO KNOW BEFORE EDITING: Minimize() IS A TOGGLE, and so is Maximize().
//  IDocumentPresentation.h:94-96 says "toggle it's minimized state" in as many words. So every
//  call here is guarded by the matching IsMinimized() / IsFloating() question rather than being
//  fired blind - calling the toggle on a window that is already where you want it puts it back
//  where you do not. That is also what makes Restore possible at all: the DOM's restore() does
//  nothing in any state (measured 2026-08-31), while a second Minimize() undoes the first.
//
//  WHY FLOATING COMES FIRST. A presentation embedded in the application container cannot be
//  minimised - IDocumentPresentation.h:89-96 states it as a fact about the platform, not as a
//  policy - so a document still docked as a tab has to be floated before it will go anywhere.
//  (That reading of the problem came first, before the header was read.)
//
//  RESTORE PUTS THEM BACK IN THEIR TABS WHEN THAT IS WHERE THEY CAME FROM. Float() has no
//  opposite in IDocumentPresentation, so the way back is the menu action that consolidates
//  windows (kOWLConsolidateToGroupActionID, AppUIID.h:1448) - and that one gathers ALL of them
//  into a single group. So it is fired only when EVERY layout window was tabbed before we
//  started: a window the user had deliberately floated must not be dragged in with ours. The
//  arrangement is remembered at minimize time because by restore time everything is floating,
//  by our own doing, and there is nothing left to read.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface headers:
#include "IActionManager.h"				// PerformAction - putting the windows back in their tab group
#include "IActiveContext.h"				// what PerformAction is performed against
#include "IApplication.h"				// QueryActionManager
#include "IDocument.h"					// GetName - what the answer calls each window
#include "IDocumentPresentation.h"		// IsFloating / Float / IsMinimized / Minimize
#include "IDocumentUIUtils.h"			// FindPresentationsForDocument
#include "ISession.h"					// GetExecutionContextSession
#include "IPanelMgr.h"					// GetPaletteRefContainingPanel - where a panel sits (PalettePlace)
#include "IDocumentList.h"				// GetDocCount - no document = the Home screen (ShowPanel)
#include "IMonitorInfo.h"				// GetPaletteAreaRect - a panel sized off the screen is moved back on (SizePanel)
#include "PaletteRef.h"
#include "PaletteRefUtils.h"			// the palette tree (WIDGET_DECL - which is why PalettePlace is here)
#include "AppUIID.h"					// kOWLConsolidateToGroupActionID

#include "IControlView.h"				// the layout view a panorama belongs to
#include "IPanelControlData.h"			// FindWidget - a window's layout pane(s), by WidgetID
#include "ICounterControlData.h"		// where a window's scroll bars stand (Status, 2026-10-28)
#include "IShowPageItemUtils.h"			// ShowItem - InDesign's own Select and Zoom (2026-10-28) ...
#include "ILayoutSelectionSuite.h"		// ... and the selection it changes, put back (SnpSelectShape's way)
#include "LayoutUIID.h"					// kLayoutWidgetID / kLayoutSecondaryPanelWidgetID
#include "IPanorama.h"					// where a view is looking, and the only way to move it
#include "IWidgetParent.h"				// a split pane's panorama lives on its parent
#include "ILayoutControlData.h"			// GetSpreadRef / GetDocument / FitSetting
#include "ILayoutCmdData.h"				// what kSetSpreadCmdBoss is given
#include "ILayoutUIUtils.h"				// MakeZoomCmd - the command the UI's own zoom field uses
#include "ILayoutViewUtils.h"			// GetAllLayoutViews
#include "IPageList.h"					// GetPageCount / GetNthPageUID
#include "IHierarchy.h"					// GetSpreadUID - which spread a page is on
#include "IGeometry.h"					// the page rectangle, before it is converted
#include "IGeometryFacade.h"			// GetItemBounds, in pasteboard coordinates
#include "ICommand.h"
#include "IDataBase.h"
#include "ISpread.h"					// the spread that holds a page - kSetPageCmdBoss wants it in the item list
#include "IUIDData.h"					// and the page itself, which is what makes it a PAGE command
#include "SpreadID.h"					// kSetPageCmdBoss / kPageBoss / kSpreadBoss
#include "ISelectionUtils.h"			// QueryViewSelectionManager - a pane's own selection (Status)
#include "ISelectionManager.h"			// SelectionExists - what kind of thing that selection holds
#include "ILayoutHitTestSuite.h"		// its page items, reached through the layout hit-test suite ...
#include "IConcreteSelection.h"			// ... that suite's concrete selection ...
#include "ITableTarget.h"				// a cell selection's table (DescribeCellSelection) - the public way
#include "ILayoutTarget.h"				// ... GetUIDList(kStripStandoffs)
#include "TextEditorID.h"				// kTextSelectionBoss
#include "TablesUIID.h"					// kTableSelectionBoss
#include "ITextTarget.h"				// a text selection's story and range (another plug-in's ReadTextSelection's way)
#include "ITextModel.h"					// ... its characters
#include "TextIterator.h"
#include "ITableSelectionSuite.h"		// a cell selection's table and area
#include "ITableModel.h"				// ... its cells, a merged one counted once

// General includes:
#include "DocumentPresFindCriteria.h"	// FindPresCriteria::is_layout  (WIDGET_DECL - see the header)
#include "CPMUnknown.h"
#include "CmdUtils.h"					// CreateCommand / ProcessCommand
#include "ErrorUtils.h"					// GlobalErrorStatePreserver - a failed move must not take later commands down
#include "PersistUtils.h"				// ::GetUIDRef / ::GetDataBase
#include "PMRect.h"
#include "PMPoint.h"					// PBPMPoint (a typedef of PMPoint)
#include "PMString.h"
#include "UIDList.h"
#include "Utils.h"
#include "K2Vector.h"

// The palette sizer of a docked panel (SizePanel). In source/open, reached the way another plug-in's code
// reaches it - the SDK's own OpenTestHeader.h lists it as meant to compile from
// outside source/open. Its IID is AppUIID.h's (included above).
#include "../../open/interfaces/ui/IOWLPaletteSizer.h"

// Project includes:
#include "KIDMCPUILogDialog.h"			// OpenCommandLog - the command log's window (app.kesShowCommandLog)
#include "widgetid.h"					// IID_IPANORAMA

#include <windows.h>				// GetAncestor - a floating dock named by its window (PalettePlace)
#include <sstream>
#include <vector>
#include <string>

// Project includes:
#include "IKIDMCPActionQuery.h"			// IsEnabled - asked before Consolidate All Windows is pressed
#include "IKIDMCPWindowQuery.h"			// the interface the model half queries for
#include "KIDMCPUIID.h"					// kKIDMCPUIWindowQueryImpl
#include "KIDMCPUIFrozenViews.h"			// KIDMCPUIViewPlaces - built here, from recall's steps

#include <memory>
#include <new>


namespace
{

/** Were the windows tabbed before we floated them, and should restore put them back?

	REMEMBERED RATHER THAN INFERRED, BECAUSE BY RESTORE TIME THE EVIDENCE IS GONE: everything is
	floating then, precisely because we floated it, so there is nothing left to read. A layout
	window not separated when RunScript runs is remembered as such, and put back unseparated when
	restoring.

	ONE FLAG FOR ALL OF THEM, NOT ONE PER DOCUMENT, and that is a deliberate limit. The only way
	 back is Window > Arrange > Consolidate All Windows, which gathers EVERY window into one group -
	 there is no per-window opposite of Float(). So the flag records the only condition under which
	 that action is harmless: EVERY layout window was tabbed when we started. If even one was
	 already floating, consolidating would drag it into a group the user deliberately kept it out
	 of, and that is a worse fault than leaving ours floating and saying so.

	NOT PERSISTED, AND NOT MEANT TO BE. It describes one minimize/restore pair inside one session;
	 a flag surviving a restart would consolidate somebody's windows for a reason that no longer
	 exists.
*/
bool gAllWereTabbed = false;
bool gRemembered    = false;


/** Puts every window back into one tab group, the only way back there is.

	@return true when the action was found and fired.
*/
bool ConsolidateWindows(std::string& why)
{
	InterfacePtr<const IApplication> app(GetExecutionContextSession()->QueryApplication());
	if (app == nil)
	{
		why = "the application could not be reached";
		return false;
	}
	InterfacePtr<IActionManager> mgr(app->QueryActionManager());
	if (mgr == nil)
	{
		why = "the action manager could not be reached";
		return false;
	}

	if (!mgr->IsValidAction(kOWLConsolidateToGroupActionID))
	{
		why = "Consolidate All Windows is not available in this build";
		return false;
	}

	// ENABLED IS ASKED BEFORE IT IS FIRED, the way invoke_action asks it (its IsEnabled - the one
	//  place that also knows which state reads end the process). Until 2026-10-12 only IsValidAction
	//  was asked here - "is it registered" - under a comment claiming a disabled action "does nothing
	//  when performed". MEASURED THE OTHER WAY, twice: PerformAction runs a
	//  greyed action through to DoAction. Grey means the menu will not let a person press it, so
	//  firing it anyway does from here what nobody could do by hand.
	InterfacePtr<IKIDMCPActionQuery> actions(GetExecutionContextSession(), UseDefaultIID());
	bool enabled = false;
	if (actions == nil || !actions->IsEnabled(static_cast<int32>(kOWLConsolidateToGroupActionID), enabled))
	{
		why = "whether Consolidate All Windows is enabled could not be read, so it was not pressed";
		return false;
	}
	if (!enabled)
	{
		why = "Consolidate All Windows is disabled (greyed on the menu) right now, so it was not pressed";
		return false;
	}

	mgr->PerformAction(GetExecutionContextSession()->GetActiveContext(),
					   kOWLConsolidateToGroupActionID);
	return true;
}


/** Gathers every LAYOUT window in the application.

	nil AS THE FIRST ARGUMENT IS THE DOCUMENTED WAY TO ASK FOR ALL OF THEM: "Can be NIL to
	 consider presentations on all open documents" (IDocumentUIUtils.h:91). It saves walking the
	 document list, and more importantly it saves getting that walk subtly wrong - a tab that is
	 not frontmost is exactly the case GetFrontmostPresentationForDocument answers with nil.
	 and those are the windows this tool most needs
	 to reach.

	is_layout RATHER THAN accept_all, because a document can be presented in other kinds of
	 window - a story editor, a galley - and what is wanted is the layout windows.
*/
uint32 CollectLayoutWindows(PresentationSequence& into)
{
	Utils<IDocumentUIUtils> docUI;
	if (!docUI.Exists())
		return 0;

	// A DEFAULTED, EMPTY PREFERENCE LIST. Preferences only ORDER the results; there is nothing to
	//  prefer when the answer is "all of them".
	FindPresentation_PreferCriteria noPreference;
	return docUI->FindPresentationsForDocument(nil, into, &FindPresCriteria::is_layout, noPreference);
}


/** What to call one window in the answer. Falls back to a position rather than to nothing: a
	document that has never been saved still has a name, but a presentation whose document cannot
	be reached at all would otherwise print as an empty pair of quotes.
*/
std::string NameOf(IDocumentPresentation* pres, uint32 index)
{
	if (pres != nil)
	{
		IDocument* const doc = pres->GetDocument();
		if (doc != nil)
		{
			PMString name;
			doc->GetName(name);
			name.SetTranslatable(kFalse);
			if (!name.IsEmpty())
				return name.GetUTF8String();
		}
	}

	std::ostringstream o;
	o << "window " << index;
	return o.str();
}


/** The line every action prints for one window, so that the three answers describe state the same
	way. BOTH FLAGS, ALWAYS: "minimised" without "floating" reads as though the tab arrangement
	were untouched, and this tool changes it.
*/
void DescribeInto(std::ostringstream& o, IDocumentPresentation* pres, uint32 index)
{
	o << "  " << NameOf(pres, index)
	  << "  floating=" << (pres->IsFloating() ? "yes" : "no")
	  << " minimized=" << (pres->IsMinimized() ? "yes" : "no");
}


/** The same opening line on all three answers: which thread answered.

	IT IS WORTH A LINE because a nil interface and a wrong thread produce the same silence from
	 the model half's point of view, and this is the half that can tell them apart.
*/
void OpenLine(std::ostringstream& o, const char* what, uint32 count)
{
	o << what << ": " << count << " layout window(s)\n";
}

}	// anonymous namespace


/** Minimises and restores the layout windows for the model half. See IKIDMCPWindowQuery.h.
 */
class KIDMCPUIWindowQuery : public CPMUnknown<IKIDMCPWindowQuery>
{
public:
	KIDMCPUIWindowQuery(IPMUnknown* boss) : CPMUnknown<IKIDMCPWindowQuery>(boss) {}
	virtual ~KIDMCPUIWindowQuery() {}

	virtual bool Status(std::string& out);
	virtual bool Minimize(std::string& out);
	virtual bool Restore(std::string& out);
	virtual bool Goto(int32 pageOrdinal, const std::string& zoom, const ViewTarget& where,
					  std::string& out);
	virtual bool Activate(const UIDRef& docRef, std::string& out);
	virtual bool Remember(std::string& out);
	virtual bool Recall(std::string& out);
	virtual bool RefreshPageThumbnails(IDataBase* db, const std::vector<UID>& pages, std::string& out);
	virtual std::string PalettePlace(IControlView* panel);
	virtual std::string PaletteSystemState();
	virtual bool ShowPanel(uint32 widgetID, bool fold, std::string& out);
	virtual bool SizePanel(uint32 widgetID, int32 width, int32 height, std::string& out);
	virtual bool MovePanel(uint32 widgetID, int32 x, int32 y, std::string& out);
	virtual bool PlacePanel(uint32 widgetID, const std::string& how, uint32 withWidgetID, int32 at,
							const std::string& side, bool hasXY, int32 x, int32 y, std::string& out);
	virtual bool DocumentHasWindow(IDataBase* db);
	virtual bool ShowHidePanels(const std::vector<uint32>& widgetIDs, bool show, std::string& out);
	virtual bool RedrawPanel(uint32 widgetID, std::string& out);
	virtual bool ShowItem(IDataBase* db, UID item, std::string& out);
	virtual bool PanelBox(uint32 widgetID, int32& left, int32& top, int32& right, int32& bottom, std::string& why);
	virtual bool SetPanelBox(uint32 widgetID, int32 left, int32 top, int32 right, int32 bottom, std::string& why);
	virtual bool ClosePanel(uint32 widgetID, bool closed, std::string& why);
	virtual bool OpenCommandLog(std::string& why);
};

/* Activate
   See IKIDMCPWindowQuery::Activate for why this lives on this side of the plug-in.
*/
bool KIDMCPUIWindowQuery::Activate(const UIDRef& docRef, std::string& out)
{
	PresentationSequence windows;
	CollectLayoutWindows(windows);

	for (uint32 i = 0; i < windows.size(); ++i)
	{
		IDocumentPresentation* const pres = windows[i];
		if (pres == nil || pres->GetDocumentUIDRef() != docRef)
			continue;

		std::ostringstream o;

		// SAID BEFORE IT IS CHANGED, because afterwards it is true of everything. "It was
		//  already at the front" is the fact that tells a caller its own bookkeeping was right.
		const bool wasThere = (pres->IsActive() == kTrue) && (pres->IsFrontmostInTabGroup() == kTrue);

		// A MINIMISED WINDOW IS REPORTED, NOT SILENTLY RESTORED. Restore is a separate request
		//  with a separate answer, and un-minimising somebody's window as a side effect of
		//  pressing a menu item is a change to their screen they did not ask for.
		const bool minimized = (pres->IsMinimized() == kTrue);

		pres->MakeActive();
		pres->MakeFrontmostInTabGroup();

		o << (wasThere ? "already frontmost: " : "brought to the front: ") << NameOf(pres, i + 1);
		if (minimized)
			// THE MARKER STAYS IN THE COMMENT AND OUT OF THE STRING. This text travels to a
			//  client, and a non-ASCII byte in a travelling literal is either a build error (this
			//  one, U+26A0) or - worse - mojibake at run time, when the character happens to exist
			//  in CP932.
			// (It named "layout_windows restore" until 2026-10-12 - the action was renamed show on 2026-09-01.)
			o << " NOTE: its window is MINIMIZED - it is the active document, but nothing on it is on "
				 "screen. layout_windows action=show brings it back.";
		out = o.str();
		return true;
	}

	// NAMES WHAT IS OPEN, like every other refusal here. "Not found" without the list leaves
	//  the caller guessing whether the document is closed, is open in a story editor only, or was
	//  named wrongly.
	std::ostringstream o;
	o << "no LAYOUT window is open for that document, so nothing was brought forward. Open: ";
	if (windows.size() == 0)
		o << "no layout windows at all";
	for (uint32 i = 0; i < windows.size(); ++i)
		o << (i > 0 ? ", " : "") << NameOf(windows[i], i + 1);
	out = o.str();
	return false;
}


/* RefreshPageThumbnails
   A wrapper, deliberately: the rules live in KIDMCPUIThumbnails.cpp with their measurements.
*/
bool KIDMCPUIWindowQuery::RefreshPageThumbnails(IDataBase* db, const std::vector<UID>& pages, std::string& out)
{
	out = "the Pages panel's thumbnails are refreshed by the MCP edition only";
	return false;
}


namespace
{

/** "i/n" - where a child sits among its parent's children, 1-based, or "?/n" when it is not
	found there. */
std::string PositionAmong(const PaletteRef& parent, const PaletteRef& child)
{
	const uint16 n = PaletteRefUtils::GetChildCountOfPalette(parent);
	std::ostringstream o;
	for (uint16 i = 0; i < n; ++i)
	{
		if (PaletteRefUtils::GetNthChildOfPalette(parent, i) == child)
		{
			o << (i + 1) << "/" << n;
			return o.str();
		}
	}
	o << "?/" << n;
	return o.str();
}

/** A dock as the panels listing names it: a floating one by the handle of its window (the same
	number capture target='list' prints for an OWL.Dock), a docked one by its edge. */
std::string DockName(const PaletteRef& dock)
{
	std::ostringstream o;
	if (PaletteRefUtils::IsFloatingTabbedPaletteDock(dock))
	{
		const HWND hwnd = dock.GetOWLControl();
		const HWND root = (hwnd != nil) ? ::GetAncestor(hwnd, GA_ROOT) : nil;
		o << "float@0x" << std::hex << reinterpret_cast<unsigned __int64>(root != nil ? root : hwnd);
		return o.str();
	}
	switch (PaletteRefUtils::GetDockLocation(dock))
	{
	case PaletteRefUtils::kLeft_DockLocation:			return "dock:left";
	case PaletteRefUtils::kTop_DockLocation:			return "dock:top";
	case PaletteRefUtils::kRight_DockLocation:			return "dock:right";
	case PaletteRefUtils::kBottom_DockLocation:			return "dock:bottom";
	case PaletteRefUtils::kFloating_DockLocation:		return "dock:floating";
	case PaletteRefUtils::kAppContainer_DockLocation:	return "dock:app";
	default:											return "dock:?";
	}
}

}	// anonymous namespace


/* PalettePlace
   The palette tree's shape for a panel in a tab group is container -> tab group -> tab pane ->
   dock (PaletteRef.h:96-101, and measured for the Book panel on 2026-09-25 by another plug-in). Every step is
   checked before the next is asked: PaletteRefUtils.h says nothing of what its calls do with an
   invalid PaletteRef, so none is ever handed one (another plug-in's code keeps the same rule).
   A panel in some other shape - the toolbox, the Control panel - is named by what it is.
*/
std::string KIDMCPUIWindowQuery::PalettePlace(IControlView* panel)
{
	if (panel == nil)
		return "?";
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	if (panelMgr == nil)
		return "?";

	const PaletteRef container = panelMgr->GetPaletteRefContainingPanel(panel);
	if (!container.IsValid())
		return "-";
	if (PaletteRefUtils::IsToolbar(container))
		return "toolbar";
	if (PaletteRefUtils::IsControlBar(container))
		return "controlbar";

	const PaletteRef group = PaletteRefUtils::GetParentOfPalette(container);
	if (!group.IsValid() || !PaletteRefUtils::IsTabGroup(group))
		return "other";
	const PaletteRef column = PaletteRefUtils::GetParentOfPalette(group);
	if (!column.IsValid() || !PaletteRefUtils::IsTabPane(column))
		return "other";
	// BOTH TESTS: whether IsDock also answers for a FLOATING dock is not said in the header, and another plug-in
	//  finds its floating dock with IsFloatingTabbedPaletteDock - so either is taken.
	const PaletteRef dock = PaletteRefUtils::GetParentOfPalette(column);
	if (!dock.IsValid()
			|| !(PaletteRefUtils::IsDock(dock) || PaletteRefUtils::IsFloatingTabbedPaletteDock(dock)))
		return "other";

	std::ostringstream o;
	o << DockName(dock)
	  << " c" << PositionAmong(dock, column)
	  << " g" << PositionAmong(column, group)
	  << " t" << PositionAmong(group, container);
	if (PaletteRefUtils::GetTabPaneMode(column) == PaletteRefUtils::kIcon_TabPaneMode)
		o << " icons";
	// THE DOCK'S OWN MODE, WHEN IT IS NOT THE ORDINARY ONE (2026-09-28). An icon's drawer, open, read
	//  "float@..." exactly like a floating palette, and a person and then I took it for one; the dock
	//  modes kConcealed / kRevealed (PaletteRefUtils.h:67-72) are the candidates for telling a drawer
	//  apart. Printed so the next reading of an open drawer says which, if either, it is.
	switch (PaletteRefUtils::GetDockMode(dock))
	{
	case PaletteRefUtils::kConcealed_DockMode:	o << " concealed";	break;
	case PaletteRefUtils::kRevealed_DockMode:	o << " revealed";	break;
	default:									break;
	}
	// WHAT PaletteRefUtils SAYS OF IT, WHEN THAT IS NOT THE ORDINARY ANSWER (2026-10-03, another plug-in's
	//  book panel recheck). Another plug-in remembers where InDesign's Book panel was and decides from these three
	//  answers - and not one of them could be read without a diagnostic build:
	//    dockvis=0   IsPaletteVisible(dock) is false - a dock InDesign hid (a book panel it throws out
	//                of a dock lands in one, measured 2026-09-27). Whether a palette folded into icons,
	//                or panels hidden with Tab, read so too was not measured - which is why it is printed.
	//    closed      GetIsClosed(container) - marked closed by its close box (PaletteRefUtils.h:455-465).
	//    floating=N  IsPaletteFloating(container), printed only when it disagrees with the kind of dock
	//                the panel sits in: an icon's open drawer reads "float@..." (2026-09-28), and this is
	//                what the panel itself answers there.
	if (!PaletteRefUtils::IsPaletteVisible(dock))
		o << " dockvis=0";
	if (PaletteRefUtils::GetIsClosed(container))
		o << " closed";
	const bool dockFloats = PaletteRefUtils::IsFloatingTabbedPaletteDock(dock) ? true : false;
	const bool panelFloats = PaletteRefUtils::IsPaletteFloating(container) ? true : false;
	if (dockFloats != panelFloats)
		o << " floating=" << (panelFloats ? 1 : 0);
	return o.str();
}


namespace
{

/** InDesign's main window, found through the palette tree - the application container's own window,
	then its root - rather than by the largest-unowned-window guess the model half has to make
	(KIDMCPCapture's MainWindowSearch). nil when there is no application container (allowed by
	PaletteRefUtils.h:189-190). */
HWND AppFrame()
{
	const PaletteRef container = PaletteRefUtils::GetApplicationContainer();
	if (!container.IsValid())
		return nil;
	const HWND hwnd = container.GetOWLControl();
	return (hwnd != nil) ? ::GetAncestor(hwnd, GA_ROOT) : nil;
}

/** How many documents are open; -1 when that cannot be asked. 0 is the Home screen. */
int32 OpenDocumentCount()
{
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IDocumentList> docs(app != nil ? app->QueryDocumentList() : nil);
	return (docs != nil) ? docs->GetDocCount() : -1;
}

/** The column (tab pane) a palette is in - the palette itself when it is one; invalid when none. The
	guard only stops a walk that never ends; the tree is a handful of levels deep. */
PaletteRef TabPaneOf(const PaletteRef& from)
{
	PaletteRef p = from;
	for (int32 guard = 0; p.IsValid() && guard < 16; ++guard)
	{
		if (PaletteRefUtils::IsTabPane(p))
			return p;
		p = PaletteRefUtils::GetParentOfPalette(p);
	}
	return PaletteRef();
}

/** A panel's view, looked up the way the panels listing does it (by its UID in the panel database) and
	asked for AFRESH EVERY TIME: ShowPanel changes whether the panel is shown, and a panel that is not
	shown may be purged (IPanelMgr.h:118) - so a view held across the steps could be a dead one.
	@return an owned reference, or nil. */
IControlView* QueryPanelView(IPanelMgr* panelMgr, const WidgetID& wanted)
{
	IDataBase* const panelDB = ::GetDataBase(panelMgr);
	if (panelDB == nil)
		return nil;
	const uint32 count = panelMgr->GetPanelCount();
	for (uint32 i = 0; i < count; ++i)
	{
		UID uid;
		WidgetID widgetID;
		if (!panelMgr->GetNthPanelInfo(i, uid, nil, &widgetID) || widgetID != wanted)
			continue;
		InterfacePtr<IControlView> view(panelDB, uid, UseDefaultIID());
		return view.forget();
	}
	return nil;
}

/** The tab title a palette shows ("another plug-in") - what a person reads - or the widget id when
	the title is empty (GetPaletteLabel may be, for a palette never shown: PaletteRefUtils.h:343). */
std::string TabTitle(const PaletteRef& container, const WidgetID& widgetID)
{
	if (container.IsValid() && PaletteRefUtils::IsTabPanelContainer(container))
	{
		PMString title = PaletteRefUtils::GetPaletteLabel(container);
		title.SetTranslatable(kFalse);
		if (!title.IsEmpty())
			return title.GetUTF8String();
	}
	std::ostringstream o;
	o << "0x" << std::hex << widgetID.Get();
	return o.str();
}

/** The floating dock a palette sits in - the palette itself when it is one; invalid when the palette is
	docked. The guard only stops a walk that never ends. */
PaletteRef FloatingDockOf(const PaletteRef& from)
{
	PaletteRef p = from;
	for (int32 guard = 0; p.IsValid() && guard < 16; ++guard)
	{
		if (PaletteRefUtils::IsFloatingTabbedPaletteDock(p))
			return p;
		p = PaletteRefUtils::GetParentOfPalette(p);
	}
	return PaletteRef();
}

/** Where a panel is now - asked again after every step that moves it (QueryPanelView says why). */
PaletteRef ContainerOf(IPanelMgr* panelMgr, const WidgetID& widgetID)
{
	InterfacePtr<IControlView> view(QueryPanelView(panelMgr, widgetID));
	return (view != nil) ? panelMgr->GetPaletteRefContainingPanel(view) : PaletteRef();
}

}	// anonymous namespace


/* PaletteSystemState
   See IKIDMCPWindowQuery::PaletteSystemState.
*/
std::string KIDMCPUIWindowQuery::PaletteSystemState()
{
	std::ostringstream o;
	const HWND frame = AppFrame();
	if (frame != nil && ::IsIconic(frame))
		o << "InDesign's main window is MINIMIZED - no panel is on screen, whatever the shown column says "
			 "(a minimised window's panels still read shown=1, at x=-32000). panel action=show restores it.";
	// NOT THE TAB KEY (2026-11-18, the re-inspection - measured): the Tab key's hiding is PaletteRefUtils::ShowHidePalettes ("used
	//  when the user hits the tab key", action 67383), and IsEntirePaletteSystemHidden answers only for ShowHideEntirePaletteSystem -
	//  under the Tab key's action with a document open it stayed false, and each palette read hidden, not closed. This line said
	//  "or the Tab key" until then.
	if (PaletteRefUtils::IsEntirePaletteSystemHidden())
		o << (o.tellp() > 0 ? " " : "")
		  << "The panels are HIDDEN as a whole (the palette system - InDesign does this on the Home screen) - "
			 "none of them is on screen.";
	return o.str();
}


/* ShowPanel
   See IKIDMCPWindowQuery::ShowPanel for the steps and why each one is there.
*/
bool KIDMCPUIWindowQuery::RedrawPanel(uint32 widgetIDRaw, std::string& out)
{
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	if (panelMgr == nil)
	{
		out = "the panel manager could not be reached, so nothing was redrawn";
		return false;
	}
	const WidgetID widgetID(widgetIDRaw);
	InterfacePtr<IControlView> view(QueryPanelView(panelMgr, widgetID));
	std::ostringstream o;
	if (view == nil)
	{
		o << "no panel has widget id 0x" << std::hex << widgetIDRaw << " - inspect_ui action=panels all=true lists every one "
			 "there is; nothing was redrawn";
		out = o.str();
		return false;
	}
	const std::string name = TabTitle(panelMgr->GetPaletteRefContainingPanel(view), widgetID);
	if (!panelMgr->IsPanelWithWidgetIDShown(widgetID))
	{
		o << "panel " << name << " (0x" << std::hex << widgetIDRaw << ") is not shown - nothing to redraw (panel action=show "
			 "first)";
		out = o.str();
		return false;
	}
	view->Invalidate();
	o << "panel " << name << " (0x" << std::hex << widgetIDRaw << std::dec << ") redraw: its view was invalidated "
		 "(IControlView::Invalidate), so every widget in it draws again at InDesign's next paint - before your next call is "
		 "answered. Nothing was moved, shown or hidden.";
	out = o.str();
	return true;
}


/* ShowItem
   See IKIDMCPWindowQuery::ShowItem. The Layers panel's Select and Zoom calls the same (LayerPanelMenuComponent.cpp).
*/
bool KIDMCPUIWindowQuery::ShowItem(IDataBase* db, UID item, std::string& out)
{
	Utils<IShowPageItemUtils> shower;
	if (!shower.Exists())
	{
		out = "InDesign's IShowPageItemUtils is not there - nothing was shown";
		return false;
	}
	// SHOW SELECTS THE ITEM (measured 2026-10-28: nothing selected -> the item selected; the suite's selection check caught
	//  the first build's "the selection was left as it was"). So what was selected is read first and put back after, the
	//  way the SDK's snippet selects (SnpSelectShape::Select - DeselectAll, then SelectPageItems): nothing stays nothing,
	//  page items are selected again. Text or table cells cannot be put back from here, and the answer says so.
	ISession* const session = GetExecutionContextSession();
	IActiveContext* const context = (session != nil) ? session->GetActiveContext() : nil;
	ISelectionManager* const manager = (context != nil) ? context->GetContextSelection() : nil;
	enum { kWasNothing, kWasItems, kWasOther } before = kWasOther;
	UIDList beforeItems(db);
	if (manager != nil)
	{
		Utils<ISelectionUtils> selectionUtils;
		InterfacePtr<ILayoutHitTestSuite> hitSuite(selectionUtils.Exists() ? selectionUtils->QueryLayoutHitTestSuite(manager) : nil);
		InterfacePtr<IConcreteSelection> concrete(hitSuite, UseDefaultIID());
		InterfacePtr<ILayoutTarget> target(concrete, UseDefaultIID());
		const UIDList items = (target != nil) ? target->GetUIDList(kStripStandoffs) : UIDList(db);
		if (items.Length() > 0)
		{
			before = kWasItems;
			beforeItems = items;
		}
		else if (!manager->SelectionExists(kInvalidClass, ISelectionManager::kAnySelection))
			before = kWasNothing;
	}

	// A command processed under a set error ends in protective shutdown (CmdUtils.h) - Show may process some.
	GlobalErrorStatePreserver keepErrorState;
	const ErrorCode result = shower->Show(db, item);
	std::ostringstream o;
	switch (result)
	{
		case IShowPageItemUtils::kSuccess:
		{
			o << "item " << item.Get() << " shown: zoomed in with the item at the centre of the view (InDesign's own Select and "
				 "Zoom - layout_windows status says the centre). The selection: Show selects the item - ";
			InterfacePtr<ILayoutSelectionSuite> layoutSelection(manager, UseDefaultIID());
			if (manager != nil && before == kWasNothing)
			{
				manager->DeselectAll(nil);
				o << "nothing was selected before, and nothing is again.";
			}
			else if (manager != nil && before == kWasItems && layoutSelection != nil)
			{
				manager->DeselectAll(nil);
				layoutSelection->SelectPageItems(beforeItems, Selection::kReplace, Selection::kDontScrollLayoutSelection);
				o << "the " << beforeItems.Length() << " page item(s) selected before are selected again.";
			}
			else
				o << "[!] what was selected before (text, table cells, or something else) cannot be put back from here; the "
					 "item is selected now.";
			out = o.str();
			return true;
		}
		case IShowPageItemUtils::kHiddenPageItem:		o << "it is hidden (on a hidden layer, or hidden itself)";		break;
		case IShowPageItemUtils::kOverSetGraphic:		o << "it is in overset text";									break;
		case IShowPageItemUtils::kHiddenFormFieldState:	o << "it is in a hidden state of a form field";					break;
		case IShowPageItemUtils::kDeletedTextGraphic:	o << "it is in text deleted with track changes on";				break;
		case IShowPageItemUtils::kXMLNotInLayoutGraphic:	o << "it is in the XML structure, not in the layout";		break;
		case IShowPageItemUtils::kHiddenTextGraphic:	o << "it is in hidden conditional text";						break;
		case IShowPageItemUtils::kHiddenMSOState:		o << "it is in a state of a multi-state object that is not shown";	break;
		case IShowPageItemUtils::kHiddenSpread:			o << "it is on a hidden spread";								break;
		case IShowPageItemUtils::kInvalidParameter:		o << "InDesign did not take it as a page item to show";			break;
		default:										o << "InDesign said error " << result;							break;
	}
	out = "item " + std::to_string(item.Get()) + " NOT shown - " + o.str() + " (InDesign's own reason). The view was not moved.";
	return false;
}


bool KIDMCPUIWindowQuery::ShowPanel(uint32 widgetIDRaw, bool fold, std::string& out)
{
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	if (panelMgr == nil)
	{
		out = "the panel manager could not be reached, so nothing was done";
		return false;
	}
	const WidgetID widgetID(widgetIDRaw);

	InterfacePtr<IControlView> first(QueryPanelView(panelMgr, widgetID));
	if (first == nil)
	{
		std::ostringstream o;
		o << "no panel has widget id 0x" << std::hex << widgetIDRaw
		  << " - inspect_ui action=panels all=true lists every one there is";
		out = o.str();
		return false;
	}
	const std::string name = TabTitle(panelMgr->GetPaletteRefContainingPanel(first), widgetID);

	std::ostringstream o;
	o << "panel " << name << " (0x" << std::hex << widgetIDRaw << std::dec << ")"
	  << (fold ? " fold" : " show") << "\n";
	o << "before: shown=" << (panelMgr->IsPanelWithWidgetIDShown(widgetID) ? 1 : 0)
	  << " place=" << PalettePlace(first) << "\n";
	first.reset();		// not held across the steps

	std::vector<std::string> did;
	bool ok = false;

	if (fold)
	{
		// THE WAY BACK FROM AN UNFOLD, AND NOTHING ELSE: the column goes back to icons. Nothing is
		//  closed and nothing is moved.
		const PaletteRef pane = TabPaneOf(ContainerOf(panelMgr, widgetID));
		if (!pane.IsValid())
		{
			out = o.str() + "it is in no column (the toolbox, the Control panel, or closed), so there is "
							"nothing to fold - nothing was done";
			return false;
		}
		if (PaletteRefUtils::GetTabPaneMode(pane) == PaletteRefUtils::kIcon_TabPaneMode)
			did.push_back("its column is already in icons - nothing was changed");
		else
		{
			PaletteRefUtils::SetTabPaneMode(pane, PaletteRefUtils::kIcon_TabPaneMode);
			did.push_back("folded its column into icons (the whole column, as a person's click on the "
						  "column's double arrow does)");
		}
		PaletteRefUtils::ForcePaletteSystemToPerformLayout();
		ok = (PaletteRefUtils::GetTabPaneMode(pane) == PaletteRefUtils::kIcon_TabPaneMode);
	}
	else
	{
		// 1. InDesign's main window - minimised, it takes every panel with it.
		const HWND frame = AppFrame();
		if (frame != nil && ::IsIconic(frame))
		{
			::ShowWindow(frame, SW_RESTORE);
			did.push_back("restored InDesign's main window - it was minimized");
		}

		// 2. The palette system as a whole. NEVER ON THE HOME SCREEN: with no document open,
		//  hiding the panels is InDesign's own doing, and panels shown over the Home screen are a mess
		//  a person did not ask for.
		if (PaletteRefUtils::IsEntirePaletteSystemHidden())
		{
			if (OpenDocumentCount() == 0)
			{
				for (size_t i = 0; i < did.size(); ++i)
					o << "- " << did[i] << "\n";
				out = o.str() + "the panels are hidden as a whole and NO DOCUMENT IS OPEN - that is the "
								"Home screen, where InDesign keeps the panels out of sight itself. Open or "
								"make a document first; nothing else was done.";
				return false;
			}
			PaletteRefUtils::ShowHideEntirePaletteSystem(PaletteRefUtils::kShowPalette);
			did.push_back("showed the panels as a whole - they were all hidden");
		}

		// 3. Its column, folded into icons. The mode belongs to the COLUMN, so every panel in it
		//  unfolds too - named here, since the user's workspace is what is being changed.
		const PaletteRef pane = TabPaneOf(ContainerOf(panelMgr, widgetID));
		if (pane.IsValid() && PaletteRefUtils::GetTabPaneMode(pane) == PaletteRefUtils::kIcon_TabPaneMode)
		{
			std::ostringstream others;
			int32 n = 0;
			IDataBase* const panelDB = ::GetDataBase(panelMgr);
			const uint32 count = panelMgr->GetPanelCount();
			for (uint32 i = 0; panelDB != nil && i < count; ++i)
			{
				UID uid;
				WidgetID otherID;
				if (!panelMgr->GetNthPanelInfo(i, uid, nil, &otherID) || otherID == widgetID)
					continue;
				InterfacePtr<IControlView> view(panelDB, uid, UseDefaultIID());
				if (view == nil)
					continue;
				const PaletteRef c = panelMgr->GetPaletteRefContainingPanel(view);
				if (!c.IsValid() || TabPaneOf(c) != pane)
					continue;
				others << (n++ > 0 ? ", " : "") << "\"" << TabTitle(c, otherID) << "\"";
			}
			PaletteRefUtils::SetTabPaneMode(pane, PaletteRefUtils::kExpanded_TabPaneMode);
			std::ostringstream d;
			d << "unfolded its column from icons - the WHOLE column unfolds"
			  << (n > 0 ? ", with " + others.str() : std::string(", which holds nothing else"))
			  << "; panel action=fold puts the column back";
			did.push_back(d.str());
		}

		// 4. Its palette, minimised to its tab strip.
		const PaletteRef container = ContainerOf(panelMgr, widgetID);
		if (container.IsValid() && PaletteRefUtils::IsTabPanelContainer(container)
				&& PaletteRefUtils::IsPaletteMinimized(container))
		{
			PaletteRefUtils::ChangePaletteMinimization(container, kFalse);
			did.push_back("opened its palette - it was minimized to its tab");
		}

		// 5. The panel itself: closed, or behind another tab. ASKED AFTER THE LAYOUT HAS RUN -
		//  the palette layout is not synchronous (PaletteRefUtils.h:343), and "not shown" read before
		//  it would open a panel the steps above had already brought out.
		PaletteRefUtils::ForcePaletteSystemToPerformLayout();
		if (!panelMgr->IsPanelWithWidgetIDShown(widgetID))
		{
			panelMgr->ShowPanelByWidgetID(widgetID, kFalse);
			PaletteRefUtils::ForcePaletteSystemToPerformLayout();
			// action=fold does NOT undo this (measured 2026-09-28 on the Pages panel: unfold + open, then
			//  fold, left its palette on screen as a strip of icons) - so the answer says how it goes.
			did.push_back("opened it (IPanelMgr::ShowPanelByWidgetID - what its Window-menu item does). "
						  "action=fold will NOT close it again - its Window-menu item does");
		}

		ok = panelMgr->IsPanelWithWidgetIDShown(widgetID) && !(frame != nil && ::IsIconic(frame));
	}

	if (did.empty())
		did.push_back("nothing to do - it was already on screen by itself");
	for (size_t i = 0; i < did.size(); ++i)
		o << "- " << did[i] << "\n";

	InterfacePtr<IControlView> after(QueryPanelView(panelMgr, widgetID));
	o << "after: shown=" << (panelMgr->IsPanelWithWidgetIDShown(widgetID) ? 1 : 0)
	  << " place=" << (after != nil ? PalettePlace(after) : std::string("?"));
	const std::string state = PaletteSystemState();
	if (!state.empty())
		o << "\n" << state;
	if (!ok)
		o << "\nNOT DONE: " << (fold ? "its column is not in icons after the call"
									 : "the panel is still not on screen after every step above");
	out = o.str();
	return ok;
}


/* SizePanel
   See IKIDMCPWindowQuery::SizePanel for the two routes and why the request is a change.
*/
bool KIDMCPUIWindowQuery::SizePanel(uint32 widgetIDRaw, int32 width, int32 height, std::string& out)
{
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	if (panelMgr == nil)
	{
		out = "the panel manager could not be reached, so nothing was done";
		return false;
	}
	const WidgetID widgetID(widgetIDRaw);

	InterfacePtr<IControlView> view(QueryPanelView(panelMgr, widgetID));
	if (view == nil)
	{
		std::ostringstream o;
		o << "no panel has widget id 0x" << std::hex << widgetIDRaw
		  << " - inspect_ui action=panels all=true lists every one there is";
		out = o.str();
		return false;
	}
	const PaletteRef palette = panelMgr->GetPaletteRefContainingPanel(view);

	std::ostringstream o;
	o << "panel " << TabTitle(palette, widgetID) << " (0x" << std::hex << widgetIDRaw << std::dec
	  << ") size width=" << width << " height=" << height << "\n";

	// A panel not on screen has no size worth setting - and one that is closed may be purged
	// (IPanelMgr.h:118), so its view would not be the one shown later.
	if (!palette.IsValid() || !panelMgr->IsPanelWithWidgetIDShown(widgetID))
	{
		out = o.str() + "it is not on screen - panel action=show first; nothing was done";
		return false;
	}

	const PMRect before = view->GetFrame();
	o << "before: " << ::ToInt32(before.Width()) << "x" << ::ToInt32(before.Height())
	  << " place=" << PalettePlace(view) << "\n";

	// THE PALETTE'S OWN WINDOW, READ BEFORE ANYTHING MOVES (2026-10-25, proposal T1 of another plug-in's live run): the view
	//  changes at once and the window follows later - a row read in between was a row off. The worker that runs this
	//  call (KIDMCPMcp's PanelSizeFromWorker) waits for the window from these two lines; they start with '@' and are
	//  taken out of what the caller reads.
	const HWND paletteWindow = palette.GetOWLControl();
	RECT windowBefore = { 0, 0, 0, 0 };
	if (paletteWindow != nil && ::IsWindow(paletteWindow) != FALSE)
		::GetWindowRect(paletteWindow, &windowBefore);

	const PMReal wantW = (width > 0) ? PMReal(width) : before.Width();
	const PMReal wantH = (height > 0) ? PMReal(height) : before.Height();
	const int32 dW = ::ToInt32(wantW - before.Width());
	const int32 dH = ::ToInt32(wantH - before.Height());

	// WHAT THE PANEL ITSELF ALLOWS, asked of it for either route (IControlView.h:174-176 - ConstrainDimensions is the
	//  caller's to call, and only reads): a size it holds to its own rules is the panel's answer, not a failure of this
	//  call (2026-10-25, proposal N5 - a sweep of another plug-in's widths read 156 "errors" at its floor of 266 px).
	const PMPoint asked(wantW, wantH);
	const PMPoint allowed = view->ConstrainDimensions(asked);

	if (dW == 0 && dH == 0)
		o << "- already that size - nothing was changed\n";
	else if (PaletteRefUtils::IsPaletteFloating(palette))
	{
		// THROUGH ConstrainDimensions, WHICH IS THE CALLER'S JOB (IControlView.h:174-176) - the panel's
		//  own size rules live there (another plug-in's panel: the top pane's height; a list panel: its minimum).
		view->Resize(allowed);
		o << "- floating: resized the panel's view";
		if (allowed.X() != asked.X() || allowed.Y() != asked.Y())
			o << " - its own limits allow " << ::ToInt32(allowed.X()) << "x" << ::ToInt32(allowed.Y());
		o << "\n";

		// A FLOATING PANEL GROWS DOWNWARDS, AND MAY GROW OFF THE SCREEN (measured 2026-10-01: another plug-in's
		//  panel at y=306 asked for 900 px on a 768-px screen reached y=1189 - rows built, but nowhere a
		//  person can see them or capture can photograph them). Another plug-in shrinks such a panel back.
		//  a caller who asked for a height wants
		//  the height, so here the floating dock is MOVED UP instead, as far as the top of the screen's
		//  palette area - and what is still below the screen after that is said.
		PaletteRefUtils::ForcePaletteSystemToPerformLayout();
		const PaletteRef dock = FloatingDockOf(ContainerOf(panelMgr, widgetID));
		InterfacePtr<const IMonitorInfo> monitors(app, UseDefaultIID());
		if (dock.IsValid() && monitors != nil)
		{
			const SysRect b = PaletteRefUtils::GetPaletteBounds(dock);
			SysPoint topLeft;
			::SetSysPoint(topLeft, SysRectLeft(b), SysRectTop(b));
			const GSysRect area = monitors->GetPaletteAreaRect(topLeft);
			const int32 below = SysRectBottom(b) - SysRectBottom(area);
			if (below > 0)
			{
				const int32 lifted = SysRectTop(b) - below;		// (no std::max: windows.h is included above)
				const int32 newTop = (lifted > SysRectTop(area)) ? lifted : SysRectTop(area);
				const int32 moved = SysRectTop(b) - newTop;
				if (moved > 0)
				{
					PaletteRefUtils::SetPalettePosition(dock, SysRectLeft(b), newTop);
					o << "- moved its floating window up " << moved << " px so its bottom is on the screen\n";
				}
				if (moved < below)
					o << "- its bottom is still " << (below - moved) << " px below the screen's palette area ("
					  << SysRectHeight(area) << " px high) - ask for less to see every row\n";
			}
		}
	}
	else
	{
		// THE SIZER FIRST: a docked palette clamps a request to the min/max worked out at its last
		//  resize (another plug-in's code UpdatePaletteSizeLimits; linksui's "so we have to force a
		//  recalculation"). It lives above the panel, so it is asked through the parent chain.
		InterfacePtr<const IWidgetParent> wp(view, UseDefaultIID());
		InterfacePtr<IOWLPaletteSizer> sizer(wp != nil
			? (IOWLPaletteSizer*)wp->QueryParentFor(IOWLPaletteSizer::kDefaultIID) : nil);
		if (sizer != nil)
			sizer->UpdateOWLPaletteSizes();

		const SysRect bounds = PaletteRefUtils::GetPaletteBounds(palette);
		SysPoint newSize;
		::SetSysPoint(newSize, SysRectWidth(bounds) + dW, SysRectHeight(bounds) + dH);
		PaletteRefUtils::SetPaletteSize(palette, newSize);
		o << "- docked: asked the palette (" << (sizer != nil ? "its limits recalculated, then " : "")
		  << "SetPaletteSize) - a docked column shares its width, and its height, with the panels "
			 "around it\n";
	}

	// The palette layout is not synchronous (PaletteRefUtils.h:343): let it run before the panel is
	// asked again - afresh, since a view held across a layout can be a dead one (QueryPanelView).
	PaletteRefUtils::ForcePaletteSystemToPerformLayout();
	view.reset();
	InterfacePtr<IControlView> after(QueryPanelView(panelMgr, widgetID));
	if (after == nil)
	{
		out = o.str() + "after: the panel could not be found again - NOT DONE";
		return false;
	}
	const PMRect frame = after->GetFrame();
	const int32 gotW = ::ToInt32(frame.Width());
	const int32 gotH = ::ToInt32(frame.Height());
	o << "after: " << gotW << "x" << gotH << " place=" << PalettePlace(after);

	const bool asAsked = (width <= 0 || gotW == width) && (height <= 0 || gotH == height);
	// AT THE PANEL'S OWN LIMIT IS AN ANSWER, NOT AN ERROR (2026-10-25, proposal N5): each side as asked, or at what the
	//  panel allows - and at least one held by the panel. Retrying cannot move a panel past its own rule, and isError
	//  says "it ran and failed, try again differently".
	const int32 allowedW = ::ToInt32(allowed.X());
	const int32 allowedH = ::ToInt32(allowed.Y());
	const bool widthHeld = width > 0 && allowedW != width;
	const bool heightHeld = height > 0 && allowedH != height;
	const bool atOwnLimit = !asAsked && (widthHeld || heightHeld)
							&& (width <= 0 || gotW == width || (widthHeld && gotW == allowedW))
							&& (height <= 0 || gotH == height || (heightHeld && gotH == allowedH));
	if (atOwnLimit)
	{
		o << "\nAT THE PANEL'S OWN LIMIT - not an error, and asking again will not move it:";
		if (widthHeld)
			o << " it goes no " << (allowedW > width ? "narrower" : "wider") << " than " << allowedW << " px (asked "
			  << width << ")";
		if (widthHeld && heightHeld)
			o << ";";
		if (heightHeld)
			o << " it goes no " << (allowedH > height ? "shorter" : "taller") << " than " << allowedH << " px (asked "
			  << height << ")";
		o << ".";
		// (2026-10-25, proposal N7 of another plug-in's live run) A HEIGHT HELD SHORT CAN BE WHAT THE PANEL SHOWS: another plug-in's panel goes no
		//  taller than its top pane while its Story Edits section is folded - found
		//  only by reading the tree's FOLDED AWAY.
		if (heightHeld && allowedH < height)
			o << " A panel's limits can follow what it shows - a section folded away (inspect_ui tree marks it FOLDED "
				 "AWAY) can hold its height down: open the section first.";
	}
	else if (!asAsked)
		o << "\nNOT AS ASKED: asked " << (width > 0 ? std::to_string(width) : std::string("(same)"))
		  << "x" << (height > 0 ? std::to_string(height) : std::string("(same)"))
		  << ", got " << gotW << "x" << gotH
		  << " - its dock's column decided the rest (the panel itself allows " << allowedW << "x" << allowedH << ")";

	// For the worker (PanelSizeFromWorker - see windowBefore above): the window and where it stood. Taken out of the
	// caller's answer.
	if (paletteWindow != nil && ::IsWindow(paletteWindow) != FALSE)
	{
		o << "\n@window 0x" << std::hex << reinterpret_cast<unsigned __int64>(paletteWindow) << std::dec
		  << "\n@window_before " << (windowBefore.right - windowBefore.left) << "x" << (windowBefore.bottom - windowBefore.top)
		  << "\n@view_changed " << ((gotW != ::ToInt32(before.Width()) || gotH != ::ToInt32(before.Height())) ? 1 : 0)
		  << "\n@floating " << (PaletteRefUtils::IsPaletteFloating(palette) ? 1 : 0);
	}
	out = o.str();
	return asAsked || atOwnLimit;
}


/* MovePanel
   See IKIDMCPWindowQuery::MovePanel - a floating panel's window, moved; a docked one refused.
*/
bool KIDMCPUIWindowQuery::MovePanel(uint32 widgetIDRaw, int32 x, int32 y, std::string& out)
{
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	if (panelMgr == nil)
	{
		out = "the panel manager could not be reached, so nothing was done";
		return false;
	}
	const WidgetID widgetID(widgetIDRaw);

	InterfacePtr<IControlView> view(QueryPanelView(panelMgr, widgetID));
	if (view == nil)
	{
		std::ostringstream o;
		o << "no panel has widget id 0x" << std::hex << widgetIDRaw
		  << " - inspect_ui action=panels all=true lists every one there is";
		out = o.str();
		return false;
	}
	const PaletteRef container = panelMgr->GetPaletteRefContainingPanel(view);

	std::ostringstream o;
	o << "panel " << TabTitle(container, widgetID) << " (0x" << std::hex << widgetIDRaw << std::dec
	  << ") move x=" << x << " y=" << y << "\n";
	o << "before: place=" << PalettePlace(view) << "\n";

	if (!container.IsValid())
	{
		out = o.str() + "it is in no palette - panel action=show first; nothing was done";
		return false;
	}
	const PaletteRef dock = FloatingDockOf(container);
	if (!dock.IsValid())
	{
		out = o.str() + "it is DOCKED, and only a floating panel has a position of its own - a docked "
						"one's place is its dock's column (panel action=float takes it out, action=dock "
						"puts it in another dock); nothing was done";
		return false;
	}
	// FOLDED INTO ICONS IS STILL ON SCREEN (2026-10-03): the panel reads shown=0, its floating window does
	//  not - what is moved is the window. Only a palette that is not on show at all is refused.
	if (!panelMgr->IsPanelWithWidgetIDShown(widgetID) && !PaletteRefUtils::IsPaletteVisible(dock))
	{
		out = o.str() + "it is not on screen (its floating window is hidden or closed) - panel action=show "
						"first; nothing was done";
		return false;
	}
	view.reset();		// not held across the move

	const SysRect b0 = PaletteRefUtils::GetPaletteBounds(dock);
	o << "before: window " << SysRectLeft(b0) << "," << SysRectTop(b0) << " - "
	  << SysRectRight(b0) << "," << SysRectBottom(b0) << " (" << SysRectWidth(b0) << "x"
	  << SysRectHeight(b0) << ")\n";

	PaletteRefUtils::SetPalettePosition(dock, x, y);
	PaletteRefUtils::ForcePaletteSystemToPerformLayout();

	// Asked afresh: the layout may have rebuilt the palette tree under the old refs.
	const PaletteRef dockAfter = FloatingDockOf(ContainerOf(panelMgr, widgetID));
	if (!dockAfter.IsValid())
	{
		out = o.str() + "after: its floating window could not be found again - NOT DONE";
		return false;
	}
	const SysRect b1 = PaletteRefUtils::GetPaletteBounds(dockAfter);
	o << "- moved its floating window (PaletteRefUtils::SetPalettePosition) - until it closes: opened again, it stands where the workspace keeps it, in a new window\n";
	o << "after: window " << SysRectLeft(b1) << "," << SysRectTop(b1) << " - "
	  << SysRectRight(b1) << "," << SysRectBottom(b1) << " (" << SysRectWidth(b1) << "x"
	  << SysRectHeight(b1) << ")";
	InterfacePtr<IControlView> after(QueryPanelView(panelMgr, widgetID));
	o << " place=" << (after != nil ? PalettePlace(after) : std::string("?"));

	// NOT ENFORCED, ONLY SAID: a place partly off the screen may be meant.
	InterfacePtr<const IMonitorInfo> monitors(app, UseDefaultIID());
	if (monitors != nil)
	{
		SysPoint topLeft;
		::SetSysPoint(topLeft, SysRectLeft(b1), SysRectTop(b1));
		const GSysRect area = monitors->GetPaletteAreaRect(topLeft);
		if (SysRectLeft(b1) < SysRectLeft(area) || SysRectTop(b1) < SysRectTop(area)
				|| SysRectRight(b1) > SysRectRight(area) || SysRectBottom(b1) > SysRectBottom(area))
			o << "\nPARTLY OFF THE SCREEN: the screen's palette area is " << SysRectLeft(area) << ","
			  << SysRectTop(area) << " - " << SysRectRight(area) << "," << SysRectBottom(area);
	}

	const bool ok = (SysRectLeft(b1) == x && SysRectTop(b1) == y);
	if (!ok)
		o << "\nNOT AS ASKED: asked " << x << "," << y << ", got " << SysRectLeft(b1) << ","
		  << SysRectTop(b1);
	out = o.str();
	return ok;
}


namespace
{

/** This child's place among its parent's children (0-based), or -1. */
int32 IndexAmong(const PaletteRef& parent, const PaletteRef& child)
{
	if (!parent.IsValid())
		return -1;
	const uint16 n = PaletteRefUtils::GetChildCountOfPalette(parent);
	for (uint16 i = 0; i < n; ++i)
		if (PaletteRefUtils::GetNthChildOfPalette(parent, i) == child)
			return i;
	return -1;
}

/** The child at this place, or an invalid ref past the end - which ReparentPalette and NewTabPaneInDock
	take for "at the end" (PaletteRefUtils.h:208, :437). */
PaletteRef ChildAtOrEnd(const PaletteRef& parent, int32 index)
{
	if (!parent.IsValid() || index < 0 || index >= PaletteRefUtils::GetChildCountOfPalette(parent))
		return PaletteRef();
	return PaletteRefUtils::GetNthChildOfPalette(parent, static_cast<uint16>(index));
}

/** Does this palette already stand under this parent just before this sibling (invalid = at the end) -
	or is the sibling it is to go before the palette itself? Then nothing is to be moved. */
bool StandsThere(const PaletteRef& which, const PaletteRef& parent, const PaletteRef& before)
{
	if (!which.IsValid() || PaletteRefUtils::GetParentOfPalette(which) != parent)
		return false;
	if (before == which)
		return true;
	const int32 at = IndexAmong(parent, which);
	if (!before.IsValid())
		return at + 1 == PaletteRefUtils::GetChildCountOfPalette(parent);
	return IndexAmong(parent, before) == at + 1;
}

/** The dock - floating or docked - a palette sits in, or invalid. */
PaletteRef DockOf(const PaletteRef& from)
{
	PaletteRef p = from;
	for (int32 guard = 0; p.IsValid() && guard < 16; ++guard)
	{
		if (PaletteRefUtils::IsFloatingTabbedPaletteDock(p) || PaletteRefUtils::IsDock(p))
			return p;
		p = PaletteRefUtils::GetParentOfPalette(p);
	}
	return PaletteRef();
}

}	// anonymous namespace


/* PlacePanel
   See IKIDMCPWindowQuery::PlacePanel for the four moves and why they exist.
*/
bool KIDMCPUIWindowQuery::PlacePanel(uint32 widgetIDRaw, const std::string& how, uint32 withRaw, int32 at,
									 const std::string& side, bool hasXY, int32 x, int32 y, std::string& out)
{
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	if (panelMgr == nil)
	{
		out = "the panel manager could not be reached, so nothing was done";
		return false;
	}
	const WidgetID widgetID(widgetIDRaw);

	InterfacePtr<IControlView> view(QueryPanelView(panelMgr, widgetID));
	if (view == nil)
	{
		std::ostringstream o;
		o << "no panel has widget id 0x" << std::hex << widgetIDRaw
		  << " - inspect_ui action=panels all=true lists every one there is";
		out = o.str();
		return false;
	}
	const PaletteRef container = panelMgr->GetPaletteRefContainingPanel(view);

	std::ostringstream o;
	o << "panel " << TabTitle(container, widgetID) << " (0x" << std::hex << widgetIDRaw << std::dec << ") " << how;
	if (withRaw != 0)
		o << " with=0x" << std::hex << withRaw << std::dec;
	if (at > 0)
		o << " at=" << at;
	if (!side.empty())
		o << " side=" << side;
	if (hasXY)
		o << " x=" << x << " y=" << y;
	o << "\nbefore: shown=" << (panelMgr->IsPanelWithWidgetIDShown(widgetID) ? 1 : 0)
	  << " place=" << PalettePlace(view) << "\n";
	view.reset();		// not held across the moves (QueryPanelView says why)

	if (!container.IsValid() || !PaletteRefUtils::IsTabPanelContainer(container))
	{
		out = o.str() + "it is in no tab group - closed (panel action=show first), or the toolbox or the "
						"Control panel, which are not placed this way; nothing was done";
		return false;
	}
	const PaletteRef ownGroup = PaletteRefUtils::GetParentOfPalette(container);
	if (!ownGroup.IsValid() || !PaletteRefUtils::IsTabGroup(ownGroup))
	{
		out = o.str() + "its palette is not in a tab group (a shape this does not know); nothing was done";
		return false;
	}
	const bool aloneInGroup = (PaletteRefUtils::GetChildCountOfPalette(ownGroup) == 1);

	std::vector<std::string> did;
	PaletteRef dockWanted;			// dock: the dock it is to end in
	std::string withName;

	if (how == "tab" || how == "stack")
	{
		if (withRaw == widgetIDRaw)
		{
			out = o.str() + "with names the panel itself; nothing was done";
			return false;
		}
		InterfacePtr<IControlView> withView(QueryPanelView(panelMgr, WidgetID(withRaw)));
		if (withView == nil)
		{
			std::ostringstream e;
			e << "no panel has widget id 0x" << std::hex << withRaw << " (with); nothing was done";
			out = o.str() + e.str();
			return false;
		}
		const PaletteRef withContainer = panelMgr->GetPaletteRefContainingPanel(withView);
		withName = TabTitle(withContainer, WidgetID(withRaw));
		withView.reset();
		if (!withContainer.IsValid() || !PaletteRefUtils::IsTabPanelContainer(withContainer))
		{
			out = o.str() + withName + " (with) is in no tab group - closed? panel action=show target=<with> "
							"first; nothing was done";
			return false;
		}
		// NOT INTO A PALETTE THAT IS NOT ON SCREEN: the panel would leave the screen with it. BUT ONE HIDDEN WITH ALL THE OTHERS
		//  GOES IN (2026-11-18 - another plug-in's block 16 of 11-13): with the palette system hidden as a whole (ShowHideEntirePaletteSystem,
		//  a document open) every palette is out of sight with the rest, this panel too - it is on screen with them when they are
		//  shown again. That was refused as "not on screen (closed, ...)" over a palette nobody had closed (no level's GetIsClosed).
		//  A palette out of sight alone is still refused, and said closed or not.
		//  NOT THE TAB KEY (the re-inspection the same evening, measured - a probe): the Tab key's
		//   hiding is ShowHidePalettes (action 67383), which IsEntirePaletteSystemHidden does not answer for - under it, a palette
		//   not closed read hidden and was refused as before. Another plug-in's block 16 was about the Tab key, so it is not met yet: telling
		//   the Tab key's hiding apart from a palette out of sight for another reason is not measured (no interface asks it).
		//  A PALETTE CLOSED WITH ITS CLOSE BOX IS NOT ONE HIDDEN WITH ALL (the re-inspection): with the system hidden as a whole
		//   the closed ones are out of sight too, and stay closed when the others are shown again - refused as well.
		const PaletteRef withDock = DockOf(withContainer);
		const bool hiddenWithAll = PaletteRefUtils::IsEntirePaletteSystemHidden() && OpenDocumentCount() > 0;
		bool closed = false;
		for (PaletteRef p = withContainer; p.IsValid() && !closed; p = PaletteRefUtils::GetParentOfPalette(p))
			closed = PaletteRefUtils::GetIsClosed(p) != kFalse;
		if (!withDock.IsValid() || (!PaletteRefUtils::IsPaletteVisible(withDock) && (!hiddenWithAll || closed)))
		{
			out = o.str() + "the palette of " + withName + " (with) is not on screen (dockvis=0 - "
							+ (closed ? "closed with its close box" : "hidden, not closed - by the Tab key, or the Home screen's")
							+ ") - the panel would go out of sight with it; panel action=show target=<with> first; nothing was done";
			return false;
		}
		if (hiddenWithAll && !PaletteRefUtils::IsPaletteVisible(withDock))
			did.push_back("the panels are hidden as a whole (the palette system), the palette of " + withName + " with them, not "
						  "closed - moved all the same: it is on screen with the others when they are shown again");
		const PaletteRef withGroup = PaletteRefUtils::GetParentOfPalette(withContainer);
		if (!withGroup.IsValid() || !PaletteRefUtils::IsTabGroup(withGroup))
		{
			out = o.str() + withName + " (with) is not in a tab group; nothing was done";
			return false;
		}

		if (how == "tab")
		{
			const PaletteRef before = (at > 0) ? ChildAtOrEnd(withGroup, at - 1) : PaletteRef();
			if (StandsThere(container, withGroup, before))
				did.push_back("its tab already stands there - nothing was moved");
			else
			{
				PaletteRefUtils::ReparentPalette(container, withGroup, before);
				did.push_back("put its tab into the tab group of " + withName + " (PaletteRefUtils::ReparentPalette)");
			}
		}
		else	// stack
		{
			const PaletteRef column = PaletteRefUtils::GetParentOfPalette(withGroup);
			if (!column.IsValid() || !PaletteRefUtils::IsTabPane(column))
			{
				out = o.str() + withName + "'s tab group is not in a column; nothing was done";
				return false;
			}
			PaletteRef group = ownGroup;
			if (ownGroup == withGroup || !aloneInGroup)
			{
				// It shares its tab group: it leaves alone, in a tab group made for it.
				group = PaletteRefUtils::NewTabGroupPalette(column);
				if (!group.IsValid() || !PaletteRefUtils::IsTabGroup(group))
				{
					out = o.str() + "a tab group could not be made for it (NewTabGroupPalette); nothing was done";
					return false;
				}
				PaletteRefUtils::ReparentPalette(container, group, PaletteRef());
				did.push_back("took its tab out into a tab group of its own (NewTabGroupPalette)");
			}
			const PaletteRef before = ChildAtOrEnd(column, IndexAmong(column, withGroup) + 1);
			if (StandsThere(group, column, before))
				did.push_back("its tab group already stands just below " + withName + "'s - nothing more was moved");
			else
			{
				PaletteRefUtils::ReparentPalette(group, column, before);
				did.push_back("put its tab group just below " + withName + "'s, in that column");
			}
		}
	}
	else if (how == "dock")
	{
		const PaletteRefUtils::DockLocation where =
			  side == "left"   ? PaletteRefUtils::kLeft_DockLocation
			: side == "top"    ? PaletteRefUtils::kTop_DockLocation
			: side == "bottom" ? PaletteRefUtils::kBottom_DockLocation
			:                    PaletteRefUtils::kRight_DockLocation;
		dockWanted = PaletteRefUtils::FindDockByLocation(where);
		if (!dockWanted.IsValid() || !PaletteRefUtils::IsDock(dockWanted))
		{
			out = o.str() + "there is no " + side + " dock; nothing was done";
			return false;
		}
		const PaletteRef before = (at > 0) ? ChildAtOrEnd(dockWanted, at - 1) : PaletteRef();
		const PaletteRef column = PaletteRefUtils::NewTabPaneInDock(dockWanted, PaletteRefUtils::kExpanded_TabPaneMode, before);
		if (!column.IsValid() || !PaletteRefUtils::IsTabPane(column))
		{
			out = o.str() + "a column could not be made in the " + side + " dock (NewTabPaneInDock); nothing was done";
			return false;
		}
		did.push_back("made a column in the " + side + " dock (PaletteRefUtils::NewTabPaneInDock)");
		// THE TOOLBOX IS NOT TAKEN AS "BEFORE" (another plug-in measured 2026-09-27: the column went to the end, past
		//  the toolbox); ReparentPalette does put a column before it.
		if (before.IsValid() && IndexAmong(dockWanted, column) + 1 != IndexAmong(dockWanted, before))
		{
			PaletteRefUtils::ReparentPalette(column, dockWanted, before);
			did.push_back("moved the new column to the place asked for (NewTabPaneInDock had put it elsewhere)");
		}
		if (aloneInGroup)
			PaletteRefUtils::ReparentPalette(ownGroup, column, PaletteRef());
		else
		{
			const PaletteRef group = PaletteRefUtils::NewTabGroupPalette(column);
			if (!group.IsValid() || !PaletteRefUtils::IsTabGroup(group))
			{
				out = o.str() + "a tab group could not be made in the new column; the empty column stays - NOT DONE";
				return false;
			}
			PaletteRefUtils::ReparentPalette(container, group, PaletteRef());
		}
		did.push_back(std::string("put the panel in it") + (aloneInGroup ? " (its tab group with it)" : " (alone - its tab group's other panels stay where they were)"));
	}
	else	// float
	{
		const PaletteRef made = PaletteRefUtils::NewFloatingTabGroupContainerPalette();
		const char* kind = !made.IsValid() ? "nothing"
						 : PaletteRefUtils::IsFloatingTabbedPaletteDock(made) ? "a floating dock"
						 : PaletteRefUtils::IsTabPane(made) ? "a column (tab pane)"
						 : PaletteRefUtils::IsTabGroup(made) ? "a tab group"
						 : "a palette of another kind";
		did.push_back(std::string("made a floating palette (PaletteRefUtils::NewFloatingTabGroupContainerPalette - it "
								  "answered ") + kind + ")");
		PaletteRef column = made;
		if (made.IsValid() && PaletteRefUtils::IsFloatingTabbedPaletteDock(made))
			column = PaletteRefUtils::NewTabPaneInDock(made, PaletteRefUtils::kExpanded_TabPaneMode, PaletteRef());
		if (made.IsValid() && PaletteRefUtils::IsTabGroup(made))
			PaletteRefUtils::ReparentPalette(container, made, PaletteRef());
		else if (column.IsValid() && PaletteRefUtils::IsTabPane(column))
		{
			if (aloneInGroup)
				PaletteRefUtils::ReparentPalette(ownGroup, column, PaletteRef());
			else
			{
				const PaletteRef group = PaletteRefUtils::NewTabGroupPalette(column);
				if (!group.IsValid() || !PaletteRefUtils::IsTabGroup(group))
				{
					out = o.str() + "- " + did.back() + "\na tab group could not be made in it - NOT DONE";
					return false;
				}
				PaletteRefUtils::ReparentPalette(container, group, PaletteRef());
			}
		}
		else
		{
			out = o.str() + "- " + did.back() + "\nthat is not a shape this knows how to fill - nothing was moved; NOT DONE";
			return false;
		}
		did.push_back("moved the panel into it");
		if (hasXY)
		{
			PaletteRefUtils::ForcePaletteSystemToPerformLayout();
			const PaletteRef floatDock = FloatingDockOf(ContainerOf(panelMgr, widgetID));
			if (floatDock.IsValid())
			{
				PaletteRefUtils::SetPalettePosition(floatDock, x, y);
				did.push_back("moved its floating window (SetPalettePosition)");
			}
		}
	}

	// The palette layout is not synchronous (PaletteRefUtils.h:40-41): let it run, then ask afresh.
	PaletteRefUtils::ForcePaletteSystemToPerformLayout();
	for (size_t i = 0; i < did.size(); ++i)
		o << "- " << did[i] << "\n";

	InterfacePtr<IControlView> after(QueryPanelView(panelMgr, widgetID));
	const PaletteRef afterContainer = (after != nil) ? panelMgr->GetPaletteRefContainingPanel(after) : PaletteRef();
	const bool shownAfter = panelMgr->IsPanelWithWidgetIDShown(widgetID) ? true : false;
	o << "after: shown=" << (shownAfter ? 1 : 0) << " place=" << (after != nil ? PalettePlace(after) : std::string("?"));

	bool ok = afterContainer.IsValid();
	std::string why;
	if (ok && (how == "tab" || how == "stack"))
	{
		const PaletteRef withNow = ContainerOf(panelMgr, WidgetID(withRaw));
		const PaletteRef groupNow = PaletteRefUtils::GetParentOfPalette(afterContainer);
		const PaletteRef withGroupNow = PaletteRefUtils::GetParentOfPalette(withNow);
		if (how == "tab")
			ok = (groupNow == withGroupNow);
		else
			ok = (groupNow != withGroupNow)
				 && PaletteRefUtils::GetParentOfPalette(groupNow) == PaletteRefUtils::GetParentOfPalette(withGroupNow);
		if (!ok)
			why = (how == "tab") ? "it is not in the tab group of " + withName
								 : "it is not a tab group of its own in the column of " + withName;
	}
	else if (ok && how == "dock")
	{
		ok = !PaletteRefUtils::IsPaletteFloating(afterContainer) && DockOf(afterContainer) == dockWanted;
		if (!ok)
			why = "it is not in the " + side + " dock";
	}
	else if (ok && how == "float")
	{
		ok = FloatingDockOf(afterContainer).IsValid();
		if (!ok)
			why = "it is not in a floating palette";
	}
	if (ok && !shownAfter)
		o << "\n(it is placed, and not on screen by itself: behind another tab, or folded - panel action=show "
			 "brings it forward)";
	if (!ok)
		o << "\nNOT AS ASKED: " << (why.empty() ? std::string("the panel could not be found again") : why);
	out = o.str();
	return ok;
}

/* DocumentHasWindow
   See IKIDMCPWindowQuery::DocumentHasWindow - any presentation at all, the SDK's accept_all.
*/
bool KIDMCPUIWindowQuery::DocumentHasWindow(IDataBase* db)
{
	if (db == nil)
		return false;
	// GUARDED, as CollectLayoutWindows guards it - Utils<>'s arrow is not checked.
	Utils<IDocumentUIUtils> docUI;
	if (!docUI.Exists())
		return false;
	FindPresentation_PreferCriteria noPreference;
	return docUI->FindPresentationForDocument(db, &FindPresCriteria::accept_all, noPreference) != nil;
}

/* ShowHidePanels
   See IKIDMCPWindowQuery::ShowHidePanels - the panel tool's uncover and restore (KIDMCPUncover.h).
*/
bool KIDMCPUIWindowQuery::ShowHidePanels(const std::vector<uint32>& widgetIDs, bool show, std::string& out)
{
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	if (panelMgr == nil)
	{
		out = "the panel manager could not be reached, so nothing was done";
		return false;
	}
	std::vector<std::string> names(widgetIDs.size());
	std::vector<bool> before(widgetIDs.size(), false);
	for (size_t i = 0; i < widgetIDs.size(); ++i)
	{
		const WidgetID widgetID(widgetIDs[i]);
		InterfacePtr<IControlView> view(QueryPanelView(panelMgr, widgetID));
		if (view == nil)
			continue;
		names[i] = TabTitle(panelMgr->GetPaletteRefContainingPanel(view), widgetID);
		view.reset();		// not held across the change (QueryPanelView says why)
		before[i] = panelMgr->IsPanelWithWidgetIDShown(widgetID) ? true : false;
		if (show)
			panelMgr->ShowPanelByWidgetID(widgetID, kFalse);
		else
			panelMgr->HidePanelByWidgetID(widgetID);
	}
	// ASKED AFTER THE LAYOUT HAS RUN - the palette layout is not synchronous (ShowPanel's step 5 says the same).
	PaletteRefUtils::ForcePaletteSystemToPerformLayout();

	std::ostringstream o;
	bool all = true;
	for (size_t i = 0; i < widgetIDs.size(); ++i)
	{
		if (i > 0)
			o << "\n";
		if (names[i].empty())
		{
			o << "0x" << std::hex << widgetIDs[i] << std::dec << ": no panel has that widget id - nothing was done";
			all = false;
			continue;
		}
		const bool after = panelMgr->IsPanelWithWidgetIDShown(WidgetID(widgetIDs[i])) ? true : false;
		o << (show ? "opened " : "closed ") << "\"" << names[i] << "\" (0x" << std::hex << widgetIDs[i] << std::dec
		  << ") - shown " << (before[i] ? 1 : 0) << " -> " << (after ? 1 : 0);
		if (after != show)
		{
			o << " NOT AS ASKED";
			all = false;
		}
	}
	out = o.str();
	return all;
}

CREATE_PMINTERFACE(KIDMCPUIWindowQuery, kKIDMCPUIWindowQueryImpl)


// DECLARED HERE, DEFINED AT THE FOOT OF THE FILE. The view helpers belong with Goto, which is
//  where they are used most and where the reasoning about them is written down - but Status wants
//  two of them as well, and it comes first. Re-opening the anonymous namespace is the same
//  namespace, so these are the same functions rather than new ones.
namespace
{
	std::string DescribeView(IControlView* view, int32 ordinal);
	int32       CollectLayoutViews(K2Vector<IControlView*>& views, IDataBase*& dbOut);
	IDocument*  ActiveDocument();
}

namespace
{
	/** A code point as UTF-8 for a line of the answer, the invisible ones spelled (KIDMCPUIUiReader's AppendSeen, for the
		same reason: a line break would break the line). */
	void AppendShown(std::string& out, uint32 cp)
	{
		if (cp == 0x0D || cp == 0x0A)
			out += "\\r";
		else if (cp == 0x09)
			out += "\\t";
		else if (cp < 0x20 || cp == 0xFEFF || (cp >= 0x2000 && cp <= 0x200F) || (cp >= 0xD800 && cp <= 0xF8FF))
		{
			char code[16];
			::sprintf_s(code, "<U+%04X>", cp);
			out += code;
		}
		else if (cp < 0x80)
			out += static_cast<char>(cp);
		else if (cp < 0x800)
		{
			out += static_cast<char>(0xC0 | (cp >> 6));
			out += static_cast<char>(0x80 | (cp & 0x3F));
		}
		else if (cp < 0x10000)
		{
			out += static_cast<char>(0xE0 | (cp >> 12));
			out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
			out += static_cast<char>(0x80 | (cp & 0x3F));
		}
		else
		{
			out += static_cast<char>(0xF0 | (cp >> 18));
			out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
			out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
			out += static_cast<char>(0x80 | (cp & 0x3F));
		}
	}

	/** The story's characters [from, to) as a quoted phrase, cut at kShown with "..." - the id and the index say the rest. */
	std::string QuotedCharacters(ITextModel* model, TextIndex from, TextIndex to)
	{
		const TextIndex kShown = 24;
		const TextIndex total = model->TotalLength();
		const TextIndex end = (to < total) ? to : total;
		std::string text;
		if (from < end)
		{
			TextIterator characters(model, from);
			for (TextIndex i = from; i < end && i < from + kShown; ++i, ++characters)
				AppendShown(text, static_cast<uint32>((*characters).GetValue()));
		}
		return "\"" + text + ((end - from > kShown) ? "...\"" : "\"");
	}

	/** A pane's text selection: its story (the touched reports' u + hex and the DOM's decimal id) and the range, in the DOM's
		characters' index - "5 character(s) from index 12: "Hello"" or "a caret at index 12, before "World"". The model is
		asked only after SelectionExists said text is selected: ITextTarget::GetTextModel() answers with the story a caret
		WAS in when none stands (another plug-in measured it, 2026-09-16). */
	std::string DescribeTextSelection(ISelectionManager* manager)
	{
		const std::string kindOnly("text (a range or a caret)");
		InterfacePtr<IConcreteSelection> concrete(manager->QueryConcreteSelectionBoss(kTextSelectionBoss));
		InterfacePtr<ITextTarget> target(concrete, UseDefaultIID());
		if (target == nil)
			return kindOnly;
		const UIDRef story(target->GetTextModel());
		InterfacePtr<ITextModel> model(story, UseDefaultIID());
		if (model == nil)
			return kindOnly;
		const RangeData range(target->GetRange());
		const TextIndex start = range.Start(nil);
		const TextIndex end = range.End();
		std::ostringstream o;
		if (start == end)
			o << "a caret - story u" << std::hex << story.GetUID().Get() << std::dec << " (id " << story.GetUID().Get()
			  << ") at index " << start << ", before " << QuotedCharacters(model, start, start + 12);
		else
			o << "text - story u" << std::hex << story.GetUID().Get() << std::dec << " (id " << story.GetUID().Get() << "), "
			  << (end - start) << " character(s) from index " << start << ": " << QuotedCharacters(model, start, end);
		// A cell's or a footnote's text is the story's too, after its body (story-kinds-and-threads): said, as WhatIsAt does.
		if (start >= model->GetPrimaryStoryThreadSpan())
			o << " (in a table cell or a footnote of the story)";
		return o.str();
	}

	/** A pane's cell selection: the table (u + hex, and the DOM's id) and the area as the DOM's rows' and columns' index
		counts them, from 0, with how many cells it holds - a merged cell once. */
	std::string DescribeCellSelection(ISelectionManager* manager)
	{
		const std::string kindOnly("table cells");
		Utils<ISelectionUtils> selectionUtils;
		InterfacePtr<ITableSelectionSuite> suite(selectionUtils.Exists() ? selectionUtils->QueryTableSelectionSuite(manager) : nil);
		if (suite == nil)
			return kindOnly;
		// THE TABLE FROM THE CELL SELECTION'S OWN TARGET (2026-12-02): ITableSelectionSuite::QuerySelectedTableModel is marked
		//  "For Internal Use ONLY - used only by the tables code" (KIDMCP goes to the Exchange); ITableTarget::QueryModel is the
		//  public way, the snippets' (SnpGetTableParcel), on the table selection's concrete boss as the text's ITextTarget is above.
		InterfacePtr<IConcreteSelection> concrete(manager->QueryConcreteSelectionBoss(kTableSelectionBoss));
		InterfacePtr<ITableTarget> target(concrete, UseDefaultIID());
		InterfacePtr<ITableModel> table(target != nil ? target->QueryModel() : nil);
		const GridArea area = suite->GetSelection();
		if (table == nil || area.IsEmpty())
			return kindOnly;
		int32 cells = 0;
		ITableModel::const_iterator cell(table->begin(area));		// (SnpGetTableParcel's way)
		const ITableModel::const_iterator last(table->end(area));
		for (; cell != last; ++cell)
			++cells;
		const UID uid = ::GetUID(table);
		std::ostringstream o;
		o << "table cells - table u" << std::hex << uid.Get() << std::dec << " (id " << uid.Get() << "): rows "
		  << area.topRow << " to " << (area.bottomRow - 1) << ", columns " << area.leftCol << " to " << (area.rightCol - 1)
		  << " (from 0, as the DOM's index), " << cells << " cell(s)";
		return o.str();
	}

	/** What one pane of a layout window has selected, in a phrase - Status' line under each view (2026-10-19).
		EACH PANE HAS A SELECTION OF ITS OWN: a split window's second pane has a selection manager of its own, and what
		 is selected there is not the window's DOM selection (layoutWindows[i].selection reads the first pane's) -
		 measured with a test plug-in's panesel probe (2026-10-19); another plug-in's regression read it from a test build's log for want of this
		 line. The manager is the pane's view's (ISelectionUtils::QueryViewSelectionManager - Adobe's trackers' way, and
		 another plug-in's ForEachWindowSelection); its page items are the layout hit-test suite's concrete selection's (another plug-in's
		 ReadSelectedItems - a test plug-in measured that route), standoffs stripped as the SDK's snippets read a selection
		 (SnpInspectLayoutModel.cpp). Text and table cells are named by kind only. Nothing is selected or changed. */
	std::string DescribePaneSelection(IControlView* pane)
	{
		Utils<ISelectionUtils> selectionUtils;
		if (pane == nil || !selectionUtils.Exists())
			return "not read (no selection utilities)";
		InterfacePtr<ISelectionManager> manager(selectionUtils->QueryViewSelectionManager(pane));
		if (manager == nil)
			return "not read (this pane has no selection manager)";

		InterfacePtr<ILayoutHitTestSuite> hitSuite(selectionUtils->QueryLayoutHitTestSuite(manager));
		InterfacePtr<IConcreteSelection> concrete(hitSuite, UseDefaultIID());
		InterfacePtr<ILayoutTarget> target(concrete, UseDefaultIID());
		if (target != nil)
		{
			const UIDList items = target->GetUIDList(kStripStandoffs);
			if (items.Length() > 0)
			{
				// The id as the touched reports write it (u + hex, the INX Self) and as a script asks for it (decimal).
				std::ostringstream o;
				o << items.Length() << " page item(s) - ";
				const int32 named = (items.Length() < 12) ? items.Length() : 12;
				for (int32 i = 0; i < named; ++i)
					o << (i > 0 ? ", " : "") << "u" << std::hex << items[i].Get() << std::dec << " (id "
					  << items[i].Get() << ")";
				if (named < items.Length())
					o << ", ... (" << items.Length() << " in all)";
				return o.str();
			}
		}
		// WHICH TEXT AND WHICH CELLS (2026-11-06, another plug-in's proposal of 11-05): "text" and "table cells" by kind alone made another plug-in's
		//  test write a script (app.selection[0] and each cell's parentRow.index) to see where a row's click had landed.
		if (manager->SelectionExists(kTextSelectionBoss, ISelectionManager::kAnySelection))
			return DescribeTextSelection(manager);
		if (manager->SelectionExists(kTableSelectionBoss, ISelectionManager::kAnySelection))
			return DescribeCellSelection(manager);
		if (manager->SelectionExists(kInvalidClass, ISelectionManager::kAnySelection))
			return "something other than page items, text or table cells";
		return "nothing";
	}
}


bool KIDMCPUIWindowQuery::Status(std::string& out)
{
	PresentationSequence windows;
	const uint32 count = CollectLayoutWindows(windows);

	std::ostringstream o;
	OpenLine(o, "windows", count);

	// AN EMPTY LIST IS AN ANSWER, NOT A FAILURE. "No documents are open" is a true and useful
	//  reply; returning false here would send the caller hunting for a fault that is not there.
	if (windows.empty())
	{
		o << "  (none - no document is open)";
		out = o.str();
		return true;
	}

	// EVERY WINDOW WITH ITS OWN VIEWS (2026-09-02). Only the FRONT document's views used to
	//  be described, which said nothing about the second document's window - and the caller of
	//  this tool most often has two documents open on purpose.
	//  THE PANES ARE FOUND BY WidgetID, THE WAY THE PRODUCT DOES IT (spellpanel's
	//   PrivateSpellingUtils.cpp:362 and another plug-in's code): a presentation is a panel, and
	//   its layout view is the widget kLayoutWidgetID; a split window has a second one,
	//   kLayoutSecondaryPanelWidgetID. Both are public.
	//  IDocumentPresentation::GetSelectableViews did this until 2026-09-02 (evening) and is
	//   marked "Internal use only" in its header. It went the day KIDMCP was set to go to Adobe
	//   Exchange after all, which bans every internal-marked API here as it already
	//   does in another plug-in and another plug-in (superseded the same day).
	IDocument* const active = ActiveDocument();
	for (uint32 i = 0; i < windows.size(); ++i)
	{
		if (windows[i] == nil)
			continue;
		DescribeInto(o, windows[i], i + 1);
		if (active != nil && windows[i]->GetDocument() == active)
			o << " active=yes";
		o << "\n";

		// Only a view that is looking at a spread is a place the caller can be sent to, so only
		// those are listed.
		// A SPLIT WINDOW'S SECOND PANE IS THE kLayoutWidgetID INSIDE THE kLayoutSecondaryPanelWidgetID PANEL, WHILE THAT
		//  VIEW IS SHOWN (2026-10-19). The panel itself was asked for its layout data until then, and a panel carries none
		//  (a test plug-in's panesel probe: lcd=0), so a split window listed its first pane alone - measured on another plug-in's split window lc1.
		//  The product's way, and another plug-in's (ForEachWindowSelection): the panel's own IPanelControlData finds the view inside
		//  it, and only a shown one counts - every window holds a hidden second pane.
		InterfacePtr<IPanelControlData> panel(windows[i], UseDefaultIID());
		IControlView* panes[2] = { (panel != nil) ? panel->FindWidget(kLayoutWidgetID) : nil, nil };
		InterfacePtr<IPanelControlData> split((panel != nil) ? panel->FindWidget(kLayoutSecondaryPanelWidgetID) : nil,
											  UseDefaultIID());
		IControlView* const second = (split != nil) ? split->FindWidget(kLayoutWidgetID) : nil;
		if (second != nil && second->IsVisible())
			panes[1] = second;
		int32 shown = 0;
		for (int32 v = 0; v < 2; ++v)
		{
			IControlView* const view = panes[v];
			if (view == nil)
				continue;
			InterfacePtr<ILayoutControlData> layout(view, UseDefaultIID());
			if (layout == nil || layout->GetSpreadRef().GetUID() == kInvalidUID)
				continue;
			o << "  " << DescribeView(view, ++shown) << (v == 1 ? "   (the split window's second pane)" : "") << "\n"
			  << "      selected: " << DescribePaneSelection(view) << "\n";
		}
		if (shown == 0)
			o << "    (no layout view reports a position - the window may be minimised)\n";

		// (2026-10-28, another plug-in's scroll bar map run) THE WINDOW'S SCROLL BARS, where each stands - ICounterControlData's getters
		//  on the presentation's kVertScrollBarWidgetID / kHorzScrollBarWidgetID (public). Another plug-in draws its map beside the
		//  vertical one and read them through a a test plug-in probe; the thumb's own rectangle is Drover's (not public) and is not read.
		if (panel != nil)
		{
			std::ostringstream bars;
			const WidgetID ids[2] = { kVertScrollBarWidgetID, kHorzScrollBarWidgetID };
			const char* const names[2] = { "vertical", "horizontal" };
			for (int32 b = 0; b < 2; ++b)
			{
				InterfacePtr<ICounterControlData> counter(panel->FindWidget(ids[b]), UseDefaultIID());
				if (counter == nil)
					continue;
				bars << (bars.tellp() > 0 ? "; " : "") << names[b] << " " << counter->GetValue() << " in "
					 << counter->GetMinimum() << ".." << counter->GetMaximum() << " page=" << counter->GetPageSize()
					 << " step=" << counter->GetIncrement();
			}
			if (bars.tellp() > 0)
				o << "    scroll bars: " << bars.str() << "\n";
		}
	}

	// ***** THE FRONT VIEW IS NOT REPEATED. *****
	//
	// It is one of the windows above. Until 2026-09-02 a "looking at:" block described the
	// active document's views here, and only those.
	//
	// ***** WHAT THE PAGES PANEL HAS SELECTED IS NOT REPORTED HERE, AND THAT IS A
	// ***** DECISION MADE AFTER CRASHING INDESIGN WITH IT (2026-09-01).
	//
	// A DescribePagesPanelSelection was written, reading IUIDListControlData off
	// kPagesPanelWidgetBoss - the only route there is. It crashed on its first call
	// (EXCEPTION_ACCESS_VIOLATION): the immediate fault was Utils<IPanelMgr>()-> dereferencing
	// without a nil check, but Length___ and GetUID___ carry
	// Adobe's mark for INTERNAL USE and had no place on the path of a status call that gets
	// made constantly. inspect_ui walks the Pages panel through documented interfaces; when the
	// page-versus-spread question comes up again, that is where to ask it.

	out = o.str();
	return true;
}


bool KIDMCPUIWindowQuery::Minimize(std::string& out)
{
	PresentationSequence windows;
	const uint32 count = CollectLayoutWindows(windows);

	std::ostringstream o;
	OpenLine(o, "minimize", count);

	if (windows.empty())
	{
		out = o.str() + "  (nothing to minimize - no document is open)";
		return false;
	}

	// READ THE ARRANGEMENT BEFORE CHANGING IT, IN A PASS OF ITS OWN. One loop cannot do both:
	// by the time the second window is examined the first has already been floated by us, and
	// "was everything tabbed?" would answer no for a reason we caused.
	// ONLY ON THE FIRST minimize OF A RUN. A second call finds everything floating - by our own
	//  doing - and must not overwrite the answer the first one recorded.
	if (!gRemembered)
	{
		bool allTabbed = true;
		for (uint32 i = 0; i < windows.size(); ++i)
		{
			if (windows[i] != nil && windows[i]->IsFloating())
				allTabbed = false;
		}
		gAllWereTabbed = allTabbed;
		gRemembered    = true;
	}

	uint32 done = 0;
	for (uint32 i = 0; i < windows.size(); ++i)
	{
		IDocumentPresentation* const pres = windows[i];
		if (pres == nil)
			continue;

		o << "  " << NameOf(pres, i + 1) << ": ";

		// FLOAT FIRST, AND ONLY IF IT IS NOT FLOATING ALREADY. A docked presentation cannot be
		//  minimised at all (IDocumentPresentation.h:89-96), so this is not a preference - it is
		//  the step that makes the next one possible.
		if (!pres->IsFloating())
		{
			pres->Float();
			o << "floated, ";
		}

		// GUARDED, BECAUSE IT IS A TOGGLE. Calling it on a window that is already minimised would
		//  bring it BACK - the opposite of what was asked, on exactly the windows a second call
		//  should have left alone.
		if (!pres->IsMinimized())
		{
			pres->Minimize();
			++done;
			o << "minimized";
		}
		else
		{
			o << "already minimized";
		}
		o << "\n";
	}

	o << "-- " << done << " newly minimized --";
	out = o.str();

	// TRUE EVEN WHEN done IS ZERO, as long as there were windows: "they were all minimised
	//  already" is success by any reading a caller cares about.
	return true;
}


bool KIDMCPUIWindowQuery::Restore(std::string& out)
{
	PresentationSequence windows;
	const uint32 count = CollectLayoutWindows(windows);

	std::ostringstream o;
	OpenLine(o, "restore", count);

	if (windows.empty())
	{
		out = o.str() + "  (nothing to restore - no document is open)";
		return false;
	}

	uint32 done = 0;
	bool anyFloating = false;
	for (uint32 i = 0; i < windows.size(); ++i)
	{
		IDocumentPresentation* const pres = windows[i];
		if (pres == nil)
			continue;

		o << "  " << NameOf(pres, i + 1) << ": ";

		if (pres->IsMinimized())
		{
			// THE SAME TOGGLE, IN THE OTHER DIRECTION. This is the whole reason the SDK route was
			//  chosen over the scripting DOM, whose restore() does nothing in any state.
			pres->Minimize();
			++done;
			o << "restored";
		}
		else
		{
			o << "was not minimized";
		}

		if (pres->IsFloating())
			anyFloating = true;

		o << "\n";
	}

	o << "-- " << done << " restored --";

	// PUT THEM BACK IN THEIR TABS WHEN THAT IS WHERE THEY CAME FROM (2026-08-31).
	//  Floating is not a state anybody chose - it is the price of being able
	//  to minimize at all - so leaving it behind would mean this tool rearranged a workspace
	//  as a side effect of hiding it for a moment.
	// ONLY WHEN EVERY WINDOW WAS TABBED WHEN WE STARTED. Consolidate gathers ALL of them,
	//  so a window the user deliberately floated would be dragged in with ours.
	if (anyFloating && gRemembered && gAllWereTabbed)
	{
		std::string why;
		if (ConsolidateWindows(why))
			o << "\n[i] put back into one tab group, which is how they were before minimize.";
		else
			o << "\n[!] left FLOATING: " << why << ". Window > Arrange > Consolidate All "
				 "Windows puts them back together.";
	}
	else if (anyFloating)
	{
		o << "\n[i] windows left FLOATING, deliberately: "
		  << (gRemembered ? "at least one was already floating before minimize, and "
							"Consolidate All Windows would gather that one in too"
						  : "this session did not minimize them, so there is no arrangement "
							"on record to put back")
		  << ". Window > Arrange > Consolidate All Windows puts them together if wanted.";
	}

	// FORGOTTEN ONCE USED. The arrangement on record describes one minimize/restore pair;
	//  keeping it would let a later restore consolidate for a reason already served.
	gRemembered    = false;
	gAllWereTabbed = false;

	out = o.str();
	return true;
}

//========================================================================================
//  WHERE THE VIEWS ARE LOOKING, AND HOW TO MOVE THEM.
//
//  WHY ANY OF THIS IS IN C++ AT ALL: the scripting DOM can set zoomPercentage and NOTHING
//  ELSE. There is no way to say where a view is looking - a script cannot move the layout view's
//  position, which is the reason this exists.
//
//  THE SHAPE IS BORROWED, NOT INVENTED. Moving to a page is a two-step operation and both steps
//  have worked examples on this machine: kSetSpreadCmdBoss to choose the spread (another plug-in's code,
//  and another plug-in before it; the SDK's own is
//  sdksamples/dynamicmenu/DynMnuActionComponent.cpp, which uses the ILayoutUIUtils wrapper), then
//  IPanorama to centre the PAGE - because on a facing-pages document the spread command leaves
//  the wrong half in the middle of the screen. Driving IPanorama directly has NO example anywhere
//  in the SDK; another plug-in is the only one.
//
//  NONE OF IT DIRTIES THE DOCUMENT. Measured by another plug-in on 2026-08-18 across two documents, both
//  clean before and after: scrolling and choosing a spread are view state, not model state.
//========================================================================================

namespace
{

/** The document the user is working in, or nil.

	IActiveContext, AND NOT THE TWO OBVIOUS ALTERNATIVES. GetNthDoc(0) is the head of a list and
	 has nothing to do with what is in front; GetFrontDocument answers about the LAYOUT view and
	 goes wrong when a story editor is frontmost. Only this one means "the document the person is
	 working in" (where the other two cost a bug). */
IDocument* ActiveDocument()
{
	ISession* const session = GetExecutionContextSession();
	IActiveContext* const active = (session != nil) ? session->GetActiveContext() : nil;
	return (active != nil) ? active->GetContextDocument() : nil;
}

/** The panorama of a layout view - the object that knows where it is looking - addref'd, or nil. */
IPanorama* QueryPanoramaOf(IControlView* view)
{
	if (view == nil)
		return nil;

	InterfacePtr<IPanorama> direct(view, UseDefaultIID());
	if (direct != nil)
	{
		direct->AddRef();
		return direct.get();
	}

	// A SPLIT LAYOUT PANE HOLDS NO PANORAMA OF ITS OWN and its parent does. Another plug-in walks the same
	//  step for the same reason.
	InterfacePtr<IWidgetParent> parent(view, UseDefaultIID());
	if (parent == nil)
		return nil;
	return static_cast<IPanorama*>(parent->QueryParentFor(IID_IPANORAMA));
}

/** The point a request names, in pasteboard coordinates - or false when it names none.

	ONE PLACE THAT TURNS A REQUEST INTO A POINT. A coordinate is used as given; a page becomes the centre of its own
	 rectangle.
*/
bool ResolveTarget(IDataBase* db, UID pageUID, const ViewTarget& where, PBPMPoint& out)
{
	if (where.fHaveXY)
	{
		out = PBPMPoint(PMReal(where.fX), PMReal(where.fY));
		return true;
	}

	if (pageUID == kInvalidUID)
		return false;

	InterfacePtr<IGeometry> pageGeo(db, pageUID, UseDefaultIID());
	if (pageGeo == nil)
		return false;

	const PMRect box = Utils<Facade::IGeometryFacade>()->GetItemBounds(
		::GetUIDRef(pageGeo), Transform::PasteboardCoordinates(), Geometry::PathBounds());

	out = PBPMPoint((box.Left() + box.Right()) / PMReal(2.0), (box.Top() + box.Bottom()) / PMReal(2.0));
	return true;
}


/** Puts one point at the centre of one view - ScrollContentLocationToFrameCenter, the documented way. (Corners, by
	ScrollViewEdgeTo, were the anchor's until 2026-10-13.) */
void PlaceInView(IPanorama* pano, const PBPMPoint& pt)
{
	if (pano != nil)
		pano->ScrollContentLocationToFrameCenter(pt, kTrue);
}


/** Puts a PAGE into one view - the spread that holds it, and which page of that spread is current.
	(This description stood above ResolveTarget until 2026-10-12.)

	kSetPageCmdBoss, NOT kSetSpreadCmdBoss, AND THE DIFFERENCE IS VISIBLE ON SCREEN. The spread
	 command moves the view and says nothing about pages; this one also tells the view WHICH PAGE
	 is the current one - which is what the page field at the bottom of the layout window reads,
	 and what "current page" means to every other part of InDesign. On a facing-pages document the
	 spread command alone leaves that field naming whichever page it liked.
	 THE FIRST VERSION OF THIS FILE USED kSetSpreadCmdBoss, and it showed at once: with
	  kSetPageCmdBoss the layout view's page field names the right page as well.

	THERE IS NO EXAMPLE OF THIS COMMAND ANYWHERE IN THE SDK. Measured 2026-09-01: zero hits
	 for kSetPageCmdBoss in the whole of source/, declaration aside (SpreadID.h:111). The shape
	 below comes from an earlier Kohaku plug-in - KESLayout.cpp in
	 InDesignSDK_KohakuExtendScript_Plug-In - which is the only worked example that exists.
	IT WANTS BOTH HALVES: the SPREAD in the item list, and the PAGE in an IUIDData. Giving it only
	 the spread is the same as the older command.

	@return true when the command ran. */
bool EnsureViewShowsPage(IControlView* view, IDataBase* db, UID pageUID)
{
	if (view == nil || db == nil || pageUID == kInvalidUID)
		return false;

	InterfacePtr<IHierarchy> pageHier(db, pageUID, UseDefaultIID());
	if (pageHier == nil)
		return false;
	const UID spreadUID = pageHier->GetSpreadUID();
	if (spreadUID == kInvalidUID)
		return false;

	InterfacePtr<ILayoutControlData> layout(view, UseDefaultIID());
	if (layout == nil)
		return false;

	// THE COMMAND NAMES A VIEW, so what it is given is THAT VIEW'S OWN document.
	IDocument* const viewDoc = layout->GetDocument();
	if (viewDoc == nil || ::GetDataBase(viewDoc) != db)
		return false;		// a UID means nothing outside the database it came from

	// A FAILED MOVE MUST NOT ESCAPE. An error left standing rolls back work that had nothing to
	//  do with it, and clearing it unconditionally
	//  would also clear one that was already set on the way in - which is what this class is for.
	GlobalErrorStatePreserver keepErrorState;

	InterfacePtr<ICommand> setPageCmd(CmdUtils::CreateCommand(kSetPageCmdBoss));
	if (setPageCmd == nil)
		return false;

	InterfacePtr<ISpread> spread(db, spreadUID, UseDefaultIID());
	if (spread == nil)
		return false;
	setPageCmd->SetItemList(UIDList(spread));

	InterfacePtr<ILayoutCmdData> cmdData(setPageCmd, UseDefaultIID());
	if (cmdData == nil)
		return false;
	cmdData->Set(::GetUIDRef(viewDoc), layout);

	InterfacePtr<IUIDData> uidData(setPageCmd, UseDefaultIID());
	if (uidData == nil)
		return false;
	uidData->Set(UIDRef(db, pageUID));

	if (CmdUtils::ProcessCommand(setPageCmd) != kSuccess)
	{
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		return false;
	}
	return true;
}

/** Reads the zoom the caller asked for.

	THE FIT WORDS ARE THE SDK'S OWN, not an invention of this file: ILayoutControlData::FitSetting
	 already has kFitPage, kFitSpread and kFitPasteboard, and MakeZoomCmd takes one. So "fit-page"
	 costs no arithmetic of ours and behaves exactly as the View menu does.
	@return false when the word is not one we know, with why saying so. */
bool ParseZoom(const std::string& zoom, ILayoutControlData::FitSetting& fit, PMReal& pct,
			   std::string& why)
{
	fit = ILayoutControlData::kFitNone;
	pct = PMReal(0.0);

	if (zoom.empty())
		return true;				// leave the magnification alone

	if (zoom == "fit-page")   { fit = ILayoutControlData::kFitPage;       return true; }
	if (zoom == "fit-spread") { fit = ILayoutControlData::kFitSpread;     return true; }
	if (zoom == "fit-all")    { fit = ILayoutControlData::kFitPasteboard; return true; }

	// A bare number is a percentage. A trailing '%' is accepted because somebody will write one.
	std::string digits(zoom);
	if (!digits.empty() && digits[digits.size() - 1] == '%')
		digits.erase(digits.size() - 1);

	const double value = ::atof(digits.c_str());
	if (value <= 0.0)
	{
		why = "zoom must be fit-page, fit-spread, fit-all, or a percentage such as \"200\" - "
			  "\"" + zoom + "\" is none of those.";
		return false;
	}

	// PER CENT IN, FACTOR OUT. MakeZoomCmd takes 1.0 for 100%, which is what the UI's zoom field
	//  divides by too.
	pct = PMReal(value / 100.0);
	return true;
}

/** How each view is described in an answer: its magnification and what is at its centre. */
std::string DescribeView(IControlView* view, int32 ordinal)
{
	std::ostringstream o;
	o << "  view " << ordinal << ": ";

	InterfacePtr<IPanorama> pano(QueryPanoramaOf(view));
	if (pano == nil)
		return o.str() + "no panorama (this view cannot report where it is looking)";

	// kTrue = THE ACTUAL ZOOM, not the number in the zoom widget. The two differ on a
	//  high-resolution monitor, and the honest one is the one that describes the pixels.
	const PMReal scale = pano->GetXScaleFactor(kTrue);
	const PMPoint centre = pano->GetContentLocationAtFrameCenter();

	// BOTH ANCHORS, BECAUSE TOGETHER THEY ARE THE WHOLE VISIBLE RECTANGLE: the half-size is
	//  centre - topLeft, so a reader who has these two lines knows exactly what is on screen and
	//  does not have to ask for a third number.
	// GetContentLocationAtFrameOrigin, NOT GetScrollOffset_neg. The header says the older one
	//  "had a sign error" and is kept only so old code still compiles - calling it here would put
	//  a negated point into a report that nothing else would contradict.
	const PMPoint topLeft = pano->GetContentLocationAtFrameOrigin();

	// TWO ZOOMS, BECAUSE THERE ARE TWO NUMBERS AND THEY DISAGREE. kTrue is the ACTUAL
	//  scale - what the pixels do - and kFalse is what InDesign puts in its zoom box. On this
	//  machine they differ by the display scaling: 150% actual reads 112.5% in the box, and
	//  the DOM agrees with the box (zoomPercentage = 112.5, measured 2026-09-01).
	// PRINTING ONE OF THEM INVITES THE READER TO USE IT AS THE OTHER, which is the trap
	//  of the two page numbers - and it had already caught the caller of this
	//  tool: goto{zoom:"150"} was reported back as 150% while the user was looking at 112.5%.
	const PMReal uiScale = pano->GetXScaleFactor(kFalse);

	o << "zoom " << ::ToDouble(uiScale) * 100.0 << "% (as InDesign shows it; "
	  << ::ToDouble(scale) * 100.0 << "% actual)"
	  << "   centre (" << ::ToDouble(centre.X()) << ", " << ::ToDouble(centre.Y()) << ") pt"
	  << "   top-left (" << ::ToDouble(topLeft.X()) << ", " << ::ToDouble(topLeft.Y()) << ") pt"
	  << "   limits " << ::ToDouble(pano->GetMinScaleFactor()) * 100.0 << "%.."
	  << ::ToDouble(pano->GetMaxScaleFactor()) * 100.0 << "%";

	InterfacePtr<ILayoutControlData> layout(view, UseDefaultIID());
	if (layout != nil)
		o << "   spread uid " << layout->GetSpreadRef().GetUID().Get();

	// ***** AND WHICH PAGE THIS VIEW CALLS THE CURRENT ONE. *****
	//
	// READ THE WAY INDESIGN'S OWN PAGE FIELD READS IT. GetVisiblePageUID is documented as
	//  finding "visible page whose center is nearest the view's center (WHAT THE PAGE NAVIGATION
	//  WIDGET SHOWS)" - ILayoutUIUtils.h:199-206 - so this is the same number the person sees at
	//  the bottom left of their window, not a second opinion about it.
	// IT EXISTS BECAUSE THE OBVIOUS WAY TO MEASURE THIS WAS MEASURING SOMETHING ELSE
	//  (2026-09-01). Checking whether goto had set the current page meant reading
	//  app.layoutWindows[0].activePage through run_extendscript - and run_extendscript then hid the
	//  layout windows on every call (until 2026-09-02), so the reading was taken after the state had
	//  been disturbed by the act of reading it. The zoom came back 33% when goto had just set 44%. A test that
	//  moves what it measures is worse than no test.
	// => Reported here, where nothing has to be run to see it.
	if (layout != nil)
	{
		IDocument* const doc = layout->GetDocument();
		IDataBase* const db  = (doc != nil) ? ::GetDataBase(doc) : nil;
		if (db != nil)
		{
			// THE ARROW IS THE DANGER, NOT THE RESULT, AND THIS FILE HAS ALREADY PAID FOR THAT
			//  ONCE. Utils<T>::operator-> hands fFace back without looking at it (Utils.h:95), so an
			//  unreachable facade is dereferenced ON THE ARROW - a nil test on what it returned
			//  never gets to run. The crash of 2026-09-01 was exactly this (Utils<IPanelMgr>()->
			//  GetVisiblePanel, in a Pages-panel reading Status no longer makes - see its note), and
			//  only that one call was fixed at the time.
			//  Exists() (Utils.h:107) is the SDK's own test, and the other Utils<> calls in this
			//  file are guarded the same way from here on.
			// A MISSING FACADE IS NOT AN ERROR HERE. The page number is one field of a
			//  description; without it the view still reports everything else, which is worth more
			//  than failing the whole call over a label.
			Utils<ILayoutUIUtils> layoutUiUtils;
			const UID pageUID = layoutUiUtils.Exists() ? layoutUiUtils->GetVisiblePageUID(view)
													   : kInvalidUID;
			InterfacePtr<IPageList> pages(db, db->GetRootUID(), UseDefaultIID());
			if (pages != nil && pageUID != kInvalidUID)
			{
				// THE SAME LABEL EVERY OTHER PAGE NAME IN KIDMCP USES - no section prefix, the
				//  section's own style ("iv", not "4") - as the page list, verify, the copy and the Pages
				//  panel reader write it. Until 2026-10-12 this alone took the defaults (the section
				//  prefix, and arabic numerals always), so one page had two names in one session.
				PMString label;
				pages->GetPageString(pageUID, &label, kFalse /*section name*/,
									 kFalse /*the section's own style*/);

				// BOTH NUMBERS, BECAUSE THEY ARE DIFFERENT NUMBERS. The label is the page's name in
				//  the Pages panel (sections and a document that starts at 0 both move it); the index
				//  is the document order, which is what goto and capture count in. Printing only
				//  one of them invites the reader to use it as the other
				//  (and it is the panel's number, not the folio printed
				//  on the page, which skips a hidden spread).
				o << "   page \"" << label.GetUTF8String() << "\""
				  << " (document order " << (pages->GetPageIndex(pageUID) + 1) << ")";
			}
		}
	}

	return o.str();
}

/** Where one view was looking, kept so it can be put back.

	WRITTEN BY HAND BECAUSE THE SDK'S OWN VERSION DOES NOT WORK. IPanorama has
	 SavePerspective/RestorePerspective, they compile, they return, and MEASURED 2026-09-01 they
	 restore nothing: a view moved to page 2 at 150%, remembered, moved to page 9 at 400% and
	 recalled came back reading "zoom 400%, centre (-297, 4154)" - exactly where it had been left.
	 That is probably why no caller exists anywhere in the SDK.
	=> The two numbers that matter can be read and written through the same calls goto already
	  uses, so they are read and written here.
	STILL ONE SLOT, like the SDK's: a second remember overwrites the first. Deliberate - a stack
	 would need a discipline for unwinding it that nobody would keep. */
struct ViewMark
{
	PMReal  fZoom;
	PMPoint fCentre;
	/** THE PAGE, NOT THE SPREAD - and it used to be the spread, recorded and never used.
		MEASURED 2026-09-01: remember on page 2, goto page 30, recall - the zoom and the centre
		came back correctly and "spread uid" still read 494, which is page 30's. The view was
		looking at page 2 while InDesign still believed the current spread was elsewhere, and
		nothing in the report contradicted it because the PAGE is worked out from the view centre
		and therefore read right.
		A PAGE IS THE RIGHT THING TO KEEP because EnsureViewShowsPage - what goto already uses -
		 takes a page and derives the spread from it. Keeping the spread meant keeping the half
		 that could not be handed to the one function that does this properly. */
	UID     fPage;

	/** The magnification AS INDESIGN SHOWS IT, kept only so the answer can say it.
		fZoom ABOVE IS THE ACTUAL SCALE and stays that way, because it is handed straight back
		 to MakeZoomCmd. The two differ by the display scaling, and printing the actual one made
		 remember report 200% about the very view recall then reported as 150% - two numbers for
		 one thing, in adjacent answers. */
	PMReal  fZoomUi;

	ViewMark() : fZoom(0.0), fPage(kInvalidUID), fZoomUi(0.0) {}
};

std::vector<ViewMark> gMarks;

/** Every layout view of the active document, with the database they belong to.
	@return how many there are; 0 when there is no document or no window. */
int32 CollectLayoutViews(K2Vector<IControlView*>& views, IDataBase*& dbOut)
{
	dbOut = nil;

	IDocument* const doc = ActiveDocument();
	if (doc == nil)
		return 0;

	dbOut = ::GetDataBase(doc);
	if (dbOut == nil)
		return 0;

	// GUARDED FOR THE REASON GIVEN IN DescribeView ABOVE - the arrow, not the result.
	// ZERO VIEWS IS ALREADY A CASE EVERY CALLER HANDLES (there are two returns of 0 above this
	//  one), so an unreachable facade lands in a path that is tested rather than in a new one.
	Utils<ILayoutViewUtils> layoutViewUtils;
	if (!layoutViewUtils.Exists())
		return 0;

	layoutViewUtils->GetAllLayoutViews(views, nil, dbOut);
	return static_cast<int32>(views.size());
}

}	// anonymous namespace


bool KIDMCPUIWindowQuery::Goto(int32 pageOrdinal, const std::string& zoom,
							   const ViewTarget& where, std::string& out)
{
	ILayoutControlData::FitSetting fit = ILayoutControlData::kFitNone;
	PMReal pct(0.0);
	std::string why;
	if (!ParseZoom(zoom, fit, pct, why))
	{
		out = "goto: " + why;
		return false;
	}

	K2Vector<IControlView*> views;
	IDataBase* db = nil;

	// ***** A HIDDEN WINDOW HAS NO VIEW TO MOVE, SO IT IS BROUGHT BACK FIRST. *****
	//
	// MEASURED, AND IT CONTRADICTED THE MESSAGE THAT USED TO STAND HERE (2026-09-01). That
	//  message said a hidden window "still counts - its window exists"; in fact
	//  GetAllLayoutViews returns NOTHING for a minimised window, so goto answered "there is no
	//  layout window open" on a document that was plainly open. (run_extendscript then hid the
	//  windows on every call, which made that goto's ordinary state; the hiding went on 2026-09-02,
	//  and layout_windows hide still leaves them so.)
	// SHOWING IS THE RIGHT ANSWER RATHER THAN AN ERROR, because of what goto is FOR: it exists to
	//  put something in front of the user. A goto that refused because the window was hidden would
	//  be refusing the very thing it was asked to do. Showing is otherwise the caller's decision
	//  (layout_windows show), so the decision is simply being made here, by the caller who asked to
	//  see a page.
	if (CollectLayoutViews(views, db) == 0)
	{
		std::string shown;
		Restore(shown);
		views.clear();
		CollectLayoutViews(views, db);
	}

	if (views.empty())
	{
		out = "goto: there is no layout window open on the active document, so there is nothing to "
			  "move. Is a document open?";
		return false;
	}

	// Which page. pageOrdinal 0 means "leave the position alone and only change the zoom".
	//  THE SPREAD IS NOT WORKED OUT HERE ANY MORE: EnsureViewShowsPage reads it from the page,
	//   which keeps that question in one place now that the command wants both halves.
	UID pageUID = kInvalidUID;
	if (pageOrdinal > 0)
	{
		InterfacePtr<IPageList> pages(db, db->GetRootUID(), UseDefaultIID());
		if (pages == nil)
		{
			out = "goto: the active document has no page list.";
			return false;
		}

		const int32 count = pages->GetPageCount();
		if (pageOrdinal > count)
		{
			std::ostringstream e;
			e << "goto: this document has " << count << " page(s), so page " << pageOrdinal
			  << " does not exist. NOTE pages are counted here IN DOCUMENT ORDER, from 1 - the "
				 "same way capture counts them, and NOT the number printed on the page.";
			out = e.str();
			return false;
		}

		pageUID = pages->GetNthPageUID(pageOrdinal - 1);
	}

	std::ostringstream o;
	o << "goto: " << views.size() << " layout view(s)";
	if (pageOrdinal > 0)
		o << ", page " << pageOrdinal << " (document order)";
	if (!zoom.empty())
		o << ", zoom " << zoom;
	o << "\n";
	// A ZOOM PAST THE VIEW'S LIMITS IS TAKEN TO THE LIMIT (2026-12-16, the usability round: 999999% stood at 4000% under a head line
	//  that read "zoom 999999%"): what the first view shows against what was asked, said right under the head line.
	std::string zoomNotAsAsked;

	int32 switched = 0;
	for (int32 i = 0; i < static_cast<int32>(views.size()); ++i)
	{
		IControlView* const view = views[i];
		if (view == nil)
			continue;

		// THE PAGE COMMAND FIRST. A page on another spread cannot be scrolled to at all until its
		//  spread is the one the view is showing - the coordinates from before the switch are not
		//  to be trusted, which is the order SnapTracker uses as well.
		InterfacePtr<IPanorama> pano(QueryPanoramaOf(view));

		// AND THE MAGNIFICATION IS TAKEN FIRST, BECAUSE THE PAGE COMMAND CHANGES IT WITHOUT
		//  BEING ASKED. MEASURED 2026-09-01, twice: at 400%, goto{page:2} with no zoom argument
		//  came back at 70.0804%, and so did goto{page:1,anchor:"top-left"}. kSetPageCmdBoss fits
		//  the page it moves to. That is fine when the caller asked for a magnification and about
		//  to be overwritten anyway; it is a silent loss when they did not - "show me the
		//  top-right of page 1 at 400%, now page 2" would arrive at page 2 at 70%.
		const PMReal zoomBefore = (pano != nil) ? pano->GetXScaleFactor(kTrue) : PMReal(0.0);
		const bool   zoomAsked  = (fit != ILayoutControlData::kFitNone || pct > PMReal(0.0));

		if (pageUID != kInvalidUID && EnsureViewShowsPage(view, db, pageUID))
			++switched;

		// PUT BACK WHAT THE CALLER DID NOT ASK TO CHANGE.
		if (!zoomAsked && zoomBefore > PMReal(0.0) && pano != nil
			&& pano->GetXScaleFactor(kTrue) != zoomBefore)
		{
			GlobalErrorStatePreserver keepErrorState;
			// GUARDED AS IN DescribeView - the arrow, not the result. An unreachable facade lands
			//  in the nil branch that this call already has, so nothing new has to be handled.
			Utils<ILayoutUIUtils> layoutUiUtils;
			ICommand* const zoomBack = layoutUiUtils.Exists()
									   ? layoutUiUtils->MakeZoomCmd(view, zoomBefore,
																	ILayoutControlData::kFitNone)
									   : nil;
			InterfacePtr<ICommand> restore(zoomBack);
			if (restore == nil || CmdUtils::ProcessCommand(restore) != kSuccess)
				ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		}

		// THEN THE POINT, which is the half the spread command cannot do: on facing pages it
		//  leaves the whole spread centred, so the page asked for sits in one half of the screen.
		PBPMPoint target;
		const bool haveTarget = ResolveTarget(db, pageUID, where, target);
		if (haveTarget)
			PlaceInView(pano, target);

		// AND THE MAGNIFICATION LAST, because kFitPage fits THE CURRENT PAGE - which is worked
		//  out from the centre of the view. Zooming before the scroll would fit whichever page
		//  happened to be in the middle beforehand.
		if (zoomAsked)
		{
			// THE CALLER'S PERCENTAGE IS THE ONE INDESIGN SHOWS, AND MakeZoomCmd WANTS THE
			//  OTHER ONE. Measured 2026-09-01: passing 1.50 leaves the zoom box reading 112.5%,
			//  because the box (and the scripting DOM, which agrees with it) reports the UI value
			//  while the command takes the ACTUAL scale - and on this machine they differ by the
			//  display scaling, 150 against 112.5.
			// SO A REQUEST FOR 150% USED TO PRODUCE 112.5% ON SCREEN and be reported back as
			//  "150%", which is two wrong answers agreeing with each other. Whoever asks for a
			//  magnification means the number they can see.
			// THE RATIO IS READ FROM THE VIEW rather than assumed: it is a property of the
			//  monitor, and a machine with no scaling gives 1 and this line changes nothing.
			PMReal wanted = pct;
			if (pct > PMReal(0.0) && pano != nil)
			{
				const PMReal uiNow     = pano->GetXScaleFactor(kFalse);
				const PMReal actualNow = pano->GetXScaleFactor(kTrue);
				if (uiNow > PMReal(0.0))
					wanted = pct * (actualNow / uiNow);
			}

			GlobalErrorStatePreserver keepErrorState;
			// GUARDED AS IN DescribeView - the arrow, not the result.
			Utils<ILayoutUIUtils> layoutUiUtils;
			ICommand* const made = layoutUiUtils.Exists()
								   ? layoutUiUtils->MakeZoomCmd(view, wanted, fit)
								   : nil;
			InterfacePtr<ICommand> zoomCmd(made);
			if (zoomCmd == nil || CmdUtils::ProcessCommand(zoomCmd) != kSuccess)
				ErrorUtils::PMSetGlobalErrorCode(kSuccess);		// the position still stands

			// AND THE POINT IS PLACED AGAIN AFTERWARDS. Changing the magnification moves what is
			//  under every part of the view, so a position set before it is not the position that
			//  ends up on screen - the same reason Recall sets it twice.
			// NOT WHEN THE CALLER ASKED FOR A FIT. fit-page and fit-spread choose the position
			//  themselves - that is what they are for - and re-placing afterwards would undo the
			//  fit the caller asked for.
			if (haveTarget && fit == ILayoutControlData::kFitNone)
				PlaceInView(pano, target);

			if (pct > PMReal(0.0) && fit == ILayoutControlData::kFitNone && pano != nil && zoomNotAsAsked.empty())
			{
				const double askedPct = ::ToDouble(pct) * 100.0;
				const double nowPct = ::ToDouble(pano->GetXScaleFactor(kFalse)) * 100.0;
				const double gap = (nowPct > askedPct) ? nowPct - askedPct : askedPct - nowPct;
				if (gap > 0.5 && gap > askedPct * 0.005)
				{
					std::ostringstream z;
					z << "[!] ZOOM NOT AS ASKED: " << askedPct << "% was asked and the view stands at " << nowPct
					  << "% (as InDesign shows it) - InDesign takes a zoom past its limits to the limit.\n";
					zoomNotAsAsked = z.str();
				}
			}
		}

		o << DescribeView(view, i + 1) << "\n";

		// ***** AND WHETHER IT ACTUALLY WENT THERE. *****
		//
		// ScrollViewEdgeTo AND ScrollContentLocationToFrameCenter RETURN NOTHING, so "did it
		//  work" cannot be asked of the call - only of the view afterwards. That is the whole of
		//  read the place, do not trust the act.
		// AND IT REALLY DOES REFUSE SOMETIMES. Measured 2026-09-01: x=100 came back at -679.22, because the view was
		//  1581pt wide and the scrollable area is not - there is nothing to the left to show. THE ANSWER LOOKED IDENTICAL
		//  TO A BROKEN TOOL, and was nearly written up as one.
		// THE TOLERANCE IS IN DEVICE PIXELS, NOT POINTS. Asking for 200 and getting 199.77 is the
		//  scroll's own granularity; saying so on every call would bury the times it moved by
		//  hundreds. A difference worth a sentence is one somebody could SEE.
		if (haveTarget && pano != nil)
		{
			const PMPoint got = pano->GetContentLocationAtFrameCenter();
			const PMReal zoomNow = pano->GetXScaleFactor(kTrue);
			const double dx = ::ToDouble(got.X() - target.X()) * ::ToDouble(zoomNow);
			const double dy = ::ToDouble(got.Y() - target.Y()) * ::ToDouble(zoomNow);

			// FOUR PIXELS, NOT ONE, AND THE NUMBER WAS MEASURED RATHER THAN CHOSEN. At one
			//  pixel this fired on a request that had worked: asked 297.638, got 298 - 0.36pt,
			//  which at 400% is 1.45 pixels and is the scroll's own granularity. A warning that
			//  appears when nothing is wrong is worse than none, because the one time something
			//  IS wrong it reads like all the others. The real miss that prompted this was 780pt.
			if (dx > 4.0 || dx < -4.0 || dy > 4.0 || dy < -4.0)
			{
				// IT SAYS WHAT HAPPENED AND NOT WHY. The first version of this line asserted
				//  that the view had hit the edge of the scrollable area - which was true of the
				//  case it was written for and false of the first case it actually fired on.
				//  Nothing here measures the cause, so nothing here states one: the numbers are
				//  observed, the reason is offered as the usual one (
				//  one observation is not a cause).
				o << "    [i] asked (" << ::ToDouble(target.X()) << ", "
				  << ::ToDouble(target.Y()) << ") pt, the centre"
				  << " ended up at (" << ::ToDouble(got.X()) << ", " << ::ToDouble(got.Y())
				  << ") pt. The usual reason is that the view cannot scroll past the edge of what "
					 "there is to show, so a view wider or taller than the scrollable area stays "
					 "put on that axis.\n";
			}
		}
	}

	if (switched > 0)
		o << "-- " << switched << " view(s) changed spread --";

	out = o.str();
	if (!zoomNotAsAsked.empty())
	{
		const size_t headEnd = out.find('\n');
		out.insert(headEnd == std::string::npos ? out.size() : headEnd + 1, zoomNotAsAsked);
	}
	return true;
}


bool KIDMCPUIWindowQuery::Remember(std::string& out)
{
	K2Vector<IControlView*> views;
	IDataBase* db = nil;
	if (CollectLayoutViews(views, db) == 0)
	{
		out = "remember: there is no layout window open, so there is no view to remember.";
		return false;
	}

	gMarks.clear();
	gMarks.resize(views.size());

	// GUARDED AS IN DescribeView - the arrow, not the result.
	// AND FETCHED ONCE, OUTSIDE THE LOOP: Utils<> is a service lookup, and asking for the same
	//  facade on every view would pay for it once per window for an answer that cannot change
	//  between them.
	Utils<ILayoutUIUtils> layoutUiUtils;

	int32 done = 0;
	for (int32 i = 0; i < static_cast<int32>(views.size()); ++i)
	{
		InterfacePtr<IPanorama> pano(QueryPanoramaOf(views[i]));
		if (pano == nil)
			continue;

		gMarks[i].fZoom   = pano->GetXScaleFactor(kTrue);
		gMarks[i].fZoomUi = pano->GetXScaleFactor(kFalse);
		gMarks[i].fCentre = pano->GetContentLocationAtFrameCenter();

		// THE SAME QUESTION DescribeView ASKS, so what is remembered is what was reported.
		// kInvalidUID IS A STATE Recall ALREADY HANDLES - it is what a view with no visible page
		//  records too - so a missing facade costs the page and nothing else.
		gMarks[i].fPage = layoutUiUtils.Exists() ? layoutUiUtils->GetVisiblePageUID(views[i])
												 : kInvalidUID;

		++done;
	}

	std::ostringstream o;
	o << "remember: " << done << " of " << views.size() << " view(s) noted";
	for (int32 i = 0; i < static_cast<int32>(gMarks.size()); ++i)
	{
		if (gMarks[i].fZoom <= PMReal(0.0))
			continue;
		// THE SAME TWO NUMBERS, IN THE SAME WORDS AS DescribeView. This line used to print the
		//  actual scale alone, so remember said "200%" about a view recall reported as "150%".
		o << "\n  view " << (i + 1) << ": zoom "
		  << ::ToDouble(gMarks[i].fZoomUi) * 100.0 << "% (as InDesign shows it; "
		  << ::ToDouble(gMarks[i].fZoom) * 100.0 << "% actual)"
		  << "   centre (" << ::ToDouble(gMarks[i].fCentre.X()) << ", "
		  << ::ToDouble(gMarks[i].fCentre.Y()) << ") pt";
	}
	out = o.str();
	return done > 0;
}


bool KIDMCPUIWindowQuery::Recall(std::string& out)
{
	K2Vector<IControlView*> views;
	IDataBase* db = nil;
	if (CollectLayoutViews(views, db) == 0)
	{
		out = "recall: there is no layout window open.";
		return false;
	}

	if (gMarks.empty())
	{
		out = "recall: nothing was remembered, so there is nothing to go back to. Call "
			  "layout_windows{action:\"remember\"} before you move the user's view.";
		return false;
	}

	std::ostringstream o;
	o << "recall:\n";

	// MATCHED BY POSITION, AND SAID SO WHEN THE COUNT HAS CHANGED. A window opened or closed
	//  since the mark was taken makes position mean something different, and quietly putting view
	//  3's place onto view 2 would be worse than not restoring at all.
	if (gMarks.size() != views.size())
		o << "  [!] " << gMarks.size() << " view(s) were remembered and there are " << views.size()
		  << " now, so only the ones that still line up by position are restored.\n";

	int32 done = 0;
	for (int32 i = 0; i < static_cast<int32>(views.size()); ++i)
	{
		if (i >= static_cast<int32>(gMarks.size()) || gMarks[i].fZoom <= PMReal(0.0))
			continue;

		IControlView* const view = views[i];
		InterfacePtr<IPanorama> pano(QueryPanoramaOf(view));
		if (pano == nil)
			continue;

		// THE SAME THREE STEPS goto USES, IN THE SAME ORDER - and the FIRST of them was
		//  missing until 2026-09-01. Without it the view scrolls back to the right coordinates
		//  while InDesign still believes the current spread is the one it was taken to, so
		//  anything that narrows a search by the displayed spread reads the wrong one. It does
		//  not show in this report, because the page is worked out from the view centre.
		//  IT IS A PAGE COMMAND, NOT A SPREAD ONE - kSetPageCmdBoss sets the CURRENT PAGE and
		//   kSetSpreadCmdBoss does not (what EnsureViewShowsPage wraps).
		if (gMarks[i].fPage != kInvalidUID)
		{
			IDataBase* markDb = nil;
			InterfacePtr<ILayoutControlData> layout(view, UseDefaultIID());
			IDocument* const viewDoc = (layout != nil) ? layout->GetDocument() : nil;
			if (viewDoc != nil)
				markDb = ::GetDataBase(viewDoc);
			EnsureViewShowsPage(view, markDb, gMarks[i].fPage);
		}

		pano->ScrollContentLocationToFrameCenter(gMarks[i].fCentre, kTrue);

		{
			GlobalErrorStatePreserver keepErrorState;
			// GUARDED AS IN DescribeView - the arrow, not the result.
			Utils<ILayoutUIUtils> layoutUiUtils;
			ICommand* const made = layoutUiUtils.Exists()
								   ? layoutUiUtils->MakeZoomCmd(view, gMarks[i].fZoom,
																ILayoutControlData::kFitNone)
								   : nil;
			InterfacePtr<ICommand> zoomCmd(made);
			if (zoomCmd == nil || CmdUtils::ProcessCommand(zoomCmd) != kSuccess)
				ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		}

		// THE CENTRE IS SET AGAIN AFTER THE ZOOM. Changing the magnification moves what is at the
		//  centre, so a position set before it is not the position that ends up on screen.
		pano->ScrollContentLocationToFrameCenter(gMarks[i].fCentre, kTrue);

		++done;
		o << DescribeView(view, i + 1) << "\n";
	}

	o << "-- " << done << " of " << views.size() << " view(s) put back --";
	out = o.str();
	return done > 0;
}

// ---- (2026-12-02) KIDMCPUIViewPlaces - where the layout views are looking, kept and put back around app.kesWithViewsHeld's
//  function (KIDMCPUIFrozenViews.h says why). Recall's steps, kept apart from its one slot (gMarks): a held function must not
//  overwrite what layout_windows remember kept, nor recall put back what a function's hold kept.

struct KIDMCPUIViewPlaces::Places
{
	struct Place
	{
		const IControlView*	fView;		// compared, never followed: the view may be gone when the places are put back
		const IDataBase*	fDb;		// likewise - with the view, what says "the same view of the same document"
		PMReal				fZoom;		// the actual scale, as MakeZoomCmd takes it
		PMPoint				fCentre;	// what the zoom is set around, as recall
		PMPoint				fOrigin;	// what is at the frame's top-left: the scroll itself, put back last
		UID					fPage;
		Place() : fView(nil), fDb(nil), fZoom(0.0), fPage(kInvalidUID) {}
	};
	std::vector<Place> fAll;
};

namespace
{
	/** Every layout view of every open document, and the database each belongs to (nil for one with none). */
	void AllLayoutViews(K2Vector<IControlView*>& views, std::vector<IDataBase*>& dbs)
	{
		Utils<ILayoutViewUtils> layoutViewUtils;
		if (!layoutViewUtils.Exists())
			return;
		layoutViewUtils->GetAllLayoutViews(views, nil, nil);
		for (int32 i = 0; i < static_cast<int32>(views.size()); ++i)
		{
			InterfacePtr<ILayoutControlData> layout(views[i], UseDefaultIID());
			IDocument* const doc = (layout != nil) ? layout->GetDocument() : nil;
			dbs.push_back((doc != nil) ? ::GetDataBase(doc) : nil);
		}
	}

	/** A view's zoom set, with the centre set before it and again after, as recall (a magnification moves what is at the
		centre). A failed zoom is no error left standing. */
	void ZoomAround(IControlView* view, IPanorama* pano, const PMReal& zoom, const PMPoint& centre)
	{
		pano->ScrollContentLocationToFrameCenter(centre, kTrue);
		Utils<ILayoutUIUtils> layoutUiUtils;
		ICommand* const made = layoutUiUtils.Exists() ? layoutUiUtils->MakeZoomCmd(view, zoom, ILayoutControlData::kFitNone) : nil;
		InterfacePtr<ICommand> zoomCmd(made);
		if (zoomCmd == nil || CmdUtils::ProcessCommand(zoomCmd) != kSuccess)
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		pano->ScrollContentLocationToFrameCenter(centre, kTrue);
	}
}	// anonymous namespace

KIDMCPUIViewPlaces::Places* KIDMCPUIViewPlaces::Take()
{
	Places* const kept = new (std::nothrow) Places;
	if (kept == nil)
		return nil;
	K2Vector<IControlView*> views;
	std::vector<IDataBase*> dbs;
	AllLayoutViews(views, dbs);
	Utils<ILayoutUIUtils> layoutUiUtils;
	for (int32 i = 0; i < static_cast<int32>(views.size()); ++i)
	{
		InterfacePtr<IPanorama> pano(QueryPanoramaOf(views[i]));
		if (pano == nil || dbs[i] == nil)
			continue;
		Places::Place place;
		place.fView = views[i];
		place.fDb = dbs[i];
		place.fZoom = pano->GetXScaleFactor(kTrue);
		place.fCentre = pano->GetContentLocationAtFrameCenter();
		place.fOrigin = pano->GetContentLocationAtFrameOrigin();
		place.fPage = layoutUiUtils.Exists() ? layoutUiUtils->GetVisiblePageUID(views[i]) : kInvalidUID;
		kept->fAll.push_back(place);
	}
	return kept;
}

int KIDMCPUIViewPlaces::PutBack(Places* kept)
{
	const std::unique_ptr<Places> owned(kept);
	if (kept == nil || kept->fAll.empty())
		return 0;
	// NO COMMAND UNDER A SET GLOBAL ERROR (one processed under one ends in a protective shutdown - CmdUtils.h), and a
	//  function that threw can leave one standing here: cleared while the views are moved, and the function's error
	//  standing again after (the preserver's destructor).
	GlobalErrorStatePreserver keepErrorState;
	ErrorUtils::PMSetGlobalErrorCode(kSuccess);

	K2Vector<IControlView*> views;
	std::vector<IDataBase*> dbs;
	AllLayoutViews(views, dbs);
	Utils<ILayoutUIUtils> layoutUiUtils;
	int moved = 0;
	for (int32 i = 0; i < static_cast<int32>(views.size()); ++i)
	{
		IDataBase* const db = dbs[i];
		const Places::Place* place = nil;
		for (size_t k = 0; k < kept->fAll.size() && place == nil; ++k)
			if (kept->fAll[k].fView == views[i] && kept->fAll[k].fDb == db)
				place = &kept->fAll[k];
		if (place == nil || db == nil)
			continue;		// a view opened inside the function: left where the function left it
		InterfacePtr<IPanorama> pano(QueryPanoramaOf(views[i]));
		if (pano == nil)
			continue;
		bool movedThis = false;

		// THE PAGE FIRST, as recall does: without it InDesign's current spread stays the one the function went to. Only a
		//  page that is a page of that document now: the function may have deleted it, and a view and a database at the
		//  addresses of before can be another document's after a close and an open inside.
		const UID nowPage = layoutUiUtils.Exists() ? layoutUiUtils->GetVisiblePageUID(views[i]) : kInvalidUID;
		if (place->fPage != kInvalidUID && place->fPage != nowPage && db->IsValidUID(place->fPage)
			&& db->GetClass(place->fPage) == kPageBoss)
			movedThis = EnsureViewShowsPage(views[i], db, place->fPage);

		const bool zoomOff = (pano->GetXScaleFactor(kTrue) != place->fZoom);
		if (zoomOff)
		{
			ZoomAround(views[i], pano, place->fZoom, place->fCentre);
			movedThis = true;
		}
		// THE SCROLL LAST, BY THE FRAME'S TOP-LEFT, AND BY THE CENTRE WHEN THAT DID NOT LAND (measured 2026-12-02, each way
		//  one pixel off where the other was not): at 200% the centre put back landed a pixel short and the top-left did not;
		//  at 75% a top-left reached by a zoom (-628, -303) was not reached by scrolling to it - the scroll stopped at the
		//  page's own (-627, -302) - and the centre reached it.
		if (pano->GetContentLocationAtFrameOrigin() != place->fOrigin)
		{
			pano->ScrollContentLocationToFrameOrigin(place->fOrigin, kTrue);
			movedThis = true;
		}
		if (pano->GetContentLocationAtFrameOrigin() != place->fOrigin)
			pano->ScrollContentLocationToFrameCenter(place->fCentre, kTrue);
		// A POINT OFF IS LEFT WHEN THE FUNCTION THREW after it turned the page and zoomed, from a place only a zoom had
		//  reached (measured 2026-12-02: a new document at 75% - top-left (-628, -302) - came back at (-627, -302); the same
		//  function without the throw came back exactly). The rollback of the throw moves the view first (to the old page's
		//  place, at the function's zoom), and a scroll moves by whole pixels from where the view stands - so the steps
		//  above land elsewhere from there. Neither a second zoom at the same scale nor a zoom told the centre (MakeZoomCmd's
		//  pt) reached it.
		if (movedThis)
			++moved;
	}
	return moved;
}


/* PanelBox / SetPanelBox / ClosePanel (2026-12-08, panel.kesScreenBounds and panel.kesClosed written)
   See IKIDMCPWindowQuery. The box is the panel's own view, placed on the screen as KIDMCPUIUiReader's ScreenRectOf places a
   widget (the size from its frame, the place from ViewToGlobal of a rectangle at its own origin).
*/
bool KIDMCPUIWindowQuery::PanelBox(uint32 widgetIDRaw, int32& left, int32& top, int32& right, int32& bottom, std::string& why)
{
	left = top = right = bottom = 0;
	why.clear();
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	const WidgetID widgetID(widgetIDRaw);
	InterfacePtr<IControlView> view(panelMgr != nil ? QueryPanelView(panelMgr, widgetID) : nil);
	if (view == nil)
	{
		why = "it names no panel InDesign has";
		return false;
	}
	if (!panelMgr->GetPaletteRefContainingPanel(view).IsValid() || !panelMgr->IsPanelWithWidgetIDShown(widgetID))
	{
		why = "the panel is not on screen (closed, hidden, a tab behind another, or its column folded into icons) - it has no box "
			  "until it is shown (panel.visible = true)";
		return false;
	}
	const PMRect frame = view->GetFrame();
	const PMRect global = view->ViewToGlobal(PMRect(0, 0, frame.Width(), frame.Height()));
	left = ::ToInt32(::Round(global.Left()));
	top = ::ToInt32(::Round(global.Top()));
	right = ::ToInt32(::Round(global.Right()));
	bottom = ::ToInt32(::Round(global.Bottom()));
	return true;
}

bool KIDMCPUIWindowQuery::SetPanelBox(uint32 widgetIDRaw, int32 left, int32 top, int32 right, int32 bottom, std::string& why)
{
	int32 l0 = 0, t0 = 0, r0 = 0, b0 = 0;
	if (!PanelBox(widgetIDRaw, l0, t0, r0, b0, why))
		return false;
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	const WidgetID widgetID(widgetIDRaw);
	const bool moves = (left != l0 || top != t0);
	if (moves && !FloatingDockOf(ContainerOf(panelMgr, widgetID)).IsValid())
	{
		std::ostringstream o;
		o << "the panel is docked, and only a floating panel has a place of its own: give the box its present top-left (top " << t0
		  << ", left " << l0 << ") to size it where it is - nothing was changed";
		why = o.str();
		return false;
	}
	std::string said;		// the panel tool's report of each step: nobody's here - the box read after is the answer
	if (right - left != r0 - l0 || bottom - top != b0 - t0)
		SizePanel(widgetIDRaw, right - left, bottom - top, said);
	if (moves)
	{
		// The window by as much as the panel stands from where it was asked - both asked afresh: a floating panel that grew
		//  past the foot of the screen was moved up by SizePanel, and the layout may have rebuilt the palette tree.
		int32 l1 = 0, t1 = 0, r1 = 0, b1 = 0;
		const PaletteRef dock = FloatingDockOf(ContainerOf(panelMgr, widgetID));
		if (!dock.IsValid() || !PanelBox(widgetIDRaw, l1, t1, r1, b1, said))
		{
			why = "the panel was sized, and could not be found again to be moved";
			return false;
		}
		if (left != l1 || top != t1)
		{
			const SysRect window = PaletteRefUtils::GetPaletteBounds(dock);
			MovePanel(widgetIDRaw, SysRectLeft(window) + (left - l1), SysRectTop(window) + (top - t1), said);
		}
	}
	return true;
}

bool KIDMCPUIWindowQuery::ClosePanel(uint32 widgetIDRaw, bool closed, std::string& why)
{
	why.clear();
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IPanelMgr> panelMgr(app != nil ? app->QueryPanelManager() : nil);
	const WidgetID widgetID(widgetIDRaw);
	InterfacePtr<IControlView> view(panelMgr != nil ? QueryPanelView(panelMgr, widgetID) : nil);
	if (view == nil)
	{
		why = "it names no panel InDesign has";
		return false;
	}
	const PaletteRef container = panelMgr->GetPaletteRefContainingPanel(view);
	view.reset();		// not held across the change (QueryPanelView says why)
	// A PANEL WITH NO PALETTE (2026-12-09 re-check - a guard: every one of the 71 panels had one when measured, the never-shown
	//  ones too): there is nothing to mark, and PaletteRefUtils is not given an invalid ref - opening it is showing it; closing
	//  it is refused, said so.
	if (!container.IsValid())
	{
		if (closed)
		{
			why = "the panel has no place on screen to close - it is not on screen already";
			return false;
		}
		panelMgr->ShowPanelByWidgetID(widgetID, kFalse);
		PaletteRefUtils::ForcePaletteSystemToPerformLayout();
		const PaletteRef shown = ContainerOf(panelMgr, widgetID);
		if (!shown.IsValid() || PaletteRefUtils::GetIsClosed(shown) != kFalse)
		{
			why = "InDesign did not open the panel";
			return false;
		}
		return true;
	}
	const bool was = PaletteRefUtils::GetIsClosed(container) != kFalse;
	// OPENING ASKS FOR THE PANEL ON SCREEN (2026-12-09): one that is not closed and not shown - an HTML extension panel before
	//  its first showing, a tab behind another - is shown, not left as it was with a success.
	if (was == closed && (closed || panelMgr->IsPanelWithWidgetIDShown(widgetID)))
		return true;
	if (closed)
	{
		if (!PaletteRefUtils::CanClose(container))
		{
			why = "InDesign does not let this panel be closed (PaletteRefUtils::CanClose)";
			return false;
		}
		PaletteRefUtils::ChangeIsClosed(container, kTrue);
	}
	else
	{
		if (was)
			PaletteRefUtils::ChangeIsClosed(container, kFalse);
		panelMgr->ShowPanelByWidgetID(widgetID, kFalse);		// without the keyboard: a person may be typing elsewhere
	}
	PaletteRefUtils::ForcePaletteSystemToPerformLayout();

	// Asked afresh: the layout may have rebuilt the palette tree under the old ref.
	const PaletteRef after = ContainerOf(panelMgr, widgetID);
	const bool now = after.IsValid() && PaletteRefUtils::GetIsClosed(after) != kFalse;
	if (now != closed)
	{
		why = std::string("InDesign did not ") + (closed ? "close" : "open") + " the panel";
		return false;
	}
	return true;
}

/* OpenCommandLog
   See IKIDMCPWindowQuery::OpenCommandLog: the dialog is KIDMCPUILogDialog's to open, as the MCP edition's menu item opens it.
*/
bool KIDMCPUIWindowQuery::OpenCommandLog(std::string& why)
{
	return KIDMCPUILogDialog::Open(why);
}

// End, KIDMCPUIWindows.cpp.
