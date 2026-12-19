//========================================================================================
//
//  KIDMCPRecentFiles.cpp - app.kesRecentFiles / kesAddRecentFiles / kesRemoveRecentFiles: see KIDMCPRecentFiles.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "ErrorUtils.h"
#include "FileUtils.h"
#include "IRecentFileListFacade.h"
#include "IScriptRequestData.h"
#include "ScriptData.h"
#include "Utils.h"

#include "KIDMCPRecentFiles.h"
#include "KIDMCPScriptingDefs.h"

#include <vector>

namespace
{

std::string PathOf(const IDFile& file)
{
	return FileUtils::SysFileToPMString(file).GetUTF8String();
}

/** One file of the argument: a File, or its full Windows path as a string (ExtendScript's own form - ~/ or /c/ - is refused
	in words, as KIDMCPPdfDom's GivenFile does: PMStringToSysFile would read it as something else). */
bool OneFile(const ScriptData& given, const EngineContext& context, IDFile& file, std::string& why)
{
	PMString text;
	if (given.GetType() == ScriptData::s_file)
	{
		if (given.GetFile(&file, context, kFalse) == kSuccess)
			return true;
		why = "a File given could not be read as a path";
		return false;
	}
	if (given.GetType() == ScriptData::s_string && given.GetPMString(text) == kSuccess && !text.IsEmpty())
	{
		const std::string asGiven = text.GetUTF8String();
		if (asGiven[0] == '~' || asGiven[0] == '/')
		{
			why = "a path given as a string is a Windows path - C:\\folder\\name.indd, as File.fsName gives it - and \"" + asGiven
				  + "\" is in ExtendScript's own form (File.fullName, absoluteURI): give the File itself, or its fsName";
			return false;
		}
		file = FileUtils::PMStringToSysFile(text);
		return true;
	}
	why = "each file is a File, or its full path as a string";
	return false;
}

/** The files argument: one, or an array of them (an empty array is no file, and nothing is done) - as paths, in the order given.
	(Not a SysFileList: it gives its files back the last added first - measured 2026-12-11 - and IDFile in a std::vector does not
	link in a model plug-in.) */
bool GivenFiles(IScriptRequestData* data, std::vector<PMString>& files, std::string& why)
{
	ScriptData given;
	if (data == nil || data->ExtractRequestData(ScriptID(p_KIDMCPRecentFilesFiles), given) != kSuccess || given.IsEmpty())
	{
		why = "give the files - a File or its full path, or an array of them";
		return false;
	}
	const EngineContext& context = data->GetRequestContext();
	ScriptListData list;
	if (given.GetType() == ScriptData::s_list && given.GetList(list) == kSuccess)
	{
		for (size_t i = 0; i < list.size(); ++i)
		{
			IDFile one;
			if (!OneFile(list[i], context, one, why))
				return false;
			files.push_back(FileUtils::SysFileToPMString(one));
		}
		return true;
	}
	IDFile one;
	if (!OneFile(given, context, one, why))
		return false;
	files.push_back(FileUtils::SysFileToPMString(one));
	return true;
}

/** Where the file stands in the list, or -1. */
int32 IndexInList(const Facade::IRecentFileListFacade* recent, const IDFile& file)
{
	const int32 n = recent->GetFileCount();
	for (int32 i = 0; i < n; ++i)
	{
		const IDFile* const listed = recent->GetNthFile(i);
		if (listed != nil && FileUtils::IsEqual(*listed, file))
			return i;
	}
	return -1;
}

/** Whether the list can be changed: false, with why said, when there is none to change. */
bool ListToChange(const Facade::IRecentFileListFacade* recent, std::string& why)
{
	if (recent == nil)
		why = "InDesign's list of recent files is not there";
	else if (recent->SystemPolicyProhibitsList())
		why = "Windows' policy allows no list of recent files here (NoRecentDocsHistory), and InDesign keeps none";
	return why.empty();
}

void AddTo(std::string& words, const std::string& more)
{
	words += (words.empty() ? "" : ", ") + more;
}

}	// namespace


void KIDMCPRecentFiles::List(ScriptData& out)
{
	ScriptListData all;
	Utils<Facade::IRecentFileListFacade> recent;
	if (recent && !recent->SystemPolicyProhibitsList())
	{
		const int32 n = recent->GetFileCount();
		for (int32 i = 0; i < n; ++i)
		{
			const IDFile* const listed = recent->GetNthFile(i);
			if (listed == nil)
				continue;
			PMString path = FileUtils::SysFileToPMString(*listed);
			path.SetTranslatable(kFalse);
			ScriptData one;
			one.SetPMString(path);
			all.push_back(one);
		}
	}
	out.SetList(all);
}


ErrorCode KIDMCPRecentFiles::Add(IScriptRequestData* data, std::string& why)
{
	Utils<Facade::IRecentFileListFacade> recent;
	if (!ListToChange(recent, why))
		return kFailure;
	std::vector<PMString> files;
	if (!GivenFiles(data, files, why))
		return kInvalidParameterError;

	// Every one is checked before any is added (InDesign's AddFile takes any path, there or not - measured 2026-12-11): a file
	// on disk, or one the list holds already (moved up - a path whose drive
	// has gone stays in the list as the menu shows it, and app.kesAddRecentFiles(app.kesRecentFiles) is to change nothing).
	std::string absent, folders;
	for (size_t k = 0; k < files.size(); ++k)
	{
		const IDFile f = FileUtils::PMStringToSysFile(files[k]);
		if (IndexInList(recent, f) >= 0)
			continue;
		if (!FileUtils::DoesFileExist(f))
			AddTo(absent, PathOf(f));
		else if (FileUtils::IsDirectory(f))
			AddTo(folders, PathOf(f));
	}
	if (!absent.empty() || !folders.empty())
	{
		why = "nothing added -";
		if (!absent.empty())
			why += " neither on disk nor in the list: " + absent + (folders.empty() ? "" : ";");
		if (!folders.empty())
			why += " a folder, not a file: " + folders;
		return kInvalidParameterError;
	}

	// The last first: each one added goes to the top - one listed already moves there, keeping what InDesign holds for it
	// (measured 2026-12-11) - so the first given ends on top.
	for (size_t k = files.size(); k-- > 0;)
	{
		const IDFile f = FileUtils::PMStringToSysFile(files[k]);
		if (recent->AddFile(&f) != kSuccess)
		{
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);
			why = "InDesign did not add " + PathOf(f) + (k + 1 < files.size() ? " (the files after it in the array were added)" : "");
			return kFailure;
		}
	}
	return kSuccess;
}


bool KIDMCPRecentFiles::Holds(const IDFile& file)
{
	Utils<Facade::IRecentFileListFacade> recent;
	std::string why;
	return ListToChange(recent, why) && IndexInList(recent, file) >= 0;
}

void KIDMCPRecentFiles::TakeOut(const IDFile& file)
{
	Utils<Facade::IRecentFileListFacade> recent;
	std::string why;
	if (!ListToChange(recent, why) || IndexInList(recent, file) < 0)
		return;
	if (recent->RemoveFile(&file) != kSuccess)
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);
}

ErrorCode KIDMCPRecentFiles::Remove(IScriptRequestData* data, std::string& why)
{
	Utils<Facade::IRecentFileListFacade> recent;
	if (!ListToChange(recent, why))
		return kFailure;
	std::vector<PMString> files;
	if (!GivenFiles(data, files, why))
		return kInvalidParameterError;

	// Checked first: InDesign's RemoveFile says nothing of a file it does not hold (measured 2026-12-11).
	std::string absent;
	for (size_t k = 0; k < files.size(); ++k)
	{
		const IDFile f = FileUtils::PMStringToSysFile(files[k]);
		if (IndexInList(recent, f) < 0)
			AddTo(absent, PathOf(f));
	}
	if (!absent.empty())
	{
		why = "nothing taken out - not in the list: " + absent;
		return kInvalidParameterError;
	}

	for (size_t k = 0; k < files.size(); ++k)
	{
		const IDFile f = FileUtils::PMStringToSysFile(files[k]);
		if (IndexInList(recent, f) < 0)		// given twice: out already
			continue;
		if (recent->RemoveFile(&f) != kSuccess)
		{
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);
			why = "InDesign did not take out " + PathOf(f) + (k > 0 ? " (the files before it in the array were taken out)" : "");
			return kFailure;
		}
	}
	return kSuccess;
}
