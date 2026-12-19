//========================================================================================
//
//  KIDMCPRecentFiles.h - app.kesRecentFiles, kesAddRecentFiles(files) and kesRemoveRecentFiles(files) (2026-12-11): the list
//  behind File > Open Recent, read, added to and taken from by a script. InDesign's own scripting reads none and adds none: it has
//  app.removeFileFromRecentFiles(file) - one file, answering false whether it took the file out or not (measured 2026-12-13) - and
//  the maximum, app.generalPreferences.openRecentLength.
//  Through InDesign's own Facade::IRecentFileListFacade (kUtilsBoss) - InCopy's recent-documents menu reads the list the same
//  way (open/components/incopyfileactionsui/InCopyRecentDocsComponent.cpp). Not a change to a document: nothing is undone.
//  Nothing is reordered but what a script names: the list keeps what InDesign holds for each file (the Home screen's picture).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPRecentFiles_h__
#define __KIDMCPRecentFiles_h__

#include "IPMUnknown.h"

#include <string>

class IDFile;
class IScriptRequestData;
class ScriptData;

namespace KIDMCPRecentFiles
{
	/** app.kesRecentFiles: the full path of each file in the list, in the menu's order (the top first) - those no longer on
		disk too, as the menu has them. An empty array when Windows' policy allows no such list. */
	void List(ScriptData& out);

	/** app.kesAddRecentFiles(files): the files to the top, the first given on top. Each is a file on disk, or one in the list
		already (it moves up). @return kInvalidParameterError / kFailure with why when refused - nothing added then. */
	ErrorCode Add(IScriptRequestData* data, std::string& why);

	/** app.kesRemoveRecentFiles(files): the files out of the list, the others in their order. Each must be in the list.
		@return kInvalidParameterError / kFailure with why when refused - nothing taken out then. */
	ErrorCode Remove(IScriptRequestData* data, std::string& why);

	/** (2026-12-18) Is the file in the list? False when there is no list (Windows' policy). */
	bool Holds(const IDFile& file);

	/** (2026-12-18) The file out of the list when it is there - Save a Copy at Each Task Start's copy (KIDMCPTaskCopy.cpp),
		which InDesign's Save a Copy puts at the top. Nothing said: the copy is not the person's to find there. */
	void TakeOut(const IDFile& file);
}

#endif // __KIDMCPRecentFiles_h__
