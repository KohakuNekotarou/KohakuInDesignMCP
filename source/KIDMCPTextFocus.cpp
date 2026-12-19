//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a text_focus mark's text focus of KIDMCP's own class. See KIDMCPTextFocus.h.
//
//  ANOTHER PLUG-IN'S CODE, COPIED WORD FOR WORD BUT THE NAMES (and no test build's trace in
//  ResetView) - every rule below was measured there and in a test plug-in, and is not KIDMCP's to change on its own:
//
//  THE RANGE IS A SNAPSHOT VIEW INTERFACE (CViewInterface.h, its ten steps): every change the focus manager makes
//  (Inserted / Deleted / Update) and every PreDirtyFocus marks it dirty FIRST - with PreDirtyViewInterface, the public
//  function PersistUtils.h gives for a view interface (CViewInterface's own PreDirty is noted "For internal use") - so
//  the database it targets keeps the range of before the change with that step: an Undo reads it back, a Redo the range
//  of after. Initialize and SetRange do not mark: making a focus is no change of the document, and the header leaves
//  the PreDirtyFocus before a SetRange to its caller (ITextFocus.h).
//
//  HOW A RANGE MOVES. InDesign's rules for its own focus are written nowhere; these are a test plug-in's, measured the same as
//  InDesign's on typing before, inside and at the start of a range and on a delete across its end, and closer than
//  InDesign's on a Change All (its focus took in a character written at its end - the spike note, S9):
//    - an insert before the range, or at its start, moves it on; inside it, it grows; at its end, nothing. A caret at
//      the insert point goes with the text it leans on (forward = the text after it).
//    - a delete: each end clipped to the deleted part (an end inside it goes to the part's start).
//
//  THE MODEL IS HELD (AddRef at Initialize, Release in the destructor), as InDesign's own focus holds it. InDesign
//  purges a story nobody holds - on a switch between documents among other times - and tells its foci nothing
//  (no DeRegisterFromModel): measured in a test plug-in after another plug-in crashed with a raw pointer here (2026-10-14).
//  Held, the story stays in memory with its focus
//  manager, so the focus also goes on following the edits.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IPMStream.h"
#include "ITextFocus.h"
#include "ITextFocusManager.h"
#include "ITextModel.h"

// General includes:
#include "CViewInterface.h"
#include "PersistUtils.h"		// PreDirtyViewInterface, GetClass
#include "RangeData.h"

// Project includes:
#include "KIDMCPID.h"
#include "KIDMCPTextFocus.h"

/** A text_focus mark's text focus that the person's Undo and Redo put back. See KIDMCPTextFocus.h.
*/
class KIDMCPTextFocusImpl : public CViewInterface<ITextFocus>
{
public:
	KIDMCPTextFocusImpl(IPMUnknown* boss);
	virtual ~KIDMCPTextFocusImpl() { LetModelGo(); }

	virtual void		Initialize(ITextModel* model, const RangeData& range);
	virtual ITextModel*	QueryModel() const;
	virtual void		PreDirtyFocus();
	virtual void		SetRange(bool16 allowNotify, const RangeData& range, bool16 excludeCacheEnd = kTrue);
	virtual RangeData	GetCurrentRange() const;
	virtual TextIndex	GetStart(RangeData::Lean* lean) const;
	virtual TextIndex	GetEnd() const;
	virtual bool16		IsRange() const;
	virtual uint32		Length() const;
	virtual void		Inserted(TextIndex start, int32 count, bool16 allowNotify);
	virtual void		Deleted(TextIndex start, int32 count, bool16 allowNotify);
	virtual void		Update(const ITextFocusManager::FocusUpdateInfoList& updateInfoList, bool16 allowNotify);
	virtual void		NotifyChanged(bool16 excludeCacheEnd = kTrue);
	virtual void		DeRegisterFromModel(void);

	/** The snapshot: the range and its lean. Not the model (a focus never moves to another one), and not the lost mark
	    (an Undo must not take it down). */
	void SnapshotReadWrite(IPMStream* s, ImplementationID prop);

	/** An Undo or a Redo this focus holds no snapshot for (CViewInterface.h, step 9: "forcibly rebuild the data") - what
	    it would rebuild from is gone, so it is marked lost for good. */
	void ResetView(ImplementationID prop);

	bool IsLost() const { return fLost; }

private:
	void Take(const RangeData& range);
	void LetModelGo() { if (fHeld && fModel != nil) fModel->Release(); fHeld = false; }
	void ApplyInsert(TextIndex at, int32 count);
	void ApplyDelete(TextIndex at, int32 count);

	ITextModel*	fModel;		// AddRef'd while fHeld (Initialize) - see the file's head
	TextIndex	fStart;
	TextIndex	fEnd;
	int32		fLean;		// a RangeData::Lean
	bool		fLost;		// ResetView came - outside the snapshot
	bool		fHeld;		// fModel holds a reference of ours
};

CREATE_VIEW_PMINTERFACE(KIDMCPTextFocusImpl, kKIDMCPTextFocusImpl)

KIDMCPTextFocusImpl::KIDMCPTextFocusImpl(IPMUnknown* boss)
	: CViewInterface<ITextFocus>(boss), fModel(nil), fStart(0), fEnd(0), fLean(RangeData::kLeanForward), fLost(false), fHeld(false)
{
}

void KIDMCPTextFocusImpl::Initialize(ITextModel* model, const RangeData& range)
{
	// Held (the file's head): a story nobody holds is purged with no word to its foci.
	LetModelGo();
	fModel = model;
	if (fModel != nil)
	{
		fModel->AddRef();
		fHeld = true;
	}
	Take(range);
}

ITextModel* KIDMCPTextFocusImpl::QueryModel() const
{
	if (fModel != nil)
		fModel->AddRef();
	return fModel;
}

void KIDMCPTextFocusImpl::PreDirtyFocus()
{
	::PreDirtyViewInterface(this);
}

void KIDMCPTextFocusImpl::SetRange(bool16 /*allowNotify*/, const RangeData& range, bool16 /*excludeCacheEnd*/)
{
	Take(range);
}

RangeData KIDMCPTextFocusImpl::GetCurrentRange() const
{
	return RangeData(fStart, fEnd, static_cast<RangeData::Lean>(fLean));
}

TextIndex KIDMCPTextFocusImpl::GetStart(RangeData::Lean* lean) const
{
	if (lean != nil)
		*lean = static_cast<RangeData::Lean>(fLean);
	return fStart;
}

TextIndex KIDMCPTextFocusImpl::GetEnd() const
{
	return fEnd;
}

bool16 KIDMCPTextFocusImpl::IsRange() const
{
	return fEnd > fStart ? kTrue : kFalse;
}

uint32 KIDMCPTextFocusImpl::Length() const
{
	return static_cast<uint32>(fEnd - fStart);
}

void KIDMCPTextFocusImpl::Inserted(TextIndex start, int32 count, bool16 /*allowNotify*/)
{
	::PreDirtyViewInterface(this);
	ApplyInsert(start, count);
}

void KIDMCPTextFocusImpl::Deleted(TextIndex start, int32 count, bool16 /*allowNotify*/)
{
	::PreDirtyViewInterface(this);
	ApplyDelete(start, count);
}

void KIDMCPTextFocusImpl::Update(const ITextFocusManager::FocusUpdateInfoList& updateInfoList, bool16 /*allowNotify*/)
{
	// A series of changes at one time - a Change All (ITextFocusManager.h) - taken in their order.
	::PreDirtyViewInterface(this);
	for (ITextFocusManager::FocusUpdateInfoList::const_iterator it = updateInfoList.begin(); it != updateInfoList.end(); ++it)
	{
		if (it->fUpdateType == ITextFocusManager::kInserted)
			ApplyInsert(it->fStart, it->fLen);
		else if (it->fUpdateType == ITextFocusManager::kDeleted)
			ApplyDelete(it->fStart, it->fLen);
	}
}

void KIDMCPTextFocusImpl::NotifyChanged(bool16 /*excludeCacheEnd*/)
{
	// The focus cache of a selection is told here; a mark's focus is drawn by no one and has no cache to tell.
}

void KIDMCPTextFocusImpl::DeRegisterFromModel(void)
{
	// OFF ITS MANAGER'S LIST, BY ITSELF - the caller counts on it. The manager's DeRegisterTextFoci (InDesign's own, when a
	// story is let go - an Undo of the step that made it, among others) is "while my list is not empty, call the first one's
	// DeRegisterFromModel" and nothing else: a focus that stays listed keeps InDesign's main thread spinning for good. That was
	// another plug-in's hang of 2026-11-05 (a Table search, then an Undo), in the class this one is a copy of.
	// RemoveFocus only takes the pointer out of the list (no Release, no call back into this focus), so this focus is whole after it.
	// The model is forgotten first, so a second call finds nothing to do.
	ITextModel* const model = fModel;
	fModel = nil;
	fHeld = false;
	if (model == nil)
		return;
	InterfacePtr<ITextFocusManager> manager(model, UseDefaultIID());
	if (manager != nil)
		manager->RemoveFocus(this);
	// Forgotten, not released: this can come while the model is being taken down, and a Release into it then would be
	// the very crash the hold is there to prevent - a count left unreleased is the lesser harm.
}

void KIDMCPTextFocusImpl::SnapshotReadWrite(IPMStream* s, ImplementationID /*prop*/)
{
	int32 start = fStart, end = fEnd, lean = fLean;
	s->XferInt32(start);
	s->XferInt32(end);
	s->XferInt32(lean);
	if (s->IsReading())
	{
		fStart = start;
		fEnd = end;
		fLean = lean;
	}
}

void KIDMCPTextFocusImpl::ResetView(ImplementationID /*prop*/)
{
	fLost = true;
}

void KIDMCPTextFocusImpl::Take(const RangeData& range)
{
	RangeData::Lean lean = RangeData::kLeanForward;
	fStart = range.Start(&lean);
	fEnd = range.End();
	fLean = static_cast<int32>(lean);
}

void KIDMCPTextFocusImpl::ApplyInsert(TextIndex at, int32 count)
{
	if (count <= 0)
		return;
	const bool caret = (fStart == fEnd);
	const bool leansOn = (fLean == RangeData::kLeanForward);
	if (fStart > at || (fStart == at && (!caret || leansOn)))
		fStart += count;
	if (fEnd > at || (caret && fEnd == at && leansOn))
		fEnd += count;
}

void KIDMCPTextFocusImpl::ApplyDelete(TextIndex at, int32 count)
{
	if (count <= 0)
		return;
	const TextIndex stop = at + count;
	fStart = (fStart <= at) ? fStart : (fStart >= stop ? fStart - count : at);
	fEnd = (fEnd <= at) ? fEnd : (fEnd >= stop ? fEnd - count : at);
}

//----------------------------------------------------------------------------------------

bool KIDMCPTextFocus::IsLost(const ITextFocus* focus)
{
	// Our class's implementation, read only once the class says it is ours (the same plug-in's own class).
	if (focus == nil || ::GetClass(focus) != kKIDMCPTextFocusBoss)
		return false;
	return static_cast<const KIDMCPTextFocusImpl*>(focus)->IsLost();
}

// End, KIDMCPTextFocus.cpp.
