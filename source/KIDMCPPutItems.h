//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - PAGE ITEMS PUT SOMEWHERE, AND LET FALL (2026-11-15): app.kesPutEach(items, places) and
//  app.kesFall(items, formula, seconds) - letters made into shapes, placed along a line or let fall like so many grains.
//
//  ONE COMMAND FOR THEM ALL: every item's new matrix (KIDMCPPlace: its shape kept, turned about its middle, the middle put
//   somewhere) set by one kSetPMMatrixCmdBoss - IPMMatrixListData::Set and SetItemList - so hundreds of letters move in one
//   step a frame, and one door call is one undo step.
//  AN ITEM OF SEVERAL PIECES FALLS APART INTO THEM: an outlined line of text (story.createOutlines - ONE item a line, 0.1 s;
//   measured: one letter at a time is 12 ms a letter) falls letter by letter, its paths rewritten (KIDMCPPlace::Pieces / MovePiece)
//   - no item a letter, so a frame is one command a line. Any other item falls whole: its matrix moves.
//  kesFall KEEPS NOTHING BETWEEN CALLS but each item's own label "kesHome": the matrix it stood at before its first fall
//   (or, falling in pieces, its paths there), the page it stood on - the room - and the item it was written for: a copy carries
//   its original's label and is another item, so where a copy stands is its home. The physics (KIDMCPParticles) is worked out
//   from 0 seconds every call, in the room and from the rulers' zero of the items' home - not of where a fall has left them.
//  NOTHING IS PUT BEYOND THE PASTEBOARD: InDesign's command asks nothing (measured 2026-12-13: a rectangle went to 1e300 pt),
//   so a place more than a pasteboard past the spread's is refused (KIDMCPItemSize::BeyondPasteboard), and a label whose home is
//   there is read as none. A thing thrown above its page is within that, and falls on.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPPutItems_h__
#define __KIDMCPPutItems_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPPutItems
{
	/** app.kesPutEach(items, places): each item's middle put at its row's [x, y] - as the rulers give them, in the script's
		units - and the item turned to its row's angle, as rotationAngle counts it (kesPointsAlong's answer as it is). Its
		shape is kept. One undo step; nothing is answered. Refused in words, nothing moved: no items, a row too few or too many,
		an item locked, in text (itself, or a group or a frame it is in), or of another document, a place beyond the pasteboard. */
	ErrorCode PutEach(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** app.kesFall(items, formula, seconds): every item where it is `seconds` after it was let go from its home - falling,
		bouncing on the page's foot and sides, turning, heaping up (KIDMCPParticles' rules, as text.kesStyleEach's formula is
		written). 0 seconds puts each item home and takes its label away - wherever it stands. One undo step; nothing is answered.
		Refused in words, nothing moved: as kesPutEach, and items of more than one page, more than 2,000 items or 60 seconds, a
		rule the physics does not know. */
	ErrorCode Fall(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPPutItems_h__
