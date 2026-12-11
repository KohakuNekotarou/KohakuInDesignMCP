//========================================================================================
//
//  KIDMCPUnicode.cpp - see KIDMCPUnicode.h.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IGlyphUtils.h"				// GetUnicodeName
#include "IScript.h"
#include "IScriptRequestData.h"
#include "ITextModel.h"
#include "ITextScriptUtils.h"			// the range a text object of the DOM stands for
#include "FileUtils.h"
#include "ScriptData.h"
#include "TextChar.h"
#include "TextIterator.h"
#include "Utils.h"
#include "WideString.h"

#include "KIDMCPScriptingDefs.h"
#include "KIDMCPUnicode.h"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{

const size_t kMostBytes = 1024 * 1024;		///< What of a file the detector is given: enough to tell, and read in a moment.

// ICU's charset detector, as unicode/ucsdet.h declares it - spelled here so that nothing of ICU is included or linked.
// UErrorCode is an int: zero and below is not a failure.
typedef void* (*DetectorOpen)(int* status);
typedef void (*DetectorClose)(void* detector);
typedef void (*DetectorSetText)(void* detector, const char* text, int length, int* status);
typedef const void** (*DetectorDetectAll)(void* detector, int* found, int* status);
typedef const char* (*MatchText)(const void* match, int* status);
typedef int (*MatchNumber)(const void* match, int* status);

struct Detector
{
	DetectorOpen fOpen;
	DetectorClose fClose;
	DetectorSetText fSetText;
	DetectorDetectAll fDetectAll;
	MatchText fName;
	MatchText fLanguage;
	MatchNumber fConfidence;
	int fVersion;
};

/** The ICU InDesign has loaded, found among the process's modules by its name - icuin<NN>.dll - and its detector's functions
	by their versioned exports. False when there is none, or one without them. */
bool FindDetector(Detector& d)
{
	HMODULE icu = nullptr;
	d.fVersion = 0;
	for (int v = 40; v < 200 && icu == nullptr; ++v)
	{
		wchar_t name[32];
		::swprintf_s(name, L"icuin%d.dll", v);
		icu = ::GetModuleHandleW(name);
		if (icu != nullptr)
			d.fVersion = v;
	}
	if (icu == nullptr)
		return false;
	const std::string tail = "_" + std::to_string(d.fVersion);
	d.fOpen = reinterpret_cast<DetectorOpen>(::GetProcAddress(icu, ("ucsdet_open" + tail).c_str()));
	d.fClose = reinterpret_cast<DetectorClose>(::GetProcAddress(icu, ("ucsdet_close" + tail).c_str()));
	d.fSetText = reinterpret_cast<DetectorSetText>(::GetProcAddress(icu, ("ucsdet_setText" + tail).c_str()));
	d.fDetectAll = reinterpret_cast<DetectorDetectAll>(::GetProcAddress(icu, ("ucsdet_detectAll" + tail).c_str()));
	d.fName = reinterpret_cast<MatchText>(::GetProcAddress(icu, ("ucsdet_getName" + tail).c_str()));
	d.fLanguage = reinterpret_cast<MatchText>(::GetProcAddress(icu, ("ucsdet_getLanguage" + tail).c_str()));
	d.fConfidence = reinterpret_cast<MatchNumber>(::GetProcAddress(icu, ("ucsdet_getConfidence" + tail).c_str()));
	return d.fOpen != nullptr && d.fClose != nullptr && d.fSetText != nullptr && d.fDetectAll != nullptr && d.fName != nullptr
		   && d.fLanguage != nullptr && d.fConfidence != nullptr;
}

ScriptData Str(const std::string& utf8)
{
	PMString text;
	text.SetUTF8String(utf8);
	text.SetTranslatable(kFalse);
	ScriptData value;
	value.SetPMString(text);
	return value;
}

/** The name ExtendScript's File.encoding takes for one of ICU's. Most it takes as they are; A NAME IT DOES NOT KNOW IT REPLACES
	WITH THE SYSTEM'S, SAYING NOTHING (measured 2026-11-10 on a Japanese Windows: EUC-JP, GB18030, KOI8-R and ISO-8859-8-I each
	became SJIS) - for those, the Windows code page's name, which it does take (CP20932, CP54936, CP20866; ISO-8859-8). */
std::string ForFileEncoding(const std::string& icu)
{
	if (icu == "EUC-JP")
		return "CP20932";
	if (icu == "GB18030")
		return "CP54936";
	if (icu == "KOI8-R")
		return "CP20866";
	if (icu == "ISO-8859-8-I")
		return "ISO-8859-8";
	return icu;
}

ScriptData Number(int32 n)
{
	ScriptData value;
	value.SetInt32(n);
	return value;
}

/** The file to read: a File, or a full Windows path as a string (KIDMCPImageExport's ReadFile says why a path in
	ExtendScript's own form is refused in words). It must be there, and a file. */
bool ReadGivenFile(IScriptRequestData* data, IDFile& file, std::string& path, std::string& why)
{
	ScriptData given;
	PMString text;
	if (data->ExtractRequestData(p_KIDMCPPDFFile, given) != kSuccess || given.IsEmpty())
		why = "give the text file - a File, or its full path as a string";
	else if (given.GetType() == ScriptData::s_file)
	{
		if (given.GetFile(&file, data->GetRequestContext(), kFalse) != kSuccess)
			why = "the File given could not be read as a path";
	}
	else if (given.GetPMString(text) == kSuccess && !text.IsEmpty())
	{
		const std::string asGiven = text.GetUTF8String();
		if (asGiven[0] == '~' || asGiven[0] == '/')
			why = "a path given as a string is a Windows path - C:\\folder\\name.txt, as File.fsName gives it - and \"" + asGiven
				  + "\" is in ExtendScript's own form (File.fullName, absoluteURI): give the File itself, or its fsName";
		else
			file = FileUtils::PMStringToSysFile(text);
	}
	else
		why = "give the text file - a File, or its full path as a string";
	if (!why.empty())
		return false;
	path = FileUtils::SysFileToPMString(file).GetUTF8String();
	if (!FileUtils::DoesFileExist(file))
		why = "the file is not there: " + path;
	else if (FileUtils::IsDirectory(file))
		why = "that is a folder, not a file: " + path;
	return why.empty();
}

}	// namespace


/* Name
*/
ErrorCode KIDMCPUnicode::Name(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	ScriptData given;
	if (data->ExtractRequestData(p_KIDMCPCharacter, given) != kSuccess || given.IsEmpty())
	{
		why = "give a character - a string (its first character is named), or a code point as a number";
		return kInvalidParameterError;
	}

	UTF32TextChar character = 0;
	PMString text;
	int32 number = 0;
	if (given.GetType() == ScriptData::s_object)
	{
		// A TEXT OBJECT - a Character, a Word, any text: its own first character, read from the story (2026-11-10, the first use
		//  of this: a loop over story.characters[i].contents threw at every character worth asking about - contents gives a
		//  SpecialCharacters enumerator, not a string, for a no-break space, an em space, a discretionary hyphen).
		InterfacePtr<IScript> object(given.QueryObject());
		Utils<ITextScriptUtils> textScripts;
		InterfacePtr<ITextModel> model(object != nil && textScripts.Exists() ? textScripts->QueryTextModel(object) : nil);
		if (model == nil)
		{
			why = "give a character - a string, a code point as a number, or a text object (a Character, a Word, any text): this object is no text";
			return kInvalidParameterError;
		}
		const RangeData range = textScripts->GetScriptTextRange(object);
		const TextIndex at = range.Start(nil);
		if (range.Length() < 1 || at < 0 || at >= model->TotalLength())
		{
			why = "the text given holds no character (an insertion point stands between two)";
			return kInvalidParameterError;
		}
		TextIterator one(model, at);
		character = *one;
	}
	else if (given.GetType() == ScriptData::s_string && given.GetPMString(text) == kSuccess)
	{
		const WideString wide(text);
		if (wide.CharCount() < 1)
		{
			why = "the string is empty: give a character, or a code point as a number";
			return kInvalidParameterError;
		}
		character = wide.GetChar(0);		// a surrogate pair is one character here
		// "U+3042", as a code point is written: that code point, not the letter U.
		const std::string spelled = text.GetUTF8String();
		if (spelled.size() >= 3 && spelled.size() <= 8 && (spelled[0] == 'U' || spelled[0] == 'u') && spelled[1] == '+'
			&& spelled.find_first_not_of("0123456789abcdefABCDEF", 2) == std::string::npos)
		{
			const unsigned long code = std::strtoul(spelled.c_str() + 2, nullptr, 16);
			if (code > 0x10FFFF)
			{
				why = "a code point is 0 to 0x10FFFF, and " + spelled + " was given";
				return kInvalidParameterError;
			}
			character = static_cast<UTF32TextChar>(code);
		}
	}
	else if (given.GetInt32(&number) == kSuccess)
	{
		if (number < 0 || number > 0x10FFFF)
		{
			why = "a code point is 0 to 0x10FFFF (1114111), and " + std::to_string(number) + " was given";
			return kInvalidParameterError;
		}
		character = static_cast<UTF32TextChar>(number);
	}
	else
	{
		why = "give a character - a string (its first character is named), a code point as a number, or a text object";
		return kInvalidParameterError;
	}

	Utils<IGlyphUtils> glyphs;		// checked before use: QueryUtilInterface has no nil guard
	if (!glyphs)
	{
		why = "InDesign's glyph utilities could not be reached";
		return kFailure;
	}
	PMString name = glyphs->GetUnicodeName(character);
	name.SetTranslatable(kFalse);
	ScriptData value;
	value.SetPMString(name);
	data->AppendReturnData(script, methodID, value);
	return kSuccess;
}


/* GuessEncoding
*/
ErrorCode KIDMCPUnicode::GuessEncoding(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why)
{
	IDFile file;
	std::string path;
	if (!ReadGivenFile(data, file, path, why))
		return kInvalidParameterError;

	std::vector<char> bytes;
	FILE* const fp = FileUtils::OpenFile(file, "rb");
	if (fp == nil)
	{
		why = "the file could not be opened to read: " + path;
		return kFailure;
	}
	bytes.resize(kMostBytes);
	const size_t got = ::fread(bytes.data(), 1, bytes.size(), fp);
	::fclose(fp);
	bytes.resize(got);

	ScriptListData guesses;
	if (!bytes.empty())		// (an empty file: no guess - ICU answers one of nothing as UTF-8 at 15)
	{
		Detector icu;
		if (!FindDetector(icu))
		{
			why = "the ICU library InDesign carries (icuin<NN>.dll) was not found among its loaded modules, or it has no charset detector - "
				  "the encoding cannot be guessed here";
			return kFailure;
		}
		int status = 0;
		void* const detector = icu.fOpen(&status);
		if (detector == nullptr || status > 0)
		{
			why = "ICU's charset detector could not be made (its error " + std::to_string(status) + ")";
			return kFailure;
		}
		icu.fSetText(detector, bytes.data(), static_cast<int>(bytes.size()), &status);
		int found = 0;
		const void** const matches = (status > 0) ? nullptr : icu.fDetectAll(detector, &found, &status);
		if (status > 0)
		{
			icu.fClose(detector);
			why = "ICU's charset detector refused the file (its error " + std::to_string(status) + "): " + path;
			return kFailure;
		}
		for (int m = 0; matches != nullptr && m < found; ++m)
		{
			int s = 0;
			const char* const name = icu.fName(matches[m], &s);
			const int confidence = icu.fConfidence(matches[m], &s);
			const char* const language = icu.fLanguage(matches[m], &s);
			if (s > 0 || name == nullptr)
				continue;
			ScriptListData one;
			one.push_back(Str(ForFileEncoding(name)));		// what File.encoding takes
			one.push_back(Number(static_cast<int32>(confidence)));
			one.push_back(Str(language != nullptr ? language : ""));
			one.push_back(Str(name));						// ICU's own name for it
			guesses.push_back(ScriptData(one));
		}
		icu.fClose(detector);		// (the matches are the detector's: read before it goes)
	}

	data->AppendReturnData(script, methodID, ScriptData(guesses));
	return kSuccess;
}

// End, KIDMCPUnicode.cpp.
