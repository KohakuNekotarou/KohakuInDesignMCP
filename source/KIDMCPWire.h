//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - one value on its way between a script's language and the host (2026-11-13).
//
//  The languages this plug-in adds to InDesign (Python first) reach the scripting DOM through one request function, and
//  what they hand it and get back is made of these. It is the one type both sides know: the language's side
//  (KIDMCPPython) knows nothing of InDesign, the DOM's side (KIDMCPDomRequest) nothing of the language.
//
//  No InDesign header and no header of a language's: the standard library only, so it is built outside InDesign as well.
//
//========================================================================================
#ifndef __KIDMCPWire_h__
#define __KIDMCPWire_h__

#include <string>
#include <vector>

struct KIDMCPWire
{
	enum Kind
	{
		kNone,		// nothing
		kBool,		// b
		kInt,		// i
		kFloat,		// f
		kText,		// text (UTF-8 - but a lone surrogate, which UTF-8 has no form for, as its own three bytes ED A0..BF xx:
					//  Python's "surrogatepass"; InDesign's text holds one as ExtendScript's strings do - 2026-11-16)
		kList,		// items
		kRecord,	// items, names[n] naming items[n]
		kObject,	// an object of the DOM: text its specifier, more its class ("TextFrame")
		kEnum,		// an enumerator: i its code, text its name ("SaveOptions.NO"; empty when the host knows none)
		kUnit,		// a measurement: f, in points
		kDate,		// a time: i, MICROSECONDS since 1970-01-01 00:00 UTC (2026-11-16: whole seconds lost what InDesign's
					//  file time holds below one - a change's date read .000 where ExtendScript's held .833)
		kFile,		// a file or a folder: text its full path
		kFunction,	// a function of the script's, for InDesign to call later (an event's listener): i its number in the language's own table
		kError		// a refusal: i its code (0 without one), text its words
	};

	Kind kind = kNone;
	bool b = false;
	long long i = 0;
	double f = 0;
	std::string text;
	std::string more;
	std::vector<KIDMCPWire> items;
	std::vector<std::string> names;

	static KIDMCPWire Error(long long code, const std::string& words)
	{
		KIDMCPWire wire;
		wire.kind = kError;
		wire.i = code;
		wire.text = words;
		return wire;
	}
};

#endif // __KIDMCPWire_h__
