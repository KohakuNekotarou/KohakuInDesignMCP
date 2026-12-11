//========================================================================================
//
//  Owner: KohakuNekotarou
//
//  Kohaku InDesign MCP (model half)
//
//  Scripting: everything this half publishes, served from ONE provider boss.
//
//      app.kmcpPipe          - read the named-pipe listener's report; assign "start" / "stop"
//      app.kmcpHttp          - read the HTTP door's report; assign "start" / "start 9999" / "stop"
//      app.kmcpBlame         - whether a verify diff names the command behind each changed object
//      app.kmcpDirty         - arm/disarm the IDatabaseObserver probe; read what was dirtied
//      app.kesTaskStart()   - mark now as the task's starting point; returns the stamp
//      text.kesClearRuby()  - every ruby attribute off this text (any text object)
//      character.kesRubyOn / character.kesRubyBase - visible ruby here, and the text it sits on (read-only)
//
//  FIVE WENT ON 2026-10-11 (the tidy-up: not one use in any
//   session's calls since 2026-09-11, the August self-test scripts the only callers): app.kmcpAlertAnswer and
//   app.kmcpLastAlert with the whole alert interception (list_modal_dialogs / answer_modal_dialog read and answer
//   dialogs without the main thread), app.kmcpThread, app.kmcpDefer, and app.kmcpMcp (the door of the retired
//   relay - the HTTP door is the only one). Their ScriptIDs are graves (KIDMCPScriptingDefs.h).
//   app.kmcpBlame was unused too and STAYED: it is the user's setting (2026-08-30) for asking which command a
//   change took, beside each line of the diff - verify action=touched lists the stream apart from it.
//
//  THIS LIST IS THE INDEX SOMEBODY READS INSTEAD OF THE SWITCH BELOW, so a member missing from
//  it is a member nobody finds. It was short by four for a while: kmcpHttp, kmcpThread, kmcpMcp
//  and then kmcpUxpOut were all added without the list following them. AND ONE LEFT AGAIN ON
//  2026-08-29: kmcpUxpOut went with the move back to ExtendScript, which returns its value on the
//  call and needs no property to publish it through. A list that keeps a name nobody serves is the
//  same failure in the other direction.
//  AND IT WAS SHORT BY TWO AGAIN when the M3 audit read it on 2026-09-03: kmcpBlame
//   (2026-08-30) and kesTaskStart (2026-09-02) had both been added without this list following.
//   => The warning above did not prevent its own failure twice, so here is the step that would
//   have: THE LIST IS THE Provider BLOCKS IN KIDMCP.fr. Read those blocks, not this comment, and
//   make the two match - one entry here per Property/Method line there, eight of them since 2026-10-11.
//
//  WHY THE DOM LIVES ON THE MODEL SIDE. The menu-bar column and the menu items are in the UI
//  half, and it would be shorter to publish their state from there. (This sentence named "the
//  console window, its title bar and (from stage 4) the alert handler" until the M3 audit on
//  2026-09-03 - the console was deleted on 2026-09-02 - and the alert handler until 2026-10-12, a
//  day after it was retired.) It would also be wrong: a UI plug-in's bosses are nil - silently, with no warning - to
//  anything running on a background thread, so a property served from KIDMCPUI is a property that
//  disappears exactly when background work is what you are trying to observe. The model half is
//  reachable from everywhere, so this is where the DOM belongs (2026-08-24:
//  the UI half is to be UI and nothing else).
//
//  ONE BOSS IS ENOUGH FOR MORE THAN ONE OBJECT, should this ever publish something that hangs
//  off a document or a story. A property lands on whatever Object stands BEFORE it in the .fr's
//  Provider block (guide vol1-11:1300, :1302), and the same boss may appear in several blocks
//  (:1237) - Adobe's own basicshape does it three times over kPageItemScriptProviderBoss
//  (BscShp.fr:370-404). KESCM split into two bosses on the opposite belief and folded them back
//  into one on 2026-08-15; there is no reason to make that mistake a second time.
//
//========================================================================================

#include "VCPlugInHeaders.h"

// Interface includes:
#include "IScript.h"
#include "IScriptErrorUtils.h"		// how the base class itself refuses a write to a read-only property
#include "IScriptRequestData.h"

// General includes:
#include "CScriptProvider.h"

// Project includes:
#include "KIDMCPID.h"
#include "KIDMCPScriptingDefs.h"
#include "IKIDMCPUiReader.h"			// app.kesSendSelection - the UI half sends the selection (it is the panels' side)
#include "KIDMCPClipboard.h"			// app.kesClipboardText - the clipboard tool's reading and setting
#include "KIDMCPDefaultsSize.h"		// app.kesDefaultsSize - the size of the file InDesign Defaults
#include "KIDMCPCrossing.h"			// app.kmcpCancelRequested - cancel_script asked during this server's call (2026-11-05)
#include "KIDMCPVerify.h"			// app.kmcpBlame (whether a diff names the command behind each line) / app.kesTaskStart
#include "KIDMCPRuby.h"				// text.kesClearRuby() / character.kesRubyOn / kesRubyBase
#include "KIDMCPTableWhere.h"		// cell.kesParentPage / kesParentTextFrame, and on a row
#include "KIDMCPDomGaps.h"			// QR codes, the front book and its selection, a panel's place, kesAddContent
#include "KIDMCPTrial.h"			// app.kesTrial(job)
#include "KIDMCPTextEvents.h"		// story.kesLastChange
#include "KIDMCPImageExport.h"		// page / spread / pageItem .kesExportTIFF - a TIFF file of it
#include "KIDMCPPdfDom.h"			// app.kesPDFPageCount / kesPDFPageBoxes / kesPDFSourcePages / kesInflate
#include "KIDMCPShortcutsDom.h"		// the Keyboard Shortcuts dialog's work - menuAction.kesShortcuts, app.kesAllShortcuts ...
#include "KIDMCPLayoutWindowsDom.h"	// layoutWindow.kesSplit, document.kesLayoutWindow(n)
#include "KIDMCPSpatial.h"			// document / pageItem.kesOverlappingItems, kesNearestItems, kesItemsLeaving, kesDuplicateItems
#include "KIDMCPGeometry.h"			// pageItem.kesContains / kesOverlaps - hit tests and geometry without drawing
#include "KIDMCPMasterOverride.h"		// pageItem.kesOverride(page) - a master item overridden where InDesign's own UI puts it
#include "KIDMCPMoveInto.h"			// pageItem.kesMoveInto(into) - into a group, onto a layer, into an empty frame (2026-12-11)
#include "KIDMCPOffsetPath.h"			// pageItem.kesOffsetPath / kesOutlineStroke - Illustrator's Offset Path and Outline Stroke
#include "KIDMCPRunInStyles.h"			// text / story.kesRunInStyles - what nested, nested line and GREP styles format
#include "KIDMCPCharacterGlyph.h"		// character.kesGlyphID / kesActualFont - the glyph drawn and its font
#include "KIDMCPTransparency.h"			// spread / page / pageItem.kesUsesTransparency - what flattening deals with
#include "KIDMCPIdmlValue.h"			// app.kesIdmlValue / kesSetIdmlValue - a value by its IDML name
#include "KIDMCPLayoutGrid.h"			// page.kesUseMasterGrid / kesGridStartingPoint
#include "KIDMCPCommandEvents.h"		// app.kesWatchCommand / kesUnwatchCommand / kesWatchedCommands, document.kesLastCommand
#include "KIDMCPIndexDom.h"			// document.kesQuery / kesIndexTable (2026-11-17)
#include "KIDMCPOverrides.h"			// text / story.kesOverrides - what of a text's formatting is its own
#include "KIDMCPCaret.h"			// text.kesCaret / kesCaretLine - where a text's caret stands
#include "KIDMCPMissingGlyphs.h"	// story / document / text .kesMissingGlyphs
#include "KIDMCPSpelling.h"		// story / document / text .kesSpellingErrors
#include "KIDMCPItemSize.h"		// pageItem.kesWidth / kesHeight
#include "KIDMCPLineViolations.h"	// line.kesHjViolation and its three siblings
#include "KIDMCPLabels.h"			// object.kesLabels
#include "KIDMCPItemFacts.h"		// image.kesPixelWidth / kesPixelHeight, pageItem.kesPathLength, pdf.kesHasTransparency / kesSpotColors
#include "KIDMCPStyleUse.h"		// paragraphStyle / characterStyle.kesUseCount (2026-11-07)
#include "KIDMCPWordCount.h"	// document / story.kesWordCount / kesTextCounts - the Info panel's counts (2026-11-07)
#include "KIDMCPLayerComps.h"	// image.kesLayerComps / kesLayerComp - a placed Photoshop file's layer comps (2026-11-08)
#include "KIDMCPMiniSave.h"		// document / app.kesMiniSaveInterval - how often recovery data is written (2026-11-08)
#include "KIDMCPPathPoints.h"	// app.kesSelectedPathPoints / pathPoint.kesSelected - the Direct Selection tool's points (2026-11-08)
#include "IDataBase.h"			// GetSysFile - document.kesName names only a document never saved (2026-11-07)
#include "IDocument.h"			// GetName - document.kesName
#include "IStringData.h"		// kSetDocNameCmdBoss carries the name here
#include "DocumentID.h"			// kSetDocNameCmdBoss
#include "KIDMCPPixelHash.h"		// page.kesPixelHash / kesPixelHashGrid (2026-11-07 evening)
#include "KIDMCPStoryLock.h"		// story.kesLocked - a story's text locked against editing (2026-11-07); Held
#include "KIDMCPStoryVertical.h"	// story.kesVertical - a story set vertically, in every language version (2026-11-12)
#include "GenericID.h"				// kObjectIsLockedError - InDesign's own "Object is locked"
#include "KIDMCPXRefState.h"		// crossReferenceSource.kesOutOfDate / kesDestinationState / kesUpdatedContents (2026-11-07)
#include "KIDMCPTableMove.h"		// row / column .kesMove / kesDuplicate (2026-11-07)
#include "KIDMCPLanguageWords.h"	// language.kesIsWordCorrect / kesSpellingSuggestions / kesSynonyms / kesAntonyms (2026-11-07)
#include "KIDMCPUnicode.h"			// app.kesUnicodeName / kesGuessEncoding (2026-11-10)
#include "KIDMCPPlugIns.h"			// app.kesPlugIns / document.kesPlugInsWithData (2026-11-10)
#include "KIDMCPRecentFiles.h"		// app.kesRecentFiles / kesAddRecentFiles / kesRemoveRecentFiles - File > Open Recent (2026-12-11)
#include "KIDMCPPlugInManager.h"	// app.kesPlugInList / kesPlugInDetails (2026-11-25)
#include "KIDMCPSvgExport.h"		// pageItem.kesExportSVG (2026-11-10)
#include "KIDMCPSvgPlace.h"		// page.kesPlaceSVG (2026-11-16)
#include "KIDMCPSmoothPath.h"		// pageItem.kesSmoothPath (2026-11-10)
#include "KIDMCPPutItems.h"			// app.kesPutEach / app.kesFall (2026-11-15)
#include "KIDMCPFormulaPath.h"		// pageItem.kesPlot / kesShape / kesDrawPart / kesPointsAlong, app.kesShowNow / kesShapes (2026-11-12)
#include "KIDMCPFormulaText.h"		// text.kesStyleEach (2026-11-12)
#include "KIDMCPAki.h"				// text.kesAki (2026-12-11)
#include "KIDMCPPictureRaster.h"
#include "KIDMCPEpubPrefs.h"		// document.kesEpubCoverAltText and its two (2026-11-10)
#include "KIDMCPInksAt.h"			// page.kesInksAt(point) - the CMYK a point prints (2026-11-07)
#include "FileUtils.h"				// PMStringToSysFile - a path given as a string
#include "ScriptingID.h"			// kInvalidParameterError - a PDF that cannot be counted
#include "ITextModel.h"
#include "ITextScriptUtils.h"		// QueryTextModel / GetScriptTextRange - the text a script object stands for (basicme)
#include "Utils.h"
// text.kesInsertGlyph (2026-11-02) - SnpInsertGlyph's OPTION 5:
#include "CmdUtils.h"
#include "CreateObject.h"
#include "ErrorUtils.h"
#include "ICommand.h"
#include "ICommandSequence.h"
#include "IComposeScanner.h"
#include "IDrawingStyle.h"
#include "IPMFont.h"
#include "ITextAttrSpecialGlyph.h"
#include "ITextAttrUtils.h"
#include "ITextModelCmds.h"
#include "CJKID.h"					// kTextAttrOTFeatureListBoss (SnpInsertGlyph.cpp includes it for the same)
#include "IAttrReport.h"			// the glyph read back after the commands
#include "IFontLockingData.h"		// missing glyph protection off for the one apply
#include "TextAttrID.h"				// kTextAttrSpecialGlyphBoss
#include "TextChar.h"				// kTextChar_SpecialGlyph, kTextChar_NonRomanSpecialGlyph
#include "TextID.h"					// kCharAttrStrandBoss
#include "TextIterator.h"
#include "WideString.h"
#include <boost/shared_ptr.hpp>

#include <sstream>					// ClearRuby's answer
#include <string>
#include <cctype>					// tolower - "Start" is refused as "start" is


/** Extends the scripting DOM with everything the model half publishes - since 2026-10-11 four
	properties and one method on the application, a method on every text object and two properties
	on a character, all listed at the top of this file.

	PROPERTIES WHEREVER A PROPERTY WILL DO, like every other Kohaku plug-in's scripting surface:
	assigning arms or disarms, reading reports. One name is easier to remember than a verb/noun
	pair, and both directions of a property cover everything a test or a person needs.
	THE TWO METHODS ARE THE EXCEPTIONS AND EACH EARNED IT: kesTaskStart and kesClearRuby are
	 verbs with an answer rather than states to hold. See KIDMCPScriptingDefs.h.
	 (This comment read "the model half's one property" until the M3 audit on 2026-09-03, and
	 named kmcpMcp as the other method until it was retired on 2026-10-11.)

	In the debug build, you can set a breakpoint in AccessProperty() to step through the
	interaction between the script and this plug-in.

	@ingroup KIDMCP
*/
class KIDMCPScriptProvider : public CScriptProvider
{
public:
	/** Constructor.
		@param boss interface ptr from boss object on which this interface is aggregated.
	*/
	KIDMCPScriptProvider(IPMUnknown* boss) : CScriptProvider(boss) {}

	/** Destructor. Does nothing.
	*/
	~KIDMCPScriptProvider() {}

	/** Called when a provider can handle a property.
		@param propID identifies the ID of the property to handle.
		@param data identifies an interface pointer used to extract data.
		@param script identifies an interface pointer on the script object the request is against.
	*/
	virtual ErrorCode AccessProperty(ScriptID propID, IScriptRequestData* data, IScript* script);

	/** Called when a provider can handle a method.
		@param methodID identifies the method to handle.
		@param data identifies an interface pointer used to extract data.
		@param script identifies the script object the request is against.
	*/
	virtual ErrorCode HandleMethod(ScriptID methodID, IScriptRequestData* data, IScript* script);

	/** Rows' and columns' kesMove / kesDuplicate on a LIST (KIDMCPTableMove::MoveList - all in one command); every other method
		is the base class's loop (HandleMethod one by one). (story.remove() of an internal story, here 2026-11-06 to 2026-11-07, was
		taken out with the internal stories.) */
	virtual void HandleMethodOnObjects(ScriptID methodID, IScriptRequestData* data, const ScriptList& scriptList);

private:

	/** text.kesClearRuby() - every ruby attribute off the text this object stands for (any text object: text,
		character, word, line, paragraph - the provider names kTextObjectScriptElement, as basictextadornment's
		does). Returns what was cleared, or why nothing was. (2026-10-05 - proposal P: it had been declared on
		app since 2026-09-03 and never handled.) */
	ErrorCode ClearRuby(IScriptRequestData* data, IScript* script);

	/** text.kesInsertGlyph(glyph) - a glyph of the font applied there put in before this text, a glyph with no character of its
		own too (2026-11-02, KCM's M9 proposal: changeGlyph cannot make one). Returns what was put in, or why not. */
	ErrorCode InsertGlyph(IScriptRequestData* data, IScript* script);

	/** character.kesRubyOn / character.kesRubyBase - READ ONLY: whether a ruby a reader would see sits on this
		character, and the base text its run covers (KIDMCPRuby::RubyAt). */
	ErrorCode AccessRuby(ScriptID propID, IScriptRequestData* data, IScript* script);

	/** cell.kesParentPage / kesParentTextFrame, and the same on a row - READ ONLY: where it is laid out
		(KIDMCPTableWhere::Locate), null when it is nowhere. */
	ErrorCode AccessTableWhere(ScriptID propID, IScriptRequestData* data, IScript* script);

	/** What the DOM cannot read and the user interface can - a QR code's kind, contents and colour, the book in front in the
		Book panel and a book's selected chapters, where a panel is - READ ONLY (KIDMCPDomGaps::Get). */
	ErrorCode AccessDomGap(ScriptID propID, IScriptRequestData* data, IScript* script);

	/** assignment.kesAddContent(items) - page items into an InCopy assignment (KIDMCPDomGaps::AddContent). */
	ErrorCode AddContent(IScriptRequestData* data, IScript* script);

	/** app.kesTrial(job): run it, throw its step away, hand back its value (KIDMCPTrial::RunForScript). */
	ErrorCode Trial(IScriptRequestData* data, IScript* script);

	/** app.kesClipboardText (2026-11-06): the clipboard's text, read or set (KIDMCPClipboard::ScriptReadText / ScriptSetText);
		what cannot be done is thrown in words, nothing done. */
	ErrorCode AccessClipboardText(ScriptID propID, IScriptRequestData* data, IScript* script);
	/** app.kesDefaultsSize (2026-11-24): how many bytes the file InDesign Defaults is now (KIDMCPDefaultsSize::Bytes). */
	ErrorCode AccessDefaultsSize(ScriptID propID, IScriptRequestData* data, IScript* script);

};

/* CREATE_PMINTERFACE
   Binds the C++ implementation class onto its ImplementationID.
*/
CREATE_PMINTERFACE(KIDMCPScriptProvider, kKIDMCPScriptProviderImpl)


/* AccessProperty
*/
ErrorCode KIDMCPScriptProvider::AccessProperty(ScriptID propID, IScriptRequestData* data, IScript* script)
{
	// ANYTHING NOT OURS GOES TO THE BASE CLASS, and that matters more than it looks: a provider
	// that answers kFailure for an ID it does not know breaks scripting on the object it is
	// attached to - and this one is attached to the application. The guide is blunt about the
	// value itself, too: "If it returns kFailure, you will get an assert" (vol1-11:456).
	//
	// NO nil CHECK ON data OR script. The framework touches both before it can reach us -
	// CScriptProvider::AccessProperties reads data->GetRequestInfo() and returns early on a nil
	// script (CScriptProvider.cpp:262-265) - so a check here is unreachable code whose only
	// possible return is the one value the guide singles out. Measured for KESCM on 2026-08-18
	// and the same machinery serves this.
	switch (propID.Get())
	{
		case p_KIDMCPClipboardText:
			return this->AccessClipboardText(propID, data, script);
		case p_KIDMCPDefaultsSize:
			return this->AccessDefaultsSize(propID, data, script);

		case p_KIDMCPRubyOn:
		case p_KIDMCPRubyBase:
			return this->AccessRuby(propID, data, script);

		case p_KIDMCPParentPage:
		case p_KIDMCPParentTextFrame:
			return this->AccessTableWhere(propID, data, script);

		case p_KIDMCPGeometricBounds:
		{
			// cell.kesGeometricBounds (2026-11-05 - KIDMCPTableWhere::RulerBox): the cell's box as geometricBounds gives a
			// rectangle's, in the script's units; [] for a cell laid out nowhere. Read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			ScriptListData sides;
			PMRect box;
			if (KIDMCPTableWhere::RulerBox(script, box))
			{
				const PMReal values[4] = { box.Top(), box.Left(), box.Bottom(), box.Right() };
				for (int32 i = 0; i < 4; ++i)
				{
					ScriptData side;
					side.SetUnit(values[i], (i % 2 == 0) ? ScriptData::kYCoordinate : ScriptData::kXCoordinate, script, data->GetRequestContext());
					sides.push_back(side);
				}
			}
			data->AppendReturnData(script, propID, ScriptData(sides));
			return kSuccess;
		}

		case p_KIDMCPLastChange:
		{
			// story.kesLastChange - what kesAfterTextChange told last (KIDMCPTextEvents.cpp). Read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			ScriptData out;
			KIDMCPTextEvents::LastChange(script, out);
			data->AppendReturnData(script, propID, out);
			return kSuccess;
		}

		case p_KIDMCPLastClick:			// app.kesLastClick (2026-12-11) - read-only
		case p_KIDMCPPointer:
		case p_KIDMCPQRCodes:
		case p_KIDMCPQRCodeType:
		case p_KIDMCPQRCodeContents:
		case p_KIDMCPQRCodeColor:
		case p_KIDMCPFrontBook:
		case p_KIDMCPSelectedBookContents:
		case p_KIDMCPPlacement:
		case p_KIDMCPIconic:
		case p_KIDMCPClosed:
		case p_KIDMCPScreenBounds:
		case p_KIDMCPAppliedTOCStyle:
		case p_KIDMCPTOCStories:
		case p_KIDMCPViewCenter:
		case p_KIDMCPViewOrigin:
		case p_KIDMCPStoryChangeCount:		// story.kesChangeCounts / document.kesChangeCount (2026-11-06) - read-only
		case p_KIDMCPDocumentChangeCount:
			return this->AccessDomGap(propID, data, script);

		case p_KIDMCPNoteNumber:
		case p_KIDMCPNoteNumberText:
		case p_KIDMCPNoteNumberInNote:
		{
			// footnote/endnote.kesNumber / kesNumberText / kesNoteNumberText (2026-11-03, UserVoice 45296303) - read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPDomGaps::NoteNumber(propID, data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}


		case p_KIDMCPPins:
		case p_KIDMCPKept:
		{
			// app.kesPins / app.kesKept (2026-11-03) - the names of the pins and of the copies; read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			return KIDMCPDomGaps::ToolInDom(propID, data, script, why);
		}

		case p_KIDMCPAltText:
		case p_KIDMCPShortcut:
		{
			// hyperlink.kesAltText and style.kesShortcut (2026-11-03, KohakuExtendScriptHyperlinkAltText and
			// KohakuExtendScriptStyleShortcut) - read and written by KIDMCPDomGaps, which appends the value; what it cannot take is
			// thrown in words.
			std::string why;
			const ErrorCode result = (propID.Get() == p_KIDMCPAltText) ? KIDMCPDomGaps::AccessHyperlinkAltText(data, script, why)
																	   : KIDMCPDomGaps::AccessStyleShortcut(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPCommentText:
		case p_KIDMCPCommentTarget:
		{
			// pdfComment.kesText / kesTarget (2026-11-03, UserVoice 36016951) - read-only; KIDMCPDomGaps appends what the comment
			// is on, or null.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPDomGaps::CommentTarget(data, script, propID.Get() == p_KIDMCPCommentText, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPEmperorDate:
		case p_KIDMCPDefaultComposer:
		{
			// dateVariablePreference.kesEmperorDate and app/document.kesDefaultComposer (2026-11-03) - read and written by
			// KIDMCPDomGaps, which appends the value; what it cannot take is thrown in words.
			std::string why;
			const ErrorCode result = (propID.Get() == p_KIDMCPEmperorDate) ? KIDMCPDomGaps::AccessEmperorDate(data, script, why)
																		   : KIDMCPDomGaps::AccessDefaultComposer(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPMissingGlyphs:
		{
			// story / document / text .kesMissingGlyphs (2026-11-04, UserVoice 33285634 - KIDMCPMissingGlyphs); read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPMissingGlyphs::Get(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPSpellingErrors:
		{
			// story / document / text .kesSpellingErrors (2026-11-06 - KIDMCPSpelling: the words InDesign's spelling record marks); read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPSpelling::Get(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPWidth:
		case p_KIDMCPHeight:
		case p_KIDMCPX:
		case p_KIDMCPY:
		{
			// pageItem.kesWidth / kesHeight (2026-11-04, UserVoice 33940285 - KIDMCPItemSize): the Transform panel's W and H;
			// and kesX / kesY (2026-11-05): its X and Y, where its reference point is. Written too (2026-11-10), as those
			// fields are typed in (KIDMCPItemSize::Set / SetXY).
			std::string why;
			const bool location = (propID.Get() == p_KIDMCPX || propID.Get() == p_KIDMCPY);
			const bool second = (propID.Get() == p_KIDMCPY || propID.Get() == p_KIDMCPHeight);
			const bool put = data->IsPropertyPut() ? true : false;
			const ErrorCode result = location ? (put ? KIDMCPItemSize::SetXY(data, script, second, why) : KIDMCPItemSize::GetXY(data, script, second, why))
											  : (put ? KIDMCPItemSize::Set(data, script, second, why) : KIDMCPItemSize::Get(data, script, second, why));
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPHJViolation:
		case p_KIDMCPHyphenationViolation:
		case p_KIDMCPKeepsViolation:
		case p_KIDMCPTightness:
		case p_KIDMCPEndsWithHyphen:
		case p_KIDMCPKinsoku:
		case p_KIDMCPOverhang:
		{
			// line.kesHjViolation and its three siblings (2026-11-04, UserVoice 38758576 - KIDMCPLineViolations), and
			// kesEndsWithHyphen (2026-11-05): what the composer said of the line; kesKinsoku and kesOverhang (2026-12-10): what kinsoku
			// did to it and how far it stands outside its column; read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPLineViolations::Get(data, script, propID, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPCaret:
		case p_KIDMCPCaretLine:
		case p_KIDMCPLineBoxes:
		{
			// text.kesCaret / kesCaretLine (2026-11-06 - KIDMCPCaret): where the caret stands - the Info
			// panel's X and Y there, and the caret as InDesign draws it; text.kesLineBoxes (2026-11-08): the boxes selecting the
			// text highlights, line by line; read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = (propID.Get() == p_KIDMCPCaret) ? KIDMCPCaret::InfoPosition(data, script, why)
									 : (propID.Get() == p_KIDMCPLineBoxes) ? KIDMCPCaret::LineBoxes(data, script, why)
									 : KIDMCPCaret::Line(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPPixelWidth:
		case p_KIDMCPPixelHeight:
		case p_KIDMCPPathLength:
		case p_KIDMCPHasTransparency:
		case p_KIDMCPSpotColors:
		case p_KIDMCPSpotChannels:
		case p_KIDMCPGraphicFonts:		// (2026-11-18) document.kesGraphicFonts - read-only too
		{
			// image.kesPixelWidth / kesPixelHeight and pageItem.kesPathLength (2026-11-05 - KIDMCPItemFacts), a placed PDF's
			// kesHasTransparency / kesSpotColors (2026-11-07, capability catalogue B-217) and a placed image's kesSpotChannels
			// (2026-11-08); read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPItemFacts::Get(data, script, propID, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPDocName:
		{
			// document.kesName (2026-11-07 - the demos' documents named after each demo): the name; set, an unsaved
			// document's, through kSetDocNameCmdBoss (IDocument.h: "Third Party Developers should use a command (such as
			// kSetDocNameCmdBoss)" - KCM named its copies so from 2026-09-15 to 2026-10-26). One undo step.
			const UIDRef docRef = ::GetUIDRef(script);
			InterfacePtr<IDocument> doc(docRef, UseDefaultIID());
			IDataBase* const db = docRef.GetDataBase();
			if (doc == nil || db == nil)
				return kFailure;
			if (!data->IsPropertyPut())
			{
				PMString name;
				doc->GetName(name);
				name.SetTranslatable(kFalse);
				ScriptData out;
				out.SetPMString(name);
				data->AppendReturnData(script, propID, out);
				return kSuccess;
			}
			std::string why;
			ScriptData given;
			PMString name;
			if (data->ExtractRequestData(propID, given) != kSuccess || given.GetPMString(name) != kSuccess || name.IsEmpty())
				why = "kesName is a name - words, not empty";
			else if (db->GetSysFile() != nil)
				why = "a saved document's name is its file's - save it under another name to rename it";
			else
			{
				InterfacePtr<ICommand> cmd(CmdUtils::CreateCommand(kSetDocNameCmdBoss));
				InterfacePtr<IStringData> named(cmd, IID_ISTRINGDATA);
				if (cmd == nil || named == nil)
					why = "InDesign's command that names a document could not be made";
				else
				{
					cmd->SetItemList(UIDList(docRef));
					name.SetTranslatable(kFalse);
					named->Set(name);
					if (CmdUtils::ProcessCommand(cmd) != kSuccess)
						why = "InDesign did not name the document";
				}
			}
			if (why.empty())
				return kSuccess;
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(kInvalidParameterError, &text);
			return kInvalidParameterError;
		}

		case p_KIDMCPUseCount:
		case p_KIDMCPWordCount:
		case p_KIDMCPTextCounts:
		{
			// paragraphStyle / characterStyle.kesUseCount (2026-11-07, UserVoice 39059389 - KIDMCPStyleUse): how many paragraphs or
			// characters of the document's text have the style; and document / story.kesWordCount / kesTextCounts (2026-11-07,
			// UserVoice 20357026 - KIDMCPWordCount): the Info panel's counts. Read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = (propID.Get() == p_KIDMCPUseCount) ? KIDMCPStyleUse::Get(data, script, propID, why)
																		 : KIDMCPWordCount::Get(data, script, propID, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPLayerComps:
		case p_KIDMCPLayerComp:
		{
			// image.kesLayerComps / kesLayerComp (2026-11-08, UserVoice 31341538 - KIDMCPLayerComps): a placed Photoshop file's
			// layer comps, and the one it shows. The list is read-only.
			std::string why;
			ErrorCode result = kFailure;
			if (propID.Get() == p_KIDMCPLayerComps)
			{
				if (data->IsPropertyPut())
				{
					Utils<IScriptErrorUtils> scriptErrorUtils;
					return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
				}
				result = KIDMCPLayerComps::GetComps(data, script, why);
			}
			else
				result = data->IsPropertyPut() ? KIDMCPLayerComps::SetApplied(data, script, why)
											   : KIDMCPLayerComps::GetApplied(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPMiniSaveInterval:
		case p_KIDMCPSelectedPathPoints:
		case p_KIDMCPPathPointSelected:
		{
			// document / app.kesMiniSaveInterval (2026-11-08 - KIDMCPMiniSave): how often the recovery data is written; and
			// app.kesSelectedPathPoints / pathPoint.kesSelected (KIDMCPPathPoints): the Direct Selection tool's points. All three
			// read and written; what cannot be done is thrown in words.
			std::string why;
			const ErrorCode result = (propID.Get() == p_KIDMCPMiniSaveInterval) ? KIDMCPMiniSave::Access(data, script, why)
								   : (propID.Get() == p_KIDMCPSelectedPathPoints) ? KIDMCPPathPoints::AccessSelectedPoints(data, script, why)
																					: KIDMCPPathPoints::AccessPointSelected(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPUsesTransparency:
		{
			// spread / page / pageItem.kesUsesTransparency (2026-11-08 - KIDMCPTransparency), read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPTransparency::Get(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPPlugIns:
		case p_KIDMCPPlugInsWithData:
		{
			// app.kesPlugIns / document.kesPlugInsWithData (2026-11-10 - KIDMCPPlugIns), read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			ScriptData out;
			if (propID.Get() == p_KIDMCPPlugIns)
				KIDMCPPlugIns::All(out);
			else
			{
				std::string why;
				if (!KIDMCPPlugIns::WithData(script, out, why))
				{
					PMString text;
					text.SetUTF8String(std::string("kes: ") + why);
					text.SetTranslatable(kFalse);
					ErrorUtils::PMSetGlobalErrorCode(kFailure, &text);
					return kFailure;
				}
			}
			data->AppendReturnData(script, propID, out);
			return kSuccess;
		}

		case p_KIDMCPPlugInList:
		{
			// app.kesPlugInList (2026-11-25 - KIDMCPPlugInManager: every plug-in, those left out at the next start too), read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			ScriptData out;
			KIDMCPPlugInManager::List(out);
			data->AppendReturnData(script, propID, out);
			return kSuccess;
		}

		case p_KIDMCPRecentFiles:
		{
			// app.kesRecentFiles (2026-12-11 - KIDMCPRecentFiles: the list behind File > Open Recent), read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			ScriptData out;
			KIDMCPRecentFiles::List(out);
			data->AppendReturnData(script, propID, out);
			return kSuccess;
		}

		case p_KIDMCPObjectCounts:
		{
			// document.kesObjectCounts (2026-11-21 - KIDMCPPlugIns: every object of its database, by class and owner), read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			ScriptData out;
			std::string why;
			if (!KIDMCPPlugIns::ObjectCounts(script, out, why))
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(kFailure, &text);
				return kFailure;
			}
			data->AppendReturnData(script, propID, out);
			return kSuccess;
		}

		case p_KIDMCPShapes:
		{
			// app.kesShapes (2026-11-12 - KIDMCPFormulaPath), read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			ScriptData out;
			KIDMCPFormulaPath::Shapes(out);
			data->AppendReturnData(script, propID, out);
			return kSuccess;
		}

		case p_KIDMCPWatchedCommands:
		case p_KIDMCPLastCommand:
		{
			// app.kesWatchedCommands / document.kesLastCommand (2026-11-09 - KIDMCPCommandEvents), read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			ScriptData out;
			if (propID.Get() == p_KIDMCPWatchedCommands)
				KIDMCPCommandEvents::Watched(out);
			else
				KIDMCPCommandEvents::LastCommand(data, script, out);
			data->AppendReturnData(script, propID, out);
			return kSuccess;
		}

		case p_KIDMCPEpubCoverAltText:
		case p_KIDMCPEpubPageBreakSource:
		case p_KIDMCPEpubPageBreakSourceText:
		{
			// document.kesEpubCoverAltText / kesEpubPageBreakSource / kesEpubPageBreakSourceText (2026-11-10 - KIDMCPEpubPrefs), read
			// and written; what is refused is thrown in words.
			std::string why;
			const ErrorCode result = KIDMCPEpubPrefs::Access(propID, data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPUseMasterGrid:
		case p_KIDMCPGridStartingPoint:
		{
			// page.kesUseMasterGrid / kesGridStartingPoint (2026-11-09 - KIDMCPLayoutGrid), read and written; what is refused is
			// thrown in words.
			std::string why;
			const ErrorCode result = KIDMCPLayoutGrid::Access(propID, data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPCharGlyphID:
		case p_KIDMCPActualFont:
		{
			// character.kesGlyphID / kesActualFont (2026-11-08 - KIDMCPCharacterGlyph), read-only: the glyph drawn and its font.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = (propID.Get() == p_KIDMCPCharGlyphID) ? KIDMCPCharacterGlyph::GetGlyphID(data, script, why)
																	   : KIDMCPCharacterGlyph::GetActualFont(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPRunInStyles:
		case p_KIDMCPOverrides:
		{
			// text / story.kesRunInStyles (2026-11-08 - KIDMCPRunInStyles), read-only: the runs a paragraph's nested, nested line
			// and GREP styles format; kesOverrides (KIDMCPOverrides): what of its formatting is its own. What cannot be read is
			// thrown in words.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = (propID.Get() == p_KIDMCPRunInStyles) ? KIDMCPRunInStyles::Get(data, script, why)
																		   : KIDMCPOverrides::Get(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPLabels:
		case p_KIDMCPSelectedPages:
		case p_KIDMCPSelectedLinks:
		{
			// The UserVoice Scripting category's asks (2026-11-05): object.kesLabels (KIDMCPLabels, read-only) and
			// document.kesSelectedPages (KIDMCPLayoutWindowsDom). What cannot be read is thrown in words. document.kesSelectedLinks
			// (2026-11-06) and kesSelectedPages (2026-11-10) are written too: links and pages selected in their panels.
			if (data->IsPropertyPut() && propID.Get() != p_KIDMCPSelectedLinks && propID.Get() != p_KIDMCPSelectedPages)
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = (propID.Get() == p_KIDMCPLabels) ? KIDMCPLabels::Get(data, script, why)
								   : (propID.Get() == p_KIDMCPSelectedLinks) ? KIDMCPLayoutWindowsDom::SelectedLinks(data, script, why)
																		   : KIDMCPLayoutWindowsDom::SelectedPages(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPActionShortcuts:
		case p_KIDMCPShortcutContexts:
		case p_KIDMCPAllShortcuts:
		case p_KIDMCPShortcutSets:
		case p_KIDMCPSplit:
		{
			// The Keyboard Shortcuts dialog's lists (2026-11-03 - KIDMCPShortcutsDom; read-only) and layoutWindow.kesSplit (read and
			// written - KIDMCPLayoutWindowsDom); what cannot be read or done is thrown in words.
			const bool split = (propID.Get() == p_KIDMCPSplit);
			if (!split && data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = split ? KIDMCPLayoutWindowsDom::AccessSplit(data, script, why)
										   : KIDMCPShortcutsDom::Get(propID, data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPLocked:
		{
			// story.kesLocked (2026-11-07, capability catalogue B-226 - KIDMCPStoryLock): read and written; what cannot be done is
			// thrown in words.
			std::string why;
			const ErrorCode result = KIDMCPStoryLock::Access(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPInk:
		{
			// text.kesInk (2026-11-12 - KIDMCPFormulaText): read-only; what cannot be read is thrown in words.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPFormulaText::Ink(propID, data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPAki:
		{
			// text.kesAki (2026-12-11 - KIDMCPAki): read-only; what cannot be read is thrown in words.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPAki::Read(propID, data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPVertical:
		{
			// story.kesVertical (2026-11-12 - KIDMCPStoryVertical): read and written; what cannot be done is thrown in words.
			std::string why;
			const ErrorCode result = KIDMCPStoryVertical::Access(data, script, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		case p_KIDMCPOutOfDate:
		case p_KIDMCPDestinationState:
		case p_KIDMCPUpdatedContents:
		{
			// crossReferenceSource.kesOutOfDate / kesDestinationState / kesUpdatedContents (2026-11-07, capability catalogue
			// B-208 - KIDMCPXRefState); read-only.
			if (data->IsPropertyPut())
			{
				Utils<IScriptErrorUtils> scriptErrorUtils;
				return scriptErrorUtils.Exists() ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID) : kFailure;
			}
			std::string why;
			const ErrorCode result = KIDMCPXRefState::Get(data, script, propID, why);
			if (result != kSuccess && !why.empty())
			{
				PMString text;
				text.SetUTF8String(std::string("kes: ") + why);
				text.SetTranslatable(kFalse);
				ErrorUtils::PMSetGlobalErrorCode(result, &text);
			}
			return result;
		}

		default:
			return CScriptProvider::AccessProperty(propID, data, script);
	}
}


/* AccessDefaultsSize
	app.kesDefaultsSize (2026-11-24), read only: the file's bytes now, as a real number (a whole number past 32 bits is no
	value ExtendScript takes). 0 while the file is not there.
*/
ErrorCode KIDMCPScriptProvider::AccessDefaultsSize(ScriptID propID, IScriptRequestData* data, IScript* script)
{
	if (!data->IsPropertyGet())
		return CScriptProvider::AccessProperty(propID, data, script);
	long long bytes = 0;
	if (!KIDMCPDefaultsSize::Bytes(bytes))
	{
		// (Built as every error text of this file is - SetUTF8String, never the constructor from a literal: a literal is taken
		//  for a string KEY, looked up in the tables, and a key may come back as something else.)
		PMString text;
		text.SetUTF8String(std::string("kes: the folder InDesign keeps its Defaults in was not found when InDesign started, so the file cannot be measured"));
		text.SetTranslatable(kFalse);
		ErrorUtils::PMSetGlobalErrorCode(kFailure, &text);
		return kFailure;
	}
	ScriptData outputData;
	outputData.SetPMReal(static_cast<PMReal>(static_cast<double>(bytes)));
	data->AppendReturnData(script, propID, outputData);
	return kSuccess;
}


/* AccessClipboardText
	app.kesClipboardText (2026-11-06). Read: the clipboard's text in full, "" when it holds none. Set: the text put on it.
*/
ErrorCode KIDMCPScriptProvider::AccessClipboardText(ScriptID propID, IScriptRequestData* data, IScript* script)
{
	std::string why;
	ErrorCode result = kSuccess;
	if (data->IsPropertyPut())
	{
		ScriptData value;
		PMString text;
		if (data->ExtractRequestData(propID, value) != kSuccess || value.GetPMString(text) != kSuccess)
		{
			why = "give the text to put on the clipboard, as a string";
			result = kInvalidParameterError;
		}
		else
		{
			text.SetTranslatable(kFalse);
			if (!KIDMCPClipboard::ScriptSetText(text.GetUTF8String(), why))
				result = kFailure;
		}
	}
	else if (data->IsPropertyGet())
	{
		std::string utf8;
		bool had = false;
		if (!KIDMCPClipboard::ScriptReadText(utf8, had, why))
			result = kFailure;
		else
		{
			PMString out;
			out.SetUTF8String(utf8);
			out.SetTranslatable(kFalse);
			ScriptData outputData;
			outputData.SetWideString(WideString(out));
			data->AppendReturnData(script, propID, outputData);
		}
	}
	else
		return CScriptProvider::AccessProperty(propID, data, script);
	if (result != kSuccess)
	{
		PMString text;
		text.SetUTF8String(std::string("kes: ") + why);
		text.SetTranslatable(kFalse);
		ErrorUtils::PMSetGlobalErrorCode(result, &text);
	}
	return result;
}



/* AccessUxpOut WAS HERE, AND WHAT IT SOLVED IS WORTH ONE PARAGRAPH BECAUSE THE PROBLEM CAN
   COME BACK. A UXP module has no completion value, so the runner handed back nothing and the only
   way out for a script's answer was to ASSIGN it to a DOM property of ours - which meant a slot,
   and then, once async existed, a token per run stamped into the assignment so that two runs in
   flight could not collect each other's answer. All of it - property, slot, token, and the second
   tool that drained the slot - was the cost of an engine that does not return values.

   ExtendScript does return them, on the call, so the whole apparatus came out on 2026-08-29. IF
   AN ENGINE THAT CANNOT RETURN A VALUE IS EVER CHOSEN AGAIN, this is the shape the answer took,
   and KIDMCPRunUxp.cpp at commit f35a9b6 has the working version of it.
*/

/* HandleMethod
*/
void KIDMCPScriptProvider::HandleMethodOnObjects(ScriptID methodID, IScriptRequestData* data, const ScriptList& scriptList)
{
	if (methodID.Get() == e_KIDMCPMove || methodID.Get() == e_KIDMCPDuplicate)
	{
		// row / column .kesMove / kesDuplicate (2026-11-07, capability catalogue B-221 - KIDMCPTableMove): ALL OF THEM IN ONE
		//  COMMAND - one by one, each later object would still name the place it had before the first one moved. It answers each
		//  object itself, and says what it refuses in words.
		KIDMCPTableMove::MoveList(methodID, data, scriptList);
		return;
	}
	// (story.remove() of an internal story was taken here 2026-11-06 to 2026-11-07 - taken out with the internal stories.)
	CScriptProvider::HandleMethodOnObjects(methodID, data, scriptList);
}

ErrorCode KIDMCPScriptProvider::HandleMethod(ScriptID methodID, IScriptRequestData* data, IScript* script)
{
	// Anything not ours goes to the base class, for the same reason AccessProperty does it: a
	// provider attached to the application object that refuses an unknown ID breaks scripting on
	// the application itself.
	if (methodID.Get() == e_KIDMCPOverride)
	{
		// pageItem.kesOverride(page) (2026-11-07, UserVoice 38904757 - KIDMCPMasterOverride); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPMasterOverride::Override(data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPMoveInto)
	{
		// pageItem.kesMoveInto(into) (2026-12-11 - KIDMCPMoveInto); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPMoveInto::MoveInto(data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPAddRecentFiles || methodID.Get() == e_KIDMCPRemoveRecentFiles)
	{
		// app.kesAddRecentFiles(files) / kesRemoveRecentFiles(files) (2026-12-11 - KIDMCPRecentFiles); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPAddRecentFiles) ? KIDMCPRecentFiles::Add(data, why) : KIDMCPRecentFiles::Remove(data, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPOffsetPath || methodID.Get() == e_KIDMCPOutlineStroke)
	{
		// pageItem.kesOffsetPath(offset[, joins][, miterLimit]) / kesOutlineStroke() (2026-11-08 - KIDMCPOffsetPath); what is
		// refused is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPOffsetPath) ? KIDMCPOffsetPath::Offset(data, script, why)
																		: KIDMCPOffsetPath::Outline(data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPExportTIFF || methodID.Get() == e_KIDMCPExportWebP)
	{
		// page / spread / pageItem .kesExportTIFF(to, [options], [colorSpace]) and .kesExportWebP(to, [options], [quality],
		// [lossless]) (2026-11-10 - KIDMCPImageExport). What is refused is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPImageExport::Export(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPResetWarningDialogs || methodID.Get() == e_KIDMCPIsWordCorrect || methodID.Get() == e_KIDMCPSpellingSuggestions
		|| methodID.Get() == e_KIDMCPSynonyms || methodID.Get() == e_KIDMCPAntonyms || methodID.Get() == e_KIDMCPHyphenate || methodID.Get() == e_KIDMCPInksAt
		|| methodID.Get() == e_KIDMCPPixelHash || methodID.Get() == e_KIDMCPPixelHashGrid)
	{
		// The capability catalogue's picks of 2026-11-07: app.kesResetWarningDialogs() (D-17 - KIDMCPDomGaps), a language's words
		// (B-249, B-250 - KIDMCPLanguageWords) and page.kesInksAt(point) (B-252 - KIDMCPInksAt). What is refused is thrown in words.
		std::string why;
		ErrorCode result = kFailure;
		if (methodID.Get() == e_KIDMCPResetWarningDialogs)
			result = KIDMCPDomGaps::ResetWarningDialogs(why);
		else if (methodID.Get() == e_KIDMCPInksAt)
			result = KIDMCPInksAt::At(data, script, why);
		else if (methodID.Get() == e_KIDMCPPixelHash || methodID.Get() == e_KIDMCPPixelHashGrid)
			result = KIDMCPPixelHash::Hash(methodID, data, script, why);
		else
			result = KIDMCPLanguageWords::Ask(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPExportSVG || methodID.Get() == e_KIDMCPSmoothPath)
	{
		// pageItem.kesExportSVG(to[, with][, flatten]) / kesSmoothPath(...) (2026-11-10 - KIDMCPSvgExport, KIDMCPSmoothPath); what is
		// refused is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPExportSVG) ? KIDMCPSvgExport::Export(methodID, data, script, why)
																		: KIDMCPSmoothPath::Smooth(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPTypeEach || methodID.Get() == e_KIDMCPColorsAt)
	{
		// text.kesTypeEach(characters, formula[, picture[, stretch]]) (KIDMCPFormulaText) / pageItem.kesColorsAt(places)
		// (KIDMCPPictureRaster) (2026-11-12); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPTypeEach) ? KIDMCPFormulaText::TypeEach(methodID, data, script, why)
																	  : KIDMCPPictureRaster::ColorsAt(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPStyleEach || methodID.Get() == e_KIDMCPColorFrom)
	{
		// text.kesStyleEach(formula) / kesColorFrom(picture[, shades]) (2026-11-12 - KIDMCPFormulaText); what is refused is
		// thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPStyleEach) ? KIDMCPFormulaText::StyleEach(methodID, data, script, why)
																		 : KIDMCPFormulaText::ColorFrom(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPRecordWebP || methodID.Get() == e_KIDMCPRecordEnd)
	{
		// x.kesRecordWebP(to...) / app.kesRecordEnd() (2026-11-12 - KIDMCPImageExport): an animated WebP of what kesShowNow
		// shows; what is refused is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPRecordWebP) ? KIDMCPImageExport::Record(methodID, data, script, why)
																		 : KIDMCPImageExport::RecordEnd(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPDots)
	{
		// pageItem.kesDots(places) (2026-11-12 - KIDMCPFormulaPath); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPFormulaPath::Dots(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPTaper)
	{
		// pageItem.kesTaper(formula[, of]) (2026-11-12 - KIDMCPFormulaPath); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPFormulaPath::Taper(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPWarp)
	{
		// pageItem.kesWarp(formula[, of]) (2026-11-12 - KIDMCPFormulaPath); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPFormulaPath::Warp(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPMorph || methodID.Get() == e_KIDMCPWorkOut || methodID.Get() == e_KIDMCPRoundPath || methodID.Get() == e_KIDMCPTurn
		|| methodID.Get() == e_KIDMCPSolid)
	{
		// pageItem.kesMorph(from, to, amount) / kesRoundPath(radius[, of]) / app.kesWorkOut(formula[, count]) (2026-11-12 -
		// KIDMCPFormulaPath), pageItem.kesTurn(angles[, zoom[, of[, distance]]]) and group.kesSolid(of, thickness, angles[, zoom[,
		// distance[, sides[, light[, tints]]]]]) (2026-11-16); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPMorph) ? KIDMCPFormulaPath::Morph(methodID, data, script, why)
								 : (methodID.Get() == e_KIDMCPRoundPath) ? KIDMCPFormulaPath::RoundPath(methodID, data, script, why)
								 : (methodID.Get() == e_KIDMCPTurn) ? KIDMCPFormulaPath::Turn(methodID, data, script, why)
								 : (methodID.Get() == e_KIDMCPSolid) ? KIDMCPFormulaPath::Solid(methodID, data, script, why)
																	  : KIDMCPFormulaPath::WorkOut(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPPlaceSvg || methodID.Get() == e_KIDMCPConvertSvg)
	{
		// page.kesPlaceSVG(source[, origin]) and svg.kesConvertToPaths() (2026-11-16 - KIDMCPSvgPlace): an SVG made InDesign's
		// own paths; what is refused is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPPlaceSvg) ? KIDMCPSvgPlace::Place(methodID, data, script, why)
																	  : KIDMCPSvgPlace::Convert(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPPlot || methodID.Get() == e_KIDMCPShape || methodID.Get() == e_KIDMCPDrawPart
		|| methodID.Get() == e_KIDMCPPointsAlong || methodID.Get() == e_KIDMCPShowNow)
	{
		// pageItem.kesPlot(formula...) / kesShape(name...) / kesDrawPart(from, to...) / kesPointsAlong(count) and
		// app.kesShowNow([milliseconds]) (2026-11-12 - KIDMCPFormulaPath); what is refused is thrown in words.
		std::string why;
		ErrorCode result = kFailure;
		if (methodID.Get() == e_KIDMCPDrawPart)
			result = KIDMCPFormulaPath::DrawPart(methodID, data, script, why);
		else if (methodID.Get() == e_KIDMCPPointsAlong)
			result = KIDMCPFormulaPath::PointsAlong(methodID, data, script, why);
		else if (methodID.Get() == e_KIDMCPShowNow)
			result = KIDMCPFormulaPath::ShowNow(methodID, data, script, why);
		else
			result = KIDMCPFormulaPath::Plot(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPPutEach || methodID.Get() == e_KIDMCPFall)
	{
		// app.kesPutEach(items, places) / app.kesFall(items, formula, seconds) (2026-11-15 - KIDMCPPutItems); what is refused
		// is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPPutEach) ? KIDMCPPutItems::PutEach(methodID, data, script, why)
								 : KIDMCPPutItems::Fall(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPUnicodeName || methodID.Get() == e_KIDMCPGuessEncoding)
	{
		// app.kesUnicodeName(character) / kesGuessEncoding(file) (2026-11-10 - KIDMCPUnicode); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPUnicodeName) ? KIDMCPUnicode::Name(methodID, data, script, why)
																		  : KIDMCPUnicode::GuessEncoding(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPListObjects)
	{
		// document.kesListObjects([kind][, includeDeleted]) (2026-11-21 - KIDMCPPlugIns: the database's objects one by one, ids
		// only); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPPlugIns::ListObjects(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPPlugInDetails)
	{
		// app.kesPlugInDetails(name) (2026-11-25 - KIDMCPPlugInManager): a name no plug-in has is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPPlugInManager::Details(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPQuery || methodID.Get() == e_KIDMCPIndexTable || methodID.Get() == e_KIDMCPXPath)
	{
		// document.kesQuery(sql[, parameters]) / kesIndexTable(table[, objects][, columns]) (2026-11-17 - KIDMCPIndex: the
		// document's numbers as SQL tables) / kesXPath(expression) (2026-12-09 - its tables asked in XPath, as the tool xpath
		// does); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPQuery)		? KIDMCPIndexDom::Query(methodID, data, script, why)
							   : (methodID.Get() == e_KIDMCPIndexTable) ? KIDMCPIndexDom::IndexTable(methodID, data, script, why)
																		: KIDMCPIndexDom::XPath(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPWatchCommand || methodID.Get() == e_KIDMCPUnwatchCommand)
	{
		// app.kesWatchCommand(names) / kesUnwatchCommand(names) (2026-11-09 - KIDMCPCommandEvents); what is refused is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPCommandEvents::Watch(data, methodID.Get() == e_KIDMCPWatchCommand, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPIdmlValue || methodID.Get() == e_KIDMCPSetIdmlValue)
	{
		// app.kesIdmlValue(object, name) / kesSetIdmlValue(object, name, value) (2026-11-09 - KIDMCPIdmlValue): a value by its
		// IDML name through InDesign's own IDML export / import DOM; what cannot be read or written is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPIdmlValue) ? KIDMCPIdmlValue::Get(data, script, why)
																		 : KIDMCPIdmlValue::Set(data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPContains || methodID.Get() == e_KIDMCPOverlaps)
	{
		// pageItem.kesContains(point[, part]) / kesOverlaps(other) (2026-11-06) - KIDMCPGeometry; what
		// cannot be answered is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPContains) ? KIDMCPGeometry::Contains(data, script, why)
																	  : KIDMCPGeometry::Overlaps(data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}


	if (methodID.Get() == e_KIDMCPClearRuby)
		return this->ClearRuby(data, script);

	if (methodID.Get() == e_KIDMCPInsertGlyph)
		return this->InsertGlyph(data, script);

	if (methodID.Get() == e_KIDMCPAddContent)
		return this->AddContent(data, script);

	if (methodID.Get() == e_KIDMCPTrial)
		return this->Trial(data, script);

	if (methodID.Get() == e_KIDMCPItemAt || methodID.Get() == e_KIDMCPStyleForShortcut)
	{
		// layoutWindow.kesItemAt(point[, locked]) and document.kesStyleForShortcut(shortcut) (2026-11-03 - KIDMCPDomGaps::ItemAt,
		// StyleForShortcut); what they cannot take is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPItemAt) ? KIDMCPDomGaps::ItemAt(data, script, why)
																	: KIDMCPDomGaps::StyleForShortcut(data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPPin || methodID.Get() == e_KIDMCPPinned || methodID.Get() == e_KIDMCPUnpin
		|| methodID.Get() == e_KIDMCPKeep || methodID.Get() == e_KIDMCPPutBack || methodID.Get() == e_KIDMCPDropKept)
	{
		// The tools' pins and copies as the DOM (2026-11-03 - KIDMCPDomGaps::ToolInDom); what it cannot take is thrown in words.
		std::string why;
		const ErrorCode result = KIDMCPDomGaps::ToolInDom(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPFindMissingGlyphs)
	{
		// story / document / text .kesFindMissingGlyphs([layers][, pasteboard][, nonprinting]) (2026-11-04 - KIDMCPMissingGlyphs::Call).
		std::string why;
		const ErrorCode result = KIDMCPMissingGlyphs::Call(data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPAddShortcut || methodID.Get() == e_KIDMCPRemoveShortcut || methodID.Get() == e_KIDMCPActionIDForShortcut
		|| methodID.Get() == e_KIDMCPNewShortcutSet || methodID.Get() == e_KIDMCPDeleteShortcutSet || methodID.Get() == e_KIDMCPLayoutWindow)
	{
		// The Keyboard Shortcuts dialog's Assign, Remove, Currently Assigned to, New Set and Delete Set (2026-11-03 -
		// KIDMCPShortcutsDom) and document.kesLayoutWindow(n) (KIDMCPLayoutWindowsDom); what cannot be done is thrown in words.
		std::string why;
		const ErrorCode result = (methodID.Get() == e_KIDMCPLayoutWindow) ? KIDMCPLayoutWindowsDom::LayoutWindowInOrder(data, script, why)
																		 : KIDMCPShortcutsDom::Call(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPKeyDown)
	{
		// app.kesKeyDown(key) - held now (KIDMCPDomGaps::KeyDown); a name that names no key is thrown in words.
		bool down = false;
		std::string why;
		const ErrorCode result = KIDMCPDomGaps::KeyDown(data, down, why);
		if (result != kSuccess)
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
			return result;
		}
		ScriptData out;
		out.SetBoolean(down ? kTrue : kFalse);
		data->AppendReturnData(script, methodID, out);
		return kSuccess;
	}

	if (methodID.Get() == e_KIDMCPSendSelection)
	{
		// app.kesSendSelection() (2026-11-06): the selection's queued messages sent now, so a panel read in this same script
		//  follows the selection it made (the Links panel did not till the call ended - suite linkspanel). The UI half does it
		//  (IKIDMCPUiReader::SendSelection): it is the panels' side, and the model half must not drive the UI.
		InterfacePtr<IKIDMCPUiReader> ui(GetExecutionContextSession(), UseDefaultIID());
		std::string why;
		if (ui == nil || !ui->SendSelection(why))
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + (ui == nil
				? std::string("the UI half (KohakuInDesignMCPUI) is not loaded - there are no panels to send the selection to")
				: why));
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(kFailure, &text);
			return kFailure;
		}
		return kSuccess;
	}

	if (methodID.Get() == e_KIDMCPPDFPageCount || methodID.Get() == e_KIDMCPInflate || methodID.Get() == e_KIDMCPPDFPageBoxes
		|| methodID.Get() == e_KIDMCPPDFSourcePages)
	{
		// app.kesPDFPageCount(file) / kesPDFPageBoxes(file, page) / kesPDFSourcePages(file) / kesInflate(file, to[, at][, length])
		// (2026-11-12 - KIDMCPPdfDom: the file's own bytes, read with no importer and no document); what is refused is thrown in words.
		std::string why;
		ErrorCode result;
		if (methodID.Get() == e_KIDMCPPDFPageCount)
			result = KIDMCPPdfDom::PageCount(methodID, data, script, why);
		else if (methodID.Get() == e_KIDMCPPDFPageBoxes)
			result = KIDMCPPdfDom::PageBoxes(methodID, data, script, why);
		else if (methodID.Get() == e_KIDMCPPDFSourcePages)
			result = KIDMCPPdfDom::SourcePages(methodID, data, script, why);
		else
			result = KIDMCPPdfDom::Inflate(methodID, data, script, why);
		if (result != kSuccess && !why.empty())
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPOverlappingItems || methodID.Get() == e_KIDMCPNearestItems || methodID.Get() == e_KIDMCPItemsLeaving
		|| methodID.Get() == e_KIDMCPDuplicateItems)
	{
		// Where page items stand, asked of many at once (2026-11-28 - KIDMCPSpatial); what is refused is thrown in words.
		std::string why;
		ErrorCode result;
		if (methodID.Get() == e_KIDMCPOverlappingItems)
			result = KIDMCPSpatial::OverlappingItems(methodID, data, script, why);
		else if (methodID.Get() == e_KIDMCPNearestItems)
			result = KIDMCPSpatial::NearestItems(methodID, data, script, why);
		else if (methodID.Get() == e_KIDMCPItemsLeaving)
			result = KIDMCPSpatial::ItemsLeaving(methodID, data, script, why);
		else
			result = KIDMCPSpatial::DuplicateItems(methodID, data, script, why);
		if (result != kSuccess)
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + (why.empty() ? std::string("it could not be asked") : why));
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}

	if (methodID.Get() == e_KIDMCPWithViewsHeld)
	{
		// app.kesWithViewsHeld(job, undoName) (2026-11-28): the layout windows told not to draw while the job runs, put back
		//  where they were looking and drawn once after it (2026-12-02). The UI half holds them (IKIDMCPUiReader::HoldLayoutViews
		//  - windows are its side); the job runs here, as one undo step, in the engine of the script that called
		//  (KIDMCPTrial::RunPlain).
		ScriptData job;
		ErrorCode result = data->ExtractRequestData(p_KIDMCPJob, job);
		if (result != kSuccess)
		{
			Utils<IScriptErrorUtils> scriptErrorUtils;
			return scriptErrorUtils.Exists() ? scriptErrorUtils->SetMissingRequiredParameterErrorData(data, p_KIDMCPJob) : result;
		}
		// (2026-12-02) the one undo step the function's changes make, named as app.doScript's (InDesign's own parameter, as
		//  kmcpDoPython takes it); "Script" as there when none is given.
		ScriptData nameData;
		PMString undoName;
		if (data->ExtractRequestData(p_UndoName, nameData) == kSuccess && !nameData.IsEmpty())
			(void)nameData.GetPMString(undoName);
		if (undoName.IsEmpty())
			undoName = PMString("Script");
		undoName.SetTranslatable(kFalse);
		InterfacePtr<IKIDMCPUiReader> ui(GetExecutionContextSession(), UseDefaultIID());
		std::string why;
		ScriptData value;
		if (ui == nil)
		{
			why = "the UI half (KohakuInDesignMCPUI) is not loaded - there are no windows to hold";
			result = kFailure;
		}
		else
		{
			// Let go whatever happens: an exception out of the job's run is caught by the crossing, past this scope. LET GO =
			//  PUT BACK (2026-12-02): each layout window open now is shown again where it was looking (HoldLayoutViews says how).
			struct Held
			{
				IKIDMCPUiReader* const fUi;
				explicit Held(IKIDMCPUiReader* ui) : fUi(ui) { fUi->HoldLayoutViews(true); }
				~Held() { fUi->HoldLayoutViews(false); }
			};
			const Held held(ui);
			result = KIDMCPTrial::RunPlain(data, job, undoName, value, why);
		}
		if (result != kSuccess)
		{
			PMString text;
			text.SetUTF8String(std::string("kes: ") + (why.empty() ? std::string("the function could not be run") : why));
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
			return result;
		}
		data->AppendReturnData(script, methodID, value);
		return kSuccess;
	}

	return CScriptProvider::HandleMethod(methodID, data, script);
}




/* Trial
   app.kesTrial(job) - the job run and its step thrown away (KIDMCPTrial::RunForScript). The job's value is the answer;
   what went wrong is thrown, in words, with the code (the way a refused QR write is said - AccessDomGap).
*/
ErrorCode KIDMCPScriptProvider::Trial(IScriptRequestData* data, IScript* script)
{
	ScriptData job;
	ErrorCode result = data->ExtractRequestData(p_KIDMCPJob, job);
	if (result != kSuccess)
	{
		Utils<IScriptErrorUtils> scriptErrorUtils;
		return scriptErrorUtils.Exists() ? scriptErrorUtils->SetMissingRequiredParameterErrorData(data, p_KIDMCPJob) : result;
	}
	ScriptData value;
	std::string why;
	result = KIDMCPTrial::RunForScript(data, job, value, why);
	if (result != kSuccess)
	{
		PMString text;
		text.SetUTF8String(std::string("kes: ") + (why.empty() ? std::string("the trial failed") : why));
		text.SetTranslatable(kFalse);
		ErrorUtils::PMSetGlobalErrorCode(result, &text);
		return result;
	}
	data->AppendReturnData(script, e_KIDMCPTrial, value);
	return kSuccess;
}






/* ClearRuby
   text.kesClearRuby() - the thirty ruby attributes off this text object's range (KIDMCPRuby::ClearRuby - the
   ruby tool's own clearing, ClearOverridesCmd). The object's text and range are the official pair basicme reads
   (BscMEScriptProvider.cpp: ITextScriptUtils::QueryTextModel / GetScriptTextRange). Success and refusal both come
   back as the text, as app.kesTaskStart's do.
*/
ErrorCode KIDMCPScriptProvider::ClearRuby(IScriptRequestData* data, IScript* script)
{
	std::string out;
	Utils<ITextScriptUtils> textScripts;
	InterfacePtr<ITextModel> model(textScripts.Exists() ? textScripts->QueryTextModel(script) : nil);
	if (model == nil)
		out = "nothing cleared: this object is not text (call it on text - app.selection[0] when text is selected, or a character, word, line or paragraph)";
	else
	{
		const RangeData range = textScripts->GetScriptTextRange(script);
		const TextIndex at = range.Start(nil);
		const int32 len = range.Length();
		if (len <= 0)
			out = "nothing cleared: the range is empty (an insertion point)";
		else if (KIDMCPRuby::ClearRuby(model, at, len) != kSuccess)
			out = "not cleared: InDesign refused to remove the ruby attributes (nothing was changed)";
		else
		{
			std::ostringstream o;
			o << "cleared every ruby attribute from " << len << " character(s)";
			out = o.str();
		}
	}

	PMString text;
	text.SetUTF8String(out);
	text.SetTranslatable(kFalse);
	ScriptData outputData;
	outputData.SetWideString(WideString(text));
	data->AppendReturnData(script, e_KIDMCPClearRuby, outputData);
	return kSuccess;
}


/* InsertGlyph
   text.kesInsertGlyph(glyph) - the official snippet's OPTION 5 (SnpInsertGlyph.cpp), the last resort it falls to for a glyph with
   no character of its own, as the Glyphs panel puts one in: the place holder put in - kTextChar_SpecialGlyph (U+FFFD) for a Roman
   font, kTextChar_NonRomanSpecialGlyph (U+001A) for another - the OpenType feature list cleared on it ("so that the composer doesn't
   get confused", the snippet's words) and kTextAttrSpecialGlyphBoss applied, naming the glyph by its ID and, when the font has
   names, by its name. One command sequence, so one undo step; a command that fails rolls all of it back.
   WHY A METHOD (2026-11-02, KCM's M9 round): changeGlyph cannot make such a glyph - Minion Pro's glyph 277 came in as the
    character fi and the rest were refused as an invalid glyph substitution - and a bare U+FFFD put in through the DOM is dropped.
    KCM's test material for special glyphs was written in C++.
*/
ErrorCode KIDMCPScriptProvider::InsertGlyph(IScriptRequestData* data, IScript* script)
{
	std::string out;
	do
	{
		ScriptData argument;
		int32 glyph = -1;
		if (data->ExtractRequestData(p_KIDMCPGlyphID, argument) != kSuccess || argument.GetInt32(&glyph) != kSuccess || glyph < 0)
		{
			out = "nothing put in: give the glyph's ID, a whole number from 0";
			break;
		}
		Utils<ITextScriptUtils> textScripts;
		InterfacePtr<ITextModel> model(textScripts.Exists() ? textScripts->QueryTextModel(script) : nil);
		if (model == nil)
		{
			out = "nothing put in: this object is not text (an insertion point, a character, a word, a paragraph ...)";
			break;
		}
		// LOCKED TEXT IS REFUSED (2026-11-07): the glyph's insert went through story.kesLocked (measured).
		if (KIDMCPStoryLock::Held(::GetUIDRef(model)))
		{
			out = std::string("nothing put in: ") + KIDMCPStoryLock::HeldWords();
			break;
		}
		const RangeData range = textScripts->GetScriptTextRange(script);
		const TextIndex at = range.Start(nil);

		// The font the composer draws with there - the one the glyph ID is of.
		InterfacePtr<IPMFont> font;
		{
			InterfacePtr<IComposeScanner> scanner(model, UseDefaultIID());
			IDrawingStyle* style = nil;
			if (scanner != nil)
			{
				TextIterator place = scanner->QueryDataAt(at, &style, nil);
				if (style != nil)
				{
					font.reset(style->QueryFont());
					style->Release();		// QueryDataAt hands it AddRef'd (SnpInsertGlyph.cpp)
				}
			}
		}
		if (font == nil)
		{
			out = "nothing put in: the font applied there could not be read";
			break;
		}
		PMString fontName;
		fontName.SetTranslatable(kFalse);
		font->AppendFontName(fontName);
		const int32 glyphs = font->GetNumGlyphs();
		if (glyph >= glyphs)
		{
			std::ostringstream o;
			o << "nothing put in: " << fontName.GetUTF8String() << " has glyphs 0 to " << (glyphs - 1) << ", and " << glyph << " is past them";
			out = o.str();
			break;
		}

		const bool roman = (font->GetWritingScript() == 0);
		boost::shared_ptr<WideString> holder(new WideString);
		holder->Append(UTF32TextChar(roman ? kTextChar_SpecialGlyph : kTextChar_NonRomanSpecialGlyph));

		InterfacePtr<ITextAttrSpecialGlyph> attr(::CreateObject2<ITextAttrSpecialGlyph>(kTextAttrSpecialGlyphBoss));
		if (attr == nil)
		{
			out = "nothing put in: the special glyph attribute could not be made";
			break;
		}
		attr->Set(nil);
		attr->SetGlyphID(static_cast<Text::GlyphID>(glyph));
		std::string glyphName;
		if (font->GetNumGlyphNames() > 0)
		{
			glyphName = font->GetGlyphName(static_cast<Text::GlyphID>(glyph));
			if (!glyphName.empty())
				attr->Set(glyphName.c_str());
		}

		ErrorCode status = kFailure;
		const int32 kNotRead = -2;
		int32 readBack = kNotRead;		// the glyph the character holds after the commands, when they all succeeded
		{
			CmdUtils::SequencePtr sequence;
			PMString stepName("Insert Glyph");
			stepName.SetTranslatable(kFalse);
			sequence->SetName(stepName);
			InterfacePtr<ITextModelCmds> modelCmds(model, UseDefaultIID());
			InterfacePtr<ICommand> insertCmd(modelCmds != nil ? modelCmds->InsertCmd(at, holder) : nil);
			status = (insertCmd != nil) ? CmdUtils::ProcessCommand(insertCmd) : kFailure;
			if (status == kSuccess)
			{
				InterfacePtr<ICommand> clearCmd(Utils<ITextAttrUtils>()->BuildClearTextAttrCmd(model, at, 1, kTextAttrOTFeatureListBoss,
																							   kCharAttrStrandBoss));
				status = (clearCmd != nil) ? CmdUtils::ProcessCommand(clearCmd) : kFailure;
			}
			if (status == kSuccess)
			{
				InterfacePtr<ICommand> attrCmd(Utils<ITextAttrUtils>()->BuildApplyTextAttrCmd(model, at, 1, attr, kCharAttrStrandBoss));
				// MISSING GLYPH PROTECTION OFF FOR THIS ONE COMMAND (2026-11-02): the apply carries IFontLockingData at
				//  kAllowFontLockingWithOverride, and with Preferences' "protect when changing fonts" on (the default) it judged the
				//  placeholder - a U+001A, no glyph of its own in a Japanese font - missing: it put up the alert that missing glyph
				//  protection is on, left the glyph at 0 and still returned kSuccess (measured with a probe:
				//  Kozuka Mincho glyph 100 went in at kTurnOffFontLocking, no alert; U+FFFD in Minion Pro was
				//  never stopped). The glyph is one the font has - checked above - so this is the per-command form of the Ctrl+Alt
				//  override the alert offers a person. The person's preferences are not touched.
				InterfacePtr<IFontLockingData> locking(attrCmd, UseDefaultIID());
				if (locking != nil)
					locking->SetFontLockingLevel(IFontLockingData::kTurnOffFontLocking);
				status = (attrCmd != nil) ? CmdUtils::ProcessCommand(attrCmd) : kFailure;
			}
			// WHAT IS THERE, NOT WHAT THE COMMANDS SAID: a refusal that returns kSuccess answered "put in" over a glyph 0 once. The
			//  character is read back, and anything but the glyph asked for rolls the whole of it back.
			if (status == kSuccess)
			{
				InterfacePtr<IComposeScanner> scanner(model, UseDefaultIID());
				InterfacePtr<const IAttrReport> report(scanner != nil ? scanner->QueryAttributeAt(at, at + 1, kTextAttrSpecialGlyphBoss) : nil);
				InterfacePtr<const ITextAttrSpecialGlyph> placed(report, UseDefaultIID());
				readBack = (placed != nil) ? static_cast<int32>(placed->GetGlyphID()) : -1;
				if (readBack != glyph)
					status = kFailure;
			}
			// A failure the commands did not set as the global error would let the sequence commit half of it: set, so it rolls back.
			if (status != kSuccess && ErrorUtils::PMGetGlobalErrorCode() == kSuccess)
				ErrorUtils::PMSetGlobalErrorCode(status);
		}
		if (status != kSuccess)
		{
			ErrorUtils::PMSetGlobalErrorCode(kSuccess);		// rolled back; the script hears it as the answer
			if (readBack != kNotRead)
			{
				std::ostringstream o;
				o << "nothing put in: the commands ran, but the character held ";
				if (readBack >= 0)
					o << "glyph " << readBack;
				else
					o << "no special glyph";
				o << " after them, not glyph " << glyph << " - InDesign kept it from taking, and all of it was rolled back";
				out = o.str();
			}
			else
				out = "nothing put in: InDesign refused the commands, and what they began was rolled back";
			break;
		}
		std::ostringstream o;
		o << "put in glyph " << glyph << (glyphName.empty() ? std::string() : " (" + glyphName + ")") << " of " << fontName.GetUTF8String()
		  << " at index " << at << " - a " << (roman ? "U+FFFD" : "U+001A") << " that draws it; one undo step, \"Insert Glyph\"";
		out = o.str();
	} while (false);

	// NOTHING PUT IN IS THROWN (2026-11-03, the DOM dogfood): a glyph ID past the font's last came back as the value "nothing put
	//  in: ...", and a script putting glyphs in a loop went on as if it had been - kmcpMark, kesTrial and the QR setters refuse
	//  by throwing, and that is how a script hears a refusal. What was put in is still the answer.
	const std::string refused = "nothing put in";
	if (out.compare(0, refused.size(), refused) == 0)
	{
		const bool asked = (out.find("give the glyph's ID") != std::string::npos || out.find("is past them") != std::string::npos
							|| out.find("is not text") != std::string::npos);
		PMString why;
		why.SetUTF8String("kes: " + out);
		why.SetTranslatable(kFalse);
		const bool locked = (out.find(KIDMCPStoryLock::HeldWords()) != std::string::npos);
		const ErrorCode code = locked ? kObjectIsLockedError : (asked ? kInvalidParameterError : kFailure);
		ErrorUtils::PMSetGlobalErrorCode(code, &why);
		return code;
	}

	PMString text;
	text.SetUTF8String(out);
	text.SetTranslatable(kFalse);
	ScriptData outputData;
	outputData.SetWideString(WideString(text));
	data->AppendReturnData(script, e_KIDMCPInsertGlyph, outputData);
	return kSuccess;
}


/* AccessRuby
   character.kesRubyOn / character.kesRubyBase - READ ONLY. The character's place is its own range's start
   (ITextScriptUtils, as ClearRuby reads it); the answer is KIDMCPRuby::RubyAt's - a ruby a reader would see, not
   rubyFlag (which InDesign sets on a footnote marker by itself).
*/
ErrorCode KIDMCPScriptProvider::AccessRuby(ScriptID propID, IScriptRequestData* data, IScript* script)
{
	// Read-only. The .fr says kReadOnly, so the engine refuses an assignment before it ever
	// reaches here; this is the backstop, and it refuses the way the base class refuses writes to
	// the read-only properties IT owns (CScriptProvider.cpp:369 and four more) rather than with a
	// bare kFailure, which says nothing and raises an assert (vol1-11:456).
	// GUARDED: THE ARROW, NOT THE RESULT. Utils<T>::operator-> hands fFace back unchecked
	//  (Utils.h:95); Exists() is the SDK's test (Utils.h:107). Full reasoning in KIDMCPVerify.cpp.
	//  HERE THE FALLBACK IS THE BARE kFailure THE COMMENT ABOVE ARGUES AGAINST, and that is the
	//   right trade for this one case: without the facade there is no way to set a message at all,
	//   and refusing the write badly still beats crashing on the arrow.
	//  (This reasoning stood on app.kmcpLastAlert until that property was retired on 2026-10-11.)
	if (data->IsPropertyPut())
	{
		Utils<IScriptErrorUtils> scriptErrorUtils;
		return scriptErrorUtils.Exists()
			   ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID)
			   : kFailure;
	}
	if (!data->IsPropertyGet())
		return CScriptProvider::AccessProperty(propID, data, script);

	bool visible = false;
	std::string base;
	Utils<ITextScriptUtils> textScripts;
	InterfacePtr<ITextModel> model(textScripts.Exists() ? textScripts->QueryTextModel(script) : nil);
	if (model != nil)
	{
		const RangeData range = textScripts->GetScriptTextRange(script);
		visible = KIDMCPRuby::RubyAt(model, range.Start(nil), base);
	}

	ScriptData outputData;
	if (propID.Get() == p_KIDMCPRubyOn)
		outputData.SetBoolean(visible ? kTrue : kFalse);
	else
	{
		PMString text;
		text.SetUTF8String(visible ? base : std::string());
		text.SetTranslatable(kFalse);
		outputData.SetWideString(WideString(text));
	}
	data->AppendReturnData(script, propID, outputData);
	return kSuccess;
}


/* AccessTableWhere
   cell.kesParentPage / kesParentTextFrame, and the same on a row - READ ONLY (KIDMCPTableWhere.h says how it is found).
   Nowhere is null, as InDesign's own parentPage answers for an item on the pasteboard - the shape basicshape returns its
   parentStory in (BscShpScriptProvider.cpp, AccessParentStory: ScriptData of a nil IScript).
*/
ErrorCode KIDMCPScriptProvider::AccessTableWhere(ScriptID propID, IScriptRequestData* data, IScript* script)
{
	// Read-only: refused as AccessRuby refuses (its comment says why not a bare kFailure).
	if (data->IsPropertyPut())
	{
		Utils<IScriptErrorUtils> scriptErrorUtils;
		return scriptErrorUtils.Exists()
			   ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID)
			   : kFailure;
	}
	if (!data->IsPropertyGet())
		return CScriptProvider::AccessProperty(propID, data, script);

	UIDRef frame, page;
	KIDMCPTableWhere::Locate(script, frame, page);
	const UIDRef& which = (propID.Get() == p_KIDMCPParentPage) ? page : frame;
	if (which.GetDataBase() != nil && which.GetUID() != kInvalidUID)
	{
		InterfacePtr<IScript> answer(which, UseDefaultIID());
		data->AppendReturnData(script, propID, ScriptData(answer));
	}
	else
		data->AppendReturnData(script, propID, ScriptData((IScript*) nil));
	return kSuccess;
}


/* AccessDomGap
   Read; written only where named below (a QR code's, a view's, the Book panel's and a panel's column), the rest refused as
   AccessRuby refuses; a property KIDMCPDomGaps does not answer goes to the base class.
*/
ErrorCode KIDMCPScriptProvider::AccessDomGap(ScriptID propID, IScriptRequestData* data, IScript* script)
{
	// A QR CODE'S CONTENTS AND COLOUR ARE WRITTEN TOO (2026-11-02 - hard to get wrong): made again in its frame
	//  with the same kind (KIDMCPDomGaps::PutQR). A value it cannot take is refused as an invalid value of that property - the
	//  standard message; what it takes is in the property's help text.
	// AND WHERE A LAYOUT WINDOW'S VIEW LOOKS (2026-11-03, layoutWindow.kesViewCenter / kesViewOrigin - KIDMCPDomGaps::PutView).
	// AND THE BOOK PANEL'S FRONT TAB AND CHAPTERS, A PANEL'S COLUMN IN ICONS (2026-11-10 - KIDMCPDomGaps::PutPanels).
	// AND A PANEL'S CLOSE BOX AND ITS BOX ON SCREEN (2026-12-08 - the same).
	const bool viewPut = (propID.Get() == p_KIDMCPViewCenter || propID.Get() == p_KIDMCPViewOrigin);
	const bool panelPut = (propID.Get() == p_KIDMCPFrontBook || propID.Get() == p_KIDMCPSelectedBookContents || propID.Get() == p_KIDMCPIconic
						   || propID.Get() == p_KIDMCPClosed || propID.Get() == p_KIDMCPScreenBounds);
	if (data->IsPropertyPut() && (propID.Get() == p_KIDMCPQRCodeContents || propID.Get() == p_KIDMCPQRCodeColor || viewPut || panelPut))
	{
		ScriptData value;
		ErrorCode result = data->ExtractRequestData(propID, value);
		if (result != kSuccess)
			return result;
		std::string why;
		result = viewPut ? KIDMCPDomGaps::PutView(propID, value, script, why)
			   : panelPut ? KIDMCPDomGaps::PutPanels(propID, value, data, script, why)
						  : KIDMCPDomGaps::PutQR(propID, value, script, why);
		if (result != kSuccess && !why.empty())
		{
			// THE REASON IN WORDS (2026-11-02, measured): IScriptErrorUtils' invalid-value message named the value - "expected
			//  Swatch or String, received 'Black'" for a frame with no QR code, "expected Array of Strings" for one string too
			//  many - which sends a reader to the wrong place. The global error with its string is tried instead.
			PMString text;
			text.SetUTF8String(std::string("kes: ") + why);
			text.SetTranslatable(kFalse);
			ErrorUtils::PMSetGlobalErrorCode(result, &text);
		}
		return result;
	}
	if (data->IsPropertyPut())
	{
		Utils<IScriptErrorUtils> scriptErrorUtils;
		return scriptErrorUtils.Exists()
			   ? scriptErrorUtils->SetReadOnlyPropertyErrorData(data, propID)
			   : kFailure;
	}
	ScriptData out;
	if (!data->IsPropertyGet() || !KIDMCPDomGaps::Get(propID, script, out, data))
		return CScriptProvider::AccessProperty(propID, data, script);
	data->AppendReturnData(script, propID, out);
	return kSuccess;
}


/* AddContent
   The answer is a sentence, as kesInsertGlyph's is: what was added and what the assignment holds then, or why nothing was.
*/
ErrorCode KIDMCPScriptProvider::AddContent(IScriptRequestData* data, IScript* script)
{
	std::string said;
	const ErrorCode result = KIDMCPDomGaps::AddContent(data, script, said);
	PMString text;
	text.SetUTF8String(said);
	text.SetTranslatable(kFalse);
	ScriptData out;
	out.SetWideString(WideString(text));
	data->AppendReturnData(script, e_KIDMCPAddContent, out);
	return result;
}


// Mcp (app.kmcpMcp) STOOD HERE until 2026-10-11 - the retired relay's door: a JSON-RPC request handed in as a method
//  argument so the relay never had to escape it. The HTTP door has been the only way in since; the method went with the
//  tidy-up. Its preferences and context argument went with it: the
//  alert interception that needed the preferences was retired the same day.

// End, KIDMCPScriptProvider.cpp.
