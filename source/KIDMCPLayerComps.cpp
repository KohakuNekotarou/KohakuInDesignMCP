//========================================================================================
//
//  KIDMCPLayerComps.cpp - see KIDMCPLayerComps.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "CmdUtils.h"
#include "Command.h"				// KIDMCPSetLayerCompCmd
#include "ErrorUtils.h"
#include "ICommand.h"
#include "ICommandSequence.h"		// IAbortableCmdSeq - the two commands one undo step, rolled back together
#include "IGraphicLayerInfo.h"
#include "IHierarchy.h"				// the frame, whose child the image placed again is
#include "IIntData.h"				// the comp's id the command carries
#include "IPSDLayerCompInfo.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ImageID.h"				// kChangeVisibleLayersCmdBoss, kInitializeGraphicLayersCmdBoss
#include "PersistUtils.h"			// ::PreDirty
#include "ScriptData.h"
#include "UIDList.h"
#include "Utils.h"

#include "KIDMCPID.h"
#include "KIDMCPLayerComps.h"
#include "KIDMCPScriptingDefs.h"

namespace
{

/** The words a comp is read as when none applies (IPSDLayerCompInfo.h's kLastDocStateCompID / kCustomLayerCompID). ASCII,
	the same in every language InDesign speaks - a script compares them. */
const char* const kLastDocumentState = "Last Document State";
const char* const kCustom = "[Custom]";

PMString Untranslatable(const PMString& in)
{
	PMString out(in);
	out.SetTranslatable(kFalse);
	return out;
}

PMString Words(const char* utf8)
{
	PMString out;
	out.SetUTF8String(utf8);
	out.SetTranslatable(kFalse);
	return out;
}

bool Shown(IGraphicLayerInfo::GraphicVisibilityState s)
{
	return s == IGraphicLayerInfo::kVisibilityShowing;
}

/** Do the layers show as the comp at `index` says - every layer its list names, as it names it? */
bool LayersShowAsComp(const IPSDLayerCompInfo* comps, int32 index, const IGraphicLayerInfo* layers)
{
	const LayerVisibilityList list = comps->GetNthLayerCompVisibilityList(index);
	for (size_t k = 0; k < list.size(); ++k)
	{
		const int32 layerID = static_cast<int32>(list[k].Key());
		if (layers->GetLayerIndex(layerID) < 0)
			continue;			// a layer the comp names that the image no longer has
		if (Shown(layers->GetLayerCurrentVisibility(layerID)) != (list[k].Value() != kFalse))
			return false;
	}
	return true;
}

/** A PLACED IMAGE'S LAYERS ARE READ ONLY WHEN SOMETHING ASKS (measured 2026-11-08): just placed, its IGraphicLayerInfo is not
	initialized - no layer, no comp - and InDesign's own DOM runs kInitializeGraphicLayersCmdBoss (no data, the image its item)
	when graphicLayers is first read; Object Layer Options and IImageObjectSuite::InitGraphicLayerInfo the same. So is it here,
	before anything is read or shown. kSuccess when there was nothing to do. */
ErrorCode EnsureInitialized(IScript* script)
{
	InterfacePtr<IGraphicLayerInfo> layers(script, UseDefaultIID());
	if (layers == nil || layers->GetIsInitialized())
		return kSuccess;
	InterfacePtr<ICommand> init(CmdUtils::CreateCommand(kInitializeGraphicLayersCmdBoss));
	if (init == nil)
		return kFailure;
	init->SetItemList(UIDList(::GetUIDRef(script)));
	return CmdUtils::ProcessCommand(init);
}

/** Do the layers show as the file was saved? */
bool LayersShowAsSaved(const IGraphicLayerInfo* layers)
{
	for (int32 i = 0; i < layers->GetNumberLayers(); ++i)
		if (Shown(layers->GetNthLayerCurrentVisibility(i)) != Shown(layers->GetNthLayerOriginalVisibility(i)))
			return false;
	return true;
}

/** The comp an image shows, as image.kesLayerComp reads it (UTF-8): the applied comp's name while the layers show as it says;
	"Last Document State" while they show as the file was saved and no comp is applied; "[Custom]" otherwise - and for an image
	with no comps, "Last Document State". */
std::string AppliedName(const IPSDLayerCompInfo* comps, const IGraphicLayerInfo* layers)
{
	if (comps == nil || layers == nil || comps->GetNumberLayerComps() == 0)
		return kLastDocumentState;
	const int32 id = comps->GetCurrentLastAppliedCompID();
	if (id == IPSDLayerCompInfo::kCustomLayerCompID)
		return kCustom;
	const int32 index = (id >= 0) ? comps->GetLayerCompIndex(id) : -1;
	if (index >= 0 && index < comps->GetNumberLayerComps())
		return LayersShowAsComp(comps, index, layers) ? std::string(comps->GetNthLayerCompName(index).GetUTF8String().c_str()) : kCustom;
	return LayersShowAsSaved(layers) ? kLastDocumentState : kCustom;
}

}	// anonymous namespace


/* KIDMCPSetLayerCompCmd - the applied layer comp's id of the image in the item list set to IIntData's (2026-11-08,
   image.kesLayerComp). WHY A COMMAND OF ITS OWN (measured that day with a probe):
   kChangeVisibleLayersCmdBoss - Object Layer Options' OK - shows a comp's layers
   and places the file again (kReimportCmdBoss inside it), and the new image gets the applied comp's id the OLD image had as the
   database holds it: the id in the command's own data is not used, current or original, and one set on the old image in the
   same script request is not seen either (this file's first build, 13:43) - only one set in an earlier request was carried
   over. So the id goes on the NEW image, after the command, dirtied first, inside a command - undone with it: read in the next
   request, and named by Object Layer Options (measured, 13:50). */
class KIDMCPSetLayerCompCmd : public Command
{
public:
	KIDMCPSetLayerCompCmd(IPMUnknown* boss) : Command(boss) {}
	virtual ~KIDMCPSetLayerCompCmd() {}
	bool16 LowMemIsOK() const { return kFalse; }

protected:
	void Do()
	{
		InterfacePtr<const IIntData> id(this, UseDefaultIID());
		InterfacePtr<IPSDLayerCompInfo> comps((fItemList.Length() > 0) ? fItemList.GetRef(0) : UIDRef(nil, kInvalidUID), UseDefaultIID());
		if (id == nil || comps == nil)
		{
			ErrorUtils::PMSetGlobalErrorCode(kFailure);
			return;
		}
		::PreDirty(comps);
		comps->SetCurrentLastAppliedCompID(id->Get());
	}

	PMString* CreateName()
	{
		PMString* const name = new PMString("Set Applied Layer Comp");
		name->SetTranslatable(kFalse);
		return name;
	}
};

CREATE_PMINTERFACE(KIDMCPSetLayerCompCmd, kKIDMCPSetLayerCompCmdImpl)


ErrorCode KIDMCPLayerComps::GetComps(IScriptRequestData* data, IScript* script, std::string& why)
{
	if (EnsureInitialized(script) != kSuccess)
	{
		why = "InDesign could not read this image's layers (its link missing?)";
		return kFailure;
	}
	ScriptListData list;
	InterfacePtr<IPSDLayerCompInfo> comps(script, UseDefaultIID());
	for (int32 n = 0; comps != nil && n < comps->GetNumberLayerComps(); ++n)
	{
		ScriptListData pair;
		pair.push_back(ScriptData(Untranslatable(comps->GetNthLayerCompName(n))));
		pair.push_back(ScriptData(Untranslatable(comps->GetNthLayerCompComment(n))));
		list.push_back(ScriptData(pair));
	}
	data->AppendReturnData(script, ScriptID(p_KIDMCPLayerComps), ScriptData(list));
	(void)why;
	return kSuccess;
}


ErrorCode KIDMCPLayerComps::GetApplied(IScriptRequestData* data, IScript* script, std::string& why)
{
	if (EnsureInitialized(script) != kSuccess)
	{
		why = "InDesign could not read this image's layers (its link missing?)";
		return kFailure;
	}
	InterfacePtr<IPSDLayerCompInfo> comps(script, UseDefaultIID());
	InterfacePtr<IGraphicLayerInfo> layers(script, UseDefaultIID());
	data->AppendReturnData(script, ScriptID(p_KIDMCPLayerComp), ScriptData(Words(AppliedName(comps, layers).c_str())));
	(void)why;
	return kSuccess;
}


ErrorCode KIDMCPLayerComps::SetApplied(IScriptRequestData* data, IScript* script, std::string& why)
{
	ScriptData value;
	PMString wanted;
	if (data->ExtractRequestData(p_KIDMCPLayerComp, value) != kSuccess || value.GetPMString(wanted) != kSuccess)
	{
		why = "kesLayerComp is set to a comp's name, or \"Last Document State\"";
		return kInvalidParameterError;
	}
	wanted.SetTranslatable(kFalse);
	const std::string want = wanted.GetUTF8String();

	if (EnsureInitialized(script) != kSuccess)
	{
		why = "InDesign could not read this image's layers (its link missing?)";
		return kFailure;
	}
	InterfacePtr<IPSDLayerCompInfo> comps(script, UseDefaultIID());
	InterfacePtr<IGraphicLayerInfo> layers(script, UseDefaultIID());
	if (comps == nil || layers == nil || comps->GetNumberLayerComps() == 0)
	{
		why = "this image has no layer comps - only a Photoshop file saved with some has them";
		return kInvalidParameterError;
	}
	std::string names;
	for (int32 n = 0; n < comps->GetNumberLayerComps(); ++n)
		names += std::string(n ? ", " : "") + "\"" + comps->GetNthLayerCompName(n).GetUTF8String().c_str() + "\"";
	if (want == kCustom)
	{
		why = std::string("\"[Custom]\" is what a comp reads as once a layer is turned - it is not set; a layer is turned with "
						  "graphicLayers[i].currentVisibility. The comps: ") + names + ", or \"" + kLastDocumentState + "\"";
		return kInvalidParameterError;
	}
	int32 compID = IPSDLayerCompInfo::kLastDocStateCompID;
	int32 index = -1;
	if (want != kLastDocumentState)
	{
		for (int32 n = 0; n < comps->GetNumberLayerComps() && index < 0; ++n)
			if (std::string(comps->GetNthLayerCompName(n).GetUTF8String().c_str()) == want)
				index = n;
		if (index < 0)
		{
			why = "no layer comp of this image is named \"" + want + "\" - its comps: " + names + ", or \"" + kLastDocumentState + "\"";
			return kInvalidParameterError;
		}
		compID = comps->GetNthLayerCompID(index);
	}

	if (AppliedName(comps, layers) == want)
		return kSuccess;		// as asked already - no undo step, and no placing the file again, for nothing

	// The two commands, one undo step named for what it does, rolled back together if either fails: the comp's layers shown
	// (the file placed again), then the id recorded on the image that replaced this one (see KIDMCPSetLayerCompCmd) - found as
	// its frame's child, as Object Layer Options leaves it.
	const UIDRef image = ::GetUIDRef(script);
	UID frame = kInvalidUID;
	{
		InterfacePtr<IHierarchy> h(image, UseDefaultIID());
		if (h != nil)
			frame = h->GetParentUID();
	}
	if (frame == kInvalidUID)
	{
		why = "this image is in no frame";
		return kFailure;
	}
	InterfacePtr<ICommand> record(CmdUtils::CreateCommand(kKIDMCPSetLayerCompCmdBoss));
	InterfacePtr<IIntData> recordID(record, UseDefaultIID());
	// THE COMMAND OBJECT LAYER OPTIONS' OK RUNS (its log, 2026-11-08): kChangeVisibleLayersCmdBoss on the IMAGE (on its frame it does
	//  nothing, measured), the layers to show in its IGraphicLayerInfo and the comps in its IPSDLayerCompInfo. It places the file
	//  again, so the image is replaced - the script's Image object is the old one after this.
	InterfacePtr<ICommand> show(CmdUtils::CreateCommand(kChangeVisibleLayersCmdBoss));
	InterfacePtr<IPSDLayerCompInfo> showComps(show, UseDefaultIID());
	InterfacePtr<IGraphicLayerInfo> showLayers(show, UseDefaultIID());
	if (record == nil || recordID == nil || show == nil || showComps == nil || showLayers == nil)
	{
		why = "InDesign's command that shows a layer comp could not be made";
		return kFailure;
	}
	recordID->Set(compID);
	showComps->Copy(comps);
	showComps->SetCurrentLastAppliedCompID(compID);		// (not what records it - see above - but the same as the image will say)
	showLayers->Copy(layers);
	if (index < 0)
	{
		for (int32 i = 0; i < showLayers->GetNumberLayers(); ++i)
			showLayers->SetNthLayerCurrentVisibility(i, showLayers->GetNthLayerOriginalVisibility(i));
	}
	else
	{
		const LayerVisibilityList list = comps->GetNthLayerCompVisibilityList(index);
		for (size_t k = 0; k < list.size(); ++k)
			if (showLayers->GetLayerIndex(static_cast<int32>(list[k].Key())) >= 0)
				showLayers->SetLayerCurrentVisibility(static_cast<int32>(list[k].Key()),
					list[k].Value() ? IGraphicLayerInfo::kVisibilityShowing : IGraphicLayerInfo::kVisibilityHidden);
	}
	show->SetItemList(UIDList(image));
	// The old image is deleted by the command (the file placed again): its interfaces are let go of first, not held across that.
	comps.reset();
	layers.reset();

	IAbortableCmdSeq* const sequence = CmdUtils::BeginAbortableCmdSeq("KIDMCPLayerComp");
	if (sequence == nil)
	{
		why = "InDesign could not begin the command sequence";
		return kFailure;
	}
	PMString name;
	name.SetUTF8String("Apply Layer Comp");
	name.SetTranslatable(kFalse);
	sequence->SetName(name);
	ErrorCode result = CmdUtils::ProcessCommand(show);
	if (result != kSuccess)
	{
		CmdUtils::AbortCommandSequence(sequence);
		why = "InDesign did not show the comp \"" + want + "\": it places the file again to do so, and that failed - is its link "
			  "missing, out of date, or embedded? (Object Layer Options cannot either)";
		return result;
	}
	IDataBase* const db = image.GetDataBase();
	UIDRef placed(db, kInvalidUID);
	{
		InterfacePtr<IHierarchy> h(db, frame, UseDefaultIID());
		if (h != nil && h->GetChildCount() > 0)
			placed = UIDRef(db, h->GetChildUID(0));
	}
	InterfacePtr<IPSDLayerCompInfo> placedComps(placed.GetUID() != kInvalidUID ? placed : UIDRef(nil, kInvalidUID), UseDefaultIID());
	if (placedComps == nil)
	{
		CmdUtils::AbortCommandSequence(sequence);
		why = "the comp \"" + want + "\" was shown, but the image placed again was not found in its frame to record it - nothing was changed";
		return kFailure;
	}
	record->SetItemList(UIDList(placed));
	result = CmdUtils::ProcessCommand(record);
	if (result != kSuccess)
	{
		CmdUtils::AbortCommandSequence(sequence);
		why = "InDesign did not record the comp \"" + want + "\" on the image - nothing was changed";
		return result;
	}
	return CmdUtils::EndCommandSequence(sequence);
}

// End, KIDMCPLayerComps.cpp.
