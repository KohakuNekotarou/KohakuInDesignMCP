//========================================================================================
//
//  KIDMCPTextEvents.cpp -- see the header.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IDataBase.h"
#include "IDocument.h"
#include "IObserver.h"
#include "IScript.h"
#include "IScriptEventTarget.h"
#include "IScriptMutationData.h"	// InitMutationEventCallback - the event is InDesign's own MutationEvent
#include "ISubject.h"
#include "ITableModelList.h"		// where a table's characters stand in the body
#include "ITextCommandPostProcess.h"
#include "ITextModel.h"
#include "ITextStoryThread.h"
#include "ITextStoryThreadDict.h"	// GetAnchorTextRange - where in the body a cell's or a footnote's text hangs

// General includes:
#include "CObserver.h"
#include "CPMUnknown.h"
#include "ErrorUtils.h"
#include "IDThreadingPrimitives.h"	// IsMainThreadDomain
#include "PersistUtils.h"			// ::GetDataBase / ::GetUIDRef
#include "TextID.h"					// IID_ITEXTMODELCHANGED
#include "WideString.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

// Project includes:
#include "KIDMCPID.h"
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPHistorySeal.h"		// Read - document.kesChangeCount's undo and redo
#include "KIDMCPCmdWatch.h"			// Generation - document.kesChangeCount's commands
#include "KIDMCPTextEvents.h"
#include "KIDMCPCrossing.h"			// DispatchScope - a dispatch counted as a call is (2026-11-09)

namespace
{
/* What the recorder saw of one story since the last look - one range in the text AS IT IS NOW, every edit after it moved
   into place: [fLo, fHi) covers what was inserted, rewritten or reformatted, a deletion leaves its point in it. */
struct Edits
{
	bool	fAny;
	bool	fToEnd;		// a paste - its length is not told, so the range runs to the end of the story
	int32	fLo;
	int32	fHi;
	int32	fRemoved;
	Edits() : fAny(false), fToEnd(false), fLo(0), fHi(0), fRemoved(0) {}
};

/* What the last event of a story told - story.kesLastChange. */
struct Told
{
	std::string	fHow;
	int32		fStart;
	int32		fEnd;
	int32		fRemoved;
	Told() : fHow("none"), fStart(-1), fEnd(-1), fRemoved(-1) {}
};

/* One document, attached at its opening (Attach) and let go at its closing (Forget). */
struct DocState
{
	std::map<UID, uint32>	fCounts;	// only the stories edited since the document opened - see Collect - and their counters
	std::map<UID, Edits>	fEdits;		// the recorder's since the last look
	std::map<UID, Told>		fTold;		// the last event of each story
	KIDMCPTextEvents::History	fHistory;	// what the undo history was in the middle of when InDesign last told of a change
	uint32						fHistoryOp;		// ...and which undo or redo that was (gHistoryOp)
	uint32						fToldOp;		// the undo or redo this document's stories were last told of
	bool					fListenerEdit;	// an edit made while a listener ran...
	bool					fOtherEdit;		// ...and one made otherwise, since the last look
	int						fChain;			// looks in a row that only listeners' edits brought about
	uint64					fSerial;		// which document this is - its address can be the next one's (Dispatch)

	// HAS IT CHANGED SINCE I LAST LOOKED - kesChangeCount, on a story and on a document (2026-11-06, the dogfood): a number
	//  that only goes up and moves whenever the thing changed. InDesign's own counters do not do it: an undo takes them BACK
	//  with the text (measured - a size set then undone read 3,5,0 again, and a tracking set after it 3,6,0, the numbers the
	//  size had had). A story's version moves each time its counter (ITextModel::GetChangeCount - text, attributes or other)
	//  is found different from the one it was last accounted at: in Collect, which comes after every do, undo and redo of
	//  the stories edited since the document opened, and at a reading (Account). So an undo and the change after it are two
	//  moves. Erased with the story (Collect) and with the document (Forget).
	struct Version
	{
		uint32 fCount;		// the counter last accounted
		uint32 fVersion;	// what kesChangeCount says
		Version() : fCount(0), fVersion(0) {}
	};
	std::map<UID, Version>		fVersions;
	// The document's: its command generation (KIDMCPCmdWatch - every command that names it) and what its undo history says of an
	//  UNDO OR A REDO - which pass no command: an undo puts a step on the redo side (it grows), a redo takes one off and onto the
	//  undo side (the redo side shrinks AND the undo side grows).
	//  NOT THE WHOLE SEAL, NOR ANY MOVE OF THE REDO SIDE (2026-11-06, suite uvscripting, twice): read inside the call that made a
	//   change after an undo and again after that call, the redo side had gone from 1 to 0 with the undo side as it was -
	//   InDesign empties the redo side later than it pushes the new action's step (KIDMCPJobLedger's redoEmptied, measured
	//   2026-11-05) - and a document nobody touched read as changed. That new action is a command: the generation has it. A
	//   low-memory purge prunes only the oldest undo steps: not a change either.
	bool						fDocKnown;
	uint64						fDocGeneration;
	KIDMCPHistorySeal::Seal		fDocSeal;
	uint32						fDocVersion;

	DocState() : fHistory(KIDMCPTextEvents::kHistoryIdle), fHistoryOp(0), fToldOp(0), fListenerEdit(false), fOtherEdit(false), fChain(0), fSerial(0),
				 fDocKnown(false), fDocGeneration(0), fDocVersion(0) {}
};

/* A story's counter accounted (DocState::Version): the first sight is kept as it is, a different counter moves the version. */
void Account(DocState& st, UID story, uint32 count)
{
	std::map<UID, DocState::Version>::iterator it = st.fVersions.find(story);
	if (it == st.fVersions.end())
	{
		DocState::Version v;
		v.fCount = count;
		st.fVersions[story] = v;
		return;
	}
	if (it->second.fCount != count)
	{
		it->second.fCount = count;
		++it->second.fVersion;
	}
}

std::map<IDataBase*, DocState>	gDocs;			// main thread only, keyed by the database's address (cleared at its close)
bool							gDispatching = false;
std::vector<IDataBase*>			gPending;		// documents whose change came while a listener ran
uint64							gSerial = 0;	// the last DocState::fSerial given
KIDMCPTextEvents::History		gHistory = KIDMCPTextEvents::kHistoryIdle;	// HistoryIs
uint32							gHistoryOp = 0;	// counts the undos and redos HistoryIs was told of
bool							gTrialAborting = false;	// from TrialAborting until the recorder holds again what it held before the trial

/* The document's state, or nil when it is not attached (the clipboard's own text, a background copy). */
DocState* StateOf(IDataBase* db)
{
	std::map<IDataBase*, DocState>::iterator it = gDocs.find(db);
	return it == gDocs.end() ? nil : &it->second;
}

/* x after [p, p + del) became ins characters - the start of a range (a position inside the gone text goes to p). */
int32 MoveLo(int32 x, int32 p, int32 del, int32 ins)
{
	if (x <= p)
		return x;
	if (x >= p + del)
		return x - del + ins;
	return p;
}

/* ...and its end (a position inside the gone text goes to the end of the new). */
int32 MoveHi(int32 x, int32 p, int32 del, int32 ins)
{
	if (x <= p)
		return x;
	if (x >= p + del)
		return x - del + ins;
	return p + ins;
}

/* The recorder: text [p, p + del) became ins characters (ins -1: a paste, its length not told). */
void Note(ITextModel* model, int32 p, int32 del, int32 ins)
{
	if (model == nil || !IDThreading::IsMainThreadDomain())
		return;
	const UIDRef story = ::GetUIDRef(model);
	DocState* const st = StateOf(story.GetDataBase());
	if (st == nil)
		return;
	(gDispatching ? st->fListenerEdit : st->fOtherEdit) = true;
	Edits& e = st->fEdits[story.GetUID()];
	const int32 n = (ins < 0) ? 0 : ins;
	if (e.fAny)
	{
		e.fLo = MoveLo(e.fLo, p, del, n);
		e.fHi = MoveHi(e.fHi, p, del, n);
		if (p < e.fLo)
			e.fLo = p;
		if (p + n > e.fHi)
			e.fHi = p + n;
	}
	else
	{
		e.fLo = p;
		e.fHi = p + n;
		e.fAny = true;
	}
	if (del > 0)
		e.fRemoved += del;
	if (ins < 0)
		e.fToEnd = true;
}

/* ...and [p, p + len) given a style or attributes - no text moves. */
void Touch(ITextModel* model, int32 p, int32 len)
{
	if (model == nil || !IDThreading::IsMainThreadDomain())
		return;
	const UIDRef story = ::GetUIDRef(model);
	DocState* const st = StateOf(story.GetDataBase());
	if (st == nil)
		return;
	(gDispatching ? st->fListenerEdit : st->fOtherEdit) = true;
	Edits& e = st->fEdits[story.GetUID()];
	if (!e.fAny)
	{
		e.fLo = p;
		e.fHi = p + len;
		e.fAny = true;
		return;
	}
	if (p < e.fLo)
		e.fLo = p;
	if (p + len > e.fHi)
		e.fHi = p + len;
}

int32 Clamp(int32 v, int32 lo, int32 hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

/* Two positions of the body as story.characters counts them: a table stands in the body as its anchor AND one more character
   for every row after the first (kTextChar_TableContinued), and a script is shown only the anchor (KIDMCPTextRead.cpp -
   measured 2026-08-31, a two-row table: every position after it one character late). The story's table list has where each
   table's characters stand in a thread (ITableModelList.h, CollectAnchorSpansInThread - the ranges longer than one): nothing
   of the text is read, however long the story. */
void Shown(ITextModel* model, int32& first, int32& second)
{
	InterfacePtr<ITableModelList> tables(model, UseDefaultIID());
	if (tables == nil || tables->GetModelCount() == 0)
		return;
	Text::StoryRangeList spans;
	tables->CollectAnchorSpansInThread(0, &spans);
	int32 hiddenFirst = 0, hiddenSecond = 0;
	for (Text::StoryRangeList::const_iterator span = spans.begin(); span != spans.end(); ++span)
	{
		const int32 anchor = span->Start(nil);
		const int32 more = span->End() - anchor - 1;		// the characters after the anchor: not shown
		hiddenFirst += Clamp(first - anchor - 1, 0, more);
		hiddenSecond += Clamp(second - anchor - 1, 0, more);
	}
	first -= hiddenFirst;
	second -= hiddenSecond;
}

/* The body's characters: the primary story thread (every cell, footnote and note is a thread of its own after it -
   ITableTextContent.h) less its last character, the end-of-story mark, which is not one of a story's characters. */
int32 BodyLength(ITextModel* model)
{
	const int32 body = model->GetPrimaryStoryThreadSpan();
	return body > 0 ? body - 1 : 0;
}

/* The character of the body a position of the story stands under: itself in the body; past it the character that holds the
   thread it is in - a table's anchor, a footnote's reference - climbed until the body is reached (a table in a cell). -1 when
   its thread hangs nowhere in the text (what a hidden condition or Track Changes took out of the layout). */
int32 BodyIndex(ITextModel* model, int32 at)
{
	IDataBase* const db = ::GetDataBase(model);
	const int32 body = model->GetPrimaryStoryThreadSpan();
	const int32 total = model->TotalLength();
	for (int climbed = 0; at >= body; ++climbed)
	{
		if (climbed == 32 || at >= total)
			return -1;
		InterfacePtr<ITextStoryThread> thread(model->QueryStoryThread(at, nil, nil));
		if (thread == nil || thread->GetDictUID() == kInvalidUID)
			return -1;
		InterfacePtr<ITextStoryThreadDict> owner(db, thread->GetDictUID(), UseDefaultIID());
		bool16 anchored = kFalse;
		const int32 anchor = (owner != nil) ? owner->GetAnchorTextRange(&anchored).Start(nil) : -1;
		if (anchored == kFalse || anchor < 0 || anchor == at)
			return -1;
		at = anchor;
	}
	return at;
}

/* The stories that changed since the last look, each told how (story.kesLastChange), and the counters and the recorder's
   ranges taken afresh. */
void Collect(IDataBase* db, DocState& st, std::vector<UIDRef>& changed)
{
	const KIDMCPTextEvents::History history = st.fHistory;
	st.fHistory = KIDMCPTextEvents::kHistoryIdle;
	if (history != KIDMCPTextEvents::kHistoryIdle)
		st.fToldOp = st.fHistoryOp;		// what comes of this document before the undo or the redo ends is a listener's (Changed)

	// THE STORIES LOOKED AT: the ones the recorder saw now, and every one it saw since the document opened - an undo or a
	//  redo can move nothing older (the history holds only this session's steps). Not every story of the document: that
	//  would load each one again after a memory purge, on every keystroke, with nobody listening.
	std::vector<UID> look;
	for (std::map<UID, Edits>::const_iterator it = st.fEdits.begin(); it != st.fEdits.end(); ++it)
		look.push_back(it->first);
	for (std::map<UID, uint32>::const_iterator it = st.fCounts.begin(); it != st.fCounts.end(); ++it)
		if (st.fEdits.find(it->first) == st.fEdits.end())
			look.push_back(it->first);

	for (size_t i = 0; i < look.size(); ++i)
	{
		const UID uid = look[i];
		// A story deleted since (its frame gone) is let go - its UID could stand for something else later.
		if (!db->IsValidUID(uid) || db->GetClass(uid) != kTextStoryBoss)
		{
			st.fCounts.erase(uid);
			st.fTold.erase(uid);
			st.fVersions.erase(uid);
			continue;
		}
		InterfacePtr<ITextModel> model(db, uid, UseDefaultIID());
		if (model == nil)
			continue;
		const uint32 count = model->GetChangeCount();
		Account(st, uid, count);		// kesChangeCount - after this do, undo or redo, before the next
		std::map<UID, Edits>::const_iterator e = st.fEdits.find(uid);
		const bool edited = (e != st.fEdits.end() && e->second.fAny);
		std::map<UID, uint32>::const_iterator was = st.fCounts.find(uid);
		const bool known = (was != st.fCounts.end());
		if (!edited && known && was->second == count)
			continue;
		const bool wentBack = known && count < was->second;
		st.fCounts[uid] = count;

		// HOW, STORY BY STORY (2026-12-13 - until then one answer a document, from how many steps stood on each side of its
		//  undo history at the last look: a rectangle drawn since had emptied the redo side unseen, and the undo after it was
		//  told as an edit, a cell's fill after an undo as a redo). An edit the recorder saw is an edit. One it did not see is
		//  the undo history's while it is in the middle of an undo or a redo (HistoryIs). Otherwise the counter says: gone
		//  back, the step was thrown away as it ended (a script's ENTIRE_SCRIPT step that threw) and the text is as it was
		//  before the edit told - an undo; gone on, a change no text command made (a table's column width, the story's
		//  direction, its style redefined) - an edit of the whole story.
		Told t;
		t.fHow = edited ? "edit"
			: (history == KIDMCPTextEvents::kHistoryUndoing || (history == KIDMCPTextEvents::kHistoryIdle && wentBack)) ? "undo"
			: (history == KIDMCPTextEvents::kHistoryRedoing) ? "redo" : "edit";
		// Anything but an edit the recorder placed says no more than the story: all of it may have changed.
		const int32 body = BodyLength(model);
		int32 start = 0, end = body;
		if (edited)
		{
			// IN THE BODY'S CHARACTERS (2026-12-13 - until then the story's own positions, which run on past the body through
			//  every cell and footnote: a cell's edit read 18-22 in a story of 13 characters). What changed in a cell or a
			//  footnote is told as the character that holds its table or its reference - one a script can take from
			//  story.characters.
			const int32 last = model->TotalLength() - 1;
			const int32 lo = Clamp(e->second.fLo, 0, last);
			const int32 hi = Clamp(e->second.fHi, lo, last);
			const int32 head = BodyIndex(model, lo);
			const int32 tail = (hi > lo) ? BodyIndex(model, hi - 1) : head;
			if (head >= 0 && tail >= 0)
			{
				const bool holds = (hi > lo) || lo >= model->GetPrimaryStoryThreadSpan();		// a character, not a point between two
				start = Clamp((std::min)(head, tail), 0, body);
				if (!e->second.fToEnd)
					end = Clamp((std::max)(head, tail) + (holds ? 1 : 0), start, body);
			}
			t.fRemoved = e->second.fRemoved;
		}
		Shown(model, start, end);
		t.fStart = start;
		t.fEnd = end;
		st.fTold[uid] = t;
		changed.push_back(UIDRef(db, uid));
	}
	st.fEdits.clear();
}

/* The event, on each story that changed - from LazyUpdate, so no command is in the middle of running. */
void Dispatch(IDataBase* db, const std::vector<UIDRef>& changed)
{
	DocState* const first = StateOf(db);
	const uint64 serial = (first != nil) ? first->fSerial : 0;
	// COUNTED AS A CALL IS (KIDMCPCrossing::DispatchScope - 2026-11-09): from a person's typing this runs outside any call, and a
	//  listener that throws has InDesign show its warning inside it - kesAfterCommand shut InDesign down that way.
	KIDMCPCrossing::DispatchScope scope("a kesAfterTextChange listener");
	gDispatching = true;
	for (size_t i = 0; i < changed.size(); ++i)
	{
		// A LISTENER CAN CLOSE THE DOCUMENT: Forget takes it out at kBeforeCloseDoc, and nothing more is told of it - nor told to a
		//  document opened since at its address (the serial: a listener that closes one and makes another).
		DocState* const st = StateOf(db);
		if (st == nil || st->fSerial != serial)
			break;
		// AND A STORY: a listener told of one story can delete the next one's frame, and its story with it (2026-11-09). Its UID is
		//  not followed then - looked at as Collect does, not instantiated.
		const UID uid = changed[i].GetUID();
		if (!db->IsValidUID(uid) || db->GetClass(uid) != kTextStoryBoss)
			continue;
		InterfacePtr<IScript> script(changed[i], UseDefaultIID());
		InterfacePtr<IScriptEventTarget> target(script, UseDefaultIID());
		if (target == nil)
			continue;
		// Nobody listening on the story, its document or the application: no event is made (IScriptEventTarget.h - the
		// type is the name a script gives addEventListener).
		PMString type("kesAfterTextChange");
		type.SetTranslatable(kFalse);
		if (!target->WillTriggerEventListeners(type, kTrue))
			continue;
		const ErrorCode before = ErrorUtils::PMGetGlobalErrorCode();
		ScriptID prop(p_KIDMCPLastChange);
		target->DispatchScriptEvent(kKIDMCPAfterTextChangeEventScriptElement, &IScriptMutationData::InitMutationEventCallback, &prop);
		// NOTHING A LISTENER LEFT STANDS: DispatchScriptEvent says a cancel or an error only through the global error
		//  code (IScriptEventTarget.h), and one left set rolls back the next command sequence (memory command-sequence-
		//  rollback-on-error).
		if (ErrorUtils::PMGetGlobalErrorCode() != before)
			ErrorUtils::PMSetGlobalErrorCode(before);
	}
	gDispatching = false;
}

/* Every document a listener edited during the dispatch just over, put on the pending list - on the recorder's word, not on
   InDesign's notification (Changed says why). */
void PendListenersEdits()
{
	for (std::map<IDataBase*, DocState>::const_iterator it = gDocs.begin(); it != gDocs.end(); ++it)
		if (it->second.fListenerEdit && std::find(gPending.begin(), gPending.end(), it->first) == gPending.end())
			gPending.push_back(it->first);
}

/* The documents on the pending list looked at now, and again for what their listeners changed. */
void LookAtPending()
{
	if (gDispatching)
		return;		// a listener's own change: looked at once the dispatch is over
	if (gTrialAborting)
		return;		// a trial's step going: looked at once the recorder no longer holds the trial's edits (TrialThrownAway)
	// A LISTENER'S EDIT IS LOOKED AT IN THIS SAME PASS, ON THE RECORDER'S WORD (2026-11-03, the DOM dogfood). InDesign tells
	//  this lazy observer of a listener's first edit inside the dispatch, but not of the one after: measured, a listener that
	//  wrote until its story ended "..." had written two dots when the script's edit returned, and the third came only with
	//  the next command - an unrelated one - to a listener added since. The recorder hears every text command as it is made
	//  (fListenerEdit), so a document its listeners edited is looked at again here whether InDesign has told of it yet or not;
	//  when InDesign does tell, the look finds nothing new (Collect: no edits, the counters already taken).
	// THE CHAIN STOPS ITSELF: the looks that only listeners' edits brought about are counted (fChain), and past eight in a row
	//  the counters are kept but nothing more is told, until an edit of anyone else's (or an undo) comes - so a listener that
	//  always writes ends here, after nine writes. Twenty rounds bound listeners of two documents writing to each other.
	for (int round = 0; round < 20 && !gPending.empty(); ++round)
	{
		std::vector<IDataBase*> now;
		now.swap(gPending);
		for (size_t i = 0; i < now.size(); ++i)
		{
			DocState* const st = StateOf(now[i]);
			if (st == nil)
				continue;
			const bool listenersOnly = st->fListenerEdit && !st->fOtherEdit;
			st->fChain = listenersOnly ? st->fChain + 1 : 0;
			st->fListenerEdit = false;
			st->fOtherEdit = false;
			std::vector<UIDRef> changed;
			Collect(now[i], *st, changed);
			if (!changed.empty() && st->fChain <= 8)
			{
				Dispatch(now[i], changed);
				PendListenersEdits();
			}
		}
	}
	// Twenty rounds over: what is left is not looked at, nor is the history it came in kept for a later look.
	for (size_t i = 0; i < gPending.size(); ++i)
		if (DocState* const left = StateOf(gPending[i]))
			left->fHistory = KIDMCPTextEvents::kHistoryIdle;
	gPending.clear();
}

/* A document's text changed (the observer). */
void Changed(IDataBase* db)
{
	DocState* const told = StateOf(db);
	if (db == nil || told == nil)
		return;
	// Kept with the document: the look can come later than the notification (a listener running, a trial's step going), and
	// the history has gone on by then. ONCE AN UNDO OR A REDO (2026-12-13, measured): the listeners of an undo are called
	// inside the undo, and InDesign tells of what they change themselves before the undo ends - another story's column width
	// was told as undone. So an undo or a redo is the history's word for a document's first look only; what comes after it is
	// read by its counter, as any change no text command made.
	if (gHistory != KIDMCPTextEvents::kHistoryIdle && told->fToldOp != gHistoryOp)
	{
		told->fHistory = gHistory;
		told->fHistoryOp = gHistoryOp;
	}
	if (std::find(gPending.begin(), gPending.end(), db) == gPending.end())
		gPending.push_back(db);
	LookAtPending();
}
}	// anonymous namespace

//========================================================================================
// The observer - lazy, on the document's subject.
//========================================================================================
class KIDMCPTextEventsObserver : public CObserver
{
public:
	KIDMCPTextEventsObserver(IPMUnknown* boss) : CObserver(boss, IID_IKIDMCPTEXTEVENTSOBSERVER) {}
	virtual ~KIDMCPTextEventsObserver() {}

	/** Empty: an undo and a redo reach LazyUpdate only (ISubject.h). */
	virtual void Update(const ClassID& theChange, ISubject* theSubject, const PMIID& protocol, void* changedBy) {}

	virtual void LazyUpdate(ISubject* theSubject, const PMIID& protocol, const LazyNotificationData* data)
	{
		try
		{
			if (protocol != IID_ITEXTMODELCHANGED || theSubject == nil || !IDThreading::IsMainThreadDomain())
				return;
			Changed(::GetDataBase(theSubject));
		}
		catch (...)
		{
			gDispatching = false;	// an exception out of here would travel up through InDesign's notification
		}
	}
};

CREATE_PMINTERFACE(KIDMCPTextEventsObserver, kKIDMCPTextEventsObserverImpl)

//========================================================================================
// The recorder - every text command's post-process (kEditCmdPostProcessService).
//========================================================================================
class KIDMCPTextEditRecorder : public CPMUnknown<ITextCommandPostProcess>
{
public:
	KIDMCPTextEditRecorder(IPMUnknown* boss) : CPMUnknown<ITextCommandPostProcess>(boss) {}
	virtual ~KIDMCPTextEditRecorder() {}

	virtual void InsertPostProcess(ITextModel* model, TextIndex position, const WideString* data, const ILanguage* pLanguage)
	{
		Note(model, position, 0, data != nil ? data->CharCount() : 0);
	}
	virtual void ReplacePostProcess(ITextModel* model, TextIndex position, int32 length, const WideString* data, const ILanguage* pLanguage)
	{
		Note(model, position, length, data != nil ? data->CharCount() : 0);
	}
	virtual void DeletePostProcess(ITextModel* model, TextIndex position, int32 length)
	{
		Note(model, position, length, 0);
	}
	virtual void ApplyStylePostProcess(ITextModel* model, TextIndex position, int32 length, UID styleRef, ClassID whichStrand)
	{
		Touch(model, position, length);
	}
	virtual void ApplyOverridesPostProcess(ITextModel* model, TextIndex position, int32 length, const AttributeBossList* attributes, ClassID whichStrand)
	{
		Touch(model, position, length);
	}
	virtual void ClearOverridesPostProcess(ITextModel* model, TextIndex position, int32 length, const AttributeBossList* attributes, ClassID whichStrand)
	{
		Touch(model, position, length);
	}
	virtual void PastePostProcess(ITextModel* model, TextIndex position, const PasteData* data, int32 subrange)
	{
		Note(model, position, 0, -1);
	}
	/** Find/change's form, and a script's contents (measured: even one replacement comes this way). The list is in
		ascending order of the text before it - each moved by the ones before it. */
	virtual void ReplacePostProcess(ITextModel* model, const boost::shared_ptr<ITextModel::ReplacementList>& replList)
	{
		if (replList.get() == nil)
			return;
		const ITextModel::ReplacementList& list = *replList;
		int32 shift = 0;
		for (size_t i = 0; i < list.size(); ++i)
		{
			const ITextModel::SingleReplacementInfo& r = list[i];
			Note(model, r.fPosition + shift, r.fFoundStringLen, r.fReplacementStringLen);
			shift += r.fReplacementStringLen - r.fFoundStringLen;
		}
	}
	virtual void BeginProcessCommand(ICommand* cmd) {}
	virtual void EndProcessCommand(ICommand* cmd) {}
};

CREATE_PMINTERFACE(KIDMCPTextEditRecorder, kKIDMCPTextEditRecorderImpl)

//========================================================================================
// Attaching, letting go, answering.
//========================================================================================
void KIDMCPTextEvents::Attach(IDataBase* db)
{
	if (db == nil || !IDThreading::IsMainThreadDomain())
		return;
	InterfacePtr<ISubject> subject(db, db->GetRootUID(), IID_ISUBJECT);
	InterfacePtr<IObserver> observer(db, db->GetRootUID(), IID_IKIDMCPTEXTEVENTSOBSERVER);
	if (subject == nil || observer == nil)
		return;
	if (!subject->IsAttached(ISubject::kLazyAttachment, observer, IID_ITEXTMODELCHANGED, IID_IKIDMCPTEXTEVENTSOBSERVER))
		subject->AttachObserver(ISubject::kLazyAttachment, observer, IID_ITEXTMODELCHANGED, IID_IKIDMCPTEXTEVENTSOBSERVER);
	// Nothing is read of it: its stories are counted as they are edited (Collect).
	DocState& st = gDocs[db];
	st = DocState();
	st.fSerial = ++gSerial;
}

void KIDMCPTextEvents::HistoryIs(History now)
{
	if (now != kHistoryIdle)
		++gHistoryOp;
	gHistory = now;
}

void KIDMCPTextEvents::Forget(IDataBase* db)
{
	if (db == nil)
		return;
	gDocs.erase(db);
	gPending.erase(std::remove(gPending.begin(), gPending.end(), db), gPending.end());
	InterfacePtr<ISubject> subject(db, db->GetRootUID(), IID_ISUBJECT);
	InterfacePtr<IObserver> observer(db, db->GetRootUID(), IID_IKIDMCPTEXTEVENTSOBSERVER);
	if (subject != nil && observer != nil
		&& subject->IsAttached(ISubject::kLazyAttachment, observer, IID_ITEXTMODELCHANGED, IID_IKIDMCPTEXTEVENTSOBSERVER))
		subject->DetachObserver(ISubject::kLazyAttachment, observer, IID_ITEXTMODELCHANGED, IID_IKIDMCPTEXTEVENTSOBSERVER);
}

void KIDMCPTextEvents::LastChange(IScript* story, ScriptData& out)
{
	Told t;
	const UIDRef ref = ::GetUIDRef(story);
	DocState* const st = StateOf(ref.GetDataBase());
	if (st != nil)
	{
		std::map<UID, Told>::const_iterator it = st->fTold.find(ref.GetUID());
		if (it != st->fTold.end())
			t = it->second;
	}
	PMString how;
	how.SetUTF8String(t.fHow);
	how.SetTranslatable(kFalse);
	ScriptListData list;
	ScriptData h;
	h.SetWideString(WideString(how));
	list.push_back(h);
	ScriptData s, e, r;
	s.SetInt32(t.fStart);
	e.SetInt32(t.fEnd);
	r.SetInt32(t.fRemoved);
	list.push_back(s);
	list.push_back(e);
	list.push_back(r);
	out = ScriptData(list);
}

uint32 KIDMCPTextEvents::StoryVersion(IDataBase* db, UID story, uint32 changeCountNow)
{
	DocState* const st = StateOf(db);
	if (st == nil)
		return changeCountNow;
	Account(*st, story, changeCountNow);
	return st->fVersions[story].fVersion;
}

uint32 KIDMCPTextEvents::DocumentVersion(IDataBase* db)
{
	DocState* const st = StateOf(db);
	const uint64 generation = KIDMCPCmdWatch::Generation(db);
	if (st == nil)
		return static_cast<uint32>(generation);
	InterfacePtr<IDocument> doc(db, (db != nil) ? db->GetRootUID() : kInvalidUID, UseDefaultIID());
	const KIDMCPHistorySeal::Seal seal = KIDMCPHistorySeal::Read(doc);
	const KIDMCPHistorySeal::Seal& was = st->fDocSeal;
	// (A history that cannot be read is taken as moved: a reading that says "changed" for nothing is the side to err on.)
	const bool undoneOrRedone = !seal.fRead || !was.fRead
		|| seal.fRedo > was.fRedo									// an undo
		|| (seal.fRedo < was.fRedo && seal.fUndo > was.fUndo)		// a redo
		|| (seal.fRedo == was.fRedo && seal.fRedo > 0 && seal.fTopRedo != was.fTopRedo);	// an undo and a redo of others
	if (!st->fDocKnown)
		st->fDocKnown = true;
	else if (generation != st->fDocGeneration || undoneOrRedone)
		++st->fDocVersion;
	st->fDocGeneration = generation;
	st->fDocSeal = seal;
	return st->fDocVersion;
}

namespace
{
/* What the recorder held of one document as a trial's step began (TrialBegan). */
struct TrialHeld
{
	uint64					fSerial;
	std::map<UID, Edits>	fEdits;
	bool					fListenerEdit;
	bool					fOtherEdit;
	TrialHeld() : fSerial(0), fListenerEdit(false), fOtherEdit(false) {}
};
std::map<IDataBase*, TrialHeld>	gTrialHeld;		// while a trial's step is open (a trial cannot hold another)
bool							gTrialOn = false;

/* WHAT INDESIGN TOLD OF WHILE THE STEP WENT, LOOKED AT NOW (2026-12-13). A trial that reads what is composed after typing
   (measured: story.lines.length) is told of as its step is rolled back - while the recorder still held the trial's edit, so
   the story was told "edit 0-1" of a text that stood as before, and stayed so. Changed keeps such a document pending
   (gTrialAborting); here the recorder holds what it held before the trial, and a story whose counter is as it was is told
   nothing. Nothing may leave this: a trial's step is ended from its destructor too (KIDMCPTrial::Step). */
void LookAtPendingFromATrial()
{
	try
	{
		LookAtPending();
	}
	catch (...)
	{
		gDispatching = false;
	}
}
}

void KIDMCPTextEvents::TrialBegan()
{
	gTrialHeld.clear();
	for (std::map<IDataBase*, DocState>::const_iterator it = gDocs.begin(); it != gDocs.end(); ++it)
	{
		TrialHeld& h = gTrialHeld[it->first];
		h.fSerial = it->second.fSerial;
		h.fEdits = it->second.fEdits;
		h.fListenerEdit = it->second.fListenerEdit;
		h.fOtherEdit = it->second.fOtherEdit;
	}
	gTrialOn = true;
	gTrialAborting = false;		// a step before this one that never came to its end does not hold the looks back
}

void KIDMCPTextEvents::TrialAborting()
{
	gTrialAborting = gTrialOn;
}

void KIDMCPTextEvents::TrialThrownAway()
{
	gTrialAborting = false;
	if (!gTrialOn)
		return;
	for (std::map<IDataBase*, DocState>::iterator it = gDocs.begin(); it != gDocs.end(); ++it)
	{
		DocState& st = it->second;
		const std::map<IDataBase*, TrialHeld>::const_iterator held = gTrialHeld.find(it->first);
		if (held != gTrialHeld.end() && held->second.fSerial == st.fSerial)
		{
			st.fEdits = held->second.fEdits;
			st.fListenerEdit = held->second.fListenerEdit;
			st.fOtherEdit = held->second.fOtherEdit;
		}
		else
		{
			// A document opened during the trial (it stays open): what was edited in it went with the step.
			st.fEdits.clear();
			st.fListenerEdit = false;
			st.fOtherEdit = false;
		}
	}
	gTrialHeld.clear();
	gTrialOn = false;
	LookAtPendingFromATrial();
}

void KIDMCPTextEvents::TrialKept()
{
	gTrialAborting = false;
	gTrialHeld.clear();
	gTrialOn = false;
	LookAtPendingFromATrial();
}

// End, KIDMCPTextEvents.cpp.
