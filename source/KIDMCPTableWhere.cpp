//========================================================================================
//
//  KIDMCPTableWhere.cpp - where a table's cell or row stands (KIDMCPTableWhere.h says why it is here).
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IFrameList.h"				// the story's frame list, composed before a position in it is read
#include "IFrameListComposer.h"		// RecomposeThruLastFrame - where the rows go is decided here
#include "IHierarchy.h"				// column -> multi-column item -> the spline a script calls TextFrame
#include "IPageItemTypeUtils.h"		// IsTextFrame - which ancestor is the TextFrame
#include "IParcelList.h"			// GetParcelFrameUID - the column a parcel is in
#include "IScript.h"
#include "IScriptCellRef.h"			// the table and the cells a Cell or a Row script object stands for
#include "ITableModel.h"			// FindCellAnchor / GetGridID
#include "ITableTextContainer.h"	// QueryTextModel - the story the cells' text lives in
#include "ITextModel.h"
#include "ITextParcelList.h"		// GetParcelContaining
#include "ITextParcelListComposer.h"// RecomposeThruTextIndex - the cell's own parcels
#include "ITextStoryThread.h"		// GetTextStart - where the cell's text begins
#include "ITextStoryThreadDict.h"	// the table model's: a cell's thread by its GridID

#include "IGeometry.h"				// RulerBox - the column the cell's parcel is mapped to
#include "ISpread.h"				// RulerBox - the spread whose rulers measure it
#include "ITableLayout.h"			// RulerBox - the cell's parcel box and its matrix to the column
#include "ITransformUpdateUtils.h"	// RulerBox - PasteboardZeroPoint, the rulers' zero point on the pasteboard

// General includes:
#include "IDataBase.h"				// SaveRestoreModifiedState
#include "PersistUtils.h"			// ::GetDataBase
#include "TableTypes.h"
#include "TransformUtils.h"			// InnerToPasteboardMatrix
#include "Utils.h"

#include <algorithm>

// Project includes:
#include "KIDMCPTableWhere.h"
#include "KIDMCPTouchedPages.h"		// PageOfItem - a column's page, checked to be a page

namespace
{

/* ColumnAt
   The text column (kFrameItemBoss) the character at `at` is laid out in, or kInvalidUID when it is overset.
   another plug-in's AskPlace and ComposeThrough, measured there on 24 changes, 16 of them in a table: outside the
    body the frame list is composed as a whole first - which frame a row goes to, and whether it is pushed out, is decided
    there - then the place's own parcel list through the place. NOT IFrameList::QueryFrameContaining: another plug-in died twice
    inside TEXT.RPLN under it, on the first row of a table just added. */
UID ColumnAt(ITextModel* model, TextIndex at)
{
	if (model == nil || at < 0 || at >= model->TotalLength())
		return kInvalidUID;

	KIDMCPTableWhere::ComposeThrough(model, at);
	InterfacePtr<ITextParcelList> tpl(model->QueryTextParcelList(at));
	InterfacePtr<IParcelList> pl(tpl, UseDefaultIID());
	if (tpl == nil || pl == nil)
		return kInvalidUID;

	const ParcelKey key = tpl->GetParcelContaining(at);
	return key.IsValid() ? pl->GetParcelFrameUID(key) : kInvalidUID;
}

/* TextFrameOf
   The scripting TextFrame over a column: the column's parent is the multi-column item, and ITS parent the spline (another plug-in's code
   stops at the multi-column item; KIDMCP's own report names the spline as the TextFrame - "TextFrame u128"
   is the spline, the multi-column item being its content). Climbed until IPageItemTypeUtils says "a text frame", a few
   steps at most, so a hierarchy shaped otherwise answers nothing rather than a wrong object. */
UID TextFrameOf(IDataBase* db, UID column)
{
	Utils<IPageItemTypeUtils> types;
	if (db == nil || column == kInvalidUID || !types.Exists())
		return kInvalidUID;
	UID at = column;
	for (int32 step = 0; step < 4; ++step)
	{
		InterfacePtr<IHierarchy> hier(db, at, UseDefaultIID());
		if (hier == nil)
			return kInvalidUID;
		at = hier->GetParentUID();
		if (at == kInvalidUID)
			return kInvalidUID;
		if (types->IsTextFrame(UIDRef(db, at)))
			return at;
	}
	return kInvalidUID;
}

}	// anonymous namespace

UID KIDMCPTableWhere::TextFrameAt(ITextModel* model, TextIndex at)
{
	return (model != nil) ? TextFrameOf(::GetDataBase(model), ColumnAt(model, at)) : kInvalidUID;
}

void KIDMCPTableWhere::FramesOfStory(ITextModel* model, std::vector<UID>& out)
{
	if (model == nil)
		return;
	InterfacePtr<IFrameList> frames(model->QueryFrameList());
	if (frames == nil)
		return;
	IDataBase* const db = ::GetDataBase(model);
	const int32 n = frames->GetFrameCount();
	for (int32 i = 0; i < n; ++i)
	{
		const UID frame = TextFrameOf(db, frames->GetNthFrameUID(i));
		if (frame != kInvalidUID && std::find(out.begin(), out.end(), frame) == out.end())
			out.push_back(frame);
	}
}

void KIDMCPTableWhere::ComposeThrough(ITextModel* model, TextIndex at)
{
	if (model == nil || at < 0 || at >= model->TotalLength())
		return;
	if (at >= model->GetPrimaryStoryThreadSpan())
	{
		InterfacePtr<IFrameList> frameList(model->QueryFrameList());
		InterfacePtr<IFrameListComposer> frames(frameList, UseDefaultIID());
		// Both composers are asked whatever their lists say of their damage: inside an abortable step neither says any after a
		// frame was resized (KIDMCPMissingGlyphs.cpp, StoryToRead); with nothing to compose either returns in microseconds.
		if (frames != nil)
			frames->RecomposeThruLastFrame();
	}
	InterfacePtr<ITextParcelList> tpl(model->QueryTextParcelList(at));
	if (tpl != nil)
	{
		InterfacePtr<ITextParcelListComposer> composer(tpl, UseDefaultIID());
		if (composer != nil)
			composer->RecomposeThruTextIndex(at);
	}
}


bool KIDMCPTableWhere::Locate(IScript* cellOrRow, UIDRef& outFrame, UIDRef& outPage)
{
	outFrame = UIDRef::gNull;
	outPage = UIDRef::gNull;

	InterfacePtr<IScriptCellRef> ref(cellOrRow, UseDefaultIID());
	if (ref == nil)
		return false;
	InterfacePtr<ITableModel> table(ref->QueryModel());
	GridArea area;
	if (table == nil || ref->GetRange(area) != kSuccess || area.IsEmpty())
		return false;

	// The cell whose text is asked: the anchor of the area's first cell (a row's first cell; a merged cell's own anchor).
	const GridAddress anchor = table->FindCellAnchor(area.GetTopLeft());
	const GridID cell = table->GetGridID(anchor);

	InterfacePtr<ITextStoryThreadDict> threads(table, UseDefaultIID());
	InterfacePtr<ITableTextContainer> container(table, UseDefaultIID());
	if (threads == nil || container == nil)
		return false;
	InterfacePtr<ITextStoryThread> thread(threads->QueryThread(cell));
	InterfacePtr<ITextModel> model(container->QueryTextModel());
	IDataBase* const db = ::GetDataBase(model);
	if (thread == nil || model == nil || db == nil)
		return false;

	// COMPOSING DIRTIES THE DOCUMENT: a read must leave a clean document clean (another plug-in's warning).
	IDataBase::SaveRestoreModifiedState keepClean(db);
	const UID column = ColumnAt(model, thread->GetTextStart(nil));
	if (column == kInvalidUID)
		return true;		// overset: the cell is laid out nowhere

	const UID frame = TextFrameOf(db, column);
	if (frame != kInvalidUID)
		outFrame = UIDRef(db, frame);
	const UID page = KIDMCPTouchedPages::PageOfItem(db, column);
	if (page != kInvalidUID)
		outPage = UIDRef(db, page);
	return true;
}


bool KIDMCPTableWhere::RulerBox(IScript* cell, PMRect& out)
{
	InterfacePtr<IScriptCellRef> ref(cell, UseDefaultIID());
	InterfacePtr<ITableModel> table(ref != nil ? ref->QueryModel() : nil);
	GridArea area;
	if (table == nil || ref->GetRange(area) != kSuccess || area.IsEmpty())
		return false;
	const GridAddress anchor = table->FindCellAnchor(area.GetTopLeft());
	InterfacePtr<ITextStoryThreadDict> threads(table, UseDefaultIID());
	InterfacePtr<ITableTextContainer> container(table, UseDefaultIID());
	InterfacePtr<ITextStoryThread> thread(threads != nil ? threads->QueryThread(table->GetGridID(anchor)) : nil);
	InterfacePtr<ITextModel> model(container != nil ? container->QueryTextModel() : nil);
	InterfacePtr<ITableLayout> layout(table, UseDefaultIID());
	IDataBase* const db = ::GetDataBase(model);
	Utils<ITransformUpdateUtils> rulers;
	if (thread == nil || model == nil || layout == nil || db == nil || !rulers.Exists())
		return false;

	// COMPOSING DIRTIES THE DOCUMENT (Locate's rule): a read leaves a clean document clean.
	IDataBase::SaveRestoreModifiedState keepClean(db);
	const TextIndex at = thread->GetTextStart(nil);
	ComposeThrough(model, at);
	InterfacePtr<ITextParcelList> tpl(model->QueryTextParcelList(at));
	const ParcelKey key = (tpl != nil) ? tpl->GetParcelContaining(at) : ParcelKey();
	if (!key.IsValid())
		return false;		// laid out nowhere: its row pushed out of the last frame
	InterfacePtr<IGeometry> column(db, layout->GetParcelTextFrameUID(anchor, key), UseDefaultIID());
	if (column == nil)
		return false;
	const PMRect box = layout->GetCellParcelPathBounds(anchor, key);
	PMMatrix toPasteboard = layout->GetParcelToTextFrameMatrix(anchor, key);
	toPasteboard.PostConcat(::InnerToPasteboardMatrix(column));
	PMPoint corner[4] = { PMPoint(box.Left(), box.Top()), PMPoint(box.Right(), box.Top()), PMPoint(box.Right(), box.Bottom()), PMPoint(box.Left(), box.Bottom()) };
	toPasteboard.Transform(&corner[0]);
	PMReal left = corner[0].X(), right = corner[0].X(), top = corner[0].Y(), bottom = corner[0].Y();
	for (int32 i = 1; i < 4; ++i)
	{
		toPasteboard.Transform(&corner[i]);
		left = std::min(left, corner[i].X());
		right = std::max(right, corner[i].X());
		top = std::min(top, corner[i].Y());
		bottom = std::max(bottom, corner[i].Y());
	}
	InterfacePtr<IHierarchy> hier(column, UseDefaultIID());
	InterfacePtr<ISpread> spread(db, hier != nil ? hier->GetSpreadUID() : kInvalidUID, UseDefaultIID());
	if (spread == nil)
		return false;
	const PBPMPoint zero = rulers->PasteboardZeroPoint(spread, PBPMPoint((left + right) / 2, (top + bottom) / 2));
	out = PMRect(left - zero.X(), top - zero.Y(), right - zero.X(), bottom - zero.Y());
	return true;
}

// End, KIDMCPTableWhere.cpp.
