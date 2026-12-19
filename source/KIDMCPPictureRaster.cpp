//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a page item drawn into a raster, and what it draws over a place. See KIDMCPPictureRaster.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "AGMImageAccessor.h"			// the raster's pixels
#include "IDataBase.h"					// SaveRestoreModifiedState - drawing leaves a clean document clean
#include "IGeometry.h"
#include "IGlobalRecompose.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IShape.h"						// kPreviewMode
#include "K2SmartPtr.h"					// K2::scoped_ptr
#include "PersistUtils.h"				// ::GetUIDRef
#include "ScriptData.h"
#include "ScriptingID.h"				// kInvalidParameterError
#include "SnapshotUtilsEx.h"
#include "TransformUtils.h"				// InnerToPasteboardMatrix, InnerToSpreadMatrix

#include "KIDMCPItemSize.h"				// ComposeAnchor - a picture anchored in text stands where its text was last composed
#include "KIDMCPPictureRaster.h"
#include "KIDMCPFormulaPath.h"			// PointsPerUnit - what one of the rulers' units is in points
#include "KIDMCPScriptingDefs.h"

#include <algorithm>
#include <cmath>
#include <new>

namespace
{
const uint8 kDrawn = 13;		///< an alpha of a twentieth and more: the picture draws there
const size_t kMostPlaces = 100000;	///< of one kesColorsAt
}


KIDMCPPictureRaster::Seen::Seen()
	: fOn(false)
	, fDark(0.0)
	, fCover(0.0)
{
	for (int part = 0; part < 3; ++part)
		fShown[part] = fMean[part] = 255.0;
}


KIDMCPPictureRaster::Raster::Raster()
	: fWidth(0)
	, fHeight(0)
	, fLeft(0.0)
	, fTop(0.0)
	, fAcross(0.0)
	, fDown(0.0)
{
}


/* Draw
*/
ErrorCode KIDMCPPictureRaster::Raster::Draw(const UIDRef& picture, std::string& why, double most, double finest, const double* also)
{
	fPixels.clear();
	fWidth = fHeight = 0;
	InterfacePtr<IGeometry> geometry(picture, UseDefaultIID());
	if (geometry == nil)
	{
		why = "the picture is no page item";
		return kInvalidParameterError;
	}

	// Where the picture stands - in its own spread's coordinates, which are the raster's (a spread can stand turned on the
	// pasteboard: Rotate Spread View) - and how a place on the pasteboard is brought there.
	KIDMCPItemSize::ComposeAnchor(picture);
	const PMMatrix toPasteboard = ::InnerToPasteboardMatrix(geometry), innerToSpread = ::InnerToSpreadMatrix(geometry);
	if (!(std::fabs(::ToDouble(toPasteboard.Determinant())) > 1.0e-12))
	{
		why = "the picture has no size";
		return kInvalidParameterError;
	}
	fToSpread = toPasteboard.Inverse() * innerToSpread;
	PMRect area = geometry->GetStrokeBoundingBox(innerToSpread);
	if (also != nullptr)
	{
		// The box given as well, corner by corner into the spread's coordinates. (By hand: PMRect's Union leaves out a box of
		// no area, and a straight line with no stroke is one - the very path whose text stands off it.)
		double low[2] = { ::ToDouble(area.Left()), ::ToDouble(area.Top()) }, high[2] = { ::ToDouble(area.Right()), ::ToDouble(area.Bottom()) };
		for (int32 corner = 0; corner < 4; ++corner)
		{
			PMPoint at(also[(corner % 2 == 0) ? 0 : 2], also[(corner < 2) ? 1 : 3]);
			fToSpread.Transform(&at);
			low[0] = std::min(low[0], ::ToDouble(at.X()));
			low[1] = std::min(low[1], ::ToDouble(at.Y()));
			high[0] = std::max(high[0], ::ToDouble(at.X()));
			high[1] = std::max(high[1], ::ToDouble(at.Y()));
		}
		area = PMRect(PMReal(low[0]), PMReal(low[1]), PMReal(high[0]), PMReal(high[1]));
	}
	fLeft = ::ToDouble(area.Left());
	fTop = ::ToDouble(area.Top());
	fAcross = ::ToDouble(area.Right()) - fLeft;
	fDown = ::ToDouble(area.Bottom()) - fTop;
	if (!(fAcross > 0.01) || !(fDown > 0.01) || !(fAcross < 1.0e6) || !(fDown < 1.0e6))
	{
		why = "the picture has no size";		// ("inside": what is no number is refused too)
		return kInvalidParameterError;
	}

	// The picture drawn by itself, as it prints, into a small raster WITH ALPHA - where it draws nothing (the corners of a
	// star's box, a hole) nothing is read; drawn opaque those would be white. A place takes the mean over itself, and
	// smoothing makes a pixel the mean of what it covers.
	// THE AREA IS HANDED OVER, in the spread's coordinates (the clipping constructor): what the plain constructor takes as
	//  an item's bounds is said nowhere, and a place a pixel off is a colour off along every edge.
	// Its bytes are kept - [alpha, red, green, blue], the colours not multiplied by the alpha (measured 2026-11-10) - and the
	// raster let go before anything is changed.
	const double dpi = std::max(9.0, std::min(finest, most * 72.0 / std::max(fAcross, fDown)));
	K2::scoped_ptr<SnapshotUtilsEx> snapshot(new (std::nothrow) SnapshotUtilsEx(area, PMMatrix() /*the area is in the spread's coordinates*/, picture,
																				 1.0, 1.0, dpi, dpi, 0.0, SnapshotUtilsEx::kCsRGB, kTrue /*alpha*/));
	if (snapshot.get() == nil)
	{
		why = "no memory for the picture's raster";
		return kFailure;
	}
	ErrorCode drew = kFailure;
	{
		drew = snapshot->Draw(IShape::kPreviewMode, kFalse /*placed images by their proxies*/, 0.0 /*greeking off*/, kTrue /*anti-aliased*/,
							  SnapshotUtils::kXPHigh, nil, nil, kFalse /*non-printing items left out*/);
	}
	K2::scoped_ptr<AGMImageAccessor> raster((drew == kSuccess) ? snapshot->CreateAGMImageAccessor() : nil);
	const uint8* const base = (raster.get() != nil) ? raster->GetBaseAddr() : nil;
	if (base != nil)
	{
		const Int32Rect bounds = raster->GetBounds();
		// (GetRowBytes is a uint16: right while a row is under 65,536 bytes - four bytes a pixel, so while `most` is under
		//  16,384 pixels: kesInk asks for 3,000, the others for the 600 it is when left out)
		const int32 rowBytes = static_cast<int32>(raster->GetRowBytes()), bytes = static_cast<int32>(raster->GetBitsPerPixel()) / 8;
		const int32 width = bounds.right - bounds.left, height = bounds.bottom - bounds.top;
		if (width > 0 && height > 0 && (bytes == 4 || bytes == 3) && rowBytes >= width * bytes)		// (3: drawn opaque after all)
		{
			fPixels.resize(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);
			for (int32 y = 0; y < height; ++y)
			{
				const uint8* p = base + static_cast<size_t>(y) * static_cast<size_t>(rowBytes);
				uint8* q = &fPixels[static_cast<size_t>(y) * static_cast<size_t>(width) * 4];
				for (int32 x = 0; x < width; ++x, p += bytes, q += 4)
				{
					q[0] = (bytes == 4) ? p[0] : 255;
					q[1] = p[bytes - 3];
					q[2] = p[bytes - 2];
					q[3] = p[bytes - 1];
				}
			}
			fWidth = width;
			fHeight = height;
		}
	}
	if (fPixels.empty())
	{
		why = "InDesign could not draw the picture into a raster";
		return kFailure;
	}
	return kSuccess;
}


/* Parts
*/
void KIDMCPPictureRaster::Raster::Parts(double x, double y, double across, double down, double reach, double& fx, double& fy, double& rx, double& ry) const
{
	PMPoint middle(x, y), corner(x + reach * across, y + reach * down);
	fToSpread.Transform(&middle);
	fToSpread.Transform(&corner);
	fx = (::ToDouble(middle.X()) - fLeft) / fAcross;
	fy = (::ToDouble(middle.Y()) - fTop) / fDown;
	rx = std::fabs(::ToDouble(corner.X()) - ::ToDouble(middle.X())) / fAcross;
	ry = std::fabs(::ToDouble(corner.Y()) - ::ToDouble(middle.Y())) / fDown;
}


/* Over
*/
bool KIDMCPPictureRaster::Raster::Over(double fx, double fy, double rx, double ry, Seen& seen, int32 samples) const
{
	seen = Seen();
	if (fPixels.empty() || !(fx >= 0.0 && fx < 1.0 && fy >= 0.0 && fy < 1.0) || !(rx >= 0.0) || !(ry >= 0.0))		// ("inside": what is no number stands nowhere)
		return false;
	const int32 x0 = static_cast<int32>(std::max(0.0, fx - rx) * fWidth), x1 = std::min(fWidth - 1, static_cast<int32>(std::min(1.0, fx + rx) * fWidth));
	const int32 y0 = static_cast<int32>(std::max(0.0, fy - ry) * fHeight), y1 = std::min(fHeight - 1, static_cast<int32>(std::min(1.0, fy + ry) * fHeight));
	return Read(x0, x1, y0, y1, samples, nullptr, seen);
}


/* OverCorners
*/
bool KIDMCPPictureRaster::Raster::OverCorners(const double corners[8], Seen& seen, int32 samples) const
{
	seen = Seen();
	if (fPixels.empty())
		return false;
	// The corners in the raster's pixels; the place's middle decides, as Over's does, whether it stands on the box at all.
	double pixels[8] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 }, middle[2] = { 0.0, 0.0 };
	double low[2] = { 0.0, 0.0 }, high[2] = { 0.0, 0.0 };
	for (int32 c = 0; c < 4; ++c)
	{
		PMPoint at(corners[c * 2], corners[c * 2 + 1]);
		fToSpread.Transform(&at);
		const double px = (::ToDouble(at.X()) - fLeft) / fAcross * fWidth, py = (::ToDouble(at.Y()) - fTop) / fDown * fHeight;
		if (!std::isfinite(px) || !std::isfinite(py))
			return false;		// (what is no number stands nowhere)
		pixels[c * 2] = px;
		pixels[c * 2 + 1] = py;
		middle[0] += px / 4.0;
		middle[1] += py / 4.0;
		low[0] = (c == 0) ? px : std::min(low[0], px);
		low[1] = (c == 0) ? py : std::min(low[1], py);
		high[0] = (c == 0) ? px : std::max(high[0], px);
		high[1] = (c == 0) ? py : std::max(high[1], py);
	}
	if (!(middle[0] >= 0.0 && middle[0] < fWidth && middle[1] >= 0.0 && middle[1] < fHeight))
		return false;
	const int32 x0 = static_cast<int32>(std::max(0.0, low[0])), x1 = std::min(fWidth - 1, static_cast<int32>(std::min<double>(fWidth, high[0])));
	const int32 y0 = static_cast<int32>(std::max(0.0, low[1])), y1 = std::min(fHeight - 1, static_cast<int32>(std::min<double>(fHeight, high[1])));
	return Read(x0, x1, y0, y1, samples, pixels, seen);
}


/* Read
*/
bool KIDMCPPictureRaster::Raster::Read(int32 x0, int32 x1, int32 y0, int32 y1, int32 samples, const double* corners, Seen& seen) const
{
	const int32 each = std::max<int32>(1, samples);
	const int32 stepX = (x1 - x0) / each + 1, stepY = (y1 - y0) / each + 1;		// `samples` pixels each way at the most: a huge place is sampled
	int32 count = 0, drawn = 0, most = 0;
	double sum[3] = { 0.0, 0.0, 0.0 }, weight = 0.0, mean[3] = { 0.0, 0.0, 0.0 }, cover = 0.0;
	for (int32 y = y0; y <= y1; y += stepY)
		for (int32 x = x0; x <= x1; x += stepX)
		{
			if (corners != nullptr)
			{
				// Only the pixels whose middle lies inside the four corners (a ray to the right crosses the outline an odd
				// number of times): a slanted place's box holds its neighbours' corners as well.
				const double cx = x + 0.5, cy = y + 0.5;
				bool inside = false;
				for (int32 a = 0, b = 3; a < 4; b = a++)
				{
					const double ax = corners[a * 2], ay = corners[a * 2 + 1], bx = corners[b * 2], by = corners[b * 2 + 1];
					if ((ay > cy) != (by > cy) && cx < (bx - ax) * (cy - ay) / (by - ay) + ax)
						inside = !inside;
				}
				if (!inside)
					continue;
			}
			const uint8* const pixel = &fPixels[(static_cast<size_t>(y) * static_cast<size_t>(fWidth) + static_cast<size_t>(x)) * 4];
			const double alpha = static_cast<double>(pixel[0]) / 255.0;
			++count;
			cover += alpha;
			for (int32 part = 0; part < 3; ++part)
				mean[part] += static_cast<double>(pixel[1 + part]) * alpha + 255.0 * (1.0 - alpha);
			if (pixel[0] < kDrawn)
				continue;
			++drawn;
			weight += alpha;
			most = std::max<int32>(most, pixel[0]);
			for (int32 part = 0; part < 3; ++part)
				sum[part] += static_cast<double>(pixel[1 + part]) * alpha;
		}
	if (count == 0)
		return false;
	for (int32 part = 0; part < 3; ++part)
		seen.fMean[part] = mean[part] / count;
	seen.fCover = cover / count;
	seen.fDark = std::max(0.0, std::min(1.0, 1.0 - (0.299 * seen.fMean[0] + 0.587 * seen.fMean[1] + 0.114 * seen.fMean[2]) / 255.0));
	if (drawn > 0 && drawn * 2 >= count && weight > 0.0)
	{
		const double covered = static_cast<double>(most) / 255.0;
		seen.fOn = true;
		for (int32 part = 0; part < 3; ++part)
			seen.fShown[part] = sum[part] / weight * covered + 255.0 * (1.0 - covered);
	}
	return true;
}


/* ColorsAt
*/
ErrorCode KIDMCPPictureRaster::ColorsAt(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	IDataBase* const db = item.GetDataBase();
	InterfacePtr<IGeometry> geometry(item, UseDefaultIID());
	if (db == nil || geometry == nil)
	{
		why = "this is no page item";
		return kInvalidParameterError;
	}

	// The places: [x, y], a point, or [x, y, width, height], a box with x and y its middle - as the rulers give them.
	ScriptData given;
	ScriptListData list;
	if (data->ExtractRequestData(p_KIDMCPColorsPlaces, given) != kSuccess || given.GetType() != ScriptData::s_list || given.GetList(list) != kSuccess || list.empty())
	{
		why = "give the places as an array - [[x, y], ...], or [[x, y, width, height], ...] for a box round each (x and y its middle) - as the rulers give them";
		return kInvalidParameterError;
	}
	if (list.size() > kMostPlaces)
	{
		why = std::to_string(list.size()) + " places: " + std::to_string(kMostPlaces) + " at the most in one call";
		return kInvalidParameterError;
	}
	PMPoint zero;
	if (!KIDMCPItemSize::RulersZero(item, zero, why))
		return kFailure;
	const double ux = KIDMCPFormulaPath::PointsPerUnit(data, script, ScriptData::kXCoordinate), uy = KIDMCPFormulaPath::PointsPerUnit(data, script, ScriptData::kYCoordinate);
	std::vector<double> places(list.size() * 4, 0.0);		// x, y (on the pasteboard), width, height
	for (size_t k = 0; k < list.size(); ++k)
	{
		ScriptListData one;
		if (list[k].GetType() != ScriptData::s_list || list[k].GetList(one) != kSuccess || (one.size() != 2 && one.size() != 4))
		{
			why = "place " + std::to_string(k) + " is not [x, y] or [x, y, width, height]";
			return kInvalidParameterError;
		}
		for (size_t n = 0; n < one.size(); ++n)
		{
			// (a plain number is in the rulers' unit, worked out once for all the places; what comes with a unit of its own -
			//  "12mm" - is asked for itself)
			double length = 0.0;
			if (!KIDMCPFormulaPath::Points(one[n], (n % 2 == 0) ? ux : uy, (n % 2 == 0) ? ScriptData::kXCoordinate : ScriptData::kYCoordinate, data, script, length))
			{
				why = "place " + std::to_string(k) + " holds what is no number";
				return kInvalidParameterError;
			}
			places[k * 4 + n] = length;
		}
		places[k * 4] += ::ToDouble(zero.X());
		places[k * 4 + 1] += ::ToDouble(zero.Y());
	}

	// Composed first, as print and export compose first; drawing leaves a clean document clean.
	IDataBase::SaveRestoreModifiedState keepClean(db);
	{
		InterfacePtr<IGlobalRecompose> recompose(db, db->GetRootUID(), UseDefaultIID());
		if (recompose != nil)
			recompose->ForceRecompositionToComplete();
	}
	Raster raster;
	const ErrorCode drew = raster.Draw(item, why);
	if (drew != kSuccess)
		return drew;

	ScriptListData all;
	for (size_t k = 0; k < list.size(); ++k)
	{
		// (a point is read over a point's width each way: the pixel it stands on, and its neighbours' share of it)
		double fx = 0.0, fy = 0.0, rx = 0.0, ry = 0.0;
		raster.Parts(places[k * 4], places[k * 4 + 1], std::max(std::fabs(places[k * 4 + 2]), 1.0), std::max(std::fabs(places[k * 4 + 3]), 1.0), 0.5, fx, fy, rx, ry);
		Seen seen;
		raster.Over(fx, fy, rx, ry, seen);
		ScriptListData one;
		for (int part = 0; part < 3; ++part)
		{
			ScriptData value;
			value.SetPMReal(PMReal(std::floor(seen.fMean[part] * 100.0 + 0.5) / 100.0));
			one.push_back(value);
		}
		ScriptData cover, dark;
		cover.SetPMReal(PMReal(std::floor(seen.fCover * 1.0e4 + 0.5) / 1.0e4));
		dark.SetPMReal(PMReal(std::floor(seen.fDark * 1.0e4 + 0.5) / 1.0e4));
		one.push_back(cover);
		one.push_back(dark);
		all.push_back(ScriptData(one));
	}
	data->AppendReturnData(script, methodID, ScriptData(all));
	return kSuccess;
}

// End, KIDMCPPictureRaster.cpp.
