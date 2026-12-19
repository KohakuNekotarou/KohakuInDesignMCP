/* kid_svg.h - the C entry points of Kohaku MCP for Adobe InDesign's SVG reader (rust/kid-svg, in kohaku_idmcp.lib).

   The plug-in's KIDMCPSvg.cpp is the one caller: it keeps the C++ interface the rest of the plug-in uses and hands
   every question on to these. The plug-in itself asks one thing - kid_svg_read. The other questions are the reader's
   parts, which the offline tests ask (a test program).

   Each question returns an answer the caller owns and gives back with kid_svg_free. An answer is never NULL unless
   there was no memory for the answer itself. kid_svg_ok says whether it is a "yes"; a "no" has its reason in
   kid_svg_why (path data's "no" also has the paths read before the fault). What an answer hands out belongs to the
   answer and is gone with it. Nothing here throws, and a fault inside the library is a "no" with a reason.

   AN ANSWER IS FLAT, and nothing in it is a pointer: a tree is its nodes in the order they are met going down, each
   saying how many children it has; a node's paths and a path's knots are a first index and a count into the arrays
   beside it; every string is a KidSvgSpan of the answer's one pool of bytes (kid_svg_pool).

   AN SVG IS BYTES, whatever they are: a name or a reason is given as it stood, and need not be UTF-8.

   Any thread may ask; an answer is used by one thread at a time. kid_svg_read does its reading on a thread of its
   own (for the stack it needs) and returns when that is done. */

#ifndef KID_SVG_H
#define KID_SVG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KidSvgAnswer KidSvgAnswer;

/* Bytes of a pool: the answer's (kid_svg_pool), or - in what kid_svg_resolve is given - the caller's. */
typedef struct KidSvgSpan
{
	size_t off, len;
} KidSvgSpan;

/* A fill or a stroke. gradient: it named a paint server (ref). current: currentColor. fallback: url(#id) came with a
   colour after it (r g b). */
typedef struct KidSvgPaint
{
	uint8_t    none, gradient, current, fallback;
	int32_t    r, g, b;
	KidSvgSpan ref;
} KidSvgPaint;

/* What a shape is drawn with. cap: 0 butt, 1 round, 2 square. join: 0 miter, 1 round, 2 bevel. r g b: the color
   property. */
typedef struct KidSvgStyle
{
	KidSvgPaint fill, stroke;
	double      stroke_width, miter_limit, opacity, fill_opacity, stroke_opacity;
	int32_t     cap, join;
	uint8_t     even_odd, hidden, display_none, invisible;
	int32_t     r, g, b;
} KidSvgStyle;

/* One thing to draw: a group (child_count nodes follow it, each with its own) or a shape (path_count paths from
   first_path). */
typedef struct KidSvgNode
{
	uint8_t     group;
	KidSvgSpan  id;
	KidSvgStyle style;
	size_t      first_path, path_count, child_count;
} KidSvgNode;

typedef struct KidSvgPath
{
	uint8_t closed;
	size_t  first_knot, knot_count;
} KidSvgPath;

/* What a read drew (paths, groups) and what it did not (text, images, other), drew flat (gradients) or drew without
   its effect (effects). */
typedef struct KidSvgReport
{
	int32_t paths, groups, text, images, other, gradients, effects;
} KidSvgReport;

/* One element of XML: attr_count attributes from first_attr, and child_count elements following it. */
typedef struct KidSvgElement
{
	KidSvgSpan name, text;
	size_t     first_attr, attr_count, child_count;
} KidSvgElement;

typedef struct KidSvgAttr
{
	KidSvgSpan name, value;
} KidSvgAttr;

/* ---- the question the plug-in asks */

/* The whole of an SVG's text read into a tree, in points - px_to_pt points to one user unit. A "yes" has kid_svg_nodes,
   kid_svg_paths, kid_svg_knots, kid_svg_size and kid_svg_report. */
KidSvgAnswer* kid_svg_read(const uint8_t* svg, size_t size, double px_to_pt);

/* ---- the reader's parts */

/* XML read into a tree: kid_svg_elements and kid_svg_attrs. */
KidSvgAnswer* kid_svg_xml(const uint8_t* text, size_t size);
/* A colour as CSS writes it: kid_svg_paint. Its "no" has no reason. */
KidSvgAnswer* kid_svg_colour(const uint8_t* value, size_t size);
/* An SVG transform list: kid_svg_matrix. */
KidSvgAnswer* kid_svg_transform(const uint8_t* value, size_t size);
/* SVG path data as cubic Beziers: kid_svg_paths and kid_svg_knots - on a "no" too, what was read before the fault. */
KidSvgAnswer* kid_svg_path_data(const uint8_t* d, size_t size);
/* The style an element is drawn with: kid_svg_style. The element's name and attributes, its parent's style (NULL: SVG's
   initial values) and the style sheets' texts are given with every string a span of pool. */
KidSvgAnswer* kid_svg_resolve(const uint8_t* pool, size_t pool_size, size_t name_off, size_t name_len, const KidSvgAttr* attrs,
                              size_t attr_count, const KidSvgStyle* parent, const KidSvgSpan* css, size_t css_count);

/* ---- what an answer holds */

int  kid_svg_ok(const KidSvgAnswer* answer);
void kid_svg_why(const KidSvgAnswer* answer, const uint8_t** text, size_t* len);
void kid_svg_pool(const KidSvgAnswer* answer, const uint8_t** bytes, size_t* len);
void kid_svg_nodes(const KidSvgAnswer* answer, const KidSvgNode** nodes, size_t* count);
void kid_svg_paths(const KidSvgAnswer* answer, const KidSvgPath** paths, size_t* count);
/* Six numbers a knot - the handle in (x, y), the point, the handle out; count is in knots. */
void kid_svg_knots(const KidSvgAnswer* answer, const double** numbers, size_t* count);
void kid_svg_elements(const KidSvgAnswer* answer, const KidSvgElement** elements, size_t* count);
void kid_svg_attrs(const KidSvgAnswer* answer, const KidSvgAttr** attrs, size_t* count);
void kid_svg_size(const KidSvgAnswer* answer, double* width, double* height);
void kid_svg_report(const KidSvgAnswer* answer, KidSvgReport* out);
void kid_svg_paint(const KidSvgAnswer* answer, KidSvgPaint* out);
void kid_svg_style(const KidSvgAnswer* answer, KidSvgStyle* out);
/* a b c d e f. */
void kid_svg_matrix(const KidSvgAnswer* answer, double out[6]);

void kid_svg_free(KidSvgAnswer* answer);

#ifdef __cplusplus
}
#endif

#endif /* KID_SVG_H */
