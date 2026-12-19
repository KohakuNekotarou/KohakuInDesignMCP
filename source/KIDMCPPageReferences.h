//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - text.kesPageReferences (2026-12-11): the index's page references whose markers stand in a text,
//  as the DOM's PageReference objects - and so, by their parent, their topics.
//
//  WHY: the DOM leads from a page reference to its marker (pageReference.sourceText) and to its topic (pageReference.parent), and
//   not back: a script holding the marker - a find for index markers, a selection - reaches its page reference only by walking every
//   topic's page references and comparing where each stands.
//  HOW: a marker is a character (U+FEFF) that owns the page entry (kIndexPageEntryBoss, an owned item - IOwnedItem); the story's
//   owned item strand gives the ones in a range (IItemStrand::CollectOwnedItems - KIDMCPIndexNotes' way to its notes), and the
//   entry is the PageReference itself (its IScript).
//
//========================================================================================

#ifndef __KIDMCPPageReferences_h__
#define __KIDMCPPageReferences_h__

#include "IPMUnknown.h"		// ErrorCode

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPPageReferences
{
	/** story / text .kesPageReferences, read-only: the page references whose markers stand in it, in text order; [] when none.
		An insertion point gives the one whose marker stands at it - the insertion point pageReference.sourceText gives. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPPageReferences_h__

// End, KIDMCPPageReferences.h.
