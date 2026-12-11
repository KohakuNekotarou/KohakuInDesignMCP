//========================================================================================
//
//  KIDMCPStyleUse.h - paragraphStyle / characterStyle.kesUseCount (2026-11-07, UserVoice 39059389 "Deleting unused paragraph
//  styles in one fell swoop", in a book too): how many paragraphs a paragraph style is applied to, or characters a character style
//  is, in its document's text - every story, framed or not (IStoryList's every text model), overset text, table cells, footnotes,
//  notes and hidden conditional text alike: they are all in a story's text model.
//    A script can only walk paragraphs (story.paragraphs - and a table's cells and a footnote's text separately), which is slow and
//  easy to leave a corner out of; InDesign's Select All Unused is a panel's menu item, one document at a time. This reads the
//  paragraph and character attribute strands (IAttributeStrand::GetStyleUID) once per document state and answers every style from
//  that one reading.
//  A PARAGRAPH IS COUNTED ONE BY ONE (IComposeScanner::FindSurroundingParagraph): a run of the paragraph strand spans every
//   paragraph in a row with the same attributes (one run was eight
//   paragraphs), so counting runs would under-count. SnpCreateCrossReference.cpp walks a run's paragraphs the same way.
//  0 IS "NO TEXT HAS IT", NOT "UNUSED": a style can still be another's Based On or Next Style, an object, cell or TOC style's, a
//   GREP or nested style's, the footnotes' - what deleting it would change is the caller's to look at (docs/samples).
//  WHAT IS NOBODY'S TEXT IS NOT COUNTED (2026-11-10): the paragraph mark every text model ends in (no character of the DOM's), and
//   in the XML backing store - the text model no person reaches, there in every document - the zero-width markers of the XML
//   elements and a paragraph that holds nothing else. Counted, a new document's [Basic Paragraph] read one paragraph too many.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPStyleUse_h__
#define __KIDMCPStyleUse_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IDataBase;
class IScript;
class IScriptRequestData;
class UIDRef;

namespace KIDMCPStyleUse
{
	/** Paragraphs a paragraph style is applied to, or characters a character style is, in its document's text. An application
		default style (app.paragraphStyles) is applied to no text: 0. @return false, with why, when style is neither. */
	bool Count(const UIDRef& style, int32& count, std::string& why);

	/** kesUseCount - read-only. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, const ScriptID& propID, std::string& why);

	/** A document is closing (KIDMCPDocWatch): its reading goes - the address may be the next document's, and a new document's
		stories can match a closed one's in every number the reading is keyed on. */
	void Forget(IDataBase* db);
}

#endif // __KIDMCPStyleUse_h__

// End, KIDMCPStyleUse.h.
