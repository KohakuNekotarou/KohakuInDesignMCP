//========================================================================================
//
//  KIDMCPClassNames.h - the name of an InDesign persistent boss by its ClassID (2026-11-21, document.kesObjectCounts and
//  kesListObjects). A Release build cannot give it at run time -
//  IObjectModel::GetIDName answers empty for every id (KIDMCPDirtyWatch.h) - so the names are a table generated from the Debug
//  build's object model dump (> rust/kid-tables/src/class_names.rs, where the table and its search are since 2026-11-24: the 3,991 bosses of InDesign 20.5 that
//  carry IID_IPMPERSIST - every kind of object a document's database can hold). A class new since then, or a plug-in's own, is not
//  in it: the caller says its number. (KIDMCPCmdNames is the same table for the command bosses.)
//
//========================================================================================

#pragma once
#ifndef __KIDMCPClassNames_h__
#define __KIDMCPClassNames_h__

#include <string>

namespace KIDMCPClassNames
{
	/** "kSplineItemBoss" for 0x6201; nil for a ClassID the table does not hold. A binary search - safe on any thread. */
	const char* Find(uint32 classID);

	/** 0x6201 for "kSplineItemBoss" (the exact spelling); 0 for a name the table does not hold. A walk of the table. */
	uint32 FindByName(const std::string& name);

	/** A class as the entries say it: its name, or "0x" and its number in hex for one the table does not hold. */
	std::string Word(uint32 classID);
}

#endif

// End, KIDMCPClassNames.h.
