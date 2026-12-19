//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - app.kesIdmlValue(object, name) and app.kesSetIdmlValue(object, name, value) (2026-11-09,
//  the second net of IDML against the scripting DOM).
//
//  WHAT A SCRIPT GETS: a value InDesign keeps and an IDML carries, by the name the IDML writes it under - read through InDesign's
//   own IDML EXPORT DOM (kINXExpandedExportScriptManagerBoss, what an IDML file is written from), written through its own IDML
//   IMPORT DOM (kINXExpandedImportScriptManagerBoss, what one is read into). The second net found seven groups the ExtendScript
//   DOM has no name for - a page's UseMasterGrid, the data merge's DataSourceFile, a character style's KerningValue, an object
//   style's StrokeDashAndGap...; these two reach every one of them, and whatever is found later, with no property of ours each.
//  WHY WRITING THIS WAY IS SAFE (measured 2026-11-09, a probe, on an open document): the
//   import DOM's setters run InDesign's own commands - UseMasterGrid and GridStartingPoint made one step "Apply Layout Grid
//   Settings", KerningValue one "Edit Text Style" - and an undo put each back. ONLY WHAT A SCRIPT'S DOM HAS NO NAME FOR is
//   written (a name it has is the script's own way, meant for it), and never Self.
//  READ AS A SCRIPT'S DOM HAS IT: a length in the units it uses (app.scriptPreferences.measurementUnit, else the rulers - the
//   calling engine is in the IDML DOM's context; without it a length came in the rulers whatever the script said, 2026-11-09),
//   an enumeration as IDML spells it (the export DOM's IScriptInfoManager::FindEnumValueName), an object a script's DOM knows
//   as itself. An object it has no form for - a proxy of the IDML DOM's own,
//   a story's TextImportPreferences - is refused with its names; a path ("TextImportPreferences/CharacterSet") reads through it.
//  THE REQUEST DATA DOES NOT OUTLIVE ONE READ OR ONE WRITE (one kept took InDesign down when
//   the document closed). The pattern is KIDMCPDomGaps' ReadInINX (a PDF comment's destination, 2026-11-03), which reads the
//   traditional INX client; these read and write the IDML one, whose names are an IDML file's.
//
//========================================================================================

#ifndef __KIDMCPIdmlValue_h__
#define __KIDMCPIdmlValue_h__

#include <string>

class IScript;
class IScriptRequestData;
class ScriptData;

namespace KIDMCPIdmlValue
{
	/** app.kesIdmlValue(object, name): the value appended as the method's return data; what cannot be read is said in `why`. */
	ErrorCode Get(IScriptRequestData* data, IScript* app, std::string& why);

	/** app.kesSetIdmlValue(object, name, value): written through the IDML import DOM; what is refused is said in `why`. */
	ErrorCode Set(IScriptRequestData* data, IScript* app, std::string& why);

	/** One value written through the IDML import DOM by the IDML's own name or path, WHATEVER A SCRIPT'S DOM HAS A NAME
		FOR - for this plug-in's own properties that stand for a value scripting names only in some language versions
		(story.kesVertical: storyOrientation is a Japanese InDesign's). `data` gives the calling script's engine and
		context. What is refused is said in `why`. */
	ErrorCode Write(IScriptRequestData* data, IScript* object, const std::string& path, const ScriptData& value, std::string& why);
}

#endif // __KIDMCPIdmlValue_h__

// End, KIDMCPIdmlValue.h.
