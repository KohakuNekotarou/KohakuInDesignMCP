//========================================================================================
//
//  KIDMCPTransparency.h - spread / page / pageItem .kesUsesTransparency (2026-11-08): whether what prints there uses
//  transparency - what the Pages panel marks with its checkerboard and what transparency flattening has to deal with when the
//  document is printed or exported to PDF/X-1a.
//
//  WHAT A SCRIPT HAS INSTEAD: every item's transparency settings, one by one - its own, its stroke's, its fill's and its text's
//   (opacity, blend mode, the nine effects each), a group's above its items, a placed graphic's own transparency (an alpha
//   channel, a PDF's or an AI's transparent content - pdf.kesHasTransparency) - and the master items each page shows. Easy to
//   miss one, slow on a long document.
//  WHAT C++ HAS: the document's IXPManager (kDocWorkspaceBoss) - InDesign's own answer. SpreadContainsTransparency searches the
//   content of a spread, its masters included, within a rectangle (a page: "whether a given page has transparency"); it is given
//   the flags of printing (hidden and non-printing layers skipped, items as they print). ItemHasTransparency asks one item.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPTransparency_h__
#define __KIDMCPTransparency_h__

#include "IPMUnknown.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPTransparency
{
	/** spread / page / pageItem .kesUsesTransparency, read-only: a spread - anything on it that prints, its masters' items
		included; a page - what prints within the page's bounds, its master's items included; a page item - the item itself. */
	ErrorCode Get(IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPTransparency_h__
