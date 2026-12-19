//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - SVG made InDesign's own paths: see KIDMCPSvgPlace.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "CmdUtils.h"
#include "ErrorUtils.h"
#include "FileUtils.h"
#include "ICommand.h"
#include "ICommandSequence.h"			// IAbortableCmdSeq - one undo step, rolled back together
#include "IDocument.h"
#include "IDocumentLayer.h"
#include "IGeometry.h"
#include "IGraphicAttributeUtils.h"		// fill, stroke, weight, cap, join, miter, tint, even-odd - one command each
#include "IGroupCmdData.h"
#include "IHierarchy.h"
#include "IHierarchyCmdData.h"			// a made item put where the SVG stood among its siblings
#include "ILayerUtils.h"				// QueryDocumentActiveLayer - where a new item goes
#include "ILink.h"						// GetResource - a placed SVG's link
#include "ILinkManager.h"				// QueryLinksByObjectUID
#include "ILinkResource.h"				// GetLongName - the file the link names
#include "IMainItemTOPData.h"			// GetTOPSplineItemUID - text on the frame's path, which a frame taken away takes with it
#include "INewPageItemCmdData.h"
#include "IPageItemVisibilityFacade.h"	// GetVisibleState, Hide - a hidden SVG's paths are hidden as it was
#include "IPathUtils.h"					// CreateSpline
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IScriptUtils.h"				// SetScriptingTag - the label kesSvgReport
#include "ISpread.h"
#include "ISpreadLayer.h"
#include "ISwatchUtils.h"				// GetNoneSwatchUID
#include "IXPAttributeFacade.h"			// SetOpacity, ApplyAttributes - the object's, the fill's and the stroke's opacity
#include "IXPAttributeSuite.h"
#include "EPSID.h"						// kSVGItem - a placed SVG
#include "GenericID.h"					// kAddToHierarchyCmdBoss, kRemoveFromHierarchyCmdBoss
#include "GraphicTypes.h"				// kPMCsCalRGB; kPMMiterJoin / Round / Bevel, kPMButtCap / Round / Square
#include "GroupID.h"					// kGroupCmdBoss, kGroupItemBoss
#include "LayerID.h"					// kSpreadLayerBoss
#include "PageItemScrapID.h"			// kDeleteCmdBoss
#include "PersistUtils.h"				// ::GetUIDRef
#include "PMPathPoint.h"
#include "ScriptData.h"
#include "ScriptingID.h"				// kInvalidParameterError
#include "SpreadID.h"					// kPageBoss
#include "TransformUtils.h"				// InnerToPasteboardMatrix
#include "UIDList.h"
#include "Utils.h"

#include "KIDMCPColours.h"				// Unnamed - a colour by its values, made once
#include "KIDMCPFormulaPath.h"			// Points, PointsPerUnit, WriteItemPaths
#include "KIDMCPItemSize.h"				// RulersZero - where the rulers' zero stands for a page; WhyLocked, PathOutOfMeasure
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPSvgPlace.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace
{

using KIDMCPCurveMath::Knot;
using KIDMCPCurveMath::Path;
using KIDMCPCurveMath::Paths;
using KIDMCPCurveMath::Pt;

const char* const kReportLabel = "kesSvgReport";

/** Every knot's three points through `m`. */
void Carry(const PMMatrix& m, Paths& paths)
{
	for (size_t i = 0; i < paths.size(); ++i)
		for (size_t k = 0; k < paths[i].knots.size(); ++k)
		{
			Pt* const points[3] = { &paths[i].knots[k].in, &paths[i].knots[k].at, &paths[i].knots[k].out };
			for (int j = 0; j < 3; ++j)
			{
				PMPoint p(points[j]->x, points[j]->y);
				m.Transform(&p);
				points[j]->x = ::ToDouble(p.X());
				points[j]->y = ::ToDouble(p.Y());
			}
		}
}

bool ReadFile(const IDFile& file, std::string& text, std::string& why);

/** The SVG's text: `source` given as the SVG itself (text beginning with '<'), a File, or a full Windows path. */
bool SourceOf(IScriptRequestData* data, std::string& text, std::string& why)
{
	ScriptData given;
	if (data->ExtractRequestData(p_KIDMCPSvgSource, given) != kSuccess || given.IsEmpty())
	{
		why = "give the SVG - its text, or its file (a File, or its full path)";
		return false;
	}
	IDFile file;
	if (given.GetType() == ScriptData::s_file)
	{
		if (given.GetFile(&file, data->GetRequestContext(), kFalse) != kSuccess)
		{
			why = "the File given could not be read as a path";
			return false;
		}
	}
	else
	{
		PMString pm;
		if (given.GetPMString(pm) != kSuccess || pm.IsEmpty())
		{
			why = "give the SVG - its text, or its file (a File, or its full path)";
			return false;
		}
		const std::string s = pm.GetUTF8String();
		size_t first = 0;
		while (first < s.size() && (s[first] == ' ' || s[first] == '\t' || s[first] == '\r' || s[first] == '\n'))
			++first;
		if (first < s.size() && s[first] == '<')
		{
			text = s;
			return true;
		}
		if (s[0] == '~' || s[0] == '/')
		{
			why = "a path given as a string is a Windows path - C:\\folder\\name.svg, as File.fsName gives it - and \"" + s
				  + "\" is in ExtendScript's own form: give the File itself, or its fsName";
			return false;
		}
		file = FileUtils::PMStringToSysFile(pm);
	}
	return ReadFile(file, text, why);
}

/** The whole of a file, as bytes (an SVG is UTF-8; a byte-order mark is skipped by the reader). */
bool ReadFile(const IDFile& file, std::string& text, std::string& why)
{
	const PMString path = FileUtils::SysFileToPMString(file);
	if (!FileUtils::DoesFileExist(file) || FileUtils::IsDirectory(file))
	{
		why = "there is no SVG file at " + std::string(path.GetUTF8String());
		return false;
	}
	PMString wide(path);
	std::ifstream in(reinterpret_cast<const wchar_t*>(wide.GrabUTF16Buffer(nil)), std::ios::in | std::ios::binary);
	if (!in)
	{
		why = "the SVG file could not be read: " + std::string(path.GetUTF8String());
		return false;
	}
	// The reader takes 64 MB and no more (KIDMCPSvg.h): a larger file is refused here, before its bytes are held.
	const std::streamoff kMostBytes = 64 * 1024 * 1024;
	in.seekg(0, std::ios::end);
	const std::streamoff size = in.tellg();
	in.seekg(0, std::ios::beg);
	if (!in || size < 0)
	{
		why = "the SVG file could not be read: " + std::string(path.GetUTF8String());
		return false;
	}
	if (size > kMostBytes)
	{
		why = "the SVG is larger than 64 MB";
		return false;
	}
	text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	return true;
}

/** The spread layer of the document's active layer on `spread` - where a new item goes (SDKLayoutHelper's
	GetActiveSpreadLayerRef, as KIDMCPPdfShot has it). nil, and why, when there is none or it is locked. */
UIDRef ActiveSpreadLayer(IDataBase* db, UID spreadUID, std::string& why)
{
	InterfacePtr<IDocument> document(db, db->GetRootUID(), UseDefaultIID());
	InterfacePtr<ISpread> spread(db, spreadUID, UseDefaultIID());
	Utils<ILayerUtils> layerUtils;
	InterfacePtr<IDocumentLayer> layer((layerUtils.Exists() && document != nil) ? layerUtils->QueryDocumentActiveLayer(document) : nil);
	if (spread == nil || layer == nil)
	{
		why = "the page's spread has no active layer to put the paths on";
		return UIDRef(nil, kInvalidUID);
	}
	if (layer->IsLocked())
	{
		why = "the active layer is locked - unlock it, or make another layer active";
		return UIDRef(nil, kInvalidUID);
	}
	int32 position = 0;
	InterfacePtr<ISpreadLayer> spreadLayer(spread->QueryLayer(layer, &position, kFalse));
	if (spreadLayer == nil)
	{
		why = "the active layer has no place on the page's spread";
		return UIDRef(nil, kInvalidUID);
	}
	return ::GetUIDRef(spreadLayer);
}

/** How far a tree's shapes reach on the pasteboard: the box round every point of every knot (its handles too), and the shape
	that stands farthest from where the SVG's own corner goes - the one named when the reach is out of all measure. */
struct Reach
{
	bool		any, finite;
	double		low[2], high[2], farthest;
	std::string	farId;
	Reach() : any(false), finite(true), farthest(-1.0) { low[0] = low[1] = high[0] = high[1] = 0.0; }
};

void Measure(const KIDMCPSvg::Node& node, const PMMatrix& toPasteboard, const PMPoint& corner, Reach& reach)
{
	for (size_t i = 0; i < node.paths.size(); ++i)
		for (size_t k = 0; k < node.paths[i].knots.size(); ++k)
		{
			const Knot& knot = node.paths[i].knots[k];
			const Pt* const points[3] = { &knot.in, &knot.at, &knot.out };
			for (int j = 0; j < 3; ++j)
			{
				PMPoint p(points[j]->x, points[j]->y);
				toPasteboard.Transform(&p);
				const double x = ::ToDouble(p.X()), y = ::ToDouble(p.Y());
				if (!std::isfinite(x) || !std::isfinite(y))
				{
					if (reach.finite)
						reach.farId = node.id;
					reach.finite = false;
					continue;
				}
				reach.low[0] = reach.any ? std::min(reach.low[0], x) : x;
				reach.low[1] = reach.any ? std::min(reach.low[1], y) : y;
				reach.high[0] = reach.any ? std::max(reach.high[0], x) : x;
				reach.high[1] = reach.any ? std::max(reach.high[1], y) : y;
				reach.any = true;
				const double away = std::max(std::fabs(x - ::ToDouble(corner.X())), std::fabs(y - ::ToDouble(corner.Y())));
				if (reach.finite && away > reach.farthest)
				{
					reach.farthest = away;
					reach.farId = node.id;
				}
			}
		}
	for (size_t i = 0; i < node.children.size(); ++i)		// (a tree KIDMCPSvg::Read gives is never deeper than 256)
		Measure(node.children[i], toPasteboard, corner, reach);
}

/** Makes the tree's items: each shape a path item, each group a group - then paints them all as the SVG says (PaintAll).
	THE PAINT IS GIVEN BY VALUE, NOT BY SHAPE: one command for each value of each setting, to every shape that takes it (an
	 icon set of 2,000 shapes in three colours is three fill commands, not 2,000 of each setting - every command costs InDesign
	 about half a millisecond, measured 2026-11-16). */
class Maker
{
public:
	Maker(IDataBase* db, const PMMatrix& toPasteboard, const UIDRef& parent) : fDB(db), fToPasteboard(toPasteboard), fParent(parent) {}

	UIDRef Make(const KIDMCPSvg::Node& node, std::string& why)
	{
		if (!node.group)
			return Shape(node, why);
		UIDList children(fDB);
		for (size_t i = 0; i < node.children.size(); ++i)
		{
			const UIDRef child = Make(node.children[i], why);
			if (child.GetDataBase() == nil)
				return child;
			children.Append(child.GetUID());
		}
		if (children.Length() == 0)
		{
			why = "the SVG draws nothing InDesign can hold";
			return UIDRef(nil, kInvalidUID);
		}
		if (children.Length() == 1)
			return children.GetRef(0);
		const UIDRef group = Group(children, why);
		if (group.GetDataBase() != nil && node.style.opacity < 1.0 && Opacities(UIDList(group), node.style.opacity, 1.0, 1.0) != kSuccess)
		{
			why = "InDesign did not give a group its opacity";
			return UIDRef(nil, kInvalidUID);
		}
		return group;
	}

	/** Every shape made so far painted: for each setting, one command for each of its values, given to all the shapes that take
		it - the fill and its tint, the stroke, and for the stroked shapes its tint, weight, cap, join and miter limit - then the
		even-odd rule and the opacities. Inside the caller's sequence. */
	ErrorCode PaintAll(std::string& why)
	{
		Utils<IGraphicAttributeUtils> attrs;
		if (!attrs.Exists())
		{
			why = "InDesign's graphic attributes could not be reached";
			return kFailure;
		}
		std::map<UID, std::vector<UID> > fills, strokes;
		std::map<double, std::vector<UID> > weights, miters;
		std::map<int32, std::vector<UID> > caps, joins;
		std::map<std::vector<double>, std::vector<UID> > opacities;
		std::vector<UID> all, stroked, evenOdd;
		for (size_t i = 0; i < fWanted.size(); ++i)
		{
			const Wanted& w = fWanted[i];
			all.push_back(w.item);
			fills[w.fill].push_back(w.item);
			strokes[w.stroke].push_back(w.item);
			// A stroke of None keeps the weight it was made with: a weight of 0 given to a stroke of None paints a stroke (the
			//  DOM's own defect - measured on its property, so not walked into here).
			if (w.stroked)
			{
				stroked.push_back(w.item);
				weights[w.weight].push_back(w.item);
				caps[w.cap].push_back(w.item);
				joins[w.join].push_back(w.item);
				miters[w.miter].push_back(w.item);
			}
			if (w.evenOdd)
				evenOdd.push_back(w.item);
			if (w.opacities[0] < 1.0 || w.opacities[1] < 1.0 || w.opacities[2] < 1.0)
				opacities[w.opacities].push_back(w.item);
		}
		ErrorCode result = kSuccess;
		for (std::map<UID, std::vector<UID> >::const_iterator f = fills.begin(); result == kSuccess && f != fills.end(); ++f)
		{
			const UIDList items = ListOf(f->second);
			result = Run(attrs->CreateFillRenderingCommand(f->first, &items, kTrue, kTrue));
		}
		if (result == kSuccess && !all.empty())
		{
			const UIDList items = ListOf(all);
			result = Run(attrs->CreateFillTintCommand(PMReal(100.0), &items, kTrue, kTrue));
		}
		for (std::map<UID, std::vector<UID> >::const_iterator s = strokes.begin(); result == kSuccess && s != strokes.end(); ++s)
		{
			const UIDList items = ListOf(s->second);
			result = Run(attrs->CreateStrokeRenderingCommand(s->first, &items, kTrue, kTrue));
		}
		if (result == kSuccess && !stroked.empty())
		{
			const UIDList items = ListOf(stroked);
			result = Run(attrs->CreateStrokeTintCommand(PMReal(100.0), &items, kTrue, kTrue));
		}
		for (std::map<double, std::vector<UID> >::const_iterator v = weights.begin(); result == kSuccess && v != weights.end(); ++v)
		{
			const UIDList items = ListOf(v->second);
			result = Run(attrs->CreateStrokeWeightCommand(PMReal(v->first), &items, kTrue, kTrue));
		}
		for (std::map<int32, std::vector<UID> >::const_iterator c = caps.begin(); result == kSuccess && c != caps.end(); ++c)
		{
			const UIDList items = ListOf(c->second);
			result = Run(attrs->CreateLineCapCommand(c->first, &items, kTrue, kTrue));
		}
		for (std::map<int32, std::vector<UID> >::const_iterator j = joins.begin(); result == kSuccess && j != joins.end(); ++j)
		{
			const UIDList items = ListOf(j->second);
			result = Run(attrs->CreateJoinTypeCommand(j->first, &items, kTrue, kTrue));
		}
		for (std::map<double, std::vector<UID> >::const_iterator m = miters.begin(); result == kSuccess && m != miters.end(); ++m)
		{
			const UIDList items = ListOf(m->second);
			result = Run(attrs->CreateMiterLimitCommand(PMReal(m->first), &items, kTrue, kTrue));
		}
		if (result == kSuccess && !evenOdd.empty())
		{
			const UIDList items = ListOf(evenOdd);
			result = Run(attrs->CreateEvenOddCommand(kTrue, &items, kTrue, kTrue));
		}
		for (std::map<std::vector<double>, std::vector<UID> >::const_iterator o = opacities.begin(); result == kSuccess && o != opacities.end(); ++o)
			result = Opacities(ListOf(o->second), o->first[0], o->first[1], o->first[2]);
		if (result != kSuccess)
			why = "InDesign did not paint the SVG's paths (its error " + std::to_string(static_cast<int>(result)) + ")";
		fWanted.clear();
		return result;
	}

private:
	/** What a shape is painted with, as the commands take it - kept from its making until PaintAll. */
	struct Wanted
	{
		UID					item, fill, stroke;
		bool				stroked, evenOdd;
		double				weight, miter;
		int32				cap, join;
		std::vector<double>	opacities;		// the object's, the fill's, the stroke's (0 to 1)
	};

	/** One shape: a path item made by IPathUtils::CreateSpline from its first path, each point of the kind WriteItemPaths gives
		it (a line's point, a smooth point, a corner) - a shape of one path is done then; when there are more (a compound path),
		all of its paths written again in the item's own coordinates. Its paint kept for PaintAll. */
	UIDRef Shape(const KIDMCPSvg::Node& node, std::string& why)
	{
		const UIDRef none(nil, kInvalidUID);
		Paths onPasteboard = node.paths;
		Carry(fToPasteboard, onPasteboard);
		if (onPasteboard.empty() || onPasteboard[0].knots.size() < 2)
		{
			why = "a shape of the SVG has no path";
			return none;
		}
		PMPathPointList first;
		for (size_t k = 0; k < onPasteboard[0].knots.size(); ++k)
			first.push_back(KIDMCPFormulaPath::PointOf(onPasteboard[0].knots[k]));
		Utils<IPathUtils> pathUtils;
		const UIDRef made = pathUtils.Exists() ? pathUtils->CreateSpline(fParent, first, INewPageItemCmdData::kDefaultGraphicAttributes, kTrue,
																	   onPasteboard[0].closed, Transform::PasteboardCoordinates())
											   : none;
		InterfacePtr<IGeometry> geometry(made, UseDefaultIID());
		if (made.GetDataBase() == nil || made.GetUID() == kInvalidUID || geometry == nil)
		{
			why = "InDesign did not make a path item";
			return none;
		}
		if (onPasteboard.size() > 1)
		{
			// All the paths, in the item's own coordinates - written as the formula doors write theirs.
			Paths inner = onPasteboard;
			const PMMatrix toPasteboard = ::InnerToPasteboardMatrix(geometry);
			if (toPasteboard.IsSingular())
			{
				why = "InDesign made a path item with no size";
				return none;
			}
			Carry(toPasteboard.Inverse(), inner);
			if (KIDMCPFormulaPath::WriteItemPaths(made, inner, why) != kSuccess)
				return none;
		}
		if (!Keep(made, node.style, why))
			return none;
		return made;
	}

	/** A colour's swatch: the None swatch, or an unnamed RGB colour - once for each colour. */
	UID Swatch(const KIDMCPSvg::Paint& paint)
	{
		if (paint.none)
		{
			Utils<ISwatchUtils> swatches;
			return swatches.Exists() ? swatches->GetNoneSwatchUID(fDB) : kInvalidUID;
		}
		const int key = (paint.rgb.r << 16) | (paint.rgb.g << 8) | paint.rgb.b;
		std::map<int, UID>::const_iterator at = fColours.find(key);
		if (at != fColours.end())
			return at->second;
		ColorArray parts;
		parts.push_back(PMReal(paint.rgb.r / 255.0));
		parts.push_back(PMReal(paint.rgb.g / 255.0));
		parts.push_back(PMReal(paint.rgb.b / 255.0));
		const UID made = KIDMCPColours::Unnamed(fDB, kPMCsCalRGB, parts);
		fColours[key] = made;
		return made;
	}

	ErrorCode Run(ICommand* command)
	{
		InterfacePtr<ICommand> owned(command);
		return (owned != nil) ? CmdUtils::ProcessCommand(owned) : kFailure;
	}

	/** A shape's paint kept for PaintAll: its colours made (or found) now, its settings as the commands take them. */
	bool Keep(const UIDRef& item, const KIDMCPSvg::Style& style, std::string& why)
	{
		Wanted wanted;
		wanted.item = item.GetUID();
		wanted.fill = Swatch(style.fill);
		wanted.stroke = Swatch(style.stroke);
		if (wanted.fill == kInvalidUID || wanted.stroke == kInvalidUID)
		{
			why = "a colour of the SVG could not be made in the document";
			return false;
		}
		wanted.stroked = !style.stroke.none;
		wanted.evenOdd = style.evenOdd;
		// (0 to 800 pt, the Stroke panel's own range: the command takes any number - a stroke-width of 1e9 made a stroke of 1e9 pt,
		//  measured 2026-12-13 - as the miter limit below is kept to its 1 to 500)
		wanted.weight = (style.strokeWidth > 800.0) ? 800.0 : ((style.strokeWidth >= 0.0) ? style.strokeWidth : 0.0);
		wanted.miter = std::max(1.0, std::min(500.0, style.miterLimit));
		wanted.cap = (style.cap == 1) ? kPMRoundCap : ((style.cap == 2) ? kPMSquareCap : kPMButtCap);
		wanted.join = (style.join == 1) ? kPMRoundJoin : ((style.join == 2) ? kPMBevelJoin : kPMMiterJoin);
		wanted.opacities.push_back(style.opacity);
		wanted.opacities.push_back(style.fillOpacity);
		wanted.opacities.push_back(style.strokeOpacity);
		fWanted.push_back(wanted);
		return true;
	}

	UIDList ListOf(const std::vector<UID>& uids) const
	{
		UIDList list(fDB);						// never UIDList() - Append to a default one is dropped
		for (size_t i = 0; i < uids.size(); ++i)
			list.Append(uids[i]);
		return list;
	}

	/** The object's opacity, and the fill's and the stroke's (0 to 1 each; InDesign's are percents). */
	ErrorCode Opacities(const UIDList& items, double object, double fill, double stroke)
	{
		Utils<IXPAttributeFacade> xp;
		if (!xp.Exists())
			return kFailure;
		ErrorCode result = kSuccess;
		if (object < 1.0)
			result = xp->SetOpacity(items, PMReal(object * 100.0));
		IXPAttributeSuite::AttributeList list;
		if (fill < 1.0)
			list.push_back(IXPAttributeSuite::AttributeTypeAndValue(IXPAttributeSuite::kFillBlendingOpacity, PMReal(fill * 100.0)));
		if (stroke < 1.0)
			list.push_back(IXPAttributeSuite::AttributeTypeAndValue(IXPAttributeSuite::kStrokeBlendingOpacity, PMReal(stroke * 100.0)));
		if (result == kSuccess && !list.empty())
			result = xp->ApplyAttributes(items, list);
		return result;
	}

	/** The items grouped (kGroupCmdBoss): the group is their parent afterwards. */
	UIDRef Group(const UIDList& children, std::string& why)
	{
		InterfacePtr<ICommand> group(CmdUtils::CreateCommand(kGroupCmdBoss));
		InterfacePtr<IGroupCmdData> data(group, UseDefaultIID());
		if (group == nil || data == nil)
		{
			why = "InDesign's command to group could not be made";
			return UIDRef(nil, kInvalidUID);
		}
		data->Set(new UIDList(children));
		group->SetItemList(children);
		if (CmdUtils::ProcessCommand(group) != kSuccess)
		{
			why = "InDesign did not group the SVG's paths";
			return UIDRef(nil, kInvalidUID);
		}
		InterfacePtr<IHierarchy> first(children.GetRef(0), UseDefaultIID());
		const UID parent = (first != nil) ? first->GetParentUID() : kInvalidUID;
		if (parent == kInvalidUID || fDB->GetClass(parent) != kGroupItemBoss)
		{
			why = "InDesign grouped the SVG's paths, but the group could not be found";
			return UIDRef(nil, kInvalidUID);
		}
		return UIDRef(fDB, parent);
	}

	IDataBase*			fDB;
	PMMatrix			fToPasteboard;
	UIDRef				fParent;
	std::map<int, UID>	fColours;
	std::vector<Wanted>	fWanted;
};

/** The report written on the made item: its label kesSvgReport. Inside the caller's sequence. */
ErrorCode WriteReport(IScriptRequestData* data, IScript* made, const KIDMCPSvg::Report& report)
{
	Utils<IScriptUtils> scriptUtils;
	InterfacePtr<IScript> held(made, UseDefaultIID());
	if (!scriptUtils || held == nil)
		return kFailure;
	ScriptList list;
	list.push_back(held);
	PMString words;
	words.SetUTF8String(report.Words());
	words.SetTranslatable(kFalse);
	return scriptUtils->SetScriptingTag(list, data->GetRequestContext(), words, PMString(kReportLabel));
}

/** `made` moved into `parent` at `index` among its children (IHierarchy's first child is the back) - KIDMCPOffsetPath's way of
	putting a new item next to another. Inside the caller's sequence. */
ErrorCode PutAt(const UIDRef& made, const UIDRef& parent, int32 index)
{
	InterfacePtr<ICommand> remove(CmdUtils::CreateCommand(kRemoveFromHierarchyCmdBoss));
	InterfacePtr<ICommand> add(CmdUtils::CreateCommand(kAddToHierarchyCmdBoss));
	InterfacePtr<IHierarchyCmdData> addData(add, UseDefaultIID());
	if (remove == nil || add == nil || addData == nil)
		return kFailure;
	remove->SetItemList(UIDList(made));
	ErrorCode result = CmdUtils::ProcessCommand(remove);
	if (result != kSuccess)
		return result;
	K2Vector<int32> indexes;
	indexes.push_back(index);
	addData->SetParent(UIDList(parent));
	addData->SetIndexInParent(indexes);
	add->SetItemList(UIDList(made));
	return CmdUtils::ProcessCommand(add);
}

/** The file a placed item's link names, and whether it is there. */
bool LinkedFile(const UIDRef& item, IDFile& file, std::string& why)
{
	IDataBase* const db = item.GetDataBase();
	InterfacePtr<ILinkManager> links(db, db->GetRootUID(), UseDefaultIID());
	UIDList found(db);						// never UIDList() - Append to a default one is dropped
	if (links == nil || links->QueryLinksByObjectUID(item.GetUID(), found) == 0 || found.Length() == 0)
	{
		why = "this SVG has no link to read its file from - an SVG kept in the document (embedded) is not read";
		return false;
	}
	InterfacePtr<ILink> link(db, found.At(0), UseDefaultIID());
	InterfacePtr<ILinkResource> resource(db, (link != nil) ? link->GetResource() : kInvalidUID, UseDefaultIID());
	if (resource == nil)
	{
		why = "this SVG's link names no file";
		return false;
	}
	const PMString path(resource->GetLongName(false));
	file = FileUtils::PMStringToSysFile(path);
	if (path.IsEmpty() || !FileUtils::DoesFileExist(file))
	{
		why = "the SVG's file is not where its link says (moved, renamed or deleted): " + std::string(path.GetUTF8String());
		return false;
	}
	return true;
}

/** The one undo step the items are made in, named - nil with why when it is not begun.
	Commands under a set global error end in protective shutdown (CmdUtils.h), so no step is begun under one. */
IAbortableCmdSeq* Begin(const char* name, std::string& why)
{
	if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
	{
		why = "InDesign has an error pending from something before this, so no command is run";
		return nil;
	}
	IAbortableCmdSeq* const sequence = CmdUtils::BeginAbortableCmdSeq("KIDMCPSvgPlace");
	if (sequence == nil)
	{
		why = "InDesign's command sequence could not be begun";
		return nil;
	}
	PMString shown(name);
	shown.SetTranslatable(kFalse);
	sequence->SetName(shown);
	return sequence;
}

}	// namespace


UIDRef KIDMCPSvgPlace::Make(const KIDMCPSvg::Node& root, const PMMatrix& toPasteboard, const UIDRef& parentLayer, std::string& why)
{
	// NOTHING IS MADE OUT OF ALL MEASURE - the limit of every path this plug-in writes (KIDMCPItemSize::PathOutOfMeasure:
	//  InDesign's largest page side past the spread, or a point that is no number). An SVG may stand a shape 1e14 of its units
	//  away, and an origin may be given a million points off: the path commands ask nothing and put the item there (measured
	//  2026-12-11 and 12-13). Asked of the whole tree before the first command, so nothing is made and then taken back.
	{
		Reach reach;
		PMPoint corner(0.0, 0.0);
		toPasteboard.Transform(&corner);
		Measure(root, toPasteboard, corner, reach);
		const PMPoint corners[4] = { PMPoint(reach.low[0], reach.low[1]), PMPoint(reach.high[0], reach.low[1]),
									 PMPoint(reach.high[0], reach.high[1]), PMPoint(reach.low[0], reach.high[1]) };
		if (!reach.finite || (reach.any && KIDMCPItemSize::PathOutOfMeasure(parentLayer, corners, 4)))
		{
			why = "the SVG's shape" + (reach.farId.empty() ? std::string() : " \"" + reach.farId + "\"")
				  + " would stand more than 15552 pt (InDesign's largest page side) past the spread, or where no number says - nothing is made";
			return UIDRef(nil, kInvalidUID);
		}
	}
	Maker maker(parentLayer.GetDataBase(), toPasteboard, parentLayer);
	const UIDRef made = maker.Make(root, why);
	if (made.GetDataBase() == nil || maker.PaintAll(why) != kSuccess)
		return UIDRef(nil, kInvalidUID);
	return made;
}


/* Place (2026-11-16)
   See KIDMCPSvgPlace.h. The page, its spread and the active layer; the SVG read (KIDMCPSvg, tested outside InDesign); its
   viewport's top-left carried to the place asked for; the items made in one sequence; the report written on the made item. */
ErrorCode KIDMCPSvgPlace::Place(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef page = ::GetUIDRef(script);
	IDataBase* const db = page.GetDataBase();
	InterfacePtr<IHierarchy> pageHierarchy(page, UseDefaultIID());
	if (db == nil || pageHierarchy == nil || db->GetClass(page.GetUID()) != kPageBoss)
	{
		why = "kesPlaceSVG draws on a page: call it on one";
		return kInvalidParameterError;
	}

	std::string text;
	if (!SourceOf(data, text, why))
		return kInvalidParameterError;
	KIDMCPSvg::Node root;
	KIDMCPSvg::Report report;
	double width = 0.0, height = 0.0;
	if (!KIDMCPSvg::Read(text, kPointsPerPx, root, width, height, report, why))
		return kInvalidParameterError;
	if (report.paths == 0)
	{
		why = "the SVG draws nothing InDesign can hold (" + report.Words() + ")";
		return kInvalidParameterError;
	}

	// Where the viewport's top-left goes: [x, y] as the rulers give it, or the page's own top-left.
	PMPoint zero;
	if (!KIDMCPItemSize::RulersZero(page, zero, why))
		return kFailure;
	InterfacePtr<IGeometry> pageGeometry(page, UseDefaultIID());
	if (pageGeometry == nil)
	{
		why = "the page has no place on its spread";
		return kFailure;
	}
	const PMRect pageBox = pageGeometry->GetPathBoundingBox();
	PMPoint at(pageBox.Left(), pageBox.Top());
	::InnerToPasteboardMatrix(pageGeometry).Transform(&at);
	{
		ScriptData given;
		if (data->ExtractRequestData(p_KIDMCPSvgOrigin, given) == kSuccess && !given.IsEmpty())
		{
			ScriptListData pair;
			double xy[2] = { 0.0, 0.0 };
			const double ux = KIDMCPFormulaPath::PointsPerUnit(data, script, ScriptData::kXCoordinate);
			const double uy = KIDMCPFormulaPath::PointsPerUnit(data, script, ScriptData::kYCoordinate);
			if (given.GetType() != ScriptData::s_list || given.GetList(pair) != kSuccess || pair.size() != 2
				|| !KIDMCPFormulaPath::Points(pair[0], ux, ScriptData::kXCoordinate, data, script, xy[0])
				|| !KIDMCPFormulaPath::Points(pair[1], uy, ScriptData::kYCoordinate, data, script, xy[1])
				|| !(std::fabs(xy[0]) <= 1.0e6 && std::fabs(xy[1]) <= 1.0e6))
			{
				why = "the origin is where the SVG's top-left goes: [x, y] as the rulers give it, in the script's units (strings such as \"20mm\" too)";
				return kInvalidParameterError;
			}
			at = PMPoint(zero.X() + xy[0], zero.Y() + xy[1]);
		}
	}

	std::string layerWhy;
	const UIDRef layer = ActiveSpreadLayer(db, pageHierarchy->GetSpreadUID(), layerWhy);
	if (layer.GetDataBase() == nil)
	{
		why = layerWhy;
		return kInvalidParameterError;
	}

	IAbortableCmdSeq* const sequence = Begin("Place SVG as Paths", why);
	if (sequence == nil)
		return kFailure;
	const UIDRef made = Make(root, PMMatrix(1.0, 0.0, 0.0, 1.0, at.X(), at.Y()), layer, why);
	ErrorCode result = (made.GetDataBase() != nil) ? kSuccess : kFailure;
	InterfacePtr<IScript> madeScript(made, UseDefaultIID());
	if (result == kSuccess && madeScript == nil)
	{
		why = "the made item has no scripting object";
		result = kFailure;
	}
	if (result == kSuccess)
	{
		result = WriteReport(data, madeScript, report);
		if (result != kSuccess)
			why = "the made item's label kesSvgReport could not be written";
	}
	if (result != kSuccess)
	{
		CmdUtils::AbortCommandSequence(sequence);
		if (why.empty())
			why = "InDesign did not take the SVG's paths";
		return result;
	}
	CmdUtils::EndCommandSequence(sequence);

	ScriptData out;
	out.SetObject(madeScript.get());
	data->AppendReturnData(script, methodID, out);
	return kSuccess;
}


/* Convert (2026-11-16)
   See KIDMCPSvgPlace.h. The placed SVG's file through its link, read as Place reads one; the drawing laid onto the SVG item's own
   box - which holds its viewport, at whatever size and turn the item has (InnerToPasteboardMatrix) - made beside the SVG's frame,
   put where the frame stood among its siblings, and the frame (with the SVG in it) deleted: one sequence. */
ErrorCode KIDMCPSvgPlace::Convert(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef svg = ::GetUIDRef(script);
	IDataBase* const db = svg.GetDataBase();
	InterfacePtr<IHierarchy> svgHierarchy(svg, UseDefaultIID());
	InterfacePtr<IGeometry> svgGeometry(svg, UseDefaultIID());
	if (db == nil || svgHierarchy == nil || svgGeometry == nil || db->GetClass(svg.GetUID()) != kSVGItem)
	{
		why = "kesConvertToPaths is a placed SVG's: call it on one (frame.svgs[0], or the graphic of a frame)";
		return kInvalidParameterError;
	}
	// The frame the SVG is in, and where the frame stands: on a layer, or in a group.
	const UIDRef frame(db, svgHierarchy->GetParentUID());
	InterfacePtr<IHierarchy> frameHierarchy(frame, UseDefaultIID());
	const UID parentUID = (frameHierarchy != nil) ? frameHierarchy->GetParentUID() : kInvalidUID;
	const ClassID parentClass = (parentUID != kInvalidUID) ? db->GetClass(parentUID) : kInvalidClass;
	if (parentClass != kSpreadLayerBoss && parentClass != kGroupItemBoss)
	{
		why = "this SVG's frame does not stand on a layer or in a group (anchored in text, or inside another frame) - it is not converted";
		return kInvalidParameterError;
	}
	const UIDRef parent(db, parentUID);
	InterfacePtr<IHierarchy> parentHierarchy(parent, UseDefaultIID());
	const int32 index = (parentHierarchy != nil) ? parentHierarchy->GetChildIndex(frameHierarchy) : -1;
	if (index < 0)
	{
		why = "the SVG's frame could not be found among its siblings";
		return kFailure;
	}
	// ASKED BEFORE ANYTHING IS MADE: kDeleteCmdBoss takes a locked frame away without a word - one locked itself, one in a
	//  locked group, one in a group on a locked layer - and with a frame the text on its path (measured 2026-12-13).
	{
		const std::string locked = KIDMCPItemSize::WhyLocked(frame);
		if (!locked.empty())
		{
			why = "the SVG's frame is not taken away: " + locked;
			return kInvalidParameterError;
		}
		InterfacePtr<IMainItemTOPData> onPath(frame, UseDefaultIID());
		if (onPath != nil && onPath->GetTOPSplineItemUID() != kInvalidUID)
		{
			why = "the SVG's frame carries text on its path, which would be taken away with the frame - it is not converted";
			return kInvalidParameterError;
		}
	}
	// A hidden SVG's paths are hidden as it was - by its own flag or its frame's (a group's, or the layer's, hides what is made
	// in it already).
	Utils<Facade::IPageItemVisibilityFacade> visibility;
	const bool hidden = visibility.Exists() && (visibility->GetVisibleState(frame) == kFalse || visibility->GetVisibleState(svg) == kFalse);

	IDFile file;
	std::string text;
	if (!LinkedFile(svg, file, why) || !ReadFile(file, text, why))
		return kInvalidParameterError;
	KIDMCPSvg::Node root;
	KIDMCPSvg::Report report;
	double width = 0.0, height = 0.0;
	if (!KIDMCPSvg::Read(text, kPointsPerPx, root, width, height, report, why))
		return kInvalidParameterError;
	if (report.paths == 0 || !(width > 0.0) || !(height > 0.0))
	{
		why = "the SVG draws nothing InDesign can hold (" + report.Words() + ")";
		return kInvalidParameterError;
	}

	// The drawing (0..width, 0..height points) laid onto the SVG item's own box, then carried as the item is.
	const PMRect box = svgGeometry->GetPathBoundingBox();
	const PMMatrix onBox(box.Width() / width, 0.0, 0.0, box.Height() / height, box.Left(), box.Top());
	const PMMatrix toPasteboard = onBox * ::InnerToPasteboardMatrix(svgGeometry);

	IAbortableCmdSeq* const sequence = Begin("Convert SVG to Paths", why);
	if (sequence == nil)
		return kFailure;
	const UIDRef made = Make(root, toPasteboard, parent, why);
	ErrorCode result = (made.GetDataBase() != nil) ? kSuccess : kFailure;
	if (result == kSuccess && (result = PutAt(made, parent, index)) != kSuccess)
		why = "InDesign did not put the paths where the SVG stood";
	if (result == kSuccess && hidden && (result = visibility->Hide(UIDList(made))) != kSuccess)
		why = "InDesign did not hide the paths as the SVG was hidden";
	if (result == kSuccess)
	{
		InterfacePtr<ICommand> remove(CmdUtils::CreateCommand(kDeleteCmdBoss));
		if (remove != nil)
		{
			remove->SetItemList(UIDList(frame));
			result = CmdUtils::ProcessCommand(remove);
		}
		else
			result = kFailure;
		if (result != kSuccess)
			why = "InDesign did not take the SVG's frame away";
	}
	InterfacePtr<IScript> madeScript(made, UseDefaultIID());
	if (result == kSuccess && (madeScript == nil || WriteReport(data, madeScript, report) != kSuccess))
	{
		why = "the made item's label kesSvgReport could not be written";
		result = kFailure;
	}
	if (result != kSuccess)
	{
		CmdUtils::AbortCommandSequence(sequence);
		if (why.empty())
			why = "InDesign did not take the SVG's paths";
		return result;
	}
	CmdUtils::EndCommandSequence(sequence);

	ScriptData out;
	out.SetObject(madeScript.get());
	data->AppendReturnData(script, methodID, out);
	return kSuccess;
}

// End, KIDMCPSvgPlace.cpp.
