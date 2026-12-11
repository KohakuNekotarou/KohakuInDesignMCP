//========================================================================================
//
//  KIDMCPShortcutsDom.cpp - the Keyboard Shortcuts dialog's work as the DOM: see KIDMCPShortcutsDom.h. The request read, the UI
//  half asked (IKIDMCPUiReader - its contracts say what each one does and what was measured), the answer written.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISession.h"
#include "PMString.h"
#include "ScriptData.h"
#include "ScriptingDefs.h"			// kFormUniqueID - how a MenuAction specifies itself
#include "ScriptingID.h"			// kInvalidParameterError
#include "ScriptObject.h"

#include "IKIDMCPUiReader.h"		// the shortcut manager and the sets - the UI half's
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPShortcutsDom.h"

#include <string>
#include <vector>

namespace
{
ScriptData Text(const std::string& utf8)
{
	PMString s;
	s.SetUTF8String(utf8);
	s.SetTranslatable(kFalse);
	return ScriptData(s);
}

ScriptData Pair(const std::string& a, const std::string& b)
{
	ScriptListData pair;
	pair.push_back(Text(a));
	pair.push_back(Text(b));
	return ScriptData(pair);
}

/* The UI half's reader, or nil with why said - the UI plug-in is not loaded, or this is no main thread. */
IKIDMCPUiReader* QueryUi(std::string& why)
{
	InterfacePtr<IKIDMCPUiReader> ui(GetExecutionContextSession(), UseDefaultIID());
	if (ui == nil)
	{
		why = "the shortcuts are InDesign's user interface's, and KIDMCP's user-interface half (KohakuInDesignMCPUI) is not here";
		return nil;
	}
	ui->AddRef();
	return ui.get();
}

/* The ActionID a scripting MenuAction (or ScriptMenuAction) stands for: its own specifier is by unique ID - the DOM's
   menuAction.id (KESShortcutScriptProvider reads specifierData the same way). Another form says so rather than
   reading an index as an ID. */
bool ActionOf(IScriptRequestData* data, IScript* script, int32& id, std::string& why)
{
	const ScriptObject self = script->GetScriptObject(data->GetRequestContext());
	if (self.specifierForm == kFormUniqueID && self.specifierData.GetInt32(&id) == kSuccess && id != 0)
		return true;
	why = "this menu action's id could not be read - take it by its id: app.menuActions.itemByID(menuAction.id)";
	return false;
}

/* A string argument: false with why when given but no string, or required and missing. */
bool StringArg(IScriptRequestData* data, ScriptID id, bool required, const char* what, std::string& out, std::string& why)
{
	out.clear();
	if (!data->HasRequestData(id))
	{
		if (!required)
			return true;
		why = std::string("give ") + what;
		return false;
	}
	ScriptData value;
	PMString text;
	if (data->ExtractRequestData(id, value) != kSuccess || value.GetPMString(text) != kSuccess)
	{
		why = std::string("give ") + what + " as a string";
		return false;
	}
	text.SetTranslatable(kFalse);
	out = text.GetUTF8String();
	return true;
}

const char* const kKeysWhat = "the keys (Ctrl+N, Shift+Ctrl+Alt+F11, Ctrl+Space - in any case)";
const char* const kContextWhat = "the context by its name in app.kesShortcutContexts (DefaultContext, TextContext...)";
}	// anonymous namespace


ErrorCode KIDMCPShortcutsDom::Get(const ScriptID& propID, IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<IKIDMCPUiReader> ui(QueryUi(why));
	if (ui == nil)
		return kFailure;
	ScriptListData list;
	switch (propID.Get())
	{
		case p_KIDMCPActionShortcuts:
		{
			// menuAction.kesShortcuts - [[context, keys], ...] in the set in use; [] for none.
			int32 id = 0;
			if (!ActionOf(data, script, id, why))
				return kFailure;
			std::vector<std::string> contexts, keys;
			if (!ui->ActionShortcuts(id, contexts, keys))
			{
				why = "this InDesign has no shortcut manager";
				return kFailure;
			}
			for (size_t i = 0; i < contexts.size() && i < keys.size(); ++i)
				list.push_back(Pair(contexts[i], keys[i]));
			break;
		}

		case p_KIDMCPShortcutContexts:
		{
			// app.kesShortcutContexts - [[name, as the dialog shows it], ...].
			std::vector<std::string> names, shown;
			ui->ShortcutContexts(names, shown);
			for (size_t i = 0; i < names.size() && i < shown.size(); ++i)
				list.push_back(Pair(names[i], shown[i]));
			break;
		}

		case p_KIDMCPAllShortcuts:
		{
			// app.kesAllShortcuts - [[actionID, area, name, context, keys], ...]: the dialog's Show Set.
			std::vector<int32> actions;
			std::vector<std::string> areas, names, contexts, keys;
			ui->AllShortcuts(actions, areas, names, contexts, keys);
			for (size_t i = 0; i < actions.size(); ++i)
			{
				ScriptListData row;
				ScriptData id;
				id.SetInt32(actions[i]);
				row.push_back(id);
				row.push_back(Text(i < areas.size() ? areas[i] : std::string()));
				row.push_back(Text(i < names.size() ? names[i] : std::string()));
				row.push_back(Text(i < contexts.size() ? contexts[i] : std::string()));
				row.push_back(Text(i < keys.size() ? keys[i] : std::string()));
				list.push_back(ScriptData(row));
			}
			break;
		}

		case p_KIDMCPShortcutSets:
		{
			// app.kesShortcutSets - [[name, editable, inUse], ...], InDesign's own first.
			std::vector<std::string> names;
			std::vector<int32> flags;
			if (!ui->ShortcutSets(names, flags, why))
				return kFailure;
			for (size_t i = 0; i < names.size() && i < flags.size(); ++i)
			{
				ScriptListData row;
				row.push_back(Text(names[i]));
				ScriptData canChange, inUse;
				canChange.SetBoolean((flags[i] & kKIDMCPSetEditable) != 0 ? kTrue : kFalse);
				inUse.SetBoolean((flags[i] & kKIDMCPSetInUse) != 0 ? kTrue : kFalse);
				row.push_back(canChange);
				row.push_back(inUse);
				list.push_back(ScriptData(row));
			}
			break;
		}

		default:
			return kFailure;
	}
	data->AppendReturnData(script, propID, ScriptData(list));
	return kSuccess;
}


ErrorCode KIDMCPShortcutsDom::Call(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	InterfacePtr<IKIDMCPUiReader> ui(QueryUi(why));
	if (ui == nil)
		return kFailure;
	switch (methodID.Get())
	{
		case e_KIDMCPAddShortcut:
		case e_KIDMCPRemoveShortcut:
		{
			// menuAction.kesAddShortcut(keys[, context]) / kesRemoveShortcut(keys[, context]) - the keys as InDesign spells them
			// come back; what cannot be done is thrown in words.
			int32 id = 0;
			std::string keys, context, spelled;
			if (!ActionOf(data, script, id, why))
				return kFailure;
			if (!StringArg(data, p_KIDMCPShortcutKeys, true, kKeysWhat, keys, why)
				|| !StringArg(data, p_KIDMCPShortcutContext, false, kContextWhat, context, why))
				return kInvalidParameterError;
			bool saved = false;
			if (!ui->ChangeShortcut(id, methodID.Get() == e_KIDMCPAddShortcut, keys, context, spelled, saved, why))
				return kInvalidParameterError;
			data->AppendReturnData(script, methodID, Text(spelled));
			return kSuccess;
		}

		case e_KIDMCPActionIDForShortcut:
		{
			// app.kesActionIDForShortcut(keys[, context]) - the action's id, 0 for none.
			std::string keys, context, spelled;
			if (!StringArg(data, p_KIDMCPShortcutKeys, true, kKeysWhat, keys, why)
				|| !StringArg(data, p_KIDMCPShortcutContext, false, kContextWhat, context, why))
				return kInvalidParameterError;
			int32 action = 0;
			if (!ui->ActionForShortcut(keys, context, action, spelled, why))
				return kInvalidParameterError;
			ScriptData out;
			out.SetInt32(action);
			data->AppendReturnData(script, methodID, out);
			return kSuccess;
		}

		case e_KIDMCPNewShortcutSet:
		{
			// app.kesNewShortcutSet(name[, basedOn]) - the new set's name back.
			std::string name, basedOn;
			if (!StringArg(data, p_KIDMCPShortcutSetName, true, "the new set's name", name, why)
				|| !StringArg(data, p_KIDMCPShortcutSetBase, false, "the set to copy, by its name in app.kesShortcutSets", basedOn, why))
				return kInvalidParameterError;
			if (!ui->NewShortcutSet(name, basedOn, why))
				return kInvalidParameterError;
			data->AppendReturnData(script, methodID, Text(name));
			return kSuccess;
		}

		case e_KIDMCPDeleteShortcutSet:
		{
			// app.kesDeleteShortcutSet(name) - a void method: nothing is appended (the script reads undefined).
			std::string name;
			if (!StringArg(data, p_KIDMCPShortcutSetName, true, "the set's name, as app.kesShortcutSets lists it", name, why))
				return kInvalidParameterError;
			if (!ui->DeleteShortcutSet(name, why))
				return kInvalidParameterError;
			return kSuccess;
		}

		default:
			return kFailure;
	}
}

// End, KIDMCPShortcutsDom.cpp.
