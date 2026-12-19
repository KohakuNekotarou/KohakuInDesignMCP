/* kid.h - the answer the small Rust parts of Kohaku MCP for Adobe InDesign share (rust/kid-capi, in kohaku_idmcp.lib).

   A question (kid_ruby.h and the headers beside it declare them) returns an answer the caller owns and gives back with
   kid_free. An answer is never NULL unless there was no memory for the answer itself. kid_ok says whether it is a
   "yes"; a "no" has its reason in kid_why. Beside that an answer holds three lists - whole numbers, real numbers,
   texts - and WHAT STANDS IN THEM IS SAID BY THE QUESTION'S OWN DECLARATION, in order. What an answer hands out belongs
   to the answer and is gone with it. Nothing here throws, and a fault inside the library is a "no" with a reason.

   A TEXT IS BYTES, len of them, not terminated, and need not be UTF-8: what came in is given as it stood.

   Any thread may ask; an answer is used by one thread at a time.

   The plug-in reads an answer through source\KIDMCPRust.h. */

#ifndef KID_H
#define KID_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KidAnswer KidAnswer;

/* Bytes of a pool the caller passes beside it: how a question is given a list of strings. */
typedef struct KidSpan
{
	size_t off, len;
} KidSpan;

int    kid_ok(const KidAnswer* answer);
void   kid_why(const KidAnswer* answer, const uint8_t** text, size_t* len);
void   kid_ints(const KidAnswer* answer, const int64_t** numbers, size_t* count);
void   kid_reals(const KidAnswer* answer, const double** numbers, size_t* count);
size_t kid_texts(const KidAnswer* answer);
void   kid_text(const KidAnswer* answer, size_t index, const uint8_t** text, size_t* len);
void   kid_free(KidAnswer* answer);

#ifdef __cplusplus
}
#endif

#endif /* KID_H */
