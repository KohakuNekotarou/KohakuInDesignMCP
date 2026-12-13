//========================================================================================
//
//  KIDMCPUIScriptingDefs.h
//
//  The Blue Pencil's identity in the scripting object model (2026-09-06).
//
//  A TOOLBOX TOOL HAS TO REGISTER A ScriptID in kToolBoxEnumScriptElement (ITool.h, "the pumpkin
//  tool"): it is what tells the tool apart from "no tool at all" in app.toolBoxTools.currentTool,
//  and what lets a script select it. That is the tool's identity, not a scripting API - this
//  plug-in's DOM (app.kes*) stays in the model half's KIDMCPScriptingDefs.h.
//
//  HERE AND NOT THERE, for the reason another plug-in split its own: the tool is a UI boss
//  (kGenericToolBoss cannot live in a kModelPlugIn), so its enumerator is published by the UI
//  half's own VersionedScriptElementInfo (KIDMCPUI.fr).
//
//  Ledger. n = enumerator, K = Kohaku, M = KIDMCP,
//  b = blue pencil. Checked against ScriptingDefs.h, GenericID.h and every *ScriptingDefs.h of
//  the four Kohaku plug-ins on 2026-09-06: no other 'nKMb'.
//
//========================================================================================

#ifndef __KIDMCPUIScriptingDefs_h__
#define __KIDMCPUIScriptingDefs_h__

enum KIDMCPUIScriptIDs
{
	en_KIDMCPPencilTool = 'nKMb'	// UITools.KOHAKU_BLUE_PENCIL_TOOL
};

#endif // __KIDMCPUIScriptingDefs_h__
