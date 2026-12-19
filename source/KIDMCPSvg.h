//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - SVG READ INTO SHAPES INDESIGN CAN HOLD (2026-11-16): the arithmetic behind page.kesPlaceSVG
//  and svg.kesConvertToPaths. InDesign places an SVG as a picture and has no way to make it paths - its scripting's SVG object
//  has none, its import settings are the preview and the crop.
//
//  NO SDK, so all of it is tested outside InDesign (a test program): a small XML reader (elements, attributes, text,
//   entities, CDATA - the declaration, DOCTYPE, comments and processing instructions skipped), a small CSS reader (element,
//   .class, #id, element.class, lists; specificity, order and !important), colours, transforms, and the style a shape takes.
//  WHAT IT DOES NOT DRAW is counted, never dropped quietly (Read's report).
//  THE READING ITSELF IS IN RUST since 2026-11-24 (rust/kid-svg): what is declared here hands each question on. The plug-in
//   asks Read alone; the parts before it are what the tests ask.
//  AN SVG THAT IS TOO MUCH IS REFUSED, in words (Read's and ParseXml's why): larger than 64 MB, elements nested more than 256
//   deep, more than a million elements, 100,000 style rules, two million points, or two million elements to draw once its
//   use elements are multiplied out. A tree Read gives is therefore never deeper than 256.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPSvg_h__
#define __KIDMCPSvg_h__

#include "KIDMCPCurveMath.h"		// Paths - what a shape is made of: cubic Beziers, the same knots the formula paths write

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace KIDMCPSvg
{
	struct Rgb
	{
		int	r, g, b;
		Rgb() : r(0), g(0), b(0) {}
		Rgb(int ar, int ag, int ab) : r(ar), g(ag), b(ab) {}
	};

	/** A fill or a stroke: none, or a colour. `gradient` - it named a paint server (url(#id) - `ref`): a gradient is drawn flat in
		its first stop's colour. */
	struct Paint
	{
		bool		none;
		Rgb			rgb;
		bool		gradient;
		std::string	ref;
		bool		current;		///< currentColor - the color property's value, worked out by Resolve
		bool		fallback;		///< url(#id) came with a colour after it (rgb): drawn when the reference finds no gradient
		Paint() : none(true), gradient(false), current(false), fallback(false) {}
	};

	/** An affine map in SVG's order: x' = a x + c y + e, y' = b x + d y + f. */
	struct Matrix
	{
		double	a, b, c, d, e, f;
		Matrix() : a(1.0), b(0.0), c(0.0), d(1.0), e(0.0), f(0.0) {}
		Matrix(double aa, double ab, double ac, double ad, double ae, double af) : a(aa), b(ab), c(ac), d(ad), e(ae), f(af) {}
		/** This map first, then `outer`. */
		Matrix Then(const Matrix& outer) const;
		void Apply(double& x, double& y) const;
		/** How much it makes a length larger: the square root of its determinant's size - what a stroke's width is multiplied by. */
		double Scale() const;
	};

	/** What a shape is drawn with, SVG's properties worked out (Resolve). */
	struct Style
	{
		Paint	fill, stroke;
		double	strokeWidth, miterLimit;
		double	opacity;				///< the element's own (not inherited: a group's stays on the group)
		double	fillOpacity, strokeOpacity;
		int		cap;					///< 0 butt, 1 round, 2 square
		int		join;					///< 0 miter, 1 round, 2 bevel
		bool	evenOdd;				///< fill-rule evenodd
		bool	hidden;					///< not drawn: display none, or visibility hidden
		bool	displayNone;			///< display none - nothing inside it is drawn either (not inherited)
		bool	invisible;				///< visibility hidden or collapse (inherited; a child may say visible)
		Rgb		colour;					///< the color property (inherited) - currentColor's value
		/** SVG's initial values: fill black, no stroke, width 1, miter 4, opaque, butt, miter join, nonzero, shown, color black. */
		Style();
	};

	/** One element of the SVG's XML. */
	struct Element
	{
		std::string							name;
		std::map<std::string, std::string>	attrs;
		std::string							text;			///< the character data and CDATA directly inside it (a style's rules)
		std::vector<Element>				children;
	};

	/** Reads XML into a tree. The root is the first element; a byte-order mark, the declaration, DOCTYPE (with an internal
		subset), comments and processing instructions are skipped; &lt; &gt; &amp; &quot; &apos; and &#n; &#xh; are decoded (an
		entity it does not know is kept as written). False with `why`, naming the element, when the XML is not well formed -
		`root` is then empty. */
	bool ParseXml(const std::string& text, Element& root, std::string& why);

	/** A colour as CSS writes it: #rgb, #rgba, #rrggbb, #rrggbbaa (the alpha ignored), rgb()/rgba() in numbers or percent, the 148
		CSS names in any case, none, transparent (none), currentColor (Paint::current), url(#id) with or without a fallback colour.
		False when it is none of those. */
	bool ParseColour(const std::string& value, Paint& out);

	/** An SVG transform list - matrix, translate, scale, rotate (with a centre), skewX, skewY, separated by spaces or commas. False
		with `why` on a function it does not know, a missing parenthesis or the wrong number of numbers. */
	bool ParseTransform(const std::string& value, Matrix& out, std::string& why);

	/** A style sheet's rules (the text of <style> elements). Selectors: *, element, .class, #id and their compounds (rect.a.b#c),
		comma lists; a selector with a combinator, an attribute or a pseudo-class is skipped, and so is an @-rule's block. */
	class Sheet
	{
	public:
		void Add(const std::string& css);
	private:
		friend Style Resolve(const Element& e, const Style& parent, const Sheet& sheet);
		std::vector<std::string>	fCss;		///< the texts added, in order: the reader makes its rules of them when Resolve asks
	};

	/** The style `e` is drawn with: `parent`'s inherited properties, then e's presentation attributes, the sheet's rules
		(weakest first: specificity, then order), its style attribute and the sheet's !important ones, in that order. */
	Style Resolve(const Element& e, const Style& parent, const Sheet& sheet);

	/** SVG path data as cubic Beziers, in its own coordinates: M L H V C S Q T A Z, absolute and relative, repeated without the
		letter. Exact: a quadratic is raised to a cubic exactly, an arc split into pieces of at most 90 degrees (4/3 tan(a/4) handles)
		that end exactly where the arc ends. A subpath closed by Z whose last point is its first keeps one knot there; a lone M draws
		nothing; after Z a segment without M starts from the subpath's start. False with `why` naming the command - `out` then holds
		what was read before the fault (a browser draws that much too). At most two million points. */
	bool PathData(const std::string& d, KIDMCPCurveMath::Paths& out, std::string& why);

	/** One thing to draw: a group (children) or a shape (paths and the style it is drawn with). */
	struct Node
	{
		bool					group;
		std::string				id;
		Style					style;		///< a shape's: fill and stroke resolved (a gradient as its first stop's colour), strokeWidth in
											///< points (the transforms' scale in it); a group's: its opacity
		KIDMCPCurveMath::Paths	paths;		///< a shape's, in points, y down, from the viewport's top-left
		std::vector<Node>		children;	///< a group's, back to front
		Node() : group(false) {}
	};

	/** What a read drew and what it did not. */
	struct Report
	{
		int		paths, groups;					///< shapes drawn; groups of two or more (the outermost counted when it is one)
		int		text, images, other;			///< not drawn: <text>, <image>, <foreignObject> and elements that would not read
		int		gradients;						///< fills and strokes of a gradient, drawn flat in the gradient's first colour
		int		effects;						///< shapes with clip-path, mask, filter or a marker - drawn without it
		Report() : paths(0), groups(0), text(0), images(0), other(0), gradients(0), effects(0) {}
		/** "12 path(s), 3 group(s); not drawn: 2 text, 1 image(s); 1 gradient(s) drawn flat in its first colour; ..." */
		std::string Words() const;
	};

	/** The whole of an SVG's text read into a tree, in points: `pxToPt` points to one user unit (InDesign places one as a point;
		a length with a unit is its real size - UserUnits).
		`root` is a group - its children what the <svg> holds, a group of one replaced by its child (their opacities multiplied),
		empty groups left out. `width`/`height` - the viewport in points (from width, height and viewBox; without them, the drawing's
		own extent). False with `why` when the text is no SVG (not XML, or its root not <svg>), and when it is too much (above). */
	bool Read(const std::string& svg, double pxToPt, Node& root, double& width, double& height, Report& report, std::string& why);
}

#endif // __KIDMCPSvg_h__

// End, KIDMCPSvg.h.
