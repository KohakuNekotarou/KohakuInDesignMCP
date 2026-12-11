//========================================================================================
//
//  KIDMCPCmdNames.cpp - a command boss's name by its ClassID (KIDMCPCmdNames.h: why a table, and where it comes from).
//
//  THE TABLE AND ITS SEARCH ARE THE RUST PART'S (rust/kid-tables; 2026-11-24)
//   writes the table there (rust/kid-tables/src/cmd_names.rs - it wrote KIDMCPCmdNames.inc until that day). This file
//   hands the question on through rust/include/kid/kid_tables.h. A name it returns stands for as long as the program
//   runs, as the table's own did.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPCmdNames.h"
#include "kid/kid_tables.h"


/* Find
*/
const char* KIDMCPCmdNames::Find(uint32 classID)
{
	return ::kid_cmd_name(classID);
}

// End, KIDMCPCmdNames.cpp.
