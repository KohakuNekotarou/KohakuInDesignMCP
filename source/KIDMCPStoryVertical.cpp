//========================================================================================
//
//  KIDMCPStoryVertical.cpp - story.kesVertical: see KIDMCPStoryVertical.h for why.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IScript.h"
#include "IScriptRequestData.h"
#include "IStoryOptions.h"				// IsVertical - the story's own orientation
#include "PersistUtils.h"				// ::GetUIDRef
#include "ScriptData.h"

#include "KIDMCPIdmlValue.h"			// Write - InDesign's IDML import DOM
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPStoryVertical.h"


ErrorCode KIDMCPStoryVertical::Access(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef story = ::GetUIDRef(script);
	InterfacePtr<IStoryOptions> options(story, UseDefaultIID());
	if (options == nil)
	{
		why = "kesVertical is a story's (textFrame.parentStory)";
		return kInvalidParameterError;
	}
	if (!data->IsPropertyPut())
	{
		ScriptData out;
		out.SetBoolean(options->IsVertical() ? kTrue : kFalse);
		data->AppendReturnData(script, ScriptID(p_KIDMCPVertical), out);
		return kSuccess;
	}

	ScriptData in;
	bool16 vertical = kFalse;
	if (data->ExtractRequestData(ScriptID(p_KIDMCPVertical), in) != kSuccess || in.GetBoolean(&vertical) != kSuccess)
	{
		why = "kesVertical takes true (the story set vertically) or false (horizontally)";
		return kInvalidParameterError;
	}
	if ((options->IsVertical() != kFalse) == (vertical != kFalse))
		return kSuccess;		// as it is: nothing to do, and no undo step

	// As an IDML spells it: <Story><StoryPreference StoryOrientation="Vertical"/>.
	PMString word(vertical ? "Vertical" : "Horizontal");
	word.SetTranslatable(kFalse);
	ScriptData value;
	value.SetPMString(word);
	return KIDMCPIdmlValue::Write(data, script, "StoryPreference/StoryOrientation", value, why);
}

// End, KIDMCPStoryVertical.cpp.
