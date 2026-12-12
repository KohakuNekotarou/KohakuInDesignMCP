//========================================================================================
//
//  KIDMCPXRefState.cpp - crossReferenceSource.kesOutOfDate / kesDestinationState / kesUpdatedContents: see KIDMCPXRefState.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IHyperlink.h"
#include "IHyperlinkTable.h"			// GetHyperlinkOfSource - the hyperlink a source belongs to
#include "IHyperlinkUtils.h"			// GetXRefPageString / GetXRefChapterString - the destination's state and numbers
#include "IScript.h"
#include "IScriptRequestData.h"
#include "IXRefInfoData.h"				// IsOutOfDate / NeedStatusCheck / CheckXRefStatus / GetXRefSourceContent
#include "PersistUtils.h"				// ::GetUIDRef
#include "ScriptData.h"
#include "Utils.h"
#include "WideString.h"

#include "KIDMCPXRefState.h"
#include "KIDMCPEnumWords.h"		// EnumOf - the state as KesDestinationState's member
#include "KIDMCPScriptingDefs.h"

#include <map>

namespace
{
/** The words a script reads for IHyperlinkUtils::XRefDestStatus (its header's order). */
const char* StateName(IHyperlinkUtils::XRefDestStatus status)
{
	switch (status)
	{
		case IHyperlinkUtils::kXRDS_OK:					return "ok";
		case IHyperlinkUtils::kXRDS_HiddenLayer:		return "hiddenLayer";
		case IHyperlinkUtils::kXRDS_MasterPage:			return "masterPage";
		case IHyperlinkUtils::kXRDS_Pasteboard:			return "pasteboard";
		case IHyperlinkUtils::kXRDS_Overset:			return "overset";
		case IHyperlinkUtils::kXRDS_HiddenCondition:	return "hiddenCondition";
		case IHyperlinkUtils::kXRDS_Deleted:			return "deleted";
		case IHyperlinkUtils::kXRDS_Note:				return "note";
		case IHyperlinkUtils::kXRDS_OtherLocation:		return "otherLocation";
		case IHyperlinkUtils::kXRDS_Missing:			return "missing";
		case IHyperlinkUtils::kXRDS_HiddenItem:			return "hiddenItem";
		default:										return "unknown";
	}
}

}	// anonymous namespace


ErrorCode KIDMCPXRefState::Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why)
{
	const UIDRef source = ::GetUIDRef(script);
	IDataBase* const db = source.GetDataBase();
	InterfacePtr<IXRefInfoData> info(source, UseDefaultIID());
	if (db == nil || info == nil || !info->IsXRef())
	{
		why = "this is not a cross-reference source (document.crossReferenceSources[n])";
		return kInvalidParameterError;
	}
	InterfacePtr<IHyperlinkTable> table(db, db->GetRootUID(), UseDefaultIID());
	InterfacePtr<IHyperlink> link(db, (table != nil) ? table->GetHyperlinkOfSource(source) : kInvalidUID, UseDefaultIID());
	if (link == nil)
	{
		why = "this cross-reference source has no hyperlink yet - document.hyperlinks.add(source, destination) links it";
		return kFailure;
	}
	Utils<IHyperlinkUtils> utils;
	if (!utils)
	{
		why = "InDesign's hyperlink utilities could not be had";
		return kFailure;
	}

	ScriptData out;
	if (propID.Get() == p_KIDMCPOutOfDate)
	{
		// CHECKED FIRST WHEN IT NEEDS A CHECK, as InDesign's Hyperlinks panel does when idle: right after the destination changed,
		//  IsOutOfDate() still says false (measured). CheckXRefStatus neither marks the document modified nor adds an undo step
		//  (measured on a saved document).
		if (info->NeedStatusCheck())
		{
			bool16 linkChanged = kFalse;
			(void)info->CheckXRefStatus(linkChanged);
		}
		bool outOfDate = info->IsOutOfDate() ? true : false;
		// A PAGE OR CHAPTER NUMBER THAT WOULD READ OTHERWISE IS NOT SEEN BY THAT CHECK (measured 2026-11-07, suite catalogpicks:
		//  the destination's frame moved to page 1 - its story's text untouched, so no check was due - and IsOutOfDate said false
		//  while the page number would read 1, not 2: InDesign notices it only when idle). The numbers the source shows, kept with it,
		//  are compared with the destination's now. A format without a page (chapter) number keeps none, and is not compared.
		//  NOT FOR A DESTINATION IN ANOTHER DOCUMENT: its numbers are that document's destination's, and the way to that -
		//  IHyperlink::GetDestinationUIDRef - took InDesign down once that document was closed (kesUpdatedContents below).
		//  InDesign's own verdict alone, there.
		if (!outOfDate && !link->IsExternalDestination())
		{
			const PMString shownPage(info->GetPageNumString()), shownChapter(info->GetChapterNumString());
			WideString page, chapter;
			if (!shownPage.IsEmpty())
			{
				(void)utils->GetXRefPageString(link, &page, kTrue);
				outOfDate = (PMString(page) != shownPage);
			}
			if (!outOfDate && !shownChapter.IsEmpty())
			{
				(void)utils->GetXRefChapterString(link, &chapter);
				outOfDate = (PMString(chapter) != shownChapter);
			}
		}
		out.SetBoolean(outOfDate ? kTrue : kFalse);
	}
	else if (propID.Get() == p_KIDMCPDestinationState)
		// The state alone, no string asked - of a destination in another document too, that document closed (the suite
		//  catalogpicks' xref-external-closed reads it there).
		out = KIDMCPEnumWords::EnumOf(KIDMCPEnumWords::kDestinationState, StateName(utils->GetXRefPageString(link, nil, kTrue)));	// KesDestinationState's member (2026-11-16)
	else
	{
		// What update() would write: the format's text built from the destination, with its page and chapter numbers put in where
		// they go (GetXRefSourceContent leaves those places out of the text and says where they are). Text variables and anchored
		// objects of a format are left out.
		PMString content;
		K2Vector<CharStyleRange> styles;
		K2Vector<uint32> pageAt, chapterAt;
		std::map<TextIndex, WideString> variables;
		std::map<TextIndex, TextIndex> inlines;
		// A DESTINATION IN ANOTHER DOCUMENT IS NOT READ (2026-11-07, measured while using these as a script writer would): it is of
		//  that document's database, and IHyperlink::GetDestinationUIDRef - the way to it - took InDesign down (a pure virtual call in
		//  HYPERLINKS.RPLN) once that document was closed; while it was open it answered right. No call tells, without opening it,
		//  whether that document is open. So the text is left empty for any external destination (this document's UIDRef with the
		//  other's UID gave an empty text, and no crash, the day before it was tried).
		const IHyperlinkUtils::XRefDestStatus status = link->IsExternalDestination() ? IHyperlinkUtils::kXRDS_Missing
			: info->GetXRefSourceContent(UIDRef(db, link->GetDestinationUID()), content, styles, pageAt, chapterAt, &variables, &inlines);
		WideString text;
		if (status != IHyperlinkUtils::kXRDS_Missing)
		{
			// THE CONTENT HOLDS A MARKER CHARACTER WHERE A NUMBER GOES (U+0018 for a page number - measured 2026-11-07: the first
			//  version put the number in before it, and the marker stayed, invisible in a printout) - the number replaces it, as the
			//  source shows it. A place past the end, or one with no marker there, takes the number in.
			WideString page, chapter;
			(void)utils->GetXRefPageString(link, &page, kTrue);
			(void)utils->GetXRefChapterString(link, &chapter);
			std::map<int32, WideString> fill;
			for (size_t i = 0; i < pageAt.size(); ++i)
				fill[static_cast<int32>(pageAt[i])] = page;
			for (size_t i = 0; i < chapterAt.size(); ++i)
				fill[static_cast<int32>(chapterAt[i])] = chapter;
			// THE PLACES COUNT CHARACTERS, NOT UTF-16 UNITS (measured 2026-11-07, suite catalogpicks xref-wide-character: a paragraph
			//  beginning with U+2000B - counted in UTF-16 units, the number went one character early and the marker stayed).
			const WideString built(content);
			int32 at = 0;
			for (WideString::const_iterator c = built.begin(); c != built.end(); ++c, ++at)
			{
				std::map<int32, WideString>::const_iterator f = fill.find(at);
				if (f != fill.end())
				{
					text.Append(f->second);
					if (static_cast<uint32>(*c) < 0x20)
						continue;		// the marker the number stands for
				}
				text.Append(UTF32TextChar(*c));
			}
			std::map<int32, WideString>::const_iterator f = fill.find(at);
			if (f != fill.end())
				text.Append(f->second);
		}
		out.SetPMString(PMString(text));
	}
	data->AppendReturnData(script, propID, out);
	return kSuccess;
}

// End, KIDMCPXRefState.cpp.
