//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - the part of KIDMCPValuesTool both editions build: the stories an edit left
//  damaged, composed before a read, so the read runs no command of its own (KIDMCPIndex, KIDMCPXPathTool); and the task
//  start's every value - what app.kesTaskChanges() compares in both editions, and task_diff in the MCP one. See
//  KIDMCPValuesTool.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IApplication.h"			// TaskChanges - the task start's document among the open ones
#include "IDataBase.h"
#include "IDocument.h"
#include "IDocumentList.h"
#include "IFrameList.h"				// a story an edit left damaged
#include "IFrameListComposer.h"
#include "ISession.h"
#include "IStoryList.h"
#include "ITextModel.h"
#include "IWaxStrand.h"
#include "TextID.h"					// kFrameListBoss

#include "KIDMCPValuesTool.h"


namespace
{


}	// anonymous namespace


/* Each story of the document an edit left damaged, composed (the way KIDMCPRunInStyles' ComposeIfDamaged does one). */
void KIDMCPValuesTool::ComposeWhatEditsLeftDamaged(IDocument* doc)
{
	if (doc == nil)
		return;
	IDataBase* const db = ::GetDataBase(doc);
	InterfacePtr<IStoryList> stories(doc, UseDefaultIID());
	if (db == nil || stories == nil)
		return;
	IDataBase::SaveRestoreModifiedState keepClean(db);
	for (int32 i = 0; i < stories->GetAllTextModelCount(); ++i)
	{
		InterfacePtr<ITextModel> model(stories->GetNthTextModelUID(i), UseDefaultIID());
		if (model == nil)
			continue;
		InterfacePtr<IWaxStrand> strand(static_cast<IWaxStrand*>(model->QueryStrand(kFrameListBoss, IID_IWAXSTRAND)));
		InterfacePtr<IFrameList> frames(strand, UseDefaultIID());
		// Asked whatever the frame list says of its damage: inside an abortable step it says none after a frame was resized
		// (KIDMCPMissingGlyphs.cpp, StoryToRead).
		if (frames == nil)
			continue;
		InterfacePtr<IFrameListComposer> composer(frames, UseDefaultIID());
		if (composer != nil)
			composer->RecomposeThruLastFrame();
	}
}

