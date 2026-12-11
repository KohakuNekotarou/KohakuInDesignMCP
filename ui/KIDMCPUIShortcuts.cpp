//========================================================================================
//
//  KIDMCPUIShortcuts.cpp - the Keyboard Shortcuts dialog's work (2026-11-03): see KIDMCPUIShortcuts.h, and IKIDMCPUiReader.h for
//  each method's contract.
//
//  MEASURED FIRST (a probe
//   section 24), on this machine's InDesign 21.0.2 with InDesign's own Default set in use:
//   - AddShortcut and RemoveShortcut act at once - on InDesign's own sets too, which the dialog will not edit - and write no file;
//     on a set of the person's own AddShortcut leaves the set not dirty, and only SaveCurrentShortcutSetFile writes it.
//   - the shortcut manager has seven contexts; a context's GetShortcutContextString is its name (DefaultContext), the name every
//     call takes (KESShortcutScriptProvider "translates" it to the same string).
//   - spelled untranslated a function key reads #Keyboard_F11; translated it reads Shift+Ctrl+Alt+F11 - the dialog's spelling, and
//     what ParseShortcutString reads back.
//   - IKBSCSetsManager lists no set until ReadSetFiles; DuplicateSet copies the set's FILE into the person's folder; DeleteSet
//     removes it; SwitchToSet does not record the set in IKBSCPreferences - so nothing here switches sets: the DOM's
//     applyShortcutSet does (the dialog's own kKBSCSetCurrentSetCmdBoss has no header for its data).
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IActionManager.h"
#include "IApplication.h"
#include "IKBSCSetsManager.h"		// DEPRECATED in the SDK (#ifdef ID_DEPRECATED, defined by default)
									//  and the only list of sets, New Set and Delete Set: queried, so an InDesign without it answers in words
#include "IShortcutContext.h"		// kDefaultContext
#include "IShortcutManager.h"
#include "IShortcutUtils.h"
#include "ISession.h"
#include "IWorkspace.h"
#include "PMString.h"
#include "Utils.h"
#include "keyboarddefs.h"			// kVirtualEscapeKey and the rest - WindowsKeyOf (2026-11-05)

#include "IKIDMCPUiReader.h"		// kKIDMCPSetEditable / kKIDMCPSetInUse - ShortcutSets' flags
#include "KIDMCPShortcutText.h"		// the keys a script typed, read as InDesign holds them (the model half's style shortcuts read them so too)
#include "KIDMCPUIShortcuts.h"

#include <cctype>
#include <string>
#include <vector>

namespace
{
std::string Utf8(PMString s)
{
	s.SetTranslatable(kFalse);
	return s.GetUTF8String();
}

PMString Pm(const std::string& utf8)
{
	PMString s;
	s.SetUTF8String(utf8);
	s.SetTranslatable(kFalse);
	return s;
}

/* A string key as the user interface shows it - an action's name and area, a context (DefaultContext -> the dialog's own word).
   Translate before SetTranslatable(kFalse); a key with no translation stays itself. */
std::string Shown(const PMString& key)
{
	PMString s(key);
	s.Translate();
	s.SetTranslatable(kFalse);
	return s.GetUTF8String();
}

/* A menu's mnemonic marks taken out, as the DOM's MenuAction.name has it (title keeps them): "&" goes, "&&" is one "&", a Japanese
   menu's "(&D)" goes whole, and so does one "." before the name.
   MEASURED AGAINST THE DOM (2026-11-04, a probe beside app.menuActions' names, 2,811
   actions): "Document(&D)..." is "Document..." (kesAllShortcuts said "Document(D)...", and the name found no menu action);
   "Find/Change(&/)..." and "User(&.)..." lose "(&/)" and "(&.)" as well; eight panel menu actions named ".PDF Comments",
   ".EPUB ..." lose the dot. With these the two agree on all but one - an action whose menu shows a label of its own now. */
std::string WithoutMnemonic(const std::string& s)
{
	std::string out;
	size_t i = (s.size() > 1 && s[0] == '.') ? 1 : 0;
	for (; i < s.size(); ++i)
	{
		const unsigned char mark = (i + 2 < s.size()) ? static_cast<unsigned char>(s[i + 2]) : 0;
		if (s[i] == '(' && i + 3 < s.size() && s[i + 1] == '&' && mark > 0x20 && mark < 0x7F && mark != ')' && s[i + 3] == ')')
		{
			i += 3;		// "(&D)", "(&/)": four bytes, the mark always ASCII
			continue;
		}
		if (s[i] == '&')
		{
			if (i + 1 < s.size() && s[i + 1] == '&')
			{
				out += '&';
				++i;
			}
			continue;
		}
		out += s[i];
	}
	return out;
}

std::string Trim(const std::string& s)
{
	const size_t from = s.find_first_not_of(" \t\r\n");
	if (from == std::string::npos)
		return std::string();
	const size_t to = s.find_last_not_of(" \t\r\n");
	return s.substr(from, to - from + 1);
}

/* "[Default]" as the dialog's Set list shows InDesign's own sets, taken as "Default". */
std::string Unbracketed(const std::string& s)
{
	return (s.size() >= 2 && s[0] == '[' && s[s.size() - 1] == ']') ? s.substr(1, s.size() - 2) : s;
}

bool SameIgnoringAsciiCase(const std::string& a, const std::string& b)
{
	if (a.size() != b.size())
		return false;
	for (size_t i = 0; i < a.size(); ++i)
		if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
			return false;
	return true;
}

const char* const kNoManager = "this InDesign has no shortcut manager";
const char* const kNoSets = "this InDesign has no list of shortcut sets (IKBSCSetsManager, which the SDK marks deprecated, is not there)";

/* The action manager and its shortcut manager (kActionManagerBoss). */
bool Managers(InterfacePtr<IActionManager>& am, InterfacePtr<IShortcutManager>& sm)
{
	InterfacePtr<IApplication> app(GetExecutionContextSession()->QueryApplication());
	am.reset(app != nil ? app->QueryActionManager() : nil);
	sm.reset(am != nil ? static_cast<IShortcutManager*>(am->QueryInterface(IShortcutManager::kDefaultIID)) : nil);
	return am != nil && sm != nil;
}

/* The shortcut sets' manager, on the application's workspace; nil in an InDesign that dropped it. */
IKBSCSetsManager* QuerySets()
{
	InterfacePtr<IWorkspace> workspace(GetExecutionContextSession()->QueryWorkspace());
	return workspace != nil ? static_cast<IKBSCSetsManager*>(workspace->QueryInterface(IID_IKBSCSETSMANAGER)) : nil;
}

std::string Spelled(Utils<IShortcutUtils>& utils, const VirtualKey& key, int16 mods)
{
	return Utf8(utils->GetShortcutString(key, mods, true));
}

/* The keys a script typed - in any case, Space or the UI's own word alike (KIDMCPShortcutText.h says what it reads and why), spelled
   back as the dialog spells them into `spelled`. */
bool Parse(Utils<IShortcutUtils>& utils, const std::string& typed, VirtualKey& key, int16& mods, std::string& spelled, std::string& why)
{
	return KIDMCPShortcutText::Read(static_cast<IShortcutUtils*>(utils), typed, key, mods, spelled, why);
}

/* The contexts in the shortcut manager's order: each one's name and as the dialog shows it. */
void ContextList(IShortcutManager* sm, std::vector<std::string>& names, std::vector<std::string>& shown)
{
	for (int32 i = 0; i < sm->GetNumShortcutContexts(); ++i)
	{
		InterfacePtr<IShortcutContext> context(sm->QueryNthShortcutContext(i));
		if (context == nil)
			continue;
		const PMString name = context->GetShortcutContextString();
		if (name.IsEmpty())
			continue;		// "If empty, context will be ignored" (IShortcutContext.h)
		names.push_back(Utf8(name));
		shown.push_back(Shown(name));
	}
}

/* The context a caller typed - its name in any case, or as the dialog shows it - as the shortcut manager names it; "" with why. */
std::string ContextNamed(IShortcutManager* sm, const std::string& typed, std::string& why)
{
	std::vector<std::string> names, shown;
	ContextList(sm, names, shown);
	const std::string text = Trim(typed);
	for (size_t i = 0; i < names.size(); ++i)
		if (SameIgnoringAsciiCase(text, names[i]) || text == shown[i])
			return names[i];
	std::string list;
	for (size_t i = 0; i < names.size(); ++i)
		list += (i == 0 ? "" : ", ") + names[i];
	why = "no context is named \"" + text + "\" - they are " + list + " (app.kesShortcutContexts)";
	return std::string();
}

std::string ActionLabel(IActionManager* am, ActionID id)
{
	// SIGNED, as the DOM's menuAction.id is (2026-11-04, used for real): a Scripts panel script's action is -16777215, and
	//  ActionID::Get is unsigned - the refusal's advice said itemByID(4278190081), which InDesign answers "no data".
	return "\"" + WithoutMnemonic(Shown(am->GetActionName(id))) + "\" (" + std::to_string(static_cast<int32>(id.Get())) + ")";
}

/* A SET OF THE PERSON'S OWN IS WRITTEN AT ONCE, as the dialog's OK writes it - AddShortcut alone writes nothing and marks nothing
   dirty (measured). InDesign's own sets are not written (the dialog will not edit one): the change lasts until InDesign quits
   (measured 2026-11-04 - a key given to [Default] was gone after a restart, and no file was written). false when one of their own
   could not be written. */
bool SaveIfOwn(IShortcutManager* sm, bool& saved)
{
	saved = false;
	if (sm->GetShortcutKBSCArea() != IKBSCSetsManager::kUserKBSCArea)
		return true;
	if (sm->SaveCurrentShortcutSetFile() != IShortcutManager::kKBSCFileNoError)
		return false;
	saved = true;
	return true;
}

/* A set by name (InDesign's own comparison, EqualSetNames) in either area: its area and its name as the list spells it. */
bool FindSet(IKBSCSetsManager* sets, const std::string& name, IKBSCSetsManager::KBSCArea& outArea, PMString& outName)
{
	const PMString wanted(Pm(name));
	const IKBSCSetsManager::KBSCArea areas[2] = { IKBSCSetsManager::kDefaultKBSCArea, IKBSCSetsManager::kUserKBSCArea };
	for (int a = 0; a < 2; ++a)
		for (int32 i = 0; i < sets->GetNumSets(areas[a]); ++i)
		{
			const PMString listed(sets->GetSetName(i, areas[a]));
			if (sets->EqualSetNames(listed, wanted))
			{
				outArea = areas[a];
				outName = listed;
				return true;
			}
		}
	return false;
}
}	// anonymous namespace


bool KIDMCPUIShortcuts::ActionShortcuts(int32 actionID, std::vector<std::string>& outContexts, std::vector<std::string>& outKeys)
{
	InterfacePtr<IActionManager> am;
	InterfacePtr<IShortcutManager> sm;
	Utils<IShortcutUtils> utils;
	if (!Managers(am, sm) || !utils)
		return false;
	const ActionID id(actionID);
	for (int32 i = 0; i < sm->GetNumShortcutsForAction(id); ++i)
	{
		PMString context;
		VirtualKey key;
		int16 mods = 0;
		sm->GetNthShortcutForAction(id, i, &context, &key, &mods);
		outContexts.push_back(Utf8(context));
		outKeys.push_back(Spelled(utils, key, mods));
	}
	return true;
}


bool KIDMCPUIShortcuts::ChangeShortcut(int32 actionID, bool add, const std::string& keys, const std::string& context,
									   std::string& outSpelled, bool& outSaved, std::string& why)
{
	outSaved = false;
	InterfacePtr<IActionManager> am;
	InterfacePtr<IShortcutManager> sm;
	Utils<IShortcutUtils> utils;
	if (!Managers(am, sm) || !utils)
	{
		why = kNoManager;
		return false;
	}
	const ActionID id(actionID);
	if (!am->IsValidAction(id))
	{
		why = "InDesign has no menu action " + std::to_string(actionID) + " now";
		return false;
	}
	VirtualKey key;
	int16 mods = 0;
	if (!Parse(utils, keys, key, mods, outSpelled, why))
		return false;
	std::string named;
	if (!Trim(context).empty())
	{
		named = ContextNamed(sm, context, why);
		if (named.empty())
			return false;
	}

	if (add)
	{
		// The dialog's Assign: the context it shows first is Default.
		const std::string in = named.empty() ? std::string(kDefaultContext) : named;
		const ActionID holder = sm->GetActionIDOfShortcut(Pm(in), key, mods);
		if (holder == id)
			return true;		// it has them there already: nothing to do, nothing to save
		if (holder != kInvalidActionID)
		{
			why = outSpelled + " is " + ActionLabel(am, holder) + "'s in " + in + " - take it from that one first: app.menuActions.itemByID("
				  + std::to_string(static_cast<int32>(holder.Get())) + ").kesRemoveShortcut(\"" + outSpelled + "\", \"" + in + "\")";
			return false;
		}
		sm->AddShortcut(id, Pm(in), key, mods);
		if (sm->GetActionIDOfShortcut(Pm(in), key, mods) != id)
		{
			why = "InDesign did not take " + outSpelled + " for this action in " + in;
			return false;
		}
		if (!SaveIfOwn(sm, outSaved))
		{
			sm->RemoveShortcut(Pm(in), key, mods);
			why = "the set in use (" + Utf8(sm->GetShortcutSetFilename()) + ") could not be written, so nothing was changed";
			return false;
		}
		return true;
	}

	// The dialog's Remove: from the context named, or from every context where this action has these keys.
	std::vector<std::string> from;
	for (int32 i = 0; i < sm->GetNumShortcutsForAction(id); ++i)
	{
		PMString in;
		VirtualKey k;
		int16 m = 0;
		sm->GetNthShortcutForAction(id, i, &in, &k, &m);
		if (k == key && m == mods && (named.empty() || Utf8(in) == named))
			from.push_back(Utf8(in));
	}
	if (from.empty())
	{
		const ActionID holder = sm->GetActionIDOfShortcut(Pm(named.empty() ? std::string(kDefaultContext) : named), key, mods);
		why = "this action has no " + outSpelled + (named.empty() ? std::string() : " in " + named)
			  + ((holder != kInvalidActionID && holder != id) ? " - it is " + ActionLabel(am, holder) + "'s" : std::string())
			  + " (menuAction.kesShortcuts lists what it has)";
		return false;
	}
	for (size_t i = 0; i < from.size(); ++i)
		sm->RemoveShortcut(Pm(from[i]), key, mods);
	if (!SaveIfOwn(sm, outSaved))
	{
		for (size_t i = 0; i < from.size(); ++i)
			sm->AddShortcut(id, Pm(from[i]), key, mods);
		why = "the set in use (" + Utf8(sm->GetShortcutSetFilename()) + ") could not be written, so nothing was changed";
		return false;
	}
	return true;
}


bool KIDMCPUIShortcuts::ActionForShortcut(const std::string& keys, const std::string& context, int32& outActionID,
										  std::string& outSpelled, std::string& why)
{
	outActionID = 0;
	InterfacePtr<IActionManager> am;
	InterfacePtr<IShortcutManager> sm;
	Utils<IShortcutUtils> utils;
	if (!Managers(am, sm) || !utils)
	{
		why = kNoManager;
		return false;
	}
	VirtualKey key;
	int16 mods = 0;
	if (!Parse(utils, keys, key, mods, outSpelled, why))
		return false;
	ActionID found = kInvalidActionID;
	if (Trim(context).empty())
	{
		// As the keys would run now: the current context (the selection's), then the contexts it falls back to.
		InterfacePtr<IShortcutContext> now(utils->QueryCurrentContext());
		if (now != nil)
			found = sm->GetActionIDInContextChain(now, key, mods);
	}
	else
	{
		const std::string named = ContextNamed(sm, context, why);
		if (named.empty())
			return false;
		found = sm->GetActionIDOfShortcut(Pm(named), key, mods);
	}
	outActionID = (found == kInvalidActionID) ? 0 : static_cast<int32>(found.Get());
	return true;
}


void KIDMCPUIShortcuts::Contexts(std::vector<std::string>& outNames, std::vector<std::string>& outShown)
{
	InterfacePtr<IActionManager> am;
	InterfacePtr<IShortcutManager> sm;
	if (Managers(am, sm))
		ContextList(sm, outNames, outShown);
}


void KIDMCPUIShortcuts::All(std::vector<int32>& outActions, std::vector<std::string>& outAreas, std::vector<std::string>& outNames,
							std::vector<std::string>& outContexts, std::vector<std::string>& outKeys)
{
	InterfacePtr<IActionManager> am;
	InterfacePtr<IShortcutManager> sm;
	Utils<IShortcutUtils> utils;
	if (!Managers(am, sm) || !utils)
		return;
	// Names and areas only - no action's state is read (reading the state of 26996-27002 takes InDesign down).
	for (int32 i = 0; i < am->GetNumActions(); ++i)
	{
		const ActionID id = am->GetNthAction(i);
		const int32 count = sm->GetNumShortcutsForAction(id);
		if (count <= 0)
			continue;
		const std::string area = Shown(am->GetActionArea(id));
		const std::string name = WithoutMnemonic(Shown(am->GetActionName(id)));
		for (int32 j = 0; j < count; ++j)
		{
			PMString context;
			VirtualKey key;
			int16 mods = 0;
			sm->GetNthShortcutForAction(id, j, &context, &key, &mods);
			outActions.push_back(static_cast<int32>(id.Get()));
			outAreas.push_back(area);
			outNames.push_back(name);
			outContexts.push_back(Utf8(context));
			outKeys.push_back(Spelled(utils, key, mods));
		}
	}
}


bool KIDMCPUIShortcuts::Sets(std::vector<std::string>& outNames, std::vector<int32>& outFlags, std::string& why)
{
	InterfacePtr<IKBSCSetsManager> sets(QuerySets());
	InterfacePtr<IActionManager> am;
	InterfacePtr<IShortcutManager> sm;
	if (sets == nil || !Managers(am, sm))
	{
		why = kNoSets;
		return false;
	}
	sets->ReadSetFiles();		// the list is empty until asked (measured: 0 and 0, then 6 and 0) - the dialog asks as it opens
	const PMString inUse(sm->GetShortcutSetFilename());
	const IKBSCSetsManager::KBSCArea inUseArea = sm->GetShortcutKBSCArea();
	const IKBSCSetsManager::KBSCArea areas[2] = { IKBSCSetsManager::kDefaultKBSCArea, IKBSCSetsManager::kUserKBSCArea };
	for (int a = 0; a < 2; ++a)
		for (int32 i = 0; i < sets->GetNumSets(areas[a]); ++i)
		{
			const PMString name(sets->GetSetName(i, areas[a]));
			outNames.push_back(Utf8(name));
			outFlags.push_back((sets->IsSetEditable(i, areas[a]) ? kKIDMCPSetEditable : 0)
							   | ((areas[a] == inUseArea && sets->EqualSetNames(name, inUse)) ? kKIDMCPSetInUse : 0));
		}
	return true;
}


bool KIDMCPUIShortcuts::NewSet(const std::string& name, const std::string& basedOn, std::string& why)
{
	InterfacePtr<IKBSCSetsManager> sets(QuerySets());
	InterfacePtr<IActionManager> am;
	InterfacePtr<IShortcutManager> sm;
	if (sets == nil || !Managers(am, sm))
	{
		why = kNoSets;
		return false;
	}
	const std::string wanted = Trim(name);
	if (wanted.empty())
	{
		why = "give the new set a name";
		return false;
	}
	if (wanted.find_first_of("\\/:*?\"<>|[]") != std::string::npos)
	{
		why = "a set's name is its file's name, and the dialog shows InDesign's own in [ ]: it cannot hold \\ / : * ? \" < > | [ ]";
		return false;
	}
	if (static_cast<int32>(Pm(wanted).CharCount()) > kKBSCNameMaxCharLength)		// kPMNamedItemMaxChars, 100 (WidgetDefs.h)
	{
		why = "a set's name is " + std::to_string(kKBSCNameMaxCharLength) + " characters at most";
		return false;
	}
	sets->ReadSetFiles();
	IKBSCSetsManager::KBSCArea area = IKBSCSetsManager::kUserKBSCArea;
	PMString listed;
	if (FindSet(sets, wanted, area, listed))
	{
		why = "there is a set named \"" + Utf8(listed) + "\" already (app.kesShortcutSets)";
		return false;
	}
	// The set to copy: the one named, or the one in use. ITS FILE IS COPIED (measured: the same size and time) - shortcuts given to a
	// set of InDesign's own in this session, which it never writes, are not in the copy.
	PMString from;
	IKBSCSetsManager::KBSCArea fromArea = IKBSCSetsManager::kDefaultKBSCArea;
	const std::string base = Unbracketed(Trim(basedOn));
	if (base.empty())
	{
		from = sm->GetShortcutSetFilename();
		fromArea = sm->GetShortcutKBSCArea();
	}
	else if (!FindSet(sets, base, fromArea, from))
	{
		why = "no set is named \"" + base + "\" (app.kesShortcutSets lists them)";
		return false;
	}
	if (!sets->DuplicateSet(from, fromArea, Pm(wanted), kTrue))
	{
		why = "InDesign did not make the set";
		return false;
	}
	sets->ReadSetFiles();
	return true;
}


bool KIDMCPUIShortcuts::DeleteSet(const std::string& name, std::string& why)
{
	InterfacePtr<IKBSCSetsManager> sets(QuerySets());
	InterfacePtr<IActionManager> am;
	InterfacePtr<IShortcutManager> sm;
	if (sets == nil || !Managers(am, sm))
	{
		why = kNoSets;
		return false;
	}
	const std::string wanted = Unbracketed(Trim(name));
	sets->ReadSetFiles();
	IKBSCSetsManager::KBSCArea area = IKBSCSetsManager::kDefaultKBSCArea;
	PMString listed;
	if (!FindSet(sets, wanted, area, listed))
	{
		why = "no set is named \"" + wanted + "\" (app.kesShortcutSets lists them)";
		return false;
	}
	if (area != IKBSCSetsManager::kUserKBSCArea)
	{
		why = "\"" + Utf8(listed) + "\" is one of InDesign's own sets: it cannot be deleted";
		return false;
	}
	if (sm->GetShortcutKBSCArea() == IKBSCSetsManager::kUserKBSCArea && sets->EqualSetNames(sm->GetShortcutSetFilename(), listed))
	{
		why = "\"" + Utf8(listed) + "\" is the set in use - apply another first: app.applyShortcutSet(\"Default\")";
		return false;
	}
	if (!sets->DeleteSet(listed))
	{
		why = "InDesign did not delete the set";
		return false;
	}
	sets->ReadSetFiles();
	return true;
}


namespace
{
/* (2026-11-05) The Windows key code a key of InDesign's stands for, 0 when none does. A key that types a character (a letter, a
   digit) is the key VkKeyScanW names for it - the shortcut's own modifiers say Shift, not the character's case; every other key is
   one of keyboarddefs.h's - a VirtualKey holds Drover's code for those, not Windows' (VirtualKey.h), so they are matched by
   InDesign's own comparison against its constants. */
uint32 WindowsKeyOf(const VirtualKey& key)
{
	struct Named { const VirtualKey* fKey; uint32 fVk; };
	static const Named kNamed[] =
	{
		{ &kVirtualEscapeKey, VK_ESCAPE }, { &kVirtualPauseKey, VK_PAUSE }, { &kVirtualInsertKey, VK_INSERT },
		{ &kVirtualBackspaceKey, VK_BACK }, { &kVirtualDeleteKey, VK_DELETE }, { &kVirtualTabKey, VK_TAB },
		{ &kVirtualReturnKey, VK_RETURN }, { &kVirtualEnterKey, VK_RETURN }, { &kVirtualSpaceKey, VK_SPACE },
		{ &kVirtualPageUpKey, VK_PRIOR }, { &kVirtualPageDownKey, VK_NEXT }, { &kVirtualHomeKey, VK_HOME }, { &kVirtualEndKey, VK_END },
		{ &kVirtualUpArrowKey, VK_UP }, { &kVirtualDownArrowKey, VK_DOWN }, { &kVirtualLeftArrowKey, VK_LEFT },
		{ &kVirtualRightArrowKey, VK_RIGHT }, { &kVirtualClearKey, VK_CLEAR }, { &kVirtualScrollLockKey, VK_SCROLL },
		{ &kFunctionKey1, VK_F1 }, { &kFunctionKey2, VK_F2 }, { &kFunctionKey3, VK_F3 }, { &kFunctionKey4, VK_F4 },
		{ &kFunctionKey5, VK_F5 }, { &kFunctionKey6, VK_F6 }, { &kFunctionKey7, VK_F7 }, { &kFunctionKey8, VK_F8 },
		{ &kFunctionKey9, VK_F9 }, { &kFunctionKey10, VK_F10 }, { &kFunctionKey11, VK_F11 }, { &kFunctionKey12, VK_F12 },
		{ &kFunctionKey13, VK_F13 }, { &kFunctionKey14, VK_F14 }, { &kFunctionKey15, VK_F15 }, { &kFunctionKey16, VK_F16 },
		{ &kFunctionKey17, VK_F17 }, { &kFunctionKey18, VK_F18 }, { &kFunctionKey19, VK_F19 }, { &kFunctionKey20, VK_F20 },
		{ &kFunctionKey21, VK_F21 }, { &kFunctionKey22, VK_F22 }, { &kFunctionKey23, VK_F23 }, { &kFunctionKey24, VK_F24 },
		{ &kNumericPad0, VK_NUMPAD0 }, { &kNumericPad1, VK_NUMPAD1 }, { &kNumericPad2, VK_NUMPAD2 }, { &kNumericPad3, VK_NUMPAD3 },
		{ &kNumericPad4, VK_NUMPAD4 }, { &kNumericPad5, VK_NUMPAD5 }, { &kNumericPad6, VK_NUMPAD6 }, { &kNumericPad7, VK_NUMPAD7 },
		{ &kNumericPad8, VK_NUMPAD8 }, { &kNumericPad9, VK_NUMPAD9 }, { &kNumericPadPeriod, VK_DECIMAL },
		{ &kNumericPadSubtract, VK_SUBTRACT }, { &kNumericPadAdd, VK_ADD }, { &kNumericPadMultiply, VK_MULTIPLY },
		{ &kNumericPadDivide, VK_DIVIDE },
	};
	if (key.IsPlainChar())
	{
		const SHORT scan = ::VkKeyScanW(static_cast<WCHAR>(key.GetChar()));
		return (scan == -1) ? 0 : static_cast<uint32>(LOBYTE(scan));
	}
	for (size_t i = 0; i < sizeof(kNamed) / sizeof(kNamed[0]); ++i)
		if (key == *kNamed[i].fKey)
			return kNamed[i].fVk;
	return 0;
}
}	// anonymous namespace


void KIDMCPUIShortcuts::WindowsKeys(int32 actionID, std::vector<std::pair<uint32, uint32> >& outKeys, std::vector<std::string>& outSpelled)
{
	outKeys.clear();
	outSpelled.clear();
	InterfacePtr<IActionManager> am;
	InterfacePtr<IShortcutManager> sm;
	Utils<IShortcutUtils> utils;
	if (!Managers(am, sm) || !utils)
		return;
	const ActionID id(actionID);
	for (int32 i = 0; i < sm->GetNumShortcutsForAction(id); ++i)
	{
		PMString context;
		VirtualKey key;
		int16 mods = 0;
		sm->GetNthShortcutForAction(id, i, &context, &key, &mods);
		if ((mods & kMacControl) != 0)
			continue;		// the Mac's Control: no Windows key stands for it
		const uint32 vk = WindowsKeyOf(key);
		if (vk == 0)
			continue;
		const uint32 windowsMods = (((mods & kControl) != 0) ? MOD_CONTROL : 0) | (((mods & kShift) != 0) ? MOD_SHIFT : 0)
								 | (((mods & kOption) != 0) ? MOD_ALT : 0);
		bool seen = false;		// one key given in several contexts is one hot key
		for (size_t k = 0; k < outKeys.size() && !seen; ++k)
			seen = outKeys[k].first == vk && outKeys[k].second == windowsMods;
		if (seen)
			continue;
		outKeys.push_back(std::make_pair(vk, windowsMods));
		outSpelled.push_back(Spelled(utils, key, mods));
	}
}

// End, KIDMCPUIShortcuts.cpp.
