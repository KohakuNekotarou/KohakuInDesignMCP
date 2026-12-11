//========================================================================================
//
//  KIDMCPInksAt.h - page.kesInksAt(point) (2026-11-07, from the capability catalogue, B-252): the CMYK
//  a point of a page prints - a placed image's own values, overprints and transparency put together - in whole percents. A
//  script has no way to read a pixel (21.0: dom find=pixel answers nothing of InDesign's).
//
//  ASKED AS KCM's Alt READ ASKS (KCMColorSampler.cpp, KCMReadCmykPixel), SO THE TWO GIVE ONE NUMBER FOR ONE POINT: a 2 pt square
//    around the point rasterised at 300 dpi in CMYK, its middle pixel read; simulateOverprint and kCMSProofingEnabled both (
//    either alone and the numbers change with the spread's transparency); proxies
//    (fullRes off - no placed image is generated at full resolution); greeking off; anti-aliasing off; IShape::kPreviewMode.
//  WHAT DOES NOT PRINT IS NOT READ (2026-11-07): kPreviewMode ("aka print
//    preview") leaves out non-printing items and non-printing layers whatever Draw's 8th argument says (measured with a probe);
//    the 8th argument is kFalse besides, to say so.
//  MEASURED (same probe, a windowless document): C100 100/0/0/0; K100 overprinted on C100 100/0/0/100; an RGB 255/0/0 fill
//    0/96/95/0 (as KCM's table); a non-printing item and a non-printing layer's item: not read.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPInksAt_h__
#define __KIDMCPInksAt_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPInksAt
{
	/** page.kesInksAt(point) - [C, M, Y, K], whole percents, of the point as it prints. The point: [x, y] where geometricBounds
		measures (the rulers' coordinates, in the script's units), or [page, x, y] from that page's top-left - app.kesPointer's
		answer as it is - with this page. Not undoable
		and nothing changes (the document's modified flag is kept as it was: rasterising can compose a story). */
	ErrorCode At(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPInksAt_h__

// End, KIDMCPInksAt.h.
