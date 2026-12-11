//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - page.kesPixelHash([bounds], [dpi]) and page.kesPixelHashGrid([cols], [rows], [dpi])
//  (2026-11-07 - KESHR, the plug-in KohakuExtendScriptHashRegion, put into this one).
//
//  WHY. What a call's answer says changed is VALUES (KIDMCPCallValues); what only SHOWS - a story composed again, a font put
//   in for a missing one, a link brought up to date - changes no value it reads. A hash of how the page prints says whether
//   it looks different, and a grid of them says where: the pixel step of a round-trip check,
//   and a script's own "did this change how the page looks?". KIDMCP's capture
//   compare=true compares WINDOWS (the screen) only.
//  RENDERED AS page.kesInksAt RENDERS (KIDMCPInksAt): CMYK with overprint simulated and the proofing on, kPreviewMode (what
//   does not print left out, the 8th argument whatever it says), no anti-aliasing, this plug-in's own marks left out
//   (KIDMCPMarkDraw::OwnRasterisation), the document's modified state kept (SaveRestoreModifiedState) - one way to render a
//   page in this plug-in, so the hashes and the inks of one place agree on what is there.
//  THE AREA IS GIVEN AS geometricBounds IS: [y1, x1, y2, x2] where the rulers measure, in the script's units - an item's
//   geometricBounds as it is (the rulers' zero point on the pasteboard is InDesign's own, ITransformUpdateUtils::
//   PasteboardZeroPoint, as kesInksAt takes its point). The page's own box when none is given.
//  The hash: FNV-1a, 64 bits, over every pixel's bytes row by row (the rows' padding left out), as 16 lowercase hex digits -
//   KESHR's own choice, kept.
//
//========================================================================================

#ifndef __KIDMCPPixelHash_h__
#define __KIDMCPPixelHash_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID
#include "PMReal.h"
#include "UIDRef.h"

#include <string>
#include <vector>

class IScript;
class IScriptRequestData;
class ScriptData;

namespace KIDMCPPixelHash
{
	/** page.kesPixelHash([bounds], [dpi]) - the hash of the area (the page's own box, or bounds) as a string; and
		page.kesPixelHashGrid([cols], [rows], [dpi]) - the page's own box cut into cols x rows tiles (8 x 8), each tile's hash,
		row by row. dpi 36 to 300 (72). What cannot be done is said in why. */
	ErrorCode Hash(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** The page's own box cut into cols x rows tiles, each tile's hash, rendered the same way - for run_extendscript's
		look=true (a page before the script and after it). false with why when it could not be rendered. */
	bool PageTiles(const UIDRef& page, int32 cols, int32 rows, const PMReal& dpi, std::vector<uint64>& tiles, std::string& why);

	/** A page's area in its spread's coordinates, and that spread: the page's own box, or given - [y1, x1, y2, x2] where
		geometricBounds measures, read as kesPixelHash reads its bounds - for page.kmcpMark (2026-11-07, KIDMCPScriptMarks).
		given nil: the whole page. false with why when page is no page or given cannot be read. */
	bool PageArea(IScriptRequestData* data, IScript* script, const ScriptData* given, const UIDRef& page, UID& spread, PMRect& area,
				  std::string& why);
}

#endif // __KIDMCPPixelHash_h__

// End, KIDMCPPixelHash.h.
