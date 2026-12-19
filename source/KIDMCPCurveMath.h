//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the arithmetic of paths (2026-11-12): a curve given as a function of one number fitted
//  with the few Bezier curves that follow it (pageItem.kesPlot / kesShape), a path's length, the part of a path between
//  two fractions of that length (pageItem.kesDrawPart) and points spaced evenly along it (pageItem.kesPointsAlong).
//
//  THE FIT (Fit). A script can sample a formula and join the samples with straight lines - thousands of points for a curve
//   that looks smooth. Here the curve is followed with cubic Beziers whose ends go the curve's own way and whose handles
//   are as long as fits its points best (least squares), each piece halved until it lies within a tolerance of the curve:
//   at 4 parts in 100,000 of its size a circle is 8 points, a heart 30, a rose of eight petals 96 (the test's --list).
//   What a plain fit gets wrong is looked for first, on a fine grid:
//    - where the curve HAS NO POINT (a value that is not a number, or wild): it breaks there, and each run is a path;
//    - where it JUMPS (floor(), a square wave): the pen lifts - the two sides are two paths;
//    - where it TURNS A CORNER or comes to a CUSP (abs(), a polygon, an astroid's points): one corner point, the pieces on
//      each side fitted to their own side.
//   A straight stretch comes out as two points with no handles.
//
//  EVERYTHING HERE IS IN ONE PLANE OF NUMBERS: the caller's (a formula's units for Fit; a page item's inner coordinates
//   for the rest). y up or down is the caller's business - except PointsAlong's angle, which says which it took.
//
//  The standard library only - no SDK header - so a test program builds and runs it outside InDesign.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPCurveMath_h__
#define __KIDMCPCurveMath_h__

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace KIDMCPCurveMath
{
	struct Pt
	{
		double x, y;
		Pt() : x(0.0), y(0.0) {}
		Pt(double ax, double ay) : x(ax), y(ay) {}
	};

	/** A path point: the anchor, and the handles the curve arrives by (in) and leaves by (out). A handle on its anchor is none. */
	struct Knot
	{
		Pt	in, at, out;
		int	kind;		///< the caller's own mark, carried and never read here (InDesign's kL / kCS / kCK); -1 on a knot made here
		Knot() : kind(-1) {}
	};

	struct Path
	{
		std::vector<Knot>	knots;
		bool				closed;
		Path() : closed(false) {}
	};
	typedef std::vector<Path> Paths;

	/** A curve as a function: the point at t - false where it has none. */
	typedef std::function<bool(double, Pt&)> Curve;

	/** Follows `curve` from `from` to `to` with Bezier paths that stay within `tolerance` of it, ADDING them to `out`: one
		path, or one for each run between the places the curve breaks or jumps. A path whose end meets its beginning is
		closed (when the curve is all one path).
		@param mostKnots the ceiling on the knots added by this call.
		@param tooMany when given: whether the ceiling is why it failed - a caller that fits several curves under one ceiling
			gives this call what is left of it, and `why` then names what was left, not the ceiling (so the caller words it).
		@return false with `why`: the curve has no point anywhere, or needs more knots than the ceiling. */
	bool Fit(const Curve& curve, double from, double to, double tolerance, size_t mostKnots, Paths& out, std::string& why, bool* tooMany = nullptr);

	// ---- The line of an equation (2026-11-15): where a value that changes from place to place is 0.

	/** A value at a place: what an equation's two sides differ by there - not a number where it has none. */
	typedef std::function<double(double x, double y)> Field;

	/** A line of straight pieces. A closed one goes on from its last point to its first. */
	struct Polyline
	{
		std::vector<Pt>	points;
		bool			closed;
		Polyline() : closed(false) {}
	};
	typedef std::vector<Polyline> Polylines;

	/** Looks for the lines where `field` is 0 inside a box, ADDING them to `out` - each a run of the places where the line
		crosses a grid laid over the box (256 cells a side), in order: closed when it comes back on itself, open where it
		leaves the box or the field stops having a value. A place where the field only changes sign - a jump, a pole - is
		no part of a line. y as the field has it (up, for a formula).
		@return false with `why`: a box of no width or height, or the field is 0 nowhere in it. */
	bool TraceLines(const Field& field, double left, double bottom, double right, double top, Polylines& out, std::string& why);

	/** Follows each of `lines` - traced from `field` by TraceLines - with Bezier paths that stay within `tolerance` of where
		the field is 0, ADDING them to `out`: between two of a line's points the places are drawn back onto the field's 0,
		as closely spaced as the bend there asks, and that line is fitted (Fit).
		@return false with `why` when they need more knots than `mostKnots`. */
	bool FitTraced(const Field& field, const Polylines& lines, double tolerance, size_t mostKnots, Paths& out, std::string& why);

	// ---- A picture of straight pieces, and a picture repeated (2026-11-15).

	/** `lines` as paths, ADDED to `out`: every point a corner, with no handle. */
	void FromPolylines(const Polylines& lines, Paths& out);

	/** `value` as a fold - how many of a picture stand round the middle: a whole number from 1 to 360.
		@return false with `why` when it is none. */
	bool WholeFold(double value, int& fold, std::string& why);

	/** A picture with its images, ADDED to `out`: with `mirror`, each path and then its image across the x axis; and
		`fold` of all that, each turned 360 / fold degrees on from the last about 0, 0 (counterclockwise where y is up).
		fold 1 and no mirror: the picture as it is.
		@return false with `why`, and nothing added: a fold that is not 1 to 360, or more knots than `mostKnots`. */
	bool Repeat(const Paths& paths, int fold, bool mirror, size_t mostKnots, Paths& out, std::string& why);

	/** The box round the curves themselves (not their handles). false when there is no knot. */
	bool Bounds(const Paths& paths, double& left, double& top, double& right, double& bottom);

	/** The length of one path, and of all of them. */
	double Length(const Path& path);
	double Length(const Paths& paths);

	/** The part of `whole` between the fractions `from` and `to` of its length.
		- Several paths are one line drawn path after path - or, with `together`, each path gives its own part.
		- 0 to 1 gives `whole` back as it is. Fractions are held to 0..1, and given the wrong way round they are turned -
		  but one closed path goes round: 0.9 to 1.1 is the part across where it begins.
		- A part of no length is one knot where the pen stands. */
	void Part(const Paths& whole, double from, double to, bool together, Paths& out);

	/** A place on a path, and the way the path is going there. */
	struct Place
	{
		double x, y;
		double angle;		///< degrees, counterclockwise as the eye sees it when y grows DOWNWARD (a page's way)
	};

	/** `count` places spaced evenly by length along `paths` (one line, path after path): the first at the beginning and the
		last at the end - or, on one closed path, `count` places round it, the first where it begins. */
	void PointsAlong(const Paths& paths, size_t count, std::vector<Place>& out);

	/** Rounds every path of `paths`, ADDING the rounded ones to `out`: the two-dimensional kin of smoothing a mesh of polygons.
		Each path is walked by its length in steps much smaller than `radius`, and every place moved to the weighted middle of
		the places within reach of it along the path (a Gaussian) - so a corner melts into a curve of about `radius`, the end of
		a thin stroke draws in and rounds, and what is straight or bends gently stays where it is. Then fitted again (Fit). A
		closed path stays closed; an open path keeps its two ends. A radius of 0, or a path of no length, gives the path back.
		@return false with `why` when the rounded paths need more knots than `mostKnots`. */
	bool Round(const Paths& paths, double radius, double tolerance, size_t mostKnots, Paths& out, std::string& why);

	/** Where a place of a path goes: (x, y) its place, u how far along its path it is (0 to 1), path the number of its path -
		false where the rule gives no place. */
	typedef std::function<bool(double x, double y, double u, size_t path, Pt& moved)> Mover;

	/** Moves every place of every path of `paths` by `move`, ADDING the warped paths to `out`: each path walked by its length
		in small steps, each place moved, and the line of moved places fitted again (Fit) - a corner of the path a corner still,
		a straight stretch bent as the rule bends it. A closed path whose end the rule leaves on its beginning stays closed.
		@return false with `why` when the rule gives no place somewhere, or the warped paths need more knots than `mostKnots`. */
	bool Warp(const Paths& paths, const Mover& move, double tolerance, size_t mostKnots, Paths& out, std::string& why);

	/** How wide a line is at a place of a path: u how far along its path the place is (0 to 1), s the length up to it,
		path the number of its path - false where the rule gives no width. */
	typedef std::function<bool(double u, double s, size_t path, double& width)> Width;

	/** The outline of a line that follows every path of `paths` and is as wide at each place as `width` says, ADDED to
		`out` - one closed path for each path that has a length: one side of the line from the path's beginning to its end,
		across the end, and the other side back (a width of 0 or less is a point). A closed path is followed from its
		beginning round to its beginning. Walked and fitted as Warp's paths are.
		@return false with `why` when the rule gives no width somewhere, no path has a length, or the outlines need more
			knots than `mostKnots`. */
	bool Taper(const Paths& paths, const Width& width, double tolerance, size_t mostKnots, Paths& out, std::string& why);

	/** The shape `amount` of the way from `first` to `second`, ADDED to `out`: at 0 the first as it is, to the last point, at 1
		the second; past either end the change carries on. ONE PATH AGAINST ONE: each is walked by its length in as many places
		and the places matched one to one - two closed paths made to go round the same way, the second begun at the place that
		brings the two nearest; two open ones end to end the nearer way - and the line between them fitted again (Fit, within 4
		parts in 100,000 of its size). SEVERAL PATHS (a letter and its holes, a word): every path of the first is paired with
		the path of the second that stands most as it does in its own shape - where in the shape it is, and how large - and a
		path left with no partner draws in to its own middle as the first shape goes (or grows out of its own, as the second
		comes), travelling with the shape.
		@return false with `why`: a shape with no path of two points and some length, more than 100 paths in one, or more
			knots than `mostKnots`. */
	bool Morph(const Paths& first, const Paths& second, double amount, size_t mostKnots, Paths& out, std::string& why);

	/** A number that changes when any knot does (FNV-1a over every double, each path's closed mark and the counts). */
	uint64_t Hash(const Paths& paths);

	/** `paths` as text that Unpack reads back to the last bit - for a label. */
	std::string Pack(const Paths& paths);
	bool Unpack(const std::string& text, Paths& paths);
}

#endif // __KIDMCPCurveMath_h__

// End, KIDMCPCurveMath.h.
