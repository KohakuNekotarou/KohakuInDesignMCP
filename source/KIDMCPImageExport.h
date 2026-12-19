//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - page / spread / pageItem .kesExportTIFF(to, [options], [colorSpace], [bounds]) and
//  .kesExportWebP(to, [options], [quality], [lossless], [bounds]) (2026-11-10; bounds, a page's part, 2026-11-13).
//
//  WHY. A script's exportFile writes JPEG, PNG, PDF and EPS and no TIFF (a feature request asks for one). InDesign's own
//   snapshot writes a TIFF - SnapshotUtilsEx::ExportImageToTIFF, as the SDK's snapshot sample does
//   (sdksamples/snapshot/SnapTracker.cpp: a file stream opened kOpenOut | kOpenTrunc, the snapshot exported into it).
//  WHAT IS DRAWN. A page: the page's own box (with useDocumentBleeds, out to the document's bleed), or the part of it
//   given as bounds ([y1, x1, y2, x2] where geometricBounds measures - KIDMCPPixelHash::PageArea). A spread: the box round
//   its pages. A page item: what the item prints - its stroke and effects with it (IShape::GetPrintedBBox, as
//   KIDMCPItemContext cuts a picture: GetPaintedBBox is what a screen repaints, far wider) - wherever it stands: on a page,
//   on the pasteboard, in a group, anchored in text - and no wider or taller than the widest spread there is (155520 pt).
//  DRAWN AS InDesign's OWN PNG EXPORT DRAWS (measured beside it, 2026-11-10): composed first; kPreviewMode (no guides, no
//   frame edges) with the view port attribute kDoNotDrawPageFillAndStroke - NO PAPER and no page outline (kPreviewMode
//   alone paints both: a grey hairline at the picture's left, top and bottom, a tinted [Paper] in the picture; and
//   kPrinting, which also takes the paper away, blends transparency in the raster's RGB, not the document's blend space -
//   KIDMCPImageExport.cpp's Draw has the measurements); images at full resolution, what does not print left out, this
//   plug-in's own marks left out (KIDMCPMarkDraw::OwnRasterisation) - but for the marks a script made to print (kmcpMark's
//   kmcpPrints, 2026-11-10), which go in as InDesign's own PNG and JPEG exports carry them. The document's modified state is kept (drawing at full
//   resolution, and composing, mark a document modified - IDataBase::SaveRestoreModifiedState), no command runs, no undo
//   step is made.
//  ANCHORED TO InDesign's OWN PNG EXPORT (suite imageexport, 2026-11-10): the same page, 72 dpi, pixel against pixel, 1 of
//   255 apart at the most over all 120,000 pixels - anti-aliased and not, opaque and with an alpha, with nothing transparent
//   on the spread and with half-transparent items on it, one of them over another item.
//  ONE DIFFERENCE IS LEFT, AND NO PUBLIC SETTING TAKES IT AWAY (measured 2026-11-10 with probes:
//   a rectangle with a drop shadow, 150 dpi): InDesign's export draws an item that
//   has an effect a little softer at its edge (a quarter of a pixel of the item's colour outside it) and its shadow 3 to 6
//   levels of 255 apart - 252 of an A4 page's 2,174,960 pixels more than 8 apart. The same 150 dpi asked as another scale
//   times another resolution, kXPFlattenerOffVPAttr, kXPEffectsResolutionVPAttr (72 to 600) and kXPMedium change none of it.
//  THE QUALITY DRAWN IS kXPHigh ("Normal", SnapshotUtils.h; Draw's default). kXPMaximum is not a better one: the header says of
//   it "may not be implemented", and measured (a probe) it draws the item and blends its opacity but leaves the
//   effect out - no shadow, as kXPOff leaves it out.
//  WebP (kesExportWebP) is the same drawing, encoded here by libwebp (third_party/libwebp-1.6.0, KIDMCPLibWebP.lib): the
//   raster's pixels put in libwebp's order and nothing else done to them - lossless, it holds what the TIFF holds. RGB
//   always, no colour profile in the file (libwebp's encoder writes none), a
//   side of 16,383 pixels at the most (refused before anything is drawn, with the resolution that fits), and encoded from
//   the whole raster in memory (refused where InDesign had to draw in tiles).
//  THE FILE IS InDesign's OWN TIFF: LZW-compressed, its resolution written, the colour profile embedded (RGB and CMYK;
//   measured). ONE THING IS PUT RIGHT IN IT: with transparentBackground the writer stores the colour as it is and labels
//   the alpha "associated" - a reader then divides the colour by the alpha a second time, and every half-transparent pixel
//   and every anti-aliased edge reads too bright. The colour is multiplied by the alpha in the snapshot's raster before
//   the writer has it (MultiplyByAlpha in KIDMCPImageExport.cpp): the file is then, sample for sample, the TIFF Photoshop
//   saves with transparency - RGB, CMYK and grey - which Photoshop opens as a transparent layer and InDesign places
//   transparent. (The first build left the colour and made the label "unassociated": right for Photoshop, and placed by
//   InDesign on a white box.) Done in memory: with an alpha, a picture InDesign had to tile is refused, as a WebP's is.
//  THE OPTIONS ARE NAMED AS app.pngExportPreferences NAMES THEM (a record of that object's type, so InDesign reads the
//   names and the values): exportResolution (1 to 2400, as a PNG's), antiAlias, useDocumentBleeds, simulateOverprint,
//   transparentBackground, pngColorSpace. The names that are a PNG file's own (pngQuality, pngExportRange, pageString,
//   exportingSpread, exportingHiddenSpread, pngSuffix) are let pass unread, so app.pngExportPreferences.properties can be
//   given whole. Nothing of the person's preferences is read or written: what is not given is the default of this method.
//  NOT LOWERED TO FIT: the snapshot's least resolution is the one asked for - where the raster does not fit in memory
//   InDesign draws and writes it in tiles (SnapshotUtilsEx.h), it does not come out coarser than asked. THE TILES ARE
//   DRAWN WHILE THE FILE IS WRITTEN, with what Draw was given: the attribute map and the own-rasterisation guard live in
//   Export, as long as the snapshot (a map local to the drawing function took InDesign down at 1200 dpi).
//
//========================================================================================

#ifndef __KIDMCPImageExport_h__
#define __KIDMCPImageExport_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IDFile;
class IScript;
class IScriptRequestData;

namespace KIDMCPImageExport
{
	/** page / spread / pageItem .kesExportTIFF(to, [options], [colorSpace], [bounds]) and .kesExportWebP(to, [options],
		[quality], [lossless], [bounds]) - methodID says which. Writes the file and gives it back as a File. What cannot be done is said in why,
		and nothing is left where the file was to be. */
	ErrorCode Export(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** x.kesRecordWebP(to[, options][, quality][, lossless][, loops][, bounds]) (2026-11-12): begins recording a page, a spread or a
		page item as an animated WebP - what Export draws, the same options - and answers the file RecordEnd will write.
		One recording at a time: one going already is let go of, nothing written. */
	ErrorCode Record(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** A frame of the recording, when one is going: what it records drawn as it stands now, shown for `milliseconds` (40
		when under 1). Called by app.kesShowNow each time it draws. What goes wrong is kept for RecordEnd to say, and no
		further frame is taken. */
	void RecordFrame(double milliseconds);

	/** app.kesRecordEnd(): the recording's frames written as an animated WebP; the answer is the file. */
	ErrorCode RecordEnd(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** A document is about to close (KIDMCPDocWatch's responder, main thread): a recording of something in it stops here -
		RecordEnd says so - and lets go of what it recorded, whose address may be another document's later. */
	void DocumentClosing(const IDataBase* db);

	/** A script begins / ends (the before / after run-script signals, KIDMCPDocWatch's responder; any thread). A RECORDING
		ENDS WITH THE SCRIPT THAT BEGAN IT: one that script left going - it threw, a person stopped it - is let go of when
		it ends, nothing written; left, every later script's kesShowNow would be drawn into it. */
	void ScriptBegins();
	void ScriptEnds();

	/** At shutdown: a recording still going is let go of, and what it held given fresh values. */
	void Shutdown();

	/** The file a writer was given as its `to` (p_KIDMCPExportTo), for every writer of this plug-in (kesExportSVG and kesInflate
		too): a File, or a full Windows path as a string - a path in ExtendScript's own form ("~/Desktop/x", "/c/x") is refused in
		words, where "the folder is not there" sent a scripter looking for a folder. Its folder must be there (none is made), and
		it is no folder itself. path: the file's path as UTF-8, for what is said. false with why. */
	bool FileToWrite(IScriptRequestData* data, IDFile& file, std::string& path, std::string& why);

	/** A file's path as Windows takes it; and a path Windows took, as InDesign's own writers take a file. */
	std::wstring WideOf(const IDFile& file);
	IDFile FileOf(const std::wstring& path);
}

#endif // __KIDMCPImageExport_h__

// End, KIDMCPImageExport.h.
