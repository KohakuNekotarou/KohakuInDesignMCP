//========================================================================================
//
//  KIDMCPAppWindowLabel.h - the application label that keeps InDesign's window's place between sessions (2026-12-11,
//  app.kesRememberWindowPlace), read and written here for both halves: the model half's DOM (KIDMCPAppWindow) and the UI
//  half's palette-manager moments (KIDMCPUIMainWindow), so that the two never spell it differently.
//
//  THE LABEL: app.insertLabel / app.extractLabel's, key "kesWindowPlace" - held by the session workspace's IScript (where
//   app.insertLabel writes: neither kAppBoss nor the session has one) and saved with InDesign's defaults - it outlived a
//   restart (measured 2026-12-11).
//    ""                                    not remembered (the default)
//    "on"                                  remembered, no place written yet
//    "left,top,right,bottom,normal"        the place at the last quit: the box the window is restored to, in screen
//    "left,top,right,bottom,maximized"     pixels, and whether it was maximized
//   A script may read and write it like any label; a value that does not read as a place restores nothing.
//  WRITTEN THROUGH IScriptUtils::SetScriptingTag - the official door to a label's write, a command (another plug-in's Script Label
//   search writes labels the same way); an empty value takes the key away. The holder, the read and the write are
//   KIDMCPAppLabel.h's (2026-12-13).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPAppWindowLabel_h__
#define __KIDMCPAppWindowLabel_h__

#include "KIDMCPAppLabel.h"			// the holder, the read and the write (2026-12-13 - the general form)

#include <cerrno>
#include <cstdlib>
#include <string>

namespace KIDMCPAppWindowLabel
{
	/** Windows' reach for a window's edge, and the widest and highest box taken (kesScreenBounds keeps the same). */
	const int32 kReach = 32000;

	/** The label's key: app.extractLabel("kesWindowPlace"). */
	const char* const kKey = "kesWindowPlace";

	/** The label's value, UTF-8; "" when there is none. */
	inline std::string Read()
	{
		return KIDMCPAppLabel::Read(kKey);
	}

	/** Writes the label; "" takes it away. @return false when InDesign did not take the write. */
	inline bool Write(const std::string& utf8)
	{
		return KIDMCPAppLabel::Write(kKey, utf8);
	}

	/** Each edge within Windows' reach, the box no wider or higher than it, bottom below top and right beyond left. */
	inline bool WithinReach(int32 left, int32 top, int32 right, int32 bottom)
	{
		return left >= -kReach && left <= kReach && top >= -kReach && top <= kReach && right >= -kReach && right <= kReach
			   && bottom >= -kReach && bottom <= kReach && right > left && bottom > top && right - left <= kReach && bottom - top <= kReach;
	}

	/** The label's value for a place. */
	inline std::string FormatPlace(int32 left, int32 top, int32 right, int32 bottom, bool maximized)
	{
		return std::to_string(left) + "," + std::to_string(top) + "," + std::to_string(right) + "," + std::to_string(bottom) + ","
			   + (maximized ? "maximized" : "normal");
	}

	/** A place read out of the label's value: four whole numbers and "normal" or "maximized", comma between, nothing else.
		@return false for "", "on" and anything else - nothing to restore. */
	inline bool ParsePlace(const std::string& value, int32& left, int32& top, int32& right, int32& bottom, bool& maximized)
	{
		int32* const edges[4] = { &left, &top, &right, &bottom };
		size_t at = 0;
		for (size_t i = 0; i < 4; ++i)
		{
			const size_t comma = value.find(',', at);
			if (comma == std::string::npos || comma == at)
				return false;
			const std::string part = value.substr(at, comma - at);
			char* end = nil;
			errno = 0;
			const long number = std::strtol(part.c_str(), &end, 10);
			if (errno != 0 || end == nil || *end != '\0' || number < -kReach || number > kReach)
				return false;
			*edges[i] = static_cast<int32>(number);
			at = comma + 1;
		}
		const std::string state = value.substr(at);
		if (state != "normal" && state != "maximized")
			return false;
		maximized = (state == "maximized");
		return true;
	}
}

#endif // __KIDMCPAppWindowLabel_h__

// End, KIDMCPAppWindowLabel.h.
