//========================================================================================
//
//  KIDMCPUIBookPanel.cpp - the Book panel read (KIDMCPUIBookPanel.h says why it is walked as it is).
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IApplication.h"		// QueryPanelManager - the walk starts here
#include "IBook.h"
#include "IBookContentMgr.h"	// GetContentIndex - a chapter's row (Select)
#include "IBookManager.h"		// GetBookCount - no book open, no book panel to learn the class from; FindOpenBookByName
#include "IListBoxController.h"	// the chapter list's own controller (Select)
#include "IBookUIUtils.h"		// QueryActiveBookPanel / GetBookFileFromBookPanel / QueryBookPanelData / GetSelectedBookContents
#include "IControlView.h"		// a panel IS a control view - what GetNthPanelInfo's UID resolves to
#include "IPanelControlData.h"
#include "IPanelMgr.h"			// GetPanelCount / GetNthPanelInfo / GetPaletteRefContainingPanel
#include "ISession.h"

// General includes:
#include "FileUtils.h"			// IsEqual - a panel's book and the one asked for, compared as files
#include "K2SmartPtr.h"			// K2::scoped_ptr - GetSelectedBookContents' list is the caller's to delete
#include "PaletteRefUtils.h"	// IsPaletteVisible - the front tab is decided on the container
#include "PersistUtils.h"		// ::GetClass / ::GetDataBase
#include "UIDList.h"
#include "Utils.h"

#include <algorithm>
#include <functional>

// Project includes:
#include "KIDMCPUIBookPanel.h"

namespace
{

/* The book panel's class as this build numbers it, learned from a live one (QueryActiveBookPanel hands over the active book's
   own panel) and kept: kBookPanelBoss is in no public header, a number from a dump is one build's, and a panel's name can
   start with a book's title (another plug-in's account). kInvalidClass until one could be asked. */
ClassID gBookPanelClass = kInvalidClass;

bool IsBookPanel(IControlView* panelView)
{
	if (panelView == nil)
		return false;
	if (gBookPanelClass == kInvalidClass)
	{
		InterfacePtr<IBookManager> books(GetExecutionContextSession(), UseDefaultIID());
		Utils<IBookUIUtils> bookUI;
		if (books == nil || books->GetBookCount() == 0 || !bookUI.Exists())
			return false;
		InterfacePtr<IPanelControlData> active(bookUI->QueryActiveBookPanel());
		if (active == nil)
			return false;		// no active book now: asked again next time
		gBookPanelClass = ::GetClass(active);
	}
	return ::GetClass(panelView) == gBookPanelClass;
}

IPanelMgr* QueryPanelManager()
{
	ISession* const session = GetExecutionContextSession();
	InterfacePtr<IApplication> app(session != nil ? session->QueryApplication() : nil);
	return (app != nil) ? app->QueryPanelManager() : nil;
}

void ForEachBookPanel(IPanelMgr* panelMgr, const std::function<bool(IControlView*)>& visit)
{
	IDataBase* const db = (panelMgr != nil) ? ::GetDataBase(panelMgr) : nil;
	if (db == nil)
		return;
	const uint32 count = panelMgr->GetPanelCount();
	for (uint32 i = 0; i < count; ++i)
	{
		UID uid;
		if (!panelMgr->GetNthPanelInfo(i, uid))
			continue;
		InterfacePtr<IControlView> panel(db, uid, UseDefaultIID());
		if (IsBookPanel(panel) && visit(panel))
			return;
	}
}

/* The book THIS panel shows. With the panel itself handed in, IBookUIUtils resolves that panel's book; a nil widget falls
   through to the active book - the value these reads exist to avoid. An empty path is "could not be asked", not "no book". */
bool BookOfPanel(IControlView* panel, IDFile& outFile)
{
	IDFile file;
	Utils<IBookUIUtils>()->GetBookFileFromBookPanel(file, panel);
	if (FileUtils::SysFileToPMString(file).IsEmpty())
		return false;
	outFile = file;
	return true;
}

/* Why no panel was found for a book, in words: none shows it - or the book panels cannot be told yet. Their class is learned from
   the active book's own panel (QueryActiveBookPanel), which answers nil while that panel is a tab behind another (measured
   2026-11-10: book A's tab brought in front of the active book B's). */
std::string NoPanelWhy()
{
	return (gBookPanelClass == kInvalidClass)
		? "the Book panels cannot be told apart yet - InDesign names their kind through the active book's panel (app.activeBook), which is behind another tab now; that book's tab in front once, and they can"
		: "no Book panel shows this book";
}

/* The panel that shows this book, not AddRef'd (the panel manager holds it, as GetPanelFromWidgetID's answer); nil for none. */
IControlView* PanelOfBook(IPanelMgr* panelMgr, const IDFile& bookFile)
{
	IControlView* found = nil;
	ForEachBookPanel(panelMgr, [&](IControlView* panel) -> bool
	{
		IDFile shown;
		if (!BookOfPanel(panel, shown) || FileUtils::IsEqual(shown, bookFile) == kFalse)
			return false;
		found = panel;
		return true;
	});
	return found;
}

/* The chapter list under a book panel: the first widget there with an IListBoxController - kBookContentListBoxBoss, a tree-based
   list with the book's own controller (kBookListBoxControllerImpl - the boss dump). The SDK
   names neither its boss nor its widget ID. AddRef'd; nil for none. */
IListBoxController* QueryChapterList(IControlView* view, int32 depth)
{
	if (view == nil)
		return nil;
	InterfacePtr<IListBoxController> here(view, IID_ILISTBOXCONTROLLER);
	if (here != nil)
		return here.forget();
	InterfacePtr<IPanelControlData> children(view, UseDefaultIID());
	for (int32 i = 0; children != nil && depth < 12 && i < children->Length(); ++i)
	{
		IListBoxController* const found = QueryChapterList(children->GetWidget(i), depth + 1);
		if (found != nil)
			return found;
	}
	return nil;
}

/* Whether the column the panel stands in is folded into icons - asked of the palette tree as PanelPlacement asks it, each step
   checked before the next. */
bool InIconColumn(IPanelMgr* panelMgr, IControlView* panel)
{
	const PaletteRef container = panelMgr->GetPaletteRefContainingPanel(panel);
	const PaletteRef group = container.IsValid() ? PaletteRefUtils::GetParentOfPalette(container) : PaletteRef();
	const PaletteRef column = group.IsValid() ? PaletteRefUtils::GetParentOfPalette(group) : PaletteRef();
	return column.IsValid() && PaletteRefUtils::IsTabPane(column)
		&& PaletteRefUtils::GetTabPaneMode(column) == PaletteRefUtils::kIcon_TabPaneMode;
}

}	// anonymous namespace


bool KIDMCPUIBookPanel::FrontBookFile(IDFile& outFile)
{
	if (!Utils<IBookUIUtils>().Exists())
		return false;
	InterfacePtr<IPanelMgr> panelMgr(QueryPanelManager());
	bool found = false;
	ForEachBookPanel(panelMgr, [&](IControlView* panel) -> bool
	{
		// The front tab is the one whose CONTAINER is visible: a book panel behind another tab still reports itself visible.
		const PaletteRef container = panelMgr->GetPaletteRefContainingPanel(panel);
		if (!container.IsValid() || !PaletteRefUtils::IsPaletteVisible(container))
			return false;
		found = BookOfPanel(panel, outFile);
		return found;
	});
	return found;
}

bool KIDMCPUIBookPanel::BookSelection(const IDFile& bookFile, std::vector<UID>& outContents, int32& outTotal)
{
	outContents.clear();
	outTotal = 0;
	Utils<IBookUIUtils> bookUI;
	if (!bookUI.Exists())
		return false;
	InterfacePtr<IPanelMgr> panelMgr(QueryPanelManager());
	bool read = false;
	ForEachBookPanel(panelMgr, [&](IControlView* panel) -> bool
	{
		IDFile shown;
		if (!BookOfPanel(panel, shown) || FileUtils::IsEqual(shown, bookFile) == kFalse)
			return false;		// another book's panel
		InterfacePtr<IPanelControlData> data(bookUI->QueryBookPanelData(panel));
		if (data == nil)
			return true;		// this book's panel, not readable
		K2Vector<int32> rows;
		UIDList* made = nil;
		(void)bookUI->GetSelectedBookContents(rows, made, data);
		const K2::scoped_ptr<UIDList> selected(made);		// made by the callee, deleted by the caller (AcquireCurrentBook)
		outTotal = bookUI->GetListItems(data);
		if (selected != nil)
			for (int32 i = 0; i < selected->Length(); ++i)
				outContents.push_back(selected->At(i));
		read = true;
		return true;
	});
	return read;
}

bool KIDMCPUIBookPanel::BringToFront(const IDFile& bookFile, std::string& why)
{
	InterfacePtr<IPanelMgr> panelMgr(Utils<IBookUIUtils>().Exists() ? QueryPanelManager() : nil);
	IControlView* const panel = (panelMgr != nil) ? PanelOfBook(panelMgr, bookFile) : nil;
	if (panel == nil)
	{
		why = NoPanelWhy();
		return false;
	}
	if (InIconColumn(panelMgr, panel))
	{
		why = "its Book panel stands in a column folded into icons, where no tab is in front - unfold the column first (panel.kesIconic = false)";
		return false;
	}
	// Its Window-menu item's way (the tab behind another one in its group comes forward).
	panelMgr->ShowPanelByWidgetID(panel->GetWidgetID(), kFalse);
	PaletteRefUtils::ForcePaletteSystemToPerformLayout();
	IDFile front;
	if (!FrontBookFile(front) || FileUtils::IsEqual(front, bookFile) == kFalse)
	{
		why = "InDesign did not bring its tab to the front";
		return false;
	}
	return true;
}

bool KIDMCPUIBookPanel::Select(const IDFile& bookFile, const std::vector<UID>& contents, std::string& why)
{
	Utils<IBookUIUtils> bookUI;
	InterfacePtr<IBookManager> books(GetExecutionContextSession(), UseDefaultIID());
	InterfacePtr<IPanelMgr> panelMgr(bookUI.Exists() ? QueryPanelManager() : nil);
	IControlView* const panel = (panelMgr != nil) ? PanelOfBook(panelMgr, bookFile) : nil;
	IBook* const book = (books != nil) ? books->FindOpenBookByName(bookFile) : nil;
	InterfacePtr<IBookContentMgr> chapters(book, UseDefaultIID());
	if (panel == nil || chapters == nil)
	{
		why = NoPanelWhy();
		return false;
	}
	// IN FRONT ONLY: the chapter list of a tab behind another one is not built (GetListItems -1, and SetSelected took nothing -
	//  measured 2026-11-10), as a person cannot click its rows.
	const PaletteRef container = panelMgr->GetPaletteRefContainingPanel(panel);
	InterfacePtr<IPanelControlData> data(bookUI->QueryBookPanelData(panel));
	if (!container.IsValid() || !PaletteRefUtils::IsPaletteVisible(container) || InIconColumn(panelMgr, panel) || data == nil
		|| bookUI->GetListItems(data) < 0)
	{
		why = "its Book panel is not the tab in front, where its chapters can be clicked - bring it to the front first (app.kesFrontBook = this book)";
		return false;
	}
	InterfacePtr<IListBoxController> list(QueryChapterList(panel, 0));
	if (list == nil)
	{
		why = "its Book panel's chapter list could not be had";
		return false;
	}
	// Each chapter's row is its place in the book - the panel lists the book's chapters in the book's order (a chapter dragged in
	// the panel moves in the book). Read back below, so a panel that differs is said, not trusted.
	K2Vector<int32> rows;
	for (size_t i = 0; i < contents.size(); ++i)
	{
		const int32 row = chapters->GetContentIndex(contents[i]);
		if (row < 0)
		{
			why = "one of them is no chapter of this book";
			return false;
		}
		rows.push_back(row);
	}
	// THE OLD SELECTION TAKEN OFF FIRST: SetSelected ADDS the rows to what is selected (measured 2026-11-10 on the built
	//  plug-in: [ch1, ch3] then [ch2] left all three selected - the read-back below caught it). Taken off untold, so the panel's
	//  observers hear the one change, the new rows.
	if (rows.empty())
		list->DeselectAll(kTrue, kTrue);
	else
	{
		list->DeselectAll(kTrue, kFalse);
		list->SetSelected(rows, kTrue, kTrue);
	}
	std::vector<UID> now;
	int32 total = 0;
	if (!BookSelection(bookFile, now, total))
	{
		why = "its Book panel's selection could not be read back";
		return false;
	}
	std::vector<UID> asked(contents);
	std::sort(asked.begin(), asked.end());
	std::sort(now.begin(), now.end());
	if (asked != now)
	{
		why = "its Book panel holds " + std::to_string(now.size()) + " chapter(s) selected after, not the " + std::to_string(asked.size()) + " given";
		return false;
	}
	return true;
}

IControlView* KIDMCPUIBookPanel::PanelOfBookNamed(const std::string& fileName)
{
	if (fileName.empty() || !Utils<IBookUIUtils>().Exists())
		return nil;
	InterfacePtr<IPanelMgr> panelMgr(QueryPanelManager());
	IControlView* found = nil;
	ForEachBookPanel(panelMgr, [&](IControlView* panel) -> bool
	{
		IDFile shown;
		PMString name;
		if (!BookOfPanel(panel, shown))
			return false;
		FileUtils::GetFileName(shown, name);
		if (name.GetUTF8String() != fileName)
			return false;
		found = panel;		// the panel manager holds it; not AddRef'd, as GetPanelFromPanelName's answer is not
		return true;
	});
	return found;
}

// End, KIDMCPUIBookPanel.cpp.
