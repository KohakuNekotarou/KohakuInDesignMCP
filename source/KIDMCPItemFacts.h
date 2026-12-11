//========================================================================================
//
//  KIDMCPItemFacts.h - two facts of a page item a script can work out, badly (2026-11-05,
//  from the UserVoice requests):
//    image.kesPixelWidth / kesPixelHeight - a placed image's own pixels, as the Links panel's Info gives its dimensions: the
//        image item's IImageAttributes, kPMTagImageWidth / kPMTagImageHeight. A script works them out from actualPpi, effectivePpi
//        and the bounds, which a rotation or a shear spoils (community: "Having trouble extracting the pixel dimensions of an image
//        link" - one answer copies the image into a temporary document to measure it there).
//    pageItem.kesPathLength - the length of an item's paths as drawn: every segment, curves too, after the item's scaling,
//        skewing and its groups' (the control points taken to the pasteboard first - an affine map keeps a Bezier a Bezier), a
//        closed path's closing segment in. Illustrator has pathItem.length; InDesign's DOM has nothing, and a script needs its own
//        Bezier arithmetic (Loic Aigon's script). The SDK has no length either: PMBezierCurve evaluates and flattens, no more.
//        Each segment is integrated with Gauss-Legendre (16 points over 8 equal parts) - far finer than a point's thousandth.
//    pdf.kesHasTransparency / kesSpotColors (2026-11-07, from the capability catalogue, B-217) - whether a
//        placed PDF holds transparency, and the spot colours it uses, as InDesign read them placing it (IPDFAttributes). The DOM's
//        PDF and PDFAttribute have the page, the crop and the background alone. Its other facts (process plates, overprint) are
//        not offered: InDesign does not record them (measured - KIDMCPItemFacts.cpp).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPItemFacts_h__
#define __KIDMCPItemFacts_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID
#include "PMReal.h"

#include <string>

class IScript;
class IScriptRequestData;
class UIDRef;

namespace KIDMCPItemFacts
{
	/** A placed image's pixels. @return false, with why, when it is no image (no IImageAttributes) or the image says none. */
	bool PixelSize(const UIDRef& image, uint32& width, uint32& height, std::string& why);

	/** The length of an item's paths on the pasteboard, in points. @return false, with why, when it has no path (a group - ask its
		items). */
	bool PathLength(const UIDRef& item, PMReal& length, std::string& why);

	/** kesPixelWidth / kesPixelHeight (whole numbers), kesPathLength (the script's units), kesHasTransparency (Boolean) or
		kesSpotColors (the swatches) - read-only. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why);
}

#endif // __KIDMCPItemFacts_h__

// End, KIDMCPItemFacts.h.
