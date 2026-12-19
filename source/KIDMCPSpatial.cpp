//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - where page items stand, asked of many at once. KIDMCPSpatial.h says what and why.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IDocument.h"
#include "IGeometry.h"
#include "IGeometryFacade.h"			// GetItemBounds - the box of an item that holds no path of its own
#include "IGraphicAttributeUtils.h"		// stroke weight, alignment, colour
#include "IGraphicStyleDescriptor.h"
#include "IHierarchy.h"
#include "ILayoutUtils.h"				// PageType
#include "IPageItemTypeUtils.h"			// IsGroup - the one item whose items are asked of
#include "IMasterSpreadList.h"			// a document's parent spreads - kesItemsLeaving asks them too
#include "IPageList.h"
#include "IPageSetupPrefs.h"			// the document's bleed and slug
#include "IPathGeometry.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISpread.h"
#include "ISpreadLayer.h"				// a guide layer's items are no things
#include "ISpreadList.h"
#include "ISwatchUtils.h"				// GetNoneSwatchUID - a stroke of None reaches nowhere
#include "GraphicStylesID.h"			// IID_IGRAPHICSTYLE_DESCRIPTOR
#include "GraphicTypes.h"				// kStrokeAlignCenter / Inside / Outside
#include "PersistUtils.h"				// ::GetUIDRef
#include "PMPathPoint.h"
#include "ScriptData.h"
#include "ScriptingID.h"				// kInvalidParameterError
#include "SplineID.h"					// kSplineItemBoss - the only class whose stroke is read (KIDMCPGeometry says why)
#include "SpreadID.h"					// IID_IPAGEPREFERENCES
#include "TransformUtils.h"				// InnerToPasteboardMatrix
#include "Utils.h"

#include "KIDMCPItemSize.h"				// ComposeAnchor - an anchored item's text composed before its place is read
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPRust.h"
#include "KIDMCPSpatial.h"
#include "kid/kid_spatial.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <sstream>
#include <vector>

namespace
{
	const size_t kMostRows = 20000;			// as document.kesQuery: ExtendScript is slow past it
	const double kCurveTolerance = 0.05;	// points a curve's straight pieces may leave it

	/** A coordinate rounded to a millionth of a point. WHY (measured 2026-11-28, using it): two frames made to meet - one
		at 230 mm of the left page, one at 20 mm of the right - stood 0.00000000018 pt into each other, what the arithmetic
		of millimetres to points leaves, and a touch was answered as an overlap. Rounded, they meet again. */
	double Snap(double v)
	{
		return std::round(v * 1000000.0) / 1000000.0;
	}

	/** How a question is judged (the header). */
	struct Judged
	{
		bool	fByShape;
		bool	fStroke;
		bool	fTouch;
		bool	fSnap;		// places rounded (Snap) - not where a distance is handed back: 10 mm read 9.99999975
		Judged() : fByShape(true), fStroke(true), fTouch(false), fSnap(true) {}
	};

	/** One item that holds a path, as it stands on its spread - pasteboard points. */
	struct Thing
	{
		UID						fUID;
		double					fLeft, fTop, fRight, fBottom;
		std::vector<uint32_t>	fPointCounts;		// one for every path of it
		std::vector<uint8_t>	fClosed;
		std::vector<double>		fPoints;			// six a point: left handle, anchor, right handle
		double					fReach;				// how far its stroke reaches outside its path
		Thing() : fUID(kInvalidUID), fLeft(0), fTop(0), fRight(0), fBottom(0), fReach(0) {}
	};

	/** A thing's box, rounded when the question rounds (Judged::fSnap). */
	void PutBox(Thing& out, const PMRect& box, const Judged& how)
	{
		out.fLeft = how.fSnap ? Snap(::ToDouble(box.Left())) : ::ToDouble(box.Left());
		out.fTop = how.fSnap ? Snap(::ToDouble(box.Top())) : ::ToDouble(box.Top());
		out.fRight = how.fSnap ? Snap(::ToDouble(box.Right())) : ::ToDouble(box.Right());
		out.fBottom = how.fSnap ? Snap(::ToDouble(box.Bottom())) : ::ToDouble(box.Bottom());
	}

	/** The item as a thing; false for one that holds no path (a group, a guide). */
	bool ReadThing(IDataBase* db, UID uid, const Judged& how, Thing& out)
	{
		InterfacePtr<IPathGeometry> path(db, uid, UseDefaultIID());
		InterfacePtr<IGeometry> geometry(db, uid, UseDefaultIID());
		// (a group has a path geometry too, with no path in it - KIDMCPGeometry's ShapesOf)
		if (path == nil || geometry == nil || path->GetNumPaths() <= 0)
			return false;
		const PMMatrix m = ::InnerToPasteboardMatrix(geometry);
		out.fUID = uid;
		PutBox(out, how.fStroke ? geometry->GetStrokeBoundingBox(m) : geometry->GetPathBoundingBox(m), how);
		if (!how.fByShape)
			return true;

		bool anyOpen = false;
		for (int32 p = 0; p < path->GetNumPaths(); ++p)
		{
			PMPathPointList list;
			path->GetNthPath(p, list);
			const size_t n = list.size();
			if (n == 0)
				continue;
			const bool closed = path->IsPathClosed(p) != kFalse;
			anyOpen = anyOpen || !closed;
			out.fPointCounts.push_back(static_cast<uint32_t>(n));
			out.fClosed.push_back(closed ? 1 : 0);
			for (size_t j = 0; j < n; ++j)
			{
				PMPoint three[3] = { list[j].GetLeftDirPoint(), list[j].GetAnchorPoint(), list[j].GetRightDirPoint() };
				for (int k = 0; k < 3; ++k)
				{
					m.Transform(&three[k]);
					out.fPoints.push_back(Snap(::ToDouble(three[k].X())));
					out.fPoints.push_back(Snap(::ToDouble(three[k].Y())));
				}
			}
		}
		if (!how.fStroke || db->GetClass(uid) != kSplineItemBoss)
			return true;
		InterfacePtr<IGraphicStyleDescriptor> style(db, uid, IID_IGRAPHICSTYLE_DESCRIPTOR);
		Utils<IGraphicAttributeUtils> attributes;
		Utils<ISwatchUtils> swatches;
		if (style == nil || !attributes.Exists() || !swatches.Exists())
			return true;
		PMReal weight = 0;
		UID swatch = kInvalidUID;
		if (attributes->GetStrokeWeight(weight, style) != kSuccess || attributes->GetStrokeRenderingUID(swatch, style) != kSuccess
			|| swatch == kInvalidUID || swatch == swatches->GetNoneSwatchUID(db) || weight <= 0)
			return true;
		int32 alignment = kStrokeAlignCenter;
		attributes->GetStrokeAlignment(alignment, style);
		// An open path's stroke is centred whatever the alignment says (KIDMCPGeometry's InStroke).
		const double part = (alignment == kStrokeAlignCenter || anyOpen) ? 0.5 : (alignment == kStrokeAlignOutside ? 1.0 : 0.0);
		// The weight is the item's own; on the spread it is as wide as the item is scaled.
		PMPoint o(0, 0), x(1, 0), y(0, 1);
		m.Transform(&o);
		m.Transform(&x);
		m.Transform(&y);
		const double sx = std::hypot(::ToDouble(x.X() - o.X()), ::ToDouble(x.Y() - o.Y()));
		const double sy = std::hypot(::ToDouble(y.X() - o.X()), ::ToDouble(y.Y() - o.Y()));
		out.fReach = ::ToDouble(weight) * part * std::sqrt(sx * sy);
		return true;
	}

	/** The things under an item: itself when it holds a path; a group's are those of its items. ANY OTHER ITEM THAT
		HOLDS ITEMS - a button, a multi-state object, a form field - IS ONE THING, by its own box (the geometry
		facade's, with its stroke or its path's): it is what a person selects, and what its states hold stands in one
		place by design - looked into, a button's states were answered as standing in the same place and as
		overlapping one another (another plug-in measured it and counts such an item as one; so does this). Asked
		by shape, it is its box: it holds no path. */
	void ThingsUnder(IDataBase* db, UID uid, const Judged& how, std::vector<Thing>& out, int depth)
	{
		Thing thing;
		if (ReadThing(db, uid, how, thing))
		{
			out.push_back(thing);
			return;
		}
		InterfacePtr<IHierarchy> hierarchy(db, uid, UseDefaultIID());
		if (hierarchy == nil || depth > 32)
			return;
		if (Utils<IPageItemTypeUtils>()->IsGroup(UIDRef(db, uid)) != kTrue)
		{
			InterfacePtr<IGeometry> geometry(db, uid, UseDefaultIID());
			if (geometry == nil || hierarchy->GetChildCount() <= 0)
				return;
			thing.fUID = uid;
			const PMRect box = Utils<Facade::IGeometryFacade>()->GetItemBounds(UIDRef(db, uid),
				Transform::PasteboardCoordinates(),
				how.fStroke ? Geometry::OuterStrokeBounds() : Geometry::PathBounds());
			PutBox(thing, box, how);
			out.push_back(thing);
			return;
		}
		for (int32 i = 0; i < hierarchy->GetChildCount(); ++i)
			ThingsUnder(db, hierarchy->GetChildUID(i), how, out, depth + 1);
	}

	/** Every thing of a spread: the items of its layers, the pages layer and the guide layers left out. */
	void ThingsOfSpread(IDataBase* db, UID spreadUID, const Judged& how, std::vector<Thing>& out)
	{
		InterfacePtr<ISpread> spread(db, spreadUID, UseDefaultIID());
		InterfacePtr<IHierarchy> spreadH(spread, UseDefaultIID());
		if (spread == nil || spreadH == nil)
			return;
		InterfacePtr<IHierarchy> pagesLayer(spread->QueryPagesLayer());
		const UID pagesUID = (pagesLayer != nil) ? ::GetUID(pagesLayer) : kInvalidUID;
		for (int32 L = 0; L < spreadH->GetChildCount(); ++L)
		{
			const UID layerUID = spreadH->GetChildUID(L);
			if (layerUID == pagesUID)
				continue;
			InterfacePtr<ISpreadLayer> spreadLayer(db, layerUID, UseDefaultIID());
			if (spreadLayer == nil || spreadLayer->GetIsGuideLayer())
				continue;
			InterfacePtr<IHierarchy> layer(spreadLayer, UseDefaultIID());
			for (int32 i = 0; layer != nil && i < layer->GetChildCount(); ++i)
				ThingsUnder(db, layer->GetChildUID(i), how, out, 0);
		}
	}

	/** The spreads of a document, in order (its master spreads are not asked of a document). */
	void SpreadsOf(IDataBase* db, std::vector<UID>& into)
	{
		InterfacePtr<IDocument> doc(db, db->GetRootUID(), UseDefaultIID());
		InterfacePtr<ISpreadList> spreads(doc, UseDefaultIID());
		for (int32 s = 0; spreads != nil && s < spreads->GetSpreadCount(); ++s)
			into.push_back(spreads->GetNthSpreadUID(s));
	}

	/** The things as the Rust side takes them (kid_spatial.h's KidThings): the arrays live here as long as the record. */
	class Packed
	{
	public:
		Packed(const std::vector<Thing>& things, bool shapes)
		{
			fRects.reserve(things.size() * 4);
			for (size_t i = 0; i < things.size(); ++i)
			{
				const Thing& t = things[i];
				fRects.push_back(t.fLeft);
				fRects.push_back(t.fTop);
				fRects.push_back(t.fRight);
				fRects.push_back(t.fBottom);
				if (!shapes)
					continue;
				fOutlineCounts.push_back(static_cast<uint32_t>(t.fPointCounts.size()));
				fPointCounts.insert(fPointCounts.end(), t.fPointCounts.begin(), t.fPointCounts.end());
				fClosed.insert(fClosed.end(), t.fClosed.begin(), t.fClosed.end());
				fPoints.insert(fPoints.end(), t.fPoints.begin(), t.fPoints.end());
				fReach.push_back(t.fReach);
			}
			fThings.count = things.size();
			fThings.rects = fRects.empty() ? nullptr : &fRects[0];
			fThings.outline_counts = fOutlineCounts.empty() ? nullptr : &fOutlineCounts[0];
			fThings.point_counts = fPointCounts.empty() ? nullptr : &fPointCounts[0];
			fThings.closed = fClosed.empty() ? nullptr : &fClosed[0];
			fThings.points = fPoints.empty() ? nullptr : &fPoints[0];
			fThings.reach = fReach.empty() ? nullptr : &fReach[0];
			fThings.tolerance = kCurveTolerance;
		}
		const KidThings* Get() const { return &fThings; }

	private:
		Packed(const Packed&);
		Packed& operator=(const Packed&);

		std::vector<double>		fRects, fPoints, fReach;
		std::vector<uint32_t>	fOutlineCounts, fPointCounts;
		std::vector<uint8_t>	fClosed;
		KidThings				fThings;
	};

	ScriptData ObjectOf(IDataBase* db, UID uid)
	{
		ScriptData d;
		InterfacePtr<IScript> object(UIDRef(db, uid), UseDefaultIID());
		if (object != nil)
			d.SetObject(object);
		return d;
	}

	std::string Lower(const ScriptData& d)
	{
		PMString text;
		std::string word;
		if (d.GetPMString(text) == kSuccess)
			word = text.GetUTF8String();
		for (size_t i = 0; i < word.size(); ++i)
			if (word[i] >= 'A' && word[i] <= 'Z')
				word[i] = static_cast<char>(word[i] - 'A' + 'a');
		return word;
	}

	/** by, stroke and touch, as the header says them; left out, the defaults stand. */
	ErrorCode ReadJudged(IScriptRequestData* data, Judged& how, std::string& why)
	{
		ScriptData d;
		if (data->ExtractRequestData(p_KIDMCPSpatialBy, d) == kSuccess && d.GetType() != ScriptData::s_empty)
		{
			const std::string by = Lower(d);
			if (by == "bounds")
				how.fByShape = false;
			else if (by != "shape")
			{
				why = "by is \"shape\" (the paths themselves - the default) or \"bounds\" (the boxes that enclose them)";
				return kInvalidParameterError;
			}
		}
		bool16 flag = kFalse;
		ScriptData s;
		if (data->ExtractRequestData(p_KIDMCPSpatialStroke, s) == kSuccess && s.GetBoolean(&flag) == kSuccess)
			how.fStroke = (flag != kFalse);
		ScriptData t;
		if (data->ExtractRequestData(p_KIDMCPSpatialTouch, t) == kSuccess && t.GetBoolean(&flag) == kSuccess)
			how.fTouch = (flag != kFalse);
		return kSuccess;
	}

	/** A number argument; false when it was left out. */
	bool ReadNumber(IScriptRequestData* data, ScriptID id, double& out)
	{
		ScriptData d;
		PMReal real = 0;
		if (data->ExtractRequestData(id, d) != kSuccess || d.GetPMReal(&real) != kSuccess)
			return false;
		out = ::ToDouble(real);
		return true;
	}

	/** A length argument, in the script's units as geometricBounds is (a string such as "3mm" too), as points; false when
		it was left out. */
	bool ReadLength(IScriptRequestData* data, IScript* script, ScriptID id, double& out)
	{
		ScriptData d;
		if (data->ExtractRequestData(id, d) != kSuccess || d.GetType() == ScriptData::s_empty)
			return false;
		// (2026-12-02, the first live run) GIVEN BUT NO LENGTH - a NaN among them - is NaN, which each caller's !(x >= 0)
		//  refuses: it read as left out, and a reach of NaN went through as no limit at all.
		PMReal real = 0;
		out = (d.GetUnit(&real, ScriptData::kXCoordinate, script, data->GetRequestContext()) == kSuccess) ? ::ToDouble(real)
																										: std::numeric_limits<double>::quiet_NaN();
		return true;
	}

	/** The spreads a question is asked of: a document's, in order (its master spreads are not asked of a document) - or
		the one spread or master spread asked itself. None for anything else. */
	void SpreadsAsked(const UIDRef& target, std::vector<UID>& into)
	{
		InterfacePtr<ISpread> oneSpread(target, UseDefaultIID());
		if (oneSpread != nil)
		{
			into.push_back(target.GetUID());
			return;
		}
		InterfacePtr<IDocument> asDocument(target, UseDefaultIID());
		if (asDocument != nil)
			SpreadsOf(target.GetDataBase(), into);
	}

	std::string TooMany(size_t rows, const char* what)
	{
		std::ostringstream o;
		o << rows << " " << what << " - more than " << kMostRows << " are not handed to a script at once: ask of one item "
		  << "(pageItem.kesOverlappingItems), or of fewer";
		return o.str();
	}
}


ErrorCode KIDMCPSpatial::OverlappingItems(ScriptID methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	Judged how;
	const ErrorCode read = ReadJudged(data, how, why);
	if (read != kSuccess)
		return read;
	const UIDRef target = ::GetUIDRef(script);
	IDataBase* const db = target.GetDataBase();
	if (db == nil)
	{
		why = "this is of no document";
		return kFailure;
	}
	ScriptListData list;
	std::vector<UID> spreads;
	SpreadsAsked(target, spreads);
	InterfacePtr<IDocument> asDocument(target, UseDefaultIID());
	if (asDocument != nil || !spreads.empty())
	{
		for (size_t s = 0; s < spreads.size(); ++s)
		{
			std::vector<Thing> things;
			ThingsOfSpread(db, spreads[s], how, things);
			if (things.size() < 2)
				continue;
			const Packed packed(things, how.fByShape);
			KIDMCPRust::Answer answer(::kid_spatial_pairs(packed.Get(), how.fByShape ? 1 : 0, how.fTouch ? 1 : 0));
			if (!answer.Ok())
			{
				why = answer.Why();
				return kFailure;
			}
			if (list.size() + answer.Ints() / 2 > kMostRows)
			{
				why = TooMany(list.size() + answer.Ints() / 2, "pairs so far");
				return kFailure;
			}
			for (size_t i = 0; i + 1 < answer.Ints(); i += 2)
			{
				const size_t a = static_cast<size_t>(answer.Int(i)), b = static_cast<size_t>(answer.Int(i + 1));
				if (a >= things.size() || b >= things.size())
					continue;
				ScriptListData pair;
				pair.push_back(ObjectOf(db, things[a].fUID));
				pair.push_back(ObjectOf(db, things[b].fUID));
				list.push_back(ScriptData(pair));
			}
		}
		data->AppendReturnData(script, methodID, ScriptData(list));
		return kSuccess;
	}

	// A page item: what the things under it overlap among the things of its spread.
	// (2026-12-02, the first live run of the 11-30 fix) An item anchored in text is composed FIRST: just made, an inline one is
	//  on no spread at all until its text is composed - its spread was read before, and it overlapped nothing.
	KIDMCPItemSize::ComposeAnchor(target);
	InterfacePtr<IHierarchy> hierarchy(target, UseDefaultIID());
	const UID spreadUID = (hierarchy != nil) ? hierarchy->GetSpreadUID() : kInvalidUID;
	std::vector<Thing> mine, things;
	ThingsUnder(db, target.GetUID(), how, mine, 0);
	if (spreadUID != kInvalidUID)
		ThingsOfSpread(db, spreadUID, how, things);
	std::map<uint32, size_t> placeOf;
	for (size_t i = 0; i < things.size(); ++i)
		placeOf[things[i].fUID.Get()] = i;
	std::vector<size_t> minePlaces;
	for (size_t i = 0; i < mine.size(); ++i)
	{
		const std::map<uint32, size_t>::const_iterator at = placeOf.find(mine[i].fUID.Get());
		if (at != placeOf.end())
			minePlaces.push_back(at->second);
	}
	if (minePlaces.empty())
	{
		why = "this item is not one that stands on a spread by itself with a path - a rectangle, an oval, a polygon, a line, a "
			  "frame, or a group of them, is; a graphic inside its frame and an item anchored in text are not asked";
		return kInvalidParameterError;
	}
	const Packed packed(things, how.fByShape);
	std::vector<bool> found(things.size(), false);
	for (size_t i = 0; i < minePlaces.size(); ++i)
	{
		KIDMCPRust::Answer answer(::kid_spatial_touching(packed.Get(), minePlaces[i], how.fByShape ? 1 : 0, how.fTouch ? 1 : 0));
		if (!answer.Ok())
		{
			why = answer.Why();
			return kFailure;
		}
		for (size_t k = 0; k < answer.Ints(); ++k)
		{
			const size_t at = static_cast<size_t>(answer.Int(k));
			if (at < found.size())
				found[at] = true;
		}
	}
	for (size_t i = 0; i < minePlaces.size(); ++i)
		found[minePlaces[i]] = false;
	for (size_t i = 0; i < things.size(); ++i)
		if (found[i])
			list.push_back(ObjectOf(db, things[i].fUID));
	data->AppendReturnData(script, methodID, ScriptData(list));
	return kSuccess;
}


ErrorCode KIDMCPSpatial::NearestItems(ScriptID methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef target = ::GetUIDRef(script);
	IDataBase* const db = target.GetDataBase();
	// (2026-12-02, the first live run of the 11-30 fix) An item anchored in text stands where its text was last composed - and
	//  an inline one just made stands on NO spread until then: composed first, before its spread is asked (it was asked
	//  after, and the call was refused "on no spread"). As the DOM's own geometricBounds does.
	KIDMCPItemSize::ComposeAnchor(target);
	InterfacePtr<IHierarchy> hierarchy(target, UseDefaultIID());
	InterfacePtr<IGeometry> geometry(target, UseDefaultIID());
	const UID spreadUID = (hierarchy != nil) ? hierarchy->GetSpreadUID() : kInvalidUID;
	if (db == nil || geometry == nil || spreadUID == kInvalidUID)
	{
		why = "this item stands on no spread";
		return kInvalidParameterError;
	}
	double most = 1, reach = -1;
	ReadNumber(data, p_KIDMCPSpatialMost, most);
	// (!(x >= 0), not x < 0: what is no number is refused too)
	if (ReadLength(data, script, p_KIDMCPSpatialReach, reach) && !(reach >= 0))
	{
		why = "reach is a distance in the script's units, 0 or more (left out: no limit)";
		return kInvalidParameterError;
	}
	if (!(most >= 1 && most <= static_cast<double>(kMostRows)))
	{
		why = "most is how many to hand back, 1 to 20000 (left out: 1)";
		return kInvalidParameterError;
	}
	Judged how;
	how.fByShape = false;
	how.fSnap = false;
	std::vector<Thing> things, mine;
	ThingsOfSpread(db, spreadUID, how, things);
	ThingsUnder(db, target.GetUID(), how, mine, 0);
	std::vector<bool> own(things.size() + 1, false);
	for (size_t i = 0; i < things.size(); ++i)
		for (size_t k = 0; k < mine.size(); ++k)
			if (things[i].fUID == mine[k].fUID)
				own[i] = true;
	// The item itself stands last in the list, by its own box (a group has one though it is no thing): the others are
	// measured from it, and the things under it are not handed back.
	Thing self;
	// (Composed at the head of this function - an item anchored in text stands where its text was last composed.)
	const PMRect box = geometry->GetStrokeBoundingBox(::InnerToPasteboardMatrix(geometry));
	self.fUID = target.GetUID();
	self.fLeft = ::ToDouble(box.Left());
	self.fTop = ::ToDouble(box.Top());
	self.fRight = ::ToDouble(box.Right());
	self.fBottom = ::ToDouble(box.Bottom());
	const size_t selfPlace = things.size();
	things.push_back(self);
	const Packed packed(things, false);
	const size_t wanted = static_cast<size_t>(most);
	KIDMCPRust::Answer answer(::kid_spatial_nearest(packed.Get(), selfPlace, wanted + mine.size(), reach));
	if (!answer.Ok())
	{
		why = answer.Why();
		return kFailure;
	}
	ScriptListData list;
	for (size_t i = 0; i < answer.Ints() && list.size() < wanted; ++i)
	{
		const size_t at = static_cast<size_t>(answer.Int(i));
		if (at >= selfPlace || own[at])
			continue;
		ScriptListData one;
		one.push_back(ObjectOf(db, things[at].fUID));
		ScriptData distance;
		distance.SetUnit(PMReal(answer.Real(i)), ScriptData::kXCoordinate, script, data->GetRequestContext());
		one.push_back(distance);
		list.push_back(ScriptData(one));
	}
	data->AppendReturnData(script, methodID, ScriptData(list));
	return kSuccess;
}


ErrorCode KIDMCPSpatial::ItemsLeaving(ScriptID methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef target = ::GetUIDRef(script);
	IDataBase* const db = target.GetDataBase();
	InterfacePtr<IDocument> doc(db, (db != nil) ? db->GetRootUID() : kInvalidUID, UseDefaultIID());
	InterfacePtr<IPageList> pageList(doc, UseDefaultIID());
	std::vector<UID> spreads;
	SpreadsAsked(target, spreads);
	InterfacePtr<IDocument> asDocument(target, UseDefaultIID());
	if (db == nil || doc == nil || pageList == nil || (asDocument == nil && spreads.empty()))
	{
		why = "this is no document and no spread";
		return kFailure;
	}
	// A document's parent spreads are asked too, after its own (2026-12-18): an item on a parent shows on every page that uses it,
	// and a folio that landed on a parent's pasteboard was named nowhere. Its other questions stay with its own spreads.
	if (asDocument != nil)
	{
		InterfacePtr<IMasterSpreadList> masters(doc, UseDefaultIID());
		for (int32 m = 0; masters != nil && m < masters->GetMasterSpreadCount(); ++m)
			spreads.push_back(masters->GetNthMasterSpreadUID(m));
	}
	int edge = 0;		// 0 the pages, 1 with the bleed, 2 with the slug
	ScriptData e;
	if (data->ExtractRequestData(p_KIDMCPSpatialEdge, e) == kSuccess && e.GetType() != ScriptData::s_empty)
	{
		const std::string word = Lower(e);
		if (word == "bleed")
			edge = 1;
		else if (word == "slug")
			edge = 2;
		else if (word != "page")
		{
			why = "edge is \"page\" (the default), \"bleed\" or \"slug\"";
			return kInvalidParameterError;
		}
	}
	bool16 flag = kFalse;
	bool outsideToo = false;
	Judged how;
	how.fByShape = false;
	ScriptData o, s;
	if (data->ExtractRequestData(p_KIDMCPSpatialOutsideToo, o) == kSuccess && o.GetBoolean(&flag) == kSuccess)
		outsideToo = (flag != kFalse);
	if (data->ExtractRequestData(p_KIDMCPSpatialStroke, s) == kSuccess && s.GetBoolean(&flag) == kSuccess)
		how.fStroke = (flag != kFalse);

	// The document's bleed or slug: top and bottom as they are; the inside offset is kept in left, the outside in right
	// (IPageSetupPrefs.h) - "all the same" keeps the one value in top.
	double top = 0, bottom = 0, inside = 0, outside = 0;
	InterfacePtr<IPageSetupPrefs> setup(doc->GetDocWorkSpace(), IID_IPAGEPREFERENCES);
	if (edge != 0 && setup != nil)
	{
		const PMRect offsets = (edge == 1) ? setup->GetBleedBoxPref() : setup->GetSlugBoxPref();
		const bool uniform = ((edge == 1) ? setup->GetUseUniformBleed() : setup->GetUseUniformSlug()) != kFalse;
		top = ::ToDouble(offsets.Top());
		bottom = uniform ? top : ::ToDouble(offsets.Bottom());
		inside = uniform ? top : ::ToDouble(offsets.Left());
		outside = uniform ? top : ::ToDouble(offsets.Right());
	}

	ScriptListData list;
	for (size_t sp = 0; sp < spreads.size(); ++sp)
	{
		InterfacePtr<ISpread> spread(db, spreads[sp], UseDefaultIID());
		const int32 pages = (spread != nil) ? spread->GetNumPages() : 0;
		if (pages <= 0)
			continue;
		// The box that encloses the spread's pages, and the pages at its two ends: a left page's outside is its left
		// edge, a right page's its right; the edge at the spine has the inside offset.
		double l = 0, t = 0, r = 0, b = 0;
		UID leftmost = kInvalidUID, rightmost = kInvalidUID;
		bool any = false;
		for (int32 p = 0; p < pages; ++p)
		{
			InterfacePtr<IGeometry> page(spread->QueryNthPage(p));
			if (page == nil)
				continue;
			const PMRect box = page->GetStrokeBoundingBox(::InnerToPasteboardMatrix(page));
			const double pl = ::ToDouble(box.Left()), pt = ::ToDouble(box.Top()), pr = ::ToDouble(box.Right()), pb = ::ToDouble(box.Bottom());
			if (!any || pl < l)
			{
				l = pl;
				leftmost = ::GetUID(page);
			}
			if (!any || pr > r)
			{
				r = pr;
				rightmost = ::GetUID(page);
			}
			t = any ? (std::min)(t, pt) : pt;
			b = any ? (std::max)(b, pb) : pb;
			any = true;
		}
		if (!any)
			continue;
		const double leftOffset = (pageList->GetPageType(leftmost) == kLeftPage) ? outside : inside;
		const double rightOffset = (pageList->GetPageType(rightmost) == kLeftPage) ? inside : outside;
		const double boundary[4] = { Snap(l - leftOffset), Snap(t - top), Snap(r + rightOffset), Snap(b + bottom) };

		std::vector<Thing> things;
		ThingsOfSpread(db, spreads[sp], how, things);
		if (things.empty())
			continue;
		const Packed packed(things, false);
		KIDMCPRust::Answer answer(::kid_spatial_leaving(packed.Get(), boundary, outsideToo ? 1 : 0));
		if (!answer.Ok())
		{
			why = answer.Why();
			return kFailure;
		}
		if (list.size() + answer.Ints() > kMostRows)
		{
			why = TooMany(list.size() + answer.Ints(), "items so far");
			return kFailure;
		}
		for (size_t i = 0; i < answer.Ints(); ++i)
		{
			const size_t at = static_cast<size_t>(answer.Int(i));
			if (at < things.size())
				list.push_back(ObjectOf(db, things[at].fUID));
		}
	}
	data->AppendReturnData(script, methodID, ScriptData(list));
	return kSuccess;
}


ErrorCode KIDMCPSpatial::DuplicateItems(ScriptID methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef target = ::GetUIDRef(script);
	IDataBase* const db = target.GetDataBase();
	std::vector<UID> spreads;
	SpreadsAsked(target, spreads);
	InterfacePtr<IDocument> asDocument(target, UseDefaultIID());
	if (db == nil || (asDocument == nil && spreads.empty()))
	{
		why = "this is no document and no spread";
		return kFailure;
	}
	double tolerance = 0.01;
	// AT MOST THE LARGEST PAGE (2026-12-11, a review): 1e308 was taken, and every item a duplicate of every other.
	if (ReadLength(data, script, p_KIDMCPSpatialTolerance, tolerance) && !(tolerance >= 0 && tolerance <= 15552))
	{
		why = "tolerance is how far a side may differ, in the script's units, from 0 to 15552 pt - the largest page (left out: a "
			  "hundredth of a point)";
		return kInvalidParameterError;
	}
	Judged how;
	how.fByShape = false;
	how.fStroke = false;		// the path's box: two copies with different strokes stand in the same place
	ScriptListData list;
	for (size_t sp = 0; sp < spreads.size(); ++sp)
	{
		std::vector<Thing> things;
		ThingsOfSpread(db, spreads[sp], how, things);
		if (things.size() < 2)
			continue;
		const Packed packed(things, false);
		KIDMCPRust::Answer answer(::kid_spatial_duplicates(packed.Get(), tolerance));
		if (!answer.Ok())
		{
			why = answer.Why();
			return kFailure;
		}
		size_t at = 0;
		while (at < answer.Ints())
		{
			const size_t count = static_cast<size_t>(answer.Int(at++));
			ScriptListData group;
			for (size_t k = 0; k < count && at < answer.Ints(); ++k, ++at)
			{
				const size_t place = static_cast<size_t>(answer.Int(at));
				if (place < things.size())
					group.push_back(ObjectOf(db, things[place].fUID));
			}
			if (group.size() >= 2)
				list.push_back(ScriptData(group));
		}
		if (list.size() > kMostRows)
		{
			why = TooMany(list.size(), "groups so far");
			return kFailure;
		}
	}
	data->AppendReturnData(script, methodID, ScriptData(list));
	return kSuccess;
}

// End, KIDMCPSpatial.cpp.
