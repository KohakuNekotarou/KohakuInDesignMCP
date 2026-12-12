//========================================================================================
//
//  KIDMCPItemSize.cpp - a page item's W and H as the Transform panel shows them: see KIDMCPItemSize.h for what was measured.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IGeometry.h"
#include "IGeometryFacade.h"			// GetItemsDimensions - "used by panels to collect width and height info"; ResizeItems
#include "IHierarchy.h"
#include "ILayerUtils.h"				// GetLayerUID - the layer whose lock the transform facade does not ask (written)
#include "ILockPosition.h"			// IsPageItemLocked - Object > Lock (written)
#include "IFrameList.h"				// a story's frames, composed before an anchor's place is read
#include "IFrameListComposer.h"		// RecomposeThruLastFrame - a story's frames, for an anchor in a cell or a footnote (ComposeAnchor)
#include "ITextParcelList.h"		// the parcels an anchor is displayed by
#include "ITextParcelListComposer.h"	// RecomposeThruTextIndex - those parcels composed as far as the anchor (ComposeAnchor)
#include "ParcelKey.h"				// ParcelKey::IsValid
#include "IOwnedItem.h"				// GetFrameRef - the frame an anchor in text is composed into; GetTextIndex, QueryTextModel
#include "ITextModel.h"				// QueryFrameList
#include "IPageItemLockFacade.h"		// IsAnyAncestorLocked - a group's, an anchor frame's, their layer's (written)
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISession.h"
#include "ISpread.h"
#include "ISpreadLayer.h"
#include "ITransformFacade.h"			// TransformItems / CanChangeItemsTransformValues - kesX / kesY written
#include "ITransformPanelPrefs.h"		// GetShowStrokeBounds - Dimensions Include Stroke Weight
#include "ITransformUpdateUtils.h"	// PasteboardZeroPoint - the rulers' zero point (kesX / kesY)
#include "IWorkspace.h"
#include "IKIDMCPUiReader.h"			// TransformReferencePosition - the panel's reference point is a window's (the UI half's)
#include "ErrorUtils.h"				// a facade's refusal left as the global error
#include "PersistUtils.h"				// GetUIDRef
#include "ScriptData.h"
#include "ScriptingID.h"				// kInvalidParameterError
#include "TextID.h"					// kInlineBoss
#include "TransformTypes.h"
#include "TransformUtils.h"			// InnerToPasteboardMatrix
#include "UIDList.h"
#include "Utils.h"

#include "KIDMCPItemSize.h"
#include "KIDMCPScriptingDefs.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

namespace
{
/* The spread the item stands on, found going up: through its parents, and for an item in text from the kInlineBoss it hangs from
   - whose hierarchy ends there (the guide, sol-02: "Some hierarchies, like those for an inline frame (kInlineBoss), return
   kInvalidUID") - on through the frame its anchor is composed into (IOwnedItem::GetFrameRef, the way KFC's AnchorLayerUID takes -
   measured there). An anchor in overset text is composed into no frame: kInvalidUID. (Placed until 2026-11-05, a bool.) */
UID SpreadOf(const UIDRef& item)
{
	IDataBase* const db = item.GetDataBase();
	UID up = item.GetUID();
	for (int32 steps = 0; db != nil && up != kInvalidUID && db->IsValidUID(up) && steps < 64; ++steps)
	{
		InterfacePtr<ISpread> spread(db, up, UseDefaultIID());
		if (spread != nil)
			return up;
		if (db->GetClass(up) == kInlineBoss)
		{
			InterfacePtr<IOwnedItem> owned(db, up, UseDefaultIID());
			const UIDRef anchorFrame = (owned != nil) ? owned->GetFrameRef() : UIDRef::gNull;
			if (anchorFrame.GetDataBase() != db || anchorFrame.GetUID() == kInvalidUID)
				return kInvalidUID;		// its anchor stands in overset text
			up = anchorFrame.GetUID();
			continue;
		}
		InterfacePtr<IHierarchy> hier(db, up, UseDefaultIID());
		up = (hier != nil) ? hier->GetParentUID() : kInvalidUID;
	}
	return kInvalidUID;
}

bool Placed(const UIDRef& item)
{
	return SpreadOf(item) != kInvalidUID;
}

/* Whether the item hangs in text - itself, or a group it is in, anchored there (a kInlineBoss on the way up). InDesign places such
   an item from its anchor each time the text composes: measured 2026-11-10 - an
   inline item's move was refused with 0x2C01 and InDesign's own alert, a custom-anchored one's took its anchor offsets and
   composed somewhere else, and a child of an inline group moved, then the group composed again and took it elsewhere. */
bool AnchoredInText(const UIDRef& item)
{
	IDataBase* const db = item.GetDataBase();
	UID up = item.GetUID();
	for (int32 steps = 0; db != nil && up != kInvalidUID && db->IsValidUID(up) && steps < 64; ++steps)
	{
		if (db->GetClass(up) == kInlineBoss)
			return true;
		InterfacePtr<ISpread> spread(db, up, UseDefaultIID());
		if (spread != nil)
			return false;
		InterfacePtr<IHierarchy> hier(db, up, UseDefaultIID());
		up = (hier != nil) ? hier->GetParentUID() : kInvalidUID;
	}
	return false;
}

/* InDesign's largest page side (the New Document dialog's limit, 15552 pt = 216 in): what an item standing nowhere - anchored in
   overset text, no pasteboard to measure by - may be resized to at most. */
const double kLargestSide = 15552.0;

/* Dimensions Include Stroke Weight (the Transform panel's menu) - ITransformPanelPrefs on the session's workspace; on when there
   is none to ask, as InDesign's default. */
bool StrokeIncluded()
{
	InterfacePtr<IWorkspace> workspace(GetExecutionContextSession()->QueryWorkspace());
	InterfacePtr<ITransformPanelPrefs> prefs(workspace, UseDefaultIID());
	return prefs == nil || prefs->GetShowStrokeBounds() == Geometry::OuterStrokeBounds();
}

PMReal Distance(const PMPoint& from, const PMPoint& to)
{
	const double dx = ::ToDouble(to.X() - from.X());
	const double dy = ::ToDouble(to.Y() - from.Y());
	return PMReal(std::sqrt(dx * dx + dy * dy));
}

/* The Transform panel's reference point for this item's document - a window's (the UI half's), top-left with none. */
int32 ReferencePosition(const UIDRef& item)
{
	int32 position = 0;		// top-left: the panel's own default, and the answer for a document with no window
	InterfacePtr<IKIDMCPUiReader> ui(GetExecutionContextSession(), UseDefaultIID());
	if (ui == nil || !ui->TransformReferencePosition(item.GetDataBase(), position))
		position = 0;
	return (position >= 0 && position <= 8) ? position : 0;
}

/* The reference point's place on the box, as fractions of its sides: the nine squares are thirds of nothing - halves. */
PMPoint ReferenceFraction(int32 position)
{
	return PMPoint(PMReal((position % 3) * 0.5), PMReal((position / 3) * 0.5));
}

/* The box W, H, X and Y are measured on - the item's own, its stroke's while Dimensions Include Stroke Weight is on. */
PMRect PanelBox(IGeometry* shape)
{
	return StrokeIncluded() ? shape->GetStrokeBoundingBox() : shape->GetPathBoundingBox();
}

/* A length a script wrote: a number in the script's units, or a measurement ("30mm") - ScriptData::GetUnit, the horizontal unit
   for a width or an X, the vertical one for a height or a Y. */
bool LengthWritten(IScriptRequestData* data, IScript* script, const ScriptID& property, bool vertical, PMReal& out, std::string& why)
{
	ScriptData value;
	if (data->ExtractRequestData(property, value) != kSuccess
		|| value.GetUnit(&out, vertical ? ScriptData::kYCoordinate : ScriptData::kXCoordinate, script, data->GetRequestContext()) != kSuccess
		|| !std::isfinite(::ToDouble(out)))
	{
		why = "give a length - a number in the script's units, or a measurement such as \"30mm\"";
		return false;
	}
	return true;
}

/* WHY THE TRANSFORM PANEL WOULD NOT CHANGE IT: its own lock (Object > Lock - ILockPosition folds a managed frame's in), its
   layer's, or an ancestor's - a group it is in, the frame its anchor stands in, their layer (IPageItemLockFacade::
   IsAnyAncestorLocked, "including the layer"). ITransformFacade moves an item on a locked layer without a word:
   asked here, before anything is written. Empty when nothing is locked. */
std::string LockedWhy(const UIDRef& item)
{
	InterfacePtr<ILockPosition> own(item, UseDefaultIID());
	if (own != nil && own->IsPageItemLocked(kFalse))
		return "it is locked (Object > Lock - pageItem.locked)";
	InterfacePtr<IHierarchy> hier(item, UseDefaultIID());
	Utils<ILayerUtils> layers;
	const UID layerUID = (hier != nil && layers.Exists()) ? layers->GetLayerUID(hier) : kInvalidUID;	// none for an item in text
	InterfacePtr<ISpreadLayer> layer((layerUID != kInvalidUID) ? item.GetDataBase() : nil, layerUID, UseDefaultIID());
	if (layer != nil && layer->IsLocked())
		return "its layer is locked";
	Utils<Facade::IPageItemLockFacade> lock;
	if (lock.Exists() && lock->IsAnyAncestorLocked(item) != kFalse)
		return "what it stands in is locked - a group it is in, the frame its anchor stands in, or their layer";
	return std::string();
}

/* BEYOND THE PASTEBOARD (KFC's BeyondPasteboard, KFCObjectSpecial.cpp): would one of these points stand more than a pasteboard
   beyond its spread's - the spread's bounds grown by their own width and height on each side? InDesign refuses a move that far
   only inside its command (TranslateBy 20000 pt refused), and its Scale dialog's
   warning, let past, took it down: asked here first. Not finite = beyond. No spread to measure by: not beyond.
   THE SPREAD'S BOUNDS TAKE IN WHAT STANDS ON IT (measured 2026-12-13: an empty A4 spread's are its pasteboard, -602 to 1792 across
    and -78 to 920 down; with an item 40000 pt wide on it they reached that far, and so did this limit): the limit is by the
    spread as it is now.
   @param margin how far past the spread's bounds, each way - below 0: the bounds' own width and height. */
bool Beyond(IDataBase* db, UID spread, const PMPoint* points, int32 count, double margin = -1.0)
{
	Utils<Facade::IGeometryFacade> geometry;
	if (db == nil || spread == kInvalidUID || !geometry.Exists())
		return false;
	const PMRect board = geometry->GetItemBounds(UIDRef(db, spread), Transform::PasteboardCoordinates(), Geometry::OuterStrokeBounds());
	const double w = (margin < 0.0) ? ::ToDouble(board.Width()) : margin, h = (margin < 0.0) ? ::ToDouble(board.Height()) : margin;
	for (int32 i = 0; i < count; ++i)
	{
		const double x = ::ToDouble(points[i].X()), y = ::ToDouble(points[i].Y());
		if (!std::isfinite(x) || !std::isfinite(y) || x < ::ToDouble(board.Left()) - w || x > ::ToDouble(board.Right()) + w
			|| y < ::ToDouble(board.Top()) - h || y > ::ToDouble(board.Bottom()) + h)
			return true;
	}
	return false;
}

/* WHOLLY OFF THE PASTEBOARD: would the box these corners make no longer meet the spread's bounds? ITransformFacade refuses that
   move with 0x2C01 ("This value would cause one or more objects to leave the pasteboard") - measured 2026-11-10: a rectangle moved
   to 1 pt short of the spread's right edge went, 2 pt past it was refused. Asked first, to say so in words. */
bool OffPasteboard(IDataBase* db, UID spread, const PMPoint* points, int32 count)
{
	Utils<Facade::IGeometryFacade> geometry;
	if (db == nil || spread == kInvalidUID || !geometry.Exists() || count <= 0)
		return false;
	const PMRect board = geometry->GetItemBounds(UIDRef(db, spread), Transform::PasteboardCoordinates(), Geometry::OuterStrokeBounds());
	PMReal left = points[0].X(), right = points[0].X(), top = points[0].Y(), bottom = points[0].Y();
	for (int32 i = 1; i < count; ++i)
	{
		left = std::min(left, points[i].X());
		right = std::max(right, points[i].X());
		top = std::min(top, points[i].Y());
		bottom = std::max(bottom, points[i].Y());
	}
	return right < board.Left() || left > board.Right() || bottom < board.Top() || top > board.Bottom();
}

/* A facade's answer: its error, or a global one it left (none stood before - the callers ask first). */
ErrorCode Outcome(ErrorCode err)
{
	return (err == kSuccess) ? ErrorUtils::PMGetGlobalErrorCode() : err;
}

/* InDesign's transform errors in words (docs/references/error_codes.html) - 0x2C01, 0x2C02 and 0x2C05 answered when measured
   2026-11-10 (a move wholly off the pasteboard; a 1 pt width for a box with a 1 pt stroke; a level line's height), 0x2C03 its
   neighbour. */
std::string ErrorWords(ErrorCode err)
{
	switch (err)
	{
		case 0x2C01:	return "it would leave the pasteboard (InDesign's error 0x2C01)";
		case 0x2C02:	return "it would be too small - with Dimensions Include Stroke Weight on, the size holds the stroke too (InDesign's error 0x2C02)";
		case 0x2C03:	return "it would be too large (InDesign's error 0x2C03)";
		case 0x2C05:	return "InDesign does not take that size (its error 0x2C05)";
		default:		return "InDesign's error " + std::to_string(err);
	}
}

/* A length for a refusal's words: three decimals - and a number out of all measure as 1e+300, not as its three hundred digits. */
std::string Points(const PMReal& v)
{
	const double points = ::ToDouble(v);
	std::ostringstream o;
	if (std::fabs(points) >= 1.0e7)
		o << std::setprecision(6) << points << " pt";
	else
		o << std::fixed << std::setprecision(3) << points << " pt";
	return o.str();
}
}	// anonymous namespace


bool KIDMCPItemSize::Measure(const UIDRef& item, PMReal& width, PMReal& height, std::string& why)
{
	InterfacePtr<IGeometry> shape(item, UseDefaultIID());
	if (shape == nil)
	{
		why = "kesWidth and kesHeight are read of a page item (a frame, a shape, a line, a group, a graphic in a frame)";
		return false;
	}
	if (Placed(item))
	{
		Utils<Facade::IGeometryFacade> geometry;
		if (geometry.Exists())
		{
			K2Vector<PMReal> widths, heights;
			bool32 hasWidth = kFalse, hasHeight = kFalse;
			geometry->GetItemsDimensions(UIDList(item), Transform::InnerCoordinates(), Geometry::PreferredBoundsKind(), Transform::PasteboardCoordinates(),
										 &widths, &heights, &hasWidth, &hasHeight);
			if (!widths.empty() && !heights.empty())
			{
				width = widths[0];
				height = heights[0];
				return true;
			}
		}
	}
	// In overset text (or nothing from the facade): the same rule from the item's own box - the stroke's or the path's, as the
	// setting says - and its matrices up to what it hangs from: what resolve() measures for it (the oracle of suite itemsize).
	const PMRect box = PanelBox(shape);
	const PMMatrix toPasteboard = ::InnerToPasteboardMatrix(shape);
	PMPoint topLeft(box.Left(), box.Top());
	PMPoint topRight(box.Right(), box.Top());
	PMPoint bottomLeft(box.Left(), box.Bottom());
	toPasteboard.Transform(&topLeft);
	toPasteboard.Transform(&topRight);
	toPasteboard.Transform(&bottomLeft);
	width = Distance(topLeft, topRight);
	height = Distance(topLeft, bottomLeft);
	return true;
}


ErrorCode KIDMCPItemSize::Get(IScriptRequestData* data, IScript* script, bool height, std::string& why)
{
	PMReal w = 0, h = 0;
	if (!Measure(::GetUIDRef(script), w, h, why))
		return kFailure;
	ScriptData out;
	out.SetUnit(height ? h : w, height ? ScriptData::kYCoordinate : ScriptData::kXCoordinate, script, data->GetRequestContext());
	data->AppendReturnData(script, ScriptID(height ? p_KIDMCPHeight : p_KIDMCPWidth), out);
	return kSuccess;
}


void KIDMCPItemSize::ComposeAnchor(const UIDRef& item)
{
	IDataBase* const db = item.GetDataBase();
	// The anchors on the way up (SpreadOf's walk), then each one's text composed, the outermost first: it places the frame the
	// next one is composed in. An anchor not composed yet may not know its frame, so the way is walked again afterwards - a few
	// rounds at the most, and one walk that finds nothing for an item that is not in text.
	// (Composing marks a document modified: one that was not is left as it was - this is called by readings.)
	IDataBase::SaveRestoreModifiedState keepClean(db);
	size_t composed = 0;
	for (int32 round = 0; round < 4; ++round)
	{
		std::vector<UID> anchors;
		UID up = item.GetUID();
		for (int32 steps = 0; db != nil && up != kInvalidUID && db->IsValidUID(up) && steps < 64; ++steps)
		{
			InterfacePtr<ISpread> spread(db, up, UseDefaultIID());
			if (spread != nil)
				break;
			if (db->GetClass(up) == kInlineBoss)
			{
				anchors.push_back(up);
				InterfacePtr<IOwnedItem> owned(db, up, UseDefaultIID());
				const UIDRef anchorFrame = (owned != nil) ? owned->GetFrameRef() : UIDRef::gNull;
				if (anchorFrame.GetDataBase() != db || anchorFrame.GetUID() == kInvalidUID)
					break;
				up = anchorFrame.GetUID();
				continue;
			}
			InterfacePtr<IHierarchy> hier(db, up, UseDefaultIID());
			up = (hier != nil) ? hier->GetParentUID() : kInvalidUID;
		}
		if (anchors.empty() || (round > 0 && anchors.size() <= composed))
			break;
		for (size_t i = anchors.size(); i-- > 0;)
		{
			InterfacePtr<IOwnedItem> owned(db, anchors[i], UseDefaultIID());
			InterfacePtr<ITextModel> model((owned != nil) ? owned->QueryTextModel() : nil);
			const TextIndex at = (owned != nil) ? owned->GetTextIndex() : kInvalidTextIndex;
			if (model == nil || at < 0 || at >= model->TotalLength())
				continue;
			// THE OFFICIAL SHAPE (SnpTextModelHelper::QueryParcelContaining; the guide, sol-03 "Recomposing text"): the PARCEL
			//  LIST the position is displayed by - a table cell's or a footnote's as well as the frames' - composed as far as the
			//  position when it has damage. NOT IFrameListComposer::RecomposeThruTextIndex with this index: the frame list's
			//  index is the primary thread's alone, and a cell's handed to it has brought InDesign down (KCM; KFC's
			//  ComposeThrough says so). What the frame list may be asked without an index is all of its frames - asked first for an
			//  anchor outside the primary thread, since the frames place the table or the footnote its own parcels stand in.
			if (at >= model->GetPrimaryStoryThreadSpan())
			{
				InterfacePtr<IFrameList> frames(model->QueryFrameList());
				InterfacePtr<IFrameListComposer> all(frames, UseDefaultIID());
				// Both composers are asked whatever their lists say of their damage: inside an abortable step neither says any
				// after a frame was resized (KIDMCPMissingGlyphs.cpp, ReadWax).
				if (frames != nil && all != nil)
					all->RecomposeThruLastFrame();
			}
			InterfacePtr<ITextParcelList> parcels(model->QueryTextParcelList(at));
			if (parcels == nil)
				continue;		// displayed by no parcels (a note, deleted text)
			InterfacePtr<ITextParcelListComposer> composer(parcels, UseDefaultIID());
			if (composer != nil)
				composer->RecomposeThruTextIndex(at);
		}
		composed = anchors.size();
	}
}


bool KIDMCPItemSize::Locate(const UIDRef& item, int32 referencePosition, PMPoint& rulerPoint, std::string& why)
{
	ComposeAnchor(item);
	InterfacePtr<IGeometry> shape(item, UseDefaultIID());
	if (shape == nil)
	{
		why = "kesX and kesY are read of a page item (a frame, a shape, a line, a group, a graphic in a frame)";
		return false;
	}
	IDataBase* const db = item.GetDataBase();
	InterfacePtr<ISpread> spread(db, SpreadOf(item), UseDefaultIID());
	Utils<ITransformUpdateUtils> rulers;
	if (spread == nil || !rulers.Exists())
	{
		why = "this item stands nowhere - anchored in overset text, it has no place for the Transform panel's X and Y (its kesWidth and kesHeight answer)";
		return false;
	}
	// The reference point on the box W and H measure.
	const PMRect box = PanelBox(shape);
	const PMPoint at = ReferenceFraction((referencePosition >= 0 && referencePosition <= 8) ? referencePosition : 0);
	PMPoint point(box.Left() + box.Width() * at.X(), box.Top() + box.Height() * at.Y());
	::InnerToPasteboardMatrix(shape).Transform(&point);
	const PBPMPoint zero = rulers->PasteboardZeroPoint(spread, PBPMPoint(point.X(), point.Y()));
	rulerPoint = PMPoint(point.X() - zero.X(), point.Y() - zero.Y());
	return true;
}


bool KIDMCPItemSize::RulersZero(const UIDRef& item, PMPoint& zero, std::string& why)
{
	ComposeAnchor(item);
	InterfacePtr<IGeometry> shape(item, UseDefaultIID());
	if (shape == nil)
	{
		why = "this is no page item - it has no place for the rulers to measure";
		return false;
	}
	const PMRect box = shape->GetPathBoundingBox();
	PMPoint point(box.Left(), box.Top());
	::InnerToPasteboardMatrix(shape).Transform(&point);
	return RulersZeroAt(item, point, zero, why);
}


bool KIDMCPItemSize::RulersZeroAt(const UIDRef& item, const PMPoint& point, PMPoint& zero, std::string& why)
{
	InterfacePtr<ISpread> spread(item.GetDataBase(), SpreadOf(item), UseDefaultIID());
	Utils<ITransformUpdateUtils> rulers;
	if (spread == nil || !rulers.Exists())
	{
		why = "this item stands nowhere - anchored in overset text, it has no place for the rulers to measure";
		return false;
	}
	const PBPMPoint at = rulers->PasteboardZeroPoint(spread, PBPMPoint(point.X(), point.Y()));
	zero = PMPoint(at.X(), at.Y());
	return true;
}


ErrorCode KIDMCPItemSize::GetXY(IScriptRequestData* data, IScript* script, bool y, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	PMPoint point;
	if (!Locate(item, ReferencePosition(item), point, why))
		return kFailure;
	ScriptData out;
	out.SetUnit(y ? point.Y() : point.X(), y ? ScriptData::kYCoordinate : ScriptData::kXCoordinate, script, data->GetRequestContext());
	data->AppendReturnData(script, ScriptID(y ? p_KIDMCPY : p_KIDMCPX), out);
	return kSuccess;
}


ErrorCode KIDMCPItemSize::Set(IScriptRequestData* data, IScript* script, bool height, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	const char* const side = height ? "height" : "width";
	PMReal want = 0;
	if (!LengthWritten(data, script, ScriptID(height ? p_KIDMCPHeight : p_KIDMCPWidth), height, want, why))
		return kInvalidParameterError;
	InterfacePtr<IGeometry> shape(item, UseDefaultIID());
	PMReal w = 0, h = 0;
	if (shape == nil || !Measure(item, w, h, why))
	{
		why = "kesWidth and kesHeight are a page item's (a frame, a shape, a line, a group, a graphic in a frame)";
		return kFailure;
	}
	if (::ToDouble(want) <= 0.0)
	{
		why = std::string("a ") + side + " is more than 0";
		return kInvalidParameterError;
	}
	// LOCKED FIRST: the facade's CanChangeItemsWidth is false for a locked item too (measured 2026-11-10), and the reason said is
	//  the lock's.
	const std::string locked = LockedWhy(item);
	if (!locked.empty())
	{
		why = locked + " - the Transform panel does not change it either";
		return kFailure;
	}
	Utils<Facade::IGeometryFacade> geometry;
	const UIDList items(item);
	if (!geometry.Exists())
	{
		why = "InDesign's geometry facade could not be had";
		return kFailure;
	}
	// A level line's height: CanChangeItemsHeight false - and ResizeItems asked anyway answers 0x2C05 ("Requested value is not a
	// legal dimension") with InDesign's own alert (measured 2026-11-10), which would stop the script. Asked first.
	if ((height ? geometry->CanChangeItemsHeight(items, Transform::InnerCoordinates()) : geometry->CanChangeItemsWidth(items, Transform::InnerCoordinates())) == kFalse)
	{
		why = std::string("InDesign does not change this item's ") + side + " (a level line has no height to give, a standing one no width)";
		return kFailure;
	}
	const PMReal now = height ? h : w;
	if (::ToDouble(now) <= 0.0)
	{
		why = std::string("it has no ") + side + " to change";
		return kFailure;
	}

	// The box's corners after, its reference point standing still: the box W and H measure, its side scaled by want / now on
	// its own axis - for the pasteboard's limit, before anything is written.
	const PMPoint at = ReferenceFraction(ReferencePosition(item));
	const PMRect box = PanelBox(shape);
	const PMPoint ref(box.Left() + box.Width() * at.X(), box.Top() + box.Height() * at.Y());
	const PMReal k = want / now;
	PMPoint corners[4] = { PMPoint(box.Left(), box.Top()), PMPoint(box.Right(), box.Top()), PMPoint(box.Right(), box.Bottom()),
						   PMPoint(box.Left(), box.Bottom()) };
	const PMMatrix toPasteboard = ::InnerToPasteboardMatrix(shape);
	for (int32 i = 0; i < 4; ++i)
	{
		if (height)
			corners[i].Y(ref.Y() + (corners[i].Y() - ref.Y()) * k);
		else
			corners[i].X(ref.X() + (corners[i].X() - ref.X()) * k);
		toPasteboard.Transform(&corners[i]);
	}
	// THE LIMIT: a box reaching more than a pasteboard past its spread's (Beyond - InDesign's own facade took 5000 pt from a page
	//  without a word, measured 2026-11-10; a value out of all measure is what is kept out). An item standing nowhere - anchored in
	//  overset text, which ResizeItems resizes all the same (measured: 41 x 21 to 60 x 30) - has no pasteboard: InDesign's largest
	//  page side then.
	const UID spread = SpreadOf(item);
	if (spread != kInvalidUID ? Beyond(item.GetDataBase(), spread, corners, 4) : (::ToDouble(want) > kLargestSide))
	{
		why = std::string("a ") + side + " of " + Points(want) + (spread != kInvalidUID ? " would take it beyond the pasteboard"
			: " is past InDesign's largest page side (15552 pt), and this item stands in overset text") + " - left as it is";
		return kFailure;
	}

	// The panel's own way: the item's own bounds (InnerCoordinates - a turned item along its own sides), the box the panel
	// measures, about its reference point there, to the length given AS MEASURED ON THE PASTEBOARD (ResizeTo's coordinate space -
	// the same space GetItemsDimensions measures in above), the other side kept.
	// NOTHING IS BEGUN UNDER A SET GLOBAL ERROR - a command processed under one ends in a protective shutdown (CmdUtils.h).
	if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
	{
		why = "InDesign has an error pending from something before this, so no command is run";
		return kFailure;
	}
	const Geometry::BoundsKind kind = StrokeIncluded() ? Geometry::OuterStrokeBounds() : Geometry::PathBounds();
	const Transform::TransformOrigin origin = Transform::BoundsLocation(Transform::InnerCoordinates(), kind, at);
	const Geometry::ResizeValue size = height
		? Geometry::ResizeTo(Geometry::KeepCurrentValue(), want, Transform::PasteboardCoordinates())
		: Geometry::ResizeTo(want, Geometry::KeepCurrentValue(), Transform::PasteboardCoordinates());
	const ErrorCode err = Outcome(geometry->ResizeItems(items, Transform::InnerCoordinates(), kind, origin, size));
	if (err != kSuccess)
	{
		why = "InDesign did not resize it - " + ErrorWords(err);
		return err;
	}
	// READ BACK - what a script reads next is what it wrote, or it is told.
	PMReal w2 = 0, h2 = 0;
	std::string unread;
	if (Measure(item, w2, h2, unread) && std::fabs(::ToDouble((height ? h2 : w2) - want)) > 0.01)
	{
		why = std::string("InDesign made its ") + side + " " + Points(height ? h2 : w2) + ", not " + Points(want);
		return kFailure;
	}
	return kSuccess;
}


ErrorCode KIDMCPItemSize::SetXY(IScriptRequestData* data, IScript* script, bool y, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	PMReal want = 0;
	if (!LengthWritten(data, script, ScriptID(y ? p_KIDMCPY : p_KIDMCPX), y, want, why))
		return kInvalidParameterError;
	// Where its reference point stands now, as kesX / kesY read it - the zero point that of the place it stands before the move.
	PMPoint now;
	if (!Locate(item, ReferencePosition(item), now, why))
		return kFailure;
	const PMReal delta = want - (y ? now.Y() : now.X());
	// ANCHORED IN TEXT: placed from its anchor each time its text composes - what was written would not stand (AnchoredInText).
	if (AnchoredInText(item))
	{
		why = "it is anchored in text (itself, or a group it is in) - InDesign places it from its anchor each time the text composes, so an X or Y written would not stand; set its anchoredObjectSettings";
		return kFailure;
	}
	const std::string locked = LockedWhy(item);
	if (!locked.empty())
	{
		why = locked + " - the Transform panel does not move it either";
		return kFailure;
	}
	Utils<Facade::ITransformFacade> transform;
	const UIDList items(item);
	if (!transform.Exists())
	{
		why = "InDesign's transform facade could not be had";
		return kFailure;
	}
	if (transform->CanChangeItemsTransformValues(items, Transform::PasteboardCoordinates(), y ? Transform::kTranslationYValue : Transform::kTranslationXValue) == kFalse)
	{
		why = std::string("InDesign does not move this item ") + (y ? "up or down" : "across");
		return kFailure;
	}
	if (::ToDouble(delta) == 0.0)
		return kSuccess;		// already there: no command, no undo step - and no limit to ask of where it already stands
	// The box's corners after the move - for the pasteboard's limits, before anything is written.
	InterfacePtr<IGeometry> shape(item, UseDefaultIID());
	const PMRect box = PanelBox(shape);
	PMPoint corners[4] = { PMPoint(box.Left(), box.Top()), PMPoint(box.Right(), box.Top()), PMPoint(box.Right(), box.Bottom()),
						   PMPoint(box.Left(), box.Bottom()) };
	const PMMatrix toPasteboard = ::InnerToPasteboardMatrix(shape);
	for (int32 i = 0; i < 4; ++i)
	{
		toPasteboard.Transform(&corners[i]);
		if (y)
			corners[i].Y(corners[i].Y() + delta);
		else
			corners[i].X(corners[i].X() + delta);
	}
	const UID spread = SpreadOf(item);
	if (OffPasteboard(item.GetDataBase(), spread, corners, 4) || Beyond(item.GetDataBase(), spread, corners, 4))
	{
		why = std::string(y ? "a Y" : "an X") + " of " + Points(want) + " would take it off the pasteboard - left as it is";
		return kFailure;
	}
	// NOTHING IS BEGUN UNDER A SET GLOBAL ERROR - a command processed under one ends in a protective shutdown (CmdUtils.h).
	if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
	{
		why = "InDesign has an error pending from something before this, so no command is run";
		return kFailure;
	}
	const ErrorCode err = Outcome(transform->TransformItems(items, Transform::PasteboardCoordinates(), Transform::CurrentOrigin(),
		y ? Transform::TranslateBy(PMReal(0), delta) : Transform::TranslateBy(delta, PMReal(0))));
	if (err != kSuccess)
	{
		why = "InDesign did not move it - " + ErrorWords(err);
		return err;
	}
	return kSuccess;
}

/* WhyLocked
   The lock test of this file's own writers (LockedWhy above), for the others that write to a page item.
*/
std::string KIDMCPItemSize::WhyLocked(const UIDRef& item)
{
	return LockedWhy(item);
}

/* HangsInText
   The anchor test of this file's own writers (AnchoredInText above), for the others that put a page item somewhere.
*/
bool KIDMCPItemSize::HangsInText(const UIDRef& item)
{
	return AnchoredInText(item);
}

/* StandsIn
   ComposeAnchor's walk: up through the parents, and from an anchor on through the frame it stands in.
*/
bool KIDMCPItemSize::StandsIn(const UIDRef& item, const UID& what)
{
	IDataBase* const db = item.GetDataBase();
	UID up = item.GetUID();
	for (int32 steps = 0; db != nil && what != kInvalidUID && up != kInvalidUID && db->IsValidUID(up) && steps < 64; ++steps)
	{
		if (up == what)
			return true;
		if (db->GetClass(up) == kInlineBoss)
		{
			InterfacePtr<IOwnedItem> owned(db, up, UseDefaultIID());
			const UIDRef anchorFrame = (owned != nil) ? owned->GetFrameRef() : UIDRef::gNull;
			up = (anchorFrame.GetDataBase() == db) ? anchorFrame.GetUID() : kInvalidUID;
			continue;
		}
		InterfacePtr<IHierarchy> hier(db, up, UseDefaultIID());
		up = (hier != nil) ? hier->GetParentUID() : kInvalidUID;
	}
	return false;
}

/* BeyondPasteboard
   The limit of this file's own writers (Beyond above), for the others that put a page item somewhere.
*/
bool KIDMCPItemSize::BeyondPasteboard(const UIDRef& item, const PMPoint* corners, int32 count)
{
	return Beyond(item.GetDataBase(), SpreadOf(item), corners, count);
}

/* PathOutOfMeasure
   The wider limit, for a path's own reach: InDesign's largest page side past the spread's bounds.
*/
bool KIDMCPItemSize::PathOutOfMeasure(const UIDRef& item, const PMPoint* corners, int32 count)
{
	double low[2] = { 0.0, 0.0 }, high[2] = { 0.0, 0.0 };
	for (int32 i = 0; i < count; ++i)
	{
		const double x = ::ToDouble(corners[i].X()), y = ::ToDouble(corners[i].Y());
		if (!std::isfinite(x) || !std::isfinite(y))
			return true;
		low[0] = (i == 0) ? x : std::min(low[0], x);
		low[1] = (i == 0) ? y : std::min(low[1], y);
		high[0] = (i == 0) ? x : std::max(high[0], x);
		high[1] = (i == 0) ? y : std::max(high[1], y);
	}
	const UID spread = SpreadOf(item);
	if (spread == kInvalidUID)
		return high[0] - low[0] > 2.0 * kLargestSide || high[1] - low[1] > 2.0 * kLargestSide;		// on no spread (in overset text): by its size
	return Beyond(item.GetDataBase(), spread, corners, count, kLargestSide);
}
