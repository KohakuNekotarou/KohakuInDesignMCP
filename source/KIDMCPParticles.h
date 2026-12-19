//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - THINGS THAT FALL (2026-11-15): where each of a set of things is, and how far it has
//  turned, a number of seconds after they were let go - what app.kesFall places page items by (letters made into shapes
//  of their own, let fall like so many grains).
//
//  WORKED OUT FROM 0 SECONDS EVERY TIME, in steps of a 120th of a second: nothing is kept between two calls, the same
//   time gives the same places to the last bit, and a script may go to any time - forward for an animation, back to 0
//   for where the things stood.
//  WHAT IS WORKED OUT. Each thing is a ball as wide as the shorter side of its box. It falls (gravity), is pushed
//   sideways (wind), turns (spin); it stops at the floor and the two walls, bouncing by its `rebound`, and rolls where it
//   runs along the floor; and - with `pile` - the things push each other apart, so they heap up.
//  THE RULES are lines of `name = formula` (KIDMCPFormula's values, as text.kesStyleEach's are), worked out for each
//   thing from i (its number, from 1), n (how many), u (0 at the first, 1 at the last), x, y, w, h (where it stood and
//   how large it is):
//       start     the second it is let go                      (0)
//       vx, vy    the speed it sets off with, y UP             (0, 0)
//       spin      degrees a second, to the left                (0)
//       gravity   how fast it gains speed downward             (980 - in the units the things are given in, a second squared)
//       wind      ... and sideways                             (0)
//       rebound   how much of its speed a bounce keeps, 0 to 1 (0.3)
//       friction  how soon it stops running along the floor    (0.5)
//   and, read for the first thing and the same for all: ground (the floor's height), left, right (the walls) - the room
//   the caller gave when left out - walls (1; 0: none), pile (1; 0: the things pass through each other).
//   (Not `bounce` and `floor`: those are functions of the formula language - bounce(t), floor(x) - and a function's name
//   cannot be given a value.)
//   y is UP here, as in a formula: a caller with a page's coordinates turns them.
//
//  The standard library only - no SDK header - so a test program builds and runs it outside InDesign.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPParticles_h__
#define __KIDMCPParticles_h__

#include <cstddef>
#include <string>
#include <vector>

namespace KIDMCPParticles
{
	/** The most things one call works out, and the latest time. Past either it is refused in words. */
	const size_t kMostBodies = 2000;
	const double kLongest = 60.0;

	/** A thing as it stood: its middle, and its size. */
	struct Body
	{
		double x = 0.0, y = 0.0, w = 0.0, h = 0.0;
		bool hasGround = false;		///< it has a floor of its own - the bottom of the frame its line stands in
		double ground = 0.0;		///< ... at this height, whatever the room's and the rules' is
	};

	/** A thing at a time: its middle, and how far it has turned - degrees to the left (counterclockwise where y is up). */
	struct Pose
	{
		double x = 0.0, y = 0.0, angle = 0.0;
	};

	/** The room when the rules do not say: the floor's height, and the two walls. */
	struct Room
	{
		double floor = 0.0, left = 0.0, right = 0.0;
		/** The things are kept to their place sideways: they go up and down only - the letters of a text, which InDesign
			moves so (a baseline shift) and no other way without setting the lines again. vx, wind and the walls are then
			nothing; two things that overlap are parted upward and downward, so one comes to rest in the hollow beside
			another; and a thing that lies still stops turning. */
		bool keepX = false;
	};

	/** Where every one of `bodies` is `time` seconds after 0, into `out` (as many, in the same order).
		@return false with `why` in words a person can act on. */
	bool At(const std::vector<Body>& bodies, const std::string& rules, const Room& room, double time, std::vector<Pose>& out, std::string& why);
}

#endif // __KIDMCPParticles_h__
