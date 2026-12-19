//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - A FLAT SHAPE TURNED IN SPACE and seen from before it (2026-11-15): the arithmetic of
//  pageItem.kesTurn. A snowflake that turns round like a coin on its edge, tips away, rolls, grows - a picture of it for
//  every angle is an animation.
//
//  THE SHAPE LIES IN THE PAGE, its middle where the axes cross. It is made `scale` times as large, rolled in its own
//   plane, spun round the upright axis and tipped round the level one - in that order - and then seen:
//       roll    degrees round the line of sight, counterclockwise as the eye sees it
//       spin    degrees round the upright axis: at 90 the shape is seen edge-on, at 180 from behind (left and right changed)
//       tip     degrees round the level axis: its top goes away from the eye
//       depth   how far before its own plane the shape lies before it is turned (in the paths' units; a plate's two
//               faces are the same shape at two depths)
//       distance  how far the eye is from the middle, in the paths' units. What is nearer is larger. 0: from endlessly
//               far - nothing is larger for being nearer.
//  EXACT WHERE IT CAN BE. A straight piece stays straight however it is seen, so a corner goes to a corner and no point
//   is added: a polygon of 768 corners is one of 768. A curved piece seen from endlessly far is the same curve with its
//   points moved; seen from near it is cut in two, again and again, until each part is within `tolerance` of what the
//   eye would see.
//  REFUSED IN WORDS: a number that is none, a scale of 0, a place of the shape at the eye or behind it (a larger
//   distance), more points than `mostKnots`.
//
//  No SDK: what a script hands in and what goes back to InDesign is KIDMCPFormulaPath's. Tested outside InDesign by
//  a test program.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPTurn_h__
#define __KIDMCPTurn_h__

#include "KIDMCPCurveMath.h"

#include <cstddef>
#include <string>

namespace KIDMCPTurn
{
	/** How the shape is held. Angles in degrees. */
	struct Pose
	{
		double	spin;
		double	tip;
		double	roll;
		double	scale;
		double	depth;
		double	distance;
		Pose() : spin(0.0), tip(0.0), roll(0.0), scale(1.0), depth(0.0), distance(0.0) {}
	};

	/** `flat` held as `pose` says round the middle (middleX, middleY) and seen: ADDED to `out`, path for path, the paths'
		y going down as a page's. A knot of `flat` keeps its kind; one made here has -1.
		@return false with `why`: see the head of this file. `out` is then as it was. */
	bool Turn(const KIDMCPCurveMath::Paths& flat, double middleX, double middleY, const Pose& pose, double tolerance, size_t mostKnots,
			  KIDMCPCurveMath::Paths& out, std::string& why);

	/** Where the eye sees ONE place of the flat shape, lying `depth` before the shape's plane (pose.depth is not read): what
		Turn does with every point, for a caller that builds more than the shape itself (a solid's walls - KIDMCPSolid).
		@param toEye how far the place stands toward the eye once the shape is held (for telling near from far).
		@return false: the place is at the eye or behind it, or no number. */
	bool See(const Pose& pose, double middleX, double middleY, double x, double y, double depth, KIDMCPCurveMath::Pt& seen, double* toEye = nullptr);

	/** Which way a direction of the flat shape's own space (x to the right, y down, z toward the eye) points once the shape
		is held as `pose` says - a wall's or a face's own way of looking, for whether it faces the eye and the light. A scale
		below 0 turns the shape through its middle, and the direction with it. Not made of length 1. */
	void Point(const Pose& pose, double x, double y, double z, double& outX, double& outY, double& outZ);
}

#endif // __KIDMCPTurn_h__
