/* kid_tables.h - the C entry points of the plug-in's lookup tables (rust/kid-tables, in kohaku_idmcp.lib): what a
   script can reach of the language (KIDMCPScriptApi.h), and the names of InDesign's bosses by ClassID
   (KIDMCPClassNames.h, KIDMCPCmdNames.h).

   A NAME COMES BACK AS A POINTER to a NUL-terminated text that stands for as long as the program runs: it is not
   given back, and the caller may keep it. */

#ifndef KID_TABLES_H
#define KID_TABLES_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The rows of the script table whose name or note contains the query (no regard to case), in the dom tool's shape.
   Whole number 0: how many entries matched. Text 0: their rows, each ending in a line end. */
KidAnswer* kid_scriptapi_find(const uint8_t* query, size_t size);

/* A dom find with its Japanese words read as the English a search of the DOM needs (the Japanese for "folio" as "page
   number" - rust/kid-tables/src/dtp_words.rs, 2026-12-17). Text 0: the find to search for. Text 1: what was read, in UTF-8
   ("<the Japanese> = page number"). No texts: none of its words is one of them. */
KidAnswer* kid_dtp_words(const uint8_t* find, size_t size);

/* How many entries the script table holds, and the day every one of them was measured. */
int         kid_scriptapi_count(void);
const char* kid_scriptapi_measured_on(void);

/* A persistent boss's name by its ClassID ("kSplineItemBoss" for 0x6201); NULL for one the table does not have. */
const char* kid_class_name(uint32_t class_id);

/* The ClassID of the persistent boss of exactly that name; 0 when there is none. */
uint32_t kid_class_by_name(const uint8_t* name, size_t size);

/* A command boss's name by its ClassID; NULL for one the table does not have. */
const char* kid_cmd_name(uint32_t class_id);

/* A service's name by its ServiceID ("kConversionService" for 0x10c); NULL for one the table does not have (2026-11-25,
   app.kesPlugInDetails - the Debug build's service registry dump). */
const char* kid_service_name(uint32_t service_id);

/* What providing that service means, in plain English ("converts documents made by older versions"); NULL for a service
   the words table (rust/kid-tables/src/service_words.rs) does not speak of. */
const char* kid_service_words(uint32_t service_id);

/* Every ServiceID InDesign 20.5 registered, named or not (2026-12-02): how many, and the n-th from 0 (0 out of range) - what
   the plug-in manager asks the service registry about one by one, its own list of them being for internal use only. */
int kid_service_id_count(void);
uint32_t kid_service_id_at(int n);

#ifdef __cplusplus
}
#endif

#endif /* KID_TABLES_H */
