//========================================================================================
//
//  KIDMCPGeometry.cpp -- see the header.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IGeometry.h"
#include "IGraphicAttributeUtils.h"	// stroke weight, alignment, end cap, colour
#include "IGraphicStyleDescriptor.h"
#include "IHierarchy.h"
#include "IPathGeometry.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISwatchUtils.h"				// GetNoneSwatchUID - a stroke of None paints nothing
#include "GraphicStylesID.h"			// IID_IGRAPHICSTYLE_DESCRIPTOR
#include "GraphicTypes.h"				// kStrokeAlignCenter / Inside / Outside, kPMButtCap / RoundCap / SquareCap
#include "PersistUtils.h"				// ::GetUIDRef
#include "PMPathPoint.h"
#include "ScriptData.h"
#include "ScriptingID.h"				// kInvalidParameterError
#include "SplineID.h"					// kSplineItemBoss - the only class whose stroke is read here
#include "TransformUtils.h"				// InnerToPasteboardMatrix
#include "Utils.h"

#include "KIDMCPScriptingDefs.h"
#include "KIDMCPDomGaps.h"				// PointArgument - a point as kesItemAt takes it
#include "KIDMCPEnumWords.h"			// AsWord - KesItemPart's members as the part's words
#include "KIDMCPGeometry.h"
#include "KIDMCPItemSize.h"			// ComposeAnchor - an anchored item's place, before it is read

#include <cmath>
#include <limits>
#include <vector>

namespace
{
	/** One path cut into lines, in pasteboard points. */
	struct Poly
	{
		std::vector<double>	x;
		std::vector<double>	y;
		bool				closed;
		double				left, top, right, bottom;	// its bounding box
		Poly() : closed(false), left(0), top(0), right(0), bottom(0) {}
	};

	/** One page item that holds a path: its paths, and the band its stroke paints (weight 0 when none does). A graphic in a frame
		(an image, an EPS - a QR code's) has no path: its own box stands for it, and its frame's paths are its crop. */
	struct Shape
	{
		std::vector<Poly>	polys;
		std::vector<Poly>	crop;			// a graphic's frame: kesContains takes only what it shows
		double				weight;
		int32				alignment;		// PMStrokeAlignment
		int32				cap;			// PMEndCap
		Shape() : weight(0), alignment(kStrokeAlignCenter), cap(kPMButtCap) {}
	};

	void Add(Poly& p, double x, double y)
	{
		if (p.x.empty())
		{
			p.left = p.right = x;
			p.top = p.bottom = y;
		}
		else
		{
			p.left = std::min(p.left, x);
			p.right = std::max(p.right, x);
			p.top = std::min(p.top, y);
			p.bottom = std::max(p.bottom, y);
		}
		p.x.push_back(x);
		p.y.push_back(y);
	}

	/** Every path of the geometry, each curve cut into lines short enough to stand for it (about 1 pt, 64 at most), in pasteboard
		points. A straight segment (its directions on its anchors) is one line. */
	void Flatten(IPathGeometry* g, const PMMatrix& m, std::vector<Poly>& out)
	{
		for (int32 p = 0; p < g->GetNumPaths(); ++p)
		{
			PMPathPointList list;
			g->GetNthPath(p, list);
			const int32 n = static_cast<int32>(list.size());
			if (n == 0)
				continue;
			Poly poly;
			poly.closed = g->IsPathClosed(p) != kFalse;
			std::vector<PMPoint> anchor(n), leftDir(n), rightDir(n);
			for (int32 j = 0; j < n; ++j)
			{
				anchor[j] = list[j].GetAnchorPoint();
				leftDir[j] = list[j].GetLeftDirPoint();
				rightDir[j] = list[j].GetRightDirPoint();
				m.Transform(&anchor[j]);
				m.Transform(&leftDir[j]);
				m.Transform(&rightDir[j]);
			}
			Add(poly, ::ToDouble(anchor[0].X()), ::ToDouble(anchor[0].Y()));
			const int32 segs = poly.closed ? n : n - 1;
			for (int32 j = 0; j < segs; ++j)
			{
				const int32 k = (j + 1) % n;
				const bool straight = (list[j].GetRightDirPoint() == list[j].GetAnchorPoint())
									  && (list[k].GetLeftDirPoint() == list[k].GetAnchorPoint());
				if (straight)
				{
					Add(poly, ::ToDouble(anchor[k].X()), ::ToDouble(anchor[k].Y()));
					continue;
				}
				const double x0 = ::ToDouble(anchor[j].X()), y0 = ::ToDouble(anchor[j].Y());
				const double x1 = ::ToDouble(rightDir[j].X()), y1 = ::ToDouble(rightDir[j].Y());
				const double x2 = ::ToDouble(leftDir[k].X()), y2 = ::ToDouble(leftDir[k].Y());
				const double x3 = ::ToDouble(anchor[k].X()), y3 = ::ToDouble(anchor[k].Y());
				const double reach = std::hypot(x1 - x0, y1 - y0) + std::hypot(x2 - x1, y2 - y1) + std::hypot(x3 - x2, y3 - y2);
				const int steps = std::max(4, std::min(64, static_cast<int>(std::ceil(reach))));
				for (int s = 1; s <= steps; ++s)
				{
					const double t = static_cast<double>(s) / steps, u = 1.0 - t;
					const double a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, d = t * t * t;
					Add(poly, a * x0 + b * x1 + c * x2 + d * x3, a * y0 + b * y1 + c * y2 + d * y3);
				}
			}
			out.push_back(poly);
		}
	}

	/** The shapes of an item: its own path - or, an item with none (a group), those of the page items in it. The stroke is read of
		a spline item only (IGraphicAttributeUtils is no door to ask every object at). */
	void ShapesOf(IDataBase* db, UID uid, std::vector<Shape>& out, int depth)
	{
		InterfacePtr<IPathGeometry> path(db, uid, UseDefaultIID());
		InterfacePtr<IGeometry> geometry(db, uid, UseDefaultIID());
		// A GROUP HAS A PATH GEOMETRY TOO, WITH NO PATH IN IT (2026-11-06, suite geometry: a group answered false at its own items'
		//  centres) - an item with no path is looked into.
		if (path != nil && geometry != nil && path->GetNumPaths() > 0)
		{
			Shape s;
			Flatten(path, ::InnerToPasteboardMatrix(geometry), s.polys);
			InterfacePtr<IGraphicStyleDescriptor> style(db, uid, IID_IGRAPHICSTYLE_DESCRIPTOR);
			Utils<IGraphicAttributeUtils> attributes;
			Utils<ISwatchUtils> swatches;
			if (db->GetClass(uid) == kSplineItemBoss && style != nil && attributes.Exists() && swatches.Exists())
			{
				PMReal weight = 0;
				UID swatch = kInvalidUID;
				if (attributes->GetStrokeWeight(weight, style) == kSuccess
					&& attributes->GetStrokeRenderingUID(swatch, style) == kSuccess
					&& swatch != kInvalidUID && swatch != swatches->GetNoneSwatchUID(db))
					s.weight = ::ToDouble(weight);
				int32 n = 0;
				if (attributes->GetStrokeAlignment(n, style) == kSuccess)
					s.alignment = n;
				if (attributes->GetLineCap(n, style) == kSuccess)
					s.cap = n;
			}
			out.push_back(s);
			return;
		}
		InterfacePtr<IHierarchy> hierarchy(db, uid, UseDefaultIID());
		if (hierarchy == nil || depth > 32)
			return;
		const size_t before = out.size();
		for (int32 i = 0; i < hierarchy->GetChildCount(); ++i)
			ShapesOf(db, hierarchy->GetChildUID(i), out, depth + 1);
		// A GRAPHIC IN A FRAME - AN IMAGE, AN EPS (2026-11-06, the dogfood: a script going through allPageItems met a QR code's EPS
		//  and was thrown "no path"): its own box, turned as it is, stands for it; its frame's path is its crop.
		if (out.size() == before && geometry != nil && depth == 0)
		{
			Shape s;
			const PMRect box = geometry->GetPathBoundingBox();
			const PMMatrix m = ::InnerToPasteboardMatrix(geometry);
			Poly poly;
			poly.closed = true;
			const PMPoint corners[4] = { PMPoint(box.Left(), box.Top()), PMPoint(box.Right(), box.Top()),
										 PMPoint(box.Right(), box.Bottom()), PMPoint(box.Left(), box.Bottom()) };
			for (int c = 0; c < 4; ++c)
			{
				PMPoint q(corners[c]);
				m.Transform(&q);
				Add(poly, ::ToDouble(q.X()), ::ToDouble(q.Y()));
			}
			s.polys.push_back(poly);
			const UID frame = hierarchy->GetParentUID();
			InterfacePtr<IPathGeometry> framePath(db, frame, UseDefaultIID());
			InterfacePtr<IGeometry> frameGeometry(db, frame, UseDefaultIID());
			if (framePath != nil && frameGeometry != nil && framePath->GetNumPaths() > 0)
				Flatten(framePath, ::InnerToPasteboardMatrix(frameGeometry), s.crop);
			out.push_back(s);
		}
	}

	/** Inside the area the paths enclose, by the nonzero rule (InDesign's - measured): each path closed by a straight line, as
		InDesign fills an open one. */
	bool InFill(const Shape& s, double x, double y)
	{
		int winding = 0;
		for (size_t i = 0; i < s.polys.size(); ++i)
		{
			const Poly& p = s.polys[i];
			if (p.x.size() < 3 || x < p.left || x > p.right || y < p.top || y > p.bottom)
				continue;
			const size_t n = p.x.size();
			for (size_t j = 0; j < n; ++j)
			{
				const size_t k = (j + 1) % n;
				const double side = (p.x[k] - p.x[j]) * (y - p.y[j]) - (x - p.x[j]) * (p.y[k] - p.y[j]);
				if (p.y[j] <= y)
				{
					if (p.y[k] > y && side > 0)
						++winding;
				}
				else if (p.y[k] <= y && side < 0)
					--winding;
			}
		}
		return winding != 0;
	}

	/** How far the point is from the path, as far as the stroke goes: an open path's end beyond its last point counts only as its
		end cap reaches (a butt cap not at all, a projecting one half the weight straight on, a round one round). */
	double StrokeDistance(const Poly& p, double x, double y, int32 cap, double half)
	{
		double best = std::numeric_limits<double>::infinity();
		const size_t n = p.x.size();
		const size_t segs = p.closed ? n : (n > 0 ? n - 1 : 0);
		for (size_t j = 0; j < segs; ++j)
		{
			const size_t k = (j + 1) % n;
			const double dx = p.x[k] - p.x[j], dy = p.y[k] - p.y[j], len2 = dx * dx + dy * dy;
			const double t = (len2 > 0) ? ((x - p.x[j]) * dx + (y - p.y[j]) * dy) / len2 : 0;
			const bool beyondStart = !p.closed && j == 0 && t < 0;
			const bool beyondEnd = !p.closed && j + 1 == segs && t > 1;
			double d = 0;
			if ((beyondStart || beyondEnd) && cap != kPMRoundCap)
			{
				if (cap != kPMSquareCap || len2 <= 0)
					continue;		// a butt end: nothing beyond it
				const double len = std::sqrt(len2);
				const double along = (beyondStart ? -t : t - 1) * len;
				if (along > half)
					continue;
				d = std::fabs(dx * (y - p.y[j]) - dy * (x - p.x[j])) / len;		// across the line, the square cap's width
			}
			else
			{
				const double c = (t < 0) ? 0 : (t > 1 ? 1 : t);
				d = std::hypot(p.x[j] + c * dx - x, p.y[j] + c * dy - y);
			}
			best = std::min(best, d);
		}
		return best;
	}

	/** In the band the stroke paints: within half the weight of the path (centred), or the whole weight on the side its alignment
		puts it (inside: in the fill area; outside: out of it - a closed path's, an open one's stroke is centred). */
	bool InStroke(const Shape& s, double x, double y)
	{
		if (s.weight <= 0)
			return false;
		for (size_t i = 0; i < s.polys.size(); ++i)
		{
			const Poly& p = s.polys[i];
			const int32 alignment = p.closed ? s.alignment : kStrokeAlignCenter;
			const double reach = (alignment == kStrokeAlignCenter) ? s.weight / 2 : s.weight;
			if (x < p.left - reach || x > p.right + reach || y < p.top - reach || y > p.bottom + reach)
				continue;
			if (StrokeDistance(p, x, y, s.cap, reach) > reach)
				continue;
			if (alignment == kStrokeAlignCenter || (alignment == kStrokeAlignInside) == InFill(s, x, y))
				return true;
		}
		return false;
	}

	/** Whether two lines (segments) meet - crossing or touching. */
	bool SegmentsMeet(double ax, double ay, double bx, double by, double cx, double cy, double dx, double dy)
	{
		const double d1 = (dx - cx) * (ay - cy) - (dy - cy) * (ax - cx);
		const double d2 = (dx - cx) * (by - cy) - (dy - cy) * (bx - cx);
		const double d3 = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
		const double d4 = (bx - ax) * (dy - ay) - (by - ay) * (dx - ax);
		if (((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0)))
			return true;
		// Touching: an end on the other line (collinear included).
		const double eps = 1e-9;
		if (std::fabs(d1) <= eps && std::min(cx, dx) - eps <= ax && ax <= std::max(cx, dx) + eps && std::min(cy, dy) - eps <= ay && ay <= std::max(cy, dy) + eps) return true;
		if (std::fabs(d2) <= eps && std::min(cx, dx) - eps <= bx && bx <= std::max(cx, dx) + eps && std::min(cy, dy) - eps <= by && by <= std::max(cy, dy) + eps) return true;
		if (std::fabs(d3) <= eps && std::min(ax, bx) - eps <= cx && cx <= std::max(ax, bx) + eps && std::min(ay, by) - eps <= cy && cy <= std::max(ay, by) + eps) return true;
		if (std::fabs(d4) <= eps && std::min(ax, bx) - eps <= dx && dx <= std::max(ax, bx) + eps && std::min(ay, by) - eps <= dy && dy <= std::max(ay, by) + eps) return true;
		return false;
	}

	/** The area a shape's closed paths enclose (an open one is the path itself, no area): InFill over those alone. */
	bool InClosedArea(const Shape& s, double x, double y)
	{
		Shape closed;
		for (size_t i = 0; i < s.polys.size(); ++i)
			if (s.polys[i].closed)
				closed.polys.push_back(s.polys[i]);
		return !closed.polys.empty() && InFill(closed, x, y);
	}

	/** Whether two shapes meet: an edge of one meets an edge of the other, or one path stands in the other's area (a path that
		crosses no edge is all inside or all outside, so its first point says which). */
	bool ShapesMeet(const Shape& a, const Shape& b)
	{
		for (size_t i = 0; i < a.polys.size(); ++i)
		{
			const Poly& p = a.polys[i];
			for (size_t j = 0; j < b.polys.size(); ++j)
			{
				const Poly& q = b.polys[j];
				if (p.right < q.left || q.right < p.left || p.bottom < q.top || q.bottom < p.top)
					continue;
				const size_t pn = p.x.size(), qn = q.x.size();
				const size_t ps = p.closed ? pn : (pn > 0 ? pn - 1 : 0), qs = q.closed ? qn : (qn > 0 ? qn - 1 : 0);
				for (size_t u = 0; u < ps; ++u)
				{
					const size_t u1 = (u + 1) % pn;
					const double l = std::min(p.x[u], p.x[u1]), r = std::max(p.x[u], p.x[u1]);
					const double t = std::min(p.y[u], p.y[u1]), bt = std::max(p.y[u], p.y[u1]);
					if (r < q.left || l > q.right || bt < q.top || t > q.bottom)
						continue;
					for (size_t v = 0; v < qs; ++v)
					{
						const size_t v1 = (v + 1) % qn;
						if (SegmentsMeet(p.x[u], p.y[u], p.x[u1], p.y[u1], q.x[v], q.y[v], q.x[v1], q.y[v1]))
							return true;
					}
				}
			}
		}
		for (size_t i = 0; i < a.polys.size(); ++i)
			if (!a.polys[i].x.empty() && InClosedArea(b, a.polys[i].x[0], a.polys[i].y[0]))
				return true;
		for (size_t j = 0; j < b.polys.size(); ++j)
			if (!b.polys[j].x.empty() && InClosedArea(a, b.polys[j].x[0], b.polys[j].y[0]))
				return true;
		return false;
	}

	const char* const kNoPath = "this item has no path to test - a rectangle, an oval, a polygon, a line, a frame of text or of a "
								"graphic, or a group of them, has";
}


ErrorCode KIDMCPGeometry::Contains(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	PMPoint where;
	IDataBase* pageDb = nil;
	const ErrorCode pointed = KIDMCPDomGaps::PointArgument(data, ScriptID(p_KIDMCPItemPoint), where, pageDb, why);
	if (pointed != kSuccess)
		return pointed;
	if (pageDb != nil && pageDb != item.GetDataBase())
	{
		why = "in [page, x, y] the page is of another document than this item's";
		return kInvalidParameterError;
	}
	bool fill = true, stroke = true;
	ScriptData partData;
	if (data->ExtractRequestData(p_KIDMCPContainsPart, partData) == kSuccess)
	{
		KIDMCPEnumWords::AsWord(partData, KIDMCPEnumWords::kItemPart);		// KesItemPart's member, or the word as before
		PMString text;
		std::string part;
		if (partData.GetPMString(text) == kSuccess)
			part = text.GetUTF8String();
		for (size_t i = 0; i < part.size(); ++i)
			if (part[i] >= 'A' && part[i] <= 'Z')
				part[i] = static_cast<char>(part[i] - 'A' + 'a');
		if (part == "fill")
			stroke = false;
		else if (part == "stroke")
			fill = false;
		else if (part != "any")
		{
			why = "part is KesItemPart.FILL (the area the path encloses), KesItemPart.STROKE (the band its stroke paints) or "
				  "KesItemPart.ANY (either - the default), or \"fill\", \"stroke\" or \"any\"";
			return kInvalidParameterError;
		}
	}
	// AN ITEM ANCHORED IN TEXT STANDS WHERE ITS TEXT WAS LAST COMPOSED (2026-12-13: asked right after a script put text in
	//  before it, kesOverlaps answered for the place it had left) - composed first, as the DOM's geometricBounds does.
	KIDMCPItemSize::ComposeAnchor(item);
	std::vector<Shape> shapes;
	ShapesOf(item.GetDataBase(), item.GetUID(), shapes, 0);
	if (shapes.empty())
	{
		why = kNoPath;
		return kInvalidParameterError;
	}
	const double x = ::ToDouble(where.X()), y = ::ToDouble(where.Y());
	bool hit = false;
	for (size_t i = 0; i < shapes.size() && !hit; ++i)
	{
		Shape crop;
		crop.polys = shapes[i].crop;
		const bool shown = shapes[i].crop.empty() || InFill(crop, x, y);		// a graphic: only what its frame shows
		hit = (fill && InFill(shapes[i], x, y) && shown) || (stroke && InStroke(shapes[i], x, y));
	}
	ScriptData out;
	out.SetBoolean(hit ? kTrue : kFalse);
	data->AppendReturnData(script, ScriptID(e_KIDMCPContains), out);
	return kSuccess;
}

ErrorCode KIDMCPGeometry::Overlaps(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	ScriptData otherData;
	InterfacePtr<IScript> other((data->ExtractRequestData(p_KIDMCPOverlapsOther, otherData) == kSuccess
								 && otherData.GetType() == ScriptData::s_object) ? otherData.QueryObject() : nil);
	if (other == nil)
	{
		why = "give the other page item";
		return kInvalidParameterError;
	}
	const UIDRef otherRef = ::GetUIDRef(other);
	if (otherRef.GetDataBase() != item.GetDataBase())
	{
		why = "the other page item is of another document";
		return kInvalidParameterError;
	}
	KIDMCPItemSize::ComposeAnchor(item);			// (as kesContains)
	KIDMCPItemSize::ComposeAnchor(otherRef);
	std::vector<Shape> a, b;
	ShapesOf(item.GetDataBase(), item.GetUID(), a, 0);
	ShapesOf(otherRef.GetDataBase(), otherRef.GetUID(), b, 0);
	if (a.empty() || b.empty())
	{
		why = std::string(a.empty() ? "this item" : "the other item") + ": " + kNoPath;
		return kInvalidParameterError;
	}
	bool meet = (otherRef == item);
	for (size_t i = 0; i < a.size() && !meet; ++i)
		for (size_t j = 0; j < b.size() && !meet; ++j)
			meet = ShapesMeet(a[i], b[j]);
	ScriptData out;
	out.SetBoolean(meet ? kTrue : kFalse);
	data->AppendReturnData(script, ScriptID(e_KIDMCPOverlaps), out);
	return kSuccess;
}

// End, KIDMCPGeometry.cpp.
