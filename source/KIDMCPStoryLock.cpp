//========================================================================================
//
//  KIDMCPStoryLock.cpp - story.kesLocked: see KIDMCPStoryLock.h for why and what was measured.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "ICommandSequence.h"			// IAbortableCmdSeq - the facade's header asks for an abortable sequence
#include "IItemLockData.h"				// the story's insert lock - what InDesign's own refusals look at (not all of its commands)
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IWorkgroupStoryFacade.h"		// PreventUserEditing / AllowUserEditing / GetStoryLockState
#include "CmdUtils.h"
#include "PersistUtils.h"				// ::GetUIDRef
#include "ScriptData.h"
#include "Utils.h"

#include "KIDMCPStoryLock.h"
#include "KIDMCPScriptingDefs.h"

#include <set>
#include <utility>

namespace
{
/** The stories unlocked since the call began (KIDMCPStoryLock::Unlocked). */
std::set<std::pair<IDataBase*, uint32> > gUnlocked;
}


ErrorCode KIDMCPStoryLock::Access(IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef story = ::GetUIDRef(script);
	InterfacePtr<IItemLockData> lock(story, UseDefaultIID());
	if (lock == nil)
	{
		why = "kesLocked is a story's (textFrame.parentStory) - this object's text has no lock";
		return kInvalidParameterError;
	}
	if (!data->IsPropertyPut())
	{
		ScriptData out;
		out.SetBoolean(lock->GetInsertLock() ? kTrue : kFalse);
		data->AppendReturnData(script, ScriptID(p_KIDMCPLocked), out);
		return kSuccess;
	}

	ScriptData in;
	bool16 lockIt = kFalse;
	if (data->ExtractRequestData(ScriptID(p_KIDMCPLocked), in) != kSuccess || in.GetBoolean(&lockIt) != kSuccess)
	{
		why = "kesLocked takes true (lock the story's text) or false (unlock it)";
		return kInvalidParameterError;
	}
	Utils<Facade::IWorkgroupStoryFacade> workgroup;
	if (!workgroup)
	{
		why = "InDesign's workgroup story facade could not be had";
		return kFailure;
	}
	// A STORY INCOPY MANAGES IS LEFT TO INCOPY: its lock is the check-in / check-out workflow's, and taking it off here would
	//  let a story be edited that someone has checked out elsewhere. The facade says enUndefined for a story InCopy does not manage
	//  (measured 2026-11-07: before and after this plug-in's lock alike).
	if (workgroup->GetStoryLockState(story, kFalse, kSuppressUI) != IAMLockable::enUndefined)
	{
		why = "this story is managed by InCopy (story.lockState says how) - check it in or out instead; kesLocked would take InCopy's "
			  "lock from under its workflow";
		return kFailure;
	}
	if ((lock->GetInsertLock() ? true : false) == (lockIt ? true : false))
		return kSuccess;		// as asked already - no undo step for nothing

	IAbortableCmdSeq* sequence = CmdUtils::BeginAbortableCmdSeq("KIDMCPStoryLock");
	if (sequence == nil)
	{
		why = "InDesign could not begin the command sequence";
		return kFailure;
	}
	PMString name;
	name.SetUTF8String(lockIt ? "Lock Story" : "Unlock Story");
	name.SetTranslatable(kFalse);
	sequence->SetName(name);
	const ErrorCode done = lockIt ? workgroup->PreventUserEditing(story) : workgroup->AllowUserEditing(story);
	if (done != kSuccess)
	{
		CmdUtils::AbortCommandSequence(sequence);
		why = lockIt ? "InDesign's lock command failed" : "InDesign's unlock command failed";
		return done;
	}
	const ErrorCode ended = CmdUtils::EndCommandSequence(sequence);
	if (ended == kSuccess && !lockIt)
		gUnlocked.insert(std::make_pair(story.GetDataBase(), story.GetUID().Get()));
	return ended;
}


bool KIDMCPStoryLock::Held(const UIDRef& story)
{
	InterfacePtr<IItemLockData> lock(story, UseDefaultIID());
	return lock != nil && lock->GetInsertLock();
}


void KIDMCPStoryLock::ForgetUnlocked()
{
	gUnlocked.clear();
}


bool KIDMCPStoryLock::Unlocked(IDataBase* db, const UID& story)
{
	return gUnlocked.find(std::make_pair(db, story.Get())) != gUnlocked.end();
}


const char* KIDMCPStoryLock::HeldWords()
{
	return "the story is locked against editing - story.kesLocked = false unlocks it (a story InCopy manages: check it out)";
}

// End, KIDMCPStoryLock.cpp.
