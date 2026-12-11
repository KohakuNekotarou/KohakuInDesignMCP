//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (KIDMCP) - app.kesPDFPageCount and app.kesInflate: the script's side.
//  See KIDMCPPdfDom.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IScript.h"
#include "IScriptRequestData.h"
#include "FileUtils.h"
#include "ScriptData.h"

#include "KIDMCPScriptingDefs.h"
#include "KIDMCPPdfDom.h"
#include "KIDMCPPdfRead.h"

#include <windows.h>

#include <string>
#include <vector>

namespace
{

// What one call may inflate to: it is held in memory whole, then written.
const size_t kMostInflated = 1024u * 1024u * 1024u;

std::wstring Wide(const std::string& utf8)
{
	if (utf8.empty())
		return std::wstring();
	const int n = ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), nullptr, 0);
	std::wstring wide((size_t)(n > 0 ? n : 0), L'\0');
	if (n > 0)
		::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), &wide[0], n);
	return wide;
}

/** A file argument: a File, or a full Windows path as a string (KIDMCPImageExport's ReadFile says why a path in
	ExtendScript's own form is refused in words). what names it in the refusal - "the PDF", "the file to write". */
bool GivenFile(IScriptRequestData* data, const ScriptID& key, const std::string& what, IDFile& file, std::string& path, std::string& why)
{
	ScriptData given;
	PMString text;
	const std::string ask = "give " + what + " - a File, or its full path as a string";
	if (data->ExtractRequestData(key, given) != kSuccess || given.IsEmpty())
		why = ask;
	else if (given.GetType() == ScriptData::s_file)
	{
		if (given.GetFile(&file, data->GetRequestContext(), kFalse) != kSuccess)
			why = "the File given could not be read as a path";
	}
	else if (given.GetPMString(text) == kSuccess && !text.IsEmpty())
	{
		const std::string asGiven = text.GetUTF8String();
		if (asGiven[0] == '~' || asGiven[0] == '/')
			why = "a path given as a string is a Windows path - C:\\folder\\name.pdf, as File.fsName gives it - and \"" + asGiven
				  + "\" is in ExtendScript's own form (File.fullName, absoluteURI): give the File itself, or its fsName";
		else
			file = FileUtils::PMStringToSysFile(text);
	}
	else
		why = ask;
	if (!why.empty())
		return false;
	path = FileUtils::SysFileToPMString(file).GetUTF8String();
	return true;
}

/** The file to read must be there, and a file. */
bool ThereAsAFile(const IDFile& file, const std::string& path, std::string& why)
{
	if (!FileUtils::DoesFileExist(file))
		why = "the file is not there: " + path;
	else if (FileUtils::IsDirectory(file))
		why = "that is a folder, not a file: " + path;
	return why.empty();
}

/** An optional whole number; value keeps what it was when the argument was left out. */
void GivenInt32(IScriptRequestData* data, const ScriptID& key, int32& value)
{
	ScriptData given;
	if (data->ExtractRequestData(key, given) == kSuccess && !given.IsEmpty())
		given.GetInt32(&value);
}

/** A number, as a script gets one. */
ScriptData Number(double value)
{
	ScriptData number;
	number.SetPMReal(PMReal(value));
	return number;
}

/** UTF-8 text, as a script gets a string. */
ScriptData Words(const std::string& utf8)
{
	PMString text;
	text.SetUTF8String(utf8);
	text.SetTranslatable(kFalse);
	ScriptData words;
	words.SetPMString(text);
	return words;
}

}	// namespace


/* PageCount
*/
ErrorCode KIDMCPPdfDom::PageCount(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	IDFile file;
	std::string path;
	if (!GivenFile(data, p_KIDMCPPDFFile, "the PDF", file, path, why) || !ThereAsAFile(file, path, why))
		return kInvalidParameterError;

	int32_t count = 0;
	std::string reason;
	if (!KIDMCPPdfRead::PageCount(Wide(path), count, reason))
	{
		why = "the pages of \"" + path + "\" could not be counted: " + reason;
		return kInvalidParameterError;
	}
	ScriptData result;
	result.SetInt32(count);
	data->AppendReturnData(script, methodID, result);
	return kSuccess;
}


/* PageBoxes
*/
ErrorCode KIDMCPPdfDom::PageBoxes(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	IDFile file;
	std::string path;
	if (!GivenFile(data, p_KIDMCPPDFFile, "the PDF", file, path, why) || !ThereAsAFile(file, path, why))
		return kInvalidParameterError;
	int32 page = 0;
	GivenInt32(data, p_KIDMCPPDFPageNumber, page);

	KIDMCPPdfRead::PageBoxes boxes;
	std::string reason;
	if (!KIDMCPPdfRead::PageBoxesOf(Wide(path), page, boxes, reason))
	{
		why = "the boxes of page " + std::to_string(page) + " of \"" + path + "\" could not be read: " + reason;
		return kInvalidParameterError;
	}
	ScriptListData answer;
	for (int i = 0; i < KIDMCPPdfRead::PageBoxes::kBoxCount; ++i)
	{
		ScriptListData box;		// empty for a box the page does not state
		for (int k = 0; boxes.stated[i] && k < 4; ++k)
			box.push_back(Number(boxes.box[i][k]));
		answer.push_back(ScriptData(box));
	}
	answer.push_back(Number((double)boxes.rotate));
	answer.push_back(Number(boxes.userUnit));
	data->AppendReturnData(script, methodID, ScriptData(answer));
	return kSuccess;
}


/* SourcePages
*/
ErrorCode KIDMCPPdfDom::SourcePages(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	IDFile file;
	std::string path;
	if (!GivenFile(data, p_KIDMCPPDFFile, "the PDF", file, path, why) || !ThereAsAFile(file, path, why))
		return kInvalidParameterError;

	std::vector<KIDMCPPdfRead::SourcePage> pages;
	std::string reason;
	if (!KIDMCPPdfRead::SourcePages(Wide(path), pages, reason))
	{
		why = "where the pages of \"" + path + "\" came from could not be read: " + reason;
		return kInvalidParameterError;
	}
	ScriptListData answer;
	for (size_t i = 0; i < pages.size(); ++i)
	{
		ScriptListData ids;
		for (size_t k = 0; k < pages[i].pageUIDs.size(); ++k)
		{
			// An id a script can use is 32 bits signed, as every UID in practice is; one past that goes as it stands.
			const uint32_t uid = pages[i].pageUIDs[k];
			if (uid <= 0x7FFFFFFFu)
			{
				ScriptData one;
				one.SetInt32((int32)uid);
				ids.push_back(one);
			}
			else
				ids.push_back(Number((double)uid));
		}
		ScriptListData one;
		one.push_back(ScriptData(ids));
		one.push_back(Words(pages[i].documentID));
		one.push_back(Words(pages[i].originalDocumentID));
		answer.push_back(ScriptData(one));
	}
	data->AppendReturnData(script, methodID, ScriptData(answer));
	return kSuccess;
}


/* Inflate
*/
ErrorCode KIDMCPPdfDom::Inflate(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	IDFile from, to, folder;
	std::string fromPath, toPath;
	if (!GivenFile(data, p_KIDMCPPDFFile, "the file that holds the zlib stream", from, fromPath, why)
		|| !ThereAsAFile(from, fromPath, why)
		|| !GivenFile(data, p_KIDMCPExportTo, "the file to write", to, toPath, why))
		return kInvalidParameterError;
	if (!FileUtils::GetParentDirectory(to, folder) || !FileUtils::DoesFileExist(folder) || !FileUtils::IsDirectory(folder))
		why = "the folder of the file to write is not there (it is not made for you; a path given as a string is a full Windows path): "
			  + toPath;
	else if (FileUtils::DoesFileExist(to) && FileUtils::IsDirectory(to))
		why = "the file to write is a folder: " + toPath;
	else if (::lstrcmpiW(Wide(fromPath).c_str(), Wide(toPath).c_str()) == 0)
		why = "the file to write is the file read - name another: " + toPath;
	if (!why.empty())
		return kInvalidParameterError;

	int32 at = 0, length = 0;		// length 0: all that follows at
	GivenInt32(data, p_KIDMCPInflateAt, at);
	GivenInt32(data, p_KIDMCPInflateLength, length);
	if (at < 0 || length < 0)
	{
		why = "at and length count bytes of the file: neither can be negative";
		return kInvalidParameterError;
	}

	// Written straight from the reader's answer, beside the file and then put in its place (KIDMCPWriteSafely).
	size_t written = 0;
	bool notInflated = false;
	std::string reason;
	if (!KIDMCPPdfRead::InflateFileTo(Wide(fromPath), (uint64_t)at, (uint64_t)length, kMostInflated, Wide(toPath), written, notInflated, reason))
	{
		if (notInflated)
		{
			why = "what stands at byte " + std::to_string(at) + " of \"" + fromPath + "\" was not inflated: " + reason
				  + " (a zlib stream is expected there - what a PDF's FlateDecode holds; nothing was written)";
			return kInvalidParameterError;
		}
		why = "the file could not be written - " + reason + " " + toPath;
		return kFailure;
	}
	ScriptData result;
	result.SetInt32((int32)written);
	data->AppendReturnData(script, methodID, result);
	return kSuccess;
}

// End, KIDMCPPdfDom.cpp.
