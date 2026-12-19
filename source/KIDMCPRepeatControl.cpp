//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the recent actions' model half. See IKIDMCPRepeatControl.h and KIDMCPRepeatControl.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IApplyStyleData.h"		// a text style's command and a clear of the text's overrides: which strand, which style
#include "IBoolData.h"				// a condition's command: whether the text's other conditions are removed (an Alt+click)
#include "ICommand.h"
#include "IDataBase.h"
#include "IScriptUtils.h"			// IsScriptActive - a script's style, not the person's
#include "ISession.h"
#include "ISubject.h"				// the session's - kKIDMCPRepeatChangedMessage
#include "IUIDData.h"				// an object, table or cell style's command: the style
#include "IUIDListData.h"			// a condition's command: the conditions applied
#include "PMString.h"

// General includes:
#include "AttributeBossList.h"		// CountBosses - the overrides an attribute command carries
#include "CPMUnknown.h"
#include "CelStyID.h"				// kApplyCellStyleCmdBoss
#include "ConditionalTextID.h"		// kConditionTagApplyCmdBoss
#include "ErrorUtils.h"
#include "GenericID.h"				// kApplyObjectStyleCmdBoss
#include "TabStyID.h"				// kApplyTableStyleCmdBoss
#include "TextID.h"					// kApplyTextStyleCmdBoss, kParaAttrStrandBoss / kCharAttrStrandBoss
#include "Utils.h"

// Project includes:
#include "IKIDMCPRepeatControl.h"
#include "KIDMCPAppLabel.h"			// the switch's label (2026-12-13)
#include "KIDMCPID.h"
#include "KIDMCPRecentActions.h"	// Changed - the event kesAfterRecentActionsChange booked
#include "KIDMCPRepeatControl.h"

namespace
{
/** The switch (app.kesWatchActions - 2026-12-13): the application label kesWatchActions, "on" or none - read once, the first
	time it is asked with a session there to hold the label (gOnRead false until then), then kept here and written through.
	Main thread only (the script's property, the UI half's startup, the command events). */
const char* const	kWatchLabel = "kesWatchActions";
bool				gOnRead = false;
bool				gOn = false;

void ReadOnOnce()
{
	if (gOnRead)
		return;
	std::string value;
	if (KIDMCPAppLabel::Read(kWatchLabel, value))
	{
		gOn = (value == "on");
		gOnRead = true;
	}
}


/** The last style a person applied (NoteCommandEnded). */
uint32		gStyleSeq = 0;
IDataBase*	gStyleDb = nil;
UID			gStyleUid = kInvalidUID;
int32		gStyleKind = 0;

/** The last clear of the text's overrides a person ran with no action (NoteCommandEnded). */
uint32		gClearSeq = 0;
int32		gClearStrand = 0;			///< 1 paragraph, 2 character

/** The style a command's IUIDData names in db, or kInvalidUID. Read from the COMMAND - the data its caller put on it - never
	from the document. Whether the UID is a style at all is for the UI half
	to see when it names it (IStyleInfo, at idle). */
UID NamedInCommand(IDataBase* db, ICommand* cmd)
{
	InterfacePtr<IUIDData> data(cmd, IID_IUIDDATA);
	if (data == nil || data->GetItemDataBase() != db)
		return kInvalidUID;
	return data->GetItemUID();
}

/** kApplyTextStyleCmdBoss's children that the style panels run (TextID.h). A PERSON'S CLICK ON A PARAGRAPH STYLE IS ONE OF THESE:
	kUserApplyAttrCmdBoss, "Apply Paragraph Style", the outermost and only command of the click (2026-11-17, measured: the
	command log showed no kApplyTextStyleCmdBoss of its own) - and the live boss dump names its parent kApplyTextStyleCmdBoss, its
	IApplyStyleData kApplyStyleDataImpl. The same boss applies plain attributes too
	(ITextAttrUtils::BuildApplyTextAttrCmd - cmdboss-dictionary.md): those carry overrides, a style's application does not. */
bool IsUserApply(ClassID cls)
{
	return cls == kUserApplyAttrCmdBoss || cls == kUserApplyAttrRegularUndoCmdBoss || cls == kUserApplyAttrUsingNextCmdBoss;
}

/** Is cmd one of those that apply a style - and which kind, and which style? Its own data only (cmdboss-dictionary.md). */
bool StyleOf(IDataBase* db, ICommand* cmd, int32& kind, UID& style)
{
	const ClassID cls = ::GetClass(cmd);
	kind = -1;
	style = kInvalidUID;
	if (cls == kApplyTextStyleCmdBoss || IsUserApply(cls))
	{
		InterfacePtr<IApplyStyleData> data(cmd, UseDefaultIID());
		if (data == nil)
			return false;
		if (IsUserApply(cls))
		{
			const boost::shared_ptr<AttributeBossList>& over = data->GrabOverrides();
			if (over && over->CountBosses() > 0)
				return false;		// attributes applied (a size, a font) - not a style
		}
		const ClassID strand = data->GetStrandID();
		kind = (strand == kParaAttrStrandBoss) ? 0 : (strand == kCharAttrStrandBoss) ? 1 : -1;
		style = data->GetStyleUID();
	}
	else if (cls == kApplyObjectStyleCmdBoss)
	{
		kind = 2;
		style = NamedInCommand(db, cmd);
	}
	else if (cls == kApplyTableStyleCmdBoss)
	{
		kind = 3;
		style = NamedInCommand(db, cmd);
	}
	else if (cls == kApplyCellStyleCmdBoss)
	{
		kind = 4;
		style = NamedInCommand(db, cmd);
	}
	else if (cls == kConditionTagApplyCmdBoss)
	{
		// (2026-11-17) A condition applied to text - what the Conditional Text panel's click and its Quick Apply run, through
		//  IConditionTagSuite::ApplyConditionTags (open/components/conditionaltextui/ConditionTagTVNodeEH.cpp). One condition
		//  only: the panel applies one at a time, and a list of several is a script's (not recorded anyway). Its IBoolData read
		//  as the suite's removeExisting - an Alt+click's: the text's other conditions removed (kind 6), else added to them (5).
		InterfacePtr<IUIDListData> tags(cmd, UseDefaultIID());
		const UIDList* const list = (tags != nil) ? tags->GetRef() : nil;
		if (list == nil || list->Length() != 1 || list->GetDataBase() != db)
			return false;
		InterfacePtr<IBoolData> others(cmd, UseDefaultIID());
		kind = (others != nil && others->GetBool()) ? 6 : 5;
		style = list->At(0);
	}
	else
		return false;
	return kind >= 0 && style != kInvalidUID;
}

/** A clear of the text's overrides (kClearTextAttrCmdBoss - what a style panel's Clear Overrides button runs, with no action):
	its strand, 1 paragraph or 2 character; 0 when cmd is not one. Its own data only. */
int32 ClearStrandOf(ICommand* cmd)
{
	if (::GetClass(cmd) != kClearTextAttrCmdBoss)
		return 0;
	InterfacePtr<IApplyStyleData> data(cmd, UseDefaultIID());
	if (data == nil)
		return 0;
	const ClassID strand = data->GetStrandID();
	return (strand == kParaAttrStrandBoss) ? 1 : (strand == kCharAttrStrandBoss) ? 2 : 0;
}

}	// anonymous namespace

bool KIDMCPRepeat::IsOn()
{
	ReadOnOnce();
	return gOn;
}

void KIDMCPRepeat::NoteCommandEnded(IDataBase* db, ICommand* cmd)
{
	if (db == nil || cmd == nil || !IsOn())
		return;
	// A style's application, named by its command's own data. Only an OUTERMOST command is asked: one inside another (a paste, a
	// place, a find and change) is that command's work, not "a style applied".
	int32 kind = -1;
	UID style = kInvalidUID;
	const int32 cleared = ClearStrandOf(cmd);
	if (cleared == 0 && !StyleOf(db, cmd, kind, style))
		return;
	// The person's only: not a script's (any language - IsScriptActive asks every script manager), not a call of this plug-in's on
	// the main thread (real input is the person's - IKIDMCPRepeatControl::CallOnMainThread). A command that failed applied nothing.
	Utils<IScriptUtils> scripts;
	if (scripts && scripts->IsScriptActive())
		return;
	if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
		return;
	InterfacePtr<ISubject> subject(GetExecutionContextSession(), UseDefaultIID());
	// A CLEAR OF THE TEXT'S OVERRIDES (2026-11-17): told as it is - the UI half holds it to the next idle, and an action's
	//  post-notification that comes first says it was that action's own (KIDMCPUIRepeatRules::PendingClear).
	if (cleared != 0)
	{
		++gClearSeq;
		gClearStrand = cleared;
		if (subject != nil)
			subject->Change(kKIDMCPRepeatClearedMessage, IID_IKIDMCPREPEATCONTROL, nil);
		return;
	}
	++gStyleSeq;
	gStyleDb = db;
	gStyleUid = style;
	gStyleKind = kind;
	// THE UI HALF IS TOLD, AND ASKS BACK (IKIDMCPRepeatControl.h): the message carries nothing. Its observer only books the
	//  column's rebuild - nothing of the document is read in this command's notification.
	if (subject != nil)
		subject->Change(kKIDMCPRepeatChangedMessage, IID_IKIDMCPREPEATCONTROL, nil);
}

void KIDMCPRepeat::ForgetDocument(IDataBase* db)
{
	if (db == nil)
		return;
	if (db == gStyleDb)
	{
		gStyleDb = nil;
		gStyleUid = kInvalidUID;
	}
	// AND THE UI HALF IS TOLD NOW (2026-11-17, the re-check): its recent ones keep this document's styles by the database's
	//  address, and the next document opened may get the same address - a record kept would then name that one's style of the
	//  same UID. Only while on: off, the UI half keeps nothing.
	if (!IsOn())
		return;
	InterfacePtr<ISubject> subject(GetExecutionContextSession(), UseDefaultIID());
	if (subject != nil)
		subject->Change(kKIDMCPRepeatClosingMessage, IID_IKIDMCPREPEATCONTROL, db);
}

//========================================================================================
// What the UI half toggles and asks.
//========================================================================================

class KIDMCPRepeatControlImpl : public CPMUnknown<IKIDMCPRepeatControl>
{
public:
	KIDMCPRepeatControlImpl(IPMUnknown* boss) : CPMUnknown<IKIDMCPRepeatControl>(boss) {}
	virtual ~KIDMCPRepeatControlImpl() {}

	virtual bool16 IsOn() const { return KIDMCPRepeat::IsOn() ? kTrue : kFalse; }
	virtual bool16 SetOn(bool16 on, PMString& report);
	virtual bool16 CallOnMainThread() const { return kFalse; }	// no door in this edition: no call of this plug-in's runs on the main thread
	virtual uint32 StyleSeq() const { return gStyleSeq; }
	virtual bool16 LastStyle(IDataBase*& db, UID& style, int32& styleKind) const;
	virtual uint32 ClearSeq() const { return gClearSeq; }
	virtual int32 LastClearStrand() const { return gClearStrand; }
	virtual bool16 GetWindowPlace(int32 which, int32& left, int32& top, int32& right, int32& bottom) const;
	virtual bool16 SetWindowPlace(int32 which, int32 left, int32 top, int32 right, int32 bottom, PMString& report);
	virtual bool16 RemembersPlaces() const;
	virtual bool16 SetRemembersPlaces(bool16 on, PMString& report);
	virtual void RecentChanged() { KIDMCPRecentActions::Changed(); }
};

CREATE_PMINTERFACE(KIDMCPRepeatControlImpl, kKIDMCPRepeatControlImpl)

bool16 KIDMCPRepeatControlImpl::SetOn(bool16 on, PMString& report)
{
	report.Clear();
	// The state turns at once whatever the label says: the script asked for it, and the worst a label not kept costs is the next
	// start coming up as it was.
	ReadOnOnce();
	gOn = (on != kFalse);
	gOnRead = true;
	if (KIDMCPAppLabel::Write(kWatchLabel, gOn ? "on" : ""))
		return kTrue;
	report.SetCString("The choice could not be kept in the application label kesWatchActions: InDesign did not take the write.",
		PMString::kEncodingASCII);
	report.SetTranslatable(kFalse);
	return kFalse;
}

// THE SCRIPTS-ONLY EDITION KEEPS NO PLACE: it writes no file of its own (its smoke test's writes-nothing), and the command log's
//  place is kept only in the MCP edition's settings file.
bool16 KIDMCPRepeatControlImpl::RemembersPlaces() const { return kFalse; }
bool16 KIDMCPRepeatControlImpl::SetRemembersPlaces(bool16, PMString& report) { report.Clear(); return kFalse; }
bool16 KIDMCPRepeatControlImpl::GetWindowPlace(int32, int32&, int32&, int32&, int32&) const { return kFalse; }
bool16 KIDMCPRepeatControlImpl::SetWindowPlace(int32, int32, int32, int32, int32, PMString& report) { report.Clear(); return kFalse; }

bool16 KIDMCPRepeatControlImpl::LastStyle(IDataBase*& db, UID& style, int32& styleKind) const
{
	if (gStyleSeq == 0 || gStyleDb == nil || gStyleUid == kInvalidUID)
		return kFalse;
	db = gStyleDb;
	style = gStyleUid;
	styleKind = gStyleKind;
	return kTrue;
}

// End, KIDMCPRepeatControl.cpp.
