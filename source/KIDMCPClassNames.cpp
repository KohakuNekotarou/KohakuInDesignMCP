//========================================================================================
//
//  KIDMCPClassNames.cpp - a persistent boss's name by its ClassID (KIDMCPClassNames.h: why a table, and where it comes from).
//
//  THE TABLE AND ITS SEARCH ARE THE RUST PART'S (rust/kid-tables; 2026-11-24)
//   writes the table there (rust/kid-tables/src/class_names.rs - it wrote KIDMCPClassNames.inc until that day). This
//   file hands the questions on through rust/include/kid/kid_tables.h. A name it returns stands for as long as the
//   program runs, as the table's own did.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "KIDMCPClassNames.h"
#include "KIDMCPRust.h"
#include "kid/kid_tables.h"


/* Find
*/
const char* KIDMCPClassNames::Find(uint32 classID)
{
	return ::kid_class_name(classID);
}

/* FindByName
*/
uint32 KIDMCPClassNames::FindByName(const std::string& name)
{
	return ::kid_class_by_name(KIDMCPRust::Bytes(name), name.size());
}

// End, KIDMCPClassNames.cpp.
