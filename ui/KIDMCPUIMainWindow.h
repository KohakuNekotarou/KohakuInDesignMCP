//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCPUI) - KIDMCPUIMainWindow.h: InDesign's own window (2026-12-11), for IKIDMCPUiReader's
//  AppWindow / SetAppWindowBounds / SetAppWindowState - see KIDMCPUIMainWindow.cpp.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPUIMainWindow_h__
#define __KIDMCPUIMainWindow_h__

#include <string>

namespace KIDMCPUIMainWindow
{
	/** The window's box in screen pixels and its state (kKIDMCPWindowNormal / Maximized / Minimized); minimized, the box it
		comes back to. @return false with `why` when InDesign's main window is not found. */
	bool Read(int32& left, int32& top, int32& right, int32& bottom, int32& state, std::string& why);

	/** The window put at a box in screen pixels, NORMAL - restored first from maximized or minimized. A box smaller or larger
		than the window may be is refused with nothing moved; a placing that does not take puts the window back as it was, and
		the answer is false with `why`. */
	bool SetBounds(int32 left, int32 top, int32 right, int32 bottom, std::string& why);

	/** The window maximized, minimized or restored (state as Read gives it). */
	bool SetState(int32 state, std::string& why);
}

#endif // __KIDMCPUIMainWindow_h__

// End, KIDMCPUIMainWindow.h.
