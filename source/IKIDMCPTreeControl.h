//========================================================================================
//
//  IKIDMCPTreeControl.h
//
//  Opening and closing the trees inside a panel, for the model half which CANNOT do it itself.
//
//  THE REASON IS THE LINKER, and it is the same one IKIDMCPWindowQuery.h records. Measured
//  2026-09-04, by writing it in the model half first and watching the link fail:
//
//      KIDMCPUiRead.obj : error LNK2019: unresolved external symbol
//        "__declspec(dllimport) public: __cdecl NodeID::NodeID(class NodeID_rv &&)"
//        referenced in function "ExpandTreesUnder"
//
//  ITreeViewMgr::ExpandNode takes a NodeID, and NodeID's constructor and destructor live in the
//  widget library - which is in UI_PLUGIN_LINKLIST and deliberately NOT in MODEL_PLUGIN_LINKLIST.
//  => THE WORK HAPPENS HERE.
//
//  AND THE COMPILER SAID NOTHING. `/t:ClCompile` came back with 0 errors, because compiling only
//   needs the header; the symbol is missing at LINK time. What it cost: the failed link had
//   already removed the old KohakuInDesignMCP.pln, so InDesign started with the UI half alone and
//   put up "KOHAKUINDESIGNMCPUI.PLN cannot be loaded because KohakuInDesignMCP is required".
//   => "Compiles" is not "builds".
//
//  WHY READING NEEDED NO SUCH THING. KIDMCPUiRead walks widgets through IControlView and
//  IPanelControlData, which are pure virtual interfaces - a Query and nothing else. Only the
//  NodeID VALUE type drags a library in. That is the line between the two halves in practice:
//  interfaces cross it, concrete classes do not.
//  (2026-10-24) THAT WAS THE LINKER'S LINE, AND IT WAS NOT THE GUIDE'S. The reading itself moved to the UI half too
//   (IKIDMCPUiReader - ui/KIDMCPUIUiReader.cpp): code that calls UI components is not model content (vol1-06), however
//   well it links. This interface is now asked from inside the UI half, by that reading.
//
//========================================================================================

#ifndef __IKIDMCPTreeControl_h__
#define __IKIDMCPTreeControl_h__

#include "IPMUnknown.h"
#include "KIDMCPID.h"

#include <string>
#include <utility>		// std::pair - a row and its chapter's name
#include <vector>

class IControlView;

/** Opening and closing tree views, from the UI half.
	@ingroup KIDMCP
*/
class IKIDMCPTreeControl : public IPMUnknown
{
public:
	enum { kDefaultIID = IID_IKIDMCPTREECONTROL };

	/** Opens or closes every tree in a widget subtree - every NODE of it, at every depth.

		NOT ONE CALL PER TREE ANY MORE, AND THE HEADER IS WHY IT WAS WRONG TO TRUST (2026-09-25).
		 This used to call ExpandNode(root, expandAllDescendants=kTrue) once, on the strength of
		 ITreeViewMgr.h:134 ("kTrue if all descendants are to be expanded also"). Measured on another plug-in's
		 book results: the chapters stayed CLOSED, and the hits under them had to be opened by
		 clicking a disclosure triangle at a coordinate. The root of a tree is open already - it is
		 the hidden node the top rows hang from - and the call did nothing to anything below it.
		 => The adapter is walked instead and each node that has children is opened one by one,
		 parent before child (a child's row is only built once its parent is open,
		 the "realised only by ExpandNode" trap). Closing goes the other
		 way, children first, and leaves the root itself open, so the top rows stay readable.

		THE WHOLE WIDGET SUBTREE IS WALKED because a panel may hold more than one tree, and a dialog
		 certainly can. Doing only the first would be a rule nobody could predict from outside.

		@param root IN the panel or dialog whose trees are wanted. A widget that answers only one
		       of ITreeViewMgr / ITreeViewHierarchyAdapter is left alone rather than guessed at:
		       the manager does the opening, the adapter is the only thing that can name the root.
		@param open IN true expands, false collapses.
		@param nodesMoved OUT when given, how many nodes changed state (a node already in the wanted
		       state is not counted) - the number the answer reports.
		@param stoppedAtCeiling OUT when given, true when the walk stopped at its ceiling of nodes
		       visited, so the answer can say the tree was NOT completely opened.
		@return how many trees were found. ZERO IS AN ANSWER, not a failure - a panel with no tree
			in it is a perfectly good thing to ask about, and the caller says so.
	*/
	virtual int32 ExpandTrees(IControlView* root, bool open, int32* nodesMoved = nil,
							  bool* stoppedAtCeiling = nil) = 0;

	/** (2026-10-03) Switches a TABBED dialog - Find/Change, the preferences - to one of its tabs, through the
		dialog's own ISelectableDialogSwitcher (SwitchDialogPanel, validation on: a panel that refuses to be left
		keeps the dialog where it is). Here and not in the model half for the rule this interface exists for:
		moving the UI is the UI half's job; the model half only reads.
		APPENDED AT THE END ON PURPOSE - a method inserted above would shift ExpandTrees' slot for any build of
		 the other half that is not rebuilt with it.
		@param dialogPanel IN the dialog's root widget (IDialog::GetDialogPanel()) - where SDK code queries the
		       switcher (ISelectableDialogSwitcher.h's own example).
		@param index IN the tab, from 0, as the switcher numbers its panels.
		@return the tab the dialog is on afterwards, or -1 when the widget is no tabbed dialog or index is out of
		        range. Equal to index = switched (or was there already).
	*/
	virtual int32 SwitchDialogTab(IControlView* dialogPanel, int32 index) = 0;

	/** (2026-10-07) The chapter each row of a BOOK PANEL's list stands for - inspect_ui's label for those rows.
		WHY. The Book panel draws a chapter's name itself: its name cell (kBookPanelNameBoss) holds it in an interface
		 the SDK declares by IID alone (IID_ITRUNCATEDSTATICNAME, widgetid.h:686 - no header), and its ITextControlData
		 is empty. So the listing printed every row with no name, and a test could only pick a row by its place (another plug-in's
		 bookclick:N, 2026-10-07). The name comes from the BOOK instead: a row's place among its tree's top rows (the
		 tree's own adapter - GetChildIndex of the row's NodeID, ITreeNodeIDData) is its chapter's place in the book
		 (IBookContentMgr::GetNthContent), and IBookContent::GetShortName is the name. Public interfaces only (KIDMCP
		 goes to the Exchange). Here and not in the model half for ExpandTrees' reason - the NodeID.
		WHICH PANEL. One whose class is the class of the panel IBookUIUtils::QueryActiveBookPanel hands over - how another plug-in
		 tells a book panel (another plug-in's code: not a ClassID read off a dump, not the panel's name matched against
		 the books' titles, which made "Book" turn the Bookmarks panel into a book panel); and its book is the one
		 GetBookFileFromBookPanel names for THAT panel. No book open, none active, or the counts disagree: nothing named.
		APPENDED AT THE END: the model half calls it, so both are rebuilt.
		@param root IN the panel inspect_ui is walking.
		@param outRows OUT each row widget named, and its chapter's short name in UTF-8, in walk order.
		@return how many rows were named - 0 for a panel that is no book panel. */
	virtual int32 BookPanelRowNames(IControlView* root, std::vector<std::pair<IControlView*, std::string> >& outRows) = 0;

	/** (2026-10-10) THE ROWS ONE TREE HAS, AND WHICH OF THEM ARE BUILT - inspect_ui tree's line per tree, and its
		scroll_to. WHY. A tree view builds widgets for the rows on screen only, so the listing of a panel's widgets had
		those rows and no others: a row scrolled out of sight was not there to read, and nothing said there were more (another plug-in's
		live test of 10-09: its result list's later rows were read by making the panel taller). Counted here from the tree's
		own adapter - from the root down through the OPEN nodes, ShouldAddNthChild honoured, the root itself not counted
		(another plug-in hides it; a tree that shows its root has one row more on screen) - and each row asked whether it has a widget
		now (ITreeViewMgr::QueryWidgetFromNode). Here and not in the model half for ExpandTrees' reason - the NodeID.
		APPENDED AT THE END: the model half calls it, so both are rebuilt.
		@param tree IN a widget carrying ITreeViewMgr and ITreeViewHierarchyAdapter.
		@param scrollTo IN a row to bring into view first (ITreeViewMgr::ScrollToNode, eScrollIntoView), counted from 1
		       as outRows counts them; 0 = none.
		@param outRows OUT the rows under the root through the open nodes (stops at 20000 - outCeiling).
		@param outBuilt OUT how many of them have a widget now.
		@param outFirstBuilt OUT, outLastBuilt OUT the first and last of those, counted from 1 (0 when none is built).
		@param outScrolled OUT true when scrollTo named a row and the tree was asked to show it.
		@param outCeiling OUT true when the count stopped at its ceiling.
		@return false when the widget is no tree (one of the two interfaces missing): nothing counted. */
	virtual bool TreeRows(IControlView* tree, int32 scrollTo, int32& outRows, int32& outBuilt, int32& outFirstBuilt,
						  int32& outLastBuilt, bool& outScrolled, bool& outCeiling) = 0;

	/** (2026-10-13) THE TREE'S WHOLE SELECTION - inspect_ui tree's "selected=" on each tree's line. WHY. The listing reads
		the rows that are built, and a selected row shows as "hilited" there only: one under a closed row, or scrolled out
		of view, was selected and invisible to the reader. Another plug-in's test of 10-13 evening had to open a story row again to see
		that two rows hidden under it were still selected, and to scroll back to see that PageDown had moved no selection -
		the measurement moved what it measured. The tree's own controller is asked (ITreeViewController::GetSelectedItems)
		and each selected node is placed: a row through the open nodes, counted from 1 as TreeRows counts, and whether it
		is built now - or, under a closed node, the row of the closed node it is hidden under (the one nearest the root, the
		row a person sees). Nothing is opened, closed or scrolled. Here and not in the model half for ExpandTrees' reason -
		the NodeID.
		APPENDED AT THE END: the model half calls it, so both are rebuilt.
		@param tree IN a widget carrying ITreeViewMgr, ITreeViewHierarchyAdapter and ITreeViewController.
		@param outSelected OUT how many nodes the controller holds selected.
		@param outRows OUT the row of each selected node that has one, ascending.
		@param outBuilt OUT how many of outRows have a widget now (on screen).
		@param outUnderClosed OUT for each selected node hidden under a closed node, the closed node's row, ascending (0 when
		       that node has no row either - the walk stopped at its ceiling first).
		@return false when the widget is no tree or has no controller: nothing read. */
	virtual bool TreeSelection(IControlView* tree, int32& outSelected, std::vector<int32>& outRows, int32& outBuilt,
							   std::vector<int32>& outUnderClosed) = 0;

	/** (2026-10-19) SELECTS ROWS OF ONE TREE BY NUMBER - inspect_ui tree's select. WHY. A test that selects several rows
		with Ctrl+click (nine of another plug-in's block 9 cases, 10-19) could not be run with posted clicks: a posted press carries no
		Ctrl, InDesign reading the modifier keys off the keyboard's own state, so
		those cases waited for the person to leave the machine. The tree's own controller selects instead - DeselectAll,
		then Select of each row's node, the way the SDK's basicselectabledialog does it (BscSlDlgTreeViewDlgSwitcher.cpp) -
		each Select announced, as each Ctrl+click is; a deselect-all alone (rows empty) announced too.
		THE CLICK'S WAY IS NOT TAKEN: the row's event handler, and anything a panel does on the press rather than on the
		 selection's notification, is not reached.
		Rows are counted from 1 through the open nodes, as TreeRows counts them. Here and not in the model half for
		ExpandTrees' reason - the NodeID.
		APPENDED AT THE END: the model half calls it, so both are rebuilt.
		@param tree IN a widget carrying ITreeViewMgr, ITreeViewHierarchyAdapter and ITreeViewController.
		@param rows IN the rows to select, in the order to select them; empty = deselect all.
		@param outCodes OUT beside each of rows: what the controller answered (ITreeViewController::SelectCode - eSuccess =
		       selected; a tree's controller may refuse a row of its own with eNoSelectionAllowed - another plug-in's refuses the rows
		       of a kept, grey tier), or -1 when that row is not there - and when any is not there NOTHING is changed (the others read
		       -2, not tried) - or -3, every one, when the tree allows no selection at all (AllowsSelection): nothing done.
		       When none is taken, the selection there was is put back, unannounced - nothing changed.
		@param outRows OUT the rows the tree has through its open nodes (stops at 20000).
		@return false when the widget is no tree or has no controller: nothing done. */
	virtual bool SelectTreeRows(IControlView* tree, const std::vector<int32>& rows, std::vector<int32>& outCodes,
								int32& outRows) = 0;

	/** (2026-11-18) EACH BUILT ROW'S WIDGET WITH ITS ROW - inspect_ui tree's order=drawn. WHY. The listing walks the
		widgets in the order the tree holds them, and a tree builds widgets for the rows on screen only and uses them again:
		rows built while the panel was small come first and rows built after it grew come after them, whatever their place
		(a row read after five hits that it stands above on screen). The rows are counted as TreeRows
		counts them - from the root down through the open nodes, from 1 - and each one's widget, when it has one now, is
		ITreeViewMgr::QueryWidgetFromNode's. Nothing is opened, closed or scrolled. Here for ExpandTrees' reason - the NodeID.
		APPENDED AT THE END: the model half calls this interface, so both are rebuilt.
		@param tree IN a widget carrying ITreeViewMgr and ITreeViewHierarchyAdapter.
		@param outRows OUT (widget, row) for every row that has a widget now, in row order - the widgets are the tree's own
		       and are not held (read them in the same call).
		@return false when the widget is no tree: nothing read. */
	virtual bool BuiltRows(IControlView* tree, std::vector<std::pair<IControlView*, int32> >& outRows) = 0;
};

#endif // __IKIDMCPTreeControl_h__

// End, IKIDMCPTreeControl.h.
