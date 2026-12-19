//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign
//
//  Windows' own "Open with" chooser, asked for a file. Header only: both halves use it - the UI half for Open With...
//  on the Scripts panel's menus (KIDMCPUIScriptsPanel.cpp), the model half for Edit Script on a .py (the Python
//  runner's EditFile, KIDMCPPythonLang.cpp).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPOpenWith_h__
#define __KIDMCPOpenWith_h__

#include <windows.h>
#include <shellapi.h>

#include <string>

namespace KIDMCPOpenWith
{
	/** Asks Windows which program to open `path` with: the chooser Explorer shows for "Open with > Choose another app".
		The person picks there, or closes it. This call opens nothing itself, and the file is never handed to its type's
		own program - which, for a script, may be the one that RUNS it.

		THE VERB IS "openas", AND WINDOWS ANSWERS IT ONLY WITH SEE_MASK_INVOKEIDLIST (measured 2026-11-15 on Windows 10,
		 with a .py and a .jsx whose types have a program): without the mask ShellExecuteExW refuses -
		 ERROR_NO_ASSOCIATION - and raises a box of its own to say so; with it the chooser comes.
		 SEE_MASK_FLAG_NO_UI: a refusal is answered here, in outError, never as a box of Windows'.
		The chooser is another process's window: this returns at once and nothing of InDesign waits on it.

		@param path the file, as a full path.
		@param outError 0, or what GetLastError said of a refusal.
		@return true when Windows took the request. */
	inline bool Ask(const std::wstring& path, unsigned long& outError)
	{
		outError = 0;
		if (path.empty())
		{
			outError = ERROR_FILE_NOT_FOUND;
			return false;
		}
		SHELLEXECUTEINFOW info = {};
		info.cbSize = sizeof(info);
		info.fMask = SEE_MASK_INVOKEIDLIST | SEE_MASK_FLAG_NO_UI;
		info.lpVerb = L"openas";
		info.lpFile = path.c_str();
		info.nShow = SW_SHOWNORMAL;
		if (::ShellExecuteExW(&info))
			return true;
		outError = ::GetLastError();
		return false;
	}
}

#endif // __KIDMCPOpenWith_h__
