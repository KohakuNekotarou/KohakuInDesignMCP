//========================================================================================
//
//  KIDMCPImageExport.cpp - page / spread / pageItem .kesExportTIFF: see KIDMCPImageExport.h for what is drawn and how.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "ColorMgmtID.h"				// kCMSProofingEnabled
#include "EyeDropperToolID.h"			// kDoNotDrawPageFillAndStroke - the paper and the page's outline are not in the picture
#include "FileUtils.h"
#include "IDataBase.h"					// SaveRestoreModifiedState
#include "IDocument.h"
#include "IApplication.h"
#include "IDocumentList.h"			// is the recording's document open still?
#include "IGeometry.h"
#include "IGlobalRecompose.h"			// ForceRecompositionToComplete - a page is drawn composed
#include "IHierarchy.h"
#include "ILayoutUtils.h"				// PageType - which side of a page is its inside
#include "IPageItemVisibilityFacade.h"	// IsHidden - an item hidden by its own flag or a group's draws nothing
#include "IPageList.h"
#include "IPageSetupPrefs.h"			// GetBleedBoxPref - the document's bleed
#include "IPMStream.h"
#include "IScript.h"
#include "IScriptInfoManager.h"
#include "IScriptRequestData.h"
#include "IScriptUtils.h"
#include "IShape.h"						// kPreviewMode, GetPrintedBBox
#include "ISpread.h"
#include "K2SmartPtr.h"					// K2::scoped_ptr
#include "PersistUtils.h"				// ::GetUIDRef
#include "PNGFilterID.h"				// kPNGExportPreferenceObjectScriptElement - whose names the options carry
#include "ScriptData.h"
#include "ScriptInfo.h"
#include "ScriptingDefs.h"				// en_RGBcolor, en_UIGray - PNGColorSpaceEnum's two
#include "ShuksanID.h"					// kMemoryFullError
#include "SnapshotUtilsEx.h"
#include "SpreadID.h"					// kPageBoss
#include "StreamUtil.h"
#include "TransformUtils.h"
#include "Utils.h"

#include "AGMImageAccessor.h"			// the snapshot's pixels - what a WebP is encoded from

#include "KIDMCPEnumWords.h"				// AsWord - an export colour space's members as the colour space's words
#include "KIDMCPImageExport.h"
#include "KIDMCPPixelHash.h"			// PageArea - a page's own box in its spread's coordinates
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPWebP.h"					// Encode - libwebp, in its one place
#include "KIDMCPWriteSafely.h"			// MakeBeside / PutInPlace / WriteWhole - a file written beside, then put in place

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <new>
#include <thread>

#include <windows.h>					// DeleteFileW - a file half written is taken away

namespace
{
const PMReal kDefaultDpi(72.0);
const PMReal kLeastDpi(1.0);
const PMReal kMostDpi(2400.0);			// a PNG export's own range (Export PNG's Resolution field)
// PNGColorSpaceEnum's two enumerators are ScriptingDefs.h's en_RGBcolor ('cRGB') and en_UIGray ('iGry') - read on InDesign
// 21.0.2 as 1666336578 and 1766290041. (Typed here by hand at first, the second with one letter in the wrong case: GRAY given
// in the options was refused as "neither".)
const uint32 kPngColorSpaceRGB = en_RGBcolor;
const uint32 kPngColorSpaceGray = en_UIGray;
const int32 kWebPMostEdge = KIDMCPWebP::kMostSide;		// the format holds no wider or taller picture
const int32 kDefaultQuality = 80;
const double kMostPartSide = 15552.0;					// points: a page's part (bounds) is no wider or taller than the largest page (216 inches)
const double kMostFramePixels = 4096.0 * 4096.0;		// of a recording's frame: libwebp keeps several frames' pixels, four bytes each, while it encodes

/** What an export is drawn with: the names of app.pngExportPreferences that apply, the colour space, and a WebP's own two. */
struct Options
{
	PMReal fDpi;
	bool fAntiAlias;
	bool fBleeds;
	bool fOverprint;
	bool fTransparent;
	SnapshotUtilsEx::SSColorSpaceFamily fSpace;
	int32 fQuality;
	bool fLossless;

	Options() : fDpi(kDefaultDpi), fAntiAlias(true), fBleeds(false), fOverprint(false), fTransparent(false), fSpace(SnapshotUtilsEx::kCsRGB),
				fQuality(kDefaultQuality), fLossless(false) {}
};

std::string U8(const PMString& s)
{
	return std::string(s.GetUTF8String().c_str());
}

std::string Lower(std::string s)
{
	for (size_t i = 0; i < s.size(); ++i)
		s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
	return s;
}

bool Flag(const ScriptData& value, bool& out, const std::string& name, std::string& why)
{
	bool16 b = kFalse;
	if (value.GetBoolean(&b) != kSuccess)
	{
		why = name + " is true or false";
		return false;
	}
	out = (b != kFalse);
	return true;
}

/** The options record, its keys read by the names app.pngExportPreferences gives them in the calling script's DOM. A name
	that is a PNG file's own passes unread; the object's parent, which .properties carries, too. */
bool ReadRecord(IScriptRequestData* data, const ScriptData& given, Options& o, std::string& why)
{
	ScriptRecordData record;
	if (given.GetRecord(record) != kSuccess)
	{
		why = "options is an object with names of app.pngExportPreferences - { exportResolution: 300, transparentBackground: true }";
		return false;
	}
	Utils<IScriptUtils> utils;
	InterfacePtr<IScriptInfoManager> info(utils.Exists() ? utils->QueryScriptInfoManager(data->GetRequestContext()) : nil);
	const ScriptInfo::ObjectScriptElement* const png = (info != nil) ? info->FindObject(ScriptElementID(kPNGExportPreferenceObjectScriptElement)) : nil;
	if (png == nil)
	{
		why = "InDesign's PNG export preferences, whose names the options carry, are not in this script's DOM";
		return false;
	}
	for (ScriptRecordData::const_iterator it = record.begin(); it != record.end(); ++it)
	{
		const ScriptInfo::PropertyProviderPacket* const packet = png->FindProperty(it->Key());
		const ScriptInfo::PropertyScriptElement* const property = (packet != nil) ? packet->Element() : nil;
		if (property == nil)
		{
			// (Never met from ExtendScript: InDesign drops a name the preferences do not have when it makes the record -
			//  measured 2026-11-10, { bogus: 1 } wrote its file with this refusal in place. Kept for a client that sends one.)
			why = "options has a name that app.pngExportPreferences does not have";
			return false;
		}
		const std::string name = U8(property->GetFormattedName(data->GetRequestContext(), kPropertyElement));
		const ScriptData& value = it->Value();
		if (name == "exportResolution")
		{
			PMReal dpi(0.0);
			// ASKED AS "INSIDE", NOT AS "NOT OUTSIDE": NaN is neither under 1 nor over 2400. Let through, it reached the
			//  snapshot - an access violation inside SnapshotUtilsEx::Draw (2026-11-10, { exportResolution: NaN }).
			if (value.GetPMReal(&dpi) != kSuccess || !(dpi >= kLeastDpi && dpi <= kMostDpi))
			{
				why = "exportResolution is a number from 1 to 2400 (dots per inch; 72 when it is left out)";
				return false;
			}
			o.fDpi = dpi;
		}
		else if (name == "antiAlias")
		{
			if (!Flag(value, o.fAntiAlias, name, why))
				return false;
		}
		else if (name == "useDocumentBleeds")
		{
			if (!Flag(value, o.fBleeds, name, why))
				return false;
		}
		else if (name == "simulateOverprint")
		{
			if (!Flag(value, o.fOverprint, name, why))
				return false;
		}
		else if (name == "transparentBackground")
		{
			if (!Flag(value, o.fTransparent, name, why))
				return false;
		}
		else if (name == "pngColorSpace")
		{
			ScriptID space;
			if (value.GetEnumeration(&space) != kSuccess || (space.Get() != kPngColorSpaceRGB && space.Get() != kPngColorSpaceGray))
			{
				why = "pngColorSpace is PNGColorSpaceEnum.RGB or PNGColorSpaceEnum.GRAY (for CMYK, give \"CMYK\" as the colour space argument)";
				return false;
			}
			o.fSpace = (space.Get() == kPngColorSpaceGray) ? SnapshotUtilsEx::kCsGray : SnapshotUtilsEx::kCsRGB;
		}
		// else: a PNG file's own (pngQuality, pngExportRange, pageString, exportingSpread, exportingHiddenSpread, pngSuffix).
	}
	return true;
}

bool ReadOptions(IScriptRequestData* data, bool webp, Options& o, std::string& why)
{
	ScriptData given;
	if (data->ExtractRequestData(p_KIDMCPExportOptions, given) == kSuccess && !given.IsEmpty() && !ReadRecord(data, given, o, why))
		return false;
	if (webp)
	{
		o.fSpace = SnapshotUtilsEx::kCsRGB;		// a WebP is RGB, whatever pngColorSpace says
		ScriptData quality, lossless;
		if (data->ExtractRequestData(p_KIDMCPExportQuality, quality) == kSuccess && !quality.IsEmpty())
		{
			PMReal q(0.0);
			if (quality.GetPMReal(&q) != kSuccess || !(q >= 0.0 && q <= 100.0))		// "inside": NaN is refused here too
			{
				why = "quality is a number from 0 to 100 (80 when it is left out)";
				return false;
			}
			o.fQuality = ::ToInt32(::Round(q));
		}
		if (data->ExtractRequestData(p_KIDMCPExportLossless, lossless) == kSuccess && !lossless.IsEmpty() && !Flag(lossless, o.fLossless, "lossless", why))
			return false;
		return true;
	}
	ScriptData space;
	if (data->ExtractRequestData(p_KIDMCPExportColorSpace, space) == kSuccess && !space.IsEmpty())
	{
		KIDMCPEnumWords::AsWord(space, KIDMCPEnumWords::kColorSpace);		// an export colour space's member, or the word as before
		PMString text;
		const std::string word = (space.GetPMString(text) == kSuccess) ? Lower(U8(text)) : std::string();
		if (word == "rgb")
			o.fSpace = SnapshotUtilsEx::kCsRGB;
		else if (word == "cmyk")
			o.fSpace = SnapshotUtilsEx::kCsCMYK;
		else if (word == "gray" || word == "grey")
			o.fSpace = SnapshotUtilsEx::kCsGray;
		else
		{
			why = "the colour space is EPSColorSpace.RGB, CMYK or GRAY (PNGColorSpaceEnum's and JpegColorSpaceEnum's alike) - or \"RGB\", "
				  "\"CMYK\" or \"Gray\" (RGB when it is left out)";
			return false;
		}
	}
	return true;
}

/** The file to write: a File, or a full path as a string. Its folder must be there. */
bool ReadFile(IScriptRequestData* data, IDFile& file, std::string& path, std::string& why)
{
	ScriptData given;
	PMString text;
	if (data->ExtractRequestData(p_KIDMCPExportTo, given) != kSuccess || given.IsEmpty())
		why = "give the file to write - a File, or its full path as a string";
	else if (given.GetType() == ScriptData::s_file)
	{
		if (given.GetFile(&file, data->GetRequestContext(), kFalse) != kSuccess)
			why = "the File given could not be read as a path";
	}
	else if (given.GetPMString(text) == kSuccess && !text.IsEmpty())
	{
		// A string is a Windows path, as InDesign's own exportFile takes one (measured 2026-11-10: given File.fullName's
		// "~/Desktop/x.png" it says the folder is not found). The form a scripter has in hand from fullName or absoluteURI is
		// said to be that, where "the folder is not there" sent them looking for a folder.
		const std::string asGiven = U8(text);
		if (asGiven[0] == '~' || asGiven[0] == '/')
			why = "a path given as a string is a Windows path - C:\\folder\\name.tif, as File.fsName gives it - and \"" + asGiven
				  + "\" is in ExtendScript's own form (File.fullName, absoluteURI): give the File itself, or its fsName";
		else
			file = FileUtils::PMStringToSysFile(text);
	}
	else
		why = "give the file to write - a File, or its full path as a string";
	if (!why.empty())
		return false;
	path = U8(FileUtils::SysFileToPMString(file));
	IDFile folder;
	if (!FileUtils::GetParentDirectory(file, folder) || !FileUtils::DoesFileExist(folder) || !FileUtils::IsDirectory(folder))
	{
		why = "the folder of the file to write is not there (it is not made for you; a path given as a string is a full Windows path): " + path;
		return false;
	}
	if (FileUtils::DoesFileExist(file) && FileUtils::IsDirectory(file))
	{
		why = "that is a folder, not a file to write: " + path;
		return false;
	}
	return true;
}

/** A page's box with the document's bleed round it. The bleed keeps its inside in left and its outside in right
	(IPageSetupPrefs.h): on a left-hand page the inside is the right edge. */
PMRect WithBleed(IDataBase* db, const UID& page, const PMRect& box)
{
	InterfacePtr<IDocument> doc(db, db->GetRootUID(), UseDefaultIID());
	if (doc == nil)
		return box;
	InterfacePtr<IPageSetupPrefs> setup(doc->GetDocWorkSpace(), IID_IPAGEPREFERENCES);
	InterfacePtr<IPageList> pages(doc, UseDefaultIID());
	if (setup == nil)
		return box;
	const PMRect bleed = setup->GetBleedBoxPref();
	const bool leftHand = (pages != nil && pages->GetPageType(page) == kLeftPage);
	const PMReal left = leftHand ? bleed.Right() : bleed.Left();
	const PMReal right = leftHand ? bleed.Left() : bleed.Right();
	return PMRect(box.Left() - left, box.Top() - bleed.Top(), box.Right() + right, box.Bottom() + bleed.Bottom());
}

/** What is drawn and the area of it, in its spread's coordinates: a page's box, the box round a spread's pages, or what
	a page item prints. */
bool Subject(IScriptRequestData* data, IScript* script, const Options& o, UIDRef& subject, PMRect& clip, std::string& why)
{
	subject = ::GetUIDRef(script);
	IDataBase* const db = subject.GetDataBase();
	if (db == nil || subject.GetUID() == kInvalidUID)
	{
		why = "this is exported of a page, a spread or a page item of a document";
		return false;
	}
	// bounds: the part of a page, [y1, x1, y2, x2] as kesPixelHash reads its bounds - a page's only.
	ScriptData bounds;
	const bool part = (data->ExtractRequestData(p_KIDMCPPixelBounds, bounds) == kSuccess && !bounds.IsEmpty());
	if (db->GetClass(subject.GetUID()) == kPageBoss)
	{
		UID spread = kInvalidUID;
		if (!KIDMCPPixelHash::PageArea(data, script, part ? &bounds : nil, subject, spread, clip, why))
			return false;
		// (a part as large as the largest page there is, and no larger: bounds of a billion points would be drawn - a TIFF in
		//  tiles, with no end)
		if (part && !(::ToDouble(clip.Width()) <= kMostPartSide && ::ToDouble(clip.Height()) <= kMostPartSide))		// ("inside": what is no number is refused too)
		{
			why = "bounds is a part of a page: 15552 points a side at the most, the largest page InDesign has";
			return false;
		}
		if (o.fBleeds && !part)		// (a part is the part given: the bleed is the whole page's)
			clip = WithBleed(db, subject.GetUID(), clip);
		return true;
	}
	if (part)
	{
		why = "bounds is a part of a PAGE - ask it of a page (document.pages[0]): a spread and a page item are drawn whole";
		return false;
	}
	InterfacePtr<ISpread> spread(subject, UseDefaultIID());
	if (spread != nil)
	{
		bool any = false;
		for (int32 p = 0; p < spread->GetNumPages(); ++p)
		{
			const UIDRef page(db, spread->GetNthPageUID(p));
			UID itsSpread = kInvalidUID;
			PMRect box;
			std::string unused;
			if (!KIDMCPPixelHash::PageArea(data, script, nil, page, itsSpread, box, unused))
				continue;
			if (o.fBleeds)
				box = WithBleed(db, page.GetUID(), box);
			clip = any ? Union(clip, box) : box;
			any = true;
		}
		if (!any)
			why = "this spread has no page to draw";
		return any;
	}
	InterfacePtr<IShape> shape(subject, UseDefaultIID());
	InterfacePtr<IHierarchy> hierarchy(subject, UseDefaultIID());
	if (shape == nil || hierarchy == nil)
	{
		why = "this is exported of a page, a spread or a page item";
		return false;
	}
	if (hierarchy->GetSpreadUID() == kInvalidUID)
	{
		why = "this item stands on no spread (anchored in overset text?) - there is nothing to draw";
		return false;
	}
	// Hidden - by its own flag or by a group's it is in: InDesign draws nothing of it, and a blank picture of its size was
	// written with nothing said (2026-11-10). An item that does not print, or stands on a hidden layer, IS drawn when it is
	// asked for by itself - it is left out only of a page's or a spread's picture.
	Utils<Facade::IPageItemVisibilityFacade> visibility;
	if (visibility.Exists() && visibility->IsHidden(subject))
	{
		why = "this item is hidden (visible is false - its own, or a group's it is in): nothing of it would be drawn";
		return false;
	}
	clip = shape->GetPrintedBBox(PMMatrix(), Transform::SpreadCoordinates(), kTrue);
	if (clip.Width() <= 0 || clip.Height() <= 0)
	{
		why = "this item prints nothing - it has no area";
		return false;
	}
	return true;
}

/** The snapshot of the area, drawn, into snapshot. false with why when it could not be made or drawn.
	`attributes` IS THE CALLER'S, AND OUTLIVES THE SNAPSHOT. A picture that does not fit in memory is not drawn here: InDesign
	 offscreens it IN TILES AT EXPORT (SnapshotUtilsEx.h, GetGraphicsContext), with what Draw was given - the map by its
	 address. As a local of this function it was gone by then: kesExportTIFF of a 400 x 300 pt page at 1200 dpi (a 100 MB
	 raster, about a GB of memory free) took InDesign down inside ExportImageToTIFF, the file half written (2026-11-10;
	 a probe wrote the same picture with the map alive). The caller's OwnRasterisation stands
	 over the export for the same reason: the tiles are drawn there. */
bool Draw(const UIDRef& subject, const PMRect& clip, const Options& o, VPAttrMap& attributes, K2::scoped_ptr<SnapshotUtilsEx>& snapshot,
		  ErrorCode& error, std::string& why)
{
	IDataBase* const db = subject.GetDataBase();
	// Composed first, as print and export compose first: a story that waits for composition is drawn as it waits
	// (KIDMCPPixelHash's Render measured it).
	InterfacePtr<IGlobalRecompose> recompose(db, db->GetRootUID(), UseDefaultIID());
	if (recompose != nil)
		recompose->ForceRecompositionToComplete();
	// The least resolution is the one asked for: InDesign tiles what does not fit in memory, it does not draw coarser.
	snapshot.reset(new (std::nothrow) SnapshotUtilsEx(clip, PMMatrix(), subject, 1.0, 1.0, o.fDpi, o.fDpi, 0.0, o.fSpace,
													  o.fTransparent ? kTrue : kFalse, o.fOverprint ? kTrue : kFalse));
	if (snapshot.get() == nil)
	{
		why = "no memory for the raster - ask for a lower exportResolution";
		error = kMemoryFullError;
		return false;
	}
	ErrorCode drew = kFailure;
	{
		if (o.fOverprint)
			attributes[ClassID(kCMSProofingEnabled)] = 1.0;		// as page.kesInksAt reads overprints (KIDMCPInksAt)
		// kPreviewMode, AND THE PAGE'S FILL AND STROKE NOT DRAWN - InDesign's OWN PNG EXPORT, PIXEL FOR PIXEL (measured
		//  2026-11-10 with probes).
		//  - kPreviewMode alone: a page or a spread paints its paper and its outline - a grey hairline down the picture's left edge
		//    and along its top and bottom, a tinted [Paper] in the picture, an alpha that is "covered" everywhere. InDesign's PNG
		//    export of the same page has none of the three.
		//  - kPrinting added takes the paper away, AND BLENDS TRANSPARENCY IN THE RASTER'S RGB instead of the document's
		//    transparency blend space (CMYK as a document is made): 50 % black over a blue read 0 61 97 where InDesign's PNG - and
		//    kPreviewMode - give 92 115 142. The first build of this drew that way; a page with nothing overlapping hid it.
		//  - kDoNotDrawPageFillAndStroke (EyeDropperToolID.h) takes the paper and the outline away and leaves the blend alone:
		//    the overlap, the edges, a tinted [Paper], an anti-aliased edge on a spread with transparency, opaque and with an
		//    alpha - every pixel measured is InDesign's PNG's.
		attributes[ClassID(kDoNotDrawPageFillAndStroke)] = 1.0;
		drew = snapshot->Draw(IShape::kPreviewMode, kTrue /*images at full resolution*/, 0.0 /*no greeking*/, o.fAntiAlias ? kTrue : kFalse,
							  SnapshotUtils::kXPHigh, nil, &attributes, kFalse /*what does not print is left out*/);
	}
	if (drew != kSuccess)
	{
		why = "InDesign could not draw it";
		error = drew;
		snapshot.reset();
		return false;
	}
	return true;
}

/** The path of file as Windows takes it. */
std::wstring WideOf(const IDFile& file)
{
	const WideString wide(FileUtils::SysFileToPMString(file));
	return std::wstring(reinterpret_cast<const wchar_t*>(wide.GrabUTF16Buffer(nil)));
}

/** A path Windows took, as InDesign's own writers take a file. */
IDFile FileOf(const std::wstring& path)
{
	PMString text;
	if (!path.empty())
		text.SetXString(reinterpret_cast<const UTF16TextChar*>(path.c_str()), static_cast<int32>(path.size()));
	text.SetTranslatable(kFalse);
	return FileUtils::PMStringToSysFile(text);
}

/** The bytes of one row of the raster. GetRowBytes answers in 16 bits: of a row of more than 65,535 bytes it gives the
	rest after 65,536s (measured 2026-11-10: 13,333 pixels of 5 bytes said 1,129 for
	66,665, and every pixel was where 66,665 put it). The least row that holds the pixels and agrees with what was said. */
size_t RowBytesOf(const AGMImageAccessor& pixels, int32 width, int32 bytes)
{
	size_t row = pixels.GetRowBytes();
	const size_t least = static_cast<size_t>(width) * static_cast<size_t>(bytes);
	while (row < least)
		row += 65536;
	return row;
}

/** A snapshot drawn with an alpha has its colour multiplied by it, in its raster - what a TIFF with an alpha holds.
	AS PHOTOSHOP SAVES TRANSPARENCY IN A TIFF (measured 2026-11-10 with Photoshop 26 and InDesign 21.0.2;
	 probes in Photoshop, Python and InDesign):
	 - Photoshop's own file is ExtraSamples 1 with every colour sample multiplied by the alpha - RGB, grey, and a CMYK ink
	   alike: a 50 % red 230 33 30 is stored 115 17 15 128, a 50 % K 255 as K 128, and where nothing is, zeros.
	 - InDesign's TIFF writer labels its alpha 1 too, and stores the colour AS IT IS. A reader then divides a colour that
	   was never multiplied: Photoshop and InDesign both show that 50 % red as 255 66 60.
	 - With the label made 2 - "not multiplied", what this wrote at first - Photoshop reads it right, and InDesign PLACES
	   IT ON A WHITE BOX: it takes only ExtraSamples 1 for transparency (RGB, CMYK and grey alike).
	 So the colour is multiplied here and the label left InDesign's: the file is, sample for sample, the one Photoshop saves
	 of the same picture, and both programs show it transparent with its colours.
	THE RASTER (a probe): the alpha is each pixel's first byte - [A, R, G, B], [A, C, M, Y, K], [A, grey] - and the
	 accessor's bytes are the ones ExportImageToTIFF writes. They are written through a const pointer: the snapshot is this
	 call's own, made for this file and let go after it.
	false with why when the raster is not in memory (InDesign tiles what does not fit, and gives no accessor then) or is
	not shaped so. */
bool MultiplyByAlpha(SnapshotUtilsEx& snapshot, const Options& o, ErrorCode& error, std::string& why)
{
	K2::scoped_ptr<AGMImageAccessor> pixels(snapshot.CreateAGMImageAccessor());
	uint8* const base = (pixels.get() != nil) ? const_cast<uint8*>(pixels->GetBaseAddr()) : nil;
	if (base == nil)
	{
		why = "a TIFF with an alpha is made of a picture held in memory, and at this resolution this one does not fit (InDesign "
			  "draws it in tiles) - lower exportResolution, or leave transparentBackground out";
		error = kMemoryFullError;
		return false;
	}
	const Int32Rect bounds = pixels->GetBounds();
	const int32 width = bounds.right - bounds.left, height = bounds.bottom - bounds.top;
	const int32 bytes = static_cast<int32>(pixels->GetBitsPerPixel()) / 8;
	const int32 inks = (o.fSpace == SnapshotUtilsEx::kCsCMYK) ? 4 : ((o.fSpace == SnapshotUtilsEx::kCsGray) ? 1 : 3);
	if (width <= 0 || height <= 0 || bytes != inks + 1)
	{
		why = "InDesign's raster is not the alpha and 8 bits a colour that a TIFF with an alpha is written from";
		error = kFailure;
		return false;
	}
	const size_t rowBytes = RowBytesOf(*pixels, width, bytes);
	for (int32 y = 0; y < height; ++y)
	{
		uint8* p = base + static_cast<size_t>(y) * rowBytes;
		for (int32 x = 0; x < width; ++x, p += bytes)
		{
			const uint32 a = p[0];
			if (a == 255)
				continue;
			for (int32 i = 1; i < bytes; ++i)
				p[i] = static_cast<uint8>((static_cast<uint32>(p[i]) * a + 127) / 255);
		}
	}
	return true;
}

/** The snapshot written as InDesign's own TIFF - into a file beside the one asked for, moved over it once whole: a write that
	fails part-way (a full disk, a reader holding part of the file) leaves the file that was there as it was, and nothing of its own
	(measured 2026-12-10, a regression test: written in place, a file locked from byte 4096 became a broken TIFF of
	3,022 bytes). */
ErrorCode WriteTiff(SnapshotUtilsEx& snapshot, const Options& o, const IDFile& file, const std::string& path, std::string& why)
{
	// Before the file is opened: one that was there is not emptied for a picture that cannot be written.
	ErrorCode error = kFailure;
	if (o.fTransparent && !MultiplyByAlpha(snapshot, o, error, why))
		return error;
	// Written into a file of this call's own beside the one asked for, and put in its place once whole (KIDMCPWriteSafely).
	std::wstring freshPath;
	// KIDMCPWriteSafely's own words are kept in the answer, as the WebP's are (2026-12-11, the recheck): when the file that was there
	// could not be put back, they name where it is (beside it, .kes-old) - in words of this call's own, nobody would find it.
	if (!KIDMCPWriteSafely::MakeBeside(WideOf(file), freshPath, why))
	{
		why = "the TIFF was not written - " + why + " " + path;
		return kFailure;
	}
	const IDFile fresh = FileOf(freshPath);
	InterfacePtr<IPMStream> stream(StreamUtil::CreateFileStreamWrite(fresh, kOpenOut | kOpenTrunc));
	if (stream == nil)
	{
		::DeleteFileW(freshPath.c_str());
		why = "the file could not be opened for writing - a name Windows does not allow, or a folder that cannot be written? " + path;
		return kFailure;
	}
	const ErrorCode wrote = snapshot.ExportImageToTIFF(stream, SnapshotUtils::kNoPalette, true /*the colour profile with it*/);
	stream->Flush();
	const bool good = (wrote == kSuccess && stream->GetStreamState() == kStreamStateGood);
	stream->Close();
	stream.reset(nil);
	if (!good)
	{
		::DeleteFileW(freshPath.c_str());
		why = "InDesign could not write the TIFF (a full disk?): " + path;
		return (wrote != kSuccess) ? wrote : kFailure;
	}
	if (!KIDMCPWriteSafely::PutInPlace(freshPath, WideOf(file), why))
	{
		why = "the TIFF was not written - " + why + " " + path;
		return kFailure;
	}
	return kSuccess;
}

/** Whether the area at this resolution is a picture a WebP can hold - a side of 16,383 pixels at the most. Said before
	anything is drawn, with the resolution that fits. */
bool FitsWebP(const PMRect& clip, const Options& o, std::string& why)
{
	const double dpi = ::ToDouble(o.fDpi);
	const double wide = ::ToDouble(clip.Width()) * dpi / 72.0, high = ::ToDouble(clip.Height()) * dpi / 72.0;
	if (wide <= kWebPMostEdge + 0.49 && high <= kWebPMostEdge + 0.49)
		return true;
	const double longest = std::max(::ToDouble(clip.Width()), ::ToDouble(clip.Height()));
	const int32 fits = std::max<int32>(1, static_cast<int32>(kWebPMostEdge * 72.0 / longest));
	char text[240] = { 0 };
	std::snprintf(text, sizeof(text), "a WebP holds a side of 16383 pixels at the most, and this would be %.0f x %.0f at exportResolution %.0f - "
									   "%d or less fits", wide, high, dpi, static_cast<int>(fits));
	why = text;
	return false;
}

/** A WebP's bytes written to the file: encoded whole in memory first, then written beside the file and put in its place once
	whole (KIDMCPWriteSafely, as WriteTiff). */
ErrorCode WriteBytes(const IDFile& file, const std::string& path, const std::vector<unsigned char>& bytes, std::string& why)
{
	if (bytes.empty())
	{
		why = "the WebP came out empty - nothing was written: " + path;
		return kFailure;
	}
	if (!KIDMCPWriteSafely::WriteWhole(WideOf(file), &bytes[0], bytes.size(), why))
	{
		why = "the WebP was not written - " + why + " " + path;
		return kFailure;
	}
	return kSuccess;
}

/** The snapshot encoded by libwebp and written.
	THE RASTER (measured 2026-11-10 with two probes): drawn with its alpha, 32
	 bits a pixel, [A, R, G, B], the colour not multiplied by the alpha, A 0 where nothing was drawn; drawn opaque, 24 bits a
	 pixel, [R, G, B]. Either is InDesign's own PNG export's picture as drawn (Draw above), so nothing is done to a pixel
	 here but put in libwebp's order: a lossless WebP holds the pixels of InDesign's PNG.
	Encoded whole in memory first, and the file opened only then: a file that was there is not emptied for a picture that
	could not be encoded. */
ErrorCode WriteWebP(SnapshotUtilsEx& snapshot, const Options& o, const IDFile& file, const std::string& path, std::string& why)
{
	K2::scoped_ptr<AGMImageAccessor> pixels(snapshot.CreateAGMImageAccessor());
	const uint8* const base = (pixels.get() != nil) ? pixels->GetBaseAddr() : nil;
	if (base == nil)
	{
		why = "the picture does not fit in memory at this resolution (InDesign drew it in tiles, which a WebP cannot be encoded from) - "
			  "lower exportResolution";
		return kMemoryFullError;
	}
	const Int32Rect bounds = pixels->GetBounds();
	const int32 width = bounds.right - bounds.left, height = bounds.bottom - bounds.top;
	const int32 bytes = static_cast<int32>(pixels->GetBitsPerPixel()) / 8;		// 4: [A, R, G, B]; 3: [R, G, B]
	const size_t rowBytes = RowBytesOf(*pixels, width, bytes);
	if (width <= 0 || height <= 0 || bytes != (o.fTransparent ? 4 : 3))
	{
		why = "InDesign's raster is not the 24 or 32 bits a pixel this encodes from";
		return kFailure;
	}
	std::vector<unsigned char> encoded;
	const bool made = KIDMCPWebP::Encode(width, height, o.fTransparent, o.fLossless, static_cast<float>(o.fQuality),
		[base, rowBytes, bytes, width](int y, uint32_t* row)
		{
			const uint8* p = base + static_cast<size_t>(y) * rowBytes;
			for (int32 x = 0; x < width; ++x, p += bytes)
			{
				const uint32 a = (bytes == 4) ? p[0] : 255;
				const uint8* const rgb = (bytes == 4) ? p + 1 : p;
				row[x] = (a << 24) | (static_cast<uint32>(rgb[0]) << 16) | (static_cast<uint32>(rgb[1]) << 8) | rgb[2];
			}
		}, encoded, why);
	if (!made)
	{
		why += " - lower exportResolution";
		return kFailure;
	}
	return WriteBytes(file, path, encoded, why);
}

const int kMostFrames = 5000;		///< of one recording

/** One recording at a time: what is drawn at every kesShowNow, and the animation it goes into. fTrouble: what stopped it
	on the way - said by RecordEnd, and no frame is taken after it. */
struct Recording
{
	KIDMCPWebP::Animation	fAnimation;
	bool					fOn;
	UIDRef					fSubject;
	PMRect					fClip;
	Options					fOptions;
	IDFile					fFile;
	std::string				fPath, fTrouble;
	int32					fLoops;
	int32					fDepth;			///< how many scripts were running, one inside another, when it began (0: none was counted)
	std::thread::id			fThread;		///< the thread it began on
	Recording() : fOn(false), fSubject(nil, kInvalidUID), fLoops(0), fDepth(0) {}
};
Recording gRecording;

/** Scripts running now, one inside another: the before / after run-script signals (KIDMCPDocWatch's responder). */
std::atomic<int32> gScripts(0);

/** A RECORDING ENDS WITH THE SCRIPT THAT BEGAN IT. One not ended by then - the script threw, a person stopped it, it never
	called kesRecordEnd - is let go of here, nothing written: left going, every later script's kesShowNow would draw what
	it recorded once more and add a frame to an animation nobody will write (up to kMostFrames of them). Asked wherever the
	recording is touched, and when a script ends on the thread that began it. */
void LetGoWhenItsScriptEnded()
{
	Recording& r = gRecording;
	if (!r.fOn || gScripts.load() >= r.fDepth)
		return;
	r.fAnimation.Drop();
	r.fOn = false;
	r.fSubject = UIDRef(nil, kInvalidUID);
	r.fTrouble = std::string();
}

/** Whether a document of this database is open still - asked of the open documents; the database itself is not touched
	(a closed document's is gone). */
bool StillOpen(const IDataBase* db)
{
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	InterfacePtr<IDocumentList> documents((app != nil) ? app->QueryDocumentList() : nil);
	for (int32 i = 0; documents != nil && i < documents->GetDocCount(); ++i)
		if (::GetDataBase(documents->GetNthDoc(i)) == db)
			return true;
	return false;
}
}	// anonymous namespace


ErrorCode KIDMCPImageExport::Export(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const bool webp = (methodID.Get() == e_KIDMCPExportWebP);
	Options o;
	IDFile file;
	std::string path;
	UIDRef subject;
	PMRect clip;
	if (!ReadOptions(data, webp, o, why) || !ReadFile(data, file, path, why) || !Subject(data, script, o, subject, clip, why)
		|| (webp && !FitsWebP(clip, o, why)))
		return kInvalidParameterError;

	// Drawing at full resolution, and composing, mark the document modified: kept as it was on the way in.
	IDataBase::SaveRestoreModifiedState keepModified(subject.GetDataBase());
	ErrorCode error = kFailure;
	// IN THIS ORDER, AND HERE: what the snapshot is drawn with outlives it (Draw says why - a picture too big for memory is
	//  drawn in tiles while the file is written). Without `own` the plug-in's own marks are drawn into the file (measured
	//  2026-11-10, suite imageexport's tiff-own-marks-left-out: a frame marked round an item changed 8,352 of the page's
	//  120,000 pixels).
	VPAttrMap attributes;
	K2::scoped_ptr<SnapshotUtilsEx> snapshot;
	if (!Draw(subject, clip, o, attributes, snapshot, error, why))
		return error;

	// Written only now, with the picture in hand: a file that was there is not emptied for a picture that could not be drawn.
	const ErrorCode wrote = webp ? WriteWebP(*snapshot, o, file, path, why) : WriteTiff(*snapshot, o, file, path, why);
	if (wrote != kSuccess)
		return wrote;
	data->AppendReturnData(script, methodID, ScriptData(file));
	return kSuccess;
}


/* Record
*/
ErrorCode KIDMCPImageExport::Record(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	Options o;
	IDFile file;
	std::string path;
	UIDRef subject;
	PMRect clip;
	if (!ReadOptions(data, true, o, why) || !ReadFile(data, file, path, why) || !Subject(data, script, o, subject, clip, why) || !FitsWebP(clip, o, why))
		return kInvalidParameterError;
	int32 loops = 0;
	ScriptData given;
	if (data->ExtractRequestData(p_KIDMCPRecordLoops, given) == kSuccess && !given.IsEmpty() && (given.GetInt32(&loops) != kSuccess || loops < 0 || loops > 65535))
	{
		why = "loops is how many times the animation plays - a whole number, 0 (for ever; when left out) to 65535";
		return kInvalidParameterError;
	}
	o.fTransparent = false;		// an animation's frames are opaque: what moves would leave its trail on a clear ground
	// A frame's pixels are held several times over while the animation is encoded, and there may be thousands of frames:
	// one of a whole page at a printer's resolution is refused here, with the resolution that fits.
	{
		const double dpi = ::ToDouble(o.fDpi);
		const double wide = ::ToDouble(clip.Width()) * dpi / 72.0, high = ::ToDouble(clip.Height()) * dpi / 72.0;
		if (!(wide * high <= kMostFramePixels))
		{
			const int32 fits = std::max<int32>(1, static_cast<int32>(std::sqrt(kMostFramePixels / (::ToDouble(clip.Width()) * ::ToDouble(clip.Height()))) * 72.0));
			char text[260] = { 0 };
			std::snprintf(text, sizeof(text), "a recording's frame holds 4096 x 4096 pixels at the most, and this would be %.0f x %.0f at exportResolution %.0f - "
											   "%d or less fits, or a part of the page (bounds)", wide, high, dpi, static_cast<int>(fits));
			why = text;
			return kInvalidParameterError;
		}
	}

	Recording& r = gRecording;
	r.fAnimation.Drop();			// (one not ended is let go of: nothing is written of it)
	r.fOn = true;
	r.fSubject = subject;
	r.fClip = clip;
	r.fOptions = o;
	r.fFile = file;
	r.fPath = path;
	r.fTrouble.clear();
	r.fLoops = loops;
	r.fDepth = gScripts.load();
	r.fThread = std::this_thread::get_id();
	data->AppendReturnData(script, methodID, ScriptData(file));
	return kSuccess;
}


/* RecordFrame
*/
void KIDMCPImageExport::RecordFrame(double milliseconds)
{
	LetGoWhenItsScriptEnded();
	Recording& r = gRecording;
	if (!r.fOn || !r.fTrouble.empty())
		return;
	IDataBase* const db = r.fSubject.GetDataBase();
	if (!StillOpen(db))
	{
		r.fTrouble = "the document was closed while it was recorded";
		return;
	}
	if (!db->IsValidUID(r.fSubject.GetUID()))
	{
		r.fTrouble = "what was recorded is gone (deleted?)";
		return;
	}
	if (r.fAnimation.Frames() >= kMostFrames)
	{
		r.fTrouble = "more than " + std::to_string(kMostFrames) + " frames";
		return;
	}

	// Drawn as Export draws it: the document's modified flag kept, this plug-in's own marks left out, the printing ones in.
	IDataBase::SaveRestoreModifiedState keepModified(db);
	ErrorCode error = kFailure;
	std::string why;
	VPAttrMap attributes;
	K2::scoped_ptr<SnapshotUtilsEx> snapshot;
	if (!Draw(r.fSubject, r.fClip, r.fOptions, attributes, snapshot, error, why))
	{
		r.fTrouble = "a frame could not be drawn: " + why;
		return;
	}
	K2::scoped_ptr<AGMImageAccessor> pixels(snapshot->CreateAGMImageAccessor());
	const uint8* const base = (pixels.get() != nil) ? pixels->GetBaseAddr() : nil;
	if (base == nil)
	{
		r.fTrouble = "a frame does not fit in memory at this resolution - a lower exportResolution";
		return;
	}
	const Int32Rect bounds = pixels->GetBounds();
	const int32 width = bounds.right - bounds.left, height = bounds.bottom - bounds.top;
	const int32 bytes = static_cast<int32>(pixels->GetBitsPerPixel()) / 8;		// 3: [R, G, B] (drawn opaque); 4: [A, R, G, B]
	const size_t rowBytes = RowBytesOf(*pixels, width, bytes);
	if (width <= 0 || height <= 0 || (bytes != 3 && bytes != 4))
	{
		r.fTrouble = "InDesign's raster is not the 24 or 32 bits a pixel a frame is taken from";
		return;
	}
	if (!r.fAnimation.Going())
	{
		if (!r.fAnimation.Begin(width, height, r.fOptions.fLossless, static_cast<float>(r.fOptions.fQuality), r.fLoops, why))
		{
			r.fTrouble = why;
			return;
		}
	}
	else if (width != r.fAnimation.Width() || height != r.fAnimation.Height())
	{
		r.fTrouble = "a frame came out of another size than the first";
		return;
	}
	const int shown = (milliseconds >= 1.0) ? static_cast<int>(milliseconds + 0.5) : 40;
	if (!r.fAnimation.Add(shown, [base, rowBytes, bytes, width](int y, uint32_t* row)
		{
			const uint8* p = base + static_cast<size_t>(y) * rowBytes;
			for (int32 x = 0; x < width; ++x, p += bytes)
			{
				const uint8* const rgb = (bytes == 4) ? p + 1 : p;
				row[x] = 0xFF000000u | (static_cast<uint32>(rgb[0]) << 16) | (static_cast<uint32>(rgb[1]) << 8) | rgb[2];
			}
		}, why))
		r.fTrouble = why;
}


/* DocumentClosing
*/
void KIDMCPImageExport::DocumentClosing(const IDataBase* db)
{
	Recording& r = gRecording;
	if (!r.fOn || r.fSubject.GetDataBase() != db)
		return;
	if (r.fTrouble.empty())
		r.fTrouble = "the document was closed while it was recorded";
	r.fSubject = UIDRef(nil, kInvalidUID);
}


/* RecordEnd
*/
ErrorCode KIDMCPImageExport::RecordEnd(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	LetGoWhenItsScriptEnded();
	Recording& r = gRecording;
	if (!r.fOn)
	{
		why = "nothing is being recorded: page.kesRecordWebP(file) begins, every app.kesShowNow(milliseconds) takes a frame, and this ends";
		return kInvalidParameterError;
	}
	r.fOn = false;
	const int frames = r.fAnimation.Frames();
	if (!r.fTrouble.empty())
	{
		why = "the recording stopped after " + std::to_string(frames) + " frame(s), and nothing is written: " + r.fTrouble;
		r.fAnimation.Drop();
		return kFailure;
	}
	std::vector<unsigned char> bytes;
	if (!r.fAnimation.End(bytes, why))
	{
		if (frames == 0)
			why = "no frame was taken: app.kesShowNow(milliseconds) takes one each time it draws - between kesRecordWebP and this";
		return kFailure;
	}
	const ErrorCode wrote = WriteBytes(r.fFile, r.fPath, bytes, why);
	if (wrote != kSuccess)
		return wrote;
	data->AppendReturnData(script, methodID, ScriptData(r.fFile));
	return kSuccess;
}


/* ScriptBegins
*/
void KIDMCPImageExport::ScriptBegins()
{
	++gScripts;
}


/* ScriptEnds
*/
void KIDMCPImageExport::ScriptEnds()
{
	// (never under 0: a script that began before this plug-in counted - at startup - ends without having been counted)
	int32 now = gScripts.load();
	while (now > 0 && !gScripts.compare_exchange_weak(now, now - 1))
	{
	}
	// The recording is the main thread's: let go of at once when this is the thread it began on, and otherwise the next
	// time it is touched there (Record, RecordFrame and RecordEnd ask).
	if (gRecording.fOn && std::this_thread::get_id() == gRecording.fThread)
		LetGoWhenItsScriptEnded();
}


/* Shutdown
*/
void KIDMCPImageExport::Shutdown()
{
	// The recording let go of, and what it held given fresh values - a file, a document's item, libwebp's encoder, the
	// strings: this DLL's static destructors then have nothing of InDesign's left to let go of after InDesign has gone.
	Recording& r = gRecording;
	r.fAnimation.Drop();
	r.fOn = false;
	r.fSubject = UIDRef(nil, kInvalidUID);
	r.fFile = IDFile();
	r.fPath = std::string();
	r.fTrouble = std::string();
}

// End, KIDMCPImageExport.cpp.
