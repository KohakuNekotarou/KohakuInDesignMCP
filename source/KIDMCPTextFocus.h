//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - A text_focus MARK'S TEXT FOCUS, OF KIDMCP'S OWN CLASS (2026-10-28 - the C++ strengths
//  plan):
//  a focus the person's Undo and Redo put back. Another plug-in's code (2026-10-26), itself another plug-in's code (2026-10-14),
//  copied. InDesign's own focus (kTextFocusBoss) follows typing and deleting but not an Undo or a Redo (measured); a focus
//  whose range is a snapshot VIEW interface, marked dirty before every change and targeting its document's database,
//  follows both (measured in a test plug-in: four Undos and four Redos, a
//  paragraph pasted and undone, a Change All). kKIDMCPTextFocusBoss is kTextFocusBoss with IID_ITEXTFOCUS replaced and
//  nothing else - the shape of InDesign's own selection and walker foci. Made by ITextFocusManager::NewFocus(range,
//  kKIDMCPTextFocusBoss) - KIDMCPTextFoci, which also sets and clears its target database.
//
//  WHY A SCRIPT CANNOT HAVE THIS: a script points at text by its index (or by a Text object that is an index), and every
//   edit before it shifts that; what follows text in the DOM is saved into the document (bookmarks, hyperlink
//   destinations) and dirties it. A focus is in memory only: making one changes nothing and adds no undo step.
//
//  ONE THING IT CANNOT FOLLOW, AND SAYS SO: an Undo or a Redo of a change to its story that it holds no snapshot of - an
//  edit made before the mark was pinned, or its story deleted and brought back. InDesign then calls the view interface's
//  ResetView, and the mark is LOST from then on (IsLost) - its range is where it stopped, never trusted again.
//
//========================================================================================

#ifndef __KIDMCPTextFocus_h__
#define __KIDMCPTextFocus_h__

class ITextFocus;

namespace KIDMCPTextFocus
{
	/** Has this focus met an Undo or a Redo it could not follow (ResetView)? false for a focus of any other class. */
	bool IsLost(const ITextFocus* focus);
}

#endif // __KIDMCPTextFocus_h__

// End, KIDMCPTextFocus.h.
