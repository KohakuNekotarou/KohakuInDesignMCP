/* kid_ruby.h - the C entry points of the ruby tool's notation (rust/kid-ruby, in kohaku_idmcp.lib).

   The plug-in's KIDMCPRubyMarkup.cpp is the one caller. The answers are kid.h's. */

#ifndef KID_RUBY_H
#define KID_RUBY_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

/* How many characters (code points, not bytes) a UTF-8 string holds. */
int32_t kid_ruby_count_chars(const uint8_t* utf8, size_t size);

/* One paragraph as notation. A run is three numbers of runs (at, len, group) and one span of pool (its reading).
   The answer: text 0 is the notation. */
KidAnswer* kid_ruby_build(const uint8_t* text, size_t size, const int32_t* runs, const KidSpan* readings, size_t run_count,
                          const uint8_t* pool, size_t pool_size);

/* One paragraph of notation read back. The answer - on a "no" too, as far as the reading got: text 0 is the plain text;
   then for each run three whole numbers (at, len, group) and one text (its reading: texts 1 and on). */
KidAnswer* kid_ruby_parse(const uint8_t* markup, size_t size);

/* An apply payload split into the paragraphs it names. The answer - on a "no" too, as far as it got: for each line one
   whole number (its index) and one text (its notation). */
KidAnswer* kid_ruby_split(const uint8_t* payload, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* KID_RUBY_H */
