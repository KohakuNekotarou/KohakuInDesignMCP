//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  KIDMCPMiniSave.cpp - document / app.kesMiniSaveInterval: see KIDMCPMiniSave.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "ICommand.h"
#include "IDataBase.h"
#include "IDocMiniSavePrefs.h"
#include "IDocMiniSavePrefsCmdData.h"
#include "IDocument.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISession.h"
#include "IWorkspace.h"

// General includes:
#include "CmdUtils.h"
#include "DocumentID.h"			// kSetDocMiniSavePrefsCmdBoss, IID_IDOCMINISAVEPREFS, IID_IDOCMINISAVEPREFSCMDDATA
#include "ErrorUtils.h"
#include "ScriptData.h"

// Project includes:
#include "KIDMCPMiniSave.h"
#include "KIDMCPScriptingDefs.h"	// p_KIDMCPMiniSaveInterval

ErrorCode KIDMCPMiniSave::Access(IScriptRequestData* data, IScript* script, std::string& why)
{
	// The document's, or (no IDocument on the object) the application's.
	InterfacePtr<IDocument> doc(script, UseDefaultIID());
	if (!data->IsPropertyPut())
	{
		uint32 ms = 0;
		if (doc != nil)
		{
			// What the database works by now - the command keeps it and the document's preference the same (measured).
			IDataBase* const db = ::GetDataBase(doc);
			if (db == nil)
			{
				why = "the document's database could not be had";
				return kFailure;
			}
			ms = db->GetMiniSaveInterval();
		}
		else
		{
			// No kDefaultIID on IDocMiniSavePrefs (nor on its command data): the IIDs are named.
			InterfacePtr<IWorkspace> workspace(GetExecutionContextSession()->QueryWorkspace());
			InterfacePtr<IDocMiniSavePrefs> prefs(workspace, IID_IDOCMINISAVEPREFS);
			if (prefs == nil)
			{
				why = "the application's mini-save preference could not be had";
				return kFailure;
			}
			ms = prefs->GetInterval();
		}
		ScriptData out;
		out.SetInt32(static_cast<int32>(ms));
		data->AppendReturnData(script, ScriptID(p_KIDMCPMiniSaveInterval), out);
		return kSuccess;
	}

	ScriptData given;
	int32 ms = -1;
	if (data->ExtractRequestData(p_KIDMCPMiniSaveInterval, given) != kSuccess || given.GetInt32(&ms) != kSuccess)
	{
		why = "kesMiniSaveInterval is whole milliseconds - 60000 is one minute";
		return kInvalidParameterError;
	}
	InterfacePtr<ICommand> cmd(CmdUtils::CreateCommand(kSetDocMiniSavePrefsCmdBoss));
	InterfacePtr<IDocMiniSavePrefsCmdData> cmdData(cmd, IID_IDOCMINISAVEPREFSCMDDATA);
	if (cmd == nil || cmdData == nil)
	{
		why = "InDesign's command that sets the mini-save interval could not be made";
		return kFailure;
	}
	// THE RANGE IS THE COMMAND'S OWN (its data says it: 0 to 300000 measured) - asked of it rather than written here, so a
	//  version of InDesign that allows another range answers with it. A negative number is no interval at all.
	cmdData->SetDocument(doc);		// nil: the application's default
	cmdData->SetInterval(ms < 0 ? 0 : static_cast<uint32>(ms));
	if (ms < 0 || !cmdData->IsValid())
	{
		why = "kesMiniSaveInterval takes " + std::to_string(cmdData->GetMinInterval()) + " to " + std::to_string(cmdData->GetMaxInterval())
			+ " milliseconds (" + std::to_string(ms) + " was given)";
		return kInvalidParameterError;
	}
	if (CmdUtils::ProcessCommand(cmd) != kSuccess)
	{
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		why = "InDesign did not set the mini-save interval";
		return kFailure;
	}
	return kSuccess;
}

// End, KIDMCPMiniSave.cpp.
