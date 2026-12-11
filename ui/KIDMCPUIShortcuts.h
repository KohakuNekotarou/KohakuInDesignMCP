//========================================================================================
//
//  KIDMCPUIShortcuts.h - the Keyboard Shortcuts dialog's work, for the model half's DOM (2026-11-03): IKIDMCPUiReader's shortcut
//  methods forward here, and IKIDMCPUiReader.h holds each one's contract. IShortcutManager is the actions plug-in's and
//  IKBSCSetsManager the shortcut editor dialog's - both the user interface's.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPUIShortcuts_h__
#define __KIDMCPUIShortcuts_h__

#include "BaseType.h"

#include <string>
#include <utility>
#include <vector>

namespace KIDMCPUIShortcuts
{
	/** (2026-11-05) An action's shortcuts as Windows names keys - IKIDMCPUiReader::StopScriptKeys (the stop window's keys). */
	void WindowsKeys(int32 actionID, std::vector<std::pair<uint32, uint32> >& outKeys, std::vector<std::string>& outSpelled);

	bool ActionShortcuts(int32 actionID, std::vector<std::string>& outContexts, std::vector<std::string>& outKeys);
	bool ChangeShortcut(int32 actionID, bool add, const std::string& keys, const std::string& context, std::string& outSpelled,
						bool& outSaved, std::string& why);
	bool ActionForShortcut(const std::string& keys, const std::string& context, int32& outActionID, std::string& outSpelled,
						   std::string& why);
	void Contexts(std::vector<std::string>& outNames, std::vector<std::string>& outShown);
	void All(std::vector<int32>& outActions, std::vector<std::string>& outAreas, std::vector<std::string>& outNames,
			 std::vector<std::string>& outContexts, std::vector<std::string>& outKeys);
	bool Sets(std::vector<std::string>& outNames, std::vector<int32>& outFlags, std::string& why);
	bool NewSet(const std::string& name, const std::string& basedOn, std::string& why);
	bool DeleteSet(const std::string& name, std::string& why);
}

#endif // __KIDMCPUIShortcuts_h__

// End, KIDMCPUIShortcuts.h.
