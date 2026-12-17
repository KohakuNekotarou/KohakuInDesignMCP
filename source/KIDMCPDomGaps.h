//========================================================================================
//
//  KIDMCPDomGaps.h - what the scripting DOM cannot do and InDesign's own user interface can (2026-11-02 - the ones not filled
//  yet: the capability catalogue's measured list, and the feature requests read that evening):
//    pageItem.kesQRCodeType / kesQRCodeContents / kesQRCodeColor - a QR code's kind, contents and colour (Object > Edit QR
//      Code shows them; the DOM has only the five create...QRCode methods)
//    app.kesFrontBook - the book in front in the Book panel (activeBook is the book a chapter was last touched in) - and book.kesSelectedBookContents, the chapters selected in its panel; both written too (2026-11-10)
//    panel.kesPlacement / kesIconic / kesClosed - where a panel is (the DOM's Panel has name, visible and index only);
//      kesIconic written too (2026-11-10); kesClosed written too, and panel.kesScreenBounds - the panel's own box in screen
//      pixels, read and written (2026-12-08)
//    assignment.kesAddContent(items) - page items put into an InCopy assignment (the Assignments panel's Add to Assignment;
//      the DOM's AssignedStories has no add)
//  Reads are main-thread script requests. The Book panel and the panels are the UI half's (IKIDMCPUiReader): a model plug-in
//  does not drive the user interface.
//
//========================================================================================

#pragma once
#ifndef __KIDMCPDomGaps_h__
#define __KIDMCPDomGaps_h__

#include "ScriptData.h"
#include "PMPoint.h"		// PointArgument's point

#include <string>

class IScript;
class IScriptRequestData;
class IDataBase;
class IDocument;

namespace KIDMCPDomGaps
{
	/** A PRETEND POINTER (2026-11-07 late night, proposal 0o): while on, app.kesPointer reads this SCREEN point instead of the
		mouse's - set by run_extendscript pointer= for that one call (KIDMCPMcp), so a script that acts on what is under the
		pointer (Unlock Item Under the Pointer, Inks Under the Pointer) can be tested without moving a person's mouse. Everything
		after the point - which page, where on it, which item - is the real reading. Main thread only. */
	void SetPretendPointer(bool on, int32 x = 0, int32 y = 0);

	/** The value of one of the properties above, for this object - handed back as the property's ScriptData.
		@return false for a property this does not answer (the caller hands it on). */
	bool Get(ScriptID propID, IScript* script, ScriptData& out, IScriptRequestData* data = nil);

	/** pageItem.kesQRCodeContents = [...] / kesQRCodeColor = swatch (2026-11-02 - hard to get wrong): the QR
		code made again in its frame with the same kind and error level, as Object > Edit QR Code does - fewer strings change only
		the first fields, the colour or the contents kept. kInvalidParameterError (with `why`) for an item that holds no QR code, more
		strings than its kind has, or no swatch of this document. */
	ErrorCode PutQR(ScriptID propID, const ScriptData& value, IScript* script, std::string& why);

	/** layoutWindow.kesViewCenter / kesViewOrigin = [x, y] (2026-11-03, KohakuExtendScriptLayoutViewLocation): the
		window's view scrolled so that pasteboard point is at its centre / top-left, in one move (the UI half's
		IKIDMCPUiReader::ScrollView). kInvalidParameterError (with `why`) for anything but two numbers, or a window with no layout
		view. Where it ended up is not an error - a view stops at the pasteboard's edge, and reading it back says so. */
	ErrorCode PutView(ScriptID propID, const ScriptData& value, IScript* script, std::string& why);

	/** app.kesFrontBook = book, book.kesSelectedBookContents = [chapters], panel.kesIconic = true / false (2026-11-10): a
		book's tab brought to the front of its Book panel, its chapters selected there, a panel's
		column folded into icons or unfolded - each as a person's click does it, by the UI half (IKIDMCPUiReader::BringBookToFront /
		SelectBookContents / SetPanelIconic). A book's tab is not brought forward over InDesign's Home screen (app.homeScreenVisible,
		read through the DOM: C++ has no door to it - another plug-in's account): InDesign pulls a book panel brought forward then out of its
		dock (measured 2026-10-22). And panel.kesClosed = true / false, panel.kesScreenBounds = [top, left, bottom, right]
		(2026-12-08): the panel closed as its close box closes it or opened again, sized and - floating - moved, by the UI half's
		window query (IKIDMCPWindowQuery::ClosePanel / SetPanelBox). kInvalidParameterError (with `why`) for a value of the wrong kind; kFailure (with `why`) when
		the panel will not take it. */
	ErrorCode PutPanels(ScriptID propID, const ScriptData& value, IScriptRequestData* data, IScript* script, std::string& why);

	/** dateVariablePreference.kesEmperorDate, read and written (2026-11-03 - a feature request led there): the Japanese era calendar flag of the
		date text variable this preference object belongs to (its scripting parent; ITextVariable::GetEmperorDate), the Edit Text
		Variable dialog's check box. Written in one undo step of this plug-in's own (KIDMCPSetEmperorDateCmd - InDesign's own change
		command takes a ChangeVariableInfo the SDK does not define); the variable's instances follow by themselves (measured: the Western
		date 2026-11-03 -> Reiwa 8, November 3). The return data is appended here. kInvalidParameterError with `why` for a value that is no
		Boolean; kFailure with `why` when the variable cannot be had. */
	ErrorCode AccessEmperorDate(IScriptRequestData* data, IScript* script, std::string& why);

	/** app.kesDefaultComposer / document.kesDefaultComposer, read and written (2026-11-03): Preferences > Advanced Type > Default Composer, which is the application's ROOT paragraph style's
		composer ([No Paragraph Style] - a script may not edit it) and its text defaults; a document's is the same two of that document
		(measured: the dialog shows the application's with a document in front, and its OK leaves the document as it is). Read: the name the DOM's composer property
		reads. Written - by that name, its key ("HL Composer J") or "$ID/HL Composer J" - as the dialog's OK writes it:
		kEditTextStyleCmdBoss on the root style, then kApplyTextAttrToWorkspaceCmdBoss (measured with KIDMCP's command record);
		one undo step on a document. The value appended, or what it cannot take in why. */
	ErrorCode AccessDefaultComposer(IScriptRequestData* data, IScript* script, std::string& why);

	/** document new font= (2026-12-17): the root paragraph style, [No Paragraph Style], given the font [Basic Paragraph] holds -
		what paragraphStyles.add() with no basedOn starts from, and a script may not edit (error 516). One command, an undo step.
		kSuccess, or what it could not do in why. */
	ErrorCode RootStyleTakesBasicFont(IDocument* doc, std::string& why);

	/** hyperlink.kesAltText, read and written (2026-11-03, KohakuExtendScriptHyperlinkAltText): the Hyperlink dialog's
		Accessibility > Alt Text, which neither the DOM's Hyperlink nor IDML's has. Read as kHyperlinkBoss's IStringData on
		IID_IHYPERLINKALTTEXTDATA; written by Facade::IHyperlinkFacade::ChangeHyperlink with changeHyperlinkAltText - one undo step,
		Update Hyperlink (measured with a probe; KohakuExtendScriptHyperlinkAltText runs
		kChangeHyperlinkCmdBoss itself, which the facade wraps). The value appended, or what it cannot take in why. */
	ErrorCode AccessHyperlinkAltText(IScriptRequestData* data, IScript* script, std::string& why);

	/** paragraph/character/cell/table/object style.kesShortcut, read and written (2026-11-03, after
		KohakuExtendScriptStyleShortcut, which sets IStyleInfo/IObjectStyleInfo on the style itself - no command, no undo): the style
		options' Shortcut, spelled by IShortcutUtils. Written as the style options' OK writes it, with the time stamp set to now (a
		shared shortcut goes to the newer): a text style by IStyleUtils::CreateEditStyleCmd, a table or cell style by its facade's
		CreateEdit...StyleCmd - each the edit command made from the style, its IStyleInfo given the shortcut; an object style by
		kEditObjectStyleInfoSubCmdBoss made a step of its own (kRegularUndo, named as Edit Object Style is). Measured with
		a probe: one undo step each, nothing else of the style moved, a translated name kept.
		kEditObjectStyleCmdBoss with no attributes' target (IPMUnknownData) took InDesign down (GENERIC PAGE ITEM.RPLN). */
	ErrorCode AccessStyleShortcut(IScriptRequestData* data, IScript* script, std::string& why);

	/** document.kesStyleForShortcut(shortcut) (2026-11-03, kesShortcut used as a script writer would: two styles can hold one
		shortcut, each reading it back, and a script could not tell which one the key applies). The style the key applies now, as
		InDesign finds it - IShortcutUtils::FindShortcutStyle on the document's workspace: across the five kinds, the newer of two
		(measured) - or null. */
	ErrorCode StyleForShortcut(IScriptRequestData* data, IScript* script, std::string& why);

	/** pdfComment.kesText / kesTarget, read (2026-11-03): what the comment is on - the characters of the document as a scripting Text (kesText: that or null), or the
		page item or the page (kesTarget: any of the three); null for an orphan. Read from the comment's destination as the INX
		export client's DOM has it (CommentDestination -> PDFCommentTextDestination's Story, StartIndex, EndIndex; measured with
		a probe). An insert-text comment is on the zero-width character InDesign puts
		where the text is to go (U+FEFF, measured). The value appended. */
	ErrorCode CommentTarget(IScriptRequestData* data, IScript* script, bool textOnly, std::string& why);

	/** THE TOOLS' FEATURES AS THE DOM (2026-11-03 - what only the tools had that a script user would find handy: several
		copies kept, a text's place kept): text_focus's pins - text.kesPin(name),
		app.kesPinned(name), app.kesUnpin([name]), app.kesPins - and keep's copies - app.kesKeep(name, what),
		app.kesPutBack(name[, to][, layer]), app.kesDropKept([name]), app.kesKept. The same stores as the tools'
		(KIDMCPTextFoci, KIDMCPKeep): one set of names. What it cannot take in why. */
	ErrorCode ToolInDom(const ScriptID& id, IScriptRequestData* data, IScript* script, std::string& why);

	/** footnote/endnote.kesNumber, kesNumberText, kesNoteNumberText, read (2026-11-03): the number InDesign gives the note - restarts included - and how the reference in the text
		and the note itself show it (numbering style, prefix and suffix where Footnote Options put them), by the public
		IFootnoteNumber (kFootnoteReferenceBoss, kEndnoteAnchorBoss). COMPOSED THROUGH THE REFERENCE FIRST (measured with
		a probe: read right after an edit that pushed references to another page or overset,
		it answered the old numbering; once composed, the new) - KIDMCPTableWhere::ComposeThrough. The value appended. */
	ErrorCode NoteNumber(const ScriptID& propID, IScriptRequestData* data, IScript* script, std::string& why);

	/** layoutWindow.kesItemAt(point[, locked]) (2026-11-03, KohakuExtendScriptQueryHitTestPageItemOnVisibleSpreads): the
		page item at a point of what this window shows, as the selection tool finds it - the frontmost, the innermost - or null;
		locked takes a locked item too. point is [x, y] in pasteboard points (kesViewCenter's) or [page, x, y] from the page's
		top-left (app.kesPointer's answer, which reads back the same). The hit is the UI half's (IKIDMCPUiReader::ItemAt). */
	ErrorCode ItemAt(IScriptRequestData* data, IScript* script, std::string& why);

	/** A point argument as kesItemAt takes it (2026-11-06, out of ItemAt for kesContains): [x, y] in pasteboard points, or
		[page, x, y] from that page's top-left in the script's units (app.kesPointer's [page, x, y, item] as it is).
		@param where OUT in pasteboard points.
		@param pageDb OUT the page's database for [page, x, y]; nil for [x, y].
		@return kInvalidParameterError with why when it is no such point. */
	ErrorCode PointArgument(IScriptRequestData* data, ScriptID param, PMPoint& where, IDataBase*& pageDb, std::string& why);

	/** app.kesKeyDown(key) (2026-11-03): whether that key is held NOW - GetAsyncKeyState,
		which ScriptUI.environment.keyboardState is not (measured 2026-11-02: it holds the keys as they were when the script
		began). False while another application is in front: a key pressed there is not InDesign's. kInvalidParameterError
		with `why` for a name that names no key. */
	ErrorCode KeyDown(IScriptRequestData* data, bool& down, std::string& why);

	/** assignment.kesAddContent(items): IAssignmentMgr::AddToAssignmentCmd with the page items given (one, or an array), as
		the Assignments panel's Add to Assignment does; the answer says what was added and what the assignment holds then, or
		why nothing was. */
	ErrorCode AddContent(IScriptRequestData* data, IScript* script, std::string& said);

	/** app.kesResetWarningDialogs() (2026-11-07, from the capability catalogue, D-17): every warning a person turned off with "Don't show again" shown again, InDesign's own and plug-ins' alike - what
		Preferences > General > Reset All Warning Dialogs does (IShowAlertRegistryUtils::DoClearAllCmd, on the application: no
		document changes). The DOM has no way to it. */
	ErrorCode ResetWarningDialogs(std::string& why);
}

#endif // __KIDMCPDomGaps_h__

// End, KIDMCPDomGaps.h.
