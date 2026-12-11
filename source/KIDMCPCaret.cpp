//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  KIDMCPCaret.cpp - where a text's caret stands: see KIDMCPCaret.h. The wax walk is KIDMCPRubyWhere's and KIDMCPLineViolations':
//  the strand of kFrameListBoss, GetFirstWaxLine, the line's parcel key telling overset (IWaxLine.h: "overset == !ParcelKey.IsValid()").
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "ErrorUtils.h"				// PMSetGlobalErrorCode - a DOM read refused leaves nothing behind
#include "IDataBase.h"
#include "IGeometry.h"
#include "IHierarchy.h"
#include "IParcelList.h"
#include "IScript.h"
#include "IScriptCellRef.h"			// is the text's DOM parent a Cell
#include "IScriptEngine.h"
#include "IScriptRequestData.h"
#include "IScriptRequestHandler.h"
#include "IScriptUtils.h"
#include "ISpread.h"
#include "ITextModel.h"
#include "ITextParcelList.h"
#include "ITextScriptUtils.h"		// QueryTextModel / GetScriptTextRange - the text a script object stands for
#include "ITransformUpdateUtils.h"	// PasteboardZeroPoint - the rulers' zero point, which the DOM's coordinates are measured from
#include "IWaxIterator.h"
#include "IWaxLine.h"
#include "IWaxLineShape.h"			// GetCaretLineAt / GetSelectionLine
#include "IWaxStrand.h"
#include "K2SmartPtr.h"				// K2::scoped_ptr - the wax iterator is the caller's to delete
#include "PMLineSeg.h"
#include "PersistUtils.h"
#include "RangeData.h"
#include "RequestContext.h"			// EngineContext - the calling script's client
#include "ScriptData.h"
#include "ScriptingDefs.h"			// p_HorizOffset / p_Baseline / p_Parent
#include "SplineID.h"				// kSplineItemBoss - the frame above a text column
#include "TextID.h"					// kFrameListBoss
#include "ITOPFrameData.h"			// GetMainSplineItemUID - the path a text runs on
#include "TransformUtils.h"			// InnerToPasteboardMatrix / TransformInnerRectToPasteboard
#include "Utils.h"

#include "KIDMCPCaret.h"
#include "KIDMCPScriptingDefs.h"	// p_KIDMCPCaret / p_KIDMCPCaretLine / p_KIDMCPLineBoxes
#include "KIDMCPTableWhere.h"		// ComposeThrough - a cell's own parcels composed too

#include <algorithm>

namespace
{

const char* const kNotText = "the caret is read of text - an insertion point, a character, any text (app.selection[0] with the caret placed)";

ScriptData Object(const UIDRef& ref)
{
	if (ref.GetDataBase() == nil || ref.GetUID() == kInvalidUID)
		return ScriptData((IScript*) nil);
	InterfacePtr<IScript> s(ref, UseDefaultIID());
	return ScriptData(s);
}

/* The story a text stands in, and where it starts. THE STORY, NOT THE SCRIPT OBJECT, gives the database and the units: an insertion
   point's script object is made on the fly and persists nowhere. */
ITextModel* QueryTextOf(IScript* script, TextIndex& index)
{
	Utils<ITextScriptUtils> textScripts;
	InterfacePtr<ITextModel> model(textScripts.Exists() ? textScripts->QueryTextModel(script) : nil);
	if (model != nil)
		index = textScripts->GetScriptTextRange(script).Start(nil);
	return model.forget();
}

/* Where a text is laid out: the composed line holding its start, the offset in that line, the line's parcel and the column the
   parcel is in. ok false and overset false: never composed; overset true: laid out nowhere. */
struct Where
{
	bool						ok = false;
	bool						overset = false;
	InterfacePtr<IWaxStrand>	strand;
	K2::scoped_ptr<IWaxIterator> iterator;
	IWaxLine*					line = nil;		///< the iterator's - lives as long as it
	int32						offset = 0;
	ParcelKey					key;
	InterfacePtr<IParcelList>	parcels;
	InterfacePtr<IGeometry>		column;
};

void Find(ITextModel* model, TextIndex index, Where& w, std::string& why)
{
	// COMPOSED FIRST - the wax is the composer's last answer, not the text as it stands (KIDMCPRubyWhere's RecomposeIfDamaged) - and a
	//  cell's text in its own parcels, which the frame list's composer does not reach (KIDMCPTableWhere::ComposeThrough).
	KIDMCPTableWhere::ComposeThrough(model, index);
	w.strand.reset(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
	if (w.strand == nil)
	{
		why = "this story has never been composed";
		return;
	}
	w.iterator.reset(w.strand->NewWaxIterator());
	w.line = (w.iterator != nil) ? w.iterator->GetFirstWaxLine(index, &w.offset) : nil;
	// Overset - or past the first overset line, where the rest of the story stays one damaged line that can still name a frame
	// (an older composition's: InDesign composes overset text no further than its first line).
	if (w.line == nil || !w.line->GetParcelKey().IsValid() || w.line->IsDamaged())
	{
		w.overset = true;
		return;
	}
	w.key = w.line->GetParcelKey();
	InterfacePtr<ITextParcelList> tpl(model->QueryTextParcelList(index));
	w.parcels.reset(tpl != nil ? InterfacePtr<IParcelList>(tpl, UseDefaultIID()).forget() : nil);
	IDataBase* const db = ::GetDataBase(model);
	const UID columnUID = (w.parcels != nil) ? w.parcels->GetParcelFrameUID(w.key) : kInvalidUID;
	w.column.reset(columnUID != kInvalidUID ? InterfacePtr<IGeometry>(db, columnUID, UseDefaultIID()).forget() : nil);
	if (w.column == nil)
	{
		why = "the column this text is laid out in could not be had";
		return;
	}
	w.ok = true;
}

/* The parcel's coordinates to the pasteboard: the parcel's matrix into its column, then the column's. */
PMMatrix ParcelToPasteboard(const Where& w)
{
	PMMatrix m = w.parcels->GetParcelToFrameMatrix(w.key);
	m.PostConcat(::InnerToPasteboardMatrix(w.column));
	return m;
}

/* The caret's two ends on the pasteboard. GetCaretLineAt ANSWERS IN THE PARCEL'S COORDINATES, so the parcel's matrix puts it where
   InDesign draws its caret - in all fourteen scenes of 2026-11-06 (a frame plain, turned, scaled, with insets, its second column;
   vertical, with insets; a path, turned; a cell, with insets of its own; leading 30; sizes mixed; page 2), to the thousandth.
   11-04's rule - both ends lifted by the line's height, then the LINE's
   matrix - held on the first line of a parcel only: the line's matrix starts at its own corner, which is (0, its height) on a first
   line and (111, 79.37) on the second column's line where it stood off by exactly that. */
void CaretEnds(const Where& w, PMPoint& a, PMPoint& b)
{
	InterfacePtr<IWaxLineShape> shape(w.line, UseDefaultIID());
	PMLineSeg selection;
	PMLineSeg caret;
	if (shape != nil)
	{
		shape->GetSelectionLine(&selection);
		shape->GetCaretLineAt(w.offset, &caret, selection);
	}
	a = caret.TopPoint();
	b = caret.BottomPoint();
	const PMMatrix toPasteboard = ParcelToPasteboard(w);
	toPasteboard.Transform(&a);
	toPasteboard.Transform(&b);
}

/* The spread the column stands on. */
ISpread* QuerySpreadOf(IGeometry* column)
{
	InterfacePtr<IHierarchy> hier(column, UseDefaultIID());
	IDataBase* const db = ::GetDataBase(column);
	if (hier == nil || db == nil)
		return nil;
	InterfacePtr<ISpread> spread(db, hier->GetSpreadUID(), UseDefaultIID());
	return spread.forget();
}

/* The page under the point; off every page, the nearest page of the spread - app.kesPointer's rule (KIDMCPUIUiReader's
   PointOnLayout). Its box on the pasteboard in outBox. */
UID PageAt(ISpread* spread, const PMPoint& point, PMRect& outBox)
{
	IDataBase* const db = ::GetDataBase(spread);
	UID best = kInvalidUID;
	PMReal bestDistance = 0;
	for (int32 p = 0; spread != nil && p < spread->GetNumPages(); ++p)
	{
		const UID pageUID = spread->GetNthPageUID(p);
		InterfacePtr<IGeometry> page(db, pageUID, UseDefaultIID());
		if (page == nil)
			continue;
		PMRect box = page->GetStrokeBoundingBox();
		::TransformInnerRectToPasteboard(page, &box);
		const PMReal dx = (point.X() < box.Left()) ? box.Left() - point.X() : (point.X() > box.Right() ? point.X() - box.Right() : PMReal(0));
		const PMReal dy = (point.Y() < box.Top()) ? box.Top() - point.Y() : (point.Y() > box.Bottom() ? point.Y() - box.Bottom() : PMReal(0));
		const PMReal distance = dx * dx + dy * dy;
		if (best == kInvalidUID || distance < bestDistance)
		{
			best = pageUID;
			bestDistance = distance;
			outBox = box;
		}
	}
	return best;
}

/* The spline above a text column - its frame. */
IGeometry* QuerySplineAbove(IGeometry* column)
{
	InterfacePtr<IHierarchy> up(column, UseDefaultIID());
	for (int32 level = 0; level < 5 && up != nil; ++level)
	{
		InterfacePtr<IHierarchy> parent(up->QueryParent());
		if (parent != nil && ::GetClass(parent) == kSplineItemBoss)
		{
			InterfacePtr<IGeometry> spline(parent, UseDefaultIID());
			return spline.forget();
		}
		up.reset(parent.forget());
	}
	return nil;
}

/* One of the DOM's own properties of the object, through the request handler of the calling script's client, as the script reads it
   (ReadInINX's way, KIDMCPDomGaps.cpp). THE REQUEST DATA DOES NOT OUTLIVE THIS READ (one kept
   past it took InDesign down when the document closed). A refusal (the DOM's own "cannot apply in the current state" for overset
   text) leaves no global error behind. */
bool ReadDom(IScriptRequestData* data, IScript* script, const ScriptID& id, ScriptData& out)
{
	InterfacePtr<IScriptEngine> engine(data->GetRequestContext().QueryScriptEngine());
	Utils<IScriptUtils> utils;
	InterfacePtr<IScriptRequestHandler> handler(utils.Exists() ? utils->QueryScriptRequestHandler(data->GetRequestContext()) : nil);
	InterfacePtr<IScriptRequestData> request(engine != nil ? engine->CreateScriptRequestData() : nil);
	if (handler == nil || request == nil)
		return false;
	request->SetRequestContext(data->GetRequestContext());
	if (handler->DoGetProperty(script, id, request) != kSuccess || request->GetNumReturnData(script) == 0
		|| request->GetNthReturnData(script, 0).GetErrorCode() != kSuccess)
	{
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		return false;
	}
	out = request->GetNthReturnData(script, 0).GetReturnValue();
	return true;
}

/* The point in the inner space of a matrix that maps it to the pasteboard, from the given top-left. */
PMPoint Into(const PMMatrix& toPasteboard, const PMPoint& onPasteboard, const PMPoint& topLeft)
{
	PMPoint p = onPasteboard;
	toPasteboard.Inverse().Transform(&p);
	return PMPoint(p.X() - topLeft.X(), p.Y() - topLeft.Y());
}

}	// anonymous namespace


ErrorCode KIDMCPCaret::Line(IScriptRequestData* data, IScript* script, std::string& why)
{
	TextIndex index = 0;
	InterfacePtr<ITextModel> model(QueryTextOf(script, index));
	IDataBase* const db = ::GetDataBase(model);
	if (model == nil || db == nil)
	{
		why = kNotText;
		return kFailure;
	}
	// COMPOSING DIRTIES THE DOCUMENT: a read leaves a clean document clean (KIDMCPTableWhere's rule).
	IDataBase::SaveRestoreModifiedState keepClean(db);
	Where w;
	Find(model, index, w, why);
	if (!w.ok && !w.overset)
		return kFailure;
	ScriptData out((IScript*) nil);
	if (w.ok)
	{
		PMPoint a, b;
		CaretEnds(w, a, b);
		InterfacePtr<ISpread> spread(QuerySpreadOf(w.column));
		PMRect box;
		const UID page = PageAt(spread, PMPoint((a.X() + b.X()) / 2, (a.Y() + b.Y()) / 2), box);
		InterfacePtr<IScript> pageScript(page != kInvalidUID ? UIDRef(db, page) : UIDRef(nil, kInvalidUID), UseDefaultIID());
		if (pageScript != nil)
		{
			// IN THE SCRIPT'S UNITS, FROM THE PAGE'S TOP-LEFT - app.kesPointer's form (KIDMCPDomGaps.cpp), so the answer goes back in
			//  where a point is taken (PointArgument): app.scriptPreferences.measurementUnit, or the document's rulers.
			ScriptListData list;
			list.push_back(ScriptData(pageScript));
			const PMReal v[4] = { a.X() - box.Left(), a.Y() - box.Top(), b.X() - box.Left(), b.Y() - box.Top() };
			for (int32 i = 0; i < 4; ++i)
			{
				ScriptData one;
				one.SetUnit(v[i], (i % 2 == 0) ? ScriptData::kXCoordinate : ScriptData::kYCoordinate, pageScript, data->GetRequestContext());
				list.push_back(one);
			}
			out = ScriptData(list);
		}
	}
	data->AppendReturnData(script, ScriptID(p_KIDMCPCaretLine), out);
	return kSuccess;
}


ErrorCode KIDMCPCaret::LineBoxes(IScriptRequestData* data, IScript* script, std::string& why)
{
	Utils<ITextScriptUtils> textScripts;
	InterfacePtr<ITextModel> model(textScripts.Exists() ? textScripts->QueryTextModel(script) : nil);
	IDataBase* const db = ::GetDataBase(model);
	Utils<ITransformUpdateUtils> rulers;
	if (model == nil || db == nil || !rulers.Exists())
	{
		why = "kesLineBoxes is read of text - a character, a word, a paragraph, a story's text, app.selection[0]";
		return kFailure;
	}
	const RangeData range = textScripts->GetScriptTextRange(script);
	const TextIndex start = range.Start(nil), end = range.End();
	// COMPOSING DIRTIES THE DOCUMENT: a read leaves a clean document clean (KIDMCPTableWhere's rule) - composed through its end.
	IDataBase::SaveRestoreModifiedState keepClean(db);
	KIDMCPTableWhere::ComposeThrough(model, end);
	InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
	K2::scoped_ptr<IWaxIterator> iterator(strand != nil ? strand->NewWaxIterator() : nil);
	ScriptListData list;
	int32 offset = 0;
	for (IWaxLine* line = (iterator != nil) ? iterator->GetFirstWaxLine(start, &offset) : nil; line != nil; line = iterator->GetNextWaxLine())
	{
		const TextIndex lineFrom = line->TextOrigin(), lineTo = lineFrom + line->GetTextSpan();
		if (lineFrom >= end && !(start == end && lineFrom == start))
			break;
		// An overset line is laid out nowhere: the text's boxes end where its last laid out line does. So does the damaged line past
		// the first overset one, though it can still name a frame (an older composition's).
		if (!line->GetParcelKey().IsValid() || line->IsDamaged())
			break;
		// The line's own parcel and column: a story's lines stand in its frames' columns, a cell's in the cell.
		Where w;
		w.line = line;
		w.key = line->GetParcelKey();
		InterfacePtr<ITextParcelList> tpl(model->QueryTextParcelList(lineFrom));
		w.parcels.reset(tpl != nil ? InterfacePtr<IParcelList>(tpl, UseDefaultIID()).forget() : nil);
		const UID columnUID = (w.parcels != nil) ? w.parcels->GetParcelFrameUID(w.key) : kInvalidUID;
		w.column.reset(columnUID != kInvalidUID ? InterfacePtr<IGeometry>(db, columnUID, UseDefaultIID()).forget() : nil);
		if (w.column == nil)
			continue;
		// THE BOX SELECTING THE TEXT HIGHLIGHTS ON THIS LINE: the carets at its two ends in the line (CaretEnds' road - the line's
		//  caret in the parcel's coordinates, the parcel's matrix to the pasteboard), and the box round their four points.
		PMPoint points[4];
		w.offset = std::max(start, lineFrom) - lineFrom;
		CaretEnds(w, points[0], points[1]);
		w.offset = std::min(end, lineTo) - lineFrom;
		CaretEnds(w, points[2], points[3]);
		PMReal left = points[0].X(), right = points[0].X(), top = points[0].Y(), bottom = points[0].Y();
		for (int32 i = 1; i < 4; ++i)
		{
			left = std::min(left, points[i].X());
			right = std::max(right, points[i].X());
			top = std::min(top, points[i].Y());
			bottom = std::max(bottom, points[i].Y());
		}
		// In the rulers' coordinates, as geometricBounds is written (KIDMCPTableWhere::RulerBox's zero point), with the page it is on.
		InterfacePtr<ISpread> spread(QuerySpreadOf(w.column));
		PMRect pageBox;
		const PBPMPoint middle((left + right) / 2, (top + bottom) / 2);
		const UID page = PageAt(spread, middle, pageBox);
		InterfacePtr<IScript> pageScript(page != kInvalidUID ? UIDRef(db, page) : UIDRef(nil, kInvalidUID), UseDefaultIID());
		if (spread == nil || pageScript == nil)
			continue;
		const PBPMPoint zero = rulers->PasteboardZeroPoint(spread, middle);
		const PMReal box[4] = { top - zero.Y(), left - zero.X(), bottom - zero.Y(), right - zero.X() };
		ScriptListData bounds;
		for (int32 i = 0; i < 4; ++i)
		{
			ScriptData one;
			one.SetUnit(box[i], (i % 2 == 0) ? ScriptData::kYCoordinate : ScriptData::kXCoordinate, pageScript, data->GetRequestContext());
			bounds.push_back(one);
		}
		ScriptListData pair;
		pair.push_back(ScriptData(pageScript));
		pair.push_back(ScriptData(bounds));
		list.push_back(ScriptData(pair));
		if (lineTo >= end)
			break;
	}
	data->AppendReturnData(script, ScriptID(p_KIDMCPLineBoxes), ScriptData(list));
	return kSuccess;
}


bool KIDMCPCaret::Standings(ITextModel* model, int32 start, int32 count, std::vector<Standing>& out, int32& lines, double box[4], std::string& why,
							std::vector<UID>* columns)
{
	if (columns != nullptr)
		columns->clear();
	out.assign(static_cast<size_t>(std::max<int32>(count, 0)), Standing());
	lines = 0;
	box[0] = box[1] = box[2] = box[3] = 0.0;
	IDataBase* const db = ::GetDataBase(model);
	if (model == nil || db == nil || count < 1)
	{
		why = "there is no text to find the places of";
		return false;
	}
	const TextIndex end = start + count;
	KIDMCPTableWhere::ComposeThrough(model, std::min<TextIndex>(end, model->TotalLength() - 1));
	InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
	K2::scoped_ptr<IWaxIterator> iterator(strand != nil ? strand->NewWaxIterator() : nil);
	if (iterator == nil)
	{
		why = "this story has never been composed";
		return false;
	}
	bool any = false;
	int32 offset = 0;
	for (IWaxLine* line = iterator->GetFirstWaxLine(start, &offset); line != nil; line = iterator->GetNextWaxLine())
	{
		const TextIndex lineFrom = line->TextOrigin(), lineTo = lineFrom + line->GetTextSpan();
		if (lineFrom >= end)
			break;		// past the text
		// Laid out nowhere (overset), or the damaged line past the first overset one - it can still name a frame, an older
		// composition's: its characters keep their line of -1. (Not the end: a later thread of the story - a cell of a table that
		// stands in a frame before - may be laid out still.)
		if (!line->GetParcelKey().IsValid() || line->IsDamaged())
			continue;
		const TextIndex from = std::max<TextIndex>(start, lineFrom), to = std::min<TextIndex>(end, lineTo);
		if (to <= from)
			continue;
		Where w;
		w.line = line;
		w.key = line->GetParcelKey();
		InterfacePtr<ITextParcelList> tpl(model->QueryTextParcelList(lineFrom));
		w.parcels.reset(tpl != nil ? InterfacePtr<IParcelList>(tpl, UseDefaultIID()).forget() : nil);
		const UID columnUID = (w.parcels != nil) ? w.parcels->GetParcelFrameUID(w.key) : kInvalidUID;
		w.column.reset(columnUID != kInvalidUID ? InterfacePtr<IGeometry>(db, columnUID, UseDefaultIID()).forget() : nil);
		InterfacePtr<IWaxLineShape> shape(line, UseDefaultIID());
		if (w.column == nil || shape == nil)
			continue;
		int32 inColumn = -1;		// this line's column's number among `columns`
		if (columns != nullptr)
		{
			inColumn = static_cast<int32>(std::find(columns->begin(), columns->end(), columnUID) - columns->begin());
			if (static_cast<size_t>(inColumn) == columns->size())
				columns->push_back(columnUID);
		}
		PMLineSeg selection;
		shape->GetSelectionLine(&selection);
		const PMMatrix toPasteboard = ParcelToPasteboard(w);
		double lastX = 0.0, lastY = 0.0;
		double lastLow[2] = { 0.0, 0.0 }, lastHigh[2] = { 0.0, 0.0 };		// the box of the caret before: its least x and y, its greatest
		double lastEnds[4] = { 0.0, 0.0, 0.0, 0.0 };						// the caret before itself: its top (x, y), its bottom (x, y)
		for (TextIndex at = from; at <= to; ++at)
		{
			PMLineSeg caret;
			shape->GetCaretLineAt(at - lineFrom, &caret, selection);
			PMPoint ends[2] = { caret.TopPoint(), caret.BottomPoint() };
			double x = 0.0, y = 0.0;
			double low[2] = { 0.0, 0.0 }, high[2] = { 0.0, 0.0 };
			for (int32 e = 0; e < 2; ++e)
			{
				toPasteboard.Transform(&ends[e]);
				const double ex = ::ToDouble(ends[e].X()), ey = ::ToDouble(ends[e].Y());
				x += ex / 2.0;
				y += ey / 2.0;
				low[0] = (e == 0) ? ex : std::min(low[0], ex);
				low[1] = (e == 0) ? ey : std::min(low[1], ey);
				high[0] = (e == 0) ? ex : std::max(high[0], ex);
				high[1] = (e == 0) ? ey : std::max(high[1], ey);
				box[0] = any ? std::min(box[0], ex) : ex;
				box[1] = any ? std::min(box[1], ey) : ey;
				box[2] = any ? std::max(box[2], ex) : ex;
				box[3] = any ? std::max(box[3], ey) : ey;
				any = true;
			}
			if (at > from)
			{
				Standing& one = out[static_cast<size_t>(at - 1 - start)];
				one.fLine = lines;
				one.fColumn = at - 1 - from;
				one.fInLine = to - from;
				one.fX = (lastX + x) / 2.0;
				one.fY = (lastY + y) / 2.0;
				one.fAcross = std::max(lastHigh[0], high[0]) - std::min(lastLow[0], low[0]);
				one.fDown = std::max(lastHigh[1], high[1]) - std::min(lastLow[1], low[1]);
				one.fIn = inColumn;
				// The place itself, corner by corner - and whether it stands slanted: a caret that runs neither straight down
				// nor straight across the pasteboard (a hundredth of its length aside is still straight).
				const double now[4] = { ::ToDouble(ends[0].X()), ::ToDouble(ends[0].Y()), ::ToDouble(ends[1].X()), ::ToDouble(ends[1].Y()) };
				const double corners[8] = { lastEnds[0], lastEnds[1], lastEnds[2], lastEnds[3], now[2], now[3], now[0], now[1] };
				for (int32 c = 0; c < 8; ++c)
					one.fCorners[c] = corners[c];
				const double alongX = std::fabs(now[2] - now[0]), alongY = std::fabs(now[3] - now[1]);
				one.fSlanted = std::min(alongX, alongY) > 0.01 * std::max(alongX, alongY);
			}
			lastEnds[0] = ::ToDouble(ends[0].X());
			lastEnds[1] = ::ToDouble(ends[0].Y());
			lastEnds[2] = ::ToDouble(ends[1].X());
			lastEnds[3] = ::ToDouble(ends[1].Y());
			lastX = x;
			lastY = y;
			for (int32 k = 0; k < 2; ++k)
			{
				lastLow[k] = low[k];
				lastHigh[k] = high[k];
			}
		}
		++lines;
		if (lineTo >= end)
			break;
	}
	return true;
}


ErrorCode KIDMCPCaret::InfoPosition(IScriptRequestData* data, IScript* script, std::string& why)
{
	TextIndex index = 0;
	InterfacePtr<ITextModel> model(QueryTextOf(script, index));
	IDataBase* const db = ::GetDataBase(model);
	InterfacePtr<IScript> storyScript(model, UseDefaultIID());
	if (model == nil || db == nil || storyScript == nil)
	{
		why = kNotText;
		return kFailure;
	}
	IDataBase::SaveRestoreModifiedState keepClean(db);
	Where w;
	Find(model, index, w, why);
	if (!w.ok && !w.overset)
		return kFailure;
	ScriptData out((IScript*) nil);
	ScriptData hoData, blData;
	PMReal ho = 0, bl = 0;
	// THE DOM'S OWN POINT, NOT ONE MADE HERE: the Info panel shows exactly what horizontalOffset and baseline say - in vertical text
	//  too, where that point stands 8.73pt down the line from the caret drawn (2026-11-04: X = baseline - the frame's top, Y = the
	//  frame's right - horizontalOffset). Made here from the wax, vertical text would answer something the panel never shows.
	if (w.ok && ReadDom(data, script, ScriptID(p_HorizOffset), hoData) && ReadDom(data, script, ScriptID(p_Baseline), blData)
		&& hoData.GetUnit(&ho, ScriptData::kXCoordinate, storyScript, data->GetRequestContext()) == kSuccess
		&& blData.GetUnit(&bl, ScriptData::kYCoordinate, storyScript, data->GetRequestContext()) == kSuccess)
	{
		// The rulers' coordinates back on the pasteboard: + the zero point of the page the caret is on (KIDMCPTableWhere::RulerBox takes
		// it off to give a cell's geometricBounds).
		PMPoint a, b;
		CaretEnds(w, a, b);
		InterfacePtr<ISpread> spread(QuerySpreadOf(w.column));
		Utils<ITransformUpdateUtils> rulers;
		if (spread != nil && rulers.Exists())
		{
			const PBPMPoint zero = rulers->PasteboardZeroPoint(spread, PBPMPoint((a.X() + b.X()) / 2, (a.Y() + b.Y()) / 2));
			const PMPoint dom(ho + zero.X(), bl + zero.Y());
			// THE PARCEL'S AXES, FROM THE PARCEL'S TOP-LEFT - the Info panel's X and Y to the thousandth in all fourteen scenes of
			//  2026-11-06 (a probe, the panel read beside each): a frame's text from its column's text area, inside the frame's insets
			//  and in the column it stands in (X 5.466 in the second column, where the frame's edge would give 116.466); turned with vertical
			//  text; a cell's from its text area inside its insets; a path's from the path's top-left (its parcel's corner) - turned or not.
			//  The frame's own axes and corner were right only where those coincide (no insets, one column, horizontal).
			const PMRect bounds = w.parcels->GetParcelBounds(w.key);
			const PMPoint xy = Into(ParcelToPasteboard(w), dom, PMPoint(bounds.Left(), bounds.Top()));
			// What holds it: a cell (the text's DOM parent), the path a text runs on (ITOPFrameData::GetMainSplineItemUID - the path is
			// not above its text's column in the hierarchy), or the frame above the column.
			ScriptData container((IScript*) nil);
			ScriptData parent;
			InterfacePtr<IScript> parentScript((ReadDom(data, script, ScriptID(p_Parent), parent) && parent.GetType() == ScriptData::s_object) ? parent.QueryObject() : nil);
			InterfacePtr<IScriptCellRef> inCell(parentScript, UseDefaultIID());
			InterfacePtr<ITOPFrameData> onPath(w.column, UseDefaultIID());
			if (inCell != nil)
				container = ScriptData(parentScript);
			else if (onPath != nil)
				container = Object(UIDRef(db, onPath->GetMainSplineItemUID()));
			else
			{
				InterfacePtr<IGeometry> spline(QuerySplineAbove(w.column));
				if (spline != nil)
					container = Object(::GetUIDRef(spline));
			}
			ScriptListData list;
			list.push_back(container);
			ScriptData x, y;
			x.SetUnit(xy.X(), ScriptData::kXCoordinate, storyScript, data->GetRequestContext());
			y.SetUnit(xy.Y(), ScriptData::kYCoordinate, storyScript, data->GetRequestContext());
			list.push_back(x);
			list.push_back(y);
			out = ScriptData(list);
		}
	}
	data->AppendReturnData(script, ScriptID(p_KIDMCPCaret), out);
	return kSuccess;
}

// End, KIDMCPCaret.cpp.
