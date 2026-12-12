//========================================================================================
//
//  KIDMCPPixelHash.cpp - page.kesPixelHash / page.kesPixelHashGrid: see KIDMCPPixelHash.h for why and how it renders.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "AGMImageAccessor.h"
#include "ColorMgmtID.h"				// kCMSProofingEnabled
#include "IDataBase.h"					// SaveRestoreModifiedState
#include "IGeometry.h"
#include "IGlobalRecompose.h"		// ForceRecompositionToComplete - a page is drawn composed (Render)
#include "IHierarchy.h"				// the page's spread - whose rulers measure the bounds
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IShape.h"						// kPreviewMode
#include "ISpread.h"
#include "ITransformUpdateUtils.h"		// PasteboardZeroPoint - the rulers' zero point on the pasteboard
#include "K2SmartPtr.h"					// K2::scoped_ptr
#include "PersistUtils.h"				// ::GetUIDRef
#include "ScriptData.h"
#include "ShuksanID.h"					// kMemoryFullError
#include "SnapshotUtilsEx.h"
#include "SpreadID.h"					// kPageBoss
#include "TransformUtils.h"
#include "Utils.h"

#include "KIDMCPPixelHash.h"
#include "KIDMCPScriptingDefs.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <new>

namespace
{
const uint64 kFnvOffset = 14695981039346656037ULL;
const uint64 kFnvPrime = 1099511628211ULL;
const PMReal kDefaultDpi(72.0);
const PMReal kLeastDpi(36.0);
const PMReal kMostDpi(300.0);		// a page at 300 dpi is tens of megabytes of CMYK on this 8 GB machine: no finer
const int32 kDefaultTiles = 8;
const int32 kMostTiles = 64;
const double kMostPartSide = 15552.0;	// points: a page's part (bounds) is no wider or taller than the largest page (216 inches)

std::string Hex(uint64 h)
{
	char text[24] = { 0 };
	std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(h));
	return std::string(text);
}

ScriptData HashText(const std::string& s)
{
	PMString text;
	text.SetUTF8String(s);
	text.SetTranslatable(kFalse);
	ScriptData out;
	out.SetPMString(text);
	return out;
}

/** A page's own box in its spread's coordinates. */
PMRect PageInSpread(IGeometry* page)
{
	const PMRect inner = page->GetStrokeBoundingBox();
	PMPoint a(inner.Left(), inner.Top()), b(inner.Right(), inner.Bottom());
	::TransformInnerPointToSpread(page, &a);
	::TransformInnerPointToSpread(page, &b);
	return PMRect(std::min(a.X(), b.X()), std::min(a.Y(), b.Y()), std::max(a.X(), b.X()), std::max(a.Y(), b.Y()));
}

/** The area clip (in the page's spread's coordinates) rendered as page.kesInksAt renders it, cut into cols x rows tiles: each
	tile's FNV-1a hash, row by row, and the whole area's. */
bool Render(const UIDRef& page, const PMRect& clip, const PMReal& dpi, int32 cols, int32 rows, std::vector<uint64>& tiles,
			uint64& whole, ErrorCode& error, std::string& why)
{
	// Rendering can compose a story that waited, and composing marks the document modified: kept as it was on the way in.
	IDataBase::SaveRestoreModifiedState keepModified(page.GetDataBase());
	// COMPOSED FIRST (2026-11-07, measured with the Page Looks demo): a story that waits for composition is drawn as it waits - a
	//  new frame's text hashed alike twice, then 7 of 64 tiles differed once its frame list was composed, and none after a full
	//  document.recompose(). So a page was "changed" by its own composing. Print and export compose first; so does this - what is
	//  damaged only (KIDMCPDirtyWatch's WaitForComposition, the same call), which costs nothing on a page already composed.
	{
		IDataBase* const db = page.GetDataBase();
		InterfacePtr<IGlobalRecompose> recompose(db, (db != nil) ? db->GetRootUID() : kInvalidUID, UseDefaultIID());
		if (recompose != nil)
			recompose->ForceRecompositionToComplete();
	}
	// Snapshot first, accessor second: scoped_ptrs go down in reverse order, the accessor before the snapshot it came from.
	K2::scoped_ptr<SnapshotUtilsEx> snapshot(new (std::nothrow) SnapshotUtilsEx(clip, PMMatrix(), page, 1.0, 1.0, dpi, 72.0, 0.0,
																				  SnapshotUtilsEx::kCsCMYK, kFalse, kTrue /*simulateOverprint*/));
	if (snapshot.get() == nil)
	{
		why = "no memory for the raster - ask for a lower dpi or a smaller area";
		error = kMemoryFullError;
		return false;
	}
	ErrorCode drew = kFailure;
	{
		VPAttrMap attributes;
		attributes[ClassID(kCMSProofingEnabled)] = 1.0;
		drew = snapshot->Draw(IShape::kPreviewMode, kFalse /*proxies*/, 0.0 /*greeking off*/, kFalse /*no anti-aliasing*/,
							  SnapshotUtils::kXPHigh, nil, &attributes, kFalse /*non-printing items left out*/);
	}
	K2::scoped_ptr<AGMImageAccessor> pixels((drew == kSuccess) ? snapshot->CreateAGMImageAccessor() : nil);
	const uint8* base = (pixels.get() != nil) ? pixels->GetBaseAddr() : nil;
	if (base == nil)
	{
		why = "InDesign could not render the page there";
		error = (drew != kSuccess) ? drew : kFailure;
		return false;
	}
	const Int32Rect bounds = pixels->GetBounds();
	const int32 width = bounds.right - bounds.left, height = bounds.bottom - bounds.top;
	const int32 bytesPerPixel = static_cast<int32>(pixels->GetBitsPerPixel()) / 8;
	const size_t rowBytes = KIDMCPPixelHash::RowBytes(*pixels, width, bytesPerPixel);		// (not GetRowBytes as it is: a wide page's row is past its 16 bits)
	if (width <= 0 || height <= 0 || rowBytes == 0 || bytesPerPixel <= 0)
	{
		why = "InDesign's raster was empty";
		error = kFailure;
		return false;
	}
	tiles.assign(static_cast<size_t>(cols) * static_cast<size_t>(rows), kFnvOffset);
	whole = kFnvOffset;
	for (int32 y = 0; y < height; ++y)
	{
		const uint8* line = base + static_cast<size_t>(y) * rowBytes;
		const int32 r = static_cast<int32>((static_cast<int64>(y) * rows) / height);
		for (int32 c = 0; c < cols; ++c)
		{
			const int32 x0 = static_cast<int32>((static_cast<int64>(width) * c) / cols);
			const int32 x1 = static_cast<int32>((static_cast<int64>(width) * (c + 1)) / cols);
			uint64& h = tiles[static_cast<size_t>(r) * static_cast<size_t>(cols) + static_cast<size_t>(c)];
			for (const uint8* p = line + static_cast<size_t>(x0) * bytesPerPixel, *end = line + static_cast<size_t>(x1) * bytesPerPixel; p < end; ++p)
			{
				h ^= *p;
				h *= kFnvPrime;
			}
		}
		for (const uint8* p = line, *end = line + static_cast<size_t>(width) * bytesPerPixel; p < end; ++p)
		{
			whole ^= *p;
			whole *= kFnvPrime;
		}
	}
	return true;
}

/** [y1, x1, y2, x2] where geometricBounds measures (script units, the rulers' coordinates) into the page's spread's coordinates -
	the way page.kesInksAt takes its point. */
bool BoundsInSpread(IScriptRequestData* data, IScript* script, const ScriptData& given, const UIDRef& page, IGeometry* pageGeometry,
					PMRect& clip, std::string& why)
{
	ScriptListData list;
	if (given.GetList(list) != kSuccess || list.size() != 4)
	{
		why = "bounds is [y1, x1, y2, x2] where geometricBounds measures - an item's geometricBounds as it is";
		return false;
	}
	PMReal v[4];
	for (size_t i = 0; i < 4; ++i)
	{
		// GetUnit TAKES Infinity FOR A NUMBER (NaN it refuses): an area there took InDesign down inside the snapshot (measured
		//  2026-12-13, page.kesInksAt([Infinity, 5]) - an access violation under SnapshotUtilsEx's drawing).
		if (list[i].GetUnit(&v[i], (i % 2 == 0) ? ScriptData::kYCoordinate : ScriptData::kXCoordinate, script, data->GetRequestContext()) != kSuccess
			|| !std::isfinite(::ToDouble(v[i])))
		{
			why = "bounds' four are numbers in the script's units (app.scriptPreferences.measurementUnit, or the rulers'), or strings "
				  "with a unit (\"75mm\")";
			return false;
		}
	}
	PMRect box = pageGeometry->GetStrokeBoundingBox();
	::TransformInnerRectToPasteboard(pageGeometry, &box);
	InterfacePtr<IHierarchy> pageHier(page, UseDefaultIID());
	InterfacePtr<ISpread> spread(page.GetDataBase(), (pageHier != nil) ? pageHier->GetSpreadUID() : kInvalidUID, UseDefaultIID());
	Utils<ITransformUpdateUtils> rulers;
	if (spread == nil || !rulers.Exists())
	{
		why = "this page's spread, or InDesign's rulers, could not be had";
		return false;
	}
	const PBPMPoint zero = rulers->PasteboardZeroPoint(spread, PBPMPoint((box.Left() + box.Right()) / 2, (box.Top() + box.Bottom()) / 2));
	PMPoint a(zero.X() + v[1], zero.Y() + v[0]), b(zero.X() + v[3], zero.Y() + v[2]);
	::TransformPasteboardPointToInner(pageGeometry, &a);
	::TransformInnerPointToSpread(pageGeometry, &a);
	::TransformPasteboardPointToInner(pageGeometry, &b);
	::TransformInnerPointToSpread(pageGeometry, &b);
	clip = PMRect(std::min(a.X(), b.X()), std::min(a.Y(), b.Y()), std::max(a.X(), b.X()), std::max(a.Y(), b.Y()));
	if (!(clip.Width() > 0 && clip.Height() > 0))		// ("inside": what is no number is refused too)
	{
		why = "bounds has no area - [y1, x1, y2, x2] with y2 below y1 and x2 right of x1";
		return false;
	}
	// (a part as large as the largest page there is, and no larger: bounds of a billion points would be drawn - a TIFF in tiles,
	//  with no end)
	if (!(::ToDouble(clip.Width()) <= kMostPartSide && ::ToDouble(clip.Height()) <= kMostPartSide))
	{
		why = "bounds is a part of a page: 15552 points a side at the most, the largest page InDesign has";
		return false;
	}
	return true;
}

/** An optional whole number between least and most; def when it is not given. */
bool Whole(IScriptRequestData* data, const ScriptID& id, int32 least, int32 most, int32 def, int32& out, const char* what, std::string& why)
{
	out = def;
	ScriptData given;
	if (data->ExtractRequestData(id, given) != kSuccess)
		return true;
	if (given.GetInt32(&out) != kSuccess || out < least || out > most)
	{
		char text[160] = { 0 };
		std::snprintf(text, sizeof(text), "%s is a whole number from %d to %d", what, static_cast<int>(least), static_cast<int>(most));
		why = text;
		return false;
	}
	return true;
}
}	// anonymous namespace


ErrorCode KIDMCPPixelHash::Hash(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef page = ::GetUIDRef(script);
	IDataBase* const db = page.GetDataBase();
	InterfacePtr<IGeometry> pageGeometry(page, UseDefaultIID());
	if (db == nil || pageGeometry == nil || db->GetClass(page.GetUID()) != kPageBoss)
	{
		why = "kesPixelHash and kesPixelHashGrid are a page's (document.pages[n])";
		return kInvalidParameterError;
	}
	const bool grid = (methodID.Get() == e_KIDMCPPixelHashGrid);

	PMReal dpi = kDefaultDpi;
	{
		ScriptData given;
		if (data->ExtractRequestData(p_KIDMCPPixelDpi, given) == kSuccess)
		{
			if (given.GetPMReal(&dpi) != kSuccess || !(dpi >= kLeastDpi && dpi <= kMostDpi))		// ("inside": what is no number is neither under 36 nor over 300)
			{
				why = "dpi is a number from 36 to 300 (72 when it is left out)";
				return kInvalidParameterError;
			}
		}
	}
	int32 cols = 1, rows = 1;
	if (grid && (!Whole(data, p_KIDMCPGridCols, 1, kMostTiles, kDefaultTiles, cols, "cols", why)
				 || !Whole(data, p_KIDMCPGridRows, 1, kMostTiles, kDefaultTiles, rows, "rows", why)))
		return kInvalidParameterError;

	PMRect clip = PageInSpread(pageGeometry);
	if (!grid)
	{
		ScriptData given;
		if (data->ExtractRequestData(p_KIDMCPPixelBounds, given) == kSuccess && !BoundsInSpread(data, script, given, page, pageGeometry, clip, why))
			return kInvalidParameterError;
	}

	std::vector<uint64> tiles;
	uint64 whole = kFnvOffset;
	ErrorCode error = kSuccess;
	if (!Render(page, clip, dpi, cols, rows, tiles, whole, error, why))
		return error;
	if (grid)
	{
		ScriptListData list;
		for (size_t i = 0; i < tiles.size(); ++i)
			list.push_back(HashText(Hex(tiles[i])));
		data->AppendReturnData(script, methodID, ScriptData(list));
	}
	else
		data->AppendReturnData(script, methodID, HashText(Hex(whole)));
	return kSuccess;
}


bool KIDMCPPixelHash::PageTiles(const UIDRef& page, int32 cols, int32 rows, const PMReal& dpi, std::vector<uint64>& tiles, std::string& why)
{
	InterfacePtr<IGeometry> pageGeometry(page, UseDefaultIID());
	if (pageGeometry == nil || cols < 1 || rows < 1)
	{
		why = "not a page";
		return false;
	}
	uint64 whole = kFnvOffset;
	ErrorCode error = kSuccess;
	return Render(page, PageInSpread(pageGeometry), dpi, cols, rows, tiles, whole, error, why);
}


/* PageArea
*/
bool KIDMCPPixelHash::PageArea(IScriptRequestData* data, IScript* script, const ScriptData* given, const UIDRef& page, UID& spread,
							   PMRect& area, std::string& why)
{
	InterfacePtr<IGeometry> pageGeometry(page, UseDefaultIID());
	InterfacePtr<IHierarchy> pageHier(page, UseDefaultIID());
	IDataBase* const db = page.GetDataBase();
	if (pageGeometry == nil || pageHier == nil || db == nil || db->GetClass(page.GetUID()) != kPageBoss)
	{
		why = "an area is a page's - document.pages[n]";
		return false;
	}
	spread = pageHier->GetSpreadUID();
	area = PageInSpread(pageGeometry);
	if (given != nil && !BoundsInSpread(data, script, *given, page, pageGeometry, area, why))
		return false;
	return spread != kInvalidUID;
}


/* RowBytes
*/
size_t KIDMCPPixelHash::RowBytes(const AGMImageAccessor& pixels, int32 width, int32 bytes)
{
	size_t row = pixels.GetRowBytes();
	const size_t least = (width > 0 && bytes > 0) ? static_cast<size_t>(width) * static_cast<size_t>(bytes) : 0;
	while (row < least)
		row += 65536;
	return row;
}

// End, KIDMCPPixelHash.cpp.
