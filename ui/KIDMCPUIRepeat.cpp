//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign UI (KIDMCPUI) - the person's recent actions, for scripts (app.kesRecentActions). See KIDMCPUIRepeat.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IActionManager.h"			// GetNumActions / GetNthAction / AddAction(kPostNotify) / RemoveAction / UpdateActionStates / PerformAction
#include "IActionComponent.h"		// the component that owns an action - a script's (IsScriptAction)
#include "ActionStateList.h"		// Adobe's own IActionStateList (KIDMCPUIAction.cpp says why not one of ours)
#include "IActiveContext.h"
#include "IApplication.h"
#include "ICallbackTimer.h"
#include "ICmdHistory.h"			// the front document's undo history - before and after an action (ReadSeal)
#include "ICommandProcessor.h"		// its owner, the session's command processor
#include "IConcreteSelection.h"		// the layout CSB behind the hit-test suite
#include "K2Vector.h"				// (IConditionTagSuite.h takes K2Vector and UIDList as known)
#include "UIDList.h"
#include "IConditionTag.h"			// (2026-11-17) a condition's name - the same condition in every document is the one of that name
#include "IConditionTagList.h"		// ...found by it (FindByName)
#include "IConditionTagSuite.h"		// ...and applied again, as the Conditional Text panel applies one
#include "IDataBase.h"
#include "IDocument.h"
#include "IDocumentList.h"			// the open documents - IApplication's (ISession's is internal)
#include "IIdleTask.h"				// kEndOfTime - what a timer's callback returns
#include "IIdleTaskMgr.h"			// AtTheTop - a menu open, a drag, a modal dialog in the event loop's state
#include "IProgressBarManager.h"	// AtTheTop - a progress bar's task (an export in the middle of its pages)
#include "ILayoutHitTestSuite.h"	// the door from the selection manager to the layout selection
#include "ILayoutTarget.h"			// GetUIDList - the selected page items
#include "IObjectStylesFacade.h"	// ApplyObjectStyleToUIDList - an object style applied again
#include "IObserver.h"				// the session's observer of the model half's message
#include "ISubject.h"
#include "IScriptUtils.h"			// IsScriptActive - a script's action, not the person's
#include "ISelectionManager.h"		// SelectionExists
#include "ISelectionUtils.h"
#include "ISession.h"
#include "IStyleGroupHierarchy.h"	// a style's full path, and that it is still one (all five kinds - IStyleInfo is not on an object style)
#include "IStyleGroupManager.h"		// FindByName - the same style in another document
#include "ITextAttributeSuite.h"	// ApplyStyle - a paragraph or character style applied again
#include "ICellStyleSuite.h"		// ApplyCellStyle
#include "ITableStyleSuite.h"		// ApplyTableStyle
#include "IWorkspace.h"

// General includes:
#include "ActionDefs.h"				// kPostNotify, kPreNotify
#include "K2Vector.h"
#include "ScriptPanelID.h"			// kScriptPanelActionComponentBoss - a script of the Scripts panel is an action (IsScriptAction)
#include "LinksUIID.h"				// the Links properties panel's four actions - refused
#include "PMString.h"
#include "WideString.h"				// a condition's name
#include "ShuksanID.h"				// kUndoActionID / kRedoActionID, kCallbackTimerBoss / IID_ICALLBACKTIMER
#include "TextEditorActionID.h"		// kClearAllOverridesActionID and its two - a clear of the text's overrides done again
#include "TablesUIID.h"				// kTableSelectionBoss
#include "TextID.h"					// IID_IPARASTYLEGROUPMANAGER / IID_ICHARSTYLEGROUPMANAGER
#include "GenericID.h"				// IID_IOBJECTSTYLEGROUPMANAGER
#include "TablesID.h"				// IID_ITABLESTYLEGROUPMANAGER / IID_ICELLSTYLEGROUPMANAGER
#include "Utils.h"

// Project includes:
#include "IKIDMCPRepeatControl.h"	// the model half: the kept switch, the tool call, the style a person applied
#include "KIDMCPBoundaryID.h"		// kKIDMCPPrefixNumber - the model half's band
#include "KIDMCPDiag.h"				// KIDMCP_DIAG_LOG - a test build's trace of what each post-notification carried
#include "KIDMCPUIID.h"
#include "KIDMCPUIRepeat.h"
#include "IKIDMCPUiReader.h"		// KIDMCPRecentAction - a row of app.kesRecentActions (Recent)
#include "KIDMCPUIRepeatRules.h"
#include "KIDMCPUIShortcuts.h"		// ActionShortcuts - a recorded action's shortcut (KeysOf)

#include <chrono>
#include <cstdint>
#include <deque>
#include <sstream>
#include <string>
#include <vector>

namespace
{
using KIDMCPUIRepeatRules::Record;

/** One action the watch heard, and what was made of it - KIDMCP's inspect_ui heard=true lists the last of them (2026-11-17,
	the re-check: "why was this not remembered?" had no answer short of a test build's trace). */
struct HeardAction
{
	std::int32_t	fId;
	std::string		fName;
	bool			fWidget;
	bool			fMouse;
	KIDMCPUIRepeatRules::Verdict fVerdict;
};
const size_t kHeardKept = 40;

bool					gOn = false;			///< the actions watched - app.kesWatchActions, as this half applied it
bool					gShutDown = false;		///< the UI half is going: nothing is booked, nothing is added
bool					gClosing = false;		///< the palettes are closing (PalettesClosing): nothing is watched
bool					gAttached = false;		///< the session's observer of the model half's message is attached
std::vector<Record>		gRecent;				///< newest first, KIDMCPUIRepeat::kSlots at most
std::vector<std::int32_t>	gNumbers;			///< (2026-12-13) each record's number, as of the last Renumber (app.kesRecentActions)
std::vector<Record>		gNumbered;				///< ...and gRecent as it was then: a record still on it keeps its number
std::int32_t			gNextNumber = 0;		///< the last number given (1 the first)
std::string				gToldList;				///< the list as the model half was last told of it (Settle)
std::vector<KIDMCPUIRepeatRules::Before>	gBefores;	///< (2026-11-17) the undo history read at each pre-notification, until its post
std::deque<HeardAction>	gHeard;				///< newest first, kHeardKept at most
std::vector<ActionID>	gWatched;				///< every action given kKIDMCPUIRepeatWatchBoss as its kPostNotify
int32					gNotWatched = 0;		///< left unwatched by the last WatchAll: typing and moving about
int32					gScriptsNotWatched = 0;	///< (2026-12-13) ...and the scripts of the Scripts panel and menu (IsScriptAction)
int32					gWatchMs = 0;
uint32					gStyleSeqSeen = 0;		///< the model half's StyleSeq last taken in
ICallbackTimer*			gTimer = nil;			///< the list settled, kQuietMs after the last record (Rebuild)
ICallbackTimer*			gApplyTimer = nil;		///< the switch turned: the watch changed at the next idle (Turn)
ICallbackTimer*			gCommitTimer = nil;		///< a clear of the text's overrides held to the next idle (NoteTextCleared)
KIDMCPUIRepeatRules::PendingClear gPendingClear;	///< what that clear took off, until then
uint32					gClearSeqSeen = 0;		///< the model half's ClearSeq last taken in

/** The list is settled once the actions have been quiet this long - a key held down (an arrow, a zoom) does not settle it at
	every repeat. */
const uint32 kQuietMs = 300;

/** Asked again this much later when InDesign is not at the top of its event loop (AtTheTop). */
const uint32 kLaterMs = 500;

/** Is InDesign at the top of its event loop - no menu open, no mouse tracking (a drag), no modal dialog, no progress bar's task?
	THE REASON (2026-11-17, the re-check): a timer's callback is an idle task, and idle comes inside those loops too (memory
	icallbacktimer) - a menu-bar column taken off and put back under a menu the person has open, or the watch added to every action
	under a dialog an action has open, is not wanted there. The same four as KIDMCPCommandEvents' AtTheTop, for its dispatch. */
bool AtTheTop()
{
	ISession* const session = GetExecutionContextSession();
	if (session == nil)
		return false;
	InterfacePtr<IIdleTaskMgr> idle(session, UseDefaultIID());
	if (idle != nil && (idle->GetApplicationState()
			& (IIdleTaskMgr::kModalDialogUp | IIdleTaskMgr::kMenuUp | IIdleTaskMgr::kMouseTracking)) != 0)
		return false;
	// Windows' menu mode too - a right-click menu, the menu bar's (KIDMCPUIMenuBar::MenuIsOpen asks the same; it is not in every
	// edition).
	GUITHREADINFO gti;
	::ZeroMemory(&gti, sizeof(gti));
	gti.cbSize = sizeof(gti);
	if (::GetGUIThreadInfo(::GetCurrentThreadId(), &gti) != FALSE
		&& (gti.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE | GUI_SYSTEMMENUMODE)) != 0)
		return false;
	InterfacePtr<IApplication> application(session->QueryApplication());
	InterfacePtr<IProgressBarManager> bars(application, UseDefaultIID());
	return bars == nil || bars->GetNumTaskSets() == 0;
}

IKIDMCPRepeatControl* QueryControl()
{
	InterfacePtr<IKIDMCPRepeatControl> control(CreateObject2<IKIDMCPRepeatControl>(kKIDMCPRepeatControlBoss));
	if (control == nil)
		return nil;
	control->AddRef();
	return control;
}

IActionManager* QueryActionManager()
{
	ISession* const session = GetExecutionContextSession();
	InterfacePtr<const IApplication> app(session != nil ? session->QueryApplication() : nil);
	return (app != nil) ? app->QueryActionManager() : nil;
}

IActiveContext* ActiveContext()
{
	ISession* const session = GetExecutionContextSession();
	return (session != nil) ? session->GetActiveContext() : nil;
}

/** Is a script running now - its actions are not the person's (IScriptUtils::IsScriptActive)? */
bool ScriptRunning()
{
	Utils<IScriptUtils> scripts;
	return scripts && scripts->IsScriptActive();
}

std::int32_t Number(const ActionID& id)
{
	return static_cast<std::int32_t>(id.Get());
}

/** Is it a script's own action - a script of the Scripts panel (each is an action with a negative id, kept by
	kScriptPanelActionComponentBoss) or of the Scripts menu (kScriptMenuActionComponentBoss)? A script run by its shortcut is
	not the person's action to do again, and a script that repeats the last action would repeat itself (measured 2026-12-13,
	a probe: of 3,111 actions the 88 negative ids were these two's, 85 and 3). */
bool IsScriptAction(IActionManager* mgr, const ActionID& id)
{
	if (Number(id) >= 0)
		return false;
	InterfacePtr<IActionComponent> component(mgr->QueryActionComponent(id));
	const ClassID owner = (component != nil) ? ::GetClass(component) : kInvalidClass;
	return owner == kScriptPanelActionComponentBoss || owner == kScriptMenuActionComponentBoss;
}

const std::int32_t kOwnLo = static_cast<std::int32_t>(kKIDMCPUIPrefixNumber);
const std::int32_t kOwnHi = static_cast<std::int32_t>(kKIDMCPUIPrefixNumber) + 0xFF;
const std::int32_t kModelLo = static_cast<std::int32_t>(kKIDMCPPrefixNumber);
const std::int32_t kModelHi = static_cast<std::int32_t>(kKIDMCPPrefixNumber) + 0xFF;

/** Never recorded: undo and redo (InDesign's own keys do them, and "again" of an undo is a second undo), and the Links properties
	panel's four, which take their target from that panel and run without checking it. */
const std::vector<std::int32_t>& Refused()
{
	static const std::vector<std::int32_t> kRefused =
	{
		static_cast<std::int32_t>(kUndoActionID),
		static_cast<std::int32_t>(kRedoActionID),
		static_cast<std::int32_t>(kRelinkAssetFromPropsPanelActionID),
		static_cast<std::int32_t>(kUpdateLinkFromPropsPanelActionID),
		static_cast<std::int32_t>(kUnlinkFromPropPanelActionID),
		static_cast<std::int32_t>(kLinksUIRelinkToCCACAssetActionID),
	};
	return kRefused;
}

/** A panel's own items recorded when chosen FROM THE PANEL (its menu, with the panel as the widget) - the ones a person uses
	most, not every one (2026-11-17). EACH ONE WAS DONE AGAIN WITHOUT ITS
	PANEL (PerformAction with no widget - what Repeat Last Action does) AND DID WHAT ITS PANEL DOES, measured 2026-11-17 on
	InDesign 21.0.2: the four Clear Overrides took the overrides off (paragraph, object, table, cell), the five Break Link to Style
	left the formatting and took the style off (paragraph, character, object), Override All Parent Page Items and Remove All Local
	Overrides made and took back the overrides, Duplicate Spread added a spread, Duplicate Layer the layer chosen in the panel (and
	Layers' right-click one, the same case of its DoAction - added 2026-11-18), Clear Transformations took the rotation off, the
	Character panel's five set their style - and greyed with nothing to act on (Redefine Scaling as 100% with nothing scaled).
	Every other panel item is left out: one may take its target from the panel that fired it.
	A PANEL'S BUTTON IS NOT HEARD AT ALL: the Paragraph Styles panel's Clear Overrides
	button runs its commands (kClearTextAttrCmdBoss) with no action (measured 2026-11-17). InDesign 21's ids
	(a test program). */
const std::vector<std::int32_t>& AllowedFromPanel()
{
	static const std::vector<std::int32_t> kAllowed =
	{
		8498,			// Paragraph Styles > Clear Overrides
		8500, 8540,		// Paragraph Styles > Break Link to Style (the panel's two - its menu's and its right-click's)
		8501, 8547,		// Character Styles > Break Link to Style (the same two)
		113166,			// Object Styles > Break Link to Style
		113172,			// Object Styles > Clear Overrides
		113183,			// Object Styles > Clear Attributes Not Defined by Style
		132106,			// Table Styles > Clear Overrides
		132128,			// Cell Styles > Clear Overrides
		132179,			// Cell Styles > Clear Attributes Not Defined by Style
		6164,			// Pages > Override All Parent Page Items
		6155,			// Pages > Remove All Local Overrides
		6149, 6219,		// Pages > Duplicate Spread (the panel menu's two)
		18454, 18460,	// Layers > Duplicate Layer (2026-11-18 - the panel menu's and its right-click's: one case of LayerPanelMenuComponent.cpp's
						//  DoAction and of its grey, the layers or page items chosen in the panel; done with no widget it duplicated the
						//  layer chosen - measured 11-17. Greyed while the Layers panel is not there: its DoAction asks no such question)
		118851,			// Transform > Clear Transformations
		118852,			// Transform > Redefine Scaling as 100%
		119612,			// Character > Underline
		119614,			// Character > Small Caps
		119616,			// Character > Superscript
		119617,			// Character > Subscript
		119618,			// Character > Strikethrough
	};
	return kAllowed;
}

/** The action's area as InDesign keeps it - the key, untranslated (what ActionDefs.h's k...ActionArea strings are). */
std::string RawArea(IActionManager* mgr, const ActionID& id)
{
	PMString area = mgr->GetActionArea(id);
	area.SetTranslatable(kFalse);
	return area.GetUTF8String();
}

/** Is something selected in the front view now (the active context's selection - any kind)? */
bool SelectionNow()
{
	Utils<ISelectionUtils> utils;
	if (!utils)
		return false;
	InterfacePtr<ISelectionManager> selection(utils->QueryActiveSelection());
	return selection != nil && selection->SelectionExists(kInvalidClass, ISelectionManager::kAnySelection);
}

/** The front document's undo history now - KIDMCPHistorySeal's reading (the model half's; read here as it reads it: ICmdHistory
	on the session's command processor, the document as its target) - or an empty seal with no document. */
KIDMCPUIRepeatRules::HistorySeal ReadSeal()
{
	KIDMCPUIRepeatRules::HistorySeal seal;
	IActiveContext* const ac = ActiveContext();
	IDocument* const doc = (ac != nil) ? ac->GetContextDocument() : nil;
	ISession* const session = GetExecutionContextSession();
	if (doc == nil || session == nil)
		return seal;
	InterfacePtr<ICommandProcessor> processor(session->QueryCommandProcessor());
	InterfacePtr<ICmdHistory> history(processor, UseDefaultIID());
	if (history == nil)
		return seal;
	const UIDRef target = ::GetUIDRef(doc);
	seal.fDoc = reinterpret_cast<std::uintptr_t>(::GetDataBase(doc));
	seal.fUndo = history->GetUndoStepCount(target);
	seal.fRedo = history->GetRedoStepCount(target);
	if (seal.fUndo > 0)
	{
		PMString name;
		history->GetNthUndoStepName(&name, 0, target);
		name.SetTranslatable(kFalse);		// compared, never shown
		seal.fTop = name.GetUTF8String();
	}
	return seal;
}

/** An action's words as its menu item shows them: the registered name translated (Translate before SetTranslatable(kFalse) -
	the other way round does nothing, PMString.h), then the accelerator and a closing "..." taken out. */
std::string ActionWords(IActionManager* mgr, const ActionID& id)
{
	PMString name = mgr->GetActionName(id);
	name.Translate();
	name.SetTranslatable(kFalse);
	return KIDMCPUIRepeatRules::CleanName(name.GetUTF8String());
}

//----------------------------------------------------------------------------------------
// The watch
//----------------------------------------------------------------------------------------

void Unwatch()
{
	if (gWatched.empty())
		return;
	InterfacePtr<IActionManager> mgr(QueryActionManager());
	if (mgr != nil)
		for (size_t i = 0; i < gWatched.size(); ++i)
		{
			mgr->RemoveAction(gWatched[i], kPostNotify, kKIDMCPUIRepeatWatchBoss);
			mgr->RemoveAction(gWatched[i], kPreNotify, kKIDMCPUIRepeatPreWatchBoss);
		}
	gWatched.clear();
	gBefores.clear();
}

/** Every action InDesign knows now, given this plug-in's component as its kPostNotify. Taken back first, so a second call
	never gives an action two (one press would be recorded twice). This plug-in's own bands and the mined ids are left out:
	nothing of them is recorded (KIDMCPUIRepeatRules::Judge), so nothing needs to hear them - and so is typing and moving about
	(2026-11-17, the re-check: Return and Backspace were recorded, and a watch on every keystroke costs while a person types). */
void WatchAll()
{
	Unwatch();
	InterfacePtr<IActionManager> mgr(QueryActionManager());
	if (mgr == nil)
		return;
	const std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
	const int32 count = mgr->GetNumActions();
	// The ids first, then the additions: what AddAction does to GetNthAction's order is not written anywhere.
	std::vector<ActionID> ids;
	ids.reserve(count > 0 ? static_cast<size_t>(count) : 0);
	for (int32 i = 0; i < count; ++i)
		ids.push_back(mgr->GetNthAction(i));
	gWatched.reserve(ids.size());
	gNotWatched = 0;
	gScriptsNotWatched = 0;
	for (size_t i = 0; i < ids.size(); ++i)
	{
		const std::int32_t n = Number(ids[i]);
		// (2026-12-17) Nor the rest of the seven's plug-in: a recorded action's state is read to grey it and before doing it again.
		if (KIDMCPUIRepeat::IsMinedForState(mgr, n) || (n >= kOwnLo && n <= kOwnHi) || (n >= kModelLo && n <= kModelHi))
			continue;
		// (2026-12-13) A script of the Scripts panel or menu: never recorded (IsScriptAction), so never listened to.
		if (IsScriptAction(mgr, ids[i]))
		{
			++gScriptsNotWatched;
			continue;
		}
		if (KIDMCPUIRepeatRules::IsTypingOrMovingAbout(n, RawArea(mgr, ids[i])))
		{
			++gNotWatched;
			continue;
		}
		// NOT QUIT: its own DoAction may take the palettes down (PalettesClosing takes every watch back) while the action manager
		//  is still performing it - and "again" of a quit is nothing anyone repeats.
		if (n == static_cast<std::int32_t>(kQuitActionID))
			continue;
		mgr->AddAction(kKIDMCPUIRepeatWatchBoss, ids[i], PMString(), PMString(), kPostNotify, 0, kInvalidInterfaceID, kFalse);
		// (2026-11-17) and before it: the undo history read then tells an edit from a save, a copy, a window opened
		mgr->AddAction(kKIDMCPUIRepeatPreWatchBoss, ids[i], PMString(), PMString(), kPreNotify, 0, kInvalidInterfaceID, kFalse);
		gWatched.push_back(ids[i]);
	}
	gWatchMs = static_cast<int32>(std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - began).count());
	KIDMCP_DIAG_LOG("REPEAT watch %d of %d actions in %d ms (%d typing or moving about left alone)", static_cast<int>(gWatched.size()),
		static_cast<int>(count), static_cast<int>(gWatchMs), static_cast<int>(gNotWatched));
}

//----------------------------------------------------------------------------------------
// The column
//----------------------------------------------------------------------------------------

/** The open document whose database is at db's address, or nil - db itself is never followed (it may have closed). */
IDataBase* OpenDatabase(std::uintptr_t db)
{
	ISession* const session = GetExecutionContextSession();
	InterfacePtr<const IApplication> app(session != nil ? session->QueryApplication() : nil);
	InterfacePtr<IDocumentList> docs(app != nil ? app->QueryDocumentList() : nil);
	if (docs == nil)
		return nil;
	for (int32 i = 0; i < docs->GetDocCount(); ++i)
	{
		IDocument* const doc = docs->GetNthDoc(i);
		IDataBase* const its = (doc != nil) ? ::GetDataBase(doc) : nil;
		if (its != nil && reinterpret_cast<std::uintptr_t>(its) == db)
			return its;
	}
	return nil;
}

/** A style kind's manager in a document's workspace (0 paragraph ... 4 cell - IKIDMCPRepeatControl::LastStyle). */
PMIID ManagerOf(int32 kind)
{
	switch (kind)
	{
		case 0: return IID_IPARASTYLEGROUPMANAGER;
		case 1: return IID_ICHARSTYLEGROUPMANAGER;
		case 2: return IID_IOBJECTSTYLEGROUPMANAGER;
		case 3: return IID_ITABLESTYLEGROUPMANAGER;
		case 4: return IID_ICELLSTYLEGROUPMANAGER;
		default: return kInvalidInterfaceID;
	}
}

/** Is uid a style in db (not a group, not the hierarchy's root)? Its full path then - untranslated (key: the same style in
	every document) and as a person reads it (shown). IStyleGroupHierarchy, NOT IStyleInfo: an object style has no IStyleInfo
	(only IObjectStyleInfo - measured 2026-11-17, a probe), and the first version, which named
	styles by IStyleInfo, threw every object style away unnamed; all five kinds carry IStyleGroupHierarchy. */
bool StylePath(IDataBase* db, UID uid, std::string& key, std::string& shown)
{
	if (db == nil || uid == kInvalidUID || !db->IsValidUID(uid))	// a style removed leaves its UID invalid - not one to instantiate
		return false;
	InterfacePtr<IStyleGroupHierarchy> node(db, uid, UseDefaultIID());
	if (node == nil || node->GetHierarchyType() != IStyleGroupHierarchy::kHierarchyTypeStyle)
		return false;
	PMString raw = node->GetFullPath(kFalse);
	raw.SetTranslatable(kFalse);
	PMString seen = node->GetFullPath(kTrue);
	seen.SetTranslatable(kFalse);
	key = raw.GetUTF8String();
	shown = KIDMCPUIRepeatRules::ShownPath(seen.GetUTF8String());
	return !key.empty();
}

/** (2026-11-17) A record of a condition applied to text - kinds 5 (added to the text's) and 6 (alone) - rather than a style. */
bool IsCondition(int32 kind)
{
	return kind == 5 || kind == 6;
}

/** (2026-11-17) Is uid a condition in db? Its name then, key and shown alike: a condition has no group, and the same condition
	in another document is the one of the same name (IConditionTagList::FindByName - FindCondition). */
bool ConditionPath(IDataBase* db, UID uid, std::string& key, std::string& shown)
{
	if (db == nil || uid == kInvalidUID || !db->IsValidUID(uid))
		return false;
	InterfacePtr<IConditionTag> tag(db, uid, UseDefaultIID());
	if (tag == nil)
		return false;
	PMString name(tag->GetName());
	name.SetTranslatable(kFalse);
	key = name.GetUTF8String();
	shown = key;
	return !key.empty();
}

/** A style's or a condition's names, by the record's kind (StylePath, ConditionPath). */
bool ThingPath(IDataBase* db, UID uid, int32 kind, std::string& key, std::string& shown)
{
	return IsCondition(kind) ? ConditionPath(db, uid, key, shown) : StylePath(db, uid, key, shown);
}

/** (2026-11-17) The condition of this name in doc - its workspace's list (IConditionTagList, on kDocWorkspaceBoss) - or
	kInvalidUID. */
UID FindCondition(IDocument* doc, const std::string& key)
{
	IDataBase* const db = (doc != nil) ? ::GetDataBase(doc) : nil;
	if (db == nil || key.empty())
		return kInvalidUID;
	InterfacePtr<IConditionTagList> list(doc->GetDocWorkSpace(), UseDefaultIID());
	if (list == nil)
		return kInvalidUID;
	PMString name;
	name.SetUTF8String(key);
	name.SetTranslatable(kFalse);
	const UID found = list->FindByName(WideString(name));
	std::string k, s;
	return (found != kInvalidUID && ConditionPath(db, found, k, s) && k == key) ? found : kInvalidUID;
}

/** The style of this kind and full path in doc, or kInvalidUID: IStyleGroupManager::FindByName, an EXACT match that is a style
	(a group of the name answers kNameMatchesStyleGroup - measured 2026-11-17). A condition's kind: the condition of that name. */
UID FindStyle(IDocument* doc, int32 kind, const std::string& key)
{
	if (IsCondition(kind))
		return FindCondition(doc, key);
	if (doc == nil || key.empty())
		return kInvalidUID;
	InterfacePtr<IStyleGroupManager> mgr(doc->GetDocWorkSpace(), ManagerOf(kind));
	if (mgr == nil)
		return kInvalidUID;
	PMString path;
	path.SetUTF8String(key);
	path.SetTranslatable(kFalse);
	IStyleGroupManager::StyleNameMatch how = IStyleGroupManager::kUniqueName;
	const UID found = mgr->FindByName(path, &how);
	if (found == kInvalidUID || how != IStyleGroupManager::kExactNameMatch)
		return kInvalidUID;
	std::string k, s;
	return StylePath(::GetDataBase(doc), found, k, s) ? found : kInvalidUID;
}

/** Is a style of this kind and full path in any open document? */
bool InAnyOpenDocument(int32 kind, const std::string& key)
{
	ISession* const session = GetExecutionContextSession();
	InterfacePtr<const IApplication> app(session != nil ? session->QueryApplication() : nil);
	InterfacePtr<IDocumentList> docs(app != nil ? app->QueryDocumentList() : nil);
	if (docs == nil)
		return false;
	for (int32 i = 0; i < docs->GetDocCount(); ++i)
		if (FindStyle(docs->GetNthDoc(i), kind, key) != kInvalidUID)
			return true;
	return false;
}

/** The style r names in the front document: its own UID when the record is that document's, else the style of the same kind
	and full path there (the same style in another document is the same kind, group and name - 2026-11-17), or
	kInvalidUID when the front document has none. */
UID StyleInFront(const Record& r, IDocument*& front)
{
	IActiveContext* const ac = ActiveContext();
	front = (ac != nil) ? ac->GetContextDocument() : nil;
	IDataBase* const db = (front != nil) ? ::GetDataBase(front) : nil;
	if (db == nil)
		return kInvalidUID;
	if (r.fDb != 0 && reinterpret_cast<std::uintptr_t>(db) == r.fDb)
	{
		std::string k, s;
		if (ThingPath(db, UID(r.fStyleUid), r.fStyleKind, k, s))
			return UID(r.fStyleUid);
	}
	return FindStyle(front, r.fStyleKind, r.fStyleKey);
}

void Book(uint32 msecs);		// the list settled (below)

/** Is the action enabled now - its own plug-in's answer (UpdateActionStates), the question AgainAction asks before it fires:
	PerformAction runs a greyed action through to DoAction (measured twice), and grey is its own plug-in
	saying "not now". A mined id's state is never read. */
bool ActionEnabledNow(std::int32_t n)
{
	if (KIDMCPUIRepeatRules::IsMinedAction(n))
		return false;
	InterfacePtr<IActionManager> mgr(QueryActionManager());
	IActiveContext* const ac = ActiveContext();
	if (mgr == nil || ac == nil || KIDMCPUIRepeat::IsMinedForState(mgr, n))
		return false;
	const ActionID id(n);
	if (!mgr->IsValidAction(id))
		return false;
	ActionStateList list;
	list.AddActionID(id);
	mgr->UpdateActionStates(ac, &list);
	return (list.GetNthActionState(0) & kEnabledAction) != 0;
}

/** The selected page items - the layout selection's (KIDMCPRevert.cpp's route: the hit-test suite's concrete selection; the
	selection manager's own ILayoutTarget is nil by design). Empty when the selection is not a layout one. */
UIDList SelectedItems(ISelectionUtils* utils, ISelectionManager* selection)
{
	InterfacePtr<ILayoutHitTestSuite> hit(utils->QueryLayoutHitTestSuite(selection));
	InterfacePtr<IConcreteSelection> concrete(hit, UseDefaultIID());
	InterfacePtr<ILayoutTarget> target(concrete, UseDefaultIID());
	if (target == nil)
		return UIDList();		// only read for its Length - nothing is appended to it
	return target->GetUIDList(kStripStandoffs);
}

/** Does the selection take a style of this kind now - what AgainStyle asks before it applies one, and DoableNow before its item
	is shown enabled. ONLY ON A SELECTION: with nothing selected the suites set the document's default style instead
	(ICellStyleSuite.h says so of cells; the paragraph styles panel does the same), which is not "again". Then the suite the style
	panels use says whether it can apply one there (text styles on text or a text frame; an object style on page items; a cell
	style on cells only - without them the suite sets the default cell style). */
bool SelectionTakesStyle(std::int32_t styleKind)
{
	Utils<ISelectionUtils> utils;
	if (!utils)
		return false;
	InterfacePtr<ISelectionManager> selection(utils->QueryActiveSelection());
	if (selection == nil || !selection->SelectionExists(kInvalidClass, ISelectionManager::kAnySelection))
		return false;
	switch (styleKind)
	{
		case 0:		// paragraph
		case 1:		// character
		{
			InterfacePtr<ITextAttributeSuite> suite(static_cast<ITextAttributeSuite*>(utils->QuerySuite(ITextAttributeSuite::kDefaultIID, selection)));
			return suite != nil && suite->CanApplyAttributes();
		}
		case 2:		// object
			return SelectedItems(utils, selection).Length() > 0;
		case 3:		// table
		{
			InterfacePtr<ITableStyleSuite> suite(static_cast<ITableStyleSuite*>(utils->QuerySuite(ITableStyleSuite::kDefaultIID, selection)));
			return suite != nil && suite->CanApplyTableStyle();
		}
		case 4:		// cell
		{
			if (!selection->SelectionExists(kTableSelectionBoss, ISelectionManager::kAnySelection))
				return false;
			InterfacePtr<ICellStyleSuite> suite(static_cast<ICellStyleSuite*>(utils->QuerySuite(ICellStyleSuite::kDefaultIID, selection)));
			return suite != nil && suite->CanApplyCellStyle();
		}
		case 5:		// (2026-11-17) a condition, added to the text's
		case 6:		// ...or alone
		{
			InterfacePtr<IConditionTagSuite> suite(static_cast<IConditionTagSuite*>(utils->QuerySuite(IConditionTagSuite::kDefaultIID, selection)));
			return suite != nil && suite->CanApplyConditionTags();
		}
		default:
			return false;
	}
}

/** Can r be done in the front document now? (2026-11-17) The questions pressing it asks, asked when its menu opens (InDesign asks a menu's actions their state then - no
	observer of the selection is needed): an action when it is enabled now and, done on a selection, there is one (AgainAction);
	a style while the front document has it and the selection takes it (AgainStyle) - else its item is greyed, not left to do
	nothing when pressed. */
bool DoableNow(const Record& r, bool mayBook = true)
{
	if (r.fKind == 0)
		return KIDMCPUIRepeatRules::MayDoAgain(r, SelectionNow()) && ActionEnabledNow(r.fActionId);
	IDocument* front = nil;
	if (StyleInFront(r, front) != kInvalidUID)
		return SelectionTakesStyle(r.fStyleKind);
	// No open document has it any more (the style removed, its documents closed): the rows are tidied at the next rebuild -
	// booked here, where it is seen greyed (not from the rebuild itself, which has just tidied). Not when another document has
	// it: that would rebuild at every look.
	if (mayBook && !r.fStyleKey.empty() && !InAnyOpenDocument(r.fStyleKind, r.fStyleKey))
		Book(kQuietMs);
	return false;
}

/** The styles recorded since the last rebuild named - their documents are read here, at idle, never in the command that applied
	them: the full path (the same style in every document) and the item's words. A record whose document has closed or whose
	style is gone there is kept by its name while an open document has that style, and taken out when none has. Then the same
	style recorded in two documents is one (the newest). */
void TidyStyles()
{
	for (std::vector<Record>::iterator it = gRecent.begin(); it != gRecent.end();)
	{
		if (it->fKind != 1)
		{
			++it;
			continue;
		}
		IDataBase* const own = (it->fDb != 0) ? OpenDatabase(it->fDb) : nil;
		std::string key, shown;
		if (own != nil && ThingPath(own, UID(it->fStyleUid), it->fStyleKind, key, shown))
		{
			it->fStyleKey = key;
			it->fName = KIDMCPUIRepeatRules::StyleWords(it->fStyleKind, shown);
			++it;
			continue;
		}
		it->fDb = 0;			// by its name only from here
		it->fStyleUid = 0;
		if (it->fStyleKey.empty() || !InAnyOpenDocument(it->fStyleKind, it->fStyleKey))
		{
			it = gRecent.erase(it);
			continue;
		}
		++it;
	}
	KIDMCPUIRepeatRules::MergeSameStyles(gRecent);
}

/** The shortcut of a recorded action as the Keyboard Shortcuts dialog spells it (KIDMCPUIRepeatRules::ShownShortcut picks one of
	its keys), or empty - a style's is always empty (app.kesRecentActions' fourth). */
std::string KeysOf(const Record& r)
{
	if (r.fKind != 0)
		return std::string();
	std::vector<std::string> contexts, keys;
	if (!KIDMCPUIShortcuts::ActionShortcuts(r.fActionId, contexts, keys))
		return std::string();
	return KIDMCPUIRepeatRules::ShownShortcut(contexts, keys);
}

/** What a record is, in app.kesRecentActions' words (its second). */
const char* KindWords(const Record& r)
{
	if (r.fKind == 0)
		return "action";
	switch (r.fStyleKind)
	{
		case 0:		return "paragraphStyle";
		case 1:		return "characterStyle";
		case 2:		return "objectStyle";
		case 3:		return "tableStyle";
		case 4:		return "cellStyle";
		default:	return "condition";		// 5 added to the text's, 6 with the others taken off (its name says which)
	}
}

/** Are two records the same thing done - KIDMCPUIRepeatRules::Remember's question (rust/kid-repeat's same_thing): the same action,
	or the same kind of style - by its full path when both are named, else by its document and UID. */
bool SameThing(const Record& a, const Record& b)
{
	if (a.fKind != b.fKind)
		return false;
	if (a.fKind == 0)
		return a.fActionId == b.fActionId;
	if (a.fStyleKind != b.fStyleKind)
		return false;
	if (!a.fStyleKey.empty() && !b.fStyleKey.empty())
		return a.fStyleKey == b.fStyleKey;
	return a.fDb == b.fDb && a.fStyleUid == b.fStyleUid;
}

/** Each record of gRecent its number (app.kesRecentActions' fifth): the one it had while it stays on the list - moved to the top
	by a second use or by app.kesRepeatAction - and the next one when it is new (1 the first; none given twice in a session). A
	script reads a number and acts on it later: the list may have moved meanwhile, the number has not. */
void Renumber()
{
	std::vector<std::int32_t> numbers;
	std::vector<bool> taken(gNumbered.size(), false);
	for (size_t i = 0; i < gRecent.size(); ++i)
	{
		std::int32_t number = 0;
		for (size_t j = 0; j < gNumbered.size() && number == 0; ++j)
			if (!taken[j] && SameThing(gRecent[i], gNumbered[j]))
			{
				taken[j] = true;
				number = gNumbers[j];
			}
		numbers.push_back(number != 0 ? number : ++gNextNumber);
	}
	gNumbered = gRecent;
	gNumbers.swap(numbers);
}

/** The list as a script reads it: the styles named and tidied (TidyStyles - their documents read here, never inside a command),
	every record numbered; and the model half told (IKIDMCPRepeatControl::RecentChanged - the application's
	kesAfterRecentActionsChange, once InDesign is free) when what a script reads of it changed: the numbers, kinds and names, in
	order. Whether each can be done now is not part of it - every selection changes it (a script listens to afterSelectionChanged). */
void Settle()
{
	TidyStyles();
	Renumber();
	std::ostringstream o;
	for (size_t i = 0; i < gRecent.size(); ++i)
		o << gNumbers[i] << '\t' << KindWords(gRecent[i]) << '\t' << gRecent[i].fName << '\n';
	const std::string list = o.str();
	if (list == gToldList)
		return;
	gToldList = list;
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	if (control != nil)
		control->RecentChanged();
}

/** The list settled at idle (Book's timer) - kQuietMs after the last record, or at once after a document closed. */
void Rebuild()
{
	if (gShutDown || gClosing)
		return;
	Settle();
}

void StopTimer()
{
	if (gTimer != nil)
	{
		gTimer->StopTimer();
		gTimer->Release();
		gTimer = nil;
	}
}

void Book(uint32 msecs = kQuietMs);

/** RETURNS kEndOfTime, ALWAYS: 0 means "again at once" and froze InDesign once (memory icallbacktimer). */
uint32 Fired(void* /*refPtr*/)
{
	ICallbackTimer* const fired = gTimer;
	gTimer = nil;
	try
	{
		if (AtTheTop())
			Rebuild();
		else
			Book(kLaterMs);		// a menu open, a drag, a dialog, a progress bar: the list is left alone until it is over
	}
	catch (...)
	{
		// Nothing may leave a callback of InDesign's idle loop.
	}
	if (fired != nil)
		fired->Release();		// inside its own callback - the official form (KIDMCPUILogDialog.cpp's Tick)
	return IIdleTask::kEndOfTime;
}

/** The rebuild booked msecs from now (kQuietMs after a record - and from then again at the next one). */
void Book(uint32 msecs)
{
	StopTimer();
	if (gShutDown || gClosing)
		return;		// a timer's callback is a raw pointer into this DLL: none is booked once the UI half is going
	gTimer = static_cast<ICallbackTimer*>(::CreateObject(kCallbackTimerBoss, IID_ICALLBACKTIMER));
	if (gTimer != nil)
		gTimer->StartTimer(Fired, msecs, nil);
}

void StopApplyTimer()
{
	if (gApplyTimer != nil)
	{
		gApplyTimer->StopTimer();
		gApplyTimer->Release();
		gApplyTimer = nil;
	}
}

void Apply(bool on);
void BookApply(uint32 msecs);

/** RETURNS kEndOfTime, ALWAYS (memory icallbacktimer). */
uint32 ApplyFired(void* /*refPtr*/)
{
	ICallbackTimer* const fired = gApplyTimer;
	gApplyTimer = nil;
	try
	{
		if (!gShutDown && !gClosing)
		{
			// NOT WHILE A SCRIPT RUNS (2026-12-13): app.kesWatchActions turned it, and the script may be running inside an
			//  action's DoAction (a script run by its shortcut) - nothing is added to or taken from the action manager under it.
			if (AtTheTop() && !ScriptRunning())
				Apply(gOn);
			else
				BookApply(kLaterMs);	// a script, a menu, a dialog: the watch is set up once it is over
		}
	}
	catch (...)
	{
	}
	if (fired != nil)
		fired->Release();
	return IIdleTask::kEndOfTime;
}

/** The switch's state applied msecs from now (0 = the next idle) - never inside an action's DoAction or a palette's callback. */
void BookApply(uint32 msecs)
{
	StopApplyTimer();
	if (gShutDown || gClosing)
		return;
	gApplyTimer = static_cast<ICallbackTimer*>(::CreateObject(kCallbackTimerBoss, IID_ICALLBACKTIMER));
	if (gApplyTimer != nil)
		gApplyTimer->StartTimer(ApplyFired, msecs, nil);
}

void StopCommitTimer()
{
	if (gCommitTimer != nil)
	{
		gCommitTimer->StopTimer();
		gCommitTimer->Release();
		gCommitTimer = nil;
	}
}

/** The action that does what a held clear did (InDesign's own, a key can be given it - done again as a shortcut does):
	both strands Clear All Overrides, the character's Clear Character Overrides, the paragraph's Clear Paragraph Overrides.
	Each done again without a panel and measured (2026-11-17: the paragraph's left indent and the character's underline). */
ActionID ClearActionFor(int mask)
{
	if (mask == (KIDMCPUIRepeatRules::kClearsParagraph | KIDMCPUIRepeatRules::kClearsCharacter))
		return kClearAllOverridesActionID;
	return (mask == KIDMCPUIRepeatRules::kClearsCharacter) ? kClearCharacterOverridesActionID : kClearParagraphOverridesActionID;
}

/** RETURNS kEndOfTime, ALWAYS (memory icallbacktimer). The held clear recorded - no action's post-notification came first,
	so it was a command of no action (a style panel's Clear Overrides button). */
uint32 CommitFired(void* /*refPtr*/)
{
	ICallbackTimer* const fired = gCommitTimer;
	gCommitTimer = nil;
	try
	{
		const int mask = KIDMCPUIRepeatRules::TakeClear(gPendingClear);
		InterfacePtr<IActionManager> mgr(QueryActionManager());
		if (mask != 0 && mgr != nil && gOn && !gShutDown && !gClosing)
		{
			const ActionID id = ClearActionFor(mask);
			Record r;
			r.fKind = 0;
			r.fActionId = Number(id);
			r.fDb = 0;
			r.fStyleUid = 0;
			r.fStyleKind = 0;
			r.fOnASelection = true;		// a clear of the text's overrides is on its selection - done again only on one
			r.fName = ActionWords(mgr, id);
			HeardAction h;
			h.fId = r.fActionId;
			h.fName = r.fName + " (its commands, with no action - a style panel's button)";
			h.fWidget = false;
			h.fMouse = false;
			h.fVerdict = KIDMCPUIRepeatRules::kRecorded;
			gHeard.push_front(h);
			if (gHeard.size() > kHeardKept)
				gHeard.pop_back();
			KIDMCPUIRepeatRules::Remember(gRecent, r, KIDMCPUIRepeat::kSlots);
			Book(kQuietMs);
		}
	}
	catch (...)
	{
	}
	if (fired != nil)
		fired->Release();
	return IIdleTask::kEndOfTime;
}

/** The held clear looked at the next idle (0 ms) - after the action it belongs to, if any, has told its post-notification. */
void BookCommit()
{
	if (gCommitTimer != nil || gShutDown || gClosing)
		return;
	gCommitTimer = static_cast<ICallbackTimer*>(::CreateObject(kCallbackTimerBoss, IID_ICALLBACKTIMER));
	if (gCommitTimer != nil)
		gCommitTimer->StartTimer(CommitFired, 0, nil);
}

/** On or off as app.kesWatchActions says: the watch, and the recent ones forgotten when off - then the list settled. */
void Apply(bool on)
{
	gOn = on;
	if (on)
	{
		WatchAll();
		InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
		gStyleSeqSeen = (control != nil) ? control->StyleSeq() : 0;		// what was applied while off is not taken in
	}
	else
	{
		StopTimer();
		StopCommitTimer();
		KIDMCPUIRepeatRules::TakeClear(gPendingClear);
		Unwatch();
		gRecent.clear();
		gHeard.clear();
	}
	Rebuild();
}

//----------------------------------------------------------------------------------------
// Again
//----------------------------------------------------------------------------------------

/** An action done again - only while it is enabled: PerformAction runs a greyed action through to DoAction (measured twice),
	and grey is its own plug-in saying "not now". And one done on a selection only on a selection
	(KIDMCPUIRepeatRules::MayDoAgain - with none, a text or object command sets the document's defaults). Done as a shortcut does
	it: no widget, no point - from a panel too (KIDMCPUIRepeatRules::Judge lets in only what runs that way). */
void AgainAction(const Record& r)
{
	if (!KIDMCPUIRepeatRules::MayDoAgain(r, SelectionNow()) || !ActionEnabledNow(r.fActionId))
		return;
	InterfacePtr<IActionManager> mgr(QueryActionManager());
	IActiveContext* const ac = ActiveContext();
	if (mgr == nil || ac == nil)
		return;
	// Done from a script (app.kesRepeatAction): its post-notification comes while the script runs - not recorded again
	// (KIDMCPUIRepeatRules::Judge's kScripts); RepeatNumber moves it to the top itself.
	try
	{
		mgr->PerformAction(ac, ActionID(r.fActionId));
	}
	catch (...)
	{
	}
}

/** A style applied again to the selection, through the suite the style panels use - the front document's style of that kind
	and full path (its own when the record is that document's), and only where SelectionTakesStyle says the selection takes it
	(the question its item's grey asks - DoableNow). */
void AgainStyle(const Record& r)
{
	IDocument* front = nil;
	const UID uid = StyleInFront(r, front);
	if (uid == kInvalidUID || !SelectionTakesStyle(r.fStyleKind))
		return;
	const UIDRef style(::GetDataBase(front), uid);
	Utils<ISelectionUtils> utils;
	if (!utils)
		return;
	InterfacePtr<ISelectionManager> selection(utils->QueryActiveSelection());
	if (selection == nil)
		return;
	switch (r.fStyleKind)
	{
		case 0:		// paragraph
		case 1:		// character
		{
			InterfacePtr<ITextAttributeSuite> suite(static_cast<ITextAttributeSuite*>(utils->QuerySuite(ITextAttributeSuite::kDefaultIID, selection)));
			if (suite != nil)
				suite->ApplyStyle(style.GetUID());
			break;
		}
		case 2:		// object
		{
			const UIDList items = SelectedItems(utils, selection);
			Utils<Facade::IObjectStylesFacade> styles;
			InterfacePtr<IWorkspace> ws(front->GetDocWorkSpace(), UseDefaultIID());
			if (items.Length() > 0 && styles && ws != nil)
			{
				K2Vector<ClassID> none;		// a plain click's apply: no category's overrides cleared (another plug-in's ApplyObjectStyle)
				styles->ApplyObjectStyleToUIDList(items, ws, style.GetUID(), none, kFalse);
			}
			break;
		}
		case 3:		// table
		{
			InterfacePtr<ITableStyleSuite> suite(static_cast<ITableStyleSuite*>(utils->QuerySuite(ITableStyleSuite::kDefaultIID, selection)));
			if (suite != nil)
				suite->ApplyTableStyle(style);
			break;
		}
		case 4:		// cell
		{
			InterfacePtr<ICellStyleSuite> suite(static_cast<ICellStyleSuite*>(utils->QuerySuite(ICellStyleSuite::kDefaultIID, selection)));
			if (suite != nil)
				suite->ApplyCellStyle(style);
			break;
		}
		case 5:		// (2026-11-17) a condition - the Conditional Text panel's own call (ConditionTagTVNodeEH.cpp): added to the text's,
		case 6:		//  or with the others removed, as the Alt+click was
		{
			InterfacePtr<IConditionTagSuite> suite(static_cast<IConditionTagSuite*>(utils->QuerySuite(IConditionTagSuite::kDefaultIID, selection)));
			if (suite != nil)
			{
				K2Vector<UID> tags;
				tags.push_back(style.GetUID());
				suite->ApplyConditionTags(tags, (r.fStyleKind == 6) ? kTrue : kFalse);
			}
			break;
		}
		default:
			break;
	}
}

void Again(Record r)	// a copy: doing it can record it again, which moves gRecent's items
{
	if (r.fKind == 0)
		AgainAction(r);
	else
		AgainStyle(r);
}

/** The heard listing's line for one action. */
std::string HeardLine(const HeardAction& h)
{
	std::ostringstream o;
	o << h.fId << "\t" << (h.fName.empty() ? std::string("(no name)") : h.fName) << "\t"
	  << (h.fWidget ? "a panel" : "the menu bar or a key") << (h.fMouse ? ", at the pointer" : "") << "\t"
	  << KIDMCPUIRepeatRules::VerdictWords(h.fVerdict);
	return o.str();
}
}	// anonymous namespace

//========================================================================================

/** WHETHER READING THIS ACTION'S STATE IS TO BE LEFT ALONE: the seven, and EVERY OTHER ACTION OF THE PLUG-IN THAT OWNS
	THEM (2026-12-17). On the English InDesign 21.6.1, inspect_ui action=actions range=0-100000 - the seven skipped - ended
	InDesign at CHARACTER PANEL.APLN, inside the one UpdateActionStates over the band (a tryout session; the record
	is Adobe's crash report of that day). The seven were measured on 21.0, and which of the Character panel's items
	reads NULL moves with the version. So no state is read for an action whose component's ClassID has the prefix of the
	seven's component - the plug-in, found from whichever of the seven is registered. ONE DEFINITION for the UI half: the
	action queries (KIDMCPUIAction.cpp) and the recent actions here, which read an action's state to grey or do it again.
	The prefix is kept once found; while none of the seven is registered it is looked for again at the next call. Main thread. */
bool KIDMCPUIRepeat::IsMinedForState(IActionManager* mgr, int32 id)
{
	if (KIDMCPUIRepeatRules::IsMinedAction(id))
		return true;
	if (mgr == nil || !mgr->IsValidAction(ActionID(id)))
		return false;
	static int32 sMinedPrefix = -1;		// -1: not found yet
	for (int32 m = 26996; m <= 27002 && sMinedPrefix == -1; ++m)		// the seven of IsMinedAction
	{
		if (!KIDMCPUIRepeatRules::IsMinedAction(m) || !mgr->IsValidAction(ActionID(m)))
			continue;
		InterfacePtr<IActionComponent> component(mgr->QueryActionComponent(ActionID(m)));
		if (component != nil)
			sMinedPrefix = static_cast<int32>(::GetClass(component).Get() >> 8);
	}
	if (sMinedPrefix == -1)
		return false;
	InterfacePtr<IActionComponent> component(mgr->QueryActionComponent(ActionID(id)));
	return component != nil && static_cast<int32>(::GetClass(component).Get() >> 8) == sMinedPrefix;
}

void KIDMCPUIRepeat::Startup()
{
	gShutDown = false;
	InterfacePtr<ISubject> subject(GetExecutionContextSession(), UseDefaultIID());
	InterfacePtr<IObserver> observer(GetExecutionContextSession(), IID_IKIDMCPUIREPEATOBSERVER);
	if (!gAttached && subject != nil && observer != nil)
	{
		subject->AttachObserver(observer, IID_IKIDMCPREPEATCONTROL, IID_IKIDMCPUIREPEATOBSERVER);
		gAttached = true;
	}
	// The switch as the last session left it (app.kesWatchActions - kept in InDesign's own settings by the model half).
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	if (control != nil && control->IsOn() != kFalse)
		Apply(true);
}

void KIDMCPUIRepeat::Shutdown()
{
	// The application may be gone here: the watch went at PalettesClosing, and this finds
	//  nothing left to take back.
	StopTimer();
	StopApplyTimer();
	StopCommitTimer();
	Unwatch();
	gRecent.clear();
	gNumbered.clear();
	gNumbers.clear();
	gHeard.clear();
	gOn = false;
	gShutDown = true;
	InterfacePtr<ISubject> subject(GetExecutionContextSession(), UseDefaultIID());
	InterfacePtr<IObserver> observer(GetExecutionContextSession(), IID_IKIDMCPUIREPEATOBSERVER);
	if (gAttached && subject != nil && observer != nil)
		subject->DetachObserver(observer, IID_IKIDMCPREPEATCONTROL, IID_IKIDMCPUIREPEATOBSERVER);
	gAttached = false;
}

void KIDMCPUIRepeat::PalettesClosing()
{
	gClosing = true;
	StopTimer();
	StopApplyTimer();
	StopCommitTimer();
	Unwatch();		// not a script's off: app.kesWatchActions stays on for the next start
}

void KIDMCPUIRepeat::PalettesStarted()
{
	if (!gClosing)
		return;		// the start of a session: Startup has set the watch up
	gClosing = false;
	// The watch back - the recent ones were kept - AT THE NEXT IDLE (2026-11-17, the re-check): the palettes are laid out again
	// from inside whatever laid them out (a workspace chosen on the menu is an action's DoAction), and the watch is not changed
	// inside one (Turn's note).
	if (gOn)
		BookApply(0);
}

bool KIDMCPUIRepeat::IsOn()
{
	return gOn;
}

bool KIDMCPUIRepeat::Turn(bool on, std::string& why)
{
	why.clear();
	if (gShutDown || gClosing)
	{
		why = "InDesign is closing";
		return false;
	}
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	if (control == nil)
	{
		why = "KIDMCP's model half (KohakuMCPforInDesign) is not here to keep the choice";
		return false;
	}
	PMString report;
	const bool kept = control->SetOn(on ? kTrue : kFalse, report) != kFalse;
	// Off forgets at once: a script that reads the list right after turning it off reads none (the watch itself goes below).
	if (!on)
	{
		StopCommitTimer();
		KIDMCPUIRepeatRules::TakeClear(gPendingClear);
		gRecent.clear();
		gHeard.clear();
	}
	// THE WATCH CHANGES AT THE NEXT IDLE, NOT HERE (2026-11-17): a script's call may run inside an action's DoAction - a script
	//  run by its shortcut is one - and Apply adds or removes a post-notification for every action the action manager holds.
	//  Nothing says the manager allows its tables to change under the action it is performing (ApplyFired waits for the script
	//  to end too).
	if (on != gOn)
	{
		gOn = on;
		BookApply(0);
	}
	else if (!on)
		Book(0);		// already off: the list just forgotten is told at the next idle all the same
	if (!kept)
	{
		report.SetTranslatable(kFalse);
		why = std::string("turned ") + (on ? "on" : "off") + " for this session, but not kept for the next start: " + report.GetUTF8String();
		return false;
	}
	return true;
}

void KIDMCPUIRepeat::NoteAction(ActionID id, IPMUnknown* widget, bool mouseGiven)
{
	if (!gOn || gShutDown || gClosing)
		return;
	// A held clear of the text's overrides (NoteTextCleared) was this action's own: its post-notification comes before any idle.
	KIDMCPUIRepeatRules::ActionHeard(gPendingClear);
	StopCommitTimer();
	const std::int32_t n = Number(id);
	// ONLY WHAT CHANGED THE DOCUMENT (2026-11-17): its undo history now against the one read at its pre-notification - a save,
	//  a copy, an export, a window opened, a dialog left without OK add no step (they were recorded, and Repeat Last Action
	//  after a Ctrl+S saved again). With no reading held (none came before it) it is taken as an edit, as before.
	KIDMCPUIRepeatRules::HistorySeal before;
	const bool sealed = KIDMCPUIRepeatRules::TakeBefore(gBefores, n, before);
	const bool changedNothing = sealed && !KIDMCPUIRepeatRules::ChangedTheDocument(before, ReadSeal());
	InterfacePtr<IActionManager> mgr(QueryActionManager());
	if (mgr == nil)
		return;
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	// The words first (Judge asks whether there are any) - not for a mined id, whose name is not asked for either.
	const std::string words = KIDMCPUIRepeatRules::IsMinedAction(n) ? std::string() : ActionWords(mgr, id);
	KIDMCPUIRepeatRules::Context c;
	c.fWidgetGiven = (widget != nil);
	c.fScriptActive = ScriptRunning();
	c.fOwnCallOnMainThread = control != nil && control->CallOnMainThread();
	c.fNamed = !words.empty();
	c.fArea = RawArea(mgr, id);
	c.fChangedNothing = changedNothing;
	// (2026-12-13) A script of the Scripts panel or menu - run by its shortcut, an action of its own - is never recorded, as
	// nothing a running script does is: WatchAll does not watch one, and one heard all the same is listed as a script's.
	const KIDMCPUIRepeatRules::Verdict verdict = IsScriptAction(mgr, id) ? KIDMCPUIRepeatRules::kScripts
		: KIDMCPUIRepeatRules::Judge(n, c, Refused(), AllowedFromPanel(), kOwnLo, kOwnHi, kModelLo, kModelHi);
	KIDMCP_DIAG_LOG("REPEAT post %d widget=%d mouse=%d script=%d own=%d verdict=%d", static_cast<int>(n), c.fWidgetGiven ? 1 : 0,
		mouseGiven ? 1 : 0, c.fScriptActive ? 1 : 0, c.fOwnCallOnMainThread ? 1 : 0, static_cast<int>(verdict));
	HeardAction h;
	h.fId = n;
	h.fName = words;
	h.fWidget = c.fWidgetGiven;
	h.fMouse = mouseGiven;
	h.fVerdict = verdict;
	gHeard.push_front(h);
	if (gHeard.size() > kHeardKept)
		gHeard.pop_back();
	if (verdict != KIDMCPUIRepeatRules::kRecorded)
		return;
	Record r;
	r.fKind = 0;
	r.fActionId = n;
	r.fDb = 0;
	r.fStyleUid = 0;
	r.fStyleKind = 0;
	r.fOnASelection = SelectionNow();		// as it stands after the action - an attribute's leaves it as it was
	r.fName = words;
	KIDMCPUIRepeatRules::Remember(gRecent, r, kSlots);
	Book();
}

void KIDMCPUIRepeat::NoteStyleChanged()
{
	if (!gOn || gShutDown || gClosing)
		return;
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	if (control == nil)
		return;
	const uint32 seq = control->StyleSeq();
	if (seq == gStyleSeqSeen)
		return;
	gStyleSeqSeen = seq;
	IDataBase* db = nil;
	UID style = kInvalidUID;
	int32 kind = 0;
	if (!control->LastStyle(db, style, kind))
		return;
	Record r;
	r.fKind = 1;
	r.fActionId = 0;
	r.fDb = reinterpret_cast<std::uintptr_t>(db);
	r.fStyleUid = style.Get();
	r.fStyleKind = kind;
	r.fOnASelection = true;		// AgainStyle asks for a selection whatever this says
	r.fStyleKey = std::string();	// both named when the list settles (TidyStyles), outside the command that applied it
	r.fName = std::string();
	KIDMCPUIRepeatRules::Remember(gRecent, r, kSlots);
	Book();
}

void KIDMCPUIRepeat::NoteBefore(ActionID id)
{
	if (!gOn || gShutDown || gClosing)
		return;
	KIDMCPUIRepeatRules::PushBefore(gBefores, Number(id), ReadSeal());
}

void KIDMCPUIRepeat::NoteTextCleared()
{
	if (!gOn || gShutDown || gClosing)
		return;
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	if (control == nil)
		return;
	const uint32 seq = control->ClearSeq();
	if (seq == gClearSeqSeen)
		return;
	gClearSeqSeen = seq;
	KIDMCPUIRepeatRules::NoteClear(gPendingClear, control->LastClearStrand());
	BookCommit();
}

void KIDMCPUIRepeat::Recent(std::vector<KIDMCPRecentAction>& out)
{
	out.clear();
	if (!gOn || gShutDown || gClosing)
		return;
	Settle();
	for (size_t i = 0; i < gRecent.size(); ++i)
	{
		KIDMCPRecentAction row;
		row.fName = gRecent[i].fName;
		row.fKind = KindWords(gRecent[i]);
		row.fEnabled = DoableNow(gRecent[i], false);
		row.fShortcut = KeysOf(gRecent[i]);
		row.fNumber = gNumbers[i];
		out.push_back(row);
	}
}

bool KIDMCPUIRepeat::RepeatNumber(int32 number, std::string& why)
{
	why.clear();
	if (!gOn || gShutDown || gClosing)
	{
		why = "nothing is recorded: app.kesWatchActions is false";
		return false;
	}
	Settle();
	size_t at = gRecent.size();
	if (number == 0)
		at = 0;
	else
		for (size_t i = 0; i < gNumbers.size(); ++i)
			if (gNumbers[i] == number)
			{
				at = i;
				break;
			}
	if (at >= gRecent.size())
	{
		why = (number == 0) ? "nothing is recorded yet" : "no recent action has that number now";
		return false;
	}
	const Record r = gRecent[at];		// a copy: doing it can change gRecent (a document closed, a style gone)
	if (!DoableNow(r, false))
	{
		why = "it cannot be done now: greyed, nothing selected for it, or its style not in the front document";
		return false;
	}
	Again(r);
	// MOVED TO THE TOP HERE: its post-notification came while the script ran - not recorded (Judge's kScripts). Its number
	//  stays (Renumber); the list's new order is told at the next idle.
	KIDMCPUIRepeatRules::Remember(gRecent, r, kSlots);
	Settle();
	return true;
}

void KIDMCPUIRepeat::NoteDocumentClosing(std::uintptr_t db)
{
	const bool forgot = KIDMCPUIRepeatRules::ForgetDocument(gRecent, db);
	// Its styles in the numbered list known by their names alone from now on: its database's address may be the next document's,
	// and a style there must not take one of these numbers.
	for (size_t i = 0; i < gNumbered.size(); ++i)
		if (gNumbered[i].fKind == 1 && gNumbered[i].fDb == db)
		{
			gNumbered[i].fDb = 0;
			gNumbered[i].fStyleUid = 0;
		}
	if (forgot && gOn && !gShutDown && !gClosing)
		Book();
}

void KIDMCPUIRepeat::Heard(std::string& out)
{
	if (gOn && !gShutDown && !gClosing)
		Settle();
	std::ostringstream o;
	o << "Recent actions (app.kesWatchActions): " << (gOn ? "ON" : "OFF - nothing is watched");
	if (gOn)
		o << " - " << gWatched.size() << " actions watched (set up in " << gWatchMs << " ms), " << gNotWatched
		  << " never listened to: typing and moving about (Return, Backspace, the arrows in text, a cursor move or select, a table "
			 "cell's move, a nudge, Select All, a tool, a zoom or scroll, a View or Window menu's item), and " << gScriptsNotWatched
		  << " scripts of the Scripts panel and the Scripts menu (a script is never recorded)."
		  << "\nRecorded from a panel only when made for the menu bar (a right-click menu's Arrange, Transform) or one of the "
		  << AllowedFromPanel().size() << " panel items allowed (the Clear Overrides and Break Link to Style, Pages' overrides and "
			 "Duplicate Spread, Layers' Duplicate Layer, Transform's two, the Character panel's five). A panel's BUTTON is not an action: of them only a "
			 "style panel's Clear Overrides is heard, from its commands (and listed here). A style a person applies is heard from its "
			 "command, not here (Alt+click is recorded as the style alone: its command does not say it cleared the overrides).";
	o << "\nthe list now (app.kesRecentActions - number and name): ";
	if (gRecent.empty())
		o << "nothing recorded";
	for (size_t i = 0; i < gRecent.size(); ++i)
		o << (i ? " / " : "") << (i < gNumbers.size() ? gNumbers[i] : 0) << " " << gRecent[i].fName
		  << (gRecent[i].fOnASelection ? " [on a selection]" : "");
	o << "\nheard, newest first (" << gHeard.size() << " of the last " << kHeardKept << "):";
	if (gHeard.empty())
		o << "\n(nothing yet)";
	else
		o << "\nid\tname\tfrom\twhat was made of it";
	for (size_t i = 0; i < gHeard.size(); ++i)
		o << "\n" << HeardLine(gHeard[i]);
	out = o.str();
}

bool KIDMCPUIRepeat::KeptPlace(int32 which, int32& left, int32& top, int32& right, int32& bottom)
{
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	return control != nil && control->GetWindowPlace(which, left, top, right, bottom) != kFalse;
}

void KIDMCPUIRepeat::KeepPlace(int32 which, int32 left, int32 top, int32 right, int32 bottom)
{
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	PMString report;		// a place not written costs only where the window opens next time: nothing is said
	if (control != nil)
		control->SetWindowPlace(which, left, top, right, bottom, report);
}

bool KIDMCPUIRepeat::RemembersPlaces()
{
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	return control != nil && control->RemembersPlaces() != kFalse;
}

void KIDMCPUIRepeat::SetRemembersPlaces(bool on, PMString& report)
{
	report.Clear();
	InterfacePtr<IKIDMCPRepeatControl> control(QueryControl());
	if (control != nil)
		control->SetRemembersPlaces(on ? kTrue : kFalse, report);
}

// End, KIDMCPUIRepeat.cpp.
