//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a page item drawn by itself, as it prints, into a small raster with alpha - and what it
//  draws over a place (2026-11-12). The one place a picture is read for text and for a script: kesColorFrom (a character's
//  colour), kesStyleEach and kesTypeEach (dark, cover, picred, picgreen, picblue - a formula's names), kesInk (how much
//  of a character's place its own frame inks) and kesColorsAt (places a script names).
//
//  COMPOSE FIRST: the caller forces recomposition (IGlobalRecompose) before Draw - a story that waits for composition is
//   drawn as it waits (a text frame a script had just made drew no letter, measured 2026-11-12).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPPictureRaster_h__
#define __KIDMCPPictureRaster_h__

#include "IPMUnknown.h"			// ErrorCode
#include "OMTypes.h"				// ScriptID
#include "PMMatrix.h"
#include "UIDRef.h"

#include <string>
#include <vector>

class IScript;
class IScriptRequestData;

namespace KIDMCPPictureRaster
{
	/** What the picture draws over one place. */
	struct Seen
	{
		bool	fOn;			///< the picture draws on half of the place and more (kesColorFrom's rule for a colour)
		double	fShown[3];		///< red, green, blue (0 to 255): the mean of what is drawn, on white at the MOST it covers there
								///<  (an edge's half-covered pixels do not pale it) - meaningful while fOn
		double	fMean[3];		///< red, green, blue (0 to 255): the place as it shows on white paper, the mean over all of it
		double	fDark;			///< 0 to 1: how dark the place shows on white paper - 0 the paper's white, 1 black
		double	fCover;			///< 0 to 1: how much of the place the picture draws on (its alpha, the mean over the place)
		Seen();
	};

	class Raster
	{
	public:
		Raster();

		/** Draws the picture - `finest` pixels an inch (72 when left out), fewer for a large one (`most` pixels on its longer
			side at the most).
			also: a box on the pasteboard (left, top, right, bottom) the raster takes in beside the picture's own box - what
			the picture draws outside that box: the text on a path stands off the path.
			Not kSuccess, with why: no page item or no size (kInvalidParameterError), no memory, InDesign could not draw it. */
		ErrorCode Draw(const UIDRef& picture, std::string& why, double most = 600.0, double finest = 72.0, const double* also = nullptr);

		bool Drawn() const { return !fPixels.empty(); }

		/** A place on the pasteboard - its middle (x, y) and its size - as parts of the picture's box: the middle (fx, fy) and
			how far each way is read (rx, ry), `reach` of the place's size (0.5: all of the place). */
		void Parts(double x, double y, double across, double down, double reach, double& fx, double& fy, double& rx, double& ry) const;

		/** What the picture draws over a place given as parts of its box. false - and `seen` the paper's white, nothing drawn -
			where the middle is off the box, or a part is no number. samples: how many pixels each way are read at the most
			(a larger place is read every few pixels). */
		bool Over(double fx, double fy, double rx, double ry, Seen& seen, int32 samples = 16) const;

		/** What the picture draws over a place given by its four corners on the pasteboard (x then y of each, one after
			another round the place): only the pixels inside the four are read - a place that stands slanted (a turned
			frame's character, one on a curve). false, as Over, where the place's middle is off the box. */
		bool OverCorners(const double corners[8], Seen& seen, int32 samples = 16) const;

	private:
		/** The pixels x0..x1 by y0..y1 read into seen, every few of them when there are more than `samples` each way;
			corners (nil: all of them) - the four corners, in pixels, the pixels' middles must lie inside. false when no
			pixel was read. */
		bool Read(int32 x0, int32 x1, int32 y0, int32 y1, int32 samples, const double* corners, Seen& seen) const;

		std::vector<uint8>	fPixels;		///< [alpha, red, green, blue] a pixel, the colours not multiplied by the alpha
		int32				fWidth, fHeight;
		double				fLeft, fTop, fAcross, fDown;	///< the picture's box in its spread's coordinates - the raster's
		PMMatrix			fToSpread;		///< from the pasteboard to the picture's spread
	};

	/** pageItem.kesColorsAt(places): [[red, green, blue, cover, dark], ...] - what the item draws at each place a script
		names, [x, y] or [x, y, width, height] as the rulers give them. Nothing in the document changes. */
	ErrorCode ColorsAt(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPPictureRaster_h__

// End, KIDMCPPictureRaster.h.
