/* kid_curve.h - the C entry points of the arithmetic of paths (rust/kid-formula's curve, in kohaku_idmcp.lib).

   The plug-in's KIDMCPCurveMath.cpp is the one caller, and its header says what each question is.

   PATHS CROSS AS TWO LISTS, both ways - given as a KidPaths, answered in an answer's own two lists:
     whole numbers   how many paths; then for each path: 1 when it is closed, how many knots, and every knot's kind
     real numbers    six a knot: the handle it arrives by (x, y), the anchor (x, y), the handle it leaves by (x, y)
   LINES OF STRAIGHT PIECES cross the same way: how many lines; for each: 1 when closed, how many points - and two real
   numbers a point.

   THE CALLER'S FUNCTION (a curve, a field, a rule) is called back with the context given beside it, on the thread that
   asked, before the question returns. IT MUST COME BACK: nothing may be thrown through this library - a C++ caller
   catches what its function throws, answers "no point", and throws it again when the question has returned. A function
   may ask this library questions of its own. */

#ifndef KID_CURVE_H
#define KID_CURVE_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KidPaths
{
	const int64_t* ints;
	size_t         int_count;
	const double*  reals;
	size_t         real_count;
} KidPaths;

/* The point at t, written through x and y (which hold what the asker had there): 1 where the curve has one. */
typedef int32_t (*KidCurveAt)(void* context, double t, double* x, double* y);
/* The value at (x, y): not a number where there is none. */
typedef double (*KidCurveField)(void* context, double x, double y);
/* Where a place goes - (x, y), u of the way along path number `path` - written through moved_x and moved_y: 1 where the
   rule gives a place. */
typedef int32_t (*KidCurveMover)(void* context, double x, double y, double u, size_t path, double* moved_x, double* moved_y);
/* How wide a line is u of the way along path number `path`, s the length up to there, written through width: 1 where
   the rule gives a width. */
typedef int32_t (*KidCurveWidth)(void* context, double u, double s, size_t path, double* width);

/* The answer: yes or why not; whole number 0 is 1 when the ceiling on the knots is why not, and the paths made follow
   it (either way). */
KidAnswer* kid_curve_fit(KidCurveAt at, void* context, double from, double to, double tolerance, size_t most_knots);

/* The answer: yes or why not, and the lines found. */
KidAnswer* kid_curve_trace_lines(KidCurveField field, void* context, double left, double bottom, double right, double top);

/* Each of these answers yes or why not, and - either way - the paths made. */
KidAnswer* kid_curve_fit_traced(KidCurveField field, void* context, const KidPaths* lines, double tolerance, size_t most_knots);
KidAnswer* kid_curve_from_polylines(const KidPaths* lines);
KidAnswer* kid_curve_repeat(const KidPaths* paths, int32_t fold, int32_t mirror, size_t most_knots);
KidAnswer* kid_curve_part(const KidPaths* whole, double from, double to, int32_t together);
KidAnswer* kid_curve_round(const KidPaths* paths, double radius, double tolerance, size_t most_knots);
KidAnswer* kid_curve_warp(const KidPaths* paths, KidCurveMover mover, void* context, double tolerance, size_t most_knots);
KidAnswer* kid_curve_taper(const KidPaths* paths, KidCurveWidth width, void* context, double tolerance, size_t most_knots);
KidAnswer* kid_curve_morph(const KidPaths* first, const KidPaths* second, double amount, size_t most_knots);

/* The answer: whole number 0 is the fold - or why the value is none. */
KidAnswer* kid_curve_whole_fold(double value);
/* The answer: yes with four real numbers (left, top, right, bottom) - no when there is no knot. */
KidAnswer* kid_curve_bounds(const KidPaths* paths);
/* The answer: a real number a path, its length. */
KidAnswer* kid_curve_lengths(const KidPaths* paths);
/* The answer: three real numbers a place (x, y, the angle). */
KidAnswer* kid_curve_points_along(const KidPaths* paths, size_t count);
/* The answer: whole number 0 holds the 64 bits of the number. */
KidAnswer* kid_curve_hash(const KidPaths* paths);
/* The answer: text 0. */
KidAnswer* kid_curve_pack(const KidPaths* paths);
/* The answer: yes with the paths - no when the text is none that kid_curve_pack wrote. */
KidAnswer* kid_curve_unpack(const uint8_t* text, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* KID_CURVE_H */
