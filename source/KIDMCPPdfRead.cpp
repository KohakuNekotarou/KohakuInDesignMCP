//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - a PDF's page count, read from the file's own structure.
//  See KIDMCPPdfRead.h.
//
//  THE READING IS IN RUST (2026-11-23): rust/kid-pdf, reached through the C entry points of rust/kid-capi
//   (rust/include/kid/kid_pdf.h, linked as kohaku_idmcp.lib). The file is somebody else's bytes, read inside InDesign,
//   and a reader of such bytes is where memory safety is worth most - so the reader this file held (the cross-reference,
//   object streams, inflate, the page tree: 1,700 lines of C++) went there, line for line, and was held against the C++
//   over the fixtures, the corpus and damaged files before it went (a test program).
//   What stays here is the C++ interface the rest of the plug-in uses, handing each question on and copying the answer
//   out. A file on disk is read by the Rust side in blocks as they are asked for; it is no longer mapped here.
//
//========================================================================================

#include "VCPlugInHeaders.h"		// the precompiled header; the offline test supplies a stub of the same name

#include "KIDMCPPdfRead.h"
#include "KIDMCPWriteSafely.h"		// WriteWhole - InflateFileTo writes beside, then puts in place

#include "kid/kid_pdf.h"

namespace
{

/** An answer of the Rust side's, given back when this goes. */
class Answer
{
public:
	explicit Answer(KidPdfAnswer* answer) : fAnswer(answer) {}
	~Answer() { ::kid_pdf_free(fAnswer); }

	/** Whether it is a "yes"; why is the reason of a "no", and empty for a "yes". */
	bool Ok(std::string& why) const
	{
		why.clear();
		if (::kid_pdf_ok(fAnswer))
			return true;
		const char* text = nullptr;
		size_t length = 0;
		::kid_pdf_why(fAnswer, &text, &length);
		if (text != nullptr && length > 0)
			why.assign(text, length);
		else
			why = "the PDF reader gave no answer";		// no memory for the answer itself
		return false;
	}

	const KidPdfAnswer* Get() const { return fAnswer; }

private:
	Answer(const Answer&);
	Answer& operator=(const Answer&);

	KidPdfAnswer* fAnswer;
};

const uint16_t* Units(const std::wstring& path)
{
	return reinterpret_cast<const uint16_t*>(path.c_str());		// wchar_t is a UTF-16 code unit on Windows
}

bool CountOf(const Answer& answer, int32_t& count, std::string& why)
{
	count = 0;
	if (!answer.Ok(why))
		return false;
	count = ::kid_pdf_count(answer.Get());
	return true;
}

bool BoxesOf(const Answer& answer, KIDMCPPdfRead::PageBoxes& boxes, std::string& why)
{
	typedef KIDMCPPdfRead::PageBoxes Boxes;
	// (As the reader left them when it refused: nothing stated, /UserUnit 1.)
	for (int i = 0; i < Boxes::kBoxCount; ++i)
	{
		boxes.stated[i] = false;
		for (int k = 0; k < 4; ++k)
			boxes.box[i][k] = 0;
	}
	boxes.rotate = 0;
	boxes.userUnit = 1;
	if (!answer.Ok(why))
		return false;
	KidPdfBoxes read;
	::kid_pdf_boxes(answer.Get(), &read);
	for (int i = 0; i < Boxes::kBoxCount; ++i)
	{
		boxes.stated[i] = read.stated[i] != 0;
		for (int k = 0; k < 4; ++k)
			boxes.box[i][k] = read.box[i][k];
	}
	boxes.rotate = read.rotate;
	boxes.userUnit = read.user_unit;
	return true;
}

bool SourcesOf(const Answer& answer, std::vector<KIDMCPPdfRead::SourcePage>& pages, std::string& why)
{
	pages.clear();
	if (!answer.Ok(why))
		return false;
	const size_t count = ::kid_pdf_sources(answer.Get());
	pages.resize(count);
	for (size_t i = 0; i < count; ++i)
	{
		const uint32_t* uids = nullptr;
		const char* document = nullptr;
		const char* original = nullptr;
		size_t uidCount = 0, documentLength = 0, originalLength = 0;
		::kid_pdf_source(answer.Get(), i, &uids, &uidCount, &document, &documentLength, &original, &originalLength);
		if (uids != nullptr && uidCount > 0)
			pages[i].pageUIDs.assign(uids, uids + uidCount);
		if (document != nullptr && documentLength > 0)
			pages[i].documentID.assign(document, documentLength);
		if (original != nullptr && originalLength > 0)
			pages[i].originalDocumentID.assign(original, originalLength);
	}
	return true;
}

bool BytesOf(const Answer& answer, std::vector<unsigned char>& out, std::string& why)
{
	out.clear();
	if (!answer.Ok(why))
		return false;
	const uint8_t* data = nullptr;
	size_t length = 0;
	::kid_pdf_bytes(answer.Get(), &data, &length);
	if (data != nullptr && length > 0)
		out.assign(data, data + length);
	return true;
}

} // namespace

namespace KIDMCPPdfRead
{

bool PageCount(const std::wstring& path, int32_t& count, std::string& why)
{
	return CountOf(Answer(::kid_pdf_page_count_file(Units(path), path.size())), count, why);
}

bool PageCount(const unsigned char* data, size_t size, int32_t& count, std::string& why)
{
	return CountOf(Answer(::kid_pdf_page_count(data, size)), count, why);
}

bool PageBoxesOf(const std::wstring& path, int32_t page, PageBoxes& boxes, std::string& why)
{
	return BoxesOf(Answer(::kid_pdf_page_boxes_file(Units(path), path.size(), page)), boxes, why);
}

bool PageBoxesOf(const unsigned char* data, size_t size, int32_t page, PageBoxes& boxes, std::string& why)
{
	return BoxesOf(Answer(::kid_pdf_page_boxes(data, size, page)), boxes, why);
}

bool SourcePages(const std::wstring& path, std::vector<SourcePage>& pages, std::string& why)
{
	return SourcesOf(Answer(::kid_pdf_source_pages_file(Units(path), path.size())), pages, why);
}

bool SourcePages(const unsigned char* data, size_t size, std::vector<SourcePage>& pages, std::string& why)
{
	return SourcesOf(Answer(::kid_pdf_source_pages(data, size)), pages, why);
}

bool Inflate(const unsigned char* in, size_t inSize, size_t maxOut, std::vector<unsigned char>& out, std::string& why)
{
	return BytesOf(Answer(::kid_pdf_inflate(in, inSize, maxOut)), out, why);
}

bool InflateFromFile(const std::wstring& path, uint64_t offset, uint64_t length, size_t maxOut, std::vector<unsigned char>& out,
	std::string& why)
{
	return BytesOf(Answer(::kid_pdf_inflate_file(Units(path), path.size(), offset, length, maxOut)), out, why);
}

bool InflateFileTo(const std::wstring& path, uint64_t offset, uint64_t length, size_t maxOut, const std::wstring& to, size_t& written,
	bool& notInflated, std::string& why)
{
	written = 0;
	notInflated = false;
	const Answer answer(::kid_pdf_inflate_file(Units(path), path.size(), offset, length, maxOut));
	if (!answer.Ok(why))
	{
		notInflated = true;
		return false;
	}
	const uint8_t* data = nullptr;
	size_t size = 0;
	::kid_pdf_bytes(answer.Get(), &data, &size);
	static const unsigned char kNone = 0;
	if (!KIDMCPWriteSafely::WriteWhole(to, (data != nullptr) ? data : &kNone, (data != nullptr) ? size : 0, why))
		return false;
	written = size;
	return true;
}

} // namespace KIDMCPPdfRead

// End, KIDMCPPdfRead.cpp.
