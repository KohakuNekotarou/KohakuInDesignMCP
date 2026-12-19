//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign UI (KIDMCPUI) - the listeners of the person's recent actions (2026-11-17; app.kesWatchActions and
//  app.kesRecentActions since 2026-12-13): the component every action is given as its kPostNotify while the switch is on, the
//  session's observer of the model half's kKIDMCPRepeatChangedMessage (a style a person applied), and the palette manager's
//  service that takes the watch back before the palettes close at quit. Each only passes what it heard to KIDMCPUIRepeat.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IPaletteMgrService.h"	// PaletteMgrStarted / PaletteMgrAboutToShutdown - the watch taken back before the palettes close
#include "ISubject.h"

// General includes:
#include "CActionComponent.h"
#include "CObserver.h"
#include "CPMUnknown.h"
#include "CServiceProvider.h"
#include "WorkspaceID.h"			// kPaletteMgrService, IID_IPALETTEMGRSERVICE
#include "PersistUtils.h"			// GetClass - which of the two bosses this component is on

// Project includes:
#include "KIDMCPID.h"				// IID_IKIDMCPREPEATCONTROL (the protocol), kKIDMCPRepeatChangedMessage
#include "KIDMCPUIID.h"
#include "KIDMCPUIRepeat.h"

/** Told after an action's own component has done it (ActionDefs.h: kPostNotify). A post-notification is never asked about
	enabling - the action's own component answers that - so only DoAction is this class's. Nothing may leave it: an
	exception would travel up through InDesign's action handling. */
class KIDMCPUIRepeatWatch : public CActionComponent
{
public:
	KIDMCPUIRepeatWatch(IPMUnknown* boss) : CActionComponent(boss) {}
	virtual ~KIDMCPUIRepeatWatch() {}

	virtual void DoAction(IActiveContext* /*ac*/, ActionID actionID, GSysPoint mousePoint, IPMUnknown* widget)
	{
		try
		{
			// TWO BOSSES, ONE COMPONENT (2026-11-17): on kKIDMCPUIRepeatPreWatchBoss this is the action's kPreNotify, called
			//  before its own component - the front document's undo history is read there; on kKIDMCPUIRepeatWatchBoss its
			//  kPostNotify, after it.
			if (::GetClass(this) == kKIDMCPUIRepeatPreWatchBoss)
			{
				KIDMCPUIRepeat::NoteBefore(actionID);
				return;
			}
			// A place given = a context menu's (IActionManager.h: "e.g. context menus"); kInvalidMousePoint = none (PMTypes.h).
			const bool mouseGiven = SysPointH(mousePoint) != SysPointH(kInvalidMousePoint)
								 || SysPointV(mousePoint) != SysPointV(kInvalidMousePoint);
			KIDMCPUIRepeat::NoteAction(actionID, widget, mouseGiven);
		}
		catch (...)
		{
		}
	}
};

CREATE_PMINTERFACE(KIDMCPUIRepeatWatch, kKIDMCPUIRepeatWatchImpl)

/** On the session, under an id of its own (KIDMCPUI.fr - the menu-bar observer's note says why). The message carries nothing:
	KIDMCPUIRepeat asks the model half what was applied (one source for each fact). */
class KIDMCPUIRepeatObserver : public CObserver
{
public:
	explicit KIDMCPUIRepeatObserver(IPMUnknown* boss) : CObserver(boss, IID_IKIDMCPUIREPEATOBSERVER) {}
	virtual ~KIDMCPUIRepeatObserver() {}

	// NOT a widget: KIDMCPUIRepeat attaches it (Startup) and detaches it (Shutdown); a stray call must not attach it twice.
	virtual void AutoAttach() {}
	virtual void AutoDetach() {}

	virtual void Update(const ClassID& theChange, ISubject* /*theSubject*/, const PMIID& protocol, void* changedBy)
	{
		try
		{
			if (theChange == kKIDMCPRepeatChangedMessage && protocol == IID_IKIDMCPREPEATCONTROL)
				KIDMCPUIRepeat::NoteStyleChanged();
			// (2026-11-17, the re-check) a document closing: changedBy is its database's address - compared, never followed.
			else if (theChange == kKIDMCPRepeatClosingMessage && protocol == IID_IKIDMCPREPEATCONTROL)
				KIDMCPUIRepeat::NoteDocumentClosing(reinterpret_cast<std::uintptr_t>(changedBy));
			// (2026-11-17) a person cleared the text's overrides with a command of no action (a style panel's button).
			else if (theChange == kKIDMCPRepeatClearedMessage && protocol == IID_IKIDMCPREPEATCONTROL)
				KIDMCPUIRepeat::NoteTextCleared();
		}
		catch (...)
		{
		}
	}
};

CREATE_PMINTERFACE(KIDMCPUIRepeatObserver, kKIDMCPUIRepeatObserverImpl)

/** Registers kKIDMCPUIRepeatPaletteServiceBoss for kPaletteMgrService (2026-12-13; KIDMCPUIMainWindow.cpp has the same shape). A UI
	service: main-thread only by its base class's answer, so GetThreadingPolicy is not written. */
class KIDMCPUIRepeatPaletteServiceProvider : public CServiceProvider
{
public:
	explicit KIDMCPUIRepeatPaletteServiceProvider(IPMUnknown* boss) : CServiceProvider(boss) {}

	virtual ServiceID GetServiceID() { return kPaletteMgrService; }
	virtual bool16 IsDefaultServiceProvider() { return kFalse; }
	virtual InstancePerX GetInstantiationPolicy() { return IK2ServiceProvider::kInstancePerSession; }
	// An internal name, no string-table key.
	virtual void GetName(PMString* pName) { pName->SetCString("KIDMCPUIRepeatPaletteService", PMString::kEncodingASCII); }
};

CREATE_PMINTERFACE(KIDMCPUIRepeatPaletteServiceProvider, kKIDMCPUIRepeatPaletteServiceProviderImpl)

/** Every action's watch taken back just before the palettes close at quit - while the application stands; the UI half's Shutdown
	is too late - and put back when they are laid out again (when app.kesWatchActions is on). Both editions. */
class KIDMCPUIRepeatPaletteService : public CPMUnknown<IPaletteMgrService>
{
public:
	explicit KIDMCPUIRepeatPaletteService(IPMUnknown* boss) : CPMUnknown<IPaletteMgrService>(boss) {}

	virtual void PaletteMgrStarted() { KIDMCPUIRepeat::PalettesStarted(); }
	virtual void PaletteMgrAboutToShutdown() { KIDMCPUIRepeat::PalettesClosing(); }
};

CREATE_PMINTERFACE(KIDMCPUIRepeatPaletteService, kKIDMCPUIRepeatPaletteServiceImpl)

// End, KIDMCPUIRepeatWatch.cpp.
