//========================================================================================
//
//  KIDMCPShortcutText.h - a keyboard shortcut a script writes, read as InDesign holds it (2026-11-04). HEADER ONLY, so that the
//  model half (style.kesShortcut, document.kesStyleForShortcut - KIDMCPDomGaps.cpp) and the UI half (menuAction.kesAddShortcut,
//  kesRemoveShortcut, app.kesActionIDForShortcut - ui/KIDMCPUIShortcuts.cpp) read keys one way.
//
//  WHY NOT IShortcutUtils::ParseShortcutString ALONE (measured 2026-11-04 on a Japanese InDesign 21.0.2 -
//   a probe; found using the shortcuts DOM as a script writer would):
//   it reads only the dialog's own spelling, case included - "ctrl+n", "CTRL+N", "Ctrl + N", "shift+ctrl+alt+f11" and "num 1" were
//   no key (only a letter's case is free: "Ctrl+n" is Ctrl+N) - and the dialog's spelling is the UI language's: this InDesign spells
//   the space bar and the arrows in Japanese, so "Space" and "Up" were no key either. A script should not have to know
//   the UI language. Read here: Ctrl (Control), Alt, Shift and the UI's own words for them, in any case and order, spaces around "+"
//   let be; a NAMED key as the dialog spells it or by its English name (Space, Up Arrow or Up, Page Up or PageUp, Esc or Escape,
//   Enter or Return, Delete or Del, Ins or Insert, F1, Num 1 ...), in any case; a key that types one character as that character.
//   WHAT IS READ IS SPELLED BACK as the dialog spells it and must parse back to the same keys, or it is refused.
//
//  EVERY OUT-PARAMETER OF ParseShortcutString A REAL VARIABLE: nil for modsOut took InDesign down (ACTIONS.RPLN,
//   2026-11-04 - the header says nothing of nil there, unlike IShortcutManager::GetNthShortcutForAction's "pass nil").
//
//========================================================================================

#pragma once
#ifndef __KIDMCPShortcutText_h__
#define __KIDMCPShortcutText_h__

#include "IShortcutUtils.h"
#include "KBSCModifierDefs.h"		// kShift, kControl, kOption
#include "PMString.h"
#include "VirtualKey.h"

#include <cctype>
#include <string>
#include <vector>

namespace KIDMCPShortcutText
{
namespace Detail
{
inline std::string Utf8(PMString s)
{
	s.SetTranslatable(kFalse);
	return s.GetUTF8String();
}

inline PMString Pm(const std::string& utf8)
{
	PMString s;
	s.SetUTF8String(utf8);
	s.SetTranslatable(kFalse);
	return s;
}

inline std::string Trim(const std::string& s)
{
	const size_t from = s.find_first_not_of(" \t\r\n");
	if (from == std::string::npos)
		return std::string();
	const size_t to = s.find_last_not_of(" \t\r\n");
	return s.substr(from, to - from + 1);
}

/* A name folded for comparing: ASCII lower-cased, spaces and underscores out - "Page Up", "PageUp" and "page_up" are one name. */
inline std::string Folded(const std::string& s)
{
	std::string out;
	for (size_t i = 0; i < s.size(); ++i)
	{
		const unsigned char c = static_cast<unsigned char>(s[i]);
		if (c == ' ' || c == '_' || c == '\t')
			continue;
		out += (c < 0x80) ? static_cast<char>(std::tolower(c)) : static_cast<char>(c);
	}
	return out;
}

/* How many characters a UTF-8 string holds (its lead bytes). */
inline size_t CodePoints(const std::string& s)
{
	size_t n = 0;
	for (size_t i = 0; i < s.size(); ++i)
		if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80)
			++n;
	return n;
}

inline bool NoKey(const VirtualKey& key)
{
	return key.GetChar() == 0 && key.GetDVKeyCode() == 0;
}

/* A key InDesign names rather than types: as the dialog spells it, its English name, and the key the parser makes of the dialog's
   spelling. */
struct NamedKey
{
	std::string shown;
	std::string english;
	VirtualKey key;
};

/* The words a modifier is written with, folded: the English ones and the dialog's own (InDesign's spelling of Shift+A, Ctrl+A,
   Alt+A, its key cut off). */
struct Modifier
{
	int16 bit;
	std::vector<std::string> words;
};

/* The table, built once from InDesign itself: every Drover key code in the ranges the parser gives (special 0x1-0x7F, extended
   0x40000000+, numeric keypad 0xC0000000+ - a probe found 150 there) whose untranslated spelling is a named key's
   ("#Keyboard_Space") and whose spelling in the dialog parses back to the same code (0x22-0x2D also spell Ins ... Down Arrow, and
   read back as the extended 0x40000022-0x4000002D: those are the ones kept; F20-F24 read back as other keys and are left out).
   MAIN THREAD ONLY, as every caller is (a script's request): built at the first call, kept for the session - the UI language
   does not change while InDesign runs. */
struct Tables
{
	std::vector<NamedKey> keys;
	std::vector<Modifier> modifiers;
	bool built;
	Tables() : built(false) {}
};

inline Tables& TheTables(IShortcutUtils* utils)
{
	static Tables tables;
	if (tables.built || utils == nil)
		return tables;
	tables.built = true;
	const uint32 ranges[3][2] = { { 0x1, 0x7F }, { 0x40000000, 0x400000FF }, { 0xC0000020, 0xC000007F } };
	const std::string prefix = "#Keyboard_";
	for (int r = 0; r < 3; ++r)
		for (uint32 code = ranges[r][0]; code <= ranges[r][1]; ++code)
		{
			const VirtualKey candidate(code);
			const std::string untranslated = Utf8(utils->GetShortcutString(candidate, 0, false));
			if (untranslated.compare(0, prefix.size(), prefix) != 0)
				continue;		// a key that types a character ("A", ";"), read as itself
			const std::string shown = Utf8(utils->GetShortcutString(candidate, 0, true));
			VirtualKey back;
			int16 backMods = 0;
			utils->ParseShortcutString(Pm(shown), &back, &backMods, kFalse);
			if (back.GetDVKeyCode() != code)
				continue;
			NamedKey named;
			named.shown = shown;
			named.english = untranslated.substr(prefix.size());
			const size_t platform = named.english.rfind('_');
			if (platform != std::string::npos && (named.english.substr(platform) == "_Win" || named.english.substr(platform) == "_Mac"))
				named.english.erase(platform);		// #Keyboard_Delete_Win, #Keyboard_Num Enter_Win
			named.key = back;
			tables.keys.push_back(named);
		}

	VirtualKey a;
	int16 none = 0;
	utils->ParseShortcutString(Pm("A"), &a, &none, kFalse);
	const int16 bits[3] = { kShift, kControl, kOption };
	const char* const english[3][2] = { { "shift", "" }, { "ctrl", "control" }, { "alt", "option" } };
	for (int m = 0; m < 3; ++m)
	{
		Modifier modifier;
		modifier.bit = bits[m];
		modifier.words.push_back(english[m][0]);
		if (*english[m][1] != '\0')
			modifier.words.push_back(english[m][1]);
		const std::string spelled = Utf8(utils->GetShortcutString(a, bits[m], true));		// "Shift+A"
		if (spelled.size() > 2 && spelled.compare(spelled.size() - 2, 2, "+A") == 0)
			modifier.words.push_back(Folded(spelled.substr(0, spelled.size() - 2)));
		tables.modifiers.push_back(modifier);
	}
	return tables;
}

/* The English names a person writes for a named key that are not its own ("Up" for Up Arrow), folded. */
inline std::string Alias(const std::string& folded)
{
	static const char* const pairs[][2] = {
		{ "up", "uparrow" }, { "down", "downarrow" }, { "left", "leftarrow" }, { "right", "rightarrow" },
		{ "del", "delete" }, { "return", "enter" }, { "spacebar", "space" }, { "esc", "escape" }, { "ins", "insert" },
		{ "pgup", "pageup" }, { "pgdn", "pagedown" }, { "pgdown", "pagedown" },
	};
	for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); ++i)
		if (folded == pairs[i][0])
			return pairs[i][1];
	return folded;
}

/* What a refusal lists: the named keys in English, and how this InDesign spells those it spells another way. */
inline std::string NamedKeysListed(const Tables& tables)
{
	std::string own;
	for (size_t i = 0; i < tables.keys.size(); ++i)
		if (Folded(tables.keys[i].shown) != Folded(tables.keys[i].english))
			own += (own.empty() ? "" : ", ") + tables.keys[i].english + " = " + tables.keys[i].shown;
	return "Space, Tab, Enter (Return), Esc, Backspace, Delete (Del), Insert (Ins), Home, End, Page Up, Page Down, Up Arrow (Up), "
		   "Down Arrow, Left Arrow, Right Arrow, F1 to F19, Num 0 to Num 9, Num + - * / ., Num Enter, Num Lock, Scroll Lock, Pause, "
		   "Help, Clear - in any case" + (own.empty() ? std::string() : "; this InDesign's dialog spells " + own);
}
}	// namespace Detail


/** Reads the keys a script typed.
	@param typed IN "Ctrl+N", "shift + ctrl + f11", "Alt+Space", "Ctrl+Up" ... (see the file's head).
	@param outKey, outMods OUT the keys, as IShortcutManager and IStyleInfo take them.
	@param outSpelled OUT the keys as the Keyboard Shortcuts dialog spells them - what the caller answers with.
	@param why OUT when false: why nothing could be read, worded for the script.
	@return false when the string names no keys InDesign has. */
inline bool Read(IShortcutUtils* utils, const std::string& typed, VirtualKey& outKey, int16& outMods, std::string& outSpelled,
				 std::string& why)
{
	using namespace Detail;
	outMods = 0;
	outSpelled.clear();
	const std::string text = Trim(typed);
	if (utils == nil)
	{
		why = "InDesign's shortcut utilities are not there";
		return false;
	}
	if (text.empty())
	{
		why = "give the keys - Ctrl+N, Shift+Ctrl+F11, Alt+Space";
		return false;
	}
	const Tables& tables = TheTables(utils);

	// The modifiers, each one a word before a "+": a "+" first in what is left is the key itself (Ctrl++, Num +).
	int16 mods = 0;
	std::string rest = text;
	for (;;)
	{
		const size_t plus = rest.find('+', 1);
		if (plus == std::string::npos)
			break;
		const std::string word = Folded(rest.substr(0, plus));
		int16 bit = 0;
		for (size_t m = 0; m < tables.modifiers.size() && bit == 0; ++m)
			for (size_t w = 0; w < tables.modifiers[m].words.size(); ++w)
				if (word == tables.modifiers[m].words[w])
				{
					bit = tables.modifiers[m].bit;
					break;
				}
		if (bit == 0)
			break;
		mods |= bit;
		rest = Trim(rest.substr(plus + 1));
	}
	if (rest.empty())
	{
		why = "\"" + text + "\" has no key after its modifiers - Ctrl+N, Shift+Ctrl+F11";
		return false;
	}

	VirtualKey key;
	if (CodePoints(rest) == 1)
	{
		int16 alone = 0;
		utils->ParseShortcutString(Pm(rest), &key, &alone, kFalse);		// a letter in either case: the parser takes both
	}
	else
	{
		const std::string wanted = Alias(Folded(rest));
		for (size_t i = 0; i < tables.keys.size(); ++i)
			if (Folded(tables.keys[i].shown) == wanted || Folded(tables.keys[i].english) == wanted)
			{
				key = tables.keys[i].key;
				break;
			}
	}
	if (NoKey(key))
	{
		why = "\"" + rest + "\" in \"" + text + "\" is no key InDesign has - a key that types a character is that character (N, 1, =, +); "
			  "the named keys are " + NamedKeysListed(tables) + ". Modifiers: Ctrl, Alt, Shift, in any order";
		return false;
	}

	// WHAT InDesign MAKES OF IT, read back: the dialog's spelling of these keys must be these keys.
	const std::string spelled = Utf8(utils->GetShortcutString(key, mods, true));
	VirtualKey back;
	int16 backMods = 0;
	utils->ParseShortcutString(Pm(spelled), &back, &backMods, kFalse);
	if (NoKey(back) || !(back == key) || backMods != mods)
	{
		why = "InDesign spells \"" + text + "\" " + spelled + " and does not read that back as the same keys";
		return false;
	}
	outKey = key;
	outMods = mods;
	outSpelled = spelled;
	return true;
}
}	// namespace KIDMCPShortcutText

#endif // __KIDMCPShortcutText_h__
