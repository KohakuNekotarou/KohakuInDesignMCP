//========================================================================================
//
//  KIDMCPMoveInto.h - pageItem.kesMoveInto(into) (2026-12-11): an existing page item moved, where it stands on the spread,
//  into a group, onto a layer (out of the group or the frame it is in) or into an empty graphic frame - what the Layers
//  panel's drag does, and Paste Into without the selection and the clipboard.
//
//  THE DOM CANNOT (measured 2026-12-11, InDesign 21.0.2): item.move(group) wants "Array of 2 Units, Spread, Page or Layer"
//   (30477); a group member's itemLayer = layer and move(layer) are refused (769, "ungroup the selection..."); into a frame
//   is pasteInto() alone - the selection and the clipboard.
//  MEASURED FIRST (a probe): IFormFieldUtils::ChangeHierarchyPreservingTransform - the Layers panel's
//   own three steps (LayerTreeDragDropTarget.cpp: the matrix on the spread kept, out of the hierarchy, into it, the matrix
//   put back) - moved an oval into a group, a group's member onto its spread layer and a rectangle into an empty rectangle,
//   each where it stood. Into a frame, InDesign set the frame's fitting crop itself, and the item's animation settings went
//   (a frame's content holds none). A graphic line takes no content: place() into one is refused (29442).
//  The DOM's remove() leaves a group with one member as a group; so does this. The Layers panel ungroups one left with one.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPMoveInto_h__
#define __KIDMCPMoveInto_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPMoveInto
{
	/** pageItem.kesMoveInto(into): this item under a new parent - a group, a layer (that layer's spread layer on this item's
		spread) or an empty graphic frame - where it stands; this item returned. Main thread; one undo step, Move Into.
		@return kInvalidParameterError / kFailure with why when it is refused - nothing changed then. */
	ErrorCode MoveInto(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPMoveInto_h__
