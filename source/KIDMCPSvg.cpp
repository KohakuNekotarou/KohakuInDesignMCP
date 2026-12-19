//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - SVG read into shapes InDesign can hold: see KIDMCPSvg.h.
//
//  THE READING IS IN RUST (2026-11-24): rust/kid-svg, reached through the C entry points of rust/kid-capi
//   (rust/include/kid/kid_svg.h, linked as kohaku_idmcp.lib). An SVG is somebody else's bytes, read inside InDesign - so
//   the reader this file held (the XML, the CSS, colours, transforms, path data, use and viewports: 1,800 lines of C++)
//   went there, line for line, and was held against the C++ over the tests' own SVGs, the SVGs on this PC and damaged
//   ones before it went (a test program).
//   What stays here is the C++ interface, handing each question on and copying the flat answer out into the plug-in's
//   own structures - and the three things that read nothing: a matrix's arithmetic, a style's initial values, a report's
//   words.
//
//========================================================================================

#include "VCPlugInHeaders.h"		// the precompiled header; the offline test supplies a stub of the same name

#include "KIDMCPSvg.h"

#include "kid/kid_svg.h"

#include <cmath>

namespace
{

/** An answer of the Rust side's, given back when this goes. */
class Answer
{
public:
	explicit Answer(KidSvgAnswer* answer) : fAnswer(answer), fPool(nullptr), fPoolSize(0)
	{
		::kid_svg_pool(fAnswer, &fPool, &fPoolSize);
	}
	~Answer() { ::kid_svg_free(fAnswer); }

	bool Ok() const { return ::kid_svg_ok(fAnswer) != 0; }

	/** The reason of a "no". */
	std::string Why() const
	{
		const uint8_t* text = nullptr;
		size_t length = 0;
		::kid_svg_why(fAnswer, &text, &length);
		if (text != nullptr && length > 0)
			return std::string(reinterpret_cast<const char*>(text), length);
		return "the SVG reader gave no answer";		// no memory for the answer itself
	}

	/** A span of the answer's pool; nothing, when it does not lie in it. */
	std::string Text(const KidSvgSpan& span) const
	{
		if (fPool == nullptr || span.off > fPoolSize || span.len > fPoolSize - span.off)
			return std::string();
		return std::string(reinterpret_cast<const char*>(fPool) + span.off, span.len);
	}

	const KidSvgAnswer* Get() const { return fAnswer; }

private:
	Answer(const Answer&);
	Answer& operator=(const Answer&);

	KidSvgAnswer*	fAnswer;
	const uint8_t*	fPool;
	size_t			fPoolSize;
};

const uint8_t* Bytes(const std::string& s)
{
	return reinterpret_cast<const uint8_t*>(s.data());
}

KIDMCPSvg::Paint PaintOf(const Answer& answer, const KidSvgPaint& p)
{
	KIDMCPSvg::Paint out;
	out.none = p.none != 0;
	out.rgb = KIDMCPSvg::Rgb(p.r, p.g, p.b);
	out.gradient = p.gradient != 0;
	out.ref = answer.Text(p.ref);
	out.current = p.current != 0;
	out.fallback = p.fallback != 0;
	return out;
}

KIDMCPSvg::Style StyleOf(const Answer& answer, const KidSvgStyle& s)
{
	KIDMCPSvg::Style out;
	out.fill = PaintOf(answer, s.fill);
	out.stroke = PaintOf(answer, s.stroke);
	out.strokeWidth = s.stroke_width;
	out.miterLimit = s.miter_limit;
	out.opacity = s.opacity;
	out.fillOpacity = s.fill_opacity;
	out.strokeOpacity = s.stroke_opacity;
	out.cap = s.cap;
	out.join = s.join;
	out.evenOdd = s.even_odd != 0;
	out.hidden = s.hidden != 0;
	out.displayNone = s.display_none != 0;
	out.invisible = s.invisible != 0;
	out.colour = KIDMCPSvg::Rgb(s.r, s.g, s.b);
	return out;
}

/** The paths and knots of an answer. */
struct Curves
{
	const KidSvgPath*	paths;
	size_t				pathCount;
	const double*		knots;			///< six numbers a knot
	size_t				knotCount;

	explicit Curves(const Answer& answer) : paths(nullptr), pathCount(0), knots(nullptr), knotCount(0)
	{
		::kid_svg_paths(answer.Get(), &paths, &pathCount);
		::kid_svg_knots(answer.Get(), &knots, &knotCount);
	}

	/** `count` paths from `first`, appended to `out`; what does not lie in the arrays is left out. */
	void Copy(size_t first, size_t count, KIDMCPCurveMath::Paths& out) const
	{
		if (paths == nullptr || first > pathCount || count > pathCount - first)
			return;
		out.reserve(out.size() + count);
		for (size_t i = first; i < first + count; ++i)
		{
			const KidSvgPath& from = paths[i];
			KIDMCPCurveMath::Path path;
			path.closed = from.closed != 0;
			if (knots != nullptr && from.first_knot <= knotCount && from.knot_count <= knotCount - from.first_knot)
			{
				path.knots.reserve(from.knot_count);
				for (size_t k = from.first_knot; k < from.first_knot + from.knot_count; ++k)
				{
					const double* n = knots + 6 * k;
					KIDMCPCurveMath::Knot knot;
					knot.in = KIDMCPCurveMath::Pt(n[0], n[1]);
					knot.at = KIDMCPCurveMath::Pt(n[2], n[3]);
					knot.out = KIDMCPCurveMath::Pt(n[4], n[5]);
					path.knots.push_back(knot);
				}
			}
			out.push_back(path);
		}
	}
};

/** The node at `at` and what is in it, copied out; `at` is left past them. False when the nodes end too soon. */
bool NodeOf(const Answer& answer, const Curves& curves, const KidSvgNode* nodes, size_t count, size_t& at, KIDMCPSvg::Node& out)
{
	if (at >= count)
		return false;
	const KidSvgNode& from = nodes[at++];
	out.group = from.group != 0;
	out.id = answer.Text(from.id);
	out.style = StyleOf(answer, from.style);
	curves.Copy(from.first_path, from.path_count, out.paths);
	if (from.child_count > count - at)
		return false;
	out.children.resize(from.child_count);
	for (size_t i = 0; i < from.child_count; ++i)
		if (!NodeOf(answer, curves, nodes, count, at, out.children[i]))
			return false;
	return true;
}

/** The same for an element of XML. */
bool ElementOf(const Answer& answer, const KidSvgElement* elements, size_t count, const KidSvgAttr* attrs, size_t attrCount, size_t& at,
			   KIDMCPSvg::Element& out)
{
	if (at >= count)
		return false;
	const KidSvgElement& from = elements[at++];
	out.name = answer.Text(from.name);
	out.text = answer.Text(from.text);
	if (attrs != nullptr && from.first_attr <= attrCount && from.attr_count <= attrCount - from.first_attr)
		for (size_t i = from.first_attr; i < from.first_attr + from.attr_count; ++i)
			out.attrs[answer.Text(attrs[i].name)] = answer.Text(attrs[i].value);
	if (from.child_count > count - at)
		return false;
	out.children.resize(from.child_count);
	for (size_t i = 0; i < from.child_count; ++i)
		if (!ElementOf(answer, elements, count, attrs, attrCount, at, out.children[i]))
			return false;
	return true;
}

/** The strings a question is asked with, one after another: what kid_svg_resolve takes as its pool. */
class Pool
{
public:
	KidSvgSpan Add(const std::string& s)
	{
		KidSvgSpan span;
		span.off = fBytes.size();
		span.len = s.size();
		fBytes += s;
		return span;
	}
	const std::string& Get() const { return fBytes; }

private:
	std::string	fBytes;
};

KidSvgPaint PaintIn(Pool& pool, const KIDMCPSvg::Paint& p)
{
	KidSvgPaint out;
	out.none = p.none ? 1 : 0;
	out.gradient = p.gradient ? 1 : 0;
	out.current = p.current ? 1 : 0;
	out.fallback = p.fallback ? 1 : 0;
	out.r = p.rgb.r;
	out.g = p.rgb.g;
	out.b = p.rgb.b;
	out.ref = pool.Add(p.ref);
	return out;
}

}	// namespace


namespace KIDMCPSvg
{

// ---------------------------------------------------------------------------------------------------- what reads nothing

Matrix Matrix::Then(const Matrix& outer) const
{
	// outer x this: this map first, then outer's.
	return Matrix(outer.a * a + outer.c * b, outer.b * a + outer.d * b, outer.a * c + outer.c * d, outer.b * c + outer.d * d,
				  outer.a * e + outer.c * f + outer.e, outer.b * e + outer.d * f + outer.f);
}

void Matrix::Apply(double& x, double& y) const
{
	const double nx = a * x + c * y + e;
	const double ny = b * x + d * y + f;
	x = nx;
	y = ny;
}

double Matrix::Scale() const
{
	return std::sqrt(std::fabs(a * d - b * c));
}

Style::Style()
	: strokeWidth(1.0), miterLimit(4.0), opacity(1.0), fillOpacity(1.0), strokeOpacity(1.0), cap(0), join(0), evenOdd(false),
	  hidden(false), displayNone(false), invisible(false)
{
	fill.none = false;			// black
}

std::string Report::Words() const
{
	std::string s = std::to_string(paths) + " path(s), " + std::to_string(groups) + " group(s)";
	if (text > 0 || images > 0 || other > 0)
	{
		std::string not_;
		if (text > 0)
			not_ += std::to_string(text) + " text";
		if (images > 0)
			not_ += (not_.empty() ? "" : ", ") + std::to_string(images) + " image(s)";
		if (other > 0)
			not_ += (not_.empty() ? "" : ", ") + std::to_string(other) + " other element(s)";
		s += "; not drawn: " + not_;
	}
	if (gradients > 0)
		s += "; " + std::to_string(gradients) + " gradient(s) drawn flat in the first colour";
	if (effects > 0)
		s += "; " + std::to_string(effects) + " effect(s) not drawn (clip-path, mask, filter, marker)";
	return s;
}

// ---------------------------------------------------------------------------------------------------- the reader's parts

bool ParseXml(const std::string& text, Element& root, std::string& why)
{
	root = Element();
	const Answer answer(::kid_svg_xml(Bytes(text), text.size()));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	const KidSvgElement* elements = nullptr;
	const KidSvgAttr* attrs = nullptr;
	size_t count = 0, attrCount = 0, at = 0;
	::kid_svg_elements(answer.Get(), &elements, &count);
	::kid_svg_attrs(answer.Get(), &attrs, &attrCount);
	if (elements == nullptr || !ElementOf(answer, elements, count, attrs, attrCount, at, root))
	{
		root = Element();
		why = "the SVG reader's answer does not hold together";
		return false;
	}
	return true;
}

bool ParseColour(const std::string& value, Paint& out)
{
	const Answer answer(::kid_svg_colour(Bytes(value), value.size()));
	if (!answer.Ok())
		return false;
	KidSvgPaint paint;
	::kid_svg_paint(answer.Get(), &paint);
	out = PaintOf(answer, paint);
	return true;
}

bool ParseTransform(const std::string& value, Matrix& out, std::string& why)
{
	const Answer answer(::kid_svg_transform(Bytes(value), value.size()));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	double m[6] = { 1.0, 0.0, 0.0, 1.0, 0.0, 0.0 };
	::kid_svg_matrix(answer.Get(), m);
	out = Matrix(m[0], m[1], m[2], m[3], m[4], m[5]);
	return true;
}

void Sheet::Add(const std::string& css)
{
	fCss.push_back(css);
}

Style Resolve(const Element& e, const Style& parent, const Sheet& sheet)
{
	Pool pool;
	const KidSvgSpan name = pool.Add(e.name);
	std::vector<KidSvgAttr> attrs;
	attrs.reserve(e.attrs.size());
	for (std::map<std::string, std::string>::const_iterator it = e.attrs.begin(); it != e.attrs.end(); ++it)
	{
		KidSvgAttr attr;
		attr.name = pool.Add(it->first);
		attr.value = pool.Add(it->second);
		attrs.push_back(attr);
	}
	KidSvgStyle from;
	from.fill = PaintIn(pool, parent.fill);
	from.stroke = PaintIn(pool, parent.stroke);
	from.stroke_width = parent.strokeWidth;
	from.miter_limit = parent.miterLimit;
	from.opacity = parent.opacity;
	from.fill_opacity = parent.fillOpacity;
	from.stroke_opacity = parent.strokeOpacity;
	from.cap = parent.cap;
	from.join = parent.join;
	from.even_odd = parent.evenOdd ? 1 : 0;
	from.hidden = parent.hidden ? 1 : 0;
	from.display_none = parent.displayNone ? 1 : 0;
	from.invisible = parent.invisible ? 1 : 0;
	from.r = parent.colour.r;
	from.g = parent.colour.g;
	from.b = parent.colour.b;
	std::vector<KidSvgSpan> css;
	css.reserve(sheet.fCss.size());
	for (size_t i = 0; i < sheet.fCss.size(); ++i)
		css.push_back(pool.Add(sheet.fCss[i]));

	const Answer answer(::kid_svg_resolve(Bytes(pool.Get()), pool.Get().size(), name.off, name.len, attrs.empty() ? nullptr : &attrs[0], attrs.size(),
										  &from, css.empty() ? nullptr : &css[0], css.size()));
	if (!answer.Ok())
		return parent;				// no memory for the answer, or a fault inside the reader: nothing of the element's own
	KidSvgStyle style;
	::kid_svg_style(answer.Get(), &style);
	return StyleOf(answer, style);
}

bool PathData(const std::string& d, KIDMCPCurveMath::Paths& out, std::string& why)
{
	out.clear();
	const Answer answer(::kid_svg_path_data(Bytes(d), d.size()));
	const Curves curves(answer);
	curves.Copy(0, curves.pathCount, out);		// on a fault too: what was read before it
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	return true;
}

// ---------------------------------------------------------------------------------------------------- reading the whole SVG

bool Read(const std::string& svg, double pxToPt, Node& root, double& width, double& height, Report& report, std::string& why)
{
	root = Node();
	report = Report();
	width = height = 0.0;
	const Answer answer(::kid_svg_read(Bytes(svg), svg.size(), pxToPt));
	if (!answer.Ok())
	{
		why = answer.Why();
		return false;
	}
	const KidSvgNode* nodes = nullptr;
	size_t count = 0, at = 0;
	::kid_svg_nodes(answer.Get(), &nodes, &count);
	const Curves curves(answer);
	if (nodes == nullptr || !NodeOf(answer, curves, nodes, count, at, root))
	{
		root = Node();
		why = "the SVG reader's answer does not hold together";
		return false;
	}
	::kid_svg_size(answer.Get(), &width, &height);
	KidSvgReport counted;
	::kid_svg_report(answer.Get(), &counted);
	report.paths = counted.paths;
	report.groups = counted.groups;
	report.text = counted.text;
	report.images = counted.images;
	report.other = counted.other;
	report.gradients = counted.gradients;
	report.effects = counted.effects;
	return true;
}

}	// namespace KIDMCPSvg

// End, KIDMCPSvg.cpp.
