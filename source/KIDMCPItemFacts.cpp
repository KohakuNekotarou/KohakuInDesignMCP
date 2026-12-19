//========================================================================================
//
//  KIDMCPItemFacts.cpp - image.kesPixelWidth / kesPixelHeight / kesSpotChannels, pageItem.kesPathLength, pdf.kesHasTransparency /
//  kesSpotColors and document.kesGraphicFonts: see KIDMCPItemFacts.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IGeometry.h"
#include "IImageAttributes.h"		// kPMTagImageWidth / kPMTagImageHeight - an image's own pixels
#include "IPathGeometry.h"			// GetNumPaths / GetNumSegments / GetNthSegment
#include "IDataBase.h"
#include "IPDFAttributes.h"			// a placed PDF's facts, as InDesign read them when placing it
#include "IScript.h"
#include "IScriptRequestData.h"
#include "PathTypes.h"				// kLine / kCurve, kL
#include "PersistUtils.h"			// ::GetUIDRef
#include "PMPathPoint.h"
#include "ScriptData.h"
#include "ISwatchUtils.h"			// SwatchIsSpotColorSwatch
#include "ISwatchList.h"			// FindSwatch - the swatch of a spot channel's name
#include "IGraphicChannelInfo.h"	// a placed image's extra channels - image.kesSpotChannels (2026-11-08)
#include "IDocumentFontUsage.h"		// the fonts placed graphics use - document.kesGraphicFonts (2026-11-18)
#include "IColorData.h"				// kPMCsCalCMYK / kPMCsCalRGB / kPMCsLab
#include "ScriptingDefs.h"			// en_CMYKcolor / en_RGBcolor / en_LABcolor, en_Nothing
#include "TransformUtils.h"			// InnerToPasteboardMatrix
#include "Utils.h"

#include "KIDMCPItemFacts.h"
#include "KIDMCPScriptingDefs.h"

#include <cmath>

namespace
{
struct P2
{
	double x, y;
};

P2 OnPasteboard(const PMMatrix& m, const PMPoint& p)
{
	PMPoint q(p);
	m.Transform(&q);
	P2 r = { ::ToDouble(q.X()), ::ToDouble(q.Y()) };
	return r;
}

/* A direction point as a Bezier control point: a kL anchor's are degenerate - the anchor itself (PathTypes.h: "Anchor point with
   both tangent degenerated"). */
PMPoint Control(const PMPathPoint& pt, bool right)
{
	if (pt.GetAnchorType() == kL)
		return pt.GetAnchorPoint();
	return right ? pt.GetRightDirPoint() : pt.GetLeftDirPoint();
}

/* The length of the cubic Bezier p0 p1 p2 p3: the integral of |B'(t)| over [0, 1], Gauss-Legendre with 16 points on each of 8
   equal parts. B'(t) = 3(1-t)^2 (p1-p0) + 6(1-t)t (p2-p1) + 3t^2 (p3-p2). */
double BezierLength(const P2& p0, const P2& p1, const P2& p2, const P2& p3)
{
	static const double node[8] = { 0.0950125098376374, 0.2816035507792589, 0.4580167776572274, 0.6178762444026438,
									0.7554044083550030, 0.8656312023878318, 0.9445750230732326, 0.9894009349916499 };
	static const double weight[8] = { 0.1894506104550685, 0.1826034150449236, 0.1691565193950025, 0.1495959888165767,
									  0.1246289712555339, 0.0951585116824928, 0.0622535239386479, 0.0271524594117541 };
	const int parts = 8;
	double total = 0;
	for (int k = 0; k < parts; ++k)
	{
		const double a = double(k) / parts, b = double(k + 1) / parts, half = (b - a) / 2, mid = (a + b) / 2;
		for (int i = 0; i < 8; ++i)
		{
			for (int sign = -1; sign <= 1; sign += 2)
			{
				const double t = mid + sign * half * node[i], u = 1 - t;
				const double dx = 3 * u * u * (p1.x - p0.x) + 6 * u * t * (p2.x - p1.x) + 3 * t * t * (p3.x - p2.x);
				const double dy = 3 * u * u * (p1.y - p0.y) + 6 * u * t * (p2.y - p1.y) + 3 * t * t * (p3.y - p2.y);
				total += half * weight[i] * std::sqrt(dx * dx + dy * dy);
			}
		}
	}
	return total;
}
}	// anonymous namespace


bool KIDMCPItemFacts::PixelSize(const UIDRef& image, uint32& width, uint32& height, std::string& why)
{
	InterfacePtr<IImageAttributes> attrs(image, UseDefaultIID());
	if (attrs == nil)
	{
		why = "kesPixelWidth and kesPixelHeight are read of a placed image (rectangle.images[0], or graphics[0] when it is an Image)";
		return false;
	}
	width = 0;
	height = 0;
	if (!attrs->TagExists(IImageAttributes::kPMTagImageWidth) || !attrs->TagExists(IImageAttributes::kPMTagImageHeight))
	{
		why = "this image does not say its pixels (its importer left them out)";
		return false;
	}
	attrs->GetTag(IImageAttributes::kPMTagImageWidth, &width);
	attrs->GetTag(IImageAttributes::kPMTagImageHeight, &height);
	return true;
}


bool KIDMCPItemFacts::PathLength(const UIDRef& item, PMReal& length, std::string& why)
{
	InterfacePtr<IPathGeometry> paths(item, UseDefaultIID());
	InterfacePtr<IGeometry> shape(item, UseDefaultIID());
	// A GROUP HAS AN IPathGeometry WITH NO PATH IN IT (measured 2026-11-05: 0 for a group of two rectangles of 180 and 120) - 0 would
	//  read as an answer, so no path is refused like no geometry.
	if (paths == nil || shape == nil || paths->GetNumPaths() == 0)
	{
		why = "kesPathLength is read of an item with a path of its own (a rectangle, an oval, a polygon, a line, a frame) - a group has none: ask its items";
		return false;
	}
	const PMMatrix toPasteboard = ::InnerToPasteboardMatrix(shape);
	double total = 0;
	for (int32 p = 0; p < paths->GetNumPaths(); ++p)
	{
		for (int32 s = 0; s < paths->GetNumSegments(p); ++s)
		{
			PMPathPointList ends;
			const PMPathSegmentType kind = paths->GetNthSegment(p, s, ends);
			if (kind == kNoSegment || ends.size() < 2)
				continue;
			const P2 a = OnPasteboard(toPasteboard, ends[0].GetAnchorPoint());
			const P2 b = OnPasteboard(toPasteboard, ends[1].GetAnchorPoint());
			if (kind == kLine)
				total += std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
			else
				total += BezierLength(a, OnPasteboard(toPasteboard, Control(ends[0], true)), OnPasteboard(toPasteboard, Control(ends[1], false)), b);
		}
	}
	length = PMReal(total);
	return true;
}


ErrorCode KIDMCPItemFacts::Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	ScriptData out;
	if (propID.Get() == p_KIDMCPHasTransparency || propID.Get() == p_KIDMCPSpotColors)
	{
		// pdf.kesHasTransparency / kesSpotColors (2026-11-07, capability catalogue B-217): what InDesign read of a placed PDF when
		// placing it. ONLY THESE TWO OF ITS FACTS (measured with a probe, a PDF/X-4 and a PDF/X-1a placed):
		// transparency was 1 and 0 as made and the spot colours were the ones in each - while GetProcessColorsUsed said cyan alone
		// (0x1) of PDFs drawing cyan, magenta and black, and GetContainsOverprint 0 of one with an overprinted black: InDesign does
		// not record what those two say, so they are not offered.
		InterfacePtr<IPDFAttributes> pdf(item, UseDefaultIID());
		if (pdf == nil)
		{
			why = "kesHasTransparency and kesSpotColors are a placed PDF's (rectangle.pdfs[0], or graphics[0] when it is a PDF)";
			return kInvalidParameterError;
		}
		if (propID.Get() == p_KIDMCPHasTransparency)
			out.SetBoolean(pdf->GetContainsTransparency() ? kTrue : kFalse);
		else
		{
			// The swatches InDesign added for the PDF's colours when placing it (spot colours - process ones get none).
			ScriptListData swatches;
			const UIDList* used = pdf->GetUsedColorUIDList();
			Utils<ISwatchUtils> swatchUtils;
			for (int32 i = 0; used != nil && i < used->Length(); ++i)
			{
				const UIDRef swatch = used->GetRef(i);
				IDataBase* const sdb = swatch.GetDataBase();
				if (sdb == nil || !sdb->IsValidUID(swatch.GetUID()))
					continue;		// a swatch the document no longer has - not opened
				if (swatchUtils && !swatchUtils->SwatchIsSpotColorSwatch(swatch))
					continue;
				InterfacePtr<IScript> object(swatch, UseDefaultIID());
				if (object != nil)
					swatches.push_back(ScriptData(object));
			}
			out = ScriptData(swatches);
		}
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	if (propID.Get() == p_KIDMCPSpotChannels)
	{
		// image.kesSpotChannels (2026-11-08, the capability catalogue: "a placed image's spot channels - how many, their names and
		// colours; the DOM has nothing"): IGraphicChannelInfo on the image item, what InDesign read of the file's extra channels
		// placing it (kImageItem carries it - the IID's one boss besides kImageBaseItem). Alpha channels are not spot channels.
		InterfacePtr<IGraphicChannelInfo> channels(item, UseDefaultIID());
		if (channels == nil)
		{
			why = "kesSpotChannels is a placed image's (rectangle.images[0], or graphics[0] when it is an image)";
			return kInvalidParameterError;
		}
		Utils<ISwatchUtils> swatchUtils;
		InterfacePtr<ISwatchList> swatches(swatchUtils ? swatchUtils->QuerySwatchList(item.GetDataBase()) : nil);
		ScriptListData list;
		for (int32 c = 0; c < channels->GetNumberChannels(); ++c)
		{
			if (channels->GetNthChannelType(c) != IGraphicChannelInfo::kPMSpotChannel)
				continue;
			ScriptListData one;
			PMString name = channels->GetNthChannelName(c);
			name.SetTranslatable(kFalse);
			ScriptData nameData;
			nameData.SetPMString(name);
			one.push_back(nameData);
			// THE COLOUR AS Color.space AND Color.colorValue SAY IT - CMYK and RGB as percents and 0-255, Lab as L, a, b (the
			//  channel's components are 0 to 1, Lab's L, a, b as they stand - measured 2026-11-08 with a PSD made for it,
			//  C0 M100 Y100 K0 read [0,100,100,0], Lab 55/-40/-15
			//  read [55,-40,-15], the solidities 0 and 40 as written).
			const int32 space = channels->GetNthChannelColorSpace(c);
			const ColorArray color = channels->GetNthChannelColorData(c);
			ScriptData spaceData;
			ScriptListData values;
			const double scale = (space == kPMCsCalCMYK) ? 100.0 : (space == kPMCsCalRGB) ? 255.0 : 1.0;
			if (space == kPMCsCalCMYK)
				spaceData.SetEnumeration(ScriptID(en_CMYKcolor));
			else if (space == kPMCsCalRGB)
				spaceData.SetEnumeration(ScriptID(en_RGBcolor));
			else if (space == kPMCsLab)
				spaceData.SetEnumeration(ScriptID(en_LABcolor));
			else
				spaceData.SetEnumeration(ScriptID(en_Nothing));		// a space the DOM's ColorSpace does not name
			for (size_t k = 0; k < color.size(); ++k)
			{
				ScriptData v;
				v.SetPMReal(PMReal(std::round(::ToDouble(color[k]) * scale * 1000.0) / 1000.0));
				values.push_back(v);
			}
			one.push_back(spaceData);
			one.push_back(ScriptData(values));
			// Solidity, as Photoshop's Spot Channel Options give it (0-100) - the channel's opacity.
			ScriptData solidity;
			solidity.SetInt32(channels->GetNthChannelOpacity(c));
			one.push_back(solidity);
			// The document's swatch of that name, when it has one - the plate the channel prints on is its name's.
			const UIDRef swatch = (swatches != nil) ? swatches->FindSwatch(name) : UIDRef(nil, kInvalidUID);
			InterfacePtr<IScript> swatchObject(swatch.GetDataBase() != nil && swatch.GetUID() != kInvalidUID ? swatch : UIDRef(nil, kInvalidUID),
											   UseDefaultIID());
			ScriptData swatchData;
			if (swatchObject != nil)
				swatchData.SetObject(swatchObject);
			else
				swatchData.SetEnumeration(ScriptID(en_Nothing));
			one.push_back(swatchData);
			list.push_back(ScriptData(one));
		}
		out = ScriptData(list);
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	if (propID.Get() == p_KIDMCPGraphicFonts)
	{
		// document.kesGraphicFonts (2026-11-18 - #5 of the sweep
		// of 11-09): the fonts the document's placed graphics use, as Find Font lists them - which a script cannot read (Font has no
		// graphic, and no word of being embedded). IDocumentFontUsage on the document, its list made again first, as
		// SnpInspectFontMgr.cpp does: [name, graphic, embedded, missing] each.
		// WHAT IT HOLDS (measured 2026-11-18, IFontNames
		//  on each placed graphic read in C++): the fonts a placed PDF or EPS names but does not carry (IFontNames' "needed") - a PDF
		//  InDesign made and an EPS with its fonts embedded as a subset recorded none, needed or supplied, so a graphic whose fonts
		//  are all in its file is not here. Suite graphicfonts' first live run placed InDesign's own PDF and read 0.
		InterfacePtr<IDocumentFontUsage> usage(script, UseDefaultIID());
		IDataBase* const db = item.GetDataBase();
		if (usage == nil || db == nil)
		{
			why = "kesGraphicFonts is a document's (app.activeDocument.kesGraphicFonts)";
			return kInvalidParameterError;
		}
		usage->UpdateFontList();
		ScriptListData list;
		const int32 count = usage->GetNumGraphicFonts();
		for (int32 i = 0; i < count; ++i)
		{
			ScriptListData one;
			PMString name = usage->GetNthGraphicFontString(i);
			name.SetTranslatable(kFalse);		// the font's name as InDesign shows it - a name, not a key
			ScriptData nameData;
			nameData.SetPMString(name);
			one.push_back(nameData);
			// The placed graphic - NothingEnum.NOTHING for one the document no longer has.
			const UID uid = usage->GetNthGraphicFontPageItemUID(i);
			InterfacePtr<IScript> graphic((uid != kInvalidUID && db->IsValidUID(uid)) ? UIDRef(db, uid) : UIDRef(nil, kInvalidUID),
										  UseDefaultIID());
			ScriptData graphicData;
			if (graphic != nil)
				graphicData.SetObject(graphic);
			else
				graphicData.SetEnumeration(ScriptID(en_Nothing));
			one.push_back(graphicData);
			ScriptData embedded, missing;
			embedded.SetBoolean(usage->GetNthGraphicFontEmbedded(i) ? kTrue : kFalse);
			missing.SetBoolean(usage->GetNthGraphicFontMissing(i) ? kTrue : kFalse);
			one.push_back(embedded);
			one.push_back(missing);
			list.push_back(ScriptData(one));
		}
		out = ScriptData(list);
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	if (propID.Get() == p_KIDMCPMissingFonts)
	{
		// document.kesMissingFonts (2026-12-18, a tryout: proof's fonts and sql's fonts table said none while a style named Myriad Pro
		// Semibold where only its Regular is installed - document.fonts listed Myriad Pro Regular, twice, in its place; the page
		// watch and preflight named it). Find Font's own list: IDocumentFontUsage on the document, made again first, as the page
		// watch reads it (KIDMCPPageWatch's ReadMissingFonts) - [name, style] each.
		InterfacePtr<IDocumentFontUsage> usage(script, UseDefaultIID());
		if (usage == nil)
		{
			why = "kesMissingFonts is a document's (app.activeDocument.kesMissingFonts)";
			return kInvalidParameterError;
		}
		usage->UpdateFontList();
		ScriptListData list;
		for (int32 i = 0; i < usage->GetNumMissingFonts(); ++i)
		{
			// The "family display name" is the font's whole name, its style in it (measured 2026-11-09, a probe:
			// family "Kohaku Imaginary Sans R", face "R").
			PMString name = usage->GetNthMissingFontString(i);
			PMString style = usage->GetNthMissingFontFaceString(i);
			name.SetTranslatable(kFalse);		// names, not keys
			style.SetTranslatable(kFalse);
			ScriptListData one;
			ScriptData nameData, styleData;
			nameData.SetPMString(name);
			styleData.SetPMString(style);
			one.push_back(nameData);
			one.push_back(styleData);
			list.push_back(ScriptData(one));
		}
		out = ScriptData(list);
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	if (propID.Get() == p_KIDMCPPathLength)
	{
		PMReal length = 0;
		if (!PathLength(item, length, why))
			return kFailure;
		out.SetUnit(length, ScriptData::kXCoordinate, script, data->GetRequestContext());
	}
	else
	{
		uint32 w = 0, h = 0;
		if (!PixelSize(item, w, h, why))
			return kFailure;
		out.SetInt32(static_cast<int32>(propID.Get() == p_KIDMCPPixelHeight ? h : w));
	}
	data->AppendReturnData(script, propID, out);
	return kSuccess;
}

// End, KIDMCPItemFacts.cpp.
