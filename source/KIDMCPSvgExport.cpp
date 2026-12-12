//========================================================================================
//
//  KIDMCPSvgExport.cpp - see KIDMCPSvgExport.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IAttrReport.h"				// what a text attribute is applied as
#include "IBoundsData.h"				// kTransformPageItemsCmdBoss's bounds checking - the layer panel's own way
#include "ICommand.h"
#include "ICreateOutlinesUtils.h"		// CreateCOFrameCmd, FilterUIDList - InDesign's own Type > Create Outlines, over frames
#include "IDataBase.h"
#include "IGeometry.h"
#include "IGraphicFrameData.h"			// GetTextContentUID - a frame that holds text
#include "IHierarchy.h"
#include "IHierarchyUtils.h"			// RemoveFromHierarchy / AddToHierarchy - an outline into its frame's group
#include "IMultiColumnTextFrame.h"		// a text frame's story
#include "IPageItemTypeUtils.h"			// IsGroup
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ISVGExportCommandData.h"
#include "ISVGExportPreferences.h"
#include "ISpreadLayer.h"				// an outline put above a frame that stands on a layer of the spread
#include "ISwatchUtils.h"				// GetNoneSwatchUID - the text made to draw nothing
#include "ISysFileData.h"
#include "ITextAttrUID.h"				// kTextAttrColorBoss / kTextAttrStrokeColorBoss
#include "ITextModel.h"
#include "ITextModelCmds.h"				// ApplyCmd
#include "ITextStoryThread.h"
#include "ITextUtils.h"					// CollectOwnedItems - the frames anchored in a text
#include "ITransformCmdData.h"			// TransformTo - an outline kept where it was when its parent changes
#include "ITransformFacade.h"			// GetItemsTransform
#include "AttributeBossList.h"
#include "CmdUtils.h"
#include "CreateObject.h"				// CreateObject2 - how an attribute boss is made
#include "ErrorUtils.h"
#include "GenericID.h"					// kTransformPageItemsCmdBoss
#include "OwnedItemDataList.h"
#include "PersistUtils.h"				// ::GetUIDRef
#include "RangeData.h"
#include "ScriptData.h"
#include "SVGExportID.h"
#include "TextAttrID.h"					// kTextAttrColorBoss, kTextAttrStrokeColorBoss
#include "TextID.h"						// kCharAttrStrandBoss
#include "TransformUtils.h"
#include "UIDList.h"
#include "Utils.h"

#include "KIDMCPImageExport.h"			// FileToWrite, WideOf, FileOf - the file a writer is given
#include "KIDMCPScriptingDefs.h"
#include "KIDMCPSvgExport.h"
#include "KIDMCPTableWhere.h"			// TextFrameAt - the frame an anchored frame's anchor is laid out in
#include "KIDMCPTrial.h"				// StepOpen - the outlined export is refused inside a trial's step
#include "KIDMCPWriteSafely.h"			// MakeBeside / PutInPlace - the file written beside, then put in place

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

#include <windows.h>					// DeleteFileW, GetFileAttributesExW - the file beside

namespace
{

/** One more page item of the same document into the list - once. False when it is not one, or - `spread` not kInvalidUID -
	when it stands on another spread than that one: the exporter writes the items of ONE spread and leaves the others out
	without a word (measured 2026-11-10: an item of the next page given with one of this, the file held this page's alone).
	`spread` is set to the first item's. */
bool AddItem(const UIDRef& item, IDataBase* db, std::vector<UID>& items, UID& spread)
{
	if (item.GetDataBase() != db || item.GetUID() == kInvalidUID)
		return false;
	InterfacePtr<IGeometry> geometry(item, UseDefaultIID());
	InterfacePtr<IHierarchy> hierarchy(item, UseDefaultIID());
	if (geometry == nil || hierarchy == nil)
		return false;
	const UID on = hierarchy->GetSpreadUID();
	if (spread == kInvalidUID)
		spread = on;
	else if (on != spread)
		return false;
	if (std::find(items.begin(), items.end(), item.GetUID()) == items.end())
		items.push_back(item.GetUID());
	return true;
}


// ---- TEXT WRITTEN AS OUTLINES (2026-11-10 night) ---------------------------------------------------------------------------
// The file's text is text with an SVG font beside it, and a reader that does not read SVG fonts - InDesign itself, placing
// the file - draws another font or empty boxes. So, asked to, the text is written as the shapes of its glyphs, and THE
// DOCUMENT IS LEFT AS IT WAS: everything below happens inside an abortable step that is thrown away once the file is written.
//
// WHAT WAS MEASURED BEFORE THIS WAS WRITTEN (InDesign 21.0.2):
//  - Create Outlines over a FRAME puts every glyph where the composed text has it. Over a RANGE OF TEXT (the outlines left in
//    the frame as anchored objects, one a line) each line starts at its first glyph's ink - up to 0.46 mm off at 13 Q, more
//    at a headline's size. So the frame's command it is.
//  - With the frame deleted (InDesign's default) the frame's own fill and stroke go with it, and so do a table's lines and
//    what is anchored in the text. So the frame is KEPT, and its story's text is given a fill and a stroke of None: the page
//    reads as before, and the exporter writes nothing for text that paints nothing (no <text>, no font).
//  - The outlines of a frame standing on the page land right above it. Those of a frame inside a GROUP land on top of the
//    spread, outside the group - and the exporter writes things in the order they stand, whatever order they are named in.
//    So those are moved into the group, right above their frame, the way the Layers panel moves an item into a group.
//  - A frame anchored in another frame's text is not in that frame's outlines: each text frame is outlined by itself, and
//    its outlines are put above the frame on the page that draws it.
//  - Not turned into outlines by InDesign, and so not written once the text paints nothing: what is drawn in the text's own
//    colour without being a glyph of the story - an underline, a strikethrough, a paragraph rule, an automatic bullet or number.

/** A frame holding text that is outlined; `host` is the frame on the page that draws it where it is anchored in a text
	(kInvalidUID for a frame that stands on the page, or in a group, itself). */
struct TextFrame
{
	UID frame;
	UID host;
};

/** Everything under an item in the hierarchy, itself first (what is anchored in a text is not under the text's frame). */
void Under(IDataBase* db, UID item, std::vector<UID>& all, int32 depth = 0)
{
	const size_t kMost = 20000;
	if (depth > 64 || all.size() >= kMost)
		return;
	InterfacePtr<IHierarchy> hierarchy(db, item, UseDefaultIID());
	if (hierarchy == nil)
		return;
	all.push_back(item);
	const int32 count = hierarchy->GetChildCount();
	for (int32 i = 0; i < count; ++i)
		Under(db, hierarchy->GetChildUID(i), all, depth + 1);
}

/** A text frame's story, or kInvalidUID for what is no frame holding text. */
UID StoryOf(IDataBase* db, UID frame)
{
	InterfacePtr<IGraphicFrameData> frameData(db, frame, UseDefaultIID());
	const UID content = (frameData != nil) ? frameData->GetTextContentUID() : kInvalidUID;
	InterfacePtr<IMultiColumnTextFrame> columns(db, content, UseDefaultIID());
	return (columns != nil) ? columns->GetTextModelUID() : kInvalidUID;
}

/** Whether one of the item's ancestors is among `items`. */
bool StandsUnder(IDataBase* db, UID item, const std::vector<UID>& items)
{
	InterfacePtr<IHierarchy> hierarchy(db, item, UseDefaultIID());
	UID parent = (hierarchy != nil) ? hierarchy->GetParentUID() : kInvalidUID;
	for (int32 guard = 0; guard < 64 && parent != kInvalidUID; ++guard)
	{
		if (std::find(items.begin(), items.end(), parent) != items.end())
			return true;
		InterfacePtr<IHierarchy> above(db, parent, UseDefaultIID());
		parent = (above != nil) ? above->GetParentUID() : kInvalidUID;
	}
	return false;
}

/** A story's text given a fill and a stroke of None, thread by thread (the body, a table's cells, the footnotes): it keeps its
	place - and with it the table, what is anchored in it and the frame's own box - and paints nothing. */
ErrorCode PaintNothing(IDataBase* db, UID story)
{
	InterfacePtr<ITextModel> model(db, story, UseDefaultIID());
	InterfacePtr<ITextModelCmds> cmds(model, UseDefaultIID());
	Utils<ISwatchUtils> swatches;
	if (model == nil || cmds == nil || !swatches.Exists())
		return kFailure;
	const UID none = swatches->GetNoneSwatchUID(db);
	if (none == kInvalidUID)
		return kFailure;

	const TextIndex total = model->TotalLength();
	TextIndex position = 0;
	while (position < total)
	{
		int32 span = 0;
		InterfacePtr<ITextStoryThread> thread(model->QueryStoryThread(position, &position, &span));
		if (thread == nil || span <= 0)
			break;
		boost::shared_ptr<AttributeBossList> attrs(new AttributeBossList);
		const ClassID both[2] = { kTextAttrColorBoss, kTextAttrStrokeColorBoss };
		for (int32 i = 0; i < 2; ++i)
		{
			InterfacePtr<ITextAttrUID> colour(::CreateObject2<ITextAttrUID>(both[i]));
			InterfacePtr<IAttrReport> report(colour, UseDefaultIID());
			if (colour == nil || report == nil)
				return kFailure;
			colour->Set(none);
			attrs->ApplyAttribute(report);
		}
		InterfacePtr<ICommand> apply(cmds->ApplyCmd(RangeData(position, position + span), attrs, kCharAttrStrandBoss));
		if (apply == nil)
			return kFailure;
		const ErrorCode applied = CmdUtils::ProcessCommand(apply);
		if (applied != kSuccess)
			return applied;
		position += span;
	}
	return kSuccess;
}

/** A frame's outlines put right above a frame - its own, or the frame on the page that draws it where it is anchored in a
	text: Create Outlines leaves them right above a frame that stands on the page and on top of the spread otherwise. The layer
	panel's own way of moving an item into a group and keeping it where it was (open/components/layerpanel/
	LayerTreeDragDropTarget.cpp, ChangeHierarchyPreservingTransform): its matrix to the spread read, out of the hierarchy, in
	under the new parent, the matrix given back. Left alone where it already stands there, and where the frame's parent is
	neither a group nor a layer of the spread (a frame pasted into a shape: the shape holds one thing). */
ErrorCode PutAboveItsFrame(IDataBase* db, UID outline, UID frame)
{
	InterfacePtr<IHierarchy> frameHierarchy(db, frame, UseDefaultIID());
	InterfacePtr<IHierarchy> outlineHierarchy(db, outline, UseDefaultIID());
	if (frameHierarchy == nil || outlineHierarchy == nil)
		return kFailure;
	const UID parent = frameHierarchy->GetParentUID();
	InterfacePtr<IHierarchy> parentHierarchy(db, parent, UseDefaultIID());
	if (parent == kInvalidUID || parentHierarchy == nil)
		return kSuccess;
	if (outlineHierarchy->GetParentUID() == parent
		&& parentHierarchy->GetChildIndex(outlineHierarchy) == parentHierarchy->GetChildIndex(frameHierarchy) + 1)
		return kSuccess;
	Utils<IPageItemTypeUtils> types;
	InterfacePtr<ISpreadLayer> layer(db, parent, UseDefaultIID());
	if (layer == nil && (!types.Exists() || !types->IsGroup(UIDRef(db, parent))))
		return kSuccess;
	Utils<IHierarchyUtils> hierarchies;
	Utils<Facade::ITransformFacade> transforms;
	if (!hierarchies.Exists() || !transforms.Exists())
		return kFailure;

	const UIDRef moving(db, outline);
	const UIDList one(moving);
	K2Vector<PMMatrix> matrices;
	transforms->GetItemsTransform(one, Transform::SpreadCoordinates(), matrices);
	if (matrices.size() != 1)
		return kFailure;
	ErrorCode result = hierarchies->RemoveFromHierarchy(moving);
	if (result == kSuccess)		// the frame's place read now: an outline taken out from under it in the same parent moved it down one
		result = hierarchies->AddToHierarchy(moving, parent, parentHierarchy->GetChildIndex(frameHierarchy) + 1);
	if (result != kSuccess)
		return result;
	InterfacePtr<ICommand> command(CmdUtils::CreateCommand(kTransformPageItemsCmdBoss));
	InterfacePtr<IBoundsData> bounds(command, UseDefaultIID());
	InterfacePtr<ITransformCmdData> data(command, UseDefaultIID());
	if (command == nil || bounds == nil || data == nil)
		return kFailure;
	command->SetItemList(one);
	bounds->SetDefaultBoundsChecking();
	data->SetTransformData(Transform::SpreadCoordinates(), Transform::CurrentOrigin(),
						   Transform::TransformTo(matrices[0], PMMatrix::kHasAllTransformContent), Transform::UseLensScaling());
	return CmdUtils::ProcessCommand(command);
}

/** The abortable step the outlines are made in, thrown away when it goes out of scope: the document as it was, nothing in
	its undo history, and - an abort leaves the flag set (KIDMCPTrial.h) - not modified where it was not. */
class ThrownAway
{
public:
	explicit ThrownAway(IDataBase* db) : fDb(db), fSequence(nil), fWasModified(db->IsModified() == kTrue) {}
	~ThrownAway() { this->End(); }

	bool Begin()
	{
		fSequence = CmdUtils::BeginAbortableCmdSeq("KIDMCPSvgOutlines");
		return fSequence != nil;
	}

	void End()
	{
		if (fSequence == nil)
			return;
		IAbortableCmdSeq* const sequence = fSequence;
		fSequence = nil;
		CmdUtils::AbortCommandSequence(sequence);
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);		// cleared only after the abort put the document back
		if (!fWasModified)
			fDb->SetModified(kFalse);
	}

private:
	IDataBase*			fDb;
	IAbortableCmdSeq*	fSequence;
	bool				fWasModified;
	ThrownAway(const ThrownAway&);
	ThrownAway& operator=(const ThrownAway&);
};

/** The file made beside the one asked for, taken away when this goes while it is still this call's (fPath not empty): on every
	way out before it is put in place. */
struct Beside
{
	std::wstring fPath;
	~Beside()
	{
		if (!fPath.empty())
			::DeleteFileW(fPath.c_str());
	}
};

/** Inside the step: every text frame among the items and under them outlined beside itself, its story's text made to paint
	nothing; the outlines that stand under none of the items are added to them. `outlined` is how many frames were. */
ErrorCode OutlineTheText(IDataBase* db, std::vector<UID>& items, int32& outlined, std::string& why)
{
	outlined = 0;
	Utils<ICreateOutlinesUtils> outlines;
	if (!outlines.Exists())
	{
		why = "InDesign's Create Outlines could not be reached";
		return kFailure;
	}
	// A text frame, as InDesign tells one: the filter its own command runs (ICreateOutlinesUtils.h), asked of each frame by
	// itself. WHAT THE FILTER HANDS BACK IS NOT THE FRAME: for a text frame it answers the frame's text content (measured
	// 2026-11-10: frame 273 in, its multi-column item 274 out) - so it is asked "is anything kept", and the frame is kept here.
	std::vector<TextFrame> frames;
	const auto take = [&](UID item, UID host)
	{
		std::vector<UID> all;
		Under(db, item, all);
		for (size_t i = 0; i < all.size(); ++i)
		{
			if (StoryOf(db, all[i]) == kInvalidUID || outlines->FilterUIDList(UIDList(db, all[i])).Length() == 0)
				continue;
			bool known = false;
			for (size_t k = 0; k < frames.size() && !known; ++k)
				known = (frames[k].frame == all[i]);
			if (!known)
				frames.push_back(TextFrame{ all[i], host });
		}
	};
	for (size_t i = 0; i < items.size(); ++i)
		take(items[i], kInvalidUID);

	// AND THE FRAMES ANCHORED IN THEIR TEXT, to any depth. A frame anchored in a text is no child of the text's frame in the
	//  hierarchy, and what holds it there has no parent (measured 2026-11-10: the walk down ends at the frame's column, the
	//  walk up at kInlineBoss) - so they are taken from the story (ITextUtils::CollectOwnedItems, nested: in its tables' cells
	//  and its footnotes too), each one whose anchor is laid out in a frame that is being written. A story is asked again
	//  while frames are still being found: a later frame of it may be one of them.
	Utils<ITextUtils> textUtils;
	const size_t kMostFrames = 4000;
	std::vector<UID> seenAnchors;
	for (int32 round = 0; round < 8 && textUtils.Exists(); ++round)
	{
		const size_t before = frames.size();
		std::vector<UID> asked;
		for (size_t i = 0; i < before && frames.size() < kMostFrames; ++i)
		{
			const UID story = StoryOf(db, frames[i].frame);
			if (std::find(asked.begin(), asked.end(), story) != asked.end())
				continue;
			asked.push_back(story);
			InterfacePtr<ITextModel> model(db, story, UseDefaultIID());
			if (model == nil)
				continue;
			OwnedItemDataList owned;
			textUtils->CollectOwnedItems(model, 0, model->TotalLength(), &owned, kTrue);
			for (size_t o = 0; o < owned.size(); ++o)
			{
				if (owned[o].fClassID != kInlineBoss || std::find(seenAnchors.begin(), seenAnchors.end(), owned[o].fUID) != seenAnchors.end())
					continue;
				InterfacePtr<IHierarchy> anchor(db, owned[o].fUID, UseDefaultIID());
				if (anchor == nil || anchor->GetChildCount() < 1)
					continue;
				const UID drawnIn = KIDMCPTableWhere::TextFrameAt(model, owned[o].fAt);
				UID host = kInvalidUID;
				for (size_t k = 0; k < frames.size() && host == kInvalidUID; ++k)
					if (frames[k].frame == drawnIn)
						host = (frames[k].host != kInvalidUID) ? frames[k].host : frames[k].frame;
				if (host == kInvalidUID)
					continue;		// laid out in a frame that is not written (another frame of the story), or overset
				seenAnchors.push_back(owned[o].fUID);
				take(anchor->GetChildUID(0), host);
			}
		}
		if (frames.size() == before)
			break;
	}

	std::vector<UID> stories;
	std::vector<UID> made;
	for (size_t i = 0; i < frames.size(); ++i)
	{
		const UID frame = frames[i].frame;
		const UID story = StoryOf(db, frame);
		if (story == kInvalidUID)
			continue;
		InterfacePtr<ICommand> cmd(outlines->CreateCOFrameCmd(UIDList(db, frame), kFalse));
		if (cmd == nil)
		{
			why = "InDesign made no Create Outlines command for one of the text frames";
			return kFailure;
		}
		const ErrorCode done = CmdUtils::ProcessCommand(cmd);
		if (done != kSuccess || ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
		{
			why = "InDesign's Create Outlines stopped at one of the text frames (its error " + std::to_string(static_cast<int>(done)) + ")";
			return (done != kSuccess) ? done : kFailure;
		}
		const UIDList& fresh = cmd->GetItemListReference();
		for (int32 k = 0; k < fresh.Length(); ++k)
		{
			if (fresh[k] == frame || fresh[k] == kInvalidUID)
				continue;
			// Right above its own frame - or, anchored in a text, above the frame on the page that draws it.
			const ErrorCode placed = PutAboveItsFrame(db, fresh[k], (frames[i].host != kInvalidUID) ? frames[i].host : frame);
			if (placed != kSuccess)
			{
				why = "the outlines of a text frame could not be put above the frame (InDesign's error " + std::to_string(static_cast<int>(placed)) + ")";
				return placed;
			}
			made.push_back(fresh[k]);
		}
		if (std::find(stories.begin(), stories.end(), story) == stories.end())
			stories.push_back(story);
		++outlined;
	}
	// Only now, every outline made from text that still painted: the stories made to paint nothing.
	for (size_t i = 0; i < stories.size(); ++i)
	{
		const ErrorCode painted = PaintNothing(db, stories[i]);
		if (painted != kSuccess)
		{
			why = "the text of a frame could not be set aside for its outlines (InDesign's error " + std::to_string(static_cast<int>(painted)) + " - a locked story?)";
			return painted;
		}
	}
	for (size_t i = 0; i < made.size(); ++i)
		if (std::find(items.begin(), items.end(), made[i]) == items.end() && !StandsUnder(db, made[i], items))
			items.push_back(made[i]);
	return kSuccess;
}

}	// namespace


/* Export
*/
ErrorCode KIDMCPSvgExport::Export(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	const UIDRef subject = ::GetUIDRef(script);
	IDataBase* const db = subject.GetDataBase();
	std::vector<UID> uids;
	UID spread = kInvalidUID;
	if (db == nil || !AddItem(subject, db, uids, spread))
	{
		why = "this is not a page item of a document";
		return kInvalidParameterError;
	}

	IDFile file;
	std::string path;
	if (!KIDMCPImageExport::FileToWrite(data, file, path, why))
		return kInvalidParameterError;

	// with: one more page item, or an array of them - as the engine hands an array over, a list of objects or a list of values.
	ScriptData with;
	if (data->ExtractRequestData(p_KIDMCPSvgWith, with) == kSuccess && !with.IsEmpty())
	{
		bool allItems = true;
		if (with.GetType() == ScriptData::s_object)
		{
			InterfacePtr<IScript> one(with.QueryObject());
			allItems = (one != nil) && AddItem(::GetUIDRef(one), db, uids, spread);
		}
		else if (with.GetType() == ScriptData::s_objectlist)
		{
			ScriptList list;
			if (with.GetObjectList(list) == kSuccess)
				for (size_t i = 0; i < list.size(); ++i)
					allItems = (list[i] != nil) && AddItem(::GetUIDRef(list[i]), db, uids, spread) && allItems;
		}
		else if (with.GetType() == ScriptData::s_list)
		{
			ScriptListData list;
			if (with.GetList(list) == kSuccess)
				for (size_t i = 0; i < list.size(); ++i)
				{
					InterfacePtr<IScript> element(list[i].GetType() == ScriptData::s_object ? list[i].QueryObject() : nil);
					allItems = (element != nil) && AddItem(::GetUIDRef(element), db, uids, spread) && allItems;
				}
		}
		else
			allItems = false;
		if (!allItems)
		{
			why = "with is a page item on the same spread as this one, or an array of them - the others to write into the same file (an item of another spread, or of another document, is not written with it)";
			return kInvalidParameterError;
		}
	}

	ScriptData flattenData;
	bool16 flatten = kFalse;
	if (data->ExtractRequestData(p_KIDMCPSvgFlatten, flattenData) == kSuccess && !flattenData.IsEmpty())
		flattenData.GetBoolean(&flatten);

	ScriptData outlineData;
	bool16 outlineText = kFalse;
	if (data->ExtractRequestData(p_KIDMCPSvgOutlineText, outlineData) == kSuccess && !outlineData.IsEmpty())
		outlineData.GetBoolean(&outlineText);

	// COMMANDS UNDER A SET GLOBAL ERROR END IN PROTECTIVE SHUTDOWN (CmdUtils.h) - so none is run under one: the export is a
	//  command too, with the text outlined or not.
	if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
	{
		why = "InDesign has an error pending from something before this, so no command is run";
		return kFailure;
	}

	// WRITTEN BESIDE THE FILE ASKED FOR, THEN PUT IN ITS PLACE (KIDMCPWriteSafely, as kesExportTIFF's file): a file that was
	//  there is replaced in one step or left as it was. And InDesign's exporter is handed a name of this plug-in's own - the one
	//  asked for it rewrites where Windows would not take it and says nothing ("a<b.svg" written as a_b.svg, "x.svg:s" as
	//  x.svg_s - measured 2026-12-13: the call then said no file was written, and one stood there under another name).
	Beside beside;
	if (!KIDMCPWriteSafely::MakeBeside(KIDMCPImageExport::WideOf(file), beside.fPath, why))
	{
		why = "the SVG was not written - " + why + " " + path;
		return kFailure;
	}

	// TEXT AS OUTLINES: made inside a step that is thrown away when `step` goes out of scope - after the file is written,
	//  and on every way out before that. No text frame among the items: no step, the plain export.
	ThrownAway step(db);
	if (outlineText)
	{
		// One abortable step inside another, and the inner one aborted, is not something this was measured on.
		if (KIDMCPTrial::StepOpen())
		{
			why = "inside app.kesTrial the text is not outlined for you: outline it there yourself (textFrame.createOutlines()) and write that - the trial throws it away";
			return kFailure;
		}
		if (!step.Begin())
		{
			why = "InDesign did not begin the step the text is outlined in";
			return kFailure;
		}
		int32 outlined = 0;
		const ErrorCode made = OutlineTheText(db, uids, outlined, why);
		if (made != kSuccess)
			return made;		// the step is thrown away as it goes out of scope
	}

	InterfacePtr<ICommand> cmd(CmdUtils::CreateCommand(kSVGExportPageItemsCommandBoss));
	InterfacePtr<ISysFileData> fileData(cmd, IID_ISYSFILEDATA);
	InterfacePtr<ISVGExportCommandData> exportData(cmd, UseDefaultIID());
	InterfacePtr<ISVGExportPreferences> prefs(cmd, IID_ISVGEXPORTPREFERENCES);
	if (cmd == nil || fileData == nil || exportData == nil || prefs == nil)
	{
		why = "InDesign's SVG export could not be reached (its plug-in, SVG Export, is not loaded here)";
		return kFailure;
	}

	// .svgz: compressed, by the name asked for.
	std::string lower = path;
	std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	const bool compressed = lower.size() >= 5 && lower.compare(lower.size() - 5, 5, ".svgz") == 0;

	fileData->Set(KIDMCPImageExport::FileOf(beside.fPath));
	exportData->SetUIFlags(kSuppressUI);
	exportData->SetCompressSVGOutput(compressed ? kTrue : kFalse);
	prefs->SetPageItemExport(kTrue);
	prefs->SetEmbedImages(kTrue);
	prefs->SetFileEncoding(ISVGExportPreferences::kUTF8Encoding);
	prefs->EnableWriteXMLHeader(kTrue);
	prefs->SetFlattenOutput(flatten ? kTrue : kFalse);

	UIDList items(db);
	for (size_t i = 0; i < uids.size(); ++i)
		items.Append(uids[i]);
	cmd->SetItemList(items);

	const ErrorCode result = CmdUtils::ProcessCommand(cmd);
	step.End();			// the outlines thrown away, the document as it was - written or not
	if (result != kSuccess)
	{
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		why = "InDesign's SVG export did not write the file (its error " + std::to_string(static_cast<int>(result)) + "): " + path;
		return result;
	}
	WIN32_FILE_ATTRIBUTE_DATA written;
	if (!::GetFileAttributesExW(beside.fPath.c_str(), GetFileExInfoStandard, &written) || (written.nFileSizeLow == 0 && written.nFileSizeHigh == 0))
	{
		why = "InDesign's SVG export reported success and wrote no file: " + path;
		return kFailure;
	}
	const std::wstring fresh = beside.fPath;
	beside.fPath.clear();				// PutInPlace's from here: moved in, or taken away by it
	if (!KIDMCPWriteSafely::PutInPlace(fresh, KIDMCPImageExport::WideOf(file), why))
	{
		why = "the SVG was not written - " + why + " " + path;
		return kFailure;
	}

	data->AppendReturnData(script, methodID, ScriptData(file));
	return kSuccess;
}

// End, KIDMCPSvgExport.cpp.
