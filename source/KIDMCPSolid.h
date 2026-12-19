//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - A FLAT SHAPE PUSHED BACK TO A SOLID, and seen (2026-11-15): outlined letters as blocks,
//  the way a drawing program's "extrude" makes them. The arithmetic of pageItem.kesSolid.
//
//  WHAT COMES OUT IS WHAT TO DRAW, IN ORDER - each an ordinary path with how much light it takes:
//       the walls    one for every stretch of the outline that faces the eye - a closed path of straight pieces, the
//                    outline's stretch on the front and the same stretch on the back. A stretch ends at a corner, and
//                    where a curve has turned by 12 degrees: a round wall is a row of them, each a little lighter or
//                    darker than the last. Far ones first.
//       the face     last: the shape itself as the eye sees it (KIDMCPTurn) - its front, or its back when that faces
//                    the eye. A hole in the shape is a hole in it.
//   WHY THE FACE LAST IS RIGHT: every wall lies behind the plane of the face that shows, so nothing can stand before it.
//    Among walls far-first is right for most shapes and not for all (a wall can pass behind another and before a third).
//  WHICH SIDE OF AN OUTLINE IS THE SHAPE is told by how the outlines lie in one another, not by which way round they
//   were drawn: an outline inside an odd number of others is a hole (a path of InDesign's has no way round one can trust).
//  THE LIGHT comes from a direction - by default the left, above, before the page. A wall's shade is 0.25 where it takes
//   none and 1 where it faces the light; the door makes a tint of it.
//  AN OPEN PATH has no inside: it is a ribbon standing on the page - its one wall seen from either side, and no face.
//  REFUSED IN WORDS: a thickness below 0 or no number, what KIDMCPTurn refuses (a place at the eye), more parts than
//   `mostParts`.
//
//  No SDK. Tested outside InDesign by a test program; tried out first in
//  Python.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPSolid_h__
#define __KIDMCPSolid_h__

#include "KIDMCPCurveMath.h"
#include "KIDMCPTurn.h"

#include <cstddef>
#include <string>
#include <vector>

namespace KIDMCPSolid
{
	/** One thing to draw. */
	struct Part
	{
		KIDMCPCurveMath::Paths	paths;		///< a wall: one closed path; the face: the shape's paths
		double					shade;		///< 0.25 (no light) to 1 (facing the light)
		bool					face;		///< the shape's own face; else a wall
		double					toEye;		///< how far it stands toward the eye, on average (walls are in this order)
		Part() : shade(1.0), face(false), toEye(0.0) {}
	};

	/** Where the light comes from: x to the right, y UP, z toward the eye. Any length but 0. */
	struct Light
	{
		double	x, y, z;
		Light() : x(-0.45), y(0.55), z(0.70) {}
	};

	/** `flat` (its y going down, as a page's) pushed back `thick` - half before its plane, half behind - held as `pose`
		says round the middle and seen: ADDED to `out`, in the order to draw.
		@return false with `why`: see the head of this file. `out` is then as it was. */
	bool Solid(const KIDMCPCurveMath::Paths& flat, double middleX, double middleY, const KIDMCPTurn::Pose& pose, double thick,
			   const Light& light, double tolerance, size_t mostParts, std::vector<Part>& out, std::string& why);

	/** A wall's tint in percent from its shade (Part::shade - a shade outside 0.25 to 1 is taken as the nearer end): `dark` where it
		takes no light, `lit` where it faces it, in steps about 5 apart with both ends exact - so a round wall's rows share a few tints,
		and a tint is one command. Either end may be the larger; both the same is one tint. kesSolid's default is 100 and 30 (steps of
		exactly 5). */
	double Tint(double shade, double dark, double lit);
}

#endif // __KIDMCPSolid_h__
