//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku MCP for Adobe InDesign (KIDMCP) - the VALUES a call changed, for the objects it touched (2026-10-13).
//
//  WHY (2026-10-13): finding the changed parts comes before speed - about 1000 ms a call is a target, and what it
//  does does not change when it goes past it. Each call's answer had said WHAT
//  it touched since the evening before (the touched report) and no values: the whole-document comparison it replaced
//  cost 0.15 s on a small document and 8 s on fifty pages, a call. This reads the values of the objects the call's
//  commands NAME - only those - at the one moment their "before" still exists: in front of the first command that names
//  each one, in the command interceptor. After the call the same values are read again and compared.
//
//  WHAT IS READ
//    a page item   where it stands and its size (path bounds on the pasteboard), rotation, shear and scale; fill and
//                  stroke (swatch, tint, weight, type, alignment), corner, opacity, blend mode, overprint, nonprinting;
//                  its object style, layer, script label, name, visibility and lock; a text frame's columns, gutter and
//                  inset; a placed graphic's link
//    a page        its size, margins and master
//    a story       its paragraphs, their styles and paragraph overrides, character styles and overrides, ruby and
//                  tables (KIDMCPTextRead, compared by KIDMCPStoryDiff - what task_diff uses), and the text past the
//                  body: every table cell and footnote, compared cell by cell
//    a definition  a text style's settings as InDesign describes them (Style Options' "Settings" list), its based-on
//                  and next style; a swatch's colour; a layer's visibility, lock and printing; every definition's name
//                  - read all at once, in front of the first command of the call that names the workspace, a definition
//                  or nothing at all (an edited style's command names the workspace, not the style)
//  NOT READ: what no command named (a page item a group command moved names nothing - it is listed "by no command");
//   a value outside the list above. task_diff compares everything against the task start.
//
//  MAIN THREAD ONLY, AND ONLY WHILE A CALL HAS BEGUN (BeginCall .. EndCall): the interceptor is resident and sees
//   every command in the application - a background export's included.
//
//========================================================================================

#ifndef __KIDMCPCallValues_h__
#define __KIDMCPCallValues_h__

#include <string>

class ICommand;
class IDataBase;

namespace KIDMCPCallValues
{
	/** A call begins: what the previous call captured is forgotten, and the commands that name objects of `db` from now
		until EndCall have them captured. Main thread, before the script. nil for a call that runs commands but captures
		nothing (ruby's apply): its answer then compares no values, rather than a previous call's. */
	void BeginCall(IDataBase* db);

	/** The script has returned: no more captures (the verify's own reads must not capture). The captures stay for
		ChangesOf until Finish. */
	void EndCall();

	/** A document is closing (kBeforeCloseDoc): its captures go - a document opened later can be handed its address.
		*/
	void Forget(IDataBase* db);

	/** From the command interceptor, IN FRONT of the command, on the main thread: the first time in this call a command
		names an object of the call's document, its values now - the values before the call changed it.
		Never throws; a read that fails captures nothing. */
	void CaptureBefore(ICommand* cmd);

	/** After the call: what changed in the values of an object captured before - "moved 0, 30 pt; fill tint 100% -> 40%"
		for a page item, a story diff for a story (once per story: a table and its story share one) - or "" when it was not
		captured or nothing that is read changed.
		@param indent IN what each line begins with.
		@param unchanged OUT, when given: true when the object WAS captured and compared, and nothing read had changed -
			   false for "" from anything else (not captured, gone, or its story's diff already given under another line). */
	std::string ChangesOf(IDataBase* db, uint32 uid, const std::string& indent, bool* unchanged = nil);

	/** The answer is written: the captures go, so that no later answer (ruby's, a call that captured nothing) compares
		against them. Returns one line of what reading and comparing cost - only from a quarter of the target
		(250 ms) up, and saying so past the target (1000 ms) - or "". Nothing is ever left out for the cost. */
	std::string Finish();
}

#endif // __KIDMCPCallValues_h__

// End, KIDMCPCallValues.h.
