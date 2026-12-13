//========================================================================================
//
//  KIDMCPAppWindow.h - InDesign's own window, as the DOM (2026-12-11):
//    app.kesWindowBounds          - [top, left, bottom, right] in screen pixels; set it to put the window there, NORMAL
//    app.kesWindowState           - KesWindowStateKind.KES_NORMAL / KES_MAXIMIZED / KES_MINIMIZED; set it as the title
//                                   bar's buttons do
//    app.kesRememberWindowPlace   - true to have the window come back at the next start where it was at the quit
//  The DOM has none of them: layoutWindow.bounds is a document's window, panel.kesScreenBounds a panel's. The window is the
//  UI half's (IKIDMCPUiReader::AppWindow / SetAppWindowBounds / SetAppWindowState, KIDMCPUIMainWindow - which also writes
//  the place at the quit and puts it back at the start); the switch is the application label KIDMCPAppWindowLabel.h keeps.
//  This file reads the request, checks what is given, and writes the answer. Not a change to a document: nothing to undo.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPAppWindow_h__
#define __KIDMCPAppWindow_h__

#include "ScriptData.h"

#include <string>

class IScript;
class IScriptRequestData;

namespace KIDMCPAppWindow
{
	/** app.kesWindowBounds / kesWindowState / kesRememberWindowPlace, read and written. kInvalidParameterError for a value
		refused, kFailure for what could not be done - each with `why`. */
	ErrorCode Access(ScriptID propID, IScriptRequestData* data, IScript* script, std::string& why);
}

#endif // __KIDMCPAppWindow_h__

// End, KIDMCPAppWindow.h.
