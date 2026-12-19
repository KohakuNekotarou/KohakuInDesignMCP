//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - A COLOUR BY ITS VALUES, made once (2026-11-16): the colour a door paints with when a script
//  or a file gives numbers rather than a swatch - text.kesColorFrom and kesStyleEach (KIDMCPFormulaText), an SVG's fills and
//  strokes (KIDMCPSvgPlace). One the document has already (named or not) is used again; else a new UNNAMED process colour, not
//  among the Swatches panel's - so a picture of a thousand colours does not leave a thousand swatches.
//  (Lifted from KIDMCPFormulaText.cpp, where it was born on 2026-11-12, to be shared.)
//
//========================================================================================

#pragma once
#ifndef __KIDMCPColours_h__
#define __KIDMCPColours_h__

#include "IPMUnknown.h"
#include "IColorData.h"			// ColorArray (its typedef is there)

class IDataBase;

namespace KIDMCPColours
{
	/** A colour of the document with these values - one it has already (named or not), or a new unnamed one.
		@param space kPMCsCalRGB (three parts, 0 to 1) or kPMCsCalCMYK (four). kInvalidUID when it could not be made. */
	UID Unnamed(IDataBase* db, int32 space, const ColorArray& parts);
}

#endif // __KIDMCPColours_h__

// End, KIDMCPColours.h.
