/* kid_index.h - the C entry points of the document index's tables (rust/kid-index, in kohaku_idmcp.lib).

   The plug-in's KIDMCPIndexSchema.cpp is the one caller. The answers are kid.h's.

   A COLUMN IN AN ANSWER: two texts (its name, its path), two whole numbers (position, how many steps), and for each step
   one text (its name) and two whole numbers (has an index, the index).
   A TABLE IN AN ANSWER: two texts (its name, its objects as written), four whole numbers (custom, how many object steps,
   key columns, columns), the object steps and the key columns as texts, and then its columns. */

#ifndef KID_INDEX_H
#define KID_INDEX_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A column as a caller writes it. The answer: the column - or why not. */
KidAnswer* kid_index_column(const uint8_t* text, size_t size);

/* A table's objects as a caller writes them. The answer: the steps, as texts - or why not. */
KidAnswer* kid_index_objects(const uint8_t* text, size_t size);

/* Whether a name may be a table's. The answer: yes - or why not. */
KidAnswer* kid_index_table_name(const uint8_t* name, size_t size);

/* A table a caller defines; its columns are spans of pool. The answer: the table - or why not. */
KidAnswer* kid_index_make_table(const uint8_t* name, size_t name_size, const uint8_t* objects, size_t objects_size, const KidSpan* columns,
                                size_t column_count, const uint8_t* pool, size_t pool_size);

/* The default tables. The answer: one whole number (how many), then the tables. */
KidAnswer* kid_index_defaults(void);

/* The statements that put a table's differences into meta.changes. names are spans of pool: the table's name, then
   key_count names of its key columns, then the names of all its columns. The answer: the statements, as texts. */
KidAnswer* kid_index_changes_sql(const KidSpan* names, size_t name_count, size_t key_count, const uint8_t* pool, size_t pool_size);

/* The statement that keeps a table as it is now as before.<table>. The answer: text 0. */
KidAnswer* kid_index_keep_sql(const uint8_t* name, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* KID_INDEX_H */
