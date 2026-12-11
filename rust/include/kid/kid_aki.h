/* kid_aki.h - the C entry points of the aki of a composed character (rust/kid-aki, in kohaku_idmcp.lib): text.kesAki's
   arithmetic. The plug-in's KIDMCPAki.cpp reads one composed line's glyphs from the wax and the fonts into
   KidAkiGlyph and asks for their two sides.

   Lengths are points along the line. A side comes back as a percentage of the glyph's em along the line, rounded to two
   places (50 a half em, 25 a quarter), NaN where it cannot be told. Nothing here throws. */

#ifndef KID_AKI_H
#define KID_AKI_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KidAkiGlyph
{
	double  selection;                 /* the wax's selection width of the character */
	double  offset;                    /* from the selection's start to where the glyph is drawn */
	double  advance;                   /* the glyph's own advance along the line, at the run's size and scale */
	double  em;                        /* the em along the line: point size times the scale along it */
	double  empty_before, empty_after; /* the empty part of the advance before and after the body, fractions of the em */
	double  ink_from, ink_to;          /* the ink along the line from the glyph's origin */
	double  tsume;                     /* 0 to 1 */
	double  track, kern;               /* after the glyph */
	int32_t told;                      /* 0: this character cannot be told at all */
	int32_t metrics;                   /* its kerning method is Metrics */
	int32_t roman;                     /* its mojikumi class is a Roman one */
} KidAkiGlyph;

/* The empty part before and after a full-width glyph's body by its mojikumi class, for a font with no CID tsume data. */
void kid_aki_body(int32_t cls, double* before, double* after);
/* 1 when the mojikumi class is a Roman one. */
int  kid_aki_is_roman_class(int32_t cls);
/* One composed line's count glyphs, in order: before[i] and after[i]. 1 when written; 0 (nothing written) when a pointer
   is null with count above 0, or on an internal fault. */
int  kid_aki_line(const KidAkiGlyph* glyphs, size_t count, double* before, double* after);

#ifdef __cplusplus
}
#endif

#endif /* KID_AKI_H */
