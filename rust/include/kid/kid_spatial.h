/* kid_spatial.h - the C entry points of the spatial index and the shapes (rust/kid-spatial, in kohaku_idmcp.lib).

   MANY THINGS, EACH IN A RECTANGLE - page items by their bounds - and the questions asked of where they stand: which
   overlap each other, which overlap one of them, which stand nearest to one, which stand in the same place, which hang
   out of a boundary. A question can be asked of the rectangles alone, or of the shapes: each thing's outlines - a
   path's points, each with its two handles - and how far its stroke reaches outside its path.

   THE THINGS come as one record, KidThings. All coordinates are of one space, the caller's own. A thing is named by its
   place in the list (0, 1, 2 ...), and every answer (kid.h) is whole numbers in the order the question states.
   A "no" says why: a number that is not finite, a record that does not hold together, no such thing. */

#ifndef KID_SPATIAL_H
#define KID_SPATIAL_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KidThings
{
	size_t			count;				/* how many things */
	const double*	rects;				/* count * 4: left, top, right, bottom (two corners in any order) */
	const uint32_t*	outline_counts;		/* count: how many outlines each thing has - or NULL: rectangles alone */
	const uint32_t*	point_counts;		/* one for every outline, in order: how many points it has */
	const uint8_t*	closed;				/* one for every outline: not 0 = a closed path */
	const double*	points;				/* 6 for every point, in order: left handle x y, anchor x y, right handle x y */
	const double*	reach;				/* count: how far each thing's stroke reaches outside its path - or NULL: none */
	double			tolerance;			/* how far a curve's straight pieces may leave it (0: a hundredth) */
} KidThings;

/* Every two things that overlap. by_shape 0: their rectangles; else their shapes, strokes with them (a thing with no
   outline is its rectangle). edges_count 0: an edge or a point in common is not enough. The answer: the pairs, two
   whole numbers each, the smaller first, in order. */
KidAnswer* kid_spatial_pairs(const KidThings* things, int32_t by_shape, int32_t edges_count);

/* The things the one at `of` overlaps - never itself. The answer: their places, smallest first. */
KidAnswer* kid_spatial_touching(const KidThings* things, size_t of, int32_t by_shape, int32_t edges_count);

/* The things nearest to the one at `of`, by the room between their rectangles - at most `most`, none farther than reach
   (negative: no limit), never itself. The answer: their places, nearest first; the real numbers: their distances. */
KidAnswer* kid_spatial_nearest(const KidThings* things, size_t of, size_t most, double reach);

/* The things that stand in the same place - the four sides of their rectangles agree within tolerance - in groups of
   two or more. The answer: for each group how many it holds, then their places. */
KidAnswer* kid_spatial_duplicates(const KidThings* things, double tolerance);

/* The things whose rectangles are not wholly inside boundary (four doubles): the ones that cross its edge and, with
   outside_too not 0, the ones wholly outside it. The answer: their places, smallest first. */
KidAnswer* kid_spatial_leaving(const KidThings* things, const double* boundary, int32_t outside_too);

#ifdef __cplusplus
}
#endif

#endif /* KID_SPATIAL_H */
