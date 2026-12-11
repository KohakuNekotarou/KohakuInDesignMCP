//========================================================================================
//
//  KIDMCPCmdNames.h - the name of an InDesign command boss by its ClassID (2026-11-08, the command log).
//  A Release build cannot give it at run time - IObjectModel::GetIDName answers empty
//  for every id (KIDMCPDirtyWatch.h) - so the names are a table generated from the Debug build's object model dump
//  (> rust/kid-tables/src/cmd_names.rs, where the table and its search are since 2026-11-24: the 1,963 bosses of InDesign 20 that carry IID_ICOMMAND). A command
//  new since then, or a plug-in's own, is not in it: the caller says its number.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPCmdNames_h__
#define __KIDMCPCmdNames_h__

namespace KIDMCPCmdNames
{
	/** "kInsertTextCmdBoss" for 0x21a; nil for a ClassID the table does not hold. A binary search - safe on any thread. */
	const char* Find(uint32 classID);
}

#endif
