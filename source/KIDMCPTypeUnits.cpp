//========================================================================================
//
//  KIDMCPTypeUnits.cpp - the unit type sizes cross a Python script's DOM in (2026-12-18). See the header.
//
//========================================================================================

#include "VCPlugInHeaders.h"

#include "IScript.h"
#include "IScriptRequestData.h"
#include "PMString.h"
#include "ScriptData.h"
#include "ScriptReturnData.h"

#include <algorithm>
#include <cctype>
#include <charconv>

#include "KIDMCPScriptingDefs.h"
#include "KIDMCPTypeUnits.h"
#include "KIDMCPAppLabel.h"

namespace
{
	// Where app.kesTypeUnits keeps its choice: an application label, so the next start finds it (none: "pt").
	const char* const kTypeUnitsLabel = "kesTypeUnits";

	// Points in one of each unit, as InDesign converts them - the numbers of the module indesign's _POINTS_IN (measured on
	// InDesign 21.0.2, 2026-11-17): Q and H are a quarter of a millimetre each, a cicero twelve Didot points.
	struct Unit
	{
		const char* fName;
		double fPoints;
	};
	const Unit kUnits[] = {
		{ "pt", 1.0 },
		{ "q", 18.0 / 25.4 },
		{ "h", 18.0 / 25.4 },
		{ "mm", 72.0 / 25.4 },
		{ "pica", 12.0 },
		{ "cicero", 12.7878751998 },
		{ "didot", 12.7878751998 / 12.0 },
		{ "agate", 72.0 / 14.0 },
	};
	const char* const kNames = "pt, q, h, mm, pica, cicero, didot, agate or as_is";

	std::string Lower(std::string text)
	{
		std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return text;
	}

	// Five significant digits, with a point whatever the C locale says (a script may set the locale: KIDMCPPythonLang).
	std::string Short(double value)
	{
		char buffer[64];
		const std::to_chars_result made = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::general, 5);
		return std::string(buffer, made.ptr);
	}
}

bool KIDMCPTypeUnits::Named(const std::string& name, double& pointsPerUnit, std::string& why)
{
	const std::string asked = Lower(name);
	if (asked == "as_is")
	{
		pointsPerUnit = 0.0;
		return true;
	}
	for (const Unit& unit : kUnits)
		if (asked == unit.fName)
		{
			pointsPerUnit = unit.fPoints;
			return true;
		}
	why = std::string("type_units is ") + kNames + " (as_is: as InDesign reads them - in units=, or the text size and typographic units)";
	return false;
}

std::string KIDMCPTypeUnits::Default()
{
	std::string kept;
	double points = 0.0;
	std::string why;
	if (KIDMCPAppLabel::Read(kTypeUnitsLabel, kept) && !kept.empty() && Named(kept, points, why))
		return Lower(kept);
	return "pt";
}

ErrorCode KIDMCPTypeUnits::Access(ScriptID propID, IScriptRequestData* data, IScript* script, std::string& why)
{
	if (data->IsPropertyGet())
	{
		PMString text;
		text.SetUTF8String(Default());
		text.SetTranslatable(kFalse);
		ScriptData out;
		out.SetPMString(text);
		data->AppendReturnData(script, propID, out);
		return kSuccess;
	}
	ScriptData value;
	PMString given;
	if (data->ExtractRequestData(propID, value) != kSuccess || value.GetPMString(given) != kSuccess)
	{
		why = std::string("give the unit's name: ") + kNames;
		return kInvalidParameterError;
	}
	const std::string name = Lower(given.GetUTF8String());
	double points = 0.0;
	if (!Named(name, points, why))
		return kInvalidParameterError;
	// "pt", the default, is kept as no label: InDesign Defaults carries nothing for it.
	if (!KIDMCPAppLabel::Write(kTypeUnitsLabel, (name == "pt") ? std::string() : name))
	{
		why = "the choice could not be kept in the application label kesTypeUnits: InDesign did not take the write";
		return kFailure;
	}
	return kSuccess;
}

std::string KIDMCPTypeUnits::Note(const std::string& name, bool fromDefault, size_t converted, bool lengthUnitsGiven)
{
	if (converted == 0 || (name == "pt" && !lengthUnitsGiven))
		return std::string();
	double points = 0.0;
	std::string why;
	Named(name, points, why);
	std::string head = name;
	std::transform(head.begin(), head.end(), head.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
	std::string said = "\n\n[i] TYPE SIZES IN " + head + ": " + std::to_string(converted)
		+ " value(s) of pointSize, leading, baselineShift, rubyFontSize, kentenFontSize and the like crossed in " + name;
	if (name != "pt")
		said += " (1 " + name + " = " + Short(points) + " pt)";
	said += lengthUnitsGiven ? ", not in units=" : "";
	said += fromDefault ? " - the default, app.kesTypeUnits; type_units= names another for one call." : " - type_units.";
	return said;
}

// End, KIDMCPTypeUnits.cpp.
