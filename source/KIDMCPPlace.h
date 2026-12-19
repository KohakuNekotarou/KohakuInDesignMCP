//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - PUTTING AN ITEM SOMEWHERE, TURNED (2026-11-15): the matrix app.kesPutEach and
//  app.kesFall give an item - its shape as it was (its home matrix: scale, shear and turn kept), turned about a point of it
//  and that point put somewhere else - and the text an item's label keeps its home in.
//
//  A SPREAD'S FRAME: y goes DOWN. A turn is counted as rotationAngle counts it - counterclockwise as the page shows it, so
//   90 degrees takes what pointed right to pointing up the page.
//  A MATRIX as InDesign's PMMatrix holds one: x' = a x + c y + tx, y' = b x + d y + ty.
//
//  The standard library only - no SDK header - so a test program builds and runs it outside InDesign.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPPlace_h__
#define __KIDMCPPlace_h__

#include "KIDMCPCurveMath.h"		// Paths - an item's paths, as the formula doors read and write them

#include <string>
#include <vector>

namespace KIDMCPPlace
{
	struct Matrix
	{
		double a = 1.0, b = 0.0, c = 0.0, d = 1.0, tx = 0.0, ty = 0.0;
	};

	/** `home` turned by `turn` degrees about (homeX, homeY) - a point where home puts the item, its middle - and that point
		put at (x, y). The item keeps its shape: what home scales, shears and turns stays so, and the turn is added. */
	Matrix Placed(const Matrix& home, double homeX, double homeY, double x, double y, double turn);

	/** The turn a matrix shows, in degrees as rotationAngle counts them (-180 to 180): where it takes the item's own
		rightward direction. A matrix that only scales shows none. */
	double TurnOf(const Matrix& m);

	/** A matrix as a label keeps it - "1 a b c d tx ty", every number to the last bit - and read back: false for any other
		text (nothing, another version, a word, too few or too many numbers). */
	std::string Pack(const Matrix& m);
	bool Unpack(const std::string& text, Matrix& out);

	/** AN OUTLINED LINE OF TEXT FALLS APART INTO ITS LETTERS (2026-11-15): which piece each of an item's paths belongs to - for
		each path, the number of the path its piece is named by. A path lies within another - its box within the other's and
		its box's middle inside the other's outline (its anchors) - and is then the outermost such path's: an "o"'s hole is the
		"o"'s. A path within none is a piece of its own: so is an "i"'s dot, apart from its stem. */
	std::vector<size_t> Pieces(const KIDMCPCurveMath::Paths& paths);

	/** The paths of one piece - those whose entry in `pieceOf` is `piece` - turned by `turn` degrees about (homeX, homeY) and
		that point put at (x, y): the points given on the pasteboard, the paths in the item's own frame, which
		`innerToPasteboard` puts on the pasteboard. Every anchor and handle moves as the piece does. False, and nothing moved,
		for a frame squashed flat (it has no way back). */
	bool MovePiece(KIDMCPCurveMath::Paths& paths, const std::vector<size_t>& pieceOf, size_t piece, const Matrix& innerToPasteboard,
				   double homeX, double homeY, double x, double y, double turn);
}

#endif // __KIDMCPPlace_h__
