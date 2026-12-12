//========================================================================================
//
//  KIDMCPMoveInto.cpp - pageItem.kesMoveInto(into): see KIDMCPMoveInto.h for why and what was measured.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "CmdUtils.h"
#include "ErrorUtils.h"
#include "ICommand.h"
#include "ICommandSequence.h"			// IAbortableCmdSeq - the move and a group it left empty, one undo step
#include "IDocumentLayer.h"
#include "IFormFieldUtils.h"			// ChangeHierarchyPreservingTransform, CanPlaceInState
#include "IHierarchy.h"
#include "ILockPosition.h"
#include "IPageItemTypeUtils.h"
#include "IPathGeometry.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISpread.h"
#include "ISpreadLayer.h"
#include "ITransform.h"
#include "FormFieldID.h"				// IID_IAPPEARANCELIST
#include "PageItemScrapID.h"			// kDeleteCmdBoss
#include "PersistUtils.h"				// ::GetUIDRef
#include "PMMatrix.h"
#include "ScriptData.h"
#include "UIDList.h"
#include "Utils.h"

#include "KIDMCPMoveInto.h"
#include "KIDMCPScriptingDefs.h"

#include <cmath>

namespace
{
	/** The document layer a page item (or a spread layer) stands on; nil for none. */
	IDocumentLayer* QueryDocLayerOf(const IHierarchy* hier)
	{
		const UID spreadLayer = (hier != nil) ? hier->GetLayerUID() : kInvalidUID;
		if (spreadLayer == kInvalidUID)
			return nil;
		InterfacePtr<ISpreadLayer> layer(::GetDataBase(hier), spreadLayer, UseDefaultIID());
		return (layer != nil) ? layer->QueryDocLayer() : nil;
	}

	bool Near(const PMReal& a, const PMReal& b, double by = 0.001)
	{
		return std::abs(::ToDouble(a - b)) < by;
	}

	/** The Layers panel's own test (LayerTreeDragDropTarget::IsParentChangeAllowed): a Flex container turned, slanted or scaled
		unevenly, here or above - nothing moves into or out of one. */
	bool HasTurnedFlexAncestor(const IHierarchy* node)
	{
		Utils<IPageItemTypeUtils> types;
		for (InterfacePtr<IHierarchy> at(const_cast<IHierarchy*>(node), UseDefaultIID()); at != nil; at.reset(at->QueryParent()))
		{
			if (!types->IsFlexLayoutContainer(at))
				continue;
			InterfacePtr<ITransform> transform(at, UseDefaultIID());
			if (transform == nil)
				continue;
			const PMMatrix m = transform->GetInnerToParentMatrix();
			if (m.IsIdentity())
				continue;
			if (!Near(m.GetRotationAngle(kTrue), 0.0) || !Near(m.GetXSkewAngle(), 0.0) || !Near(m.GetXScale(), m.GetYScale(), 0.01))
				return true;
		}
		return false;
	}

	/** A page item anchored in text, or placed in a table's graphic cell (the item itself or what it is in). */
	bool InText(const IHierarchy* hier)
	{
		Utils<IPageItemTypeUtils> types;
		return types->IsInline(hier) || types->IsPlacedInsideText(hier);
	}

	/** Content only a frame holds: a placed image, PDF, EPS, InDesign page or media. */
	bool FrameContent(const IHierarchy* hier)
	{
		Utils<IPageItemTypeUtils> types;
		return types->IsGraphic(hier) || types->IsMedia(hier) || types->IsPlacedInDesignPage(hier);
	}

	/** Whether the page item, or its layer, is locked - said in why when so. */
	bool Locked(const IHierarchy* hier, const char* what, std::string& why)
	{
		InterfacePtr<const ILockPosition> lock(hier, UseDefaultIID());
		if (lock != nil && lock->IsLocked())
		{
			why = std::string(what) + " is locked - unlock it first (locked = false)";
			return true;
		}
		InterfacePtr<IDocumentLayer> layer(QueryDocLayerOf(hier));
		if (layer != nil && layer->IsLocked())
		{
			why = std::string(what) + " stands on a locked layer - unlock the layer first";
			return true;
		}
		return false;
	}

	const char* const kWhatTakes = "kesMoveInto takes a group, a layer, or an empty rectangle, oval or polygon";
}


ErrorCode KIDMCPMoveInto::MoveInto(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef item = ::GetUIDRef(script);
	IDataBase* const db = item.GetDataBase();
	InterfacePtr<IHierarchy> itemHier(item, UseDefaultIID());
	if (db == nil || itemHier == nil)
	{
		why = "this is not a page item";
		return kInvalidParameterError;
	}

	// Where to: a layer, or a page item (a group or an empty graphic frame) of this document.
	ScriptData intoData;
	InterfacePtr<IScript> intoScript((data->ExtractRequestData(p_KIDMCPMoveIntoTarget, intoData) == kSuccess && intoData.GetType() == ScriptData::s_object)
									 ? intoData.QueryObject() : nil);
	const UIDRef into = (intoScript != nil) ? ::GetUIDRef(intoScript) : UIDRef(nil, kInvalidUID);
	InterfacePtr<IDocumentLayer> intoLayer(into, UseDefaultIID());
	InterfacePtr<IHierarchy> intoHier(into, UseDefaultIID());
	if (into.GetDataBase() == nil || (intoLayer == nil && intoHier == nil))
	{
		why = std::string(kWhatTakes) + " to move this item into";
		return kInvalidParameterError;
	}
	if (into.GetDataBase() != db)
	{
		why = "that is in another document than this item";
		return kInvalidParameterError;
	}

	Utils<IPageItemTypeUtils> types;
	Utils<IFormFieldUtils> forms;
	if (!types.Exists() || !forms.Exists())
	{
		why = "InDesign's page item utilities could not be had";
		return kFailure;
	}
	if (InText(itemHier))
	{
		why = "this item is anchored in text (or placed in a table cell) - it moves with its text; release it first (anchoredObjectSettings.releaseAnchoredObject())";
		return kFailure;
	}
	if (types->IsMathObject(itemHier))
	{
		why = "this is a math object - InDesign moves it into nothing else";
		return kFailure;
	}
	const UID spread = itemHier->GetSpreadUID();
	if (spread == kInvalidUID)
	{
		why = "this item stands on no spread";
		return kFailure;
	}

	// The new parent: the layer's spread layer on this item's spread, or the page item itself.
	UID parent = kInvalidUID;
	bool intoFrame = false;
	if (intoLayer != nil)
	{
		InterfacePtr<ISpread> spreadOf(db, spread, UseDefaultIID());
		InterfacePtr<ISpreadLayer> spreadLayer((spreadOf != nil) ? spreadOf->QueryLayer(intoLayer) : nil);
		if (spreadLayer == nil)
		{
			why = "that layer has no place on this item's spread";
			return kFailure;
		}
		parent = ::GetUID(spreadLayer);
	}
	else
	{
		if (into.GetUID() == item.GetUID())
		{
			why = "an item cannot go into itself";
			return kInvalidParameterError;
		}
		for (InterfacePtr<IHierarchy> up(intoHier->QueryParent()); up != nil; up.reset(up->QueryParent()))
			if (::GetUID(up) == item.GetUID())
			{
				why = "that is inside this item - an item cannot go into something inside itself";
				return kInvalidParameterError;
			}
		if (InText(intoHier))
		{
			why = "that is anchored in text (or placed in a table cell) - nothing is moved into it this way";
			return kFailure;
		}
		if (intoHier->GetSpreadUID() != spread)
		{
			why = "that stands on another spread - move this item to that spread first (item.move(spread)), then into it";
			return kFailure;
		}
		if (types->IsGroup(intoHier) || types->IsFlexLayoutContainer(intoHier))
			;	// a group (or a Flex container): in front of its items
		else if (types->IsTextFrame(intoHier))
		{
			why = "that is a text frame - an item goes into text anchored at an insertion point, not this way";
			return kFailure;
		}
		else if (types->IsButton(intoHier) || types->IsMultiStateObject(intoHier) || types->IsFormItem(intoHier))
		{
			why = "that is a button, form field or multi-state object - its states take items, not it";
			return kFailure;
		}
		else if (FrameContent(intoHier))
		{
			why = "that is a placed graphic - it holds nothing; give the frame it is in, or a group";
			return kFailure;
		}
		else
		{
			// A frame: a path of its own, closed (a graphic line holds nothing - place() into one is refused, 29442), empty.
			InterfacePtr<IPathGeometry> path(intoHier, UseDefaultIID());
			if (path == nil)
			{
				why = std::string(kWhatTakes) + " - not that";
				return kInvalidParameterError;
			}
			bool closed = false;
			for (int32 i = 0; i < path->GetNumPaths() && !closed; ++i)
				closed = path->IsPathClosed(i) != kFalse;
			if (!closed)
			{
				why = "that is a line (an open path) - it holds nothing";
				return kFailure;
			}
			if (intoHier->GetChildCount() > 0)
			{
				why = "that frame holds something already (a frame holds one item) - move what it holds out first, or put this into a group";
				return kFailure;
			}
			intoFrame = true;
		}
		parent = into.GetUID();
	}
	if (FrameContent(itemHier) && !intoFrame)
	{
		why = "this is a placed graphic (or media) - it goes only into an empty graphic frame, not into a group or onto a layer";
		return kFailure;
	}

	// Already there: nothing to do.
	if (itemHier->GetParentUID() == parent)
	{
		InterfacePtr<IScript> same(item, UseDefaultIID());
		data->AppendReturnData(script, ScriptID(e_KIDMCPMoveInto), ScriptData(same));
		return kSuccess;
	}

	// Locks: the item, where it goes and their layers.
	if (Locked(itemHier, "this item", why))
		return kFailure;
	if (intoLayer != nil ? intoLayer->IsLocked() != kFalse : Locked(intoHier, "that", why))
	{
		if (why.empty())
			why = "that layer is locked - unlock it first";
		return kFailure;
	}

	// What the Layers panel refuses (LayerTreeDragDropTarget::IsParentChangeAllowed): a button's or a multi-state object's
	// state is moved with it; what a state of a button or multi-state object above the new place cannot hold; a turned Flex.
	InterfacePtr<IHierarchy> parentHier(db, parent, UseDefaultIID());
	InterfacePtr<IHierarchy> oldParentHier(itemHier->QueryParent());
	if (oldParentHier != nil && types->PageItemHasAppearanceList(oldParentHier))
	{
		why = "this item is a state of a button or a multi-state object - it moves with it";
		return kFailure;
	}
	if (parentHier != nil)
	{
		UIDList states(db);
		parentHier->GetAncestors(&states, IID_IAPPEARANCELIST);
		for (int32 i = 0; i < states.Length(); ++i)
			if (!forms->CanPlaceInState(UIDList(item), db->GetClass(states[i])))
			{
				why = "that is in a button or a multi-state object whose states cannot hold this item";
				return kFailure;
			}
	}
	if (HasTurnedFlexAncestor(itemHier) || (parentHier != nil && HasTurnedFlexAncestor(parentHier)))
	{
		why = "a Flex container that is rotated, slanted or unevenly scaled is in the way - InDesign moves nothing into or out of one";
		return kFailure;
	}

	// NOTHING IS BEGUN UNDER A SET GLOBAL ERROR - a command processed under one ends in a protective shutdown (CmdUtils.h).
	if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
	{
		why = "InDesign has an error pending from something before this, so no command is run";
		return kFailure;
	}
	IAbortableCmdSeq* const sequence = CmdUtils::BeginAbortableCmdSeq("KIDMCPMoveInto");
	if (sequence == nil)
	{
		why = "InDesign's command sequence could not be begun";
		return kFailure;
	}
	PMString name("Move Into");
	name.SetTranslatable(kFalse);
	sequence->SetName(name);
	const UID oldParent = itemHier->GetParentUID();
	// THE LAYERS PANEL'S OWN MOVE: the matrix on the spread kept, the item out of the hierarchy and into the new parent,
	//  the matrix put back with kTransformPageItemsCmdBoss. Its layer follows the new parent's (the panel moves a top-level
	//  item's layer first with ILayerFacade::MoveToLayer, which refuses a group's member - the hierarchy alone is the layer).
	ErrorCode moved = forms->ChangeHierarchyPreservingTransform(item, parent);
	if (moved == kSuccess)
	{
		// The group it left, if nothing is left in it - and a group around that holding only it: deleted, as InDesign leaves no
		// empty group. One left with one item stays, as the DOM's remove() leaves it.
		UID gone = kInvalidUID;
		for (InterfacePtr<IHierarchy> up(db, oldParent, UseDefaultIID()); up != nil && types->IsGroup(up); up.reset(up->QueryParent()))
		{
			if (up->GetChildCount() > ((gone == kInvalidUID) ? 0 : 1))
				break;
			gone = ::GetUID(up);
		}
		if (gone != kInvalidUID)
		{
			InterfacePtr<ICommand> remove(CmdUtils::CreateCommand(kDeleteCmdBoss));
			if (remove == nil)
				moved = kFailure;
			else
			{
				remove->SetItemList(UIDList(db, gone));
				moved = CmdUtils::ProcessCommand(remove);
			}
		}
	}
	if (moved != kSuccess)
	{
		why = "InDesign did not move it (error " + std::to_string(static_cast<long long>(moved)) + ": " +
			  ErrorUtils::PMGetErrorString(moved).GetUTF8String() + ")";
		CmdUtils::AbortCommandSequence(sequence);
		return kFailure;
	}
	CmdUtils::EndCommandSequence(sequence);
	InterfacePtr<IScript> out(item, UseDefaultIID());
	data->AppendReturnData(script, ScriptID(e_KIDMCPMoveInto), ScriptData(out));
	return kSuccess;
}

// End, KIDMCPMoveInto.cpp.
