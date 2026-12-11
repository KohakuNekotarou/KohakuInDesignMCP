//========================================================================================
//
//  KIDMCPTableMove.h - row / column .kesMove(reference, position) and .kesDuplicate(reference, position) (2026-11-07, from
//  the capability catalogue, B-221): rows or columns moved or duplicated to another place of their table, as
//  dragging them does - their cells' text, formatting, styles, graphics and anchored objects with them. The DOM's Row and Column
//  can merge, split, redistribute and be removed (21.0, every member), never moved: a script adds rows, copies the contents over
//  and removes the old ones, which loses what contents does not carry.
//
//  MEASURED BEFORE IT WAS WRITTEN (a probe, rows / cols, InDesign 21.0.2):
//    ITableCommands::MoveRows(table, the row's GridArea, 2, eAfter, move) on a 4 x 3 table moved r0 under r2 (r1 r2 r0 r3);
//    MoveColumns(column 2, to 0, eBefore, duplicate) put its copy first (4 columns). One undo step each, InDesign's own name
//    ("Move Columns" - the drag's).
//
//  A range of rows (rows.itemByRange) comes as several objects, or as one standing for several: either way they are moved in ONE
//  command, side by side - moved one by one, each later object would still name the place it had before the first one moved.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPTableMove_h__
#define __KIDMCPTableMove_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID
#include "ScriptData.h"			// ScriptList

class IScriptRequestData;

namespace KIDMCPTableMove
{
	/** kesMove / kesDuplicate on the rows or the columns of scriptList - of one table, side by side - in one command. Each object
		is answered with the index of its row or column after the command (a duplicate's: its copy's); what cannot be done is set as
		the global error, in words, and answered to every object. */
	void MoveList(const ScriptID& methodID, IScriptRequestData* data, const ScriptList& scriptList);
}

#endif // __KIDMCPTableMove_h__

// End, KIDMCPTableMove.h.
