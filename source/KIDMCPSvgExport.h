//========================================================================================
//
//  KIDMCPSvgExport.h - pageItem.kesExportSVG(to[, with][, flatten][, outlineText]) (2026-11-10, from the capability
//  catalogue: B-157) - a page item, or several, written as an SVG file. File > Export has no SVG, and a script's ExportFormat
//  has none either (sixteen formats, measured the same day); InDesign carries the exporter all the same.
//  outlineText (the same night): the text written as the shapes of its glyphs, the document left as it was - what was
//  measured for it, and how it is done, stands in the .cpp above the code that does it.
//
//  HOW: kSVGExportPageItemsCommandBoss (SVG EXPORT.APLN; SVGExportID.h, ISVGExportCommandData.h, ISVGExportPreferences.h -
//    public, and used by no sample), its item list the page items, its ISysFileData the file. kSuppressUI.
//
//  MEASURED BEFORE IT WAS WRITTEN (a probe, InDesign 21.0.2):
//   - a rectangle, an oval and a text frame, one by one, the three together, a group: each a valid SVG 1.1 file, its viewBox
//     the box round what was written, from 0,0. The document is not changed (no undo step; the command only names the items).
//   - AS THE COMMAND COMES, THE OUTPUT IS FLATTENED (ISVGExportPreferences::GetFlattenOutput is true): a stroke is written as
//     a filled outline, and an oval at 50 % with a drop shadow as paths and a PNG. NOT FLATTENED, a stroke is a stroke
//     (stroke-width), the opacity is opacity="0.5", the shadow a picture under a mask. So this writes NOT flattened unless
//     asked - what somebody opening the file in a drawing program wants - and flatten:true gives the command's own.
//   - text is <text> with the font's glyphs carried in the file as an SVG font (<font>, <glyph>) - a browser that no longer
//     reads SVG fonts shows the words in a font of its own. SetEmbedFonts(kFalse) changed nothing (the same bytes), so there
//     is no argument for it: text that must look the same everywhere is turned to outlines before it is written.
//   - SetCompressSVGOutput: an .svgz (895 bytes where the .svg was 929). Asked for by the file's own extension.
//   - SetCoordinateSpace(spread) on one item: the same bytes as without. Not offered.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPSvgExport_h__
#define __KIDMCPSvgExport_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPSvgExport
{
	/** pageItem.kesExportSVG(to[, with][, flatten][, outlineText]): the item the script is called on, and those of `with`, in
		one file. The File written is the answer. */
	ErrorCode Export(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPSvgExport_h__

// End, KIDMCPSvgExport.h.
