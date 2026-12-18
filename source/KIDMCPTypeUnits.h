//========================================================================================
//
//  KIDMCPTypeUnits.h - the unit type sizes cross a Python script's DOM in (2026-12-18)
//
//  units= of run_python and read_python (KIDMCPPythonLang::ScriptUnits) sets the script's measurementUnit, and InDesign reads
//  and writes every length in it - type sizes too: under mm, pointSize = 12 was 12 mm (34 pt). Type has units of its own in
//  every language's typesetting - points and picas, Q and H in Japanese, Didot points and ciceros in continental Europe - so
//  a call's type sizes take a unit of their own: type_units=, or, when the call names none, the default app.kesTypeUnits
//  (the application label kesTypeUnits; "pt" until a script sets another). The conversion is KIDMCP's
//  (KIDMCPDomRequest::TypeUnits), not InDesign's: Q and H work on an InDesign without Japanese features, which refuses them.
//
//  Which properties are type sizes was measured, not assumed.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPTypeUnits_h__
#define __KIDMCPTypeUnits_h__

#include <string>
#include "ScriptingDefs.h"

class IScript;
class IScriptRequestData;

namespace KIDMCPTypeUnits
{
	/** Points in one of the unit named - pt, q, h, mm, pica, cicero, didot, agate (as InDesign converts them: the same numbers
		as the module indesign's _POINTS_IN) - or 0 for as_is: the numbers as InDesign gives them (in units=, or the text size
		and typographic units). False, and why, for another name. Upper case is taken as lower. */
	bool Named(const std::string& name, double& pointsPerUnit, std::string& why);

	/** The unit a call that names none takes: app.kesTypeUnits - "pt" until a script sets another, and for a label that names
		no unit. The main thread only. */
	std::string Default();

	/** app.kesTypeUnits, read and set (KIDMCPScriptProvider). */
	ErrorCode Access(ScriptID propID, IScriptRequestData* data, IScript* script, std::string& why);

	/** The answer's line for one call, or "": said only when type sizes crossed converted and could be taken for lengths -
		in a unit other than points, or in points while units= put lengths in another. */
	std::string Note(const std::string& name, bool fromDefault, size_t converted, bool lengthUnitsGiven);
}

#endif // __KIDMCPTypeUnits_h__

// End, KIDMCPTypeUnits.h.
