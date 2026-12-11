/* kid_draw.h - the C entry points of what draws with a formula and its paths (rust/kid-formula, in kohaku_idmcp.lib):
   a shape turned in space, a shape pushed back to a solid, an item put somewhere, a picture grown by rules, things
   that fall, and what a text draws.

   The plug-in's KIDMCPTurn.cpp, KIDMCPSolid.cpp, KIDMCPPlace.cpp, KIDMCPGrow.cpp, KIDMCPParticles.cpp and
   KIDMCPPicture.cpp are the callers, and their headers say what each question is.

   PATHS AND LINES OF STRAIGHT PIECES cross as kid_curve.h says.
   A POSE is six numbers: spin, tip, roll, scale, depth, distance.   A LIGHT is three: x, y, z.
   A MATRIX is six: a, b, c, d, tx, ty.   A THING THAT FALLS is six: x, y, w, h, 1 when it has a floor of its own, that
   floor's height.   A ROOM is four: the floor, the left wall, the right wall, 1 when the things keep their place
   sideways. */

#ifndef KID_DRAW_H
#define KID_DRAW_H

#include "kid_curve.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The answer: yes or why not, and the paths (none on a "no"). */
KidAnswer* kid_turn(const KidPaths* flat, double middle_x, double middle_y, const double pose[6], double tolerance, size_t most_knots);
/* Where one place is seen, written through seen_x and seen_y, and how far it stands toward the eye through to_eye (which
   may be NULL): 1 when it is seen. The three are left as they were when the place is at the eye or behind it. */
int32_t kid_turn_see(const double pose[6], double middle_x, double middle_y, double x, double y, double depth, double* seen_x, double* seen_y, double* to_eye);
void    kid_turn_point(const double pose[6], double x, double y, double z, double out[3]);

/* The answer: yes or why not; on a yes the whole numbers are how many parts and then, for each part, 1 when it is the
   face and its paths - the real numbers each part's shade, how far it stands toward the eye, and its paths' numbers. */
KidAnswer* kid_solid(const KidPaths* flat, double middle_x, double middle_y, const double pose[6], double thick, const double light[3], double tolerance,
                     size_t most_parts);
double     kid_solid_tint(double shade, double dark, double lit);

void       kid_place_placed(const double home[6], double home_x, double home_y, double x, double y, double turn, double out[6]);
double     kid_place_turn_of(const double matrix[6]);
/* The answer: text 0. */
KidAnswer* kid_place_pack(const double matrix[6]);
/* The answer: yes with the matrix's six numbers - no for a text that holds none. */
KidAnswer* kid_place_unpack(const uint8_t* text, size_t size);
/* The answer: a whole number a path - the number of the path its piece is named by. */
KidAnswer* kid_place_pieces(const KidPaths* paths);
/* The answer: yes with all the paths as they then are - no, and nothing moved. */
KidAnswer* kid_place_move_piece(const KidPaths* paths, const size_t* piece_of, size_t count, size_t piece, const double inner_to_pasteboard[6], double home_x,
                                double home_y, double x, double y, double turn);

int32_t    kid_grow_is_rules(const uint8_t* utf8, size_t size);
/* The answer: yes or why not; whole numbers 0 and 1 are the fold and (1 or 0) the mirror - either way - and the lines
   grown follow them (none on a "no"). */
KidAnswer* kid_grow(const uint8_t* utf8, size_t size, size_t most_points);

/* The answer: yes with three real numbers a thing (x, y, the angle) - or why not. */
KidAnswer* kid_particles_at(const double (*bodies)[6], size_t count, const uint8_t* rules, size_t size, const double room[4], double time);

/* How near a fit keeps to its curve, for a picture width by height: called back as kid_curve.h says of such functions. */
typedef double (*KidDrawTolerance)(void* context, double width, double height);
/* The answer: yes or why not; on a yes the whole numbers are how many levels and each level's paths, one after another. */
KidAnswer* kid_picture_draw(const uint8_t* utf8, size_t size, KidDrawTolerance tolerance, void* context, size_t most_knots, size_t levels);

#ifdef __cplusplus
}
#endif

#endif /* KID_DRAW_H */
