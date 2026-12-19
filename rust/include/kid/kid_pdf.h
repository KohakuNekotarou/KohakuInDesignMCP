/* kid_pdf.h - the C entry points of Kohaku MCP for Adobe InDesign's PDF reader (rust/kid-pdf, in kohaku_idmcp.lib).

   The plug-in's KIDMCPPdfRead.cpp is the one caller: it keeps the C++ interface the rest of the plug-in uses and hands
   every question on to these.

   Each question returns an answer the caller owns and gives back with kid_pdf_free. An answer is never NULL unless
   there was no memory for the answer itself. kid_pdf_ok says whether it is a "yes"; a "no" has its reason in
   kid_pdf_why and nothing else. What an answer hands out - the reason, the page records, the inflated bytes - belongs
   to the answer and is gone with it. Nothing here throws, and a fault inside the library is a "no" with a reason.

   Any thread may ask; an answer is used by one thread at a time. */

#ifndef KID_PDF_H
#define KID_PDF_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KidPdfAnswer KidPdfAnswer;

enum { KID_PDF_BOXES = 5 }; /* media, crop, trim, bleed, art - in this order */

/* One page's boxes, as the file states them. */
typedef struct KidPdfBoxes
{
	uint8_t stated[KID_PDF_BOXES];  /* 0: the page states no such box */
	double box[KID_PDF_BOXES][4];   /* its four numbers in the file's own order */
	int32_t rotate;                 /* 0, 90, 180 or 270 */
	double user_unit;               /* 1 when none is stated */
} KidPdfBoxes;

/* The questions. A path is UTF-16, path_len code units, with no terminator needed. */
KidPdfAnswer* kid_pdf_page_count(const uint8_t* data, size_t size);
KidPdfAnswer* kid_pdf_page_count_file(const uint16_t* path, size_t path_len);
KidPdfAnswer* kid_pdf_page_boxes(const uint8_t* data, size_t size, int32_t page);
KidPdfAnswer* kid_pdf_page_boxes_file(const uint16_t* path, size_t path_len, int32_t page);
KidPdfAnswer* kid_pdf_source_pages(const uint8_t* data, size_t size);
KidPdfAnswer* kid_pdf_source_pages_file(const uint16_t* path, size_t path_len);
KidPdfAnswer* kid_pdf_inflate(const uint8_t* data, size_t size, size_t max_out);
KidPdfAnswer* kid_pdf_inflate_file(const uint16_t* path, size_t path_len, uint64_t offset, uint64_t length, size_t max_out);

/* Reading an answer. A NULL answer reads as a "no" with no reason. */
int kid_pdf_ok(const KidPdfAnswer* answer);
/* The reason of a "no", UTF-8, len bytes, not terminated. */
void kid_pdf_why(const KidPdfAnswer* answer, const char** text, size_t* len);
/* page_count: the number of pages. */
int32_t kid_pdf_count(const KidPdfAnswer* answer);
/* page_boxes: the boxes, written to out. */
void kid_pdf_boxes(const KidPdfAnswer* answer, KidPdfBoxes* out);
/* source_pages: how many pages there are, and one page's record (index from 0; past the last, everything is empty). */
size_t kid_pdf_sources(const KidPdfAnswer* answer);
void kid_pdf_source(const KidPdfAnswer* answer, size_t index, const uint32_t** uids, size_t* uid_count,
	const char** document_id, size_t* document_id_len, const char** original_id, size_t* original_id_len);
/* inflate: the bytes that came out. */
void kid_pdf_bytes(const KidPdfAnswer* answer, const uint8_t** data, size_t* len);

/* Gives an answer back (NULL is fine). */
void kid_pdf_free(KidPdfAnswer* answer);

#ifdef __cplusplus
}
#endif

#endif /* KID_PDF_H */
