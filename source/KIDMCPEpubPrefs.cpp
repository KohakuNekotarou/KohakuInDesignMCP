//========================================================================================
//
//  KIDMCPEpubPrefs.cpp - see KIDMCPEpubPrefs.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "ICommand.h"
#include "IDocument.h"
#include "IEPubExportPrefs.h"
#include "IScript.h"
#include "IScriptRequestData.h"
#include "CmdUtils.h"
#include "EBookExportID.h"
#include "ErrorUtils.h"
#include "HTMLEPubExportTypes.h"
#include "ScriptData.h"
#include "ScriptingDefs.h"			// en_Nothing - the source while it is not set
#include "UIDList.h"

#include "KIDMCPEnumWords.h"		// EnumOf / AsWord - the source as KesEpubPageBreakSource's member
#include "KIDMCPEpubPrefs.h"
#include "KIDMCPScriptingDefs.h"

#include <algorithm>
#include <cctype>
#include <string>

namespace
{

/** The source as a script names it; "" while it is not set. */
const char* SourceWord(HTMLExport::EPageBreakSourceType type)
{
	switch (type)
	{
		case HTMLExport::kPageBreakSourceNone:	return "none";
		case HTMLExport::kPageBreakSourceISBN:	return "isbn";
		case HTMLExport::kPageBreakSourceOther:	return "other";
		default:								return "";
	}
}

/** The word as the type; false when it is none of the four. */
bool SourceType(const std::string& given, HTMLExport::EPageBreakSourceType& type)
{
	std::string word = given;
	std::transform(word.begin(), word.end(), word.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	if (word == "none")
		type = HTMLExport::kPageBreakSourceNone;
	else if (word == "isbn")
		type = HTMLExport::kPageBreakSourceISBN;
	else if (word == "other")
		type = HTMLExport::kPageBreakSourceOther;
	else if (word.empty())
		type = HTMLExport::kPageBreakSourceInvalid;
	else
		return false;
	return true;
}

ScriptData Words(const PMString& given)
{
	PMString text(given);
	text.SetTranslatable(kFalse);
	ScriptData value;
	value.SetPMString(text);
	return value;
}

}	// namespace


/* Access
*/
ErrorCode KIDMCPEpubPrefs::Access(const ScriptID& propID, IScriptRequestData* data, IScript* document, std::string& why)
{
	InterfacePtr<IDocument> doc(document, UseDefaultIID());
	const UIDRef workspace = (doc != nil) ? doc->GetDocWorkSpace() : UIDRef(nil, kInvalidUID);
	InterfacePtr<IEPubExportPrefs> prefs(workspace, UseDefaultIID());
	if (prefs == nil)
	{
		why = "this document's EPUB export settings could not be reached";
		return kFailure;
	}

	if (!data->IsPropertyPut())
	{
		ScriptData out;
		if (propID.Get() == p_KIDMCPEpubCoverAltText)
			out = Words(prefs->GetCoverAltText());
		else if (propID.Get() == p_KIDMCPEpubPageBreakSourceText)
			out = Words(prefs->GetPageBreakSourceText());
		else
		{
			// KesEpubPageBreakSource's member, NothingEnum.NOTHING while it is not set (2026-11-16 - words until then, "" not set).
			const std::string word = SourceWord(prefs->GetPageBreakSourceType());
			if (word.empty())
				out.SetEnumeration(ScriptID(en_Nothing));
			else
				out = KIDMCPEnumWords::EnumOf(KIDMCPEnumWords::kEpubPageBreakSource, word);
		}
		data->AppendReturnData(document, propID, out);
		return kSuccess;
	}

	const bool source = (propID.Get() == p_KIDMCPEpubPageBreakSource);
	ScriptData given;
	PMString text;
	const bool had = (data->ExtractRequestData(propID, given) == kSuccess);
	if (had && source && given.GetType() == ScriptData::s_enumeration)
	{
		// The source takes KesEpubPageBreakSource's member as its word, and NothingEnum.NOTHING as "" - not set (2026-11-16).
		ScriptID member;
		if (given.GetEnumeration(&member) == kSuccess && member.Get() == en_Nothing)
			given = Words(PMString());
		else
			KIDMCPEnumWords::AsWord(given, KIDMCPEnumWords::kEpubPageBreakSource);
	}
	if (!had || given.GetType() != ScriptData::s_string || given.GetPMString(text) != kSuccess)
	{
		why = source ? "give KesEpubPageBreakSource.NONE, ISBN or OTHER, NothingEnum.NOTHING to leave it not set, or a string" : "give a string";
		return kInvalidParameterError;
	}
	text.SetTranslatable(kFalse);
	HTMLExport::EPageBreakSourceType type = HTMLExport::kPageBreakSourceInvalid;
	if (source && !SourceType(text.GetUTF8String(), type))
	{
		why = "kesEpubPageBreakSource is KesEpubPageBreakSource.NONE, ISBN or OTHER - or \"none\", \"isbn\" or \"other\"; NothingEnum.NOTHING or \"\" leaves it not set; \"" +
			  text.GetUTF8String() + "\" was given";
		return kInvalidParameterError;
	}

	// Nothing is begun under a set global error - a command processed under one ends in a protective shutdown (CmdUtils.h).
	if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
	{
		why = "InDesign has an error pending from something before this, so no command is run";
		return kFailure;
	}
	// The command's own settings: the workspace's, with the one value changed. IID_IEPUBEXPORTPREFS ALONE - its _2, _3 and _4
	// are of types nobody outside InDesign knows, and are left as the command makes them (KIDMCPEpubPrefs.h: measured harmless).
	InterfacePtr<ICommand> cmd(CmdUtils::CreateCommand(kSetEBookExportPrefsCmdBoss));
	InterfacePtr<IEPubExportPrefs> changed(cmd, UseDefaultIID());
	if (cmd == nil || changed == nil)
	{
		why = "InDesign's command for the EPUB export settings could not be made";
		return kFailure;
	}
	changed->Copy(prefs);
	if (propID.Get() == p_KIDMCPEpubCoverAltText)
		changed->SetCoverAltText(text);
	else if (propID.Get() == p_KIDMCPEpubPageBreakSourceText)
		changed->SetPageBreakSourceText(text);
	else
		changed->SetPageBreakSourceType(type);
	cmd->SetItemList(UIDList(workspace));
	const ErrorCode result = CmdUtils::ProcessCommand(cmd);
	if (result != kSuccess)
		why = "InDesign did not take the setting (its error " + std::to_string(static_cast<int>(result)) + ": " + ErrorUtils::PMGetErrorString(result).GetUTF8String() + ")";
	return result;
}

// End, KIDMCPEpubPrefs.cpp.
