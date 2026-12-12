//========================================================================================
//
//  KIDMCPUnicode.h - app.kesUnicodeName(character) and app.kesGuessEncoding(file) (2026-11-10, from the capability
//  catalogue: B-105 and B-84) - two small things a person writing a script has no way to ask.
//
//  kesUnicodeName: the character's name as InDesign has it (IGlyphUtils::GetUnicodeName - what the Glyphs panel shows).
//    A character with no name of its own is answered in angle brackets: <control-000A>, <private use area-E000>,
//    <unassigned-0378>, <noncharacter-FFFF>, <lead surrogate-D800> (measured, InDesign 21.0.2: thirty code points, an emoji
//    of Unicode 15 and an ideograph of extension H among them).
//
//  kesGuessEncoding: ExtendScript reads a text file in the encoding File.encoding names, and has nothing that says which
//    one a file is in. InDesign carries ICU, whose charset detector guesses it: [[name as File.encoding takes it, confidence
//    0-100, language, ICU's own name], ...], the likeliest first.
//    THE ICU InDesign HAS LOADED IS ASKED BY NAME, NOT LINKED (icuin<NN>.dll among the process's modules, its functions by
//     their versioned exports - ucsdet_open_<NN>): linking icuin.lib would bind this plug-in to icuin77.dll, and an update
//     of InDesign that carried another ICU would then not load the plug-in at all. SDK sample pdfvt (PDFVTUtils.cpp) is the
//     linked form of the same calls.
//    MEASURED (a probe, InDesign 21.0.2, ICU 77):
//     Japanese in UTF-8 (with a BOM or without) UTF-8 100; in Shift_JIS, Shift_JIS 100 [ja]; in ISO-2022-JP, ISO-2022-JP 100;
//     French in windows-1252, windows-1252 75 [fr]; UTF-16 with a BOM 100, WITHOUT A BOM IT IS NOT FOUND (windows-1252 38);
//     plain ASCII ISO-8859-1 46 [en].
//    File.encoding takes most of ICU's names as they are (UTF-8, Shift_JIS, ISO-2022-JP, windows-1252, UTF-16LE, UTF-16BE,
//     Big5, EUC-KR...), and A NAME IT DOES NOT KNOW IT REPLACES WITH THE SYSTEM'S, SAYING NOTHING (EUC-JP, GB18030 and KOI8-R
//     became SJIS on a Japanese Windows - measured the same day): the description tells the scripter to read it back.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPUnicode_h__
#define __KIDMCPUnicode_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPUnicode
{
	/** app.kesUnicodeName(character): a string's first character (a surrogate pair is one), or a code point as a number. */
	ErrorCode Name(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** app.kesGuessEncoding(file): the first megabyte of the file, asked of ICU's charset detector. An empty file is []. */
	ErrorCode GuessEncoding(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPUnicode_h__

// End, KIDMCPUnicode.h.
