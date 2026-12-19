//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a PDF's page count, read from the file's own structure.
//
//  WHY THIS EXISTS. app.kesPDFPageCount asked InDesign's importer, the only public way in: place page k on a hidden
//  sheet, see whether page k came back, double and halve (KIDMCPPdfShot::PageCount). Right, but a dozen placements for a
//  few dozen pages, main thread only, and a document made and closed for a number the file states itself:
//  trailer -> /Root -> /Pages -> /Count. This reads that.
//
//  WHAT IT READS, AND NOTHING MORE. The cross-reference table or stream (with /Prev, and a hybrid file's /XRefStm),
//  object streams, FlateDecode with its predictors, and the page tree. No content streams, no fonts, no images, no
//  drawing. It is not a PDF library and is not meant to grow into one.
//
//  IT ANSWERS ONLY WHEN TWO COUNTS AGREE: the root's /Count, and the leaves found by walking /Kids. Everything else is
//  a "no" with the reason - an encrypted file (whether InDesign places one is InDesign's to say), a cross-reference
//  that does not lead where it says, a filter not decoded here, a tree that loops - and the caller asks the importer
//  as before. The slow road is never lost; this one is taken when it is certain.
//
//  THE READING IS IN RUST (2026-11-23): rust/kid-pdf, no unsafe code - this interface hands each question to its C entry
//  points (KIDMCPPdfRead.cpp). No SDK in here either, so the offline test (a test program) builds this file
//  as it stands, and holds the Rust reader against the C++ reader it replaced. No object model is touched, so any
//  thread may call it.
//
//========================================================================================

#ifndef __KIDMCPPdfRead_h__
#define __KIDMCPPdfRead_h__

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

/** Reading a PDF's structure without InDesign. */
namespace KIDMCPPdfRead
{

/** How many pages the PDF at path has.

	@param path IN the file, as a full Windows path.
	@param count OUT the number of pages; only meaningful when true is returned.
	@param why OUT on a "no", what stood in the way - for a log; the caller's next step is the importer either way.
	@return true when /Count and the walked page tree agree. false for a file that cannot be opened, is encrypted,
	        or whose structure this does not follow to the end.
*/
bool PageCount(const std::wstring& path, int32_t& count, std::string& why);

/** The same over a file already in memory (the offline test's way in). */
bool PageCount(const unsigned char* data, size_t size, int32_t& count, std::string& why);

/** One page's boxes, as the file states them (app.kesPDFPageBoxes). */
struct PageBoxes
{
	enum { kMedia, kCrop, kTrim, kBleed, kArt, kBoxCount };

	bool stated[kBoxCount];		// false: the page states no such box (and, for the media and crop boxes, no node above it does)
	double box[kBoxCount][4];	// its four numbers in the file's own order - usually left, bottom, right, top; not put in order here
	int32_t rotate;				// /Rotate, the page's own or inherited, as a viewer takes it: 0, 90, 180 or 270 (-90 is 270);
								//  0 when none is stated, or what is stated is no multiple of 90
	double userUnit;			// /UserUnit; 1 when none is stated
};

/** The boxes of one page. The media box, the crop box and the rotation are inherited down the page tree, as the format
	says; the trim, bleed and art boxes are the page's own or absent - nothing is filled in for a box that is not stated.

	@param page IN the page, counting from 1.
	@return false with why for whatever PageCount refuses, for a page the file does not have, and for a box that is
	        not four numbers.
*/
bool PageBoxesOf(const std::wstring& path, int32_t page, PageBoxes& boxes, std::string& why);
bool PageBoxesOf(const unsigned char* data, size_t size, int32_t page, PageBoxes& boxes, std::string& why);

/** What InDesign wrote into a PDF it exported about where one page came from (/PieceInfo /InDesign). */
struct SourcePage
{
	std::vector<uint32_t> pageUIDs;		// PageUIDList: the InDesign pages this PDF page was made from (a UID is 32 bits,
										//  unsigned), in the file's own order - for a spread that is left to right (measured
										//  2026-11-12); empty when it carries none. A value that is no such number is left out.
	std::string documentID;				// DocumentID, as UTF-8; empty when not there
	std::string originalDocumentID;		// OriginalDocumentID, likewise
};

/** One entry for every page of the PDF, in page order (app.kesPDFSourcePages). A page that carries nothing of
	InDesign's gets an empty entry - that is an answer, not a refusal.

	@return false with why for whatever PageCount refuses, and for an encrypted PDF (the IDs are strings, and strings
	        are what encryption covers).
*/
bool SourcePages(const std::wstring& path, std::vector<SourcePage>& pages, std::string& why);
bool SourcePages(const unsigned char* data, size_t size, std::vector<SourcePage>& pages, std::string& why);

/** Inflates a zlib stream (RFC 1950 around RFC 1951) - what a PDF calls FlateDecode. Strict: the header, every block
	and the Adler-32 at the end must be right. Here for the offline test, which holds it against zlib itself.

	@param maxOut IN the most bytes out may grow to; a stream that would pass it is refused, not cut.
	@return false with why for anything but a whole, correct stream.
*/
bool Inflate(const unsigned char* in, size_t inSize, size_t maxOut, std::vector<unsigned char>& out, std::string& why);

/** Inflates the zlib stream that begins at byte offset of the file at path (app.kesInflate).

	@param length IN how many bytes of the file may belong to the stream; 0 - all that follow offset. Bytes after the
	       stream's own end are not read as part of it, so where it begins is enough to know.
	@return false with why for a file that cannot be opened, an offset or length the file does not have, and
	        anything Inflate refuses.
*/
bool InflateFromFile(const std::wstring& path, uint64_t offset, uint64_t length, size_t maxOut, std::vector<unsigned char>& out,
	std::string& why);

/** As InflateFromFile, the inflated bytes written whole to the file to (KIDMCPWriteSafely::WriteWhole) straight from the reader's
	answer - not copied into a vector first (findings F-7: a gigabyte held twice). written: how many. false with why: notInflated
	says whether it was the stream (true) or the writing (false) that failed; to is as it was then. */
bool InflateFileTo(const std::wstring& path, uint64_t offset, uint64_t length, size_t maxOut, const std::wstring& to, size_t& written,
	bool& notInflated, std::string& why);

} // namespace KIDMCPPdfRead

#endif // __KIDMCPPdfRead_h__

// End, KIDMCPPdfRead.h.
