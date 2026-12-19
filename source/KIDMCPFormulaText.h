//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - text.kesStyleEach(formula) (2026-11-12): every character of a text given its size, width,
//  height, rotation, baseline shift, tracking, skew, tint, stroke weight and colour by a formula of its number in the text.
//
//      story.texts[0].kesStyleEach("size = 10 + 6*sin(i/3); rotate = 15*sin(i/2); hue = 360*u; sat = 80; bri = 90")
//
//  THE FORMULA is KIDMCPFormula's, with nothing running along a curve: its lines are worked out once for each character,
//   from names that have a value beforehand -
//      i      the character's number in the text, from 0          n     how many characters the text has
//      u      i / (n - 1): 0 at the first, 1 at the last           code  the character itself, as its Unicode number
//      word   the number of the word it is in, from 0             para  the number of its paragraph, from 0
//   - and what it GIVES, by these names, is what is set (a name not among them is the formula's own):
//      size (points)   width, height (percent)   rotate, skew (degrees)   shift (points)   track (thousandths of an em)
//      tint (0 to 100) stroke (points)           red, green, blue (0 to 255)   or   cyan, magenta, yellow, black (0 to 100)
//      or   hue (degrees), sat, bri (0 to 100)
//  A NUMBER IN THE FORMULA THAT CHANGES FROM CALL TO CALL MOVES THE TEXT: with app.kesShowNow, letters that wave, turn,
//   swell and change colour - an animation on the page.
//
//  WHY HERE AND NOT IN A SCRIPT: a script sets characters one property at a time, each a round trip through the DOM, and a
//  colour needs a swatch made for it. Here the values of a run of characters go in one command, a colour is an unnamed one
//  found again when it is asked for twice, and the whole is one undo step (Style Each Character).
//
//  InDesign has no opacity of a character: `opacity` is refused in words (tint fades a colour towards the paper; an item's
//   opacity is the item's).
//
//========================================================================================

#pragma once
#ifndef __KIDMCPFormulaText_h__
#define __KIDMCPFormulaText_h__

#include "IPMUnknown.h"
#include "OMTypes.h"			// ScriptID

#include <string>

class IScript;
class ITextModel;
class IScriptRequestData;

namespace KIDMCPFormulaText
{
	/** text.kesStyleEach(formula): one undo step. The answer is the names of what it set - ["size", "rotate"]. */
	ErrorCode StyleEach(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** text.kesColorFrom(picture[, shades[, stretch]]) (2026-11-12): every character given, as its fill, the mean colour the
		picture - a page item drawn by itself, as it prints - draws over the character's place; characters where it draws on
		less than half of their place (off it, outside a star's points) or laid out nowhere are left. stretch: the picture
		taken as lying over the box round the text, wherever it stands. A story is all of it that is laid out - its tables'
		cells and footnotes too. A picture shown by the colours of ordinary text. One undo step. The answer is how many
		characters were given a colour. */
	ErrorCode ColorFrom(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** text.kesTypeEach(characters, formula[, picture[, stretch]]) (2026-11-12): every character typed over with one of
		`characters`, chosen by the formula - pick (0 to 1 along them) or nth (the number among them, going round) - from
		kesStyleEach's names, count (how many there are to choose from) and, with a picture, what it draws where the
		character stands. A negative pick or nth leaves the character. Each keeps its formatting (a stretch typed in one
		command ends where the formatting changes); the ends of lines, tabs and InDesign's own marks are never typed
		over. A story locked against editing is refused (kObjectIsLockedError, in words - the replace command's own refusal
		says nothing). One undo step. The answer is how many characters changed. */
	ErrorCode TypeEach(const ScriptID& methodID, IScriptRequestData* data, IScript* script, std::string& why);

	/** text.kesInk (2026-11-12, read-only): how much of its place each character inks, 0 to 1 - the text's own frames
		drawn by themselves, as they print, and every character's place read. Nothing in the document changes. */
	ErrorCode Ink(const ScriptID& propID, IScriptRequestData* data, IScript* script, std::string& why);

	/** The text a script object stands for, as these read it (text.kesAki too): a Story itself (its own text, as
		story.texts[0]), or the range a text object stands for. nil: no text. AddRef'd. */
	ITextModel* QueryOwnText(IScript* script, int32& first, int32& count);
}

#endif // __KIDMCPFormulaText_h__

// End, KIDMCPFormulaText.h.
