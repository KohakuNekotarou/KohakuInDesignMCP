//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the keep tool. See KIDMCPKeep.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IActiveContext.h"
#include "ICommand.h"
#include "ICommandSequence.h"			// IAbortableCmdSeq - put_back's commands as one step, or none at all
#include "ICopyCmdData.h"			// kCopyCmdBoss / kDuplicateCmdBoss's data - items in one database, parent in another
#include "IDataBase.h"
#include "IDataExchangeController.h"
#include "IDataExchangeHandler.h"
#include "IDocument.h"
#include "IDocumentLayer.h"
#include "IGeometry.h"
#include "IGraphicFrameData.h"		// a text frame's story - describe
#include "LayerID.h"				// kSpreadLayerBoss - not a page item (take)
#include "MasterPageID.h"			// kMasterPagesBoss - not a page item (take)
#include "SpreadID.h"				// kPageBoss, kSpreadBoss - not page items (take)
#include "TextID.h"					// kTextLinkCmdBoss - a thread the copy cut, linked again (put_back)
#include "IHierarchy.h"
#include "ILayerList.h"
#include "ILayoutUtils.h"			// GetOwnerPageUID - the page an item stood on
#include "IMultiColumnTextFrame.h"
#include "IPageItemScrapData.h"		// the store's page item handler: its root node, what it holds
#include "IPageItemTypeUtils.h"
#include "IPageList.h"
#include "ISession.h"
#include "IMasterSpreadList.h"		// items named: the parent pages' too
#include "ISpread.h"
#include "ISpreadLayer.h"
#include "ISpreadList.h"			// items named: the spreads walked
#include "ITextModel.h"
#include "ITextStoryThread.h"
#include "ITextUtils.h"

// General includes:
#include "CDataExchangeController.h"
#include "CmdUtils.h"
#include "CreateObject.h"
#include "DBUtils.h"
#include "ErrorUtils.h"
#include "PersistUtils.h"
#include "PMFlavorTypes.h"			// kPageItemFlavor
#include "PMString.h"
#include "RangeData.h"
#include "UIDList.h"
#include "Utils.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>
#include <vector>
#include <windows.h>				// GetLocalTime - when a copy was taken

// Project includes:
#include "KIDMCPCmdWatch.h"			// Quiet - a take is this plug-in's housekeeping, not a script's work
#include "KIDMCPID.h"
#include "KIDMCPKeep.h"
#include "KIDMCPTrial.h"				// StepOpen - a trial keeps nothing: no copy taken or let go inside one
#include "KIDMCPStoryLock.h"			// Held - text is not put back into a locked story
#include "KIDMCPTextAttr.h"			// FindStory - the same story ids text_attributes accepts
#include "KIDMCPTextFoci.h"			// ShownText - text shown as text_focus shows it
#include "KIDMCPTextRead.h"			// WholeCodePoints
#include "KIDMCPTouchedPages.h"		// NameOf / LabelOf - items given by their name or label

/** A keep store's controller - KIDMCPTaskStoreController's shape (itself a test plug-in's spike). Nothing registers it with the
	clipboard or a drag, so the person's clipboard is never touched. */
class KIDMCPKeepStoreController : public CDataExchangeController
{
public:
	KIDMCPKeepStoreController(IPMUnknown* boss) : CDataExchangeController(boss) {}
	virtual ~KIDMCPKeepStoreController() {}

	virtual IDataExchangeHandler* QueryHandlerForInternalize(DataExchangeResponse& /*response*/,
		const PMFlavor& /*internalizeToThisFlavor*/) const
	{
		return nil;		// nothing is ever brought in from outside
	}
	virtual bool16 NeedsToInternalize() const
	{
		return kFalse;
	}
	virtual ErrorCode FulfillPromise(IPMDataObject* /*whichItem*/, const ExternalPMFlavor& /*whichFlavor*/) const
	{
		return kFailure;	// nothing is ever promised to another application
	}
	/** NEVER PURGED (KIDMCPTaskStoreController's addition): it holds the only copy there is, let go by drop and nothing else. */
	virtual void Purge(int32 /*level*/) {}
	/** ONCE: after its Cleanup() of a "temp" scrap the base still answers IsValid() and holds no database, and its
		Cleanup() then reads that database (a second one took InDesign down, measured 2026-12-12). With no database there
		is nothing to let go, so nothing is done - as a second Cleanup() did nothing under a name of this plug-in's own. */
	virtual void Cleanup()
	{
		if (fScrapDB != nil)
			CDataExchangeController::Cleanup();
	}

protected:
	/** "temp", exactly: InDesign then makes the scrap's file itself - a temporary one, of a name no file has, held open
		unshared while the store lives - and Cleanup() deletes it. Under any other name the file is made in InDesign's
		Caches folder and stays there after InDesign quits (measured 2026-12-12: one file a store, 122,880 bytes each).
		ONE USE: a store is made, Initialize()d once, Cleanup()ed once and Release()d - MakeStore and LetGo. */
	virtual PMString GetScrapDBFileName() const
	{
		PMString name("temp");
		name.SetTranslatable(kFalse);
		return name;
	}
	virtual IDataBase* CreateDataBase() const
	{
		// DBUtils.h: set the magic bytes of the kind of database to make, make it, set them back.
		static const DBUtils::MagicBytes kStoreBytes = { 'K', 'M', 'C', 'P', 'K', 'E', 'E', 'P' };
		DBUtils::SetMagicBytes(kStoreBytes);
		IDataBase* db = DBUtils::CreateDataBase(IDataBase::kNoUndoSupport);
		ResetMagicBytes();
		return db;
	}
	virtual void ResetMagicBytes() const
	{
		static const DBUtils::MagicBytes kDocumentBytes = { 'D', 'O', 'C', 'U', 'M', 'E', 'N', 'T' };
		DBUtils::SetMagicBytes(kDocumentBytes);
	}
};

CREATE_PMINTERFACE(KIDMCPKeepStoreController, kKIDMCPKeepStoreImpl)


namespace
{
	struct Slot
	{
		std::string					name;
		IDataExchangeController*	store;		// ours, Initialize()d - Cleanup() and Release() let it go
		bool						isText;
		std::vector<UID>			copies;		// items: the store's copies, top level
		UID							story;		// text: the store's story
		int32						length;		// text: the characters copied (not the store story's own end)
		std::string					from;		// the document's name when taken
		int32						page;		// items: the page the first one stood on (from 1); 0 when not known
		std::string					layer;		// items: that one's layer
		std::string					when;
		/** Items: a text frame in a copy - the copy's place in copies, the frame's place in TextFramesIn's walk of it, and
			whether it is inside the copy (a group's) rather than the copy itself. */
		struct Frame { size_t copy; size_t at; bool inside; };
		/** Items: the frames of one live story taken together, in its thread's order, with the story's characters (not its
			own end) and how many frames its thread had when taken. */
		struct Thread { std::vector<Frame> frames; int32 length; int32 framesInStory; };
		std::vector<int32>          spreads;    // items: each copy's spread, counted from the first one's (0 for it, and when not known)
		std::vector<Thread>         threads;    // items: the stories the copy cut (two frames or more of one story taken)
		Slot() : store(nil), isText(false), story(kInvalidUID), length(0), page(0) {}
	};
	std::vector<Slot> gSlots;		// in the order taken
	const size_t kMostSlots = 20;
	const size_t kMostShown = 4000;

	void LetGo(Slot& s)
	{
		if (s.store == nil)
			return;
		s.store->Cleanup();
		s.store->Release();
		s.store = nil;
	}

	Slot* Find(const std::string& name)
	{
		for (size_t i = 0; i < gSlots.size(); ++i)
			if (gSlots[i].name == name)
				return &gSlots[i];
		return nil;
	}

	std::string Clock()
	{
		SYSTEMTIME t;
		::GetLocalTime(&t);
		char text[16] = { 0 };
		std::snprintf(text, sizeof(text), "%02u:%02u:%02u", t.wHour, t.wMinute, t.wSecond);
		return text;
	}

	std::string Utf8Of(PMString s)
	{
		s.SetTranslatable(kFalse);
		return s.GetUTF8String();
	}

	IDocument* ActiveDocument(std::string& why)
	{
		ISession* const session = GetExecutionContextSession();
		IActiveContext* const context = (session != nil) ? session->GetActiveContext() : nil;
		IDocument* const doc = (context != nil) ? context->GetContextDocument() : nil;
		if (doc == nil)
			why = "there is no active document";
		return doc;
	}

	/* The document a call works on: the one the DOM named (r.db - the document of the page items or the page it was given), or the
	   active one (the tool's way). Not AddRef'd: held by its database while it is open, as GetContextDocument's is. */
	IDocument* TargetDocument(const KIDMCPKeep::Request& r, std::string& why)
	{
		if (r.db == nil)
			return ActiveDocument(why);
		InterfacePtr<IDocument> doc(r.db, r.db->GetRootUID(), UseDefaultIID());
		if (doc == nil)
			why = "that document is not open";
		return doc;
	}

	/* "the active document" or "the document" - what the refusals call the one a call works on. */
	const char* Whose(const KIDMCPKeep::Request& r)
	{
		return (r.db != nil) ? "the document" : "the active document";
	}

	std::string DocumentName(IDocument* doc)
	{
		PMString name;
		if (doc != nil)
			doc->GetName(name);
		return Utf8Of(name);
	}

	std::string KindOf(const UIDRef& ref)
	{
		Utils<IPageItemTypeUtils> types;
		if (!types.Exists())
			return "item";
		if (types->IsGroup(ref))			return "group";
		if (types->IsTextFrame(ref))		return "text frame";
		if (types->IsGraphicFrame(ref))		return "graphic frame";
		if (types->IsGuide(ref))			return "guide";
		if (types->IsMedia(ref))			return "media";
		return "unassigned frame or path";
	}

	/** A new store, Initialize()d, or nil (and why). */
	IDataExchangeController* MakeStore(std::string& why)
	{
		IDataExchangeController* const store = ::CreateObject2<IDataExchangeController>(kKIDMCPKeepStoreBoss);
		if (store == nil)
		{
			why = "a store could not be made (kKIDMCPKeepStoreBoss - is KIDMCPFactoryList.h current?)";
			return nil;
		}
		const ErrorCode result = store->Initialize();
		ErrorUtils::PMSetGlobalErrorCode(kSuccess);
		if (result != kSuccess || store->GetScrapDataBase() == nil || !store->IsValid())
		{
			store->Cleanup();
			store->Release();
			why = "a store's scrap database could not be made";
			return nil;
		}
		return store;
	}

	/** The spread layer an item stands on (its own parent, or a group's above), or kInvalidUID. */
	UID SpreadLayerOf(IDataBase* db, UID item)
	{
		UID at = item;
		for (int depth = 0; depth < 32 && at != kInvalidUID; ++depth)
		{
			InterfacePtr<IHierarchy> h(db, at, UseDefaultIID());
			const UID parent = (h != nil) ? h->GetParentUID() : kInvalidUID;
			InterfacePtr<ISpreadLayer> layer(db, parent, UseDefaultIID());
			if (layer != nil)
				return parent;
			at = parent;
		}
		return kInvalidUID;
	}

	/** The page items of a document whose name (pageItem.name) or label is `given` - every spread and parent spread walked down
		its layers, groups included. (2026-11-03: keep's items took ids alone, and the
		usability round of the same day had to ask a script for an id first.) */
	void ItemsNamed(IDataBase* db, const std::string& given, std::vector<UID>& out)
	{
		out.clear();
		InterfacePtr<IDocument> doc(db, db->GetRootUID(), UseDefaultIID());
		InterfacePtr<ISpreadList> spreads(doc, UseDefaultIID());
		InterfacePtr<IMasterSpreadList> masters(doc, UseDefaultIID());
		std::vector<UID> walk;
		if (spreads != nil)
			for (int32 i = 0; i < spreads->GetSpreadCount(); ++i)
				walk.push_back(spreads->GetNthSpreadUID(i));
		if (masters != nil)
			for (int32 i = 0; i < masters->GetMasterSpreadCount(); ++i)
				walk.push_back(masters->GetNthMasterSpreadUID(i));
		// Depth first with a stack of our own; a bound on how much is looked at, so a strange document cannot keep this here.
		for (size_t looked = 0; !walk.empty() && looked < 200000; ++looked)
		{
			const UID at = walk.back();
			walk.pop_back();
			InterfacePtr<IHierarchy> hier(db, at, UseDefaultIID());
			if (hier == nil)
				continue;
			InterfacePtr<IGeometry> geometry(hier, UseDefaultIID());
			InterfacePtr<ISpread> isSpread(hier, UseDefaultIID());
			InterfacePtr<ISpreadLayer> isLayer(hier, UseDefaultIID());
			if (geometry != nil && isSpread == nil && isLayer == nil
				&& (KIDMCPTouchedPages::NameOf(db, at) == given || KIDMCPTouchedPages::LabelOf(db, at) == given))
				out.push_back(at);
			for (int32 c = hier->GetChildCount() - 1; c >= 0; --c)
				walk.push_back(hier->GetChildUID(c));
		}
	}

	/** The text frames (their kMultiColumnItemBoss) in a page item, depth first: the item's own, or its children's. The same
		walk on an item and on its copy meets their frames in the same order. */
	void TextFramesIn(IDataBase* db, UID item, std::vector<UID>& mcfs)
	{
		InterfacePtr<IGraphicFrameData> frame(db, item, UseDefaultIID());
		const UID content = (frame != nil) ? frame->GetTextContentUID() : kInvalidUID;
		if (content != kInvalidUID)
		{
			InterfacePtr<IMultiColumnTextFrame> mcf(db, content, UseDefaultIID());
			if (mcf != nil)
				mcfs.push_back(content);
			return;
		}
		InterfacePtr<IHierarchy> hierarchy(db, item, UseDefaultIID());
		const int32 n = (hierarchy != nil) ? hierarchy->GetChildCount() : 0;
		for (int32 i = 0; i < n; ++i)
			TextFramesIn(db, hierarchy->GetChildUID(i), mcfs);
	}

	/** How many frames (kMultiColumnItemBoss) the thread of one of them has. */
	int32 FramesInThread(IDataBase* db, UID mcf)
	{
		UID at = mcf;
		for (int32 guard = 0; guard < 100000; ++guard)
		{
			InterfacePtr<IMultiColumnTextFrame> m(db, at, UseDefaultIID());
			const UID before = (m != nil) ? m->GetPreviousMCFUID() : kInvalidUID;
			if (before == kInvalidUID)
				break;
			at = before;
		}
		int32 n = 0;
		while (at != kInvalidUID && n < 100000)
		{
			InterfacePtr<IMultiColumnTextFrame> m(db, at, UseDefaultIID());
			if (m == nil)
				break;
			++n;
			at = m->GetNextMCFUID();
		}
		return n;
	}

	/** A thread's frames as describe numbers the copies: "1 > 2 > 3"; a frame inside a copy (a group's) as "2.1". */
	std::string FramesNamed(const Slot::Thread& t)
	{
		std::ostringstream o;
		for (size_t k = 0; k < t.frames.size(); ++k)
		{
			o << (k > 0 ? " > " : "") << (t.frames[k].copy + 1);
			if (t.frames[k].inside)
				o << "." << (t.frames[k].at + 1);
		}
		return o.str();
	}

	/** One thread the copy cut, linked again among new frames (kMultiColumnItemBoss, in thread order): the next frame's text
		moved to the end of the story so far, then the two frames linked - SnpManipulateTextFrame::ThreadTextFrames' two
		steps (kTextLinkCmdBoss links only into an empty story). False, and why, at the first that fails. */
	bool Rethread(IDataBase* db, const std::vector<UID>& frames, std::string& why)
	{
		for (size_t j = 0; j + 1 < frames.size(); ++j)
		{
			InterfacePtr<IMultiColumnTextFrame> from(db, frames[j], UseDefaultIID());
			InterfacePtr<IMultiColumnTextFrame> to(db, frames[j + 1], UseDefaultIID());
			if (from == nil || to == nil)
			{
				why = "a new frame of a thread is no text frame";
				return false;
			}
			if (from->GetTextModelUID() == to->GetTextModelUID())
				continue;		// one story already
			if (!from->GetIsLastMCF() || !to->GetIsFirstMCF())
			{
				why = "a new frame of a thread is threaded to another frame already";
				return false;
			}
			{
				// The stories in a scope of their own: the link deletes the emptied one.
				InterfacePtr<ITextModel> fromModel(from->QueryTextModel());
				InterfacePtr<ITextModel> toModel(to->QueryTextModel());
				if (fromModel == nil || toModel == nil)
				{
					why = "a new frame of a thread has no story";
					return false;
				}
				if (toModel->TotalLength() > 1)
				{
					InterfacePtr<ICommand> move(Utils<ITextUtils>()->QueryMoveStoryFromAllToEndCommand(::GetUIDRef(toModel),
																										::GetUIDRef(fromModel)));
					if (move == nil || CmdUtils::ProcessCommand(move) != kSuccess)
					{
						why = "the text of a thread's frame could not be moved to the end of the frame before it";
						return false;
					}
				}
			}
			InterfacePtr<ICommand> link(CmdUtils::CreateCommand(kTextLinkCmdBoss));
			if (link == nil)
			{
				why = "kTextLinkCmdBoss could not be made";
				return false;
			}
			UIDList pair(db);
			pair.Append(frames[j]);
			pair.Append(frames[j + 1]);
			link->SetItemList(pair);
			if (CmdUtils::ProcessCommand(link) != kSuccess)
			{
				why = "two frames of a thread could not be linked again";
				return false;
			}
		}
		return true;
	}

	bool TakeItems(const KIDMCPKeep::Request& r, Slot& slot, std::string& out)
	{
		std::string why;
		IDocument* const doc = TargetDocument(r, why);
		if (doc == nil)
		{
			out = why + " - nothing was taken";
			return false;
		}
		IDataBase* const db = ::GetDataBase(doc);
		UIDList items(db);
		std::istringstream in(r.items);
		std::string part;
		while (std::getline(in, part, ','))
		{
			// Spaces around a comma are the writer's, not the name's.
			while (!part.empty() && part.front() == ' ')
				part.erase(0, 1);
			while (!part.empty() && part.back() == ' ')
				part.pop_back();
			char* end = nil;
			const unsigned long value = ::strtoul(part.c_str(), &end, 10);
			UID uid(static_cast<uint32>(value));
			// A NAME OR A LABEL TOO (2026-11-03): what is not a whole number is looked for as
			//  a page item's name (pageItem.name) or its label. One found is taken; several are refused with their ids.
			if (end == nil || *end != '\0' || value == 0)
			{
				std::vector<UID> named;
				ItemsNamed(db, part, named);
				if (named.size() != 1)
				{
					std::ostringstream o;
					if (named.empty())
						o << "\"" << part << "\" is no page item of " << Whose(r) << " - not an id (the DOM's pageItem.id), nor a page "
							 "item's name or label - nothing was taken";
					else
					{
						o << "\"" << part << "\" is the name or label of " << named.size() << " page items - give their ids to say "
							 "which; nothing was taken:";
						for (size_t i = 0; i < named.size() && i < 20; ++i)
							o << (i ? "," : "") << " " << named[i].Get();
					}
					out = o.str();
					return false;
				}
				uid = named.front();
			}
			InterfacePtr<IGeometry> geometry(uid != kInvalidUID && db->IsValidUID(uid) ? db : nil, uid, UseDefaultIID());
			InterfacePtr<IHierarchy> hierarchy(geometry, UseDefaultIID());
			if (geometry == nil || hierarchy == nil)
			{
				out = "\"" + part + "\" is no page item of " + Whose(r) + " (ids are the DOM's pageItem.id, comma-separated; a "
					  "page item's name or label is taken too) - nothing was taken";
				return false;
			}
			// NOT A PAGE, A SPREAD OR A LAYER OF ONE (2026-11-03, the re-check: they have a geometry and a hierarchy too, and
			//  app.kesKeep(name, doc.pages[0]) handed a page to the copy command) - the containers KIDMCPCmdWatch::NoteWritten
			//  leaves out as well.
			const ClassID cls = ::GetClass(geometry);
			if (cls == kPageBoss || cls == kSpreadBoss || cls == kSpreadLayerBoss || cls == kMasterPagesBoss)
			{
				out = "\"" + part + "\" is a " + (cls == kPageBoss ? "page" : cls == kSpreadLayerBoss ? "spread's layer" : "spread")
					+ ", not a page item - what is kept is page items (or text); nothing was taken";
				return false;
			}
			items.Append(uid);
		}
		if (items.Length() == 0)
		{
			out = "take needs items (page item ids, comma-separated) or story and range - nothing was taken";
			return false;
		}
		if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
		{
			out = "InDesign has an error pending from something before this, so no command is run now - nothing was taken";
			return false;
		}

		// OUR OWN HOUSEKEEPING, NOT A SCRIPT'S WORK (KIDMCPTaskStore::Take, measured): the copy's commands are not recorded.
		KIDMCPCmdWatch::Quiet quietCommands;
		slot.store = MakeStore(why);
		if (slot.store == nil)
		{
			out = why + " - nothing was taken";
			return false;
		}
		InterfacePtr<IDataExchangeHandler> handler(slot.store->QueryHandler(kPageItemFlavor));
		InterfacePtr<IPageItemScrapData> scrapData(handler, UseDefaultIID());
		InterfacePtr<ICommand> command(CmdUtils::CreateCommand(kCopyCmdBoss));
		InterfacePtr<ICopyCmdData> data(command, UseDefaultIID());
		if (scrapData == nil || command == nil || data == nil)
		{
			out = "the store's page item handler or the copy command could not be had - nothing was taken";
			return false;
		}
		// ONE kCopyCmdBoss INTO THE STORE'S OWN HANDLER (a test plug-in's measured way in) - never kDuplicateCmdBoss into a store.
		data->Set(command, new UIDList(items), scrapData->GetRootNode(), handler);	// Set owns the list (ICopyCmdData.h)
		const ErrorCode result = CmdUtils::ProcessCommand(command);
		data->ReleaseDestinationHandler();		// ICopyCmdData.h: soon after the command
		if (result != kSuccess)
		{
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);
			std::ostringstream o;
			o << "the copy into the store failed (error " << result << ") - nothing was taken";
			out = o.str();
			return false;
		}
		UIDList* held = scrapData->CreateUIDList();		// the caller deletes it (IPageItemScrapData.h)
		if (held != nil)
			for (int32 i = 0; i < held->Length(); ++i)
				slot.copies.push_back((*held)[i]);
		delete held;

		// WHERE EACH STOOD AND THE THREADS THE COPY CUT (2026-12-16, a tryout): put_back brought items from four pages onto one
		//  spread, on top of each other, and a story threaded through four frames back as four stories - the copy gives each
		//  frame of a thread a story of its own (two frames on one spread too, measured). Kept here: each copy's spread as an
		//  offset from the first one's, and the frames of every live story taken twice or more, in thread order, for put_back
		//  to link again. The copies stand in the order of items (measured: items given backwards, copies backwards).
		if (slot.copies.size() == static_cast<size_t>(items.Length()))
		{
			InterfacePtr<ISpreadList> spreadList(doc, UseDefaultIID());
			int32 first = -1;
			std::vector<uint32> stories;		// live stories, in the order first met
			std::map<uint32, std::vector<std::pair<int32, Slot::Frame> > > framesOf;	// story -> (the frame's place in it, frame)
			std::map<uint32, UID> anyFrame;
			for (int32 i = 0; i < items.Length(); ++i)
			{
				InterfacePtr<IHierarchy> h(db, items[i], UseDefaultIID());
				const int32 at = (spreadList != nil && h != nil) ? spreadList->GetSpreadIndex(h->GetSpreadUID()) : -1;
				if (i == 0)
					first = at;
				slot.spreads.push_back((at >= 0 && first >= 0) ? at - first : 0);
				std::vector<UID> mcfs;
				TextFramesIn(db, items[i], mcfs);
				InterfacePtr<IGraphicFrameData> own(db, items[i], UseDefaultIID());
				const bool inside = (own == nil || own->GetTextContentUID() == kInvalidUID);
				for (size_t k = 0; k < mcfs.size(); ++k)
				{
					InterfacePtr<IMultiColumnTextFrame> mcf(db, mcfs[k], UseDefaultIID());
					const uint32 story = mcf->GetTextModelUID().Get();
					if (framesOf.find(story) == framesOf.end())
						stories.push_back(story);
					Slot::Frame frame;
					frame.copy = static_cast<size_t>(i);
					frame.at = k;
					frame.inside = inside;
					framesOf[story].push_back(std::make_pair(mcf->GetMCFIndex(), frame));
					anyFrame[story] = mcfs[k];
				}
			}
			for (size_t t = 0; t < stories.size(); ++t)
			{
				std::vector<std::pair<int32, Slot::Frame> >& f = framesOf[stories[t]];
				if (f.size() < 2)
					continue;
				std::stable_sort(f.begin(), f.end(),
								 [](const std::pair<int32, Slot::Frame>& a, const std::pair<int32, Slot::Frame>& b) { return a.first < b.first; });
				Slot::Thread thread;
				for (size_t k = 0; k < f.size(); ++k)
					thread.frames.push_back(f[k].second);
				InterfacePtr<ITextModel> model(db, UID(stories[t]), UseDefaultIID());
				thread.length = (model != nil) ? model->GetPrimaryStoryThreadSpan() - 1 : -1;
				thread.framesInStory = FramesInThread(db, anyFrame[stories[t]]);
				slot.threads.push_back(thread);
			}
		}

		// Where the first one stood: its page (from 1) and its layer's name - the defaults of put_back.
		InterfacePtr<IHierarchy> first(db, items[0], UseDefaultIID());
		Utils<ILayoutUtils> layout;
		const UID pageUid = (layout.Exists() && first != nil) ? layout->GetOwnerPageUID(first) : kInvalidUID;
		InterfacePtr<IPageList> pages(doc, UseDefaultIID());
		if (pages != nil && pageUid != kInvalidUID)
			slot.page = pages->GetPageIndex(pageUid) + 1;
		InterfacePtr<ISpreadLayer> spreadLayer(db, SpreadLayerOf(db, items[0]), UseDefaultIID());
		InterfacePtr<IDocumentLayer> docLayer(spreadLayer != nil ? spreadLayer->QueryDocLayer() : nil);
		if (docLayer != nil)
			slot.layer = Utf8Of(docLayer->GetName());
		slot.from = DocumentName(doc);

		std::ostringstream o;
		o << "took \"" << r.name << "\": " << slot.copies.size() << " page item(s) of the " << items.Length() << " asked from "
		  << slot.from << " (page " << slot.page << ", layer \"" << slot.layer << "\") into a store of its own - not the "
			 "clipboard, not the selection. keep describe says what it holds; keep put_back brings it into the active document.";
		if (!slot.threads.empty())
			o << " " << slot.threads.size() << " thread(s) of text frames among them: the copy holds a story a frame, put_back "
				 "threads them again (keep describe names them).";
		out = o.str();
		return slot.copies.size() > 0;
	}

	bool TakeText(const KIDMCPKeep::Request& r, Slot& slot, std::string& out)
	{
		UIDRef found(r.storyRef);
		std::string why;
		if ((found.GetDataBase() == nil || found.GetUID() == kInvalidUID) && !KIDMCPTextAttr::FindStory(r.story, found, why))
		{
			out = why;
			return false;
		}
		int32 from = 0, to = -1;
		{
			char dash = 0;
			std::istringstream in(r.range);
			if (!(in >> from) || from < 0 || !(in >> dash) || dash != '-' || !(in >> to) || to <= from)
			{
				out = "range is 'from-to' (to excluded, beyond from) - the story's text indexes, as text_attributes chars= "
					  "prints them; '" + r.range + "' is not. Nothing was taken.";
				return false;
			}
		}
		IDataBase* const db = found.GetDataBase();
		InterfacePtr<ITextModel> model(found, UseDefaultIID());
		if (model == nil)
		{
			out = "the story has no text model - nothing was taken";
			return false;
		}
		// ONE THREAD ONLY (copy-mechanism-research rule 2 - a copy across threads crashed InDesign): the range ends at most
		//  just before its thread's last character.
		TextIndex threadStart = 0;
		int32 threadSpan = 0;
		InterfacePtr<ITextStoryThread> thread(model->QueryStoryThread(from, &threadStart, &threadSpan));
		if (thread == nil || to > threadStart + threadSpan - 1)
		{
			std::ostringstream bad;
			bad << "range " << r.range << " crosses out of its story thread (" << threadStart << ".." << (threadStart + threadSpan - 1)
				<< ", its end excluded - the body, a cell or a footnote) - copying across threads crashes InDesign. Take one "
				   "thread at a time. Nothing was taken.";
			out = bad.str();
			return false;
		}
		if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
		{
			out = "InDesign has an error pending from something before this, so no command is run now - nothing was taken";
			return false;
		}

		KIDMCPCmdWatch::Quiet quietCommands;
		slot.store = MakeStore(why);
		if (slot.store == nil)
		{
			out = why + " - nothing was taken";
			return false;
		}
		IDataBase* const sdb = slot.store->GetScrapDataBase();
		Utils<ITextUtils> textUtils;
		slot.story = textUtils.Exists() ? textUtils->CreateNewStory(sdb, kFalse) : kInvalidUID;
		InterfacePtr<ICommand> copy(slot.story != kInvalidUID
			? textUtils->QueryCopyStoryToEndCommand(found, UIDRef(sdb, slot.story), StoryRange(from, to)) : nil);
		const ErrorCode result = (copy != nil) ? CmdUtils::ProcessCommand(copy) : kFailure;
		if (result != kSuccess)
		{
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);
			out = "the copy of the text into the store failed - nothing was taken";
			return false;
		}
		slot.isText = true;
		slot.length = to - from;
		InterfacePtr<IDocument> doc(db, db->GetRootUID(), UseDefaultIID());
		slot.from = (doc != nil) ? DocumentName(doc) : std::string("its document");

		std::vector<int32> cps;
		InterfacePtr<ITextModel> kept(sdb, slot.story, UseDefaultIID());
		KIDMCPTextRead::WholeCodePoints(kept, cps);
		bool cut = false;
		const std::string shown = KIDMCPTextFoci::ShownText(cps, 0, slot.length, 60, cut);
		std::ostringstream o;
		o << "took \"" << r.name << "\": text of " << slot.length << " character(s) of story " << r.story << " [" << from << "-"
		  << to << ") from " << slot.from << " - \"" << shown << (cut ? "...\"" : "\"") << " - into a store of its own (its "
			 "formatting with it). keep put_back story= at= inserts it.";
		out = o.str();
		return true;
	}

	bool Take(const KIDMCPKeep::Request& r, std::string& out)
	{
		if (r.name.empty() || r.name.size() > 64)
		{
			out = "take needs name - 64 characters at most. Nothing was taken.";
			return false;
		}
		if (Find(r.name) != nil)
		{
			out = "a copy named \"" + r.name + "\" is kept already - drop it first, or choose another name. Nothing was taken.";
			return false;
		}
		if (gSlots.size() >= kMostSlots + (r.replacing ? 1 : 0))
		{
			out = "twenty copies are kept already - drop some first. Nothing was taken.";
			return false;
		}
		const bool asText = !r.story.empty() || !r.range.empty();
		if (asText == !r.items.empty())
		{
			out = "take needs items (page item ids, comma-separated - an empty one names none) or story and range (text) - one of "
				  "them. Nothing was taken.";
			return false;
		}
		Slot slot;
		slot.name = r.name;
		slot.when = Clock();
		const bool took = asText ? TakeText(r, slot, out) : TakeItems(r, slot, out);
		if (!took)
		{
			LetGo(slot);
			return false;
		}
		gSlots.push_back(slot);
		return true;
	}

	std::string Summary(const Slot& s)
	{
		std::ostringstream o;
		o << s.name << "\t";
		if (s.isText)
			o << "text of " << s.length << " character(s)";
		else
		{
			std::map<std::string, int> kinds;
			IDataBase* const sdb = (s.store != nil) ? s.store->GetScrapDataBase() : nil;
			for (size_t i = 0; i < s.copies.size(); ++i)
				++kinds[KindOf(UIDRef(sdb, s.copies[i]))];
			o << s.copies.size() << " page item(s)";
			const char* lead = ": ";
			for (std::map<std::string, int>::const_iterator k = kinds.begin(); k != kinds.end(); ++k, lead = ", ")
				o << lead << k->second << " " << k->first;
		}
		o << "\tfrom " << s.from;
		if (!s.isText)
			o << " (page " << s.page << ", layer \"" << s.layer << "\")";
		o << "\ttaken " << s.when;
		return o.str();
	}

	bool List(std::string& out)
	{
		if (gSlots.empty())
		{
			out = "nothing is kept - keep take makes a copy";
			return true;
		}
		std::ostringstream o;
		o << gSlots.size() << " cop(ies) kept - name, what, where from, when:";
		for (size_t i = 0; i < gSlots.size(); ++i)
			o << "\n" << Summary(gSlots[i]);
		out = o.str();
		return true;
	}

	bool Describe(const std::string& name, std::string& out)
	{
		const Slot* const s = Find(name);
		if (s == nil)
		{
			out = "nothing is kept as \"" + name + "\" - keep list names them";
			return false;
		}
		IDataBase* const sdb = s->store->GetScrapDataBase();
		std::ostringstream o;
		o << Summary(*s);
		if (s->isText)
		{
			std::vector<int32> cps;
			InterfacePtr<ITextModel> kept(sdb, s->story, UseDefaultIID());
			KIDMCPTextRead::WholeCodePoints(kept, cps);
			bool cut = false;
			o << "\n\"" << KIDMCPTextFoci::ShownText(cps, 0, s->length, kMostShown, cut) << (cut ? "...\"" : "\"");
		}
		else
		{
			for (size_t i = 0; i < s->copies.size(); ++i)
			{
				const UIDRef ref(sdb, s->copies[i]);
				o << "\n" << (i + 1) << "\t" << KindOf(ref);
				InterfacePtr<IGraphicFrameData> frame(ref, UseDefaultIID());
				const UID content = (frame != nil) ? frame->GetTextContentUID() : kInvalidUID;
				InterfacePtr<IMultiColumnTextFrame> columns(sdb, content, UseDefaultIID());
				InterfacePtr<ITextModel> model(columns != nil ? columns->QueryTextModel() : nil);
				if (model != nil)
				{
					std::vector<int32> cps;
					KIDMCPTextRead::WholeCodePoints(model, cps);
					bool cut = false;
					const int32 body = model->GetPrimaryStoryThreadSpan() - 1;		// the story's own end not shown
					o << "\t\"" << KIDMCPTextFoci::ShownText(cps, 0, body > 0 ? body : 0, 80, cut) << (cut ? "...\"" : "\"");
				}
			}
			for (size_t t = 0; t < s->threads.size(); ++t)
			{
				const Slot::Thread& th = s->threads[t];
				o << "\nthreaded: " << FramesNamed(th) << " - one story of " << th.length << " character(s) when taken";
				if (static_cast<int32>(th.frames.size()) < th.framesInStory)
					o << ", " << th.frames.size() << " of its " << th.framesInStory << " frames";
				o << "; the copy holds a story a frame, put_back threads them again";
			}
		}
		out = o.str();
		return true;
	}

	bool PutBackItems(const KIDMCPKeep::Request& r, const Slot& s, std::string& out, KIDMCPKeep::Placed* placed)
	{
		std::string why;
		IDocument* const doc = TargetDocument(r, why);
		if (doc == nil)
		{
			out = why + " - nothing was put back";
			return false;
		}
		IDataBase* const db = ::GetDataBase(doc);
		const int32 page = r.hasPage ? r.page : (s.page > 0 ? s.page : 1);
		const std::string layerName = !r.layer.empty() ? r.layer : s.layer;
		InterfacePtr<IPageList> pages(doc, UseDefaultIID());
		const UID pageUid = (pages != nil && page >= 1 && page <= pages->GetPageCount()) ? pages->GetNthPageUID(page - 1)
																						  : kInvalidUID;
		InterfacePtr<IHierarchy> pageH(db, pageUid, UseDefaultIID());
		InterfacePtr<ISpread> spread(db, pageH != nil ? pageH->GetSpreadUID() : kInvalidUID, UseDefaultIID());
		if (spread == nil)
		{
			std::ostringstream bad;
			bad << Whose(r) << " has no page " << page << " (pages " << (pages != nil ? pages->GetPageCount() : 0)
				<< ") - nothing was put back";
			out = bad.str();
			return false;
		}
		PMString wanted;
		wanted.SetTranslatable(kFalse);
		wanted.SetUTF8String(layerName);
		InterfacePtr<ILayerList> layers(doc, UseDefaultIID());
		const UID layerUid = (layers != nil && !layerName.empty()) ? layers->FindByName(wanted) : kInvalidUID;
		InterfacePtr<IDocumentLayer> docLayer(db, layerUid, UseDefaultIID());
		InterfacePtr<ISpreadLayer> target(docLayer != nil ? spread->QueryLayer(docLayer) : nil);
		if (target == nil)
		{
			out = std::string(Whose(r)) + " has no layer \"" + layerName + "\" - give layer= (a layer's name). Nothing was put back.";
			return false;
		}
		if (docLayer->IsLocked())
		{
			out = "layer \"" + layerName + "\" is locked - nothing was put back";
			return false;
		}
		if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
		{
			out = "InDesign has an error pending from something before this, so no command is run now - nothing was put back";
			return false;
		}
		IDataBase* const sdb = s.store->GetScrapDataBase();
		// EACH ONTO ITS OWN SPREAD (2026-12-16, a tryout: four frames from four pages all came back onto one spread, on top of
		//  each other): the first onto page's spread, every other one as many spreads after it as it stood after the first
		//  one's when taken - one kDuplicateCmdBoss a spread, each where it stood on its spread. One that would fall outside the
		//  document's spreads refuses the whole put_back (below).
		InterfacePtr<ISpreadList> spreadList(doc, UseDefaultIID());
		const int32 spreadCount = (spreadList != nil) ? spreadList->GetSpreadCount() : 0;
		const int32 home = (spreadList != nil) ? spreadList->GetSpreadIndex(::GetUID(spread)) : -1;
		std::vector<int32> onto(s.copies.size(), home);
		std::vector<int32> spreadsUsed;		// in the order first used
		int32 outside = 0;
		for (size_t i = 0; i < s.copies.size(); ++i)
		{
			if (home >= 0 && i < s.spreads.size())
			{
				const int32 at = home + s.spreads[i];
				onto[i] = (at < 0) ? 0 : (at >= spreadCount ? spreadCount - 1 : at);
				if (onto[i] != at)
					++outside;
			}
			if (std::find(spreadsUsed.begin(), spreadsUsed.end(), onto[i]) == spreadsUsed.end())
				spreadsUsed.push_back(onto[i]);
		}

		// PAST THE DOCUMENT'S SPREADS IS REFUSED (2026-12-16, the usability round): such an item was put on the nearest spread, over
		//  the others, and said in a clause a reader passes over. Nothing is put back; the answer names the pages they fit from.
		if (outside > 0)
		{
			int32 lo = 0, hi = 0;
			for (size_t i = 0; i < s.spreads.size(); ++i)
			{
				lo = (std::min)(lo, s.spreads[i]);
				hi = (std::max)(hi, s.spreads[i]);
			}
			std::ostringstream bad;
			bad << "REFUSED - nothing was put back: \"" << s.name << "\" was taken from " << (hi - lo + 1) << " spread(s), and from page "
				<< page << "'s spread " << outside << " of its " << s.copies.size() << " item(s) would stand outside the document's "
				<< spreadCount << " spread(s) - on the nearest one, they would lie over the others. ";
			const int32 earliest = -lo, latest = spreadCount - 1 - hi;		// the spreads the first item can go on
			int32 firstPage = 0, lastPage = 0;
			if (earliest <= latest && spreadList != nil && pages != nil)
			{
				InterfacePtr<ISpread> from(db, spreadList->GetNthSpreadUID(earliest), UseDefaultIID());
				InterfacePtr<ISpread> to(db, spreadList->GetNthSpreadUID(latest), UseDefaultIID());
				if (from != nil && to != nil && from->GetNumPages() > 0 && to->GetNumPages() > 0)
				{
					firstPage = pages->GetPageIndex(from->GetNthPageUID(0)) + 1;
					lastPage = pages->GetPageIndex(to->GetNthPageUID(to->GetNumPages() - 1)) + 1;
				}
			}
			if (firstPage > 0 && lastPage >= firstPage)
				bad << "They fit with page= from " << firstPage << " to " << lastPage << "; or add pages first.";
			else
				bad << "The document has too few spreads for them all - add pages first.";
			out = bad.str();
			return false;
		}

		// OUT OF A STORE: kDuplicateCmdBoss onto a live spread layer, offset (0, 0) - basicdragdrop's drop, KIDMCPTaskStore's
		//  BringBack. All of it in one abortable sequence: one undo step of the person's, or nothing at all.
		IAbortableCmdSeq* const sequence = CmdUtils::BeginAbortableCmdSeq("KIDMCPKeep");
		if (sequence == nil)
		{
			out = "InDesign's command sequence could not be begun - nothing was put back";
			return false;
		}
		{
			PMString step("Put Back Kept Items");
			step.SetTranslatable(kFalse);
			sequence->SetName(step);
		}
		std::vector<UID> made(s.copies.size(), kInvalidUID);
		std::string failed;
		for (size_t u = 0; u < spreadsUsed.size() && failed.empty(); ++u)
		{
			const UID spreadUid = (home < 0) ? ::GetUID(spread) : spreadList->GetNthSpreadUID(spreadsUsed[u]);
			InterfacePtr<ISpread> onSpread(db, spreadUid, UseDefaultIID());
			InterfacePtr<ISpreadLayer> layerOn(onSpread != nil ? onSpread->QueryLayer(docLayer) : nil);
			if (layerOn == nil)
			{
				failed = "a spread the items go on has no layer \"" + layerName + "\"";
				break;
			}
			UIDList these(sdb);
			std::vector<size_t> which;
			for (size_t i = 0; i < s.copies.size(); ++i)
				if (onto[i] == spreadsUsed[u])
				{
					these.Append(s.copies[i]);
					which.push_back(i);
				}
			InterfacePtr<ICommand> command(CmdUtils::CreateCommand(kDuplicateCmdBoss));
			InterfacePtr<ICopyCmdData> data(command, UseDefaultIID());
			if (command == nil || data == nil)
			{
				failed = "kDuplicateCmdBoss could not be made";
				break;
			}
			data->Set(command, new UIDList(these), ::GetUIDRef(layerOn));	// Set owns the list (ICopyCmdData.h)
			data->SetOffset(PMPoint(0, 0));
			const ErrorCode result = CmdUtils::ProcessCommand(command);
			const UIDList* list = (result == kSuccess) ? command->GetItemList() : nil;
			if (list == nil || list->Length() != static_cast<int32>(which.size()))
			{
				std::ostringstream bad;
				bad << "the duplicate from the store failed (error " << result << ")";
				failed = bad.str();
				break;
			}
			for (size_t j = 0; j < which.size(); ++j)
				made[which[j]] = (*list)[static_cast<int32>(j)];
		}

		// THE THREADS THE COPY CUT, LINKED AGAIN (2026-12-16) - in the same sequence.
		std::vector<UID> firstFrames;		// each thread's first new frame (its kMultiColumnItemBoss), in s.threads' order
		for (size_t t = 0; t < s.threads.size() && failed.empty(); ++t)
		{
			std::vector<UID> frames;
			for (size_t f = 0; f < s.threads[t].frames.size() && failed.empty(); ++f)
			{
				const Slot::Frame& at = s.threads[t].frames[f];
				std::vector<UID> in;
				if (at.copy < made.size() && made[at.copy] != kInvalidUID)
					TextFramesIn(db, made[at.copy], in);
				if (at.at >= in.size())
					failed = "a text frame of a thread was not found among the new items";
				else
					frames.push_back(in[at.at]);
			}
			if (failed.empty() && Rethread(db, frames, failed))
				firstFrames.push_back(frames.front());
		}
		if (!failed.empty())
		{
			CmdUtils::AbortCommandSequence(sequence);
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);
			out = failed + " - nothing was put back";
			return false;
		}
		CmdUtils::EndCommandSequence(sequence);

		if (placed != nil)
		{
			placed->db = db;
			for (size_t i = 0; i < made.size(); ++i)
				placed->items.push_back(made[i]);
		}
		std::ostringstream o;
		o << "put \"" << s.name << "\" back: " << made.size() << " new page item(s), layer \"" << layerName << "\", ";
		if (spreadsUsed.size() <= 1)
			o << "on page " << page << "'s spread, where they stood on their spread";
		else
			o << "on " << spreadsUsed.size() << " spreads: the first on page " << page << "'s, each other one as many spreads after "
				 "it as it stood after the first one's, where it stood on its spread";
		o << " (ids";
		for (size_t i = 0; i < made.size(); ++i)
			o << (i > 0 ? ", " : " ") << made[i].Get();
		o << ").";
		for (size_t t = 0; t < s.threads.size() && t < firstFrames.size(); ++t)
		{
			const Slot::Thread& th = s.threads[t];
			InterfacePtr<IMultiColumnTextFrame> mcf(db, firstFrames[t], UseDefaultIID());
			InterfacePtr<ITextModel> model(mcf != nil ? mcf->QueryTextModel() : nil);
			const int32 now = (model != nil) ? model->GetPrimaryStoryThreadSpan() - 1 : -1;
			o << " Threaded again: " << FramesNamed(th) << " - one story (id " << (model != nil ? ::GetUID(model).Get() : 0)
			  << ") of " << now << " character(s)";
			if (static_cast<int32>(th.frames.size()) < th.framesInStory)
				o << "; " << th.frames.size() << " of the story's " << th.framesInStory << " frames were taken, so it holds what "
					 "they showed";
			else if (now == th.length)
				o << ", as many as the story had when taken";
			else
				o << " - NOT the " << th.length << " the story had when taken";
			o << ".";
		}
		o << " One undo step. The copy stays kept.";
		out = o.str();
		return !made.empty();
	}

	bool PutBackText(const KIDMCPKeep::Request& r, const Slot& s, std::string& out, KIDMCPKeep::Placed* placed)
	{
		UIDRef found(r.storyRef);
		std::string why;
		const bool storyGiven = found.GetDataBase() != nil && found.GetUID() != kInvalidUID;
		if ((r.story.empty() && !storyGiven) || !r.hasAt)
		{
			out = "put_back of text needs story (the story to insert into) and at (the text index) - nothing was put back";
			return false;
		}
		if (!storyGiven && !KIDMCPTextAttr::FindStory(r.story, found, why))
		{
			out = why;
			return false;
		}
		InterfacePtr<ITextModel> model(found, UseDefaultIID());
		const int32 total = (model != nil) ? model->TotalLength() : 0;
		if (r.at < 0 || r.at >= total)
		{
			std::ostringstream bad;
			bad << "at=" << r.at << " is outside the story (0.." << (total - 1) << ") - nothing was put back";
			out = bad.str();
			return false;
		}
		// A LOCKED STORY IS REFUSED (2026-11-07): the copy command goes through story.kesLocked (measured: kesPutBack put the
		//  text in).
		if (KIDMCPStoryLock::Held(found))
		{
			out = std::string(KIDMCPStoryLock::HeldWords()) + " - nothing was put back";
			return false;
		}
		if (ErrorUtils::PMGetGlobalErrorCode() != kSuccess)
		{
			out = "InDesign has an error pending from something before this, so no command is run now - nothing was put back";
			return false;
		}
		IDataBase* const sdb = s.store->GetScrapDataBase();
		Utils<ITextUtils> textUtils;
		// One command: the kept text over the empty range [at, at) - an insert (copy-mechanism-research's way back).
		InterfacePtr<ICommand> copy(textUtils.Exists() ? textUtils->QueryCopyStoryCommand(UIDRef(sdb, s.story), found,
			StoryRange(0, s.length), StoryRange(r.at, r.at)) : nil);
		const ErrorCode result = (copy != nil) ? CmdUtils::ProcessCommand(copy) : kFailure;
		if (result != kSuccess)
		{
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);
			out = "the copy of the kept text into the story failed - nothing was put back";
			return false;
		}
		if (placed != nil)
		{
			placed->db = found.GetDataBase();
			placed->story = found.GetUID();
			placed->at = r.at;
			placed->length = s.length;
		}
		std::ostringstream o;
		o << "put \"" << s.name << "\" back: " << s.length << " character(s) inserted at " << r.at << " of story " << r.story
		  << " (now [" << r.at << "-" << (r.at + s.length) << ")), its formatting with it - one undo step. The copy stays kept.";
		out = o.str();
		return true;
	}

	bool PutBack(const KIDMCPKeep::Request& r, std::string& out, KIDMCPKeep::Placed* placed)
	{
		const Slot* const s = Find(r.name);
		if (s == nil)
		{
			out = "nothing is kept as \"" + r.name + "\" - keep list names them";
			return false;
		}
		if (s->isText && (r.hasPage || !r.layer.empty()))
		{
			out = "page and layer are for page items - this copy is text (story and at). Nothing was put back.";
			return false;
		}
		if (!s->isText && (!r.story.empty() || r.hasAt))
		{
			out = "story and at are for text - this copy is page items (page and layer). Nothing was put back.";
			return false;
		}
		return s->isText ? PutBackText(r, *s, out, placed) : PutBackItems(r, *s, out, placed);
	}

	bool Drop(const std::string& name, std::string& out)
	{
		for (std::vector<Slot>::iterator it = gSlots.begin(); it != gSlots.end(); ++it)
		{
			if (it->name != name)
				continue;
			LetGo(*it);
			gSlots.erase(it);
			out = "dropped \"" + name + "\" - " + std::to_string(gSlots.size()) + " cop(ies) kept";
			return true;
		}
		out = "nothing is kept as \"" + name + "\" - keep list names them";
		return false;
	}

	void LetAll()
	{
		for (size_t i = 0; i < gSlots.size(); ++i)
			LetGo(gSlots[i]);
		std::vector<Slot>().swap(gSlots);
	}
}

void KIDMCPKeep::Names(std::vector<std::string>& out)
{
	out.clear();
	for (size_t i = 0; i < gSlots.size(); ++i)
		out.push_back(gSlots[i].name);
}

bool KIDMCPKeep::Rename(const std::string& from, const std::string& to)
{
	Slot* const s = Find(from);
	if (s == nil)
		return false;
	s->name = to;
	return true;
}

bool KIDMCPKeep::Run(const Request& r, std::string& out, Placed* placed)
{
	// THE OTHER TOOLS' WORDS FOR LETTING GO (2026-11-03, the usability round - text_focus takes them too): clear / remove / forget /
	//  delete drop the one named, or all of them without a name.
	std::string a = r.action;
	if (a == "clear" || a == "remove" || a == "forget" || a == "delete")
		a = r.name.empty() ? "drop_all" : "drop";
	if (a != "take" && a != "list" && a != "describe" && a != "put_back" && a != "drop" && a != "drop_all")
	{
		out = "keep's action is take, list (default), describe, put_back, drop or drop_all";
		return false;
	}
	// What one action takes is refused for another rather than ignored.
	if (a != "take" && (!r.items.empty() || !r.range.empty()))
	{
		out = "items and range are for action=take only - nothing was done";
		return false;
	}
	if (a != "put_back" && (r.hasPage || r.hasAt || !r.layer.empty()))
	{
		out = "page, layer and at are for action=put_back only - nothing was done";
		return false;
	}
	if (a != "take" && a != "put_back" && !r.story.empty())
	{
		out = "story is for take and put_back - nothing was done";
		return false;
	}
	if ((a == "list" || a == "drop_all") && !r.name.empty())
	{
		out = "name is not for " + a + " - nothing was done";
		return false;
	}
	if ((a == "describe" || a == "put_back" || a == "drop") && r.name.empty())
	{
		out = a + " needs name - keep list names the copies. Nothing was done.";
		return false;
	}
	// A TRIAL KEEPS NOTHING (2026-12-18, an evaluation): the copies live in this plug-in's own stores, which a trial's abort does
	//  not reach - a copy taken inside one stood after it. Inside a trial's step the stores are read and put back from (what
	//  put_back places is the document's, and goes with the abort) - not changed.
	if ((a == "take" || a == "drop" || a == "drop_all") && KIDMCPTrial::StepOpen())
	{
		out = "a trial keeps nothing: keep's " + a + " is refused inside one (trial=true, app.kesTrial) - the copies are this plug-in's, "
			  "out of the trial's reach. Nothing was done; " + (a == "take" ? std::string("take it") : std::string("let it go")) + " outside the trial.";
		return false;
	}
	if (a == "take")
		return Take(r, out);
	if (a == "list")
		return List(out);
	if (a == "describe")
		return Describe(r.name, out);
	if (a == "put_back")
		return PutBack(r, out, placed);
	if (a == "drop")
		return Drop(r.name, out);
	const size_t had = gSlots.size();
	LetAll();
	out = "dropped all " + std::to_string(had) + " cop(ies)";
	return true;
}

void KIDMCPKeep::Shutdown()
{
	LetAll();
}

// End, KIDMCPKeep.cpp.
