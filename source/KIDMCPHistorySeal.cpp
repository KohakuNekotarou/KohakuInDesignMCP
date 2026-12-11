//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - a document's undo history, or the application's, reduced to a seal. See
//  KIDMCPHistorySeal.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "ICmdHistory.h"
#include "ICommandProcessor.h"
#include "IDocument.h"
#include "ISession.h"
#include "PMString.h"

#include "KIDMCPHistorySeal.h"


namespace
{

/** The seal of the history ICmdHistory keeps for `target`. */
KIDMCPHistorySeal::Seal ReadTarget(const UIDRef& target)
{
	KIDMCPHistorySeal::Seal seal;

	ISession* const session = GetExecutionContextSession();
	if (session == nil)
		return seal;
	InterfacePtr<ICommandProcessor> processor(session->QueryCommandProcessor());
	if (processor == nil)
		return seal;
	InterfacePtr<ICmdHistory> history(processor, UseDefaultIID());
	if (history == nil)
		return seal;

	seal.fUndo = history->GetUndoStepCount(target);
	seal.fRedo = history->GetRedoStepCount(target);
	if (seal.fUndo > 0)
	{
		PMString name;
		history->GetNthUndoStepName(&name, 0, target);
		name.SetTranslatable(kFalse);		// compared, never shown - the key is as good as the sentence
		seal.fTopUndo = name.GetUTF8String();
	}
	if (seal.fRedo > 0)
	{
		PMString name;
		history->GetNthRedoStepName(&name, 0, target);
		name.SetTranslatable(kFalse);
		seal.fTopRedo = name.GetUTF8String();
	}
	seal.fRead = true;
	return seal;
}

}	// anonymous namespace


KIDMCPHistorySeal::Seal KIDMCPHistorySeal::Read(IDocument* doc)
{
	// THE DOCUMENT IS NAMED, never UIDRef::gNull - ICmdHistory.h says gNull no longer means the front document.
	return (doc != nil) ? ReadTarget(::GetUIDRef(doc)) : Seal();
}


bool KIDMCPHistorySeal::Unchanged(const Seal& kept, IDocument* doc)
{
	return Same(kept, Read(doc));
}


KIDMCPHistorySeal::Seal KIDMCPHistorySeal::ReadApplication()
{
	// gNull ON PURPOSE: "the application defaults document will be used as the target" (ICmdHistory.h).
	return ReadTarget(UIDRef::gNull);
}


std::vector<std::string> KIDMCPHistorySeal::ApplicationStepNames(int count)
{
	std::vector<std::string> names;
	ISession* const session = GetExecutionContextSession();
	InterfacePtr<ICommandProcessor> processor((session != nil) ? session->QueryCommandProcessor() : nil);
	InterfacePtr<ICmdHistory> history(processor, UseDefaultIID());
	if (history == nil)
		return names;
	const int32 held = history->GetUndoStepCount(UIDRef::gNull);
	for (int32 i = 0; i < held && i < count; ++i)
	{
		PMString name;
		history->GetNthUndoStepName(&name, i, UIDRef::gNull);
		// TRANSLATED, as verify action=history's are (KIDMCPVerify.cpp, ReadHistory): the step arrives as a key, and the
		//  person's Edit menu shows the sentence.
		name.Translate();
		names.push_back(name.GetUTF8String());
	}
	return names;
}

// End, KIDMCPHistorySeal.cpp.
