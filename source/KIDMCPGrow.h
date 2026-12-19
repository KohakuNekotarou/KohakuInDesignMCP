//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - A PICTURE GROWN BY RULES: letters rewritten again and again, and the last row of them
//  walked by a turtle that draws (2026-11-15). What pageItem.kesPlot draws when its text has a line `start:`
//  (KIDMCPPicture), and some of the named shapes of pageItem.kesShape.
//
//  WHAT THE RULES ARE. Lines parted by ; or a new line:
//       start: F--F--F                the letters it begins with
//       F -> F+F--F+F                 a rule: every F becomes this, `depth` times over (Koch's snowflake)
//       F -> F[+F]F | F[-F]F | FF     ... or one of several, taken by the seed: the same seed, the same picture
//       angle = 60; depth = 4         values - any line that is neither: a name and = and a formula (angle = 360 / 7)
//  WHAT THE TURTLE DOES with the last row, from x, y (0, 0) and facing along x (y is up, as in a formula):
//       F G   a step forward, drawn            f g   a step forward, not drawn (the pen is lifted)
//       + -   a turn of `angle` degrees to the left, to the right          !   a turn round
//       +(n) -(n)  a turn of n degrees to the left, to the right (2026-11-18): +(22.5), -(90), +(-45) - digits and a point,
//             no letter (a letter is there to be rewritten), so the rules carry them as they are
//       [ ]   remember where it stands and which way it faces; go back there (a branch)
//       < >   the step shorter by `ratio`, longer by it
//      Every other letter does nothing: it is there to be rewritten.
//  THE VALUES: angle (90), depth (3 - how many times the letters are rewritten), ratio (2), seed (1), heading (0 - the
//   way the turtle faces to begin with, in degrees round to the left: 90 is up), lean (0), x and y (0, 0 - where the turtle
//   sets off, in steps from the picture's 0, 0, which a scale puts on the middle of the item's box: a plant whose foot is at
//   y = -40 grows up from below the middle - 2026-11-18), and fold and mirror, which KIDMCPPicture repeats the picture by. A
//   value of another name is the rules' own, for another line to work with (n = 5; angle = 360/n); one that no line reads is
//   refused - a slip of the hand (angel = 60).
//  A PICTURE STAYS WITHIN A THOUSAND MILLION STEPS of where the turtle set off (and that within as many of 0, 0): steps that
//   grow past that (a ratio of 1e300), or a lean that throws a place there, are refused - never drawn as what is no number.
//  LEAN BENDS THE PICTURE SIDEWAYS, THE MORE THE HIGHER IT STANDS above where the turtle set off: a plant in the wind, its
//   foot still and its top moving most. lean is how far to the side the highest place goes, in heights of the picture
//   (0.2: a fifth of its height to the right; below 0, to the left); a place half as high goes a quarter as far. What
//   hangs below where it began stays. With a lean every step is a point of its own - a long stem bends.
//  WHAT COMES OUT: lines of straight pieces, a corner at every turn - steps straight on are one piece; a line that ends
//   where it began is closed; a branch is a line of its own, and the stem it left goes on as one.
//
//  The standard library only - no SDK header - so a test program builds and runs it outside InDesign.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPGrow_h__
#define __KIDMCPGrow_h__

#include "KIDMCPCurveMath.h"

#include <cstddef>
#include <string>

namespace KIDMCPGrow
{
	/** The most letters a row grows to: rules that go past it are refused in words. */
	const size_t kMostLetters = 2000000;

	/** Whether `utf8` is rules and no formula: one of its lines is `start: ...`. */
	bool IsRules(const std::string& utf8);

	/** The picture `utf8` grows, ADDED to `out` in steps of 1 (y up), and the fold and mirror its values give (1 and false
		when they give none).
		@param mostPoints the ceiling on the points of the lines added by this call.
		@return false with `why` in words a person can act on; nothing is added then. */
	bool Grow(const std::string& utf8, size_t mostPoints, KIDMCPCurveMath::Polylines& out, int& fold, bool& mirror, std::string& why);
}

#endif // __KIDMCPGrow_h__
