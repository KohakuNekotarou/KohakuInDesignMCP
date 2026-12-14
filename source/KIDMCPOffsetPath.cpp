//========================================================================================
//
//  KIDMCPOffsetPath.cpp - pageItem.kesOffsetPath / kesOutlineStroke: see KIDMCPOffsetPath.h for what is used and what was measured.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "CmdUtils.h"
#include "ErrorUtils.h"
#include "IApplyMultAttributesCmdData.h"
#include "ICommand.h"
#include "ICommandSequence.h"			// IAbortableCmdSeq - the commands one undo step, rolled back together
#include "IGeometry.h"
#include "IGraphicAttributeUtils.h"
#include "IGraphicStyleAttrBossList.h"	// IGraphicStyleAttributeBossList - the item's attributes, copied
#include "IGraphicStyleDescriptor.h"
#include "IHierarchy.h"
#include "IHierarchyCmdData.h"
#include "IMultiColumnTextFrame.h"
#include "INewPageItemCmdData.h"
#include "IOffsetPath.h"
#include "IOutlineInfo.h"
#include "IPageItemAdapter.h"			// an object anchored in text: the inline wrapper its parent is
#include "IPathGeometry.h"
#include "IPathPageItem.h"
#include "IPathUtils.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISwatchUtils.h"				// GetNoneSwatchUID
#include "ITextFrameColumn.h"
#include "GenericID.h"					// kAddToHierarchyCmdBoss, kRemoveFromHierarchyCmdBoss
#include "GradientFillID.h"				// the gradients' twelve placing attributes
#include "GraphicStylesID.h"			// IID_IGRAPHICSTYLE_DESCRIPTOR, kGfxApplyMultAttributesCmdBoss
#include "GraphicTypes.h"				// kPMMiterJoin / Round / Bevel, kPMButtCap / Round / Square, kStrokeAlign...
#include "GroupID.h"					// kGroupItemBoss
#include "InstStrokeFillID.h"			// kSolidPathStrokerBoss
#include "LayerID.h"					// kSpreadLayerBoss
#include "OffsetPathID.h"				// kOffsetPathBoss, kOffsetPathTempPathGeometry
#include "PersistUtils.h"				// ::GetUIDRef
#include "PMPathPoint.h"
#include "ScriptData.h"
#include "SplineID.h"					// kSplineItemBoss, kSetSplineFramePointsCmdBoss
#include "TransformUtils.h"				// InnerToPasteboardMatrix
#include "UIDList.h"
#include "Utils.h"

#include "KIDMCPEnumWords.h"			// AsWord - EndJoin's members as the joins' words
#include "KIDMCPItemSize.h"			// ComposeAnchor - an anchored item's text composed before its place is read
#include "KIDMCPOffsetPath.h"
#include "KIDMCPScriptingDefs.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <vector>

namespace
{
	const char* const kNoPath = "this item has no path of its own - a rectangle, an oval, a polygon, a line or a frame of text or of a "
								"graphic has (a group's items, one by one)";

	/** An outline handed over as moveto, lineto, curveto and closepath, made the paths of an IPathGeometry: a point whose handles
		both lie on it is a plain point, one with a handle on one side only a corner, one with two a smooth or a corner point as its
		handles lie. */
	class Collector : public IOutlineInfo
	{
	public:
		explicit Collector(IPathGeometry* into) : fInto(into) {}
		virtual ~Collector() {}
		void BeginPath() {}
		void EndPath() { this->Flush(false); }
		void moveto(const PMReal& x, const PMReal& y) { this->Flush(false); this->Push(PMPoint(x, y)); }
		void lineto(const PMReal& x, const PMReal& y) { this->Push(PMPoint(x, y)); }
		void curveto(const PMReal& x1, const PMReal& y1, const PMReal& x2, const PMReal& y2, const PMReal& x3, const PMReal& y3)
		{
			if (fAnchor.empty())
				this->Push(PMPoint(x1, y1));
			// A straight edge handed over as a curve (the engine's kOffsetPath does: its handles on the edge, a third of the way
			// along - measured) is a straight edge: no handles a person would then see on it.
			if (Straight(fAnchor.back(), PMPoint(x1, y1), PMPoint(x2, y2), PMPoint(x3, y3)))
			{
				this->Push(PMPoint(x3, y3));
				return;
			}
			fRight.back() = PMPoint(x1, y1);
			fLeft.push_back(PMPoint(x2, y2));
			fAnchor.push_back(PMPoint(x3, y3));
			fRight.push_back(PMPoint(x3, y3));
		}
		void closepath() { this->Flush(true); }

	private:
		/** Both handles on the line from p0 to p3, between them: the curve is that line. */
		static bool Straight(const PMPoint& p0, const PMPoint& p1, const PMPoint& p2, const PMPoint& p3)
		{
			const double x0 = ::ToDouble(p0.X()), y0 = ::ToDouble(p0.Y());
			const double dx = ::ToDouble(p3.X()) - x0, dy = ::ToDouble(p3.Y()) - y0;
			const double len = std::sqrt(dx * dx + dy * dy);
			if (len < 1e-6)
				return false;
			const PMPoint handles[2] = { p1, p2 };
			for (int i = 0; i < 2; ++i)
			{
				const double hx = ::ToDouble(handles[i].X()) - x0, hy = ::ToDouble(handles[i].Y()) - y0;
				const double across = std::fabs(hx * dy - hy * dx) / len, along = (hx * dx + hy * dy) / len;
				if (across > 0.001 || along < -0.001 || along > len + 0.001)
					return false;
			}
			return true;
		}
		void Push(const PMPoint& p)
		{
			fLeft.push_back(p);
			fAnchor.push_back(p);
			fRight.push_back(p);
		}
		void Flush(bool closed)
		{
			// A closed path that came back to its first point: that last point is the first one.
			if (closed && fAnchor.size() > 1 && fAnchor.back() == fAnchor.front())
			{
				fLeft.front() = fLeft.back();
				fLeft.pop_back();
				fAnchor.pop_back();
				fRight.pop_back();
			}
			if (fAnchor.size() >= 2)
			{
				const int32 path = fInto->AddNewPath(static_cast<int32>(fAnchor.size()));
				for (size_t i = 0; i < fAnchor.size(); ++i)
				{
					const bool noLeft = (fLeft[i] == fAnchor[i]), noRight = (fRight[i] == fAnchor[i]);
					if (noLeft && noRight)
						fInto->AddPoint(path, PMPathPoint(fAnchor[i]));
					else if (noLeft || noRight)
						fInto->AddPoint(path, PMPathPoint(kCK, fLeft[i], fAnchor[i], fRight[i]));
					else
						fInto->AddPoint(path, PMPathPoint(fLeft[i], fAnchor[i], fRight[i]));
				}
				if (closed)
					fInto->ClosePath(path);
				else
					fInto->OpenPath(path);
			}
			fLeft.clear();
			fAnchor.clear();
			fRight.clear();
		}

		IPathGeometry*			fInto;
		std::vector<PMPoint>	fLeft, fAnchor, fRight;
	};

	/** A path geometry of no page item, to hand IOffsetPath and to take its answer (kOffsetPathBoss's own kind). */
	IPathGeometry* NewGeometry()
	{
		return ::CreateObject2<IPathGeometry>(kOffsetPathTempPathGeometry);
	}

	/** One path of `from` added to `into` - turned the other way round when `reversed`. */
	void AppendPath(IPathGeometry* into, IPathGeometry* from, int32 p, bool reversed)
	{
		PMPathPointList list;
		from->GetNthPath(p, list);
		if (list.size() < 2)
			return;
		const int32 path = into->AddNewPath(static_cast<int32>(list.size()));
		for (size_t i = 0; i < list.size(); ++i)
			into->AddPoint(path, list[i]);
		if (from->IsPathClosed(p))
			into->ClosePath(path);
		else
			into->OpenPath(path);
		if (reversed)
			into->ReversePath(path);
	}

	void AppendAll(IPathGeometry* into, IPathGeometry* from)
	{
		for (int32 p = 0; p < from->GetNumPaths(); ++p)
			AppendPath(into, from, p, false);
	}

	/** A path as points along it - its anchors, and a curve cut in eight - enough to tell which way it turns and what it lies in. */
	std::vector<PMPoint> Flat(IPathGeometry* g, int32 p)
	{
		std::vector<PMPoint> out;
		const int32 n = g->GetNumPoints(p);
		const bool closed = (g->IsPathClosed(p) != kFalse);
		for (int32 i = 0; i < n; ++i)
		{
			const PMPathPoint a = g->GetNthPoint(p, i);
			out.push_back(a.GetAnchorPoint());
			if (!closed && i == n - 1)
				break;
			const PMPathPoint b = g->GetNthPoint(p, (i + 1) % n);
			if (a.GetRightDirPoint() == a.GetAnchorPoint() && b.GetLeftDirPoint() == b.GetAnchorPoint())
				continue;
			const double x0 = ::ToDouble(a.GetAnchorPoint().X()), y0 = ::ToDouble(a.GetAnchorPoint().Y());
			const double x1 = ::ToDouble(a.GetRightDirPoint().X()), y1 = ::ToDouble(a.GetRightDirPoint().Y());
			const double x2 = ::ToDouble(b.GetLeftDirPoint().X()), y2 = ::ToDouble(b.GetLeftDirPoint().Y());
			const double x3 = ::ToDouble(b.GetAnchorPoint().X()), y3 = ::ToDouble(b.GetAnchorPoint().Y());
			for (int s = 1; s < 8; ++s)
			{
				const double t = s / 8.0, u = 1.0 - t;
				const double c0 = u * u * u, c1 = 3 * u * u * t, c2 = 3 * u * t * t, c3 = t * t * t;
				out.push_back(PMPoint(c0 * x0 + c1 * x1 + c2 * x2 + c3 * x3, c0 * y0 + c1 * y1 + c2 * y2 + c3 * y3));
			}
		}
		return out;
	}

	double Area(const std::vector<PMPoint>& v)
	{
		double a = 0;
		for (size_t i = 0; i < v.size(); ++i)
		{
			const PMPoint& p = v[i];
			const PMPoint& q = v[(i + 1) % v.size()];
			a += ::ToDouble(p.X()) * ::ToDouble(q.Y()) - ::ToDouble(q.X()) * ::ToDouble(p.Y());
		}
		return a / 2;
	}

	/** Inside a closed polygon, by the even-odd rule. */
	bool Inside(const std::vector<PMPoint>& v, const PMPoint& q)
	{
		bool in = false;
		const double x = ::ToDouble(q.X()), y = ::ToDouble(q.Y());
		for (size_t i = 0, j = v.size() - 1; i < v.size(); j = i++)
		{
			const double xi = ::ToDouble(v[i].X()), yi = ::ToDouble(v[i].Y());
			const double xj = ::ToDouble(v[j].X()), yj = ::ToDouble(v[j].Y());
			if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi)
				in = !in;
		}
		return in;
	}

	/** Every closed path of `g` turned by what it is - an outline (inside an even number of the others) one way, a hole the other -
		and all of them the other way round when `inverted`. The nonzero rule InDesign fills by then fills the outlines and leaves the
		holes whichever way each was drawn, and an inverted set added to a set of outlines takes its area away. */
	void Orient(IPathGeometry* g, bool inverted)
	{
		const int32 n = g->GetNumPaths();
		std::vector<std::vector<PMPoint> > flat(n);
		for (int32 p = 0; p < n; ++p)
			flat[p] = Flat(g, p);
		std::vector<bool> flip(n, false);
		for (int32 p = 0; p < n; ++p)
		{
			if (!g->IsPathClosed(p) || flat[p].size() < 3)
				continue;
			int depth = 0;
			for (int32 q = 0; q < n; ++q)
				if (q != p && g->IsPathClosed(q) && flat[q].size() >= 3 && Inside(flat[q], flat[p][0]))
					++depth;
			const bool outline = ((depth % 2) == 0) != inverted;
			flip[p] = ((Area(flat[p]) > 0) != outline);
		}
		for (int32 p = 0; p < n; ++p)
			if (flip[p])
				g->ReversePath(p);
	}

	/** IOffsetPath's answer in a new path geometry - nil when the engine failed. */
	IPathGeometry* Moved(IPathGeometry* source, const PMReal& amount, IOffsetPath::OffsetStyle style, int32 join, int32 cap,
						 const PMReal& miter)
	{
		InterfacePtr<IOffsetPath> engine(::CreateObject2<IOffsetPath>(kOffsetPathBoss));
		InterfacePtr<IPathGeometry> out(NewGeometry());
		if (engine == nil || out == nil)
			return nil;
		Collector into(out);
		if (engine->OffsetPath(source, &into, amount, style, join, cap, miter, kTrue) != kSuccess)
			return nil;
		return out.forget();
	}

	double Distance2(const PMPoint& a, const PMPoint& b)
	{
		const double dx = ::ToDouble(a.X()) - ::ToDouble(b.X()), dy = ::ToDouble(a.Y()) - ::ToDouble(b.Y());
		return dx * dx + dy * dy;
	}

	/** A path's points the other way round: the order reversed, each point's two handles swapped. */
	void Reverse(PMPathPointList& list)
	{
		std::reverse(list.begin(), list.end());
		for (size_t i = 0; i < list.size(); ++i)
		{
			const PMPathPoint p = list[i];
			if (p.GetAnchorType() != kL)
				list[i] = PMPathPoint(p.GetAnchorType(), p.GetRightDirPoint(), p.GetAnchorPoint(), p.GetLeftDirPoint());
		}
	}

	/** (to - from) made one long; (0, 0) when they are one point. */
	PMPoint Unit(const PMPoint& from, const PMPoint& to)
	{
		const double dx = ::ToDouble(to.X()) - ::ToDouble(from.X()), dy = ::ToDouble(to.Y()) - ::ToDouble(from.Y());
		const double len = std::sqrt(dx * dx + dy * dy);
		return (len > 1e-9) ? PMPoint(dx / len, dy / len) : PMPoint(0, 0);
	}

	/** The way an open path leaves itself at an end - on past its last point (atEnd), or back out of its first - as its last curve
		runs there (the handle at that end, or the one before it, or the straight line). (0, 0) for a path of one place. */
	PMPoint Leaving(const PMPathPointList& path, bool atEnd)
	{
		const size_t n = path.size();
		const PMPathPoint& at = atEnd ? path[n - 1] : path[0];
		const PMPathPoint& next = atEnd ? path[n - 2] : path[1];
		const PMPoint candidates[3] = { atEnd ? at.GetLeftDirPoint() : at.GetRightDirPoint(),
										atEnd ? next.GetRightDirPoint() : next.GetLeftDirPoint(), next.GetAnchorPoint() };
		for (int k = 0; k < 3; ++k)
		{
			const PMPoint u = Unit(candidates[k], at.GetAnchorPoint());
			if (u.X() != 0 || u.Y() != 0)
				return u;
		}
		return PMPoint(0, 0);
	}

	/** The cap from `from` (the last point of one side) to `to` (the first of the other) round the path's end `end`, leaving the
		path the way `t` goes: a butt cap is the straight line between them; a projecting cap goes half the width on past the end; a
		round one is a half circle round the end (two quarters, each a Bezier with handles 0.5523 of the radius). The points between
		are added to `out`; `from` and `to` are given the handles a round cap needs. */
	void Cap(std::vector<PMPathPoint>& out, PMPathPoint& from, PMPathPoint& to, const PMPoint& end, const PMPoint& t, double r, int32 cap)
	{
		const PMPoint a = from.GetAnchorPoint(), b = to.GetAnchorPoint();
		const double tx = ::ToDouble(t.X()), ty = ::ToDouble(t.Y());
		const double ax = ::ToDouble(a.X()), ay = ::ToDouble(a.Y()), bx = ::ToDouble(b.X()), by = ::ToDouble(b.Y());
		if (cap == kPMSquareCap)
		{
			out.push_back(PMPathPoint(PMPoint(ax + tx * r, ay + ty * r)));
			out.push_back(PMPathPoint(PMPoint(bx + tx * r, by + ty * r)));
			return;
		}
		if (cap != kPMRoundCap)
			return;
		const double k = 0.5522847498 * r;
		const double ex = ::ToDouble(end.X()), ey = ::ToDouble(end.Y());
		const PMPoint u = Unit(end, a);		// from the end to the side the cap starts on
		const double ux = ::ToDouble(u.X()), uy = ::ToDouble(u.Y());
		const PMPoint apex(ex + tx * r, ey + ty * r);
		from = PMPathPoint(kCK, from.GetLeftDirPoint(), a, PMPoint(ax + tx * k, ay + ty * k));
		out.push_back(PMPathPoint(kCS, PMPoint(::ToDouble(apex.X()) + ux * k, ::ToDouble(apex.Y()) + uy * k), apex,
								  PMPoint(::ToDouble(apex.X()) - ux * k, ::ToDouble(apex.Y()) - uy * k)));
		to = PMPathPoint(kCK, PMPoint(bx + tx * k, by + ty * k), b, to.GetRightDirPoint());
	}

	/** The band an open path's stroke of half-width `half` paints: its two sides (kOffsetPath + and -) joined at its ends by `cap`,
		as one closed path added to `into`. False when the engine gave a side as anything but one open path. */
	bool Band(IPathGeometry* line, const PMReal& half, int32 join, int32 cap, const PMReal& miter, IPathGeometry* into)
	{
		InterfacePtr<IPathGeometry> left(Moved(line, half, IOffsetPath::kOffsetPath, join, cap, miter));
		InterfacePtr<IPathGeometry> right(Moved(line, -half, IOffsetPath::kOffsetPath, join, cap, miter));
		if (left == nil || right == nil || left->GetNumPaths() != 1 || right->GetNumPaths() != 1)
			return false;
		PMPathPointList l, r, c;
		left->GetNthPath(0, l);
		right->GetNthPath(0, r);
		line->GetNthPath(0, c);
		if (l.size() < 2 || r.size() < 2 || c.size() < 2)
			return false;
		// Each side as the line runs (the engine kept the line's direction where it was measured; a side handed back the other way
		// round is turned, so that each cap joins the two sides' ends at the line's own end).
		if (Distance2(l.front().GetAnchorPoint(), c.front().GetAnchorPoint()) > Distance2(l.front().GetAnchorPoint(), c.back().GetAnchorPoint()))
			Reverse(l);
		if (Distance2(r.front().GetAnchorPoint(), c.front().GetAnchorPoint()) > Distance2(r.front().GetAnchorPoint(), c.back().GetAnchorPoint()))
			Reverse(r);
		const PMPoint leavingEnd = Leaving(c, true), leavingStart = Leaving(c, false);
		if ((leavingEnd.X() == 0 && leavingEnd.Y() == 0) || (leavingStart.X() == 0 && leavingStart.Y() == 0))
			return false;
		const double radius = ::ToDouble(half);
		// One side forward, the end cap, the other side backward (each point's handles swapped), the start cap.
		std::vector<PMPathPoint> back;
		for (size_t i = r.size(); i-- > 0;)
		{
			const PMPathPoint& p = r[i];
			if (p.GetAnchorType() == kL)
				back.push_back(PMPathPoint(p.GetAnchorPoint()));
			else
				back.push_back(PMPathPoint(p.GetAnchorType(), p.GetRightDirPoint(), p.GetAnchorPoint(), p.GetLeftDirPoint()));
		}
		std::vector<PMPathPoint> out(l.begin(), l.end() - 1);
		PMPathPoint sideEnd = l.back(), otherFirst = back.front();
		std::vector<PMPathPoint> endCap;
		Cap(endCap, sideEnd, otherFirst, c.back().GetAnchorPoint(), leavingEnd, radius, cap);
		out.push_back(sideEnd);
		out.insert(out.end(), endCap.begin(), endCap.end());
		out.push_back(otherFirst);
		out.insert(out.end(), back.begin() + 1, back.end() - 1);
		PMPathPoint otherEnd = back.back(), sideFirst = out.front();
		std::vector<PMPathPoint> startCap;
		Cap(startCap, otherEnd, sideFirst, c.front().GetAnchorPoint(), leavingStart, radius, cap);
		out.push_back(otherEnd);
		out.insert(out.end(), startCap.begin(), startCap.end());
		out.front() = sideFirst;
		const int32 path = into->AddNewPath(static_cast<int32>(out.size()));
		for (size_t i = 0; i < out.size(); ++i)
			into->AddPoint(path, out[i]);
		into->ClosePath(path);
		return true;
	}

	/** The item's outline with its corner options in it, in its inner coordinates (the corners' curves, as InDesign draws them). */
	bool ReadOutline(const UIDRef& item, IPathGeometry* into)
	{
		InterfacePtr<IPathPageItem> pathItem(item, UseDefaultIID());
		if (pathItem == nil)
			return false;
		Collector take(into);
		pathItem->GetOutlineInfo(&take);
		return into->GetNumPaths() > 0;
	}

	/** An item's stroke as its graphic attributes say (its own and its object style's). */
	struct StrokeLook
	{
		PMReal	weight, tint, miter;
		UID		swatch;
		bool16	overprint;
		int32	join, cap, alignment;
		ClassID	line, startEnd, endEnd;
		StrokeLook() : weight(0), tint(100), miter(4), swatch(kInvalidUID), overprint(kFalse), join(kPMMiterJoin), cap(kPMButtCap),
					   alignment(kStrokeAlignCenter), line(kInvalidClass), startEnd(kInvalidClass), endEnd(kInvalidClass) {}
	};

	bool ReadLook(const UIDRef& item, StrokeLook& look)
	{
		InterfacePtr<IGraphicStyleDescriptor> style(item, IID_IGRAPHICSTYLE_DESCRIPTOR);
		Utils<IGraphicAttributeUtils> attrs;
		if (style == nil || !attrs.Exists())
			return false;
		UID lineStyle = kInvalidUID;
		attrs->GetStrokeWeight(look.weight, style);
		attrs->GetStrokeRenderingUID(look.swatch, style);
		attrs->GetStrokeTint(look.tint, style);
		attrs->GetOverprintStroke(look.overprint, style);
		attrs->GetJoinType(look.join, style);
		attrs->GetLineCap(look.cap, style);
		attrs->GetMiterLimit(look.miter, style);
		attrs->GetStrokeAlignment(look.alignment, style);
		attrs->GetLineImplementation(look.line, lineStyle, style);
		attrs->GetLineEndStartImplementation(look.startEnd, style);
		attrs->GetLineEndEndImplementation(look.endEnd, style);
		return true;
	}

	/** Where a new item made beside `item` goes: the spread layer or the group the item is in - or, for an item inside another (a
		graphic in a frame, an object anchored in text), the one that other item is in - and which of its children it goes next to. */
	bool PlaceBeside(const UIDRef& item, UIDRef& parent, UIDRef& beside, std::string& why)
	{
		IDataBase* const db = item.GetDataBase();
		UID child = item.GetUID();
		for (int depth = 0; depth < 32 && child != kInvalidUID; ++depth)
		{
			InterfacePtr<IHierarchy> hierarchy(db, child, UseDefaultIID());
			const UID up = (hierarchy != nil) ? hierarchy->GetParentUID() : kInvalidUID;
			if (up == kInvalidUID)
				return false;
			// An object anchored in text: its parent is the inline's wrapper, which no spread holds (measured 2026-11-08 with a probe).
			// The text frame its anchor is composed in stands for it - the spline of that frame, as the Layers
			// panel shows it for the object's parent (LayerPanelTreeViewAdapter.cpp).
			InterfacePtr<IPageItemAdapter> inlineWrapper(db, up, UseDefaultIID());
			if (inlineWrapper != nil)
			{
				InterfacePtr<ITextFrameColumn> column(inlineWrapper->QueryTextFrame());
				if (column == nil)
				{
					why = "this item is anchored in text no frame shows (overset) - there is no spread to put a new item on";
					return false;
				}
				InterfacePtr<IMultiColumnTextFrame> frame(column->QueryMultiColumnTextFrame());
				InterfacePtr<IHierarchy> frameHierarchy(frame != nil ? static_cast<IPMUnknown*>(frame) : static_cast<IPMUnknown*>(column),
														UseDefaultIID());
				child = (frameHierarchy != nil) ? frameHierarchy->GetParentUID() : kInvalidUID;
				continue;
			}
			const ClassID cls = db->GetClass(up);
			if (cls == kSpreadLayerBoss || cls == kGroupItemBoss)
			{
				parent = UIDRef(db, up);
				beside = UIDRef(db, child);
				return true;
			}
			child = up;
		}
		return false;
	}

	/** The paths (pasteboard points) made a page item in `parent`, behind `beside` or in front of it. A nil UIDRef, and why, when a
		command failed. */
	UIDRef Make(IPathGeometry* paths, const UIDRef& parent, const UIDRef& beside, bool inFront, std::string& why)
	{
		const UIDRef none(nil, kInvalidUID);
		PMPathPointList first;
		paths->GetNthPath(0, first);
		Utils<IPathUtils> pathUtils;
		const UIDRef made = pathUtils.Exists() ? pathUtils->CreateSpline(parent, first, INewPageItemCmdData::kDefaultGraphicAttributes, kTrue,
																	   paths->IsPathClosed(0), Transform::PasteboardCoordinates())
											   : none;
		if (made.GetDataBase() == nil || made.GetUID() == kInvalidUID)
		{
			why = "InDesign did not make the new item - is its layer locked?";
			return none;
		}
		// A second path on: the whole of them given to the item, in its own coordinates (CGraphicPlaceBehavior's way of setting a path).
		if (paths->GetNumPaths() > 1)
		{
			InterfacePtr<IGeometry> geometry(made, UseDefaultIID());
			InterfacePtr<ICommand> set(CmdUtils::CreateCommand(kSetSplineFramePointsCmdBoss));
			InterfacePtr<IPathGeometry> setPaths(set, IID_IPATHGEOMETRY);
			if (geometry == nil || set == nil || setPaths == nil)
			{
				why = "InDesign's command to set a path could not be made";
				return none;
			}
			setPaths->CopyPath(paths);
			setPaths->TransformPath(::InnerToPasteboardMatrix(geometry).Inverse());
			set->SetItemList(UIDList(made));
			if (CmdUtils::ProcessCommand(set) != kSuccess)
			{
				why = "InDesign did not give the new item its paths";
				return none;
			}
		}
		// Its place among its siblings: IHierarchy's first child is the one at the back, so the item's own index is just behind it.
		InterfacePtr<IHierarchy> parentHierarchy(parent, UseDefaultIID());
		InterfacePtr<IHierarchy> besideHierarchy(beside, UseDefaultIID());
		InterfacePtr<ICommand> remove(CmdUtils::CreateCommand(kRemoveFromHierarchyCmdBoss));
		InterfacePtr<ICommand> add(CmdUtils::CreateCommand(kAddToHierarchyCmdBoss));
		InterfacePtr<IHierarchyCmdData> addData(add, UseDefaultIID());
		if (parentHierarchy == nil || besideHierarchy == nil || remove == nil || add == nil || addData == nil)
		{
			why = "InDesign's commands to place the new item could not be made";
			return none;
		}
		remove->SetItemList(UIDList(made));
		if (CmdUtils::ProcessCommand(remove) != kSuccess)
		{
			why = "InDesign did not take the new item out to place it";
			return none;
		}
		K2Vector<int32> indexes;
		indexes.push_back(parentHierarchy->GetChildIndex(besideHierarchy) + (inFront ? 1 : 0));
		addData->SetParent(UIDList(parent));
		addData->SetIndexInParent(indexes);
		add->SetItemList(UIDList(made));
		if (CmdUtils::ProcessCommand(add) != kSuccess)
		{
			why = "InDesign did not put the new item next to this one";
			return none;
		}
		return made;
	}

	/** Where a gradient lies, as a descriptor holds it - in its item's inner coordinates: the start (a linear gradient's) or centre
		(a radial one's), the length and angle, the radius, and the highlight's length and angle from the centre. Each read on its
		own: a descriptor may hold some and not others. */
	struct GradientPlace
	{
		bool	hasAngle, hasLength, hasCenter, hasRadius, hasHiliteLength, hasHiliteAngle;
		PMReal	angle, length, radius, hiliteLength, hiliteAngle;
		PMPoint	center;
		GradientPlace() : hasAngle(false), hasLength(false), hasCenter(false), hasRadius(false), hasHiliteLength(false), hasHiliteAngle(false),
						  angle(0), length(0), radius(0), hiliteLength(0), hiliteAngle(0) {}
	};

	GradientPlace ReadGradient(IGraphicAttributeUtils* attrs, IGraphicStyleDescriptor* d, bool fill)
	{
		GradientPlace g;
		g.hasAngle = (fill ? attrs->GetGradientFillAngle(g.angle, d) : attrs->GetGradientStrokeAngle(g.angle, d)) == kSuccess;
		g.hasLength = (fill ? attrs->GetGradientFillLength(g.length, d) : attrs->GetGradientStrokeLength(g.length, d)) == kSuccess;
		g.hasCenter = (fill ? attrs->GetGradientFillGradCenter(g.center, d) : attrs->GetGradientStrokeGradCenter(g.center, d)) == kSuccess;
		g.hasRadius = (fill ? attrs->GetGradientFillRadius(g.radius, d) : attrs->GetGradientStrokeRadius(g.radius, d)) == kSuccess;
		g.hasHiliteLength = (fill ? attrs->GetGradientFillHiliteLength(g.hiliteLength, d) : attrs->GetGradientStrokeHiliteLength(g.hiliteLength, d)) == kSuccess;
		g.hasHiliteAngle = (fill ? attrs->GetGradientFillHiliteAngle(g.hiliteAngle, d) : attrs->GetGradientStrokeHiliteAngle(g.hiliteAngle, d)) == kSuccess;
		return g;
	}

	/** The point `length` from `from` at `degrees` - and back: a length and an angle. One convention both ways, so whatever way
		InDesign turns its angles, a placing moved by a translation comes back as it was and one moved by a turn turns with it. */
	PMPoint Along(const PMPoint& from, const PMReal& length, const PMReal& degrees)
	{
		const double r = ::ToDouble(degrees) * 3.14159265358979323846 / 180.0;
		return PMPoint(from.X() + length * std::cos(r), from.Y() - length * std::sin(r));
	}

	void Polar(const PMPoint& from, const PMPoint& to, PMReal& length, PMReal& degrees)
	{
		const double dx = ::ToDouble(to.X() - from.X()), dy = ::ToDouble(to.Y() - from.Y());
		length = std::sqrt(dx * dx + dy * dy);
		degrees = std::atan2(-dy, dx) * 180.0 / 3.14159265358979323846;
	}

	/** A placing in one item's inner coordinates made the same on the pasteboard in another's: the start or centre, the point the
		length and angle reach, the radius's rim and the highlight each carried through the pasteboard. */
	GradientPlace MovedGradient(const GradientPlace& g, IGeometry* from, IGeometry* to)
	{
		GradientPlace m = g;
		const PMPoint origin = g.hasCenter ? g.center : PMPoint(0, 0);
		PMPoint start = origin, end = Along(origin, g.length, g.angle), rim(origin.X() + g.radius, origin.Y()),
				hilite = Along(origin, g.hiliteLength, g.hiliteAngle);
		PMPoint* const points[4] = { &start, &end, &rim, &hilite };
		for (int i = 0; i < 4; ++i)
		{
			::TransformInnerPointToPasteboard(from, points[i]);
			::TransformPasteboardPointToInner(to, points[i]);
		}
		if (g.hasCenter)
			m.center = start;
		if (g.hasLength && g.hasAngle)
			Polar(start, end, m.length, m.angle);
		if (g.hasRadius)
		{
			PMReal unused = 0;
			Polar(start, rim, m.radius, unused);
		}
		if (g.hasHiliteLength && g.hasHiliteAngle)
			Polar(start, hilite, m.hiliteLength, m.hiliteAngle);
		return m;
	}

	void AddGradient(IGraphicAttributeUtils* attrs, const GradientPlace& g, bool fill, IGraphicStyleAttributeBossList* list)
	{
		if (g.hasAngle)
			fill ? attrs->AddGradientFillAngleAttribute(g.angle, list) : attrs->AddGradientStrokeAngleAttribute(g.angle, list);
		if (g.hasLength)
			fill ? attrs->AddGradientFillLengthAttribute(g.length, list) : attrs->AddGradientStrokeLengthAttribute(g.length, list);
		if (g.hasCenter)
			fill ? attrs->AddGradientFillGradCenterAttribute(g.center, list) : attrs->AddGradientStrokeGradCenterAttribute(g.center, list);
		if (g.hasRadius)
			fill ? attrs->AddGradientFillRadiusAttribute(g.radius, list) : attrs->AddGradientStrokeRadiusAttribute(g.radius, list);
		if (g.hasHiliteLength)
			fill ? attrs->AddGradientFillHiliteLengthAttribute(g.hiliteLength, list) : attrs->AddGradientStrokeHiliteLengthAttribute(g.hiliteLength, list);
		if (g.hasHiliteAngle)
			fill ? attrs->AddGradientFillHiliteAngleAttribute(g.hiliteAngle, list) : attrs->AddGradientStrokeHiliteAngleAttribute(g.hiliteAngle, list);
	}

	ErrorCode ApplyAttributes(IGraphicStyleAttributeBossList* list, const UIDRef& made)
	{
		InterfacePtr<ICommand> apply(CmdUtils::CreateCommand(kGfxApplyMultAttributesCmdBoss));
		InterfacePtr<IApplyMultAttributesCmdData> applyData(apply, UseDefaultIID());
		if (apply == nil || applyData == nil)
			return kFailure;
		applyData->SetAttributes(list);
		apply->SetItemList(UIDList(made));
		return CmdUtils::ProcessCommand(apply);
	}

	/** The item's graphic attributes given to `made` - without its corner options (the outline it was made from has its corners in
		already). An outlined stroke: filled as the stroke was painted, and no stroke. The attribute list and the command are
		SnpGraphicHelper's (kGfxApplyMultAttributesCmdBoss). */
	ErrorCode CopyLook(const UIDRef& item, const UIDRef& made, bool outline, const StrokeLook& look)
	{
		InterfacePtr<IGraphicStyleDescriptor> descriptor(item, IID_IGRAPHICSTYLE_DESCRIPTOR);
		Utils<IGraphicAttributeUtils> attrs;
		Utils<ISwatchUtils> swatches;
		if (descriptor == nil || !attrs.Exists() || !swatches.Exists())
			return kFailure;
		InterfacePtr<IGraphicStyleAttributeBossList> list(descriptor->CreateDescriptorCopy());
		if (list == nil)
			return kFailure;
		// AddAttribute adds nothing where the list holds that attribute already (IGraphicStyleAttrBossList.h): the copy's own corners
		// and paint are taken out first, or they stay as they were (measured 2026-11-08: the corners and the fill and stroke were
		// the item's, not these).
		const ClassID cornerAttributes[4] = { kGraphicStyleCornerImplAttrBoss, kGraphicStyleLiveCornerTRImplAttrBoss,
											  kGraphicStyleLiveCornerBLImplAttrBoss, kGraphicStyleLiveCornerBRImplAttrBoss };
		for (int k = 0; k < 4; ++k)
			list->RemoveAttribute(cornerAttributes[k]);
		const IGraphicAttributeUtils::CornerType corners[5] = { IGraphicAttributeUtils::kSimpleCorner, IGraphicAttributeUtils::kLiveTopLeftCorner,
																IGraphicAttributeUtils::kLiveTopRightCorner, IGraphicAttributeUtils::kLiveBottomLeftCorner,
																IGraphicAttributeUtils::kLiveBottomRightCorner };
		for (int k = 0; k < 5; ++k)
			attrs->AddCornerImplementationAttribute(kInvalidClass, list, corners[k]);
		// The paint is made afresh from the item's swatches: a copied rendering attribute holding a gradient is refused by the command
		// (measured 2026-11-08 - an offset of any item with a gradient fill or stroke refused; its outline, whose paint was made afresh,
		// taken), so the copy's two rendering attributes are taken out and added again - each only when the item's own was read.
		UID fill = kInvalidUID;
		const bool fillRead = attrs->GetFillRenderingUID(fill, descriptor) == kSuccess && fill != kInvalidUID;
		if (!outline)
		{
			if (fillRead)
			{
				list->RemoveAttribute(kGraphicStyleFillRenderingAttrBoss);
				attrs->AddFillRenderingAttribute(fill, list);
			}
			if (look.swatch != kInvalidUID)
			{
				list->RemoveAttribute(kGraphicStyleStrokeRenderingAttrBoss);
				attrs->AddStrokeRenderingAttribute(look.swatch, list);
			}
		}
		if (outline)
		{
			list->RemoveAttribute(kGraphicStyleFillRenderingAttrBoss);
			list->RemoveAttribute(kGraphicStyleFillTintAttrBoss);
			list->RemoveAttribute(kGraphicStyleOverprintFillAttrBoss);
			list->RemoveAttribute(kGraphicStyleStrokeRenderingAttrBoss);
			attrs->AddFillRenderingAttribute(look.swatch, list);
			attrs->AddFillTintAttribute(look.tint, list);
			attrs->AddOverprintFillAttribute(look.overprint, list);
			attrs->AddStrokeRenderingAttribute(swatches->GetNoneSwatchUID(made.GetDataBase()), list);
		}
		// IN TWO, THE GRADIENTS' PLACING SECOND (measured 2026-11-08, a probe): a new item refused a gradient's paint
		//  and its placing together (kFailure), and took each alone and the two one after the other. And the placing is in the item's
		//  inner coordinates, which are not the new item's: copied as it stood, a gradient started 195 pt and 732 pt off. So the twelve
		//  placing attributes are taken out of the first apply and given again in the new item's coordinates - for an outline, the
		//  stroke's placing as the fill's (its fill is what the stroke painted).
		const ClassID placing[12] = { kGraphicStyleGradientFillAngleAttrBoss, kGraphicStyleGradientFillLengthAttrBoss,
									  kGraphicStyleGradientFillGradCenterAttrBoss, kGraphicStyleGradientFillRadiusAttrBoss,
									  kGraphicStyleGradientFillHiliteLengthAttrBoss, kGraphicStyleGradientFillHiliteAngleAttrBoss,
									  kGraphicStyleGradientStrokeAngleAttrBoss, kGraphicStyleGradientStrokeLengthAttrBoss,
									  kGraphicStyleGradientStrokeGradCenterAttrBoss, kGraphicStyleGradientStrokeRadiusAttrBoss,
									  kGraphicStyleGradientStrokeHiliteLengthAttrBoss, kGraphicStyleGradientStrokeHiliteAngleAttrBoss };
		for (int k = 0; k < 12; ++k)
			list->RemoveAttribute(placing[k]);
		const ErrorCode painted = ApplyAttributes(list, made);
		if (painted != kSuccess)
			return painted;
		InterfacePtr<IGeometry> from(item, UseDefaultIID());
		InterfacePtr<IGeometry> to(made, UseDefaultIID());
		InterfacePtr<IGraphicStyleAttributeBossList> place(descriptor->CreateDescriptorCopy());
		if (from == nil || to == nil || place == nil)
			return kFailure;
		place->RemoveEveryAttribute();
		if (outline)
			AddGradient(attrs, MovedGradient(ReadGradient(attrs, descriptor, false), from, to), true, place);
		else
		{
			AddGradient(attrs, MovedGradient(ReadGradient(attrs, descriptor, true), from, to), true, place);
			AddGradient(attrs, MovedGradient(ReadGradient(attrs, descriptor, false), from, to), false, place);
		}
		return (place->GetAttributeCount() > 0) ? ApplyAttributes(place, made) : kSuccess;
	}

	/** The paths made a page item next to the item, given its look, in one undo step of that name; the new item returned. */
	ErrorCode MakeAndAnswer(IScriptRequestData* data, IScript* script, const UIDRef& item, IPathGeometry* paths, bool outline,
							const StrokeLook& look, const ScriptID& answerID, std::string& why)
	{
		UIDRef parent(nil, kInvalidUID), beside(nil, kInvalidUID);
		if (!PlaceBeside(item, parent, beside, why))
		{
			if (why.empty())
				why = "this item is in no spread layer or group a new item could be put in";
			return kFailure;
		}
		IAbortableCmdSeq* const sequence = CmdUtils::BeginAbortableCmdSeq("KIDMCPOffsetPath");
		if (sequence == nil)
		{
			why = "InDesign's command sequence could not be begun";
			return kFailure;
		}
		PMString name(outline ? "Outline Stroke" : "Offset Path");
		name.SetTranslatable(kFalse);
		sequence->SetName(name);
		const UIDRef made = Make(paths, parent, beside, outline, why);
		if (made.GetDataBase() == nil)
		{
			CmdUtils::AbortCommandSequence(sequence);
			return kFailure;
		}
		const ErrorCode looked = CopyLook(item, made, outline, look);
		if (looked != kSuccess)
		{
			// The command's own error said: which attribute it would not take is not told, but the code says what kind of refusal.
			why = "InDesign did not give the new item its fill and stroke (error " + std::to_string(static_cast<long long>(looked)) + ": " +
				  ErrorUtils::PMGetErrorString(looked).GetUTF8String() + ")";
			CmdUtils::AbortCommandSequence(sequence);
			return kFailure;
		}
		CmdUtils::EndCommandSequence(sequence);
		InterfacePtr<IScript> out(made, UseDefaultIID());
		data->AppendReturnData(script, answerID, ScriptData(out));
		return kSuccess;
	}

	/** The closed paths of `source` into `closed`, the open ones' indexes into `open`. */
	void Split(IPathGeometry* source, IPathGeometry* closed, std::vector<int32>& open)
	{
		for (int32 p = 0; p < source->GetNumPaths(); ++p)
		{
			if (source->IsPathClosed(p))
				AppendPath(closed, source, p, false);
			else
				open.push_back(p);
		}
	}
}	// anonymous namespace


ErrorCode KIDMCPOffsetPath::Offset(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	// An item anchored in text stands where its text was last composed: composed first, or the new polygon is made where the
	// item no longer is (measured 2026-11-12: 98 pt away, text put in before the anchor and asked at once).
	KIDMCPItemSize::ComposeAnchor(item);
	IDataBase* const db = item.GetDataBase();
	if (db == nil || db->GetClass(item.GetUID()) != kSplineItemBoss)
	{
		why = kNoPath;
		return kInvalidParameterError;
	}
	ScriptData given;
	PMReal amount = 0;
	if (data->ExtractRequestData(p_KIDMCPOffsetAmount, given) != kSuccess
		|| given.GetUnit(&amount, ScriptData::kXCoordinate, script, data->GetRequestContext()) != kSuccess)
	{
		why = "give the offset - a length in the script's units (or a string such as \"3mm\"), out from the path (+) or in (-)";
		return kInvalidParameterError;
	}
	if (std::fabs(::ToDouble(amount)) < 0.001)
	{
		why = "the offset is 0 - give one out from the path (+) or in (-)";
		return kInvalidParameterError;
	}
	// (2026-12-15) GetUnit hands Infinity through, and NaN passed the check above: neither goes on to the offset engine, nor a
	//  number far past the 1e8 pt it was measured to make nothing at (2026-12-11) - in the words that refusal had.
	if (!std::isfinite(::ToDouble(amount)))
	{
		why = "the offset is a number - Infinity and NaN are no length";
		return kInvalidParameterError;
	}
	if (std::fabs(::ToDouble(amount)) > 1.0e6)
	{
		why = (amount < 0) ? "nothing is left of the shape at that offset - it is narrower than twice the offset"
						   : "an offset this far out is past what InDesign's offset engine is given here - 1,000,000 points at most";
		return kInvalidParameterError;
	}
	StrokeLook look;
	if (!ReadLook(item, look))
	{
		why = "this item's graphic attributes could not be read";
		return kFailure;
	}
	int32 join = look.join;
	PMReal miter = look.miter;
	if (data->ExtractRequestData(p_KIDMCPOffsetJoins, given) == kSuccess)
	{
		KIDMCPEnumWords::AsWord(given, KIDMCPEnumWords::kEndJoin);		// EndJoin's member, or the word as before
		PMString text;
		std::string word;
		if (given.GetPMString(text) == kSuccess)
			word = text.GetUTF8String().c_str();
		for (size_t i = 0; i < word.size(); ++i)
			word[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(word[i])));
		if (word == "miter" || word == "mitre")
			join = kPMMiterJoin;
		else if (word == "round")
			join = kPMRoundJoin;
		else if (word == "bevel")
			join = kPMBevelJoin;
		else
		{
			why = "joins is EndJoin.MITER_END_JOIN, ROUND_END_JOIN or BEVEL_END_JOIN - or \"miter\", \"round\" or \"bevel\" (left out: the item's own end join)";
			return kInvalidParameterError;
		}
	}
	if (data->ExtractRequestData(p_KIDMCPOffsetMiterLimit, given) == kSuccess)
	{
		PMReal limit = 0;
		if (given.GetPMReal(&limit) != kSuccess || !(::ToDouble(limit) >= 1.0 && ::ToDouble(limit) <= 500.0))		// "inside": NaN is refused too (2026-12-15)
		{
			why = "miterLimit is a number from 1 to 500, as a stroke's (left out: the item's own)";
			return kInvalidParameterError;
		}
		miter = limit;
	}

	// The outline as it stands on the spread: the offset is one the eye sees, whatever the item's own scale.
	InterfacePtr<IPathGeometry> source(NewGeometry());
	InterfacePtr<IGeometry> geometry(item, UseDefaultIID());
	if (source == nil || geometry == nil || !ReadOutline(item, source))
	{
		why = kNoPath;
		return kInvalidParameterError;
	}
	source->TransformPath(::InnerToPasteboardMatrix(geometry));
	InterfacePtr<IPathGeometry> closed(NewGeometry());
	InterfacePtr<IPathGeometry> result(NewGeometry());
	if (closed == nil || result == nil)
	{
		why = "InDesign's offset engine could not be had";
		return kFailure;
	}
	std::vector<int32> open;
	Split(source, closed, open);
	if (closed->GetNumPaths() > 0)
	{
		InterfacePtr<IPathGeometry> moved(Moved(closed, amount, IOffsetPath::kOffsetArea, join, kPMButtCap, miter));
		if (moved == nil)
		{
			// Inwards, the engine's refusal is a shape nothing is left of; outwards, an offset too far for it.
			why = (amount < 0) ? "nothing is left of the shape at that offset - it is narrower than twice the offset"
							   : "InDesign's offset engine made nothing at an offset this far out - a smaller one may be answered";
			return kFailure;
		}
		Orient(moved, false);
		AppendAll(result, moved);
	}
	if (!open.empty())
	{
		if (amount < 0)
		{
			why = "an open path - a line - is offset out only (a positive offset): it encloses nothing to go in to";
			return kInvalidParameterError;
		}
		for (size_t i = 0; i < open.size(); ++i)
		{
			InterfacePtr<IPathGeometry> line(NewGeometry());
			InterfacePtr<IPathGeometry> band(NewGeometry());
			if (line == nil || band == nil)
				return kFailure;
			AppendPath(line, source, open[i], false);
			if (!Band(line, amount, join, look.cap, miter, band))
			{
				why = "InDesign's offset engine gave no answer for this line";
				return kFailure;
			}
			Orient(band, false);
			AppendAll(result, band);
		}
	}
	if (result->GetNumPaths() == 0)
	{
		// OUTWARDS TOO (2026-12-11): an offset of 1e8 pt out made nothing, and was refused in the words for an offset in.
		why = (amount < 0) ? "nothing is left of the shape at that offset - it is narrower than twice the offset"
						   : "InDesign's offset engine made nothing at an offset this far out - a smaller one may be answered";
		return kFailure;
	}
	return MakeAndAnswer(data, script, item, result, false, look, ScriptID(e_KIDMCPOffsetPath), why);
}


ErrorCode KIDMCPOffsetPath::Outline(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	KIDMCPItemSize::ComposeAnchor(item);		// (as Offset: an anchored item's place is its text's last composing)
	IDataBase* const db = item.GetDataBase();
	if (db == nil || db->GetClass(item.GetUID()) != kSplineItemBoss)
	{
		why = kNoPath;
		return kInvalidParameterError;
	}
	StrokeLook look;
	Utils<ISwatchUtils> swatches;
	if (!ReadLook(item, look) || !swatches.Exists())
	{
		why = "this item's stroke could not be read";
		return kFailure;
	}
	if (look.swatch == kInvalidUID || look.swatch == swatches->GetNoneSwatchUID(db) || look.weight <= 0)
	{
		why = "this item has no stroke to outline - its stroke is None, or 0 pt";
		return kInvalidParameterError;
	}
	if (look.line != kSolidPathStrokerBoss)
	{
		why = "only a solid stroke is outlined - this one's strokeType is another (dashed, dotted, striped, a style of its own)";
		return kInvalidParameterError;
	}
	if (look.startEnd != kInvalidClass || look.endEnd != kInvalidClass)
	{
		why = "an arrowhead is not outlined - set leftLineEnd and rightLineEnd to ArrowHead.NONE first";
		return kInvalidParameterError;
	}

	// In the item's own coordinates: its stroke is drawn there, scaled as the item is.
	InterfacePtr<IPathGeometry> source(NewGeometry());
	InterfacePtr<IGeometry> geometry(item, UseDefaultIID());
	if (source == nil || geometry == nil || !ReadOutline(item, source))
	{
		why = kNoPath;
		return kInvalidParameterError;
	}
	InterfacePtr<IPathGeometry> closed(NewGeometry());
	InterfacePtr<IPathGeometry> result(NewGeometry());
	if (closed == nil || result == nil)
	{
		why = "InDesign's offset engine could not be had";
		return kFailure;
	}
	std::vector<int32> open;
	Split(source, closed, open);
	const PMReal w = look.weight;
	if (closed->GetNumPaths() > 0)
	{
		// The band between two outlines: centred +w/2 and -w/2, inside the path and -w, outside +w and the path.
		InterfacePtr<IPathGeometry> outer, inner;
		if (look.alignment == kStrokeAlignInside)
		{
			outer.reset(NewGeometry());
			if (outer != nil)
				AppendAll(outer, closed);
			inner.reset(Moved(closed, -w, IOffsetPath::kOffsetArea, look.join, look.cap, look.miter));
		}
		else if (look.alignment == kStrokeAlignOutside)
		{
			outer.reset(Moved(closed, w, IOffsetPath::kOffsetArea, look.join, look.cap, look.miter));
			inner.reset(NewGeometry());
			if (inner != nil)
				AppendAll(inner, closed);
		}
		else
		{
			outer.reset(Moved(closed, w / 2, IOffsetPath::kOffsetArea, look.join, look.cap, look.miter));
			inner.reset(Moved(closed, -w / 2, IOffsetPath::kOffsetArea, look.join, look.cap, look.miter));
		}
		// An inset the engine could not make is one nothing is left of: the stroke covers the whole shape - no hole in the band.
		if (inner == nil)
			inner.reset(NewGeometry());
		if (outer == nil || inner == nil)
		{
			why = "InDesign's offset engine gave no answer for this path";
			return kFailure;
		}
		Orient(outer, false);
		Orient(inner, true);
		AppendAll(result, outer);
		AppendAll(result, inner);
	}
	for (size_t i = 0; i < open.size(); ++i)
	{
		// An open path's stroke is centred whatever its alignment (InDesign's: the alignment is a closed path's).
		InterfacePtr<IPathGeometry> line(NewGeometry());
		InterfacePtr<IPathGeometry> band(NewGeometry());
		if (line == nil || band == nil)
			return kFailure;
		AppendPath(line, source, open[i], false);
		if (!Band(line, w / 2, look.join, look.cap, look.miter, band))
		{
			why = "InDesign's offset engine gave no answer for this line";
			return kFailure;
		}
		Orient(band, false);
		AppendAll(result, band);
	}
	if (result->GetNumPaths() == 0)
	{
		why = "this item's stroke paints nothing to outline";
		return kFailure;
	}
	result->TransformPath(::InnerToPasteboardMatrix(geometry));
	return MakeAndAnswer(data, script, item, result, true, look, ScriptID(e_KIDMCPOutlineStroke), why);
}

// End, KIDMCPOffsetPath.cpp.
