//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - page items put somewhere, and let fall (KIDMCPPutItems.h says what and why).
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPPutItems.h"

#include "ICommand.h"
#include "ICommandSequence.h"		// IAbortableCmdSeq - one step of the undo history a call
#include "IGeometry.h"
#include "IHierarchy.h"
#include "IPathGeometry.h"		// an item of paths - one that may fall in pieces
#include "IPMMatrixListData.h"		// kSetPMMatrixCmdBoss's data: one matrix an item
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IScriptUtils.h"			// SetScriptingTag - a label written, the door the label command leaves to a plug-in
#include "ITransform.h"
#include "CmdUtils.h"
#include "ErrorUtils.h"
#include "GenericID.h"				// kSetPMMatrixCmdBoss
#include "PersistUtils.h"			// GetUIDRef
#include "ScriptData.h"
#include "ScriptingID.h"			// kInvalidParameterError
#include "TextID.h"					// kInlineBoss - an item anchored in text
#include "TransformUtils.h"			// InnerToPasteboardMatrix
#include "UIDList.h"
#include "Utils.h"

#include "KIDMCPFormulaPath.h"		// ReadItemPaths / WriteItemPaths - an item falling in pieces
#include "KIDMCPItemSize.h"			// RulersZero, WhyLocked
#include "KIDMCPParticles.h"
#include "KIDMCPPlace.h"
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPTouchedPages.h"		// PageOfItem

#include <algorithm>
#include <cmath>
#include <set>
#include <vector>

namespace
{

/** An item's own label: the matrix it stood at before its first fall, and the item it was written for - "<matrix> / <uid>"
	(KIDMCPPlace::Pack). A copy carries its original's label and is another item: where the copy stands is its home. */
const char* const kHomeLabel = "kesHome";

/** How an item falls (Fall): whole - its matrix moves - or in pieces - its paths move, each piece its own way. */
struct Faller
{
	bool						inPieces = false;
	bool						labelled = false;		///< its label is its own already: nothing to write
	PMMatrix					home;					///< falling whole: its matrix to its parent at home
	KIDMCPCurveMath::Paths		homePaths;				///< in pieces: its paths at home, in its own frame
	std::vector<size_t>			pieceOf;				///< in pieces: each path's piece (KIDMCPPlace::Pieces)
	std::vector<size_t>			roots;					///< in pieces: each piece, by the path that names it
};

/** An item given, with what placing it needs. */
struct Held
{
	UIDRef					ref;
	InterfacePtr<IScript>	script;
	PMMatrix				innerToParent;			///< as it stands now
	PMMatrix				parentToPasteboard;		///< its parent's (a spread's, a group's) frame on the pasteboard
	PMRect					innerBox;				///< its own box, with its stroke
};

KIDMCPPlace::Matrix Plain(const PMMatrix& m)
{
	KIDMCPPlace::Matrix out;
	out.a = ::ToDouble(m[0]);
	out.b = ::ToDouble(m[1]);
	out.c = ::ToDouble(m[2]);
	out.d = ::ToDouble(m[3]);
	out.tx = ::ToDouble(m[4]);
	out.ty = ::ToDouble(m[5]);
	return out;
}

PMMatrix Sdk(const KIDMCPPlace::Matrix& m)
{
	return PMMatrix(PMReal(m.a), PMReal(m.b), PMReal(m.c), PMReal(m.d), PMReal(m.tx), PMReal(m.ty));
}

bool Finite(const KIDMCPPlace::Matrix& m)
{
	return std::isfinite(m.a) && std::isfinite(m.b) && std::isfinite(m.c) && std::isfinite(m.d) && std::isfinite(m.tx) && std::isfinite(m.ty);
}

/** The items argument - a page item or an array of them - every one checked before anything moves: a page item of the same
	document as the first, given once, not anchored in text, not locked, not squashed flat. */
bool ReadItems(IScriptRequestData* data, std::vector<Held>& out, std::string& why)
{
	ScriptData given;
	if (data->ExtractRequestData(p_KIDMCPContentItems, given) != kSuccess || given.IsEmpty())
	{
		why = "give the items - a page item, or an array of them";
		return false;
	}
	ScriptList scripts;
	switch (given.GetType())
	{
		case ScriptData::s_object:
			scripts.push_back(InterfacePtr<IScript>(given.QueryObject()));
			break;
		case ScriptData::s_objectlist:
			given.GetObjectList(scripts);
			break;
		case ScriptData::s_list:
		{
			ScriptListData list;
			if (given.GetList(list) == kSuccess)
				for (size_t i = 0; i < list.size(); ++i)
					scripts.push_back(InterfacePtr<IScript>(list[i].GetType() == ScriptData::s_object ? list[i].QueryObject() : nil));
			break;
		}
		default:
			break;
	}
	if (scripts.empty())
	{
		why = "give the items - a page item, or an array of them: none was given";
		return false;
	}
	if (scripts.size() > KIDMCPParticles::kMostBodies)
	{
		why = "more than " + std::to_string(KIDMCPParticles::kMostBodies) + " items were given - " + std::to_string(scripts.size());
		return false;
	}
	IDataBase* db = nil;
	std::set<UID> seen;
	for (size_t i = 0; i < scripts.size(); ++i)
	{
		const std::string which = "item " + std::to_string(i + 1);
		const UIDRef ref = (scripts[i] != nil) ? ::GetUIDRef(scripts[i]) : UIDRef();
		InterfacePtr<ITransform> transform(ref, UseDefaultIID());
		InterfacePtr<IGeometry> geometry(ref, UseDefaultIID());
		InterfacePtr<IHierarchy> hierarchy(ref, UseDefaultIID());
		if (ref.GetDataBase() == nil || transform == nil || geometry == nil || hierarchy == nil)
		{
			why = which + " is no page item";
			return false;
		}
		if (db == nil)
			db = ref.GetDataBase();
		else if (ref.GetDataBase() != db)
		{
			why = which + " is of another document than item 1";
			return false;
		}
		if (!seen.insert(ref.GetUID()).second)
		{
			why = which + " was given twice - each item once";
			return false;
		}
		const UID parent = hierarchy->GetParentUID();
		if (parent != kInvalidUID && db->GetClass(parent) == kInlineBoss)
		{
			why = which + " stands in text (it is anchored): it goes where its text goes";
			return false;
		}
		const std::string locked = KIDMCPItemSize::WhyLocked(ref);
		if (!locked.empty())
		{
			why = which + " cannot be moved: " + locked;
			return false;
		}
		Held one;
		one.ref = ref;
		one.script = scripts[i];
		one.innerToParent = transform->GetInnerToParentMatrix();
		if (one.innerToParent.IsSingular())
		{
			why = which + " is squashed flat (its width or height is 0): it cannot be turned";
			return false;
		}
		// A point times the left matrix first: parent -> the item's own frame -> the pasteboard.
		one.parentToPasteboard = one.innerToParent.Inverse() * ::InnerToPasteboardMatrix(geometry);
		one.innerBox = geometry->GetStrokeBoundingBox();
		out.push_back(one);
	}
	return true;
}

PMPoint Middle(const PMRect& box)
{
	return PMPoint((box.Left() + box.Right()) / 2, (box.Top() + box.Bottom()) / 2);
}

/** Every item's new matrix to its parent, set by ONE command: one undo step, however many items. */
ErrorCode SetMatrices(const std::vector<Held>& items, const std::vector<PMMatrix>& innerToParent, std::string& why)
{
	InterfacePtr<ICommand> command(CmdUtils::CreateCommand(kSetPMMatrixCmdBoss));
	InterfacePtr<IPMMatrixListData> list(command, IID_IPMMATRIXLISTDATA);
	if (command == nil || list == nil)
	{
		why = "InDesign's command that sets an item's matrix could not be made";
		return kFailure;
	}
	PMMatrixCollection all;
	UIDList uids(items.front().ref.GetDataBase());
	for (size_t i = 0; i < items.size(); ++i)
	{
		all.push_back(innerToParent[i]);
		uids.Append(items[i].ref.GetUID());
	}
	list->Set(all);
	command->SetItemList(uids);
	const ErrorCode result = CmdUtils::ProcessCommand(command);
	if (result != kSuccess)
		why = "InDesign did not move the items (its error " + std::to_string(static_cast<int>(result)) + ": "
			  + ErrorUtils::PMGetErrorString(result).GetUTF8String() + ")";
	return result;
}

/** The new matrix to its parent: the item as `innerToPasteboard` puts it, turned by `turn` degrees about where its middle
	stands and that point put at `to` - every number on the pasteboard. */
PMMatrix Moved(const Held& item, const PMMatrix& innerToPasteboard, const PMPoint& to, double turn)
{
	PMPoint middle = Middle(item.innerBox);
	innerToPasteboard.Transform(&middle);
	const KIDMCPPlace::Matrix placed = KIDMCPPlace::Placed(Plain(innerToPasteboard), ::ToDouble(middle.X()), ::ToDouble(middle.Y()),
														   ::ToDouble(to.X()), ::ToDouble(to.Y()), turn);
	return Sdk(placed) * item.parentToPasteboard.Inverse();		// own frame -> pasteboard -> parent
}

ErrorCode WriteLabels(IScriptRequestData* data, const ScriptList& scripts, const std::string& value)
{
	Utils<IScriptUtils> scriptUtils;
	if (!scriptUtils)
		return kFailure;
	PMString text;
	text.SetUTF8String(value);
	text.SetTranslatable(kFalse);
	return scriptUtils->SetScriptingTag(scripts, data->GetRequestContext(), text, PMString(kHomeLabel));
}

/** The door's work as ONE named step of the undo history: `work` runs inside an abortable sequence, which is ended when it
	succeeds and aborted - everything it did taken back - when it fails. */
template <typename Work>
ErrorCode OneStep(const char* name, std::string& why, Work work)
{
	IAbortableCmdSeq* const sequence = CmdUtils::BeginAbortableCmdSeq("KIDMCPPutItems");
	if (sequence == nil)
	{
		why = "InDesign's command sequence could not be begun";
		return kFailure;
	}
	PMString title(name);
	title.SetTranslatable(kFalse);
	sequence->SetName(title);
	const ErrorCode result = work();
	if (result != kSuccess)
		CmdUtils::AbortCommandSequence(sequence);
	else
		CmdUtils::EndCommandSequence(sequence);
	return result;
}

}	// namespace


ErrorCode KIDMCPPutItems::PutEach(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	(void)methodID;
	(void)script;
	std::vector<Held> items;
	if (!ReadItems(data, items, why))
		return kInvalidParameterError;

	ScriptData given;
	ScriptListData rows;
	if (data->ExtractRequestData(p_KIDMCPColorsPlaces, given) != kSuccess || given.GetList(rows) != kSuccess || rows.size() != items.size())
	{
		why = "give the places - an array of [x, y, angle], one for each item (" + std::to_string(items.size()) + "), as kesPointsAlong gives them";
		return kInvalidParameterError;
	}
	std::vector<PMMatrix> matrices;
	for (size_t i = 0; i < items.size(); ++i)
	{
		const std::string which = "place " + std::to_string(i + 1);
		ScriptListData row;
		PMReal x, y, angle;
		if (rows[i].GetList(row) != kSuccess || row.size() != 3
			|| row[0].GetUnit(&x, ScriptData::kXCoordinate, items[i].script, data->GetRequestContext()) != kSuccess
			|| row[1].GetUnit(&y, ScriptData::kYCoordinate, items[i].script, data->GetRequestContext()) != kSuccess
			|| row[2].GetPMReal(&angle) != kSuccess
			|| !std::isfinite(::ToDouble(x)) || !std::isfinite(::ToDouble(y)) || !std::isfinite(::ToDouble(angle)))
		{
			why = which + " is not [x, y, angle] - two lengths as the rulers give them and an angle in degrees";
			return kInvalidParameterError;
		}
		PMPoint zero;
		if (!KIDMCPItemSize::RulersZero(items[i].ref, zero, why))
			return kFailure;
		const PMMatrix now = items[i].innerToParent * items[i].parentToPasteboard;
		const double turn = ::ToDouble(angle) - KIDMCPPlace::TurnOf(Plain(now));
		matrices.push_back(Moved(items[i], now, PMPoint(x + zero.X(), y + zero.Y()), turn));
		if (!Finite(Plain(matrices.back())))
		{
			why = which + " puts its item nowhere a number can say";
			return kInvalidParameterError;
		}
	}
	return OneStep("Put Each", why, [&]() { return SetMatrices(items, matrices, why); });
}


ErrorCode KIDMCPPutItems::Fall(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	(void)methodID;
	(void)script;
	std::vector<Held> items;
	if (!ReadItems(data, items, why))
		return kInvalidParameterError;

	ScriptData given;
	PMString formula;
	if (data->ExtractRequestData(p_KIDMCPPlotFormula, given) == kSuccess && !given.IsEmpty() && given.GetPMString(formula) != kSuccess)
	{
		why = "give the rules as a string - lines of name = formula, \"\" for the defaults";
		return kInvalidParameterError;
	}
	PMReal seconds;
	if (data->ExtractRequestData(p_KIDMCPMarkSeconds, given) != kSuccess || given.IsEmpty() || given.GetPMReal(&seconds) != kSuccess
		|| !(::ToDouble(seconds) >= 0.0 && ::ToDouble(seconds) <= KIDMCPParticles::kLongest))
	{
		why = "give the time in seconds, 0 to " + std::to_string(static_cast<int>(KIDMCPParticles::kLongest)) + " - 0 puts every item home";
		return kInvalidParameterError;
	}

	// The room: the page the items stand on - its foot the floor, its sides the walls. All on one page.
	IDataBase* db = items.front().ref.GetDataBase();
	const UID page = KIDMCPTouchedPages::PageOfItem(db, items.front().ref.GetUID());
	for (size_t i = 0; i < items.size(); ++i)
		if (page == kInvalidUID || KIDMCPTouchedPages::PageOfItem(db, items[i].ref.GetUID()) != page)
		{
			why = (page == kInvalidUID) ? std::string("item 1 stands on no page - the page is the room the items fall in")
										: "item " + std::to_string(i + 1) + " stands on another page than item 1: the items fall in one page";
			return kInvalidParameterError;
		}
	InterfacePtr<IGeometry> pageShape(db, page, UseDefaultIID());
	if (pageShape == nil)
	{
		why = "the items' page has no shape";
		return kFailure;
	}
	const PMRect walls = pageShape->GetStrokeBoundingBox(::InnerToPasteboardMatrix(pageShape));
	// THE RULES SEE THE RULERS' PLACES: x, y, ground, left and right are in points from the rulers' zero, y up - as a script
	//  reads its items' places (kesPutEach's are the rulers' too), not the pasteboard's, which no script sees.
	PMPoint zero;
	if (!KIDMCPItemSize::RulersZero(items.front().ref, zero, why))
		return kFailure;
	const double zx = ::ToDouble(zero.X()), zy = ::ToDouble(zero.Y());

	// EACH ITEM FALLS WHOLE OR IN PIECES. An item of several pieces - paths apart from each other, an outlined line of text -
	//  falls apart into them: its paths move, its matrix stays (KIDMCPPlace::Pieces says what a piece is). Anything else falls
	//  whole: its matrix moves. Its home is its label when the label is its own (a copy carries its original's), else what it is now.
	std::vector<Faller> fallers;
	size_t pieces = 0;
	for (size_t i = 0; i < items.size(); ++i)
	{
		Faller f;
		const std::string label = items[i].script->GetTag(PMString(kHomeLabel)).GetUTF8String();
		const size_t bar = label.rfind(" / ");
		const bool own = bar != std::string::npos && label.substr(bar + 3) == std::to_string(items[i].ref.GetUID().Get());
		const std::string kept = own ? label.substr(0, bar) : std::string();
		KIDMCPPlace::Matrix home;
		if (own && kept.compare(0, 6, "paths ") == 0 && KIDMCPCurveMath::Unpack(kept.substr(6), f.homePaths))
			f.inPieces = f.labelled = true;
		else if (own && KIDMCPPlace::Unpack(kept, home))
		{
			f.home = Sdk(home);
			f.labelled = true;
		}
		else
		{
			InterfacePtr<IPathGeometry> path(items[i].ref, UseDefaultIID());
			if (path != nil)
				KIDMCPFormulaPath::ReadItemPaths(items[i].ref, f.homePaths);
			f.home = items[i].innerToParent;
		}
		if (!f.homePaths.empty())
		{
			f.pieceOf = KIDMCPPlace::Pieces(f.homePaths);
			for (size_t k = 0; k < f.pieceOf.size(); ++k)
				if (f.pieceOf[k] == k)
					f.roots.push_back(k);
			if (!f.labelled)
				f.inPieces = f.roots.size() >= 2;
		}
		if (!f.inPieces)
			f.homePaths.clear();
		pieces += f.inPieces ? f.roots.size() : 1;
		fallers.push_back(f);
	}
	if (pieces > KIDMCPParticles::kMostBodies)
	{
		why = "the items fall apart into more than " + std::to_string(KIDMCPParticles::kMostBodies) + " pieces - " + std::to_string(pieces);
		return kInvalidParameterError;
	}

	ScriptList all;
	for (size_t i = 0; i < items.size(); ++i)
		all.push_back(items[i].script);
	std::vector<Held> whole;
	std::vector<PMMatrix> wholeMatrices;
	if (::ToDouble(seconds) == 0.0)
	{
		// Home, and the labels taken away: the next fall starts where the items stand then.
		return OneStep("Fall", why, [&]() -> ErrorCode
		{
			for (size_t i = 0; i < fallers.size(); ++i)
				if (fallers[i].inPieces)
				{
					const ErrorCode written = KIDMCPFormulaPath::WriteItemPaths(items[i].ref, fallers[i].homePaths, why);
					if (written != kSuccess)
						return written;
				}
				else
				{
					whole.push_back(items[i]);
					wholeMatrices.push_back(fallers[i].home);
				}
			const ErrorCode result = whole.empty() ? kSuccess : SetMatrices(whole, wholeMatrices, why);
			return (result == kSuccess) ? WriteLabels(data, all, "") : result;
		});
	}

	// The bodies: an item falling whole is one, an item in pieces one a piece - each by its box, from the rulers' zero, y up.
	std::vector<KIDMCPParticles::Body> bodies;
	std::vector<std::pair<size_t, size_t> > whose;		// (which item, which piece - its naming path; any for one falling whole)
	for (size_t i = 0; i < fallers.size(); ++i)
	{
		const Faller& f = fallers[i];
		const PMMatrix toPasteboard = (f.inPieces ? items[i].innerToParent : f.home) * items[i].parentToPasteboard;
		const size_t count = f.inPieces ? f.roots.size() : 1;
		for (size_t p = 0; p < count; ++p)
		{
			double left = 1e300, right = -1e300, top = 1e300, bottom = -1e300;
			const auto take = [&](const PMPoint& inner)
			{
				PMPoint at = inner;
				toPasteboard.Transform(&at);
				left = std::min(left, ::ToDouble(at.X()));
				right = std::max(right, ::ToDouble(at.X()));
				top = std::min(top, ::ToDouble(at.Y()));
				bottom = std::max(bottom, ::ToDouble(at.Y()));
			};
			if (!f.inPieces)
			{
				const PMRect& box = items[i].innerBox;
				take(box.LeftTop());
				take(box.RightTop());
				take(box.RightBottom());
				take(box.LeftBottom());
			}
			else
				for (size_t k = 0; k < f.homePaths.size(); ++k)
					if (f.pieceOf[k] == f.roots[p])
						for (size_t n = 0; n < f.homePaths[k].knots.size(); ++n)
							take(PMPoint(f.homePaths[k].knots[n].at.x, f.homePaths[k].knots[n].at.y));
			KIDMCPParticles::Body body;
			body.x = (left + right) / 2 - zx;
			body.y = zy - (top + bottom) / 2;		// y up, as the physics counts it
			body.w = right - left;
			body.h = bottom - top;
			bodies.push_back(body);
			whose.push_back(std::make_pair(i, f.inPieces ? f.roots[p] : 0));
		}
	}
	KIDMCPParticles::Room room;
	room.floor = zy - ::ToDouble(walls.Bottom());
	room.left = ::ToDouble(walls.Left()) - zx;
	room.right = ::ToDouble(walls.Right()) - zx;
	std::vector<KIDMCPParticles::Pose> poses;
	if (!KIDMCPParticles::At(bodies, formula.GetUTF8String(), room, ::ToDouble(seconds), poses, why) || poses.size() != bodies.size())
		return kInvalidParameterError;

	// Where each one goes: an item falling whole by its matrix, the pieces of an item by its paths.
	std::vector<KIDMCPCurveMath::Paths> moved(fallers.size());
	for (size_t b = 0; b < bodies.size(); ++b)
	{
		const size_t i = whose[b].first;
		const Faller& f = fallers[i];
		if (!f.inPieces)
		{
			whole.push_back(items[i]);
			wholeMatrices.push_back(Moved(items[i], f.home * items[i].parentToPasteboard, PMPoint(poses[b].x + zx, zy - poses[b].y), poses[b].angle));
			continue;
		}
		if (moved[i].empty())
			moved[i] = f.homePaths;
		if (!KIDMCPPlace::MovePiece(moved[i], f.pieceOf, whose[b].second, Plain(items[i].innerToParent * items[i].parentToPasteboard),
									bodies[b].x + zx, zy - bodies[b].y, poses[b].x + zx, zy - poses[b].y, poses[b].angle))
		{
			why = "item " + std::to_string(i + 1) + " is squashed flat: its pieces cannot be turned";
			return kInvalidParameterError;
		}
	}

	return OneStep("Fall", why, [&]() -> ErrorCode
	{
		// The labels first, of the items that have none of their own yet - once: later calls find them.
		for (size_t i = 0; i < fallers.size(); ++i)
			if (!fallers[i].labelled)
			{
				ScriptList one;
				one.push_back(items[i].script);
				const std::string home = fallers[i].inPieces ? "paths " + KIDMCPCurveMath::Pack(fallers[i].homePaths) : KIDMCPPlace::Pack(Plain(fallers[i].home));
				const ErrorCode labelled = WriteLabels(data, one, home + " / " + std::to_string(items[i].ref.GetUID().Get()));
				if (labelled != kSuccess)
				{
					why = "item " + std::to_string(i + 1) + "'s home could not be written to its label";
					return labelled;
				}
			}
		for (size_t i = 0; i < fallers.size(); ++i)
			if (fallers[i].inPieces)
			{
				const ErrorCode written = KIDMCPFormulaPath::WriteItemPaths(items[i].ref, moved[i], why);
				if (written != kSuccess)
					return written;
			}
		return whole.empty() ? kSuccess : SetMatrices(whole, wholeMatrices, why);
	});
}
