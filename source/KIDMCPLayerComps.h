//========================================================================================
//
//  KIDMCPLayerComps.h - image.kesLayerComps and image.kesLayerComp (2026-11-08, UserVoice 31341538 "Make layercompositions
//  targetable with scripting"): a placed Photoshop file's layer comps, listed, and the one shown read - Object > Object Layer
//  Options' Layer Comp, which the DOM has not.
//
//  WHAT A SCRIPT HAS INSTEAD: one layer at a time - graphicLayerOptions.graphicLayers[i].currentVisibility (the type library
//   21.0: GraphicLayerOption is updateLinkOption and graphicLayers; GraphicLayer has no comp), and nothing names the comps the
//   file holds. The live DOM has no layer comp either (dom find=LayerComp: none, 2026-11-08), though InDesign has a script
//   provider of its own for them (kPSDLayerCompScriptProviderBoss, 'pplc' / 'cplc' / 'plca' in ScriptingDefs.h): its elements
//   are declared for kINXScriptManagerBoss alone ((Image Resources)\idrc_SCE2\5030.idrc) - IDML's, not a script's. An IDML
//   carries the applied comp as <LayerCompOption AppliedLayerComp="1"/> in its <Image> (measured).
//  WHAT C++ HAS (measured 2026-11-08, a probe on a sample PSD):
//   a placed image's IPSDLayerCompInfo - the comps in the order the file
//   holds them, each with its name, comment, id and a visibility for each layer by the layer's id (the ids of IGraphicLayerInfo),
//   and the comp applied: -1 Last Document State (as placed), -2 [Custom].
//  THE COMP APPLIED IS READ AS IT STANDS, NOT AS IT WAS RECORDED: the recorded comp is the one named only while the layers
//   still show as that comp says (as placed, as the file was saved); a layer turned since - a person's hand, a script's
//   graphicLayers - reads [Custom]. Object Layer Options shows the recorded one alone (measured: -1 with the layers as Circle
//   Only showed "Last Document State").
//  An image with no comps (a PNG, a PSD saved without them) has none to list, and reads Last Document State.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPLayerComps_h__
#define __KIDMCPLayerComps_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPLayerComps
{
	/** image.kesLayerComps, read-only: [[name, comment], ...] in the order the file holds them - [] for an image with none. */
	ErrorCode GetComps(IScriptRequestData* data, IScript* script, std::string& why);

	/** image.kesLayerComp, read: the applied comp's name while the layers show as it says; "Last Document State" while they
		show as the file was saved and no comp is recorded; "[Custom]" otherwise. */
	ErrorCode GetApplied(IScriptRequestData* data, IScript* script, std::string& why);

	/** image.kesLayerComp, written: a comp's name, or "Last Document State" - one undo step, "Apply Layer Comp": its layers
		shown through kChangeVisibleLayersCmdBoss (the command Object Layer Options' OK runs - its log of 2026-11-08), which places
		the file again - the image becomes another object (another id), its frame's child - and then the comp's id recorded on that
		new image (KIDMCPSetLayerCompCmd), so Object Layer Options names the comp. Nothing is done for a comp the image reads as
		already. kInvalidParameterError, and why naming the comps, for a name that is none of them, "[Custom]", or an image with no
		comps. */
	ErrorCode SetApplied(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPLayerComps_h__

// End, KIDMCPLayerComps.h.
