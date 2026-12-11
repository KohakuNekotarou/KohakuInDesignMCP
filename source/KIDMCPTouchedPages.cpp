//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP - which pages a change touched or recomposed. See KIDMCPTouchedPages.h.
//
//  MOVED, NOT REWRITTEN (2026-10-12): the page lookup, the story walk, the page table and the three
//  gates on the dirty set are KIDMCPPixelRun's, as measured there (its history is in git). What went
//  is everything about photographs - the resolution budget, the rounds, the comparison.
//
//  NOTHING THAT TRAVELS TO THE CALLER CARRIES A NON-ASCII CHARACTER - only the comments do.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPTouchedPages.h"

// Interface includes:
#include "IActiveContext.h"			// GetContextDocument - the same door verify uses
#include "IDataBase.h"				// GetClass - "is this UID still there, and what is it?"
#include "IDocument.h"
#include "IFrameList.h"				// the frames of one story = the pages text can spill onto
#include "IGraphicFrameData.h"		// GetTextContentUID - a spline's text content is a child
#include "IHierarchy.h"				// GetSpreadUID / what GetOwnerPageUID takes
#include "ILayoutUtils.h"			// GetOwnerPageUID - any page item -> its page
#include "IMasterPage.h"			// GetMasterSpreadUID - which layout pages show a dirtied master (2026-10-13)
#include "IMasterSpread.h"			// GetName - and what that master is called
#include "IMultiColumnTextFrame.h"	// QueryTextModel
#include "IMainItemTOPData.h"		// text on a path: the path's own text (2026-11-08 - SnpManipulateTextOnPath's route)
#include "ITOPFrameData.h"
#include "IPageItemTypeUtils.h"		// IsGroup / IsTextFrame - ShapeWord
#include "IPageList.h"				// GetPageString - a page's LABEL, which is not its index
#include "IPathGeometry.h"			// ShapeWord - the path the shape is read from
#include "IPathUtils.h"				// IsLine / IsRectangle / IsOval / IsPolygon
#include "IPageItemName.h"			// GetPageItemName - NameOf (expect matches a page item's name, 2026-11-03)
#include "IScript.h"
#include "IScriptLabel.h"
#include "ScriptingID.h"			// IID_ISCRIPTPERSIST				// GetTag - LabelOf (a page item carries IScript, not a bare IScriptLabel)
#include "ISectionList.h"			// GetNthSectionUID - which section a page is in (2026-10-13)
#include "ISession.h"
#include "ISpread.h"
#include "ISpreadList.h"
#include "ITableTextContainer.h"	// QueryTextModel - a table's story (2026-10-13)
#include "ITextFrameColumn.h"		// QueryTextModel, from a frame in a frame list
#include "ITextModel.h"				// QueryFrameList - the story -> its frames
#include "ITOPSplineData.h"			// GetMainSplineItemUID - the path a story on a path runs on (HolderOfStory)
#include "ITextUtils.h"				// GetPageUIDRef - the purpose-built text-frame route

// General includes:
#include "GroupID.h"				// kGroupItemBoss - ShapeWord
#include "PMString.h"
#include "SplineID.h"				// kSplineItemBoss - ShapeWord
#include "TextOnPathID.h"			// kTOPSplineItemBoss - HolderOfStory
#include "SpreadID.h"				// kPageBoss - what an owner UID has to be to be a page
#include "Utils.h"

#include <algorithm>				// lower_bound - PageSetChange's longest run in order
#include <cstdio>					// snprintf - a class number in hex
#include <cstdlib>					// strtoul - the "u<hex>" keys
#include <map>
#include <set>
#include <sstream>
#include <vector>

// Project includes:
#include "KIDMCPCmdWatch.h"			// which objects the change touched


UID KIDMCPTouchedPages::PageOfItem(IDataBase* db, UID uid)
{
	if (db == nil || uid == kInvalidUID)
		return kInvalidUID;

	// GetClass answers kInvalidClass for a UID that was deleted (IDataBase.h) - the cheap existence
	// test everything below depends on.
	const ClassID what = db->GetClass(uid);
	if (what == kInvalidClass)
		return kInvalidUID;
	if (what == kPageBoss)
		return uid;

	// Not (yet) under a spread: asked nothing - see the header.
	{
		InterfacePtr<IHierarchy> placed(db, uid, UseDefaultIID());
		if (placed != nil && placed->GetSpreadUID() == kInvalidUID)
			return kInvalidUID;
	}

	// The text route only for what it is documented to take: an object that carries ITextFrameColumn.
	{
		InterfacePtr<ITextFrameColumn> column(db, uid, UseDefaultIID());
		Utils<ITextUtils> textUtils;
		if (column != nil && textUtils.Exists())
		{
			const UIDRef pageRef = textUtils->GetPageUIDRef(UIDRef(db, uid));
			if (pageRef.GetUID() != kInvalidUID && db->GetClass(pageRef.GetUID()) == kPageBoss)
				return pageRef.GetUID();
		}
	}

	InterfacePtr<IHierarchy> hier(db, uid, UseDefaultIID());
	Utils<ILayoutUtils> layoutUtils;
	if (hier != nil && layoutUtils.Exists())
	{
		const UID owner = layoutUtils->GetOwnerPageUID(hier);
		if (owner != kInvalidUID && db->GetClass(owner) == kPageBoss)
			return owner;
	}

	return kInvalidUID;
}


std::string KIDMCPTouchedPages::ShapeWord(IDataBase* db, UID uid)
{
	if (db == nil || uid == kInvalidUID)
		return std::string();
	const ClassID cls = db->GetClass(uid);
	if (cls != kSplineItemBoss && cls != kGroupItemBoss)
		return std::string();

	const UIDRef ref(db, uid);
	Utils<IPageItemTypeUtils> types;
	if (types.Exists() && types->IsGroup(ref))
		return "Group";
	if (types.Exists() && types->IsTextFrame(ref))
		return "TextFrame";

	// IN THIS ORDER: a rectangle is also a polygon ("a closed path with only line segments" - IPathUtils.h).
	InterfacePtr<IPathGeometry> path(db, uid, UseDefaultIID());
	Utils<IPathUtils> paths;
	if (path != nil && paths.Exists())
	{
		if (paths->IsLine(path))
			return "GraphicLine";
		if (paths->IsRectangle(path))
			return "Rectangle";
		if (paths->IsOval(path))
			return "Oval";
		if (paths->IsPolygon(path))
			return "Polygon";
		// AN OPEN PATH IS A GraphicLine, as the DOM names it, whatever its points (2026-11-02, used for a recording: a line of
		//  three points read "PageItem" - IsLine is a straight one of two).
		if (path->GetNumPaths() > 0 && !path->IsPathClosed(0))
			return "GraphicLine";
	}
	return "PageItem";
}


std::string KIDMCPTouchedPages::LabelOf(IDataBase* db, UID uid)
{
	if (db == nil || uid == kInvalidUID)
		return std::string();
	InterfacePtr<IScript> script(db, uid, UseDefaultIID());
	if (script != nil)
	{
		PMString tag = script->GetTag();
		tag.SetTranslatable(kFalse);
		return tag.GetUTF8String();
	}
	// A table's script object is a proxy, and kTableModelBoss has no IID_ISCRIPT: what holds its label answers to IID_ISCRIPTPERSIST (measured 2026-11-01; no header gives its type, and it is an IScriptLabel).
	InterfacePtr<IScriptLabel> label(db, uid, IID_ISCRIPTPERSIST);
	if (label == nil)
		return std::string();
	PMString tag = label->GetTag();
	tag.SetTranslatable(kFalse);
	return tag.GetUTF8String();
}


namespace
{
/* The page item a story's first frame stands in - the frame, up its column to its spline - or kInvalidUID. TEXT ON A PATH
   (2026-11-03, measured with a probe): its frame
   stands kTOPFrameItemBoss > kMultiColumnItemBoss > kTOPSplineItemBoss > the spread layer - the path a person drew and
   labelled is not above it at all; the text's own spline names it (ITOPSplineData::GetMainSplineItemUID). A run_extendscript
   expect= naming the path's label read the path's story as NOT EXPECTED until then. */
UID HolderOfStory(IDataBase* db, UID story)
{
	if (db == nil || story == kInvalidUID)
		return kInvalidUID;
	InterfacePtr<ITextModel> model(db, story, UseDefaultIID());
	InterfacePtr<IFrameList> frames((model != nil) ? model->QueryFrameList() : nil);
	if (frames == nil || frames->GetFrameCount() == 0)
		return kInvalidUID;
	UID at = frames->GetNthFrameUID(0);
	for (int level = 0; level < 4 && at != kInvalidUID; ++level)
	{
		const ClassID cls = db->GetClass(at);
		if (cls == kSplineItemBoss)
			return at;
		if (cls == kTOPSplineItemBoss)
		{
			InterfacePtr<ITOPSplineData> top(db, at, UseDefaultIID());
			const UID path = (top != nil) ? top->GetMainSplineItemUID() : kInvalidUID;
			return (path != kInvalidUID && db->IsValidUID(path)) ? path : kInvalidUID;
		}
		InterfacePtr<IHierarchy> hier(db, at, UseDefaultIID());
		at = (hier != nil) ? hier->GetParentUID() : kInvalidUID;
	}
	return kInvalidUID;
}
}	// anonymous namespace

std::string KIDMCPTouchedPages::LabelOfStory(IDataBase* db, UID story)
{
	const UID holder = HolderOfStory(db, story);
	return (holder != kInvalidUID) ? LabelOf(db, holder) : std::string();
}


std::string KIDMCPTouchedPages::NameOf(IDataBase* db, UID uid)
{
	if (db == nil || uid == kInvalidUID || !db->IsValidUID(uid))
		return std::string();
	UID at = uid;
	// A story is named by the page item it starts in - its frame's spline, or the path its text runs on (HolderOfStory). (Until
	// 2026-11-03 a walk that found no kSplineItemBoss in four levels read the name of whatever it had reached.)
	InterfacePtr<ITextModel> model(db, uid, UseDefaultIID());
	if (model != nil)
	{
		at = HolderOfStory(db, uid);
		if (at == kInvalidUID)
			return std::string();
	}
	InterfacePtr<IPageItemName> name(db, at, UseDefaultIID());
	if (name == nil)
		return std::string();
	PMString text = name->GetPageItemName();
	text.SetTranslatable(kFalse);
	return text.GetUTF8String();
}


bool KIDMCPTouchedPages::UidFromKey(const std::string& key, UID& out)
{
	if (key.size() < 2 || (key[0] != 'u' && key[0] != 'U'))
		return false;

	char* end = nil;
	const unsigned long value = ::strtoul(key.c_str() + 1, &end, 16);
	if (end == nil || *end != '\0' || value == 0)
		return false;

	out = UID(static_cast<uint32>(value));
	return true;
}



// End, KIDMCPTouchedPages.cpp.
