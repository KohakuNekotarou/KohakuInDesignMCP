//========================================================================================
//
//  KIDMCPInksAt.cpp - page.kesInksAt(point): see KIDMCPInksAt.h for why it is asked as it is and what was measured.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "AGMImageAccessor.h"
#include "ColorMgmtID.h"				// kCMSProofingEnabled
#include "IDataBase.h"					// SaveRestoreModifiedState
#include "IGeometry.h"
#include "IHierarchy.h"				// the page's spread - whose rulers measure an [x, y]
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IShape.h"						// kPreviewMode
#include "K2SmartPtr.h"					// K2::scoped_ptr
#include "PersistUtils.h"				// ::GetUIDRef
#include "ScriptData.h"
#include "ShuksanID.h"					// kMemoryFullError
#include "SnapshotUtilsEx.h"
#include "SpreadID.h"					// kPageBoss
#include "ISpread.h"
#include "ITransformUpdateUtils.h"		// PasteboardZeroPoint - the rulers' zero point on the pasteboard
#include "Utils.h"
#include "TransformUtils.h"

#include "KIDMCPInksAt.h"
#include "KIDMCPScriptingDefs.h"

#include <cmath>
#include <new>

namespace
{
// KCM's kKCMSampleDpi and kKCMSampleHalfPt (KCMConstants.h): a 2 pt square at 300 dpi (8 pixels a side), its middle one read.
const PMReal kDpi = 300.0;
const PMReal kHalfPt = 1.0;

/** A raster's 8 bits as a whole percent, rounded - KCM's KCMPct: 255 -> 100, 0 -> 0, 128 -> 50. */
int32 Percent(uint8 value)
{
	return (static_cast<int32>(value) * 100 + 127) / 255;
}

const char* const kGivePoint = "give the point as [x, y] where geometricBounds measures (the rulers' coordinates, in the script's units), or "
							   "[page, x, y] from that page's top-left with this page (app.kesPointer's or app.kesLastClick's answer as it is)";
}	// anonymous namespace


ErrorCode KIDMCPInksAt::At(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef page = ::GetUIDRef(script);
	IDataBase* const db = page.GetDataBase();
	InterfacePtr<IGeometry> pageGeometry(page, UseDefaultIID());
	if (db == nil || pageGeometry == nil || db->GetClass(page.GetUID()) != kPageBoss)
	{
		why = "kesInksAt is a page's (document.pages[n])";
		return kInvalidParameterError;
	}

	// The point: [x, y], or [page, x, y] (with app.kesPointer's item after it, or app.kesLastClick's item, how and keys - 2026-12-11 -
	//  not read) whose page is this one.
	ScriptData pointData;
	ScriptListData list;
	if (data->ExtractRequestData(p_KIDMCPItemPoint, pointData) != kSuccess || pointData.GetList(list) != kSuccess)
	{
		why = kGivePoint;
		return kInvalidParameterError;
	}
	size_t at = 0;
	if (list.size() >= 3 && list[0].GetType() == ScriptData::s_object
		&& (list.size() <= 4 || (list.size() == 6 && list[4].GetType() == ScriptData::s_string)))
	{
		InterfacePtr<IScript> given(list[0].QueryObject());
		if (given == nil || ::GetUIDRef(given) != page)
		{
			why = "in [page, x, y] the page is another one than this - call kesInksAt on that page";
			return kInvalidParameterError;
		}
		at = 1;
	}
	else if (list.size() != 2)
	{
		why = kGivePoint;
		return kInvalidParameterError;
	}
	PMReal xy[2] = { 0, 0 };
	// GetUnit TAKES Infinity FOR A NUMBER (NaN it refuses), and a point there took InDesign down: page.kesInksAt([Infinity, 5]) -
	//  an access violation under SnapshotUtilsEx's drawing (measured 2026-12-13). A point far off the page, 1e300 too, draws nothing.
	if (list[at].GetUnit(&xy[0], ScriptData::kXCoordinate, script, data->GetRequestContext()) != kSuccess
		|| list[at + 1].GetUnit(&xy[1], ScriptData::kYCoordinate, script, data->GetRequestContext()) != kSuccess
		|| !std::isfinite(::ToDouble(xy[0])) || !std::isfinite(::ToDouble(xy[1])))
	{
		why = "x and y are numbers in the document's units (app.scriptPreferences.measurementUnit, or the rulers'), or strings with a "
			  "unit (\"75mm\")";
		return kInvalidParameterError;
	}

	// [x, y] IS WHERE geometricBounds MEASURES (the rulers' coordinates): a script takes its point from an item's bounds, and the
	//  rulers' origin is the spread's by default - on the page of a facing spread away from its origin, a point taken as from the
	//  page's own top-left would be read a page off (found reading this again, 2026-11-07; suite catalogpicks inks-ruler-coordinates
	//  reads an item's middle from either page of the spread, the zero point moved). The rulers' zero point on the pasteboard is InDesign's own
	//  (ITransformUpdateUtils::PasteboardZeroPoint - KIDMCPTableWhere::RulerBox takes it the other way), asked near this page so that
	//  rulers per page answer for it. [page, x, y] is from that page's top-left - kesPointer's answer, as it is.
	PMRect box = pageGeometry->GetStrokeBoundingBox();
	::TransformInnerRectToPasteboard(pageGeometry, &box);
	PMPoint point(box.Left() + xy[0], box.Top() + xy[1]);
	if (at == 0)
	{
		InterfacePtr<IHierarchy> pageHier(page, UseDefaultIID());
		InterfacePtr<ISpread> spread(db, pageHier != nil ? pageHier->GetSpreadUID() : kInvalidUID, UseDefaultIID());
		Utils<ITransformUpdateUtils> rulers;
		if (spread == nil || !rulers.Exists())
		{
			why = "this page's spread, or InDesign's rulers, could not be had";
			return kFailure;
		}
		const PBPMPoint zero = rulers->PasteboardZeroPoint(spread, PBPMPoint((box.Left() + box.Right()) / 2, (box.Top() + box.Bottom()) / 2));
		point = PMPoint(zero.X() + xy[0], zero.Y() + xy[1]);
	}
	::TransformPasteboardPointToInner(pageGeometry, &point);
	::TransformInnerPointToSpread(pageGeometry, &point);

	// Rasterising can compose a story that waited, and composing marks the document modified: kept as it was on the way in.
	IDataBase::SaveRestoreModifiedState keepModified(db);
	const PMRect clip(point.X() - kHalfPt, point.Y() - kHalfPt, point.X() + kHalfPt, point.Y() + kHalfPt);
	// Snapshot first, accessor second: scoped_ptrs go down in reverse order, the accessor before the snapshot it came from.
	K2::scoped_ptr<SnapshotUtilsEx> snapshot(new (std::nothrow) SnapshotUtilsEx(clip, PMMatrix(), page, 1.0, 1.0, kDpi, 72.0, 0.0,
																				  SnapshotUtilsEx::kCsCMYK, kFalse, kTrue /*simulateOverprint*/));
	if (snapshot.get() == nil)
	{
		why = "no memory for the raster";
		return kMemoryFullError;
	}
	ErrorCode drew = kFailure;
	{
		VPAttrMap attributes;
		attributes[ClassID(kCMSProofingEnabled)] = 1.0;
		// kPreviewMode leaves out what does not print, the 8th argument whatever it says (measured); kFalse says it besides.
		drew = snapshot->Draw(IShape::kPreviewMode, kFalse /*proxies*/, 0.0 /*greeking off*/, kFalse /*no anti-aliasing*/,
							  SnapshotUtils::kXPHigh, nil, &attributes, kFalse /*non-printing items left out*/);
	}
	K2::scoped_ptr<AGMImageAccessor> pixels((drew == kSuccess) ? snapshot->CreateAGMImageAccessor() : nil);
	const uint8* base = (pixels.get() != nil) ? pixels->GetBaseAddr() : nil;
	if (base == nil)
	{
		why = "InDesign could not rasterise the page there";
		return (drew != kSuccess) ? drew : kFailure;
	}
	const Int32Rect bounds = pixels->GetBounds();
	const int32 width = bounds.right - bounds.left, height = bounds.bottom - bounds.top;
	const int32 rowBytes = static_cast<int32>(pixels->GetRowBytes());
	const int32 bytesPerPixel = static_cast<int32>(pixels->GetBitsPerPixel()) / 8;
	if (width <= 0 || height <= 0 || rowBytes <= 0 || bytesPerPixel < 4)
	{
		why = "InDesign's raster had no CMYK pixels";
		return kFailure;
	}
	const uint8* middle = base + static_cast<size_t>(height / 2) * rowBytes + static_cast<size_t>(width / 2) * bytesPerPixel;
	ScriptListData inks;
	for (int32 i = 0; i < 4; ++i)		// C, M, Y, K from offset 0 (KCM reads them so)
		inks.push_back(ScriptData(Percent(middle[i])));
	data->AppendReturnData(script, ScriptID(e_KIDMCPInksAt), ScriptData(inks));
	return kSuccess;
}

// End, KIDMCPInksAt.cpp.
