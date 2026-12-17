/* kid_xpath.h - the C entry points of the tool xpath (rust/kid-xpath, in kohaku_idmcp.lib): a document's index tables made
   into another plug-in's Find: XPath tree, and an XPath 3.1 expression asked of it on its own thread.

   The plug-in's KIDMCPXPathTool.cpp is the one caller. The answers are kid.h's.

   THE TABLES, as kid_xpath_start takes them: shape holds the count of tables, then for each its count of columns and its
   count of rows (1 + 2 x tables sizes); the spans of pool hold, for each table, its name, its columns' names, then its
   cells row by row. A cell is text (UTF-8); a null is an empty text. */

#ifndef KID_XPATH_H
#define KID_XPATH_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KidXPath KidXPath;

/* The index's tables an expression needs read. The answer: their names, as texts, in the order to read them. */
KidAnswer* kid_xpath_tables(const uint8_t* expression, size_t size);

/* How much of the stories to read into the table text_nodes (kid_xpath_tables names it) for an expression. The answer: one
   whole number - 1 the runs, 2 where the paragraphs, the tables and the cells are set (it composes), 4 whether text is
   overridden, 8 a cell's style.
   text_nodes (story, op, what, start, end, value): each story as Find/Change reads it, element by element in the order they
   stand - "o" an element opened (what its name: paragraph, span, ruby, run, footnote, table - value its id -, column, row,
   cell), "n" a row or a column that stands nowhere (no cell of its own starts in it), "a" an attribute of the element
   opened last (what its name), "t" text (value the characters [start, end) of the story's text model), "c" the element
   open closed, "i" an object anchored there (what its id, [start, end) its anchor, value how it is anchored: inline,
   custom, above - the index's items table says the rest of it). */
KidAnswer* kid_xpath_reads(const uint8_t* expression, size_t size);

/* Builds the tree from the tables and starts the expression on it: time_limit_ms its time (0: none of its own),
   timezone_minutes its implicit timezone (east of UTC). Never NULL: a question that could not start holds why, which
   kid_xpath_answer gives. Given back with kid_xpath_free. */
KidXPath* kid_xpath_start(const uint8_t* document, size_t document_size, const uint8_t* expression, size_t expression_size,
                          const size_t* shape, size_t shape_count, const KidSpan* spans, size_t span_count, const uint8_t* pool,
                          size_t pool_size, uint32_t time_limit_ms, int32_t timezone_minutes);

/* 1 when the question has ended, 0 while it runs on - waiting at most ms for it. */
int kid_xpath_wait(KidXPath* question, uint32_t ms);

/* Asks the question to stop: it ends soon after, its answer a "no" (KXLM0002). */
void kid_xpath_cancel(KidXPath* question);

/* The answer, waited for (asked once). A "yes": text 0 the answer's words; two whole numbers - how many nodes, how many
   values. A "no": why - an expression's fault with its code first (XPST0003 ..., KXLM0001 to KXLM0005 a limit). */
KidAnswer* kid_xpath_answer(KidXPath* question, size_t shown);

/* The answer as one JSON object, waited for (asked once, in place of kid_xpath_answer) - the tool's as=json. A "yes": text 0
   the object - "document", "nodes", "value_count", "tree", "listed" (each node's "line", and "story" "start" "end" or "id"),
   "more_nodes", "placeless", "values" (whole), "warnings", "notes". A "no": why, as kid_xpath_answer's. */
KidAnswer* kid_xpath_answer_json(KidXPath* question, size_t shown);

/* What the answer found, waited for (asked once, in place of kid_xpath_answer) - for a script. A "yes": a text for each of its
   first nodes (most of them) - "t story start end" a stretch of a story's text, "o id" an object (a story, a spread, a page, a
   page item, an image), "-" a node no thing stands for -, then a text for each value kept (the first 16); four whole numbers -
   how many nodes are handed, how many nodes there were, how many values there were, how many of the nodes are none of the
   document's (the document node itself: never handed). A "no": why, as kid_xpath_answer's. */
KidAnswer* kid_xpath_found(KidXPath* question, size_t most);

/* Gives a question back: one still running is stopped, and its thread waited for. */
void kid_xpath_free(KidXPath* question);

#ifdef __cplusplus
}
#endif

#endif /* KID_XPATH_H */
