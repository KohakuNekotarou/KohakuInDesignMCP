# Scripts

What **Kohaku InDesign MCP (Scripts only)** adds to InDesign's scripting DOM: 206 names on 44 kinds of object. ExtendScript calls them as it calls InDesign's own.

- Every name starts with `kes` (Kohaku ExtendScript), so none can meet one of InDesign's. In an InDesign without the plug-in they read `undefined`.
- Windows, Adobe InDesign 2026 (21.x).
- An argument in `[ ]` may be left out.
- Events are heard with `addEventListener`, as InDesign's own are.

## Objects

[Application](#application) (44) / [Document](#document) (32) / [Book](#book) (2) / [Page](#page) (10) / [Spread](#spread) (7) / [MasterSpread](#masterspread) (7) / [PageItem](#pageitem) (32) / [Group](#group) (1) / [Image](#image) (5) / [SVG](#svg) (1) / [PDF](#pdf) (2) / [Story](#story) (18) / [Text](#text) (14) / [Character](#character) (4) / [Line](#line) (5) / [TextStyleRange](#textstylerange) (5) / [Table](#table) (1) / [Row](#row) (4) / [Column](#column) (2) / [Cell](#cell) (4) / [Footnote](#footnote) (3) / [EndnoteAnchor](#endnoteanchor) (3) / [ParagraphStyle](#paragraphstyle) (2) / [CharacterStyle](#characterstyle) (2) / [CellStyle](#cellstyle) (1) / [TableStyle](#tablestyle) (1) / [ObjectStyle](#objectstyle) (1) / [Font](#font) (14) / [Language](#language) (5) / [VendorLanguage](#vendorlanguage) (5) / [Hyperlink](#hyperlink) (1) / [XRefSource](#xrefsource) (3) / [Annotation](#annotation) (2) / [Assignment](#assignment) (1) / [TOCStyle](#tocstyle) (1) / [PathPoint](#pathpoint) (1) / [LayoutWindow](#layoutwindow) (4) / [Panel](#panel) (4) / [MenuAction](#menuaction) (3) / [DatePreference](#datepreference) (1) / [KesCaptionPreference](#kescaptionpreference) (8) / [KesCaptionLine](#kescaptionline) (4) / [KesCaptionLines](#kescaptionlines) (1) / [UIDBased](#uidbased) (1)

## Application

_app_

- **`kesActionIDForShortcut(kesShortcut, [kesContext])`** - Method, returns `Number`  
  The id of the menu action a keyboard shortcut runs - what Edit > Keyboard Shortcuts shows as Currently Assigned to - or 0 when none has it: in the context given, or, with none, as the keys would run now (the selection's context, then the ones it falls back to). app.menuActions.itemByID(id) is the action.
  Samples: [job-shortcut-set.jsx](SAMPLES-2.md#job-shortcut-setjsx), [what-does-this-key-do.jsx](SAMPLES-2.md#what-does-this-key-dojsx)
  <details><summary>More</summary>

  `kesShortcut` (String): The keys, read as kesAddShortcut reads them: Ctrl+N, shift+ctrl+alt+f11, Ctrl+Space.

  `kesContext` (String, optional): A context's name (app.kesShortcutContexts); default: as the keys would run now.

  Returns: the action's id, or 0

  </details>

- **`kesAfterCommand`** - Event  
  Dispatched after a command named with app.kesWatchCommand has run on this document - once it and every command inside it are done and InDesign is idle again, never in the middle of a command: after a person's action at once, a script's own commands when the script ends (never in the middle of a script), and while a dialog, a menu, a drag or a progress bar stands, once it is gone - in the order they finished (a command inside another before it).
  Samples: [count-what-you-did.jsx](SAMPLES.md#count-what-you-didjsx), [guard-pinned-items.jsx](SAMPLES.md#guard-pinned-itemsjsx), [journal-to-a-file.jsx](SAMPLES-2.md#journal-to-a-filejsx), [snap-rotation.jsx](SAMPLES-2.md#snap-rotationjsx), [stamp-new-items.jsx](SAMPLES-2.md#stamp-new-itemsjsx), [tell-what-was-deleted.jsx](SAMPLES-2.md#tell-what-was-deletedjsx)
  <details><summary>More</summary>

  The undo and the redo of a step are told too while undo or redo is watched: one event a step, on the document undone, in its order among the commands (Edit > Undo, document.undo() and their like alike). A MutationEvent: event.target is the document, event.attributeName is kesLastCommand and event.attributeValue is [the command's class name (kNewPageItemCmdBoss) - undo or redo for those, InDesign's own name for it (Add New Item - English, as InDesign has it; the step's for an undo or a redo), [the objects it named that are still there], [those objects as they were when it began, [id, kind, name, label, page] each - what a Delete took away], [the objects made while it ran and still there], [the watched names it was told for]] - see Document.kesLastCommand. It bubbles to the application. Commands a listener runs are not told, nor its undo or redo. A document a listener closes is closed before the next event, and nothing more is told of it. Listeners must live in a persistent engine (#targetengine). Not cancelable. Without this plug-in no such event comes.

  </details>

- **`kesAfterTextChange`** - Event  
  Dispatched after a story's text or formatting changed through InDesign's text commands - typing, a script, a paste, find/change, a style - and after an undo or a redo of any of them, once the change is complete, never in the middle of a command.
  Samples: [story-edit-log.jsx](SAMPLES-2.md#story-edit-logjsx)
  <details><summary>More</summary>

  A MutationEvent: event.target is the story, event.attributeName is kesLastChange and event.attributeValue is [how, start, end, removed] (see Story.kesLastChange). It bubbles to the document and the application, so one listener there hears every story. A listener that changes the text gets an event for that too: change only what needs it. Listeners must live in a persistent engine (#targetengine). Not cancelable. Without this plug-in no such event comes.

  </details>

- **`kesAllShortcuts`** - Read, `Array of (Array of (Number | String) (5))`  
  Every keyboard shortcut of the set in use, as Edit > Keyboard Shortcuts' Show Set lists them: [[actionID, area, name, context, keys], ...] - the action's id (app.menuActions.itemByID), its area and name as the dialog shows them, the context, the keys.
  Samples: [what-does-this-key-do.jsx](SAMPLES-2.md#what-does-this-key-dojsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesBackUpPlugInConfig()`** - Method, returns `String`  
  Copies PluginConfig.txt - the file that says which plug-ins InDesign leaves out at its start - to the folder Kohaku InDesign MCP Backups beside it, named with the date and time (PluginConfig 20261125-180512.txt): the copy kesTurnOffPlugIns and kesTurnOnPlugIns make before they write, made on its own.
  Samples: [manage-plug-ins.jsx](SAMPLES-2.md#manage-plug-insjsx)
  <details><summary>More</summary>

  Answers the copy's full path. Refused when there is no file (InDesign then loads every plug-in).

  Returns: the copy's full path

  </details>

- **`kesCaptionPreferences`** - Read, `KesCaptionPreference`  
  Caption Setup of the application's defaults or of this document.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx), [delete-unused-paragraph-styles.jsx](SAMPLES.md#delete-unused-paragraph-stylesjsx)

- **`kesClipboardText`** - Read/write, `String`  
  The clipboard's plain text, in full - "" when the clipboard holds no text.
  Samples: [copy-link-addresses.jsx](SAMPLES.md#copy-link-addressesjsx), [demo-clipboard.jsx](SAMPLES.md#demo-clipboardjsx), [join-pasted-lines.jsx](SAMPLES-2.md#join-pasted-linesjsx)
  <details><summary>More</summary>

  Set it to put text on the clipboard: it replaces what was there, for InDesign and every other program, as a copy does. Refused in words, with nothing done, when the program that owns the clipboard does not answer within half a second. (ExtendScript has no clipboard of its own beyond copying and pasting a selection.)

  </details>

- **`kesDefaultComposer`** - Read/write, `String`  
  The default composer.
  Samples: [default-composer.jsx](SAMPLES.md#default-composerjsx)
  <details><summary>More</summary>

  The application's is Preferences > Advanced Type > Default Composer, what new documents start from: the composer of the application's root paragraph style ([No Paragraph Style]), which a script cannot edit, and of its text defaults - textDefaults.composer and [Basic Paragraph].composer set by a script leave the dialog as it was; this does not. A document's is the same two of that document, what it started from: the dialog shows the application's even while a document is open, and its OK leaves open documents as they are. A document's is followed by all its text that sets no composer of its own (styles, stories, notes) - setting it recomposes that text. Reads the name the composer property reads; set it to that name or its key ($ID/HL Composer J) to write it as the dialog's OK does - the root style and the text defaults, one undo step on a document. A name that is no composer throws, listing the ones there are.

  </details>

- **`kesDefaultsSize`** - Read, `Number`  
  How many bytes the file InDesign Defaults is now - the file in the folder above the Scripts folder (app.scriptPreferences.scriptsFolder.parent.parent) that keeps the application's defaults. 0 while there is none yet (InDesign writes it when it quits).
  <details><summary>More</summary>

  A fresh one is about 0.2 MB; one of tens of MB makes InDesign ask 'Continue without undo?' of scripts. To have InDesign make a new one: quit InDesign, move the file away, start InDesign.

  </details>

- **`kesDeleteShortcutSet(kesName)`** - Method  
  Deletes a keyboard shortcut set of the person's own, as Edit > Keyboard Shortcuts' Delete Set does - its file goes.
  Samples: [job-shortcut-set.jsx](SAMPLES-2.md#job-shortcut-setjsx)
  <details><summary>More</summary>

  InDesign's own sets cannot be deleted, nor the set in use: put another in use first (app.applyShortcutSet).

  `kesName` (String): The set's name, as kesShortcutSets lists it.

  </details>

- **`kesFall(kesItems, kesFormula, kesSeconds)`** - Method  
  Puts every page item where it is that many seconds after it was let go: falling, bouncing on the foot and the sides of the page they stand on, turning, and heaping up on each other - each item a ball as wide as its narrower side.
  Samples: [demo-words-in-the-grass.jsx](SAMPLES.md#demo-words-in-the-grassjsx)
  <details><summary>More</summary>

  An item of several pieces - paths apart from each other, as a line of text made into outlines - falls apart into them: an outlined line falls letter by letter (a hole stays with its letter). The physics is worked out from 0 seconds every call (nothing is kept between calls), so the same time gives the same picture, and a script steps time forward for an animation (with app.kesShowNow) or back. Each item's home - where it stood before its first fall - is kept in its own label kesHome; 0 seconds puts every item home and takes the label away. An item moved between two calls goes back on its way from its home: let it go home (0) first. The rules are lines of name = formula, as text.kesStyleEach's are, worked out for each item from i (its number, from 1), n, u (0 to 1), x, y, w, h (where it stood - in points from the rulers' zero, y up - and its size): start (the second it is let go), vx, vy (its speed then, y up), spin (degrees a second, to the left), and for all of them gravity (980), wind, rebound (how much of a bounce's speed is kept, 0.3), friction (0.5), ground, left, right (the page's foot and sides, measured the same way), walls (1; 0: none), pile (1; 0: they pass through each other). All the items move in ONE step of the undo history. Refused in words, nothing moved: items of more than one page, more than 2000 items, a time past 60 seconds, a rule it does not know (bounce and floor are formula functions: rebound and ground are the rules).

  `kesItems` (PageItem or Array of PageItem): The page items: one, or an array of them - all of one document, none locked or anchored in text.

  `kesFormula` (String): The rules: lines of name = formula, parted by ; or a new line - an empty string for every default.

  `kesSeconds` (Number): The time since they were let go, 0 to 60 seconds: 0 puts every item home.

  </details>

- **`kesFrontBook`** - Read/write, `Book`  
  The book whose tab is in front in the Book panel - the one a person sees. activeBook is the book a chapter was last touched in, which a tab switched does not change. null when no Book panel is in front.
  Samples: [select-chapters-to-fix.jsx](SAMPLES-2.md#select-chapters-to-fixjsx)
  <details><summary>More</summary>

  Set it to an open book (app.books) to bring that book's tab to the front, as clicking the tab does - activeBook stays as it was. Refused while its panel stands in a column folded into icons (panel.kesIconic = false unfolds it) and while InDesign's Home screen is up: it covers the docks, and a book panel brought forward then is pulled out of its dock.

  </details>

- **`kesGuessEncoding(kesFile)`** - Method, returns `Array of (Array of (String | Number) (4))`  
  Guesses which encoding a text file is in: [[name, confidence, language, ICU's name], ...], the likeliest first. name is what File.encoding takes - file.encoding = guesses[0][0] - which is ICU's own name (UTF-8, Shift_JIS, ISO-2022-JP, windows-1252, UTF-16LE...) wherever File.encoding knows it, and the Windows code page's where it does not (EUC-JP is CP20932, GB18030 CP54936, KOI8-R CP20866): a name File.encoding does not know it replaces with the system's without a word. confidence is 0 to 100, language a two-letter code or "".
  Samples: [guess-encoding-of-a-text-file.jsx](SAMPLES.md#guess-encoding-of-a-text-filejsx)
  <details><summary>More</summary>

  The first megabyte of the file is read; an empty file is []. A guess: short files and plain ASCII score low, UTF-16 with no byte order mark is not recognised, and a file that is no text still gets an answer, at a confidence near 0.

  `kesFile` (File or String): The text file: a File, or its full Windows path as a string.

  Returns: the guesses, the likeliest first

  </details>

- **`kesIdmlValue(kesObject, kesName)`** - Method, returns `Any`  
  A value of an object by its name in an IDML file, read through InDesign's own IDML export DOM - which has what the scripting DOM has no name for: a page's UseMasterGrid and GridStartingPoint, a character style's KerningValue, an object style's StrokeDashAndGap, the data merge's DataSourceFile, a story's TextImportPreferences.
  Samples: [read-a-value-by-its-idml-name.jsx](SAMPLES-2.md#read-a-value-by-its-idml-namejsx)
  <details><summary>More</summary>

  A path reads through an object the scripting DOM has no form for: "DocumentPreference/PageWidth". Lengths in the units a script's DOM uses (app.scriptPreferences.measurementUnit, else the document's rulers); an enumeration as IDML spells it ("TopOutside"); an object a script's DOM knows (an object style, a page item), as itself. An object with no form in a script's DOM is refused with the names to read in it; a name the object has not is refused with the names IDML has for it and scripting has not. Reads only.

  `kesObject` (Any): The object - a page, a style, a page item, document.dataMergeProperties, a document...

  `kesName` (String): Its name as an IDML file writes it (UseMasterGrid), or a path through objects (DocumentPreference/PageWidth).

  Returns: the value

  </details>

- **`kesInflate(kesFile, kesTo, [kesAt], [kesLength])`** - Method, returns `Number`  
  Inflates a zlib stream that stands in a file and writes what comes out as another file; answers the number of bytes written.
  Samples: [inflate-a-png-s-data.jsx](SAMPLES-2.md#inflate-a-png-s-datajsx)
  <details><summary>More</summary>

  A zlib stream is what a PDF's FlateDecode streams and a PNG's IDAT data are (RFC 1950: a two-byte header, deflate data, a checksum of what comes out) - not a .zip file (app.unpackageUCF opens those) and not a .gz file. at is the byte of the file the stream begins at; what stands after the stream's own end is not read, so where it begins is enough to know. Strict: unless the header, every block and the checksum are right it throws, saying what was wrong, and writes nothing; so it does for a stream that would inflate past 1 GB. A PDF's predictor (DecodeParms) is not undone. No document is touched: it works with none open and inside a trial - where the file written stays, as files do.

  `kesFile` (File or String): The file that holds the stream: a File, or its full Windows path as a string.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. It is replaced if it is there; its folder must be there.

  `kesAt` (Number (0-2147483647), optional): The byte of the file the stream begins at; 0, the default, is the file's first.

  `kesLength` (Number (1-2147483647), optional): How many bytes of the file may belong to the stream. Left out: all that follow at.

  Returns: the number of bytes written

  </details>

- **`kesKeyDown(kesKey)`** - Method, returns `Boolean`  
  Whether this key is held down now - read the moment it is asked, so a long script can stop when Escape is held: if (app.kesKeyDown("escape")) break; (ScriptUI.environment.keyboardState keeps the keys as they were when the script began).
  Samples: [which-key.jsx](SAMPLES-2.md#which-keyjsx)
  <details><summary>More</summary>

  False while another application is in front.

  `kesKey` (String): shift, ctrl, alt, escape, space, enter, tab, backspace, delete, insert, home, end, pageup, pagedown, left, right, up, down, capslock, f1 to f24, a letter, a digit, leftbutton, rightbutton or middlebutton (the mouse's, as the person has them).

  Returns: true while the key is held

  </details>

- **`kesMiniSaveInterval`** - Read/write, `Number`  
  How often InDesign writes this document's recovery data (its mini-save, what File Handling's Document Recovery Data folder holds), in milliseconds: 60000, one minute, is InDesign's own; 0 to 300000 (five minutes) are taken.
  Samples: [recovery-interval.jsx](SAMPLES-2.md#recovery-intervaljsx)
  <details><summary>More</summary>

  Neither the Preferences dialog nor scripting has it. Set on a document it is one undo step of the document; on the application it is the default a document made from now on starts with.

  </details>

- **`kesNewShortcutSet(kesName, [kesBasedOn])`** - Method, returns `String`  
  Makes a keyboard shortcut set of the person's own, as Edit > Keyboard Shortcuts' New Set does, and returns its name: a copy of basedOn (default the set in use) as its file was last written - shortcuts given this session to one of InDesign's own sets, which are never written, are not in it.
  Samples: [job-shortcut-set.jsx](SAMPLES-2.md#job-shortcut-setjsx)
  <details><summary>More</summary>

  It is not put in use: app.applyShortcutSet(name) does that, and kesAddShortcut and kesRemoveShortcut then write to it.

  `kesName` (String): The new set's name, which is its file's name: no character a file name cannot hold, no brackets, 100 characters at most, and no set's name already.

  `kesBasedOn` (String, optional): The set to copy, by its name in kesShortcutSets ([Default] or Default alike); default the set in use.

  Returns: the new set's name

  </details>

- **`kesPDFPageBoxes(kesFile, kesPageNumber)`** - Method, returns `Array of (Array of (Number) | Number) (7)`  
  The boxes of one page of a PDF file, read from the file's own structure - nothing is placed: [mediaBox, cropBox, trimBox, bleedBox, artBox, rotation, userUnit].
  Samples: [pdf-page-boxes.jsx](SAMPLES-2.md#pdf-page-boxesjsx)
  <details><summary>More</summary>

  A box is its four numbers as the file states them, in PDF units (points times userUnit, measured from the lower left) - usually left, bottom, right, top, and not put in order here - or an empty array when the page states no such box. The media box, the crop box and the rotation are inherited down the page tree, as the format has it; nothing is filled in for a box that is not stated (a viewer takes the media box for a missing crop box, and the crop box for the others). rotation is 0, 90, 180 or 270, as a viewer takes /Rotate; userUnit is 1 unless the page states another. Throws, saying why, where kesPDFPageCount does, for a page the file does not have, and for a box that is not four numbers.

  `kesFile` (File or String): The PDF: a File, or its full Windows path as a string.

  `kesPageNumber` (Number (1-2147483647)): Which page, counting from 1.

  Returns: the five boxes, the rotation and the user unit

  </details>

- **`kesPDFPageCount(kesFile)`** - Method, returns `Number`  
  How many pages a PDF file has, read from the file's own structure - its cross-reference and its page tree.
  Samples: [place-every-pdf-page.jsx](SAMPLES-2.md#place-every-pdf-pagejsx)
  <details><summary>More</summary>

  Nothing is placed and no document is made: it works with no document open and inside a trial, and takes milliseconds. The number is given only when the page tree, walked, holds as many pages as it states. Throws, saying why, for a file that is not there or is not a PDF, and for one whose structure cannot be followed to the end - cut short or damaged, or encrypted with its page tree in a compressed part (an encrypted PDF whose page tree is in the clear is counted).

  `kesFile` (File or String): The PDF: a File, or its full Windows path as a string.

  Returns: the number of pages

  </details>

- **`kesPDFSourcePages(kesFile)`** - Method, returns `Array of (Array of (Array of (Number | Number) | String) (3))`  
  What InDesign wrote into a PDF it exported about where each page came from: one entry for every page of the PDF, in page order - [[ids], documentID, originalDocumentID]. ids are the ids of the InDesign pages the PDF page was made from, as document.pages.itemByID() takes them - one for a page, and in a PDF exported as spreads one for each page of the spread, left to right as they lie on it (so a document bound on the right lists them against its page order); documentID is the document's XMP DocumentID.
  Samples: [pdf-page-boxes.jsx](SAMPLES-2.md#pdf-page-boxesjsx)
  <details><summary>More</summary>

  A page that carries nothing of InDesign's - a PDF made elsewhere, or one another program has written again - gets [[], "", ""]. Read from the file's own structure; nothing is placed. Throws, saying why, where kesPDFPageCount does, and for an encrypted PDF.

  `kesFile` (File or String): The PDF: a File, or its full Windows path as a string.

  Returns: one entry a page

  </details>

- **`kesPlugInDetails(kesPlugIn)`** - Method, returns `Array of (Array of (String) (2))`  
  What one plug-in does, read from inside InDesign without taking it out: [[what, words], ...]. what is classes, menu (a menu item it handles: area > name), panel, script (an object it defines, or a property or method it provides: Object.name), document data (what it adds to other plug-ins' objects and keeps - in documents or in InDesign's settings), service (InDesign's name for it, and what it means for the common ones), needs, needed by, or not loaded (what it does is read while it is loaded).
  Samples: [manage-plug-ins.jsx](SAMPLES-2.md#manage-plug-insjsx)
  <details><summary>More</summary>

  The name is as app.kesPlugInList gives it, in any case, or the plug-in's full path. A name no plug-in has is refused.

  `kesPlugIn` (String): The plug-in: its name (GENAI.APLN, in any case) or its full path.

  Returns: the rows - [what, words] each

  </details>

- **`kesPlugInList`** - Read, `Array of (Array of (String | KIDMCPPlugInKind | Boolean) (7))`  
  Every plug-in there is - those turned off for the next start too, which InDesign's own list no longer holds: [[name, file, kind, nextStart, loadedNow, summary, offByKidmcp], ...]. kind is KesPlugInKind.REQUIRED (InDesign's own .rpln: never turned off), ADOBE (.apln), OTHER (.pln, a third party's or your own) or THIS (Kohaku InDesign MCP's two). nextStart: InDesign loads it at its next start (PluginConfig.txt does not leave it out). loadedNow: it is loaded in this run. summary says in a line what it does (menu items, panels, scripting, data it keeps, what it works on), and begins with [!] when nextStart and loadedNow differ. offByKidmcp: the line that leaves it out is one this plug-in wrote.
  Samples: [manage-plug-ins.jsx](SAMPLES-2.md#manage-plug-insjsx)
  <details><summary>More</summary>

  Read each time from InDesign, the disk and the file: nothing is changed. Read-only.

  </details>

- **`kesPlugIns`** - Read, `Array of (Array of (String | KIDMCPPlugInState) (6))`  
  Every plug-in InDesign knows of: [[name, version, file, state, company, why], ...]. state is KesPlugInState.LOADED, or why not - NOT_FOR_THIS_PRODUCT, NOT_FOR_THIS_FEATURE_SET, FAILED or NOT_LOADED; why is what InDesign says of it ("" when nothing). company is "" for Adobe's own - and for every plug-in in a run where InDesign started from its plug-in cache: it holds the companies only in a run that read the plug-ins anew, after one was installed or changed.
  Samples: [plug-ins-report.jsx](SAMPLES-2.md#plug-ins-reportjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesPointer`** - Read, `Array of (Page | Number | PageItem)`  
  Where the mouse pointer is now on InDesign's layout: [page, x, y, item] - the page under it (over the pasteboard, the nearest page of that spread), x and y from that page's top-left in the script's units - app.scriptPreferences.measurementUnit, or the document's rulers, as geometricBounds is read - and the frontmost page item there, the innermost (null for none; .parent goes up).
  Samples: [inks-under-the-pointer.jsx](SAMPLES-2.md#inks-under-the-pointerjsx), [unlock-item-under-pointer.jsx](SAMPLES-2.md#unlock-item-under-pointerjsx), [what-is-under-the-pointer.jsx](SAMPLES-2.md#what-is-under-the-pointerjsx)
  <details><summary>More</summary>

  An empty array when the pointer is over anything else - a panel, a ruler, another application. page.bounds[1] + x and page.bounds[0] + y are the point in the document's coordinates; layoutWindow.kesItemAt takes the answer as it is.

  </details>

- **`kesPutEach(kesItems, kesPlaces)`** - Method  
  Puts each page item at its own place, turned: its middle at its row's x and y - as the rulers give them, in the script's units - and turned to its row's angle, as rotationAngle counts it. kesPointsAlong's answer goes in as it is: letters made into shapes, set along a path.
  Samples: [demo-words-in-the-grass.jsx](SAMPLES.md#demo-words-in-the-grassjsx)
  <details><summary>More</summary>

  Each item keeps its shape - its scale and its shear - and an item in a group is placed within its group. All of them move in ONE step of the undo history, however many there are. Refused in words, nothing moved: a row more or fewer than the items, an item locked or anchored in text, items of more than one document.

  `kesItems` (PageItem or Array of PageItem): The page items: one, or an array of them - all of one document, none locked or anchored in text.

  `kesPlaces` (Array of (Array of (Measurement | Number) (3))): One row an item, in the items' order: [x, y, angle] - x and y as the rulers give them, angle in degrees as rotationAngle counts it (0 to the right, 90 up the page).

  </details>

- **`kesRecordEnd()`** - Method, returns `File`  
  Ends the recording x.kesRecordWebP began and writes its file - an animated WebP of the frames app.kesShowNow took - and returns the File.
  Samples: [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx)
  <details><summary>More</summary>

  A file there already is replaced. Frames that are all alike come out as one still picture. Refused in words, with nothing written: nothing is being recorded; no frame was taken; the recording stopped on the way (the document was closed, what was recorded was deleted, a frame could not be drawn or was of another size, more than 5000 frames); a file that cannot be written.

  Returns: the file written

  </details>

- **`kesResetWarningDialogs()`** - Method  
  Shows again every warning a person turned off with "Don't show again" - InDesign's own and plug-ins' alike - as Preferences > General > Reset All Warning Dialogs does.
  Samples: [reset-warning-dialogs.jsx](SAMPLES-2.md#reset-warning-dialogsjsx)
  <details><summary>More</summary>

  It changes the application's settings, not a document's; not undoable.

  </details>

- **`kesSelectedPathPoints`** - Read/write, `Array of PathPoint`  
  The path points whose anchors are selected in the front layout - what the Direct Selection tool selects, which app.selection never gives (it names the polygon) - in the selection's order.
  Samples: [selected-path-points.jsx](SAMPLES-2.md#selected-path-pointsjsx)
  <details><summary>More</summary>

  Set it to PathPoints of the front document's items to select those anchors as the tool does; [] leaves none selected. A segment selected by itself names no point.

  </details>

- **`kesSendSelection()`** - Method  
  Sends the selection's change, now, to everything that follows the selection - the Links panel, the Transform and Control panels - as InDesign does only when it is idle.
  Samples: [select-then-read-the-panel.jsx](SAMPLES-2.md#select-then-read-the-paneljsx)
  <details><summary>More</summary>

  Without it, a script that selects something and then reads what a panel shows (document.kesSelectedLinks, say) reads the selection before. Call it after app.select() and before the reading.

  </details>

- **`kesSetIdmlValue(kesObject, kesName, kesValue)`** - Method  
  Writes a value of an object by its IDML name, through InDesign's own IDML import DOM: what InDesign does with that attribute when it opens an IDML, done to the document as it stands - InDesign's own commands, each an undo step (Edit > Undo names it).
  Samples: [story-direction.jsx](SAMPLES-2.md#story-directionjsx), [story-vertical.jsx](SAMPLES-2.md#story-verticaljsx)
  <details><summary>More</summary>

  Only for what a script's DOM has no name for: a name scripting has is refused, with the name to write it by; Self never. The value as kesIdmlValue reads it - an enumeration as IDML spells it ("BottomInside"), a length in the units a script's DOM uses, true or false, a number, a string, an object. A path writes through an object as kesIdmlValue reads through one.

  `kesObject` (Any): The object, as kesIdmlValue takes it.

  `kesName` (String): Its name as an IDML file writes it (KerningValue), or a path through objects.

  `kesValue` (Any): The value, as kesIdmlValue reads it.

  </details>

- **`kesShapes`** - Read, `Array of (Array of String (4))`  
  The named shapes of kesShape: [[name, values, formula, what it is], ...]. values are the shape's numbers and what each is when left alone ("n = 4; d = 1"); formula is the rest - values, "; " and formula together are what kesPlot would be given; the last is a sentence saying what the shape looks like and what its values do.
  Samples: [demo-formula-shapes.jsx](SAMPLES.md#demo-formula-shapesjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesShortcutContexts`** - Read, `Array of (Array of String (2))`  
  The contexts a keyboard shortcut can be given in, as Edit > Keyboard Shortcuts' Context list holds them: [[name, as the dialog shows it], ...] - DefaultContext works anywhere, TextContext while typing, TableContext in a table, and so on.
  Samples: [what-does-this-key-do.jsx](SAMPLES-2.md#what-does-this-key-dojsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesShortcutSets`** - Read, `Array of (Array of (String | Boolean) (3))`  
  The keyboard shortcut sets, as Edit > Keyboard Shortcuts' Set list holds them: [[name, editable, inUse], ...] - InDesign's own first (editable false; the dialog shows them in [ ]), then the person's own; inUse true for the one in use. app.applyShortcutSet(name) puts one in use.
  Samples: [job-shortcut-set.jsx](SAMPLES-2.md#job-shortcut-setjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesShowInExplorer(kesFile)`** - Method, returns `String`  
  Opens Explorer on the folder of a file, with the file selected - InDesign's own Reveal in Explorer, as the Links panel's - or on a folder given.
  Samples: [manage-plug-ins.jsx](SAMPLES-2.md#manage-plug-insjsx)
  <details><summary>More</summary>

  Answers the path shown.

  `kesFile` (File or String): The file or folder: a File, or its full Windows path as a string.

  Returns: the path shown

  </details>

- **`kesShowNow([kesMilliseconds])`** - Method, returns `Number`  
  Draws the front layout window now, in the middle of a script - composed first, so text just changed stands as it will.
  Samples: [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [demo-can-label.jsx](SAMPLES.md#demo-can-labeljsx), [demo-digital-rain.jsx](SAMPLES.md#demo-digital-rainjsx), [demo-draw-a-path.jsx](SAMPLES.md#demo-draw-a-pathjsx), [demo-figures-into-words.jsx](SAMPLES.md#demo-figures-into-wordsjsx), [demo-grass-in-the-wind.jsx](SAMPLES.md#demo-grass-in-the-windjsx), [demo-helix.jsx](SAMPLES.md#demo-helixjsx), [demo-koch-snowflake.jsx](SAMPLES.md#demo-koch-snowflakejsx), [demo-lens-over-text.jsx](SAMPLES.md#demo-lens-over-textjsx), [demo-letters-by-formula.jsx](SAMPLES.md#demo-letters-by-formulajsx), [demo-lights-along-a-path.jsx](SAMPLES.md#demo-lights-along-a-pathjsx), [demo-mass-game.jsx](SAMPLES.md#demo-mass-gamejsx), [demo-morph-shapes.jsx](SAMPLES.md#demo-morph-shapesjsx), [demo-picture-in-text.jsx](SAMPLES.md#demo-picture-in-textjsx), [demo-ripples-in-text.jsx](SAMPLES.md#demo-ripples-in-textjsx), [demo-sierpinski-text.jsx](SAMPLES.md#demo-sierpinski-textjsx), [demo-snowflake-text.jsx](SAMPLES.md#demo-snowflake-textjsx), [demo-soft-letters.jsx](SAMPLES.md#demo-soft-lettersjsx), [demo-solid-letters.jsx](SAMPLES.md#demo-solid-lettersjsx), [demo-story-direction.jsx](SAMPLES.md#demo-story-directionjsx), [demo-turning-shapes.jsx](SAMPLES.md#demo-turning-shapesjsx), [demo-words-in-the-grass.jsx](SAMPLES.md#demo-words-in-the-grassjsx), [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx), [type-text-in.jsx](SAMPLES-2.md#type-text-injsx)
  <details><summary>More</summary>

  A script's changes are otherwise not seen until it ends. With milliseconds it first waits until that long has gone by since it last drew: called once in every turn of a loop, the loop runs at that pace whatever each turn's own work takes (40 is 25 pictures a second) - what a screen recording of something moving needs: a path drawn little by little (kesDrawPart), a shape changing with a number (kesPlot, kesShape), text typed a letter at a time. InDesign answers nothing while it waits, so keep a frame short. Returns the milliseconds it waited. Refused when no layout window is in front.

  `kesMilliseconds` (Number, optional): How long a frame lasts, 0 to 10000: the window is drawn once this long has gone by since kesShowNow last drew it. Left out or 0: drawn at once.

  Returns: the milliseconds it waited before drawing

  </details>

- **`kesTurnOffPlugIns(kesPlugIns)`** - Method, returns `Array of (Array of (String | Boolean) (3))`  
  Leaves plug-ins out from InDesign's NEXT start: their full paths written under =Exclude in PluginConfig.txt (the preferences folder above the Scripts folder), every other line of the file kept.
  Samples: [manage-plug-ins.jsx](SAMPLES-2.md#manage-plug-insjsx)
  <details><summary>More</summary>

  Each plug-in answers [name, done, words]; one last row ["", true, note] says when it takes effect, where the file and its backup are, and - for Adobe's - that InDesign warns at a start that reads the plug-ins anew: its Ignore keeps them out, its Approve loads them all again. Refused, each in words: InDesign's required plug-ins, this plug-in, a name no plug-in has, and one a plug-in staying on needs (turn the two off together). One already off is done, with nothing written. Before a write the file is copied to the folder Kohaku InDesign MCP Backups beside it, and InDesign Defaults too the first time an Adobe plug-in goes off.

  `kesPlugIns` (String or Array of (String)): The plug-ins: a name (as app.kesPlugInList gives it, in any case) or a full path, or an array of them.

  Returns: each plug-in's [name, done, words], then the note

  </details>

- **`kesTurnOnPlugIns(kesPlugIns)`** - Method, returns `Array of (Array of (String | Boolean) (3))`  
  Loads plug-ins again from InDesign's NEXT start: their lines taken out of =Exclude in PluginConfig.txt (lines a person wrote too), every other line kept.
  Samples: [manage-plug-ins.jsx](SAMPLES-2.md#manage-plug-insjsx)
  <details><summary>More</summary>

  Each plug-in answers [name, done, words]; one last row ["", true, note] says when it takes effect and where the file and its backup are. One not left out is done, with nothing written. A plug-in that needs another left out cannot load: InDesign says so as it starts. Before a write the file is copied to the folder Kohaku InDesign MCP Backups beside it.

  `kesPlugIns` (String or Array of (String)): The plug-ins: a name (as app.kesPlugInList gives it, in any case) or a full path, or an array of them.

  Returns: each plug-in's [name, done, words], then the note

  </details>

- **`kesUnicodeName(kesCharacter)`** - Method, returns `String`  
  A character's Unicode name, as InDesign's Glyphs panel shows it: HIRAGANA LETTER A, GRINNING FACE.
  Samples: [unicode-names-of-selection.jsx](SAMPLES-2.md#unicode-names-of-selectionjsx)
  <details><summary>More</summary>

  A character with no name of its own is answered in angle brackets - <control-000A>, <private use area-E000>, <unassigned-0378>, <noncharacter-FFFF>. To name the characters of a story give the Character objects themselves - story.characters[i] - not their contents: contents is a SpecialCharacters enumerator, not a string, for a no-break space, an em space, a discretionary hyphen and their like, and InDesign's own markers (a page number, an anchored object) answer as the control or private code the story holds.

  `kesCharacter` (String or Number or Text): A text object - a Character, a Word, any text: its first character, as the story holds it; a string - its first character, a surrogate pair being one character, or a code point spelled "U+3042"; or a code point as a number (0 to 0x10FFFF).

  Returns: the name

  </details>

- **`kesUnwatchCommand(kesNames)`** - Method  
  Takes back one kesWatchCommand of each name given - the calling script's own when it has one (the same engine and script file), else the newest - so a name watched twice is still watched once.
  Samples: [count-what-you-did.jsx](SAMPLES.md#count-what-you-didjsx), [guard-pinned-items.jsx](SAMPLES.md#guard-pinned-itemsjsx), [journal-to-a-file.jsx](SAMPLES-2.md#journal-to-a-filejsx), [snap-rotation.jsx](SAMPLES-2.md#snap-rotationjsx), [stamp-new-items.jsx](SAMPLES-2.md#stamp-new-itemsjsx), [tell-what-was-deleted.jsx](SAMPLES-2.md#tell-what-was-deletedjsx)
  <details><summary>More</summary>

  A name not watched is let pass.

  `kesNames` (String or Array of String): A name, or an array of names.

  </details>

- **`kesWatchCommand(kesNames)`** - Method  
  Names a command for kesAfterCommand to tell of: its class name as the command log writes it (kApplyObjectStyleCmdBoss), InDesign's own name for it (Add New Item - English, as InDesign has it), or * for every command not inside another that makes an undo step of its own and has a name for it (what Edit > Undo can name - InDesign's own bookkeeping, undone with another step, and its nameless commands are left out; one statement of a script can still run several). undo and redo name the undo and the redo of a step - each step told, on its document (* does not take them: an undo is no command).
  Samples: [count-what-you-did.jsx](SAMPLES.md#count-what-you-didjsx), [guard-pinned-items.jsx](SAMPLES.md#guard-pinned-itemsjsx), [journal-to-a-file.jsx](SAMPLES-2.md#journal-to-a-filejsx), [snap-rotation.jsx](SAMPLES-2.md#snap-rotationjsx), [stamp-new-items.jsx](SAMPLES-2.md#stamp-new-itemsjsx), [tell-what-was-deleted.jsx](SAMPLES-2.md#tell-what-was-deletedjsx)
  <details><summary>More</summary>

  A watched name is told wherever it runs, inside another command too. An array names several. Counted, and who watched is kept: two scripts that watch the same name each take theirs back with kesUnwatchCommand, and neither takes away the other's (kesWatchedCommands lists them).

  `kesNames` (String or Array of String): A name, or an array of names.

  </details>

- **`kesWatchedCommands`** - Read, `Array of (Array of (String | Number | Array of (Array of String)) (3))`  
  Every name watched and not taken back, with how many times and by whom: [[name, count, [[engine, script file, how], ...]], ...] - the engine's name (main, a #targetengine's), the full path of the script file that watched it ("" for a script with no file: a doScript of a string).
  Samples: [watched-commands.jsx](SAMPLES-2.md#watched-commandsjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesWithViewsHeld(kesJob, [undoName])`** - Method, returns `Any`  
  Runs a function (or a script's text) with every layout window told not to draw, and puts each one back where it was looking: a person sees no page turning, no zoom, no scrolling, no selection flashing, nothing half done - when the function ends every layout window open when it began shows the page, the zoom and the place it showed before, drawn once as the document then stands.
  <details><summary>More</summary>

  To leave a window on something the function did, move it after this call: one move a person sees. Which document is in front is not put back (set app.activeDocument again if the function changed it); a window opened inside is not held and is left as the function left it. Returns what the function returned. The function's changes are one undo step, named undoName; a function that throws throws here too, and everything it changed is undone. The windows are let go whatever happens. One held inside another draws with the outer one. Panels, dialogs and alerts draw as ever - a dialog opened inside is shown, over windows that stay still until it ends. For long work a person watches: many changes, a walk through pages. Windows only.

  `kesJob` (Function or String): The function to run (or a script's text), in the engine of the script calling.

  `undoName` (StringDefaultType( "Script" ), optional): The name of the undo step the function's changes make.

  Returns: what the function returned

  </details>

- **`kesWorkOut(kesFormula, [kesCount])`** - Method, returns `Array of (Array of (String | Number))`  
  Works a formula out and answers its values, for a script to set anything by - twelve frames placed round a circle and turned, a row of items fading out, a number that eases from one value to another: [[names...], [the values where i is 0...], [where i is 1...], ...].
  Samples: [demo-formula-shapes.jsx](SAMPLES.md#demo-formula-shapesjsx), [demo-morph-shapes.jsx](SAMPLES.md#demo-morph-shapesjsx), [demo-soft-letters.jsx](SAMPLES.md#demo-soft-lettersjsx)
  <details><summary>More</summary>

  The formula is kesPlot's kind, lines of name = expression parted by ; - worked out count times from i (0 to count - 1), n (count) and u (i / (n - 1): 0 at the first, 1 at the last). The first row is the names the formula gives values to, in its order; each row after is those values. With no count it is worked out once: app.kesWorkOut("y = bounce(0.3)")[1][0] is one number. Its functions are kesPlot's: sin, cos, noise(x), ease(t), easein(t), easeout(t), bounce(t), elastic(t), if(test, then, otherwise) and the rest. Nothing in a document is read or changed. Refused in words: a formula that cannot be read, a name with no value, a value that is not a number.

  `kesFormula` (String): The formula, as a string.

  `kesCount` (Number, optional): How many times it is worked out, 1 to 20000: i runs from 0 to count - 1. Left out: once.

  Returns: [[names...], [values...], ...]

  </details>

## Document

- **`kesAfterCommand`** - Event  
  Dispatched after a command named with app.kesWatchCommand has run on this document - once it and every command inside it are done and InDesign is idle again, never in the middle of a command: after a person's action at once, a script's own commands when the script ends (never in the middle of a script), and while a dialog, a menu, a drag or a progress bar stands, once it is gone - in the order they finished (a command inside another before it).
  Samples: [count-what-you-did.jsx](SAMPLES.md#count-what-you-didjsx), [guard-pinned-items.jsx](SAMPLES.md#guard-pinned-itemsjsx), [journal-to-a-file.jsx](SAMPLES-2.md#journal-to-a-filejsx), [snap-rotation.jsx](SAMPLES-2.md#snap-rotationjsx), [stamp-new-items.jsx](SAMPLES-2.md#stamp-new-itemsjsx), [tell-what-was-deleted.jsx](SAMPLES-2.md#tell-what-was-deletedjsx)
  <details><summary>More</summary>

  The undo and the redo of a step are told too while undo or redo is watched: one event a step, on the document undone, in its order among the commands (Edit > Undo, document.undo() and their like alike). A MutationEvent: event.target is the document, event.attributeName is kesLastCommand and event.attributeValue is [the command's class name (kNewPageItemCmdBoss) - undo or redo for those, InDesign's own name for it (Add New Item - English, as InDesign has it; the step's for an undo or a redo), [the objects it named that are still there], [those objects as they were when it began, [id, kind, name, label, page] each - what a Delete took away], [the objects made while it ran and still there], [the watched names it was told for]] - see Document.kesLastCommand. It bubbles to the application. Commands a listener runs are not told, nor its undo or redo. A document a listener closes is closed before the next event, and nothing more is told of it. Listeners must live in a persistent engine (#targetengine). Not cancelable. Without this plug-in no such event comes.

  </details>

- **`kesAfterTextChange`** - Event  
  Dispatched after a story's text or formatting changed through InDesign's text commands - typing, a script, a paste, find/change, a style - and after an undo or a redo of any of them, once the change is complete, never in the middle of a command.
  Samples: [story-edit-log.jsx](SAMPLES-2.md#story-edit-logjsx)
  <details><summary>More</summary>

  A MutationEvent: event.target is the story, event.attributeName is kesLastChange and event.attributeValue is [how, start, end, removed] (see Story.kesLastChange). It bubbles to the document and the application, so one listener there hears every story. A listener that changes the text gets an event for that too: change only what needs it. Listeners must live in a persistent engine (#targetengine). Not cancelable. Without this plug-in no such event comes.

  </details>

- **`kesCaptionPreferences`** - Read, `KesCaptionPreference`  
  Caption Setup of the application's defaults or of this document.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx), [delete-unused-paragraph-styles.jsx](SAMPLES.md#delete-unused-paragraph-stylesjsx)

- **`kesChangeCount`** - Read, `Number`  
  Has it changed since you last looked - a document, or a story: a number that only goes up while InDesign runs and moves whenever it changed since the reading before - a command, an undo or a redo, by a script or by hand (a story: its text or formatting; a document: any command that named it, a save among them).
  Samples: [changed-since-last-look.jsx](SAMPLES.md#changed-since-last-lookjsx)
  <details><summary>More</summary>

  Keep it and compare with a later reading; it is not a count of changes, and a new run of InDesign starts it again. A document's moves once more after the call that changed it: InDesign runs some of a change's commands when the script that made it ends - read it after that call, not inside it. modified says whether a document differs from its file; this says whether it differs from your last reading. Read-only.

  </details>

- **`kesDefaultComposer`** - Read/write, `String`  
  The default composer.
  Samples: [default-composer.jsx](SAMPLES.md#default-composerjsx)
  <details><summary>More</summary>

  The application's is Preferences > Advanced Type > Default Composer, what new documents start from: the composer of the application's root paragraph style ([No Paragraph Style]), which a script cannot edit, and of its text defaults - textDefaults.composer and [Basic Paragraph].composer set by a script leave the dialog as it was; this does not. A document's is the same two of that document, what it started from: the dialog shows the application's even while a document is open, and its OK leaves open documents as they are. A document's is followed by all its text that sets no composer of its own (styles, stories, notes) - setting it recomposes that text. Reads the name the composer property reads; set it to that name or its key ($ID/HL Composer J) to write it as the dialog's OK does - the root style and the text defaults, one undo step on a document. A name that is no composer throws, listing the ones there are.

  </details>

- **`kesDuplicateItems([kesTolerance])`** - Method, returns `Array of (Array of Any)`  
  On a document (or one spread, or one master spread): the items of a spread that stand in the same place, in groups of two or more: [[item, item, ...], ...] - the four sides of their paths' boxes (geometricBounds, as they stand on the spread) agree within the tolerance.
  <details><summary>More</summary>

  What they are is not compared: a text frame over a rectangle of the same size is a group too - compare what you need of each (its class, its contents, its fill). The items asked are the ones kesOverlappingItems asks. No window needed.

  `kesTolerance` (Measurement, optional): How far a side may differ, in the script's units (a string such as "0.1mm" too; a hundredth of a point when left out).

  Returns: the groups, spread by spread

  </details>

- **`kesEpubCoverAltText`** - Read/write, `String`  
  The alternative text of the cover picture in an EPUB this document is exported as - a setting of the EPUB export that document.epubExportPreferences has no name for.
  Samples: [epub-cover-text-and-page-source.jsx](SAMPLES.md#epub-cover-text-and-page-sourcejsx)
  <details><summary>More</summary>

  "" in a new document. Setting it is one undo step, InDesign's own, and changes no other export setting. It is not written into IDML.

  </details>

- **`kesEpubPageBreakSource`** - Read/write, `KIDMCPEpubPageBreakSource`  
  Where the page breaks an exported EPUB tells of come from - the print edition they are the pages of: KesEpubPageBreakSource.NONE, ISBN or OTHER; NothingEnum.NOTHING while it has not been set, as in a new document (and NothingEnum.NOTHING, or "", sets it back to that).
  Samples: [epub-cover-text-and-page-source.jsx](SAMPLES.md#epub-cover-text-and-page-sourcejsx)
  <details><summary>More</summary>

  The words "none", "isbn" and "other" are taken too. A setting of the EPUB export that document.epubExportPreferences has no name for; the ISBN or the other source itself is kesEpubPageBreakSourceText. Setting it is one undo step, InDesign's own. Any other word is refused with the three named. It is not written into IDML.

  </details>

- **`kesEpubPageBreakSourceText`** - Read/write, `String`  
  The source kesEpubPageBreakSource names: the print edition's ISBN, or what else the page breaks were taken from.
  Samples: [epub-cover-text-and-page-source.jsx](SAMPLES.md#epub-cover-text-and-page-sourcejsx)
  <details><summary>More</summary>

  "" in a new document. Setting it is one undo step, InDesign's own. It is not written into IDML.

  </details>

- **`kesFindMissingGlyphs([kesLayers], [kesPasteboard], [kesNonprinting])`** - Method, returns `Array of Character`  
  The characters kesMissingGlyphs gives, in the scope the Missing Glyph preflight check takes (Preflight Options' Include): only frames on layers that are visible and printable, on a page, and not marked Nonprinting - by default, as the preflight's defaults.
  Samples: [missing-glyphs.jsx](SAMPLES-2.md#missing-glyphsjsx)
  <details><summary>More</summary>

  Text in no frame (overset, hidden conditional text, text deleted with Track Changes on) is always in it - the preflight does not look at it at all. kesMissingGlyphs is everything.

  `kesLayers` (ExportLayers or String, optional): Which layers' frames: ExportLayerOptions.EXPORT_VISIBLE_PRINTABLE_LAYERS (default), EXPORT_VISIBLE_LAYERS or EXPORT_ALL_LAYERS, as a PDF export's exportWhichLayers - or the words "visiblePrintable", "visible" or "all".

  `kesPasteboard` (Boolean, optional): true: frames on the pasteboard too. Default false.

  `kesNonprinting` (Boolean, optional): true: frames marked Nonprinting too. Default false.

  Returns: the characters

  </details>

- **`kesGraphicFonts`** - Read, `Array of (Array of (String | PageItem | NothingEnum | Boolean) (4))`  
  The fonts this document's placed graphics name but do not carry in their files - placed PDF and EPS files - as Find Font lists them: [[name, graphic, embedded, missing], ...]: the font's name as InDesign shows it, the placed graphic that names it (NothingEnum.NOTHING once it is gone), true when the graphic's file carries the font (embedded - false in every case measured), and true when this computer has not got the font (missing).
  <details><summary>More</summary>

  A font a graphic's file carries is not listed: InDesign records none for a PDF it made or an EPS with its fonts embedded (measured 2026-11-18). What a script cannot read otherwise: document.fonts says neither which graphic names a font nor whether it is embedded. Worked out again each time it is read, as Find Font does - every story and graphic looked at.

  </details>

- **`kesIndexTable(kesTable, [kesObjects], [kesColumns])`** - Method, returns `Array of String`  
  Defines a table of this document's index, or redefines one of its own (pages, items, stories, paragraphs, runs, paragraph_styles, character_styles, object_styles, fonts, links, tables, swatches, layers).
  <details><summary>More</summary>

  Its objects are steps from the document separated by / - a property that holds objects (allPageItems) or a collection by its plural name (stories/paragraphs). Each column is a path from a row's object, steps separated by . - [n] takes an element of a list (n below 0 counts from the end), length of a list is its count, class is the DOM's class name, # is the row's position under its parent; written path, or name=path. The first column is its key (for meta.changes). Read when a statement first names it. Without columns, a table of yours is dropped and a default one of that name put back. Returns the columns' names.

  `kesTable` (String): The table's name - letters, digits and _.

  `kesObjects` (String, optional): Its rows: steps from the document - stories/tables/cells.

  `kesColumns` (String or Array of String, optional): Its columns: paths - ["id", "contents", "row=parentRow.index"].

  Returns: the columns' names

  </details>

- **`kesItemsLeaving([kesEdge], [kesOutsideToo], [kesStroke])`** - Method, returns `Array of Any`  
  On a document (or one spread, or one master spread): the items that are not wholly inside their spread's pages: the ones that cross the edge - and, with outsideToo, the ones wholly outside it (on the pasteboard). edge "page" (default): the box that encloses the spread's pages; "bleed": that box with the document's bleed around it; "slug": with its slug.
  <details><summary>More</summary>

  An item across the spine of two facing pages leaves nothing. By the items' boxes, as they stand on the spread (a turned item's box encloses it): stroke true (default) the box visibleBounds reads, false the path's (geometricBounds). The items asked are the ones kesOverlappingItems asks. At most 20000. No window needed.

  `kesEdge` (String, optional): "page" (default), "bleed" or "slug".

  `kesOutsideToo` (Boolean, optional): true: the items wholly outside the edge too (false when left out).

  `kesStroke` (Boolean, optional): true (default): the stroke's width counts; false: the path alone.

  Returns: the items, spread by spread

  </details>

- **`kesLabels`** - Read, `Array of (Array of String (2))`  
  Every label this object holds, as [key, value] pairs: the Script Label panel's own (key "Label" - what label reads) first when there is one, then each one insertLabel(key, value) put here, in the order kept. extractLabel needs the key and nothing else lists them.
  Samples: [labels-of-selection.jsx](SAMPLES-2.md#labels-of-selectionjsx)
  <details><summary>More</summary>

  A key whose value is set to "" is gone. [] for none. On every object that has insertLabel - documents, books, tables and cells too. Read-only.

  </details>

- **`kesLastCommand`** - Read, `Array of (String | Array of Any | Array of (Array of (Number | String) (5)) | Array of String) (6)`  
  What the last kesAfterCommand event of this document told: [class name, InDesign's own name, [the objects it named that are still there], [those objects as they were when it began - [id, kind, name, label, page] each: kind as the DOM names it (Rectangle, TextFrame, Group, Page, Story; "" when not known), label the Script Label's, page the name of the page it was on ("" on the pasteboard); all five for a command not inside another, the id alone for one inside another - what a Delete took away], [the objects made while it ran that are still there - a command that makes something often names nothing, and this is where what it made is told: the objects InDesign made by its own command for a new object (a new text frame's story with it), a new paragraph, character or object style, a new table - of those the ones the DOM has a class for], [the watched names it was told for - its class, InDesign's name, *]]; for an undo or a redo ["undo" or "redo", the step's name, [], [], [], ["undo" or "redo"]]; ["none", "", [], [], [], []] before the first.
  Samples: [tell-what-was-deleted.jsx](SAMPLES-2.md#tell-what-was-deletedjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesLayoutWindow(kesIndex)`** - Method, returns `LayoutWindow`  
  The document's layout window of this number, from 0, in the order they were opened (Window > Arrange > New Window opens another). layoutWindows[n] is not that: it puts the active window first, then the front of each tab group, so it changes as another window or document comes to the front.
  Samples: [windows-look-at-one-place.jsx](SAMPLES-2.md#windows-look-at-one-placejsx)
  <details><summary>More</summary>

  A story editor is not counted. Throws for a number it does not have.

  `kesIndex` (Number): The window's number in the order opened, from 0.

  Returns: the layout window

  </details>

- **`kesListObjects([kesKind], [kesIncludeDeleted])`** - Method, returns `Array of (Array of (Number | String) (3))`  
  Lists the objects of this document's database one by one, those the DOM never shows too: [[id, class, plugIn], ...] by id. id is the object's UID - the DOM's id for the objects it shows (pageItems.itemByID(id) finds a page item). class and plugIn are as kesObjectCounts gives them.
  <details><summary>More</summary>

  Given a kind - a class, by its name (kSplineItemBoss) or its number (0x6201), or a plug-in, by its name (SPLINE.RPLN, in any case) - only its objects; left out or "", every object. A kind no class and no plug-in is called is refused, as is a list longer than 20000 (give a kind). Only ids come back, never the objects: InDesign's inner objects are not the DOM's to hand to a script. Read from the database alone: no object is made or changed.

  `kesKind` (String or Number, optional): A class - its name (kSplineItemBoss) or its number (0x6201) - or a plug-in's name (SPLINE.RPLN): only its objects. Left out, or "": every object.

  `kesIncludeDeleted` (Boolean, optional): true: the objects deleted but still held for undo too, with class and plugIn "" - the database keeps no class for an object once it is deleted - when no kind is given. false when left out.

  Returns: the objects - [id, class, plugIn] each

  </details>

- **`kesMiniSaveInterval`** - Read/write, `Number`  
  How often InDesign writes this document's recovery data (its mini-save, what File Handling's Document Recovery Data folder holds), in milliseconds: 60000, one minute, is InDesign's own; 0 to 300000 (five minutes) are taken.
  Samples: [recovery-interval.jsx](SAMPLES-2.md#recovery-intervaljsx)
  <details><summary>More</summary>

  Neither the Preferences dialog nor scripting has it. Set on a document it is one undo step of the document; on the application it is the default a document made from now on starts with.

  </details>

- **`kesMissingGlyphs`** - Read, `Array of Character`  
  The characters whose glyph the font lacks - the ones InDesign draws as a pink box and the Missing Glyph preflight check lists - as Character objects in text order: of this story, of every story of this document, or of this text.
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [missing-glyphs.jsx](SAMPLES-2.md#missing-glyphsjsx)
  <details><summary>More</summary>

  Composed text is read from what InDesign drew, as the pink box is; overset text - which the preflight check does not look at - is checked against its font's characters, leaving out what InDesign draws itself (tab, return, em space, zero width space and the like). Text that is not drawn is in it too - overset text, hidden conditional text (its parent a HiddenText) and text deleted with Track Changes on (its parent a Change): parentTextFrames is empty for all three. An empty array when none is missing. Read-only.

  </details>

- **`kesName`** - Read/write, `String`  
  The document's name - its window's title, and the file name Save offers the first time.
  Samples: [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [demo-can-label.jsx](SAMPLES.md#demo-can-labeljsx), [demo-clipboard.jsx](SAMPLES.md#demo-clipboardjsx), [demo-digital-rain.jsx](SAMPLES.md#demo-digital-rainjsx), [demo-draw-a-path.jsx](SAMPLES.md#demo-draw-a-pathjsx), [demo-figures-into-words.jsx](SAMPLES.md#demo-figures-into-wordsjsx), [demo-font-metrics.jsx](SAMPLES.md#demo-font-metricsjsx), [demo-formula-shapes.jsx](SAMPLES.md#demo-formula-shapesjsx), [demo-grass-in-the-wind.jsx](SAMPLES.md#demo-grass-in-the-windjsx), [demo-helix.jsx](SAMPLES.md#demo-helixjsx), [demo-inks.jsx](SAMPLES.md#demo-inksjsx), [demo-koch-snowflake.jsx](SAMPLES.md#demo-koch-snowflakejsx), [demo-lens-over-text.jsx](SAMPLES.md#demo-lens-over-textjsx), [demo-letters-by-formula.jsx](SAMPLES.md#demo-letters-by-formulajsx), [demo-lights-along-a-path.jsx](SAMPLES.md#demo-lights-along-a-pathjsx), [demo-lock-stories.jsx](SAMPLES.md#demo-lock-storiesjsx), [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx), [demo-mass-game.jsx](SAMPLES.md#demo-mass-gamejsx), [demo-morph-shapes.jsx](SAMPLES.md#demo-morph-shapesjsx), [demo-path-lengths.jsx](SAMPLES.md#demo-path-lengthsjsx), [demo-picture-in-text.jsx](SAMPLES.md#demo-picture-in-textjsx), [demo-ripples-in-text.jsx](SAMPLES.md#demo-ripples-in-textjsx), [demo-sierpinski-text.jsx](SAMPLES.md#demo-sierpinski-textjsx), [demo-snowflake-text.jsx](SAMPLES.md#demo-snowflake-textjsx), [demo-soft-letters.jsx](SAMPLES.md#demo-soft-lettersjsx), [demo-solid-letters.jsx](SAMPLES.md#demo-solid-lettersjsx), [demo-story-direction.jsx](SAMPLES.md#demo-story-directionjsx), [demo-turning-shapes.jsx](SAMPLES.md#demo-turning-shapesjsx), [demo-unused-styles.jsx](SAMPLES.md#demo-unused-stylesjsx), [demo-words-in-the-grass.jsx](SAMPLES.md#demo-words-in-the-grassjsx), [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx)
  <details><summary>More</summary>

  Read, it is document.name; set, it names a document never saved ("Untitled-3" becomes "Price List") without saving it. A saved document's name is its file's: refused - save it under another name instead. One undo step.

  </details>

- **`kesObjectCounts`** - Read, `Array of (Array of (String | Number | Boolean) (5))`  
  Every kind of object this document's database holds - those the DOM shows and those it never does (InDesign's inner objects, what another plug-in or a missing one left) - counted: [[class, classId, count, plugIn, missing], ...], the most first. class is the object's boss as InDesign's code names it (kSplineItemBoss for a rectangle or a text frame, kTextStoryBoss for a story), or "0x" and its number in hex for a class this plug-in has no name for (one new in this version of InDesign, or another plug-in's); classId is that number. plugIn is the plug-in that owns the class: as the document records it (the names kesPlugInsWithData gives), else the running plug-in that supplies it; "" when neither is known. missing is true when the document records that plug-in as not running here - its objects are kept, and nothing here can read them.
  <details><summary>More</summary>

  Objects deleted but still held for undo are not counted (kesListObjects lists them). Counted again at each read, from the database alone: no object is made or changed. Read-only.

  </details>

- **`kesOverlappingItems([kesBy], [kesStroke], [kesTouch])`** - Method, returns `Array of (Any | Array of Any (2))`  
  On a document: every two items of a spread that overlap - [[a, b], ...]; on a spread or a master spread: that spread's alone.
  <details><summary>More</summary>

  On a page item: the items of its spread this one overlaps - [item, ...] (a group: what any item of it overlaps, its own items left out). A spread's items are read once and asked of a spatial index, so a thousand items take a moment where a script's own loops compare every item with every other. by "shape" (default): the paths themselves as they stand on the spread - curves, a compound path's holes (the nonzero rule), an open path as the line it is; "bounds": the boxes that enclose them. stroke true (default): the stroke's width counts - a shape reaches as far outside its path as its stroke's weight and alignment put it, a box is the one visibleBounds reads; false: the path alone (geometricBounds). touch false (default): an edge or a point in common is no overlap; true: it is. The items are the ones that hold a path - rectangles, ovals, polygons, lines, frames of text or of a graphic. A group is looked into and is not handed back itself; a frame's graphic and items anchored in text are not asked; guides are not; hidden and locked items and layers count. Items of different spreads are never compared, and a document's master spreads are not asked (ask an item of one). Not counted in a shape: a dash's gaps, arrowheads, effects, miter corners. Places are taken to a millionth of a point, so two items made to meet do not overlap by what arithmetic leaves. At most 20000 pairs. No window needed.

  `kesBy` (String, optional): "shape" (default): the paths themselves; "bounds": the boxes that enclose them.

  `kesStroke` (Boolean, optional): true (default): the stroke's width counts; false: the path alone.

  `kesTouch` (Boolean, optional): false (default): an edge or a point in common is no overlap; true: it is.

  Returns: a document: the pairs; a page item: the items it overlaps

  </details>

- **`kesPlugInsWithData`** - Read, `Array of (Array of (String | Boolean | KIDMCPPlugInImportance) (5))`  
  The plug-ins that have written into this document: [[name, version, missing, importance, company], ...]. missing is true when the plug-in is not running here. importance is KesPlugInImportance.CRITICAL (InDesign will not open the document without it), DEFAULT_VALUE (it warns) or IGNORE. version is the format of the plug-in's data in the document, not the plug-in's own.
  Samples: [plug-ins-report.jsx](SAMPLES-2.md#plug-ins-reportjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesQRCodes`** - Read, `Array of PageItem`  
  Every QR code of the document as the frame that holds it, one each, in the order InDesign's own object search walks them: parent pages, the pasteboard, groups, anchored and inline items, a table's graphic cells and hidden or locked layers included.
  Samples: [qr-codes-new-url.jsx](SAMPLES-2.md#qr-codes-new-urljsx)
  <details><summary>More</summary>

  A frame stays the same object when its QR code is made again, so set kesQRCodeContents or kesQRCodeColor on each as you go., not an empty array.

  </details>

- **`kesQuery(kesSql, [kesParameters])`** - Method, returns `Array of (Array of (Number or Number or String or NothingEnum))`  
  Answers one SQL statement that reads (SELECT or WITH ... SELECT) from this document's index: its numbers as tables kept in memory, nothing on disk.
  <details><summary>More</summary>

  Returns [[column names], [row], ...]: integers, reals, strings, and NothingEnum.NOTHING for NULL; at most 20000 rows (more is refused with the count - use LIMIT and OFFSET). Every table the statement names is read again first when the document changed since its last read (a command, an undo, a redo), through the DOM, and checked against what a script reads. The tables: select * from meta.tables, select * from meta.columns. before.<table> is each as it was before its last read; meta.changes (tbl, key, col, before, now) is what changed then. Lengths are in points. Writing, ATTACH and PRAGMA are refused; a statement stops after 10 s. Without this plug-in there is no such method.

  `kesSql` (String): The statement - select count(*) from items where overflows = 1.

  `kesParameters` (Array of (Number or Number or String or Boolean or NothingEnum), optional): The values for its ? marks, in order: numbers, strings, true or false, NothingEnum.NOTHING.

  Returns: the column names, then the rows

  </details>

- **`kesSelectedLinks`** - Read/write, `Array of Link`  
  The links selected in the Links panel while it shows this document, in the panel's order - what a script could not read ("is it possible to know what link is selected in the Links palette?" was answered no in 2009 and 2024).
  Samples: [links-panel-selection.jsx](SAMPLES-2.md#links-panel-selectionjsx), [select-then-read-the-panel.jsx](SAMPLES-2.md#select-then-read-the-paneljsx)
  <details><summary>More</summary>

  Empty when the panel is hidden, shows another document, or has nothing selected; a placed item selected on the layout selects its link there. Set it - an array of this document's links - to select those in the Links panel (the panel shown first when hidden; this document must be in front, as the panel shows the front document's links); [] selects none. Selecting there leaves the layout's selection as it is.

  </details>

- **`kesSelectedPages`** - Read/write, `Array of Page`  
  The pages selected in the Pages panel while it shows this document: the document's pages in their order, then any parent pages; a selected spread gives its pages.
  Samples: [export-selected-pages.jsx](SAMPLES.md#export-selected-pagesjsx), [select-pages-of-a-parent.jsx](SAMPLES-2.md#select-pages-of-a-parentjsx)
  <details><summary>More</summary>

  [] when none is, when the panel is not open or shows another document - the [None] row is no page. Set it - an array of this document's pages, or of its parent spreads' pages, not both (the panel holds one kind at a time, as clicks there do) - to select those in the Pages panel (the panel shown first when it is hidden; this document must be in front, as the panel shows the front document's pages); [] selects none. Selecting there leaves the layout's selection and the page in view as they are.

  </details>

- **`kesSpellingErrors`** - Read, `Array of (Array of (Text | KIDMCPSpellingErrorKind) (2))`  
  The words InDesign's spelling record marks - those Dynamic Spelling draws a wavy line under - as [text, kind] pairs in text order: of this story (its tables and footnotes too; notes, hidden conditional text and text deleted with Track Changes on left out), of every story of this document, or of this text (a word it touches counts whole: an insertion point inside a word gives the word; a text frame - read its texts[0], or its parentStory). kind is KesSpellingErrorKind.MISSPELLED, REPEATED (the two words as one), UNCAPITALIZED or UNCAPITALIZED_SENTENCE - each word checked in its own language's dictionary, as InDesign does (Japanese is recorded correct) - or UNCHECKED for text InDesign has not checked yet: it checks when it is idle, never while a script runs, and keeps no record at all of a story made while Edit > Spelling > Dynamic Spelling is off (app.spellPreferences.dynamicSpellCheck - turned on, it checks every open document within seconds).
  Samples: [list-spelling-errors.jsx](SAMPLES-2.md#list-spelling-errorsjsx)
  <details><summary>More</summary>

  Each text keeps to its words when text before it is edited, so the entries can be fixed in any order. Read-only.

  </details>

- **`kesStyleForShortcut(kesShortcut)`** - Method, returns `ParagraphStyle or CharacterStyle or CellStyle or TableStyle or ObjectStyle`  
  The style a keyboard shortcut applies now in this document - paragraph, character, cell, table or object style - or null when none has it.
  Samples: [style-shortcuts.jsx](SAMPLES-2.md#style-shortcutsjsx)
  <details><summary>More</summary>

  Two styles can hold one shortcut, each reading it back as its kesShortcut; InDesign applies the one that took it last, and this answers as InDesign finds it. The shortcut is read as kesShortcut takes it (Ctrl+Num 1, shift+alt+z, Ctrl+Space).

  `kesShortcut` (String): The shortcut, as kesShortcut spells it.

  Returns: the style, or null

  </details>

- **`kesTextCounts`** - Read, `Array of Number (16)`  
  The Info panel's counts of the document's stories or of this story, 16 numbers: the composed text's words, characters, lines, paragraphs, full-width, half-width, kana and kanji characters, then the same eight of the overset text.
  Samples: [count-words.jsx](SAMPLES.md#count-wordsjsx), [info-panel-counts.jsx](SAMPLES-2.md#info-panel-countsjsx)
  <details><summary>More</summary>

  A paragraph that runs on into the overset is counted once, where it ends (the Info panel shows it on both sides); an empty story counts nothing, and a story in no frame (document.xmlStories) is refused. The document is composed first. Read-only.

  </details>

- **`kesWordCount`** - Read, `Number`  
  The words in the document - every story a person can reach - or in this story, counted as InDesign's Info panel counts them: the overset text's too, and a story's footnotes and table cells.
  Samples: [count-words.jsx](SAMPLES.md#count-wordsjsx), [info-panel-counts.jsx](SAMPLES-2.md#info-panel-countsjsx)
  <details><summary>More</summary>

  A script's own count (words.length) cuts only at spaces, so a Japanese sentence reads as one word, and leaves the cells and footnotes out. kesTextCounts has the characters, lines and paragraphs, and keeps the overset apart. Only text in a frame is counted: a story in no frame (document.xmlStories - XML not placed yet) is refused. The document is composed first. Read-only.

  </details>

- **`kesXPath(kesExpression)`** - Method, returns `Array of (Any | String | NothingEnum)`  
  Asks this document an XPath 3.1 expression over the document's tree (the one Kohaku Find/Change's Find: XPath reads - spread > page > item > image, pasteboard; story > paragraph > span > run; styles by untranslated path) and returns what it finds as the document's objects, each once, in the order the expression gives them: a paragraph (without its return), a span, a run or a text node as a Text; a story, a spread, a page, a page item or an image as itself; a pasteboard as its spread.
  <details><summary>More</summary>

  Then the values it gives (numbers, strings, booleans) as strings. An attribute comes back as its element - its value: ! string(), as //paragraph[1]/@style ! string(). Change them back to front: a Text stands where it starts, and an edit before it moves it. At most 20000 objects and 16 values (more is refused with the count - narrow it, or take them in parts with position()). The tables it reads are read again first when the document changed; it stops after 20 s. It only reads. Without this plug-in there is no such method.

  `kesExpression` (String): The expression - //paragraph[@page = '2'][@style = 'Heading 1'].

  Returns: the objects found, then the values

  </details>

## Book

- **`kesLabels`** - Read, `Array of (Array of String (2))`  
  Every label this object holds, as [key, value] pairs: the Script Label panel's own (key "Label" - what label reads) first when there is one, then each one insertLabel(key, value) put here, in the order kept. extractLabel needs the key and nothing else lists them.
  Samples: [labels-of-selection.jsx](SAMPLES-2.md#labels-of-selectionjsx)
  <details><summary>More</summary>

  A key whose value is set to "" is gone. [] for none. On every object that has insertLabel - documents, books, tables and cells too. Read-only.

  </details>

- **`kesSelectedBookContents`** - Read/write, `Array of BookContent`  
  The chapters selected in the Book panel that shows this book, in the panel's order.
  Samples: [select-chapters-to-fix.jsx](SAMPLES-2.md#select-chapters-to-fixjsx)
  <details><summary>More</summary>

  Empty when none is selected or no Book panel shows the book (InDesign's own commands then take the whole book). Set it - an array of this book's bookContents - to select those chapters there, as clicks do; [] selects none. Its tab must be in front (app.kesFrontBook = this book): a tab behind another has no list of chapters to select in.

  </details>

## Page

- **`kesExportTIFF(kesTo, [kesOptions], [kesColorSpace], [kesBounds])`** - Method, returns `File`  
  Writes this page, spread or page item to a TIFF file - exportFile has no TIFF - and returns the File written; a file there already is replaced.
  Samples: [export-pages-as-images.jsx](SAMPLES.md#export-pages-as-imagesjsx)
  <details><summary>More</summary>

  A page is its own box (with useDocumentBleeds, out to the document's bleed) or the part of it given as bounds, a spread the box round its pages, a page item what the item prints, its stroke and effects with it, wherever it stands: on a page, on the pasteboard, in a group, anchored in text. Drawn as InDesign's own PNG export draws: composed first, images at full resolution, guides and frame edges left out, what does not print left out - non-printing items, hidden and non-printing layers (an item asked for by itself is drawn all the same) - and the paper not drawn: where nothing prints the picture is white, under a tinted [Paper] too. Its pixels are those of InDesign's own PNG export of the same thing, but for an item with an effect - a drop shadow, a glow, a feather - whose edge can stand a fraction of a pixel off and whose effect a few levels of 255 apart. The file is InDesign's own TIFF - LZW-compressed, its resolution written, the colour profile embedded. Nothing in the document changes: it is not marked modified and no undo step is made, and app.pngExportPreferences is neither read nor written. Refused in words, with nothing written: a folder that is not there, a file that cannot be written, a resolution out of range, bounds given to what is no page, an item that stands on no spread or is hidden, and with transparentBackground a picture too big to hold in memory.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How it is drawn, by the names of app.pngExportPreferences: exportResolution (dots per inch, 1 to 2400; 72 when left out), antiAlias (true), useDocumentBleeds (false; a page's and a spread's), simulateOverprint (false), transparentBackground (false: true leaves what nothing covers transparent - an alpha in the file as Photoshop saves transparency, the colour multiplied by it: Photoshop opens a transparent layer, InDesign places it transparent), pngColorSpace (PNGColorSpaceEnum.RGB or GRAY). The preferences' other names are a PNG file's own and are let pass, so app.pngExportPreferences.properties can be given whole. A name the preferences do not have is dropped by InDesign before it is read here, without a word - mind the spelling.

  `kesColorSpace` (EPSExColorSpace or PNGExportColorSpace or String, optional): EPSColorSpace.RGB (when left out), CMYK or GRAY - PNGColorSpaceEnum's and JpegColorSpaceEnum's members are the same ones - or the words "RGB", "CMYK" or "Gray"; over the options' pngColorSpace. CMYK is the document's CMYK; where transparency is on the spread its numbers are those of the flattened spread.

  `kesBounds` (Any, optional): A page's only: the part of the page that is written - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file written

  </details>

- **`kesExportWebP(kesTo, [kesOptions], [kesQuality], [kesLossless], [kesBounds])`** - Method, returns `File`  
  Writes this page, spread or page item to a WebP file - exportFile has no WebP - and returns the File written; a file there already is replaced.
  Samples: [export-pages-as-images.jsx](SAMPLES.md#export-pages-as-imagesjsx)
  <details><summary>More</summary>

  What is drawn, and how, is kesExportTIFF's: a page's own box (or out to the bleed, or the part of it given as bounds), the box round a spread's pages, what a page item prints, drawn as InDesign's own PNG export draws. Encoded inside this plug-in by libwebp: lossy by default, at a quality, or lossless - then the file holds the pixels of InDesign's own PNG export of the same thing (but for an item with an effect, as kesExportTIFF says), and is smaller. Always RGB, the document's RGB, with no colour profile in the file; with transparentBackground it has an alpha. A WebP holds a side of 16383 pixels at the most: past that the call is refused with the resolution that fits. Nothing in the document changes: it is not marked modified and no undo step is made, and app.pngExportPreferences is neither read nor written. Refused in words, with nothing written: a folder that is not there, a file that cannot be written, a resolution or a quality out of range, bounds given to what is no page, an item that stands on no spread or is hidden, a picture too big to hold in memory.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How it is drawn, by the names of app.pngExportPreferences: exportResolution (dots per inch, 1 to 2400; 72 when left out), antiAlias (true), useDocumentBleeds (false; a page's and a spread's), simulateOverprint (false), transparentBackground (false: true leaves what nothing covers transparent). The preferences' other names are let pass - pngColorSpace too, a WebP being RGB - so app.pngExportPreferences.properties can be given whole. A name the preferences do not have is dropped by InDesign before it is read here, without a word - mind the spelling.

  `kesQuality` (Number, optional): 0 to 100; 80 when left out. Lossy: the picture's quality - higher is nearer the page, and a bigger file. Lossless: how hard the file is compressed - the picture is the same, higher is a smaller file and takes longer.

  `kesLossless` (Boolean, optional): true: every pixel is kept. false (when left out): lossy.

  `kesBounds` (Any, optional): A page's only: the part of the page that is written - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file written

  </details>

- **`kesGridStartingPoint`** - Read/write, `String`  
  Where the page's layout grid starts, as an IDML spells it: TopOutside, TopInside, BottomOutside, BottomInside, CenterVertical, CenterHorizontal or CenterCompletely - the Layout Grid dialog's starting point, which the scripting DOM has no name for (an IDML's Page/@GridStartingPoint).
  Samples: [page-layout-grid.jsx](SAMPLES-2.md#page-layout-gridjsx)
  <details><summary>More</summary>

  Setting it is one undo step, InDesign's own; any other word is refused with the seven named.

  </details>

- **`kesInksAt(kesPoint)`** - Method, returns `Array of Number (4)`  
  The CMYK this point of the page prints, [C, M, Y, K] in whole percents - a placed image's own values, overprints and transparency put together - read as Kohaku Change Marker's Alt read reads it (a 2 pt square at 300 dpi, its middle), so the two give one number for one point.
  Samples: [demo-inks.jsx](SAMPLES.md#demo-inksjsx), [inks-at-item-middles.jsx](SAMPLES-2.md#inks-at-item-middlesjsx), [inks-under-the-pointer.jsx](SAMPLES-2.md#inks-under-the-pointerjsx)
  <details><summary>More</summary>

  What does not print is not read: non-printing items, and hidden or non-printing layers. Nothing in the document changes.

  `kesPoint` (Any): [x, y] where geometricBounds measures - the rulers' coordinates, in the script's units (or strings with a unit, "20mm"); or [page, x, y] from that page's top-left, with this page - app.kesPointer's answer as it is.

  Returns: [C, M, Y, K]

  </details>

- **`kesPixelHash([kesBounds], [kesDpi])`** - Method, returns `String`  
  A hash of how this page - or an area of it - prints, as 16 hex digits: rendered as kesInksAt renders it (CMYK, overprints and transparency put together, what does not print and this plug-in's own marks left out) and its pixels hashed (FNV-1a, 64 bits).
  Samples: [update-links-and-compare.jsx](SAMPLES-2.md#update-links-and-comparejsx)
  <details><summary>More</summary>

  The same look gives the same hash: take one before a script and one after to know whether the page LOOKS different - a story composed again, a font put in for a missing one or a link brought up to date changes how it looks and no value a script reads. The document's modified state is kept. Not undoable: it changes nothing.

  `kesBounds` (Any, optional): The area: [y1, x1, y2, x2] where geometricBounds measures - an item's geometricBounds as it is, in the script's units (or strings with a unit, "20mm"). The page's own box when left out.

  `kesDpi` (Number, optional): The resolution it is rendered at, 36 to 300 (72 when left out): finer finds smaller changes, and takes longer.

  Returns: the hash, 16 hex digits

  </details>

- **`kesPixelHashGrid([kesCols], [kesRows], [kesDpi])`** - Method, returns `Array of String`  
  The page's own box cut into cols x rows tiles, each tile's hash as kesPixelHash gives it, row by row from the page's top-left: tile i is column i % cols, row Math.floor(i / cols).
  Samples: [look-changes.jsx](SAMPLES-2.md#look-changesjsx), [pages-that-look-different.jsx](SAMPLES-2.md#pages-that-look-differentjsx), [remember-page-looks.jsx](SAMPLES-2.md#remember-page-looksjsx)
  <details><summary>More</summary>

  Take one before a script and one after: the tiles whose hashes differ are where the page looks different. Not undoable: it changes nothing.

  `kesCols` (Number, optional): Tiles across, 1 to 64 (8 when left out).

  `kesRows` (Number, optional): Tiles down, 1 to 64 (8 when left out).

  `kesDpi` (Number, optional): The resolution it is rendered at, 36 to 300 (72 when left out).

  Returns: the tiles' hashes, row by row

  </details>

- **`kesPlaceSVG(kesSource, [kesOrigin])`** - Method, returns `PageItem`  
  Draws an SVG - its text, or its file - as InDesign's own paths on this page, in the document's active layer: every shape a path item (a compound path for a shape of several paths), every group of two or more a group, painted as the SVG says - fill and stroke colours (as unnamed colours, no swatch added), stroke weight, caps, joins and miter limit, the even-odd fill rule (which a script cannot set), and the object's, the fill's and the stroke's opacity.
  <details><summary>More</summary>

  Read: path data of every command, rect (rounded), circle, ellipse, line, polyline, polygon, use, transforms, viewBox and preserveAspectRatio, style attributes and style sheets (element, class and id rules). Not drawn, and said: text, images and other content; a gradient is drawn flat in its first colour; clip-path, mask, filter and markers are left out. One SVG pixel is one point - the size InDesign places an SVG at. What was drawn and what was not is in the made item's label kesSvgReport (item.extractLabel("kesSvgReport")). One undo step, Place SVG as Paths. Refused in words: text that is no SVG, a file not there, an SVG that draws nothing, a locked active layer.

  `kesSource` (String or File): The SVG: its text (beginning with '<'), a File, or the file's full Windows path (what File.fsName gives).

  `kesOrigin` (Array of Measurement (2), optional): Where the SVG's top-left goes: [x, y] as the rulers give it, in the script's units (strings such as "20mm" too). The page's top-left when left out.

  Returns: the item made: one path item, or a group of what the SVG holds

  </details>

- **`kesRecordWebP(kesTo, [kesOptions], [kesQuality], [kesLossless], [kesLoops], [kesBounds])`** - Method, returns `File`  
  Begins recording this page, spread or page item as an animated WebP - a moving picture a browser plays as it plays an animated GIF, in full colour and a smaller file.
  Samples: [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx)
  <details><summary>More</summary>

  From now on every app.kesShowNow(milliseconds) draws it once more into the animation, as a frame shown for those milliseconds (40 when none are given), and app.kesRecordEnd() writes the file. So a script that moves something and shows each step with kesShowNow - a demo's loop - is recorded by one line before the loop and one after it. What is drawn, and how, is kesExportWebP's, by the same options; its area - a part of a page, where bounds is given - is the one it has when the recording begins, and the frames are opaque (transparentBackground is not read). One recording at a time: beginning another lets go of one not yet ended, and nothing is written of it - and a recording ends with the script that began it (an app.doScript is one): one that script leaves going (it threw, somebody stopped it) is let go of the same way. A frame holds 4096 x 4096 pixels at the most. Nothing in the document changes. What goes wrong on the way - the document closed, what is recorded deleted, a frame that cannot be drawn - is said by kesRecordEnd, and stops the recording. Refused in words: what kesExportWebP refuses, loops out of range, and a frame of more pixels than that (with the resolution that fits).

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How each frame is drawn, by the names of app.pngExportPreferences, as kesExportWebP's: exportResolution (72 when left out), antiAlias, useDocumentBleeds, simulateOverprint.

  `kesQuality` (Number, optional): 0 to 100; 80 when left out. Lossy: each frame's quality. Lossless: how hard the file is compressed.

  `kesLossless` (Boolean, optional): true: every pixel of every frame is kept. false (when left out): lossy.

  `kesLoops` (Number, optional): How many times the animation plays: a whole number, 0 to 65535. 0 (when left out): for ever.

  `kesBounds` (Any, optional): A page's only: the part of the page that is recorded - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file app.kesRecordEnd will write

  </details>

- **`kesUseMasterGrid`** - Read/write, `Boolean`  
  Whether the page's layout grid is its master's (true: the page follows the master's grid) or its own (false: the grid the page holds itself) - what an IDML writes as the page's UseMasterGrid, and the scripting DOM has no name for.
  Samples: [page-layout-grid.jsx](SAMPLES-2.md#page-layout-gridjsx)
  <details><summary>More</summary>

  Setting it is one undo step, InDesign's own. Refused in words on a page with no layout grid of its own to hold.

  </details>

- **`kesUsesTransparency`** - Read, `Boolean`  
  Whether what prints here uses transparency - what the Pages panel marks with its checkerboard, and what flattening deals with when the document is printed or exported to PDF/X-1a: on a spread, anything on it (its pasteboard too) that prints, its masters' items included; on a page, what prints within the page's bounds, its master's items included; on a page item, the item itself (its opacity, blend mode and effects, its stroke's, fill's and text's, a placed graphic's own transparency).
  Samples: [pages-that-use-transparency.jsx](SAMPLES-2.md#pages-that-use-transparencyjsx)
  <details><summary>More</summary>

  Hidden and non-printing layers do not count on a spread or a page. InDesign's own answer (the document's transparency manager); a script has to read every item's transparency settings and its masters'. pdf.kesHasTransparency is another question: whether a placed PDF's content holds transparency. Read-only.

  </details>

## Spread

- **`kesDuplicateItems([kesTolerance])`** - Method, returns `Array of (Array of Any)`  
  On a document (or one spread, or one master spread): the items of a spread that stand in the same place, in groups of two or more: [[item, item, ...], ...] - the four sides of their paths' boxes (geometricBounds, as they stand on the spread) agree within the tolerance.
  <details><summary>More</summary>

  What they are is not compared: a text frame over a rectangle of the same size is a group too - compare what you need of each (its class, its contents, its fill). The items asked are the ones kesOverlappingItems asks. No window needed.

  `kesTolerance` (Measurement, optional): How far a side may differ, in the script's units (a string such as "0.1mm" too; a hundredth of a point when left out).

  Returns: the groups, spread by spread

  </details>

- **`kesExportTIFF(kesTo, [kesOptions], [kesColorSpace], [kesBounds])`** - Method, returns `File`  
  Writes this page, spread or page item to a TIFF file - exportFile has no TIFF - and returns the File written; a file there already is replaced.
  Samples: [export-pages-as-images.jsx](SAMPLES.md#export-pages-as-imagesjsx)
  <details><summary>More</summary>

  A page is its own box (with useDocumentBleeds, out to the document's bleed) or the part of it given as bounds, a spread the box round its pages, a page item what the item prints, its stroke and effects with it, wherever it stands: on a page, on the pasteboard, in a group, anchored in text. Drawn as InDesign's own PNG export draws: composed first, images at full resolution, guides and frame edges left out, what does not print left out - non-printing items, hidden and non-printing layers (an item asked for by itself is drawn all the same) - and the paper not drawn: where nothing prints the picture is white, under a tinted [Paper] too. Its pixels are those of InDesign's own PNG export of the same thing, but for an item with an effect - a drop shadow, a glow, a feather - whose edge can stand a fraction of a pixel off and whose effect a few levels of 255 apart. The file is InDesign's own TIFF - LZW-compressed, its resolution written, the colour profile embedded. Nothing in the document changes: it is not marked modified and no undo step is made, and app.pngExportPreferences is neither read nor written. Refused in words, with nothing written: a folder that is not there, a file that cannot be written, a resolution out of range, bounds given to what is no page, an item that stands on no spread or is hidden, and with transparentBackground a picture too big to hold in memory.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How it is drawn, by the names of app.pngExportPreferences: exportResolution (dots per inch, 1 to 2400; 72 when left out), antiAlias (true), useDocumentBleeds (false; a page's and a spread's), simulateOverprint (false), transparentBackground (false: true leaves what nothing covers transparent - an alpha in the file as Photoshop saves transparency, the colour multiplied by it: Photoshop opens a transparent layer, InDesign places it transparent), pngColorSpace (PNGColorSpaceEnum.RGB or GRAY). The preferences' other names are a PNG file's own and are let pass, so app.pngExportPreferences.properties can be given whole. A name the preferences do not have is dropped by InDesign before it is read here, without a word - mind the spelling.

  `kesColorSpace` (EPSExColorSpace or PNGExportColorSpace or String, optional): EPSColorSpace.RGB (when left out), CMYK or GRAY - PNGColorSpaceEnum's and JpegColorSpaceEnum's members are the same ones - or the words "RGB", "CMYK" or "Gray"; over the options' pngColorSpace. CMYK is the document's CMYK; where transparency is on the spread its numbers are those of the flattened spread.

  `kesBounds` (Any, optional): A page's only: the part of the page that is written - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file written

  </details>

- **`kesExportWebP(kesTo, [kesOptions], [kesQuality], [kesLossless], [kesBounds])`** - Method, returns `File`  
  Writes this page, spread or page item to a WebP file - exportFile has no WebP - and returns the File written; a file there already is replaced.
  Samples: [export-pages-as-images.jsx](SAMPLES.md#export-pages-as-imagesjsx)
  <details><summary>More</summary>

  What is drawn, and how, is kesExportTIFF's: a page's own box (or out to the bleed, or the part of it given as bounds), the box round a spread's pages, what a page item prints, drawn as InDesign's own PNG export draws. Encoded inside this plug-in by libwebp: lossy by default, at a quality, or lossless - then the file holds the pixels of InDesign's own PNG export of the same thing (but for an item with an effect, as kesExportTIFF says), and is smaller. Always RGB, the document's RGB, with no colour profile in the file; with transparentBackground it has an alpha. A WebP holds a side of 16383 pixels at the most: past that the call is refused with the resolution that fits. Nothing in the document changes: it is not marked modified and no undo step is made, and app.pngExportPreferences is neither read nor written. Refused in words, with nothing written: a folder that is not there, a file that cannot be written, a resolution or a quality out of range, bounds given to what is no page, an item that stands on no spread or is hidden, a picture too big to hold in memory.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How it is drawn, by the names of app.pngExportPreferences: exportResolution (dots per inch, 1 to 2400; 72 when left out), antiAlias (true), useDocumentBleeds (false; a page's and a spread's), simulateOverprint (false), transparentBackground (false: true leaves what nothing covers transparent). The preferences' other names are let pass - pngColorSpace too, a WebP being RGB - so app.pngExportPreferences.properties can be given whole. A name the preferences do not have is dropped by InDesign before it is read here, without a word - mind the spelling.

  `kesQuality` (Number, optional): 0 to 100; 80 when left out. Lossy: the picture's quality - higher is nearer the page, and a bigger file. Lossless: how hard the file is compressed - the picture is the same, higher is a smaller file and takes longer.

  `kesLossless` (Boolean, optional): true: every pixel is kept. false (when left out): lossy.

  `kesBounds` (Any, optional): A page's only: the part of the page that is written - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file written

  </details>

- **`kesItemsLeaving([kesEdge], [kesOutsideToo], [kesStroke])`** - Method, returns `Array of Any`  
  On a document (or one spread, or one master spread): the items that are not wholly inside their spread's pages: the ones that cross the edge - and, with outsideToo, the ones wholly outside it (on the pasteboard). edge "page" (default): the box that encloses the spread's pages; "bleed": that box with the document's bleed around it; "slug": with its slug.
  <details><summary>More</summary>

  An item across the spine of two facing pages leaves nothing. By the items' boxes, as they stand on the spread (a turned item's box encloses it): stroke true (default) the box visibleBounds reads, false the path's (geometricBounds). The items asked are the ones kesOverlappingItems asks. At most 20000. No window needed.

  `kesEdge` (String, optional): "page" (default), "bleed" or "slug".

  `kesOutsideToo` (Boolean, optional): true: the items wholly outside the edge too (false when left out).

  `kesStroke` (Boolean, optional): true (default): the stroke's width counts; false: the path alone.

  Returns: the items, spread by spread

  </details>

- **`kesOverlappingItems([kesBy], [kesStroke], [kesTouch])`** - Method, returns `Array of (Any | Array of Any (2))`  
  On a document: every two items of a spread that overlap - [[a, b], ...]; on a spread or a master spread: that spread's alone.
  <details><summary>More</summary>

  On a page item: the items of its spread this one overlaps - [item, ...] (a group: what any item of it overlaps, its own items left out). A spread's items are read once and asked of a spatial index, so a thousand items take a moment where a script's own loops compare every item with every other. by "shape" (default): the paths themselves as they stand on the spread - curves, a compound path's holes (the nonzero rule), an open path as the line it is; "bounds": the boxes that enclose them. stroke true (default): the stroke's width counts - a shape reaches as far outside its path as its stroke's weight and alignment put it, a box is the one visibleBounds reads; false: the path alone (geometricBounds). touch false (default): an edge or a point in common is no overlap; true: it is. The items are the ones that hold a path - rectangles, ovals, polygons, lines, frames of text or of a graphic. A group is looked into and is not handed back itself; a frame's graphic and items anchored in text are not asked; guides are not; hidden and locked items and layers count. Items of different spreads are never compared, and a document's master spreads are not asked (ask an item of one). Not counted in a shape: a dash's gaps, arrowheads, effects, miter corners. Places are taken to a millionth of a point, so two items made to meet do not overlap by what arithmetic leaves. At most 20000 pairs. No window needed.

  `kesBy` (String, optional): "shape" (default): the paths themselves; "bounds": the boxes that enclose them.

  `kesStroke` (Boolean, optional): true (default): the stroke's width counts; false: the path alone.

  `kesTouch` (Boolean, optional): false (default): an edge or a point in common is no overlap; true: it is.

  Returns: a document: the pairs; a page item: the items it overlaps

  </details>

- **`kesRecordWebP(kesTo, [kesOptions], [kesQuality], [kesLossless], [kesLoops], [kesBounds])`** - Method, returns `File`  
  Begins recording this page, spread or page item as an animated WebP - a moving picture a browser plays as it plays an animated GIF, in full colour and a smaller file.
  Samples: [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx)
  <details><summary>More</summary>

  From now on every app.kesShowNow(milliseconds) draws it once more into the animation, as a frame shown for those milliseconds (40 when none are given), and app.kesRecordEnd() writes the file. So a script that moves something and shows each step with kesShowNow - a demo's loop - is recorded by one line before the loop and one after it. What is drawn, and how, is kesExportWebP's, by the same options; its area - a part of a page, where bounds is given - is the one it has when the recording begins, and the frames are opaque (transparentBackground is not read). One recording at a time: beginning another lets go of one not yet ended, and nothing is written of it - and a recording ends with the script that began it (an app.doScript is one): one that script leaves going (it threw, somebody stopped it) is let go of the same way. A frame holds 4096 x 4096 pixels at the most. Nothing in the document changes. What goes wrong on the way - the document closed, what is recorded deleted, a frame that cannot be drawn - is said by kesRecordEnd, and stops the recording. Refused in words: what kesExportWebP refuses, loops out of range, and a frame of more pixels than that (with the resolution that fits).

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How each frame is drawn, by the names of app.pngExportPreferences, as kesExportWebP's: exportResolution (72 when left out), antiAlias, useDocumentBleeds, simulateOverprint.

  `kesQuality` (Number, optional): 0 to 100; 80 when left out. Lossy: each frame's quality. Lossless: how hard the file is compressed.

  `kesLossless` (Boolean, optional): true: every pixel of every frame is kept. false (when left out): lossy.

  `kesLoops` (Number, optional): How many times the animation plays: a whole number, 0 to 65535. 0 (when left out): for ever.

  `kesBounds` (Any, optional): A page's only: the part of the page that is recorded - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file app.kesRecordEnd will write

  </details>

- **`kesUsesTransparency`** - Read, `Boolean`  
  Whether what prints here uses transparency - what the Pages panel marks with its checkerboard, and what flattening deals with when the document is printed or exported to PDF/X-1a: on a spread, anything on it (its pasteboard too) that prints, its masters' items included; on a page, what prints within the page's bounds, its master's items included; on a page item, the item itself (its opacity, blend mode and effects, its stroke's, fill's and text's, a placed graphic's own transparency).
  Samples: [pages-that-use-transparency.jsx](SAMPLES-2.md#pages-that-use-transparencyjsx)
  <details><summary>More</summary>

  Hidden and non-printing layers do not count on a spread or a page. InDesign's own answer (the document's transparency manager); a script has to read every item's transparency settings and its masters'. pdf.kesHasTransparency is another question: whether a placed PDF's content holds transparency. Read-only.

  </details>

## MasterSpread

- **`kesDuplicateItems([kesTolerance])`** - Method, returns `Array of (Array of Any)`  
  On a document (or one spread, or one master spread): the items of a spread that stand in the same place, in groups of two or more: [[item, item, ...], ...] - the four sides of their paths' boxes (geometricBounds, as they stand on the spread) agree within the tolerance.
  <details><summary>More</summary>

  What they are is not compared: a text frame over a rectangle of the same size is a group too - compare what you need of each (its class, its contents, its fill). The items asked are the ones kesOverlappingItems asks. No window needed.

  `kesTolerance` (Measurement, optional): How far a side may differ, in the script's units (a string such as "0.1mm" too; a hundredth of a point when left out).

  Returns: the groups, spread by spread

  </details>

- **`kesExportTIFF(kesTo, [kesOptions], [kesColorSpace], [kesBounds])`** - Method, returns `File`  
  Writes this page, spread or page item to a TIFF file - exportFile has no TIFF - and returns the File written; a file there already is replaced.
  Samples: [export-pages-as-images.jsx](SAMPLES.md#export-pages-as-imagesjsx)
  <details><summary>More</summary>

  A page is its own box (with useDocumentBleeds, out to the document's bleed) or the part of it given as bounds, a spread the box round its pages, a page item what the item prints, its stroke and effects with it, wherever it stands: on a page, on the pasteboard, in a group, anchored in text. Drawn as InDesign's own PNG export draws: composed first, images at full resolution, guides and frame edges left out, what does not print left out - non-printing items, hidden and non-printing layers (an item asked for by itself is drawn all the same) - and the paper not drawn: where nothing prints the picture is white, under a tinted [Paper] too. Its pixels are those of InDesign's own PNG export of the same thing, but for an item with an effect - a drop shadow, a glow, a feather - whose edge can stand a fraction of a pixel off and whose effect a few levels of 255 apart. The file is InDesign's own TIFF - LZW-compressed, its resolution written, the colour profile embedded. Nothing in the document changes: it is not marked modified and no undo step is made, and app.pngExportPreferences is neither read nor written. Refused in words, with nothing written: a folder that is not there, a file that cannot be written, a resolution out of range, bounds given to what is no page, an item that stands on no spread or is hidden, and with transparentBackground a picture too big to hold in memory.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How it is drawn, by the names of app.pngExportPreferences: exportResolution (dots per inch, 1 to 2400; 72 when left out), antiAlias (true), useDocumentBleeds (false; a page's and a spread's), simulateOverprint (false), transparentBackground (false: true leaves what nothing covers transparent - an alpha in the file as Photoshop saves transparency, the colour multiplied by it: Photoshop opens a transparent layer, InDesign places it transparent), pngColorSpace (PNGColorSpaceEnum.RGB or GRAY). The preferences' other names are a PNG file's own and are let pass, so app.pngExportPreferences.properties can be given whole. A name the preferences do not have is dropped by InDesign before it is read here, without a word - mind the spelling.

  `kesColorSpace` (EPSExColorSpace or PNGExportColorSpace or String, optional): EPSColorSpace.RGB (when left out), CMYK or GRAY - PNGColorSpaceEnum's and JpegColorSpaceEnum's members are the same ones - or the words "RGB", "CMYK" or "Gray"; over the options' pngColorSpace. CMYK is the document's CMYK; where transparency is on the spread its numbers are those of the flattened spread.

  `kesBounds` (Any, optional): A page's only: the part of the page that is written - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file written

  </details>

- **`kesExportWebP(kesTo, [kesOptions], [kesQuality], [kesLossless], [kesBounds])`** - Method, returns `File`  
  Writes this page, spread or page item to a WebP file - exportFile has no WebP - and returns the File written; a file there already is replaced.
  Samples: [export-pages-as-images.jsx](SAMPLES.md#export-pages-as-imagesjsx)
  <details><summary>More</summary>

  What is drawn, and how, is kesExportTIFF's: a page's own box (or out to the bleed, or the part of it given as bounds), the box round a spread's pages, what a page item prints, drawn as InDesign's own PNG export draws. Encoded inside this plug-in by libwebp: lossy by default, at a quality, or lossless - then the file holds the pixels of InDesign's own PNG export of the same thing (but for an item with an effect, as kesExportTIFF says), and is smaller. Always RGB, the document's RGB, with no colour profile in the file; with transparentBackground it has an alpha. A WebP holds a side of 16383 pixels at the most: past that the call is refused with the resolution that fits. Nothing in the document changes: it is not marked modified and no undo step is made, and app.pngExportPreferences is neither read nor written. Refused in words, with nothing written: a folder that is not there, a file that cannot be written, a resolution or a quality out of range, bounds given to what is no page, an item that stands on no spread or is hidden, a picture too big to hold in memory.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How it is drawn, by the names of app.pngExportPreferences: exportResolution (dots per inch, 1 to 2400; 72 when left out), antiAlias (true), useDocumentBleeds (false; a page's and a spread's), simulateOverprint (false), transparentBackground (false: true leaves what nothing covers transparent). The preferences' other names are let pass - pngColorSpace too, a WebP being RGB - so app.pngExportPreferences.properties can be given whole. A name the preferences do not have is dropped by InDesign before it is read here, without a word - mind the spelling.

  `kesQuality` (Number, optional): 0 to 100; 80 when left out. Lossy: the picture's quality - higher is nearer the page, and a bigger file. Lossless: how hard the file is compressed - the picture is the same, higher is a smaller file and takes longer.

  `kesLossless` (Boolean, optional): true: every pixel is kept. false (when left out): lossy.

  `kesBounds` (Any, optional): A page's only: the part of the page that is written - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file written

  </details>

- **`kesItemsLeaving([kesEdge], [kesOutsideToo], [kesStroke])`** - Method, returns `Array of Any`  
  On a document (or one spread, or one master spread): the items that are not wholly inside their spread's pages: the ones that cross the edge - and, with outsideToo, the ones wholly outside it (on the pasteboard). edge "page" (default): the box that encloses the spread's pages; "bleed": that box with the document's bleed around it; "slug": with its slug.
  <details><summary>More</summary>

  An item across the spine of two facing pages leaves nothing. By the items' boxes, as they stand on the spread (a turned item's box encloses it): stroke true (default) the box visibleBounds reads, false the path's (geometricBounds). The items asked are the ones kesOverlappingItems asks. At most 20000. No window needed.

  `kesEdge` (String, optional): "page" (default), "bleed" or "slug".

  `kesOutsideToo` (Boolean, optional): true: the items wholly outside the edge too (false when left out).

  `kesStroke` (Boolean, optional): true (default): the stroke's width counts; false: the path alone.

  Returns: the items, spread by spread

  </details>

- **`kesOverlappingItems([kesBy], [kesStroke], [kesTouch])`** - Method, returns `Array of (Any | Array of Any (2))`  
  On a document: every two items of a spread that overlap - [[a, b], ...]; on a spread or a master spread: that spread's alone.
  <details><summary>More</summary>

  On a page item: the items of its spread this one overlaps - [item, ...] (a group: what any item of it overlaps, its own items left out). A spread's items are read once and asked of a spatial index, so a thousand items take a moment where a script's own loops compare every item with every other. by "shape" (default): the paths themselves as they stand on the spread - curves, a compound path's holes (the nonzero rule), an open path as the line it is; "bounds": the boxes that enclose them. stroke true (default): the stroke's width counts - a shape reaches as far outside its path as its stroke's weight and alignment put it, a box is the one visibleBounds reads; false: the path alone (geometricBounds). touch false (default): an edge or a point in common is no overlap; true: it is. The items are the ones that hold a path - rectangles, ovals, polygons, lines, frames of text or of a graphic. A group is looked into and is not handed back itself; a frame's graphic and items anchored in text are not asked; guides are not; hidden and locked items and layers count. Items of different spreads are never compared, and a document's master spreads are not asked (ask an item of one). Not counted in a shape: a dash's gaps, arrowheads, effects, miter corners. Places are taken to a millionth of a point, so two items made to meet do not overlap by what arithmetic leaves. At most 20000 pairs. No window needed.

  `kesBy` (String, optional): "shape" (default): the paths themselves; "bounds": the boxes that enclose them.

  `kesStroke` (Boolean, optional): true (default): the stroke's width counts; false: the path alone.

  `kesTouch` (Boolean, optional): false (default): an edge or a point in common is no overlap; true: it is.

  Returns: a document: the pairs; a page item: the items it overlaps

  </details>

- **`kesRecordWebP(kesTo, [kesOptions], [kesQuality], [kesLossless], [kesLoops], [kesBounds])`** - Method, returns `File`  
  Begins recording this page, spread or page item as an animated WebP - a moving picture a browser plays as it plays an animated GIF, in full colour and a smaller file.
  Samples: [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx)
  <details><summary>More</summary>

  From now on every app.kesShowNow(milliseconds) draws it once more into the animation, as a frame shown for those milliseconds (40 when none are given), and app.kesRecordEnd() writes the file. So a script that moves something and shows each step with kesShowNow - a demo's loop - is recorded by one line before the loop and one after it. What is drawn, and how, is kesExportWebP's, by the same options; its area - a part of a page, where bounds is given - is the one it has when the recording begins, and the frames are opaque (transparentBackground is not read). One recording at a time: beginning another lets go of one not yet ended, and nothing is written of it - and a recording ends with the script that began it (an app.doScript is one): one that script leaves going (it threw, somebody stopped it) is let go of the same way. A frame holds 4096 x 4096 pixels at the most. Nothing in the document changes. What goes wrong on the way - the document closed, what is recorded deleted, a frame that cannot be drawn - is said by kesRecordEnd, and stops the recording. Refused in words: what kesExportWebP refuses, loops out of range, and a frame of more pixels than that (with the resolution that fits).

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How each frame is drawn, by the names of app.pngExportPreferences, as kesExportWebP's: exportResolution (72 when left out), antiAlias, useDocumentBleeds, simulateOverprint.

  `kesQuality` (Number, optional): 0 to 100; 80 when left out. Lossy: each frame's quality. Lossless: how hard the file is compressed.

  `kesLossless` (Boolean, optional): true: every pixel of every frame is kept. false (when left out): lossy.

  `kesLoops` (Number, optional): How many times the animation plays: a whole number, 0 to 65535. 0 (when left out): for ever.

  `kesBounds` (Any, optional): A page's only: the part of the page that is recorded - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file app.kesRecordEnd will write

  </details>

- **`kesUsesTransparency`** - Read, `Boolean`  
  Whether what prints here uses transparency - what the Pages panel marks with its checkerboard, and what flattening deals with when the document is printed or exported to PDF/X-1a: on a spread, anything on it (its pasteboard too) that prints, its masters' items included; on a page, what prints within the page's bounds, its master's items included; on a page item, the item itself (its opacity, blend mode and effects, its stroke's, fill's and text's, a placed graphic's own transparency).
  Samples: [pages-that-use-transparency.jsx](SAMPLES-2.md#pages-that-use-transparencyjsx)
  <details><summary>More</summary>

  Hidden and non-printing layers do not count on a spread or a page. InDesign's own answer (the document's transparency manager); a script has to read every item's transparency settings and its masters'. pdf.kesHasTransparency is another question: whether a placed PDF's content holds transparency. Read-only.

  </details>

## PageItem

- **`kesColorsAt(kesPlaces)`** - Method, returns `Array of (Array of Number (5))`  
  What this page item - a frame with an image, a shape, a group: a picture - draws at the places given: [[red, green, blue, cover, dark], ...], one for each place in the order given.
  Samples: [halftone-dots-from-picture.jsx](SAMPLES-2.md#halftone-dots-from-picturejsx), [picture-as-a-table.jsx](SAMPLES-2.md#picture-as-a-tablejsx), [wave-lines-from-picture.jsx](SAMPLES-2.md#wave-lines-from-picturejsx)
  <details><summary>More</summary>

  A place is [x, y], a point, or [x, y, width, height], a box with x and y its middle - as the rulers give them, in the script's units. red, green and blue are the place's colour as it shows on white paper, 0 to 255, the mean over the box; cover is how much of it the item draws on, 0 to 1; dark how dark it shows on white paper, 0 the paper's white to 1 black. A place off the item is the paper: 255, 255, 255, 0, 0. The item is drawn once by itself, as it prints, however many places are asked - for a script that makes something of a picture: a table's cells or a grid of shapes given its colours, dots as large as the picture is dark, lines that swell where it is. Nothing in the document changes. At the most 100000 places a call. Refused in words: an item with no size, places that are not arrays of two or four numbers.

  `kesPlaces` (Array of (Array of (Measurement | Number))): The places: an array of [x, y] or [x, y, width, height], as the rulers give them.

  Returns: what the item draws at each place: [[red, green, blue, cover, dark], ...]

  </details>

- **`kesContains(kesPoint, [kesPart])`** - Method, returns `Boolean`  
  Whether a point is inside this item's shape, from its path as it stands on the spread - exactly: the selection tool's hit test (layoutWindow.kesItemAt) takes a pixel or two around, and the bounding boxes nothing of the shape. part "fill": in the area the path encloses, filled or not (a compound path's holes by the nonzero rule InDesign fills with; an open path closed by a straight line, as InDesign fills it); "stroke": in the band its stroke paints, as its weight, alignment and end cap place it (a stroke of None paints none; joins taken round; a dash's gaps, arrowheads and effects not counted); "any" (default): either.
  Samples: [what-is-under-the-pointer.jsx](SAMPLES-2.md#what-is-under-the-pointerjsx)
  <details><summary>More</summary>

  A group: any item in it. A frame of text: its frame's path, not its text. A graphic in a frame (an image, an EPS - a QR code's): its own box, as far as its frame shows it. No window needed.

  `kesPoint` (Any): [x, y] in pasteboard points (what resolve(..., CoordinateSpaces.PASTEBOARD_COORDINATES) gives), or [page, x, y] from that page's top-left in the script's units, as geometricBounds is written (app.kesPointer's [page, x, y, item] as it is).

  `kesPart` (KIDMCPItemPart or String, optional): KesItemPart.FILL, STROKE or ANY (default) - or the words "fill", "stroke" or "any".

  Returns: true when the point is inside

  </details>

- **`kesDots(kesPlaces)`** - Method, returns `Number`  
  Gives the item, as its paths, a round dot for every place given - [[x, y, diameter], ...]: each dot's middle as the rulers give it, and how wide it is, in the rulers' units.
  Samples: [halftone-dots-from-picture.jsx](SAMPLES-2.md#halftone-dots-from-picturejsx)
  <details><summary>More</summary>

  One item holds them all, however many - a halftone's dots, a scatter of points, beads, a starry sky - made in one call, where a script that adds ovals one by one takes most of a minute for two thousand. They are one compound path: one fill and one stroke for them all; a dot of no width is left out. The item stays what it is - a rectangle, an oval, a polygon - and its path is what changes; an item anchored in text is placed by its text all the same, and its dots keep their places to each other. One undo step, Dots. At the most 20000 dots a call. Refused in words: an item with no path, or locked; dots that are not arrays of three numbers, or a number over a million points; no dot with a width.

  `kesPlaces` (Array of (Array of (Measurement | Number))): The dots: an array of [x, y, diameter], as the rulers give them.

  Returns: the number of dots

  </details>

- **`kesDrawPart(kesPartFrom, kesPartTo, [kesTogether])`** - Method, returns `Number`  
  Leaves only a part of the item's path: the part between two fractions of its length, 0 its beginning and 1 its end - (0, 0.5) is the first half, as a pen would have drawn it so far.
  Samples: [demo-draw-a-path.jsx](SAMPLES.md#demo-draw-a-pathjsx), [demo-koch-snowflake.jsx](SAMPLES.md#demo-koch-snowflakejsx), [demo-sierpinski-text.jsx](SAMPLES.md#demo-sierpinski-textjsx), [demo-snowflake-text.jsx](SAMPLES.md#demo-snowflake-textjsx), [demo-words-in-the-grass.jsx](SAMPLES.md#demo-words-in-the-grassjsx)
  <details><summary>More</summary>

  The whole path is kept with the item, so every call takes its part of the whole: 0 to 0.1, then 0 to 0.2 and on to 1 draws the path little by little - with app.kesShowNow, an animation - and (0, 1) puts the whole path back as it was, to the last point. Curves are cut as curves: the part lies exactly on the path. An item of several paths (a compound path, text made into outlines) is one line drawn path after path - or, with together, each path gives its own part. One closed path goes round: (0.9, 1.1) is the part across where it begins, so a short part can travel round and round. Fractions past 0 and 1 are otherwise held to them, and given the wrong way round they are turned. A part of no length is a single point. The part is an open path, and a fill would fill it straight across: give the item no fill. A path edited after a part was taken is its own whole from then on. One undo step, Draw Part of Path. A locked item, an item with no path of its own and a path of no length are refused.

  `kesPartFrom` (Number): Where the part begins: a fraction of the whole path's length, 0 to 1.

  `kesPartTo` (Number): Where the part ends: a fraction of the whole path's length, 0 to 1.

  `kesTogether` (Boolean, optional): true: each path of the item gives its own part between the two fractions, all at once. false (when left out): the paths are one line, drawn path after path.

  Returns: the number of points the path has afterwards

  </details>

- **`kesExportSVG(kesTo, [kesWith], [kesFlatten], [kesOutlineText])`** - Method, returns `File`  
  Writes the page item as an SVG file - a format File > Export does not have.
  Samples: [export-selection-as-svg.jsx](SAMPLES.md#export-selection-as-svgjsx)
  <details><summary>More</summary>

  The picture's box is the box round what is written, its origin the top left. Shapes are paths with their own fill, stroke and opacity; text is text, with the glyphs it uses carried in the file as an SVG font - a reader that does not read SVG fonts shows the words in a font of its own (most browsers; and InDesign itself, placing the file, showed Japanese as empty boxes), so for text that must look the same everywhere give outlineText: the text is written as outlines, and the document is not touched. An item is written whether or not its layer is shown or locked. A drop shadow or another effect is a picture inside the file. A name ending in .svgz is written compressed. The document is not changed.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesWith` (PageItem or Array of PageItem, optional): Other page items to write into the same file: one, or an array - app.selection, say (the item itself may be among them). They stand on the same spread as the item: one of another spread is refused.

  `kesFlatten` (Boolean, optional): true: flattened, as InDesign's SVG exporter writes when left to itself - a stroke becomes a filled outline and transparency is worked out into plain shapes and pictures. false (when left out): a stroke stays a stroke and an opacity an opacity.

  `kesOutlineText` (Boolean, optional): true: the text is written as the shapes of its glyphs - no text and no font in the file, so it looks the same in every reader (InDesign among them, placing the file). The document is left as it was: nothing in its undo history, not modified. Each text frame among the items, inside their groups and anchored in their text is outlined where it stands, and its own fill and stroke, a table's lines and what is anchored in the text are written as they are. Not written: what InDesign draws in the text's own colour without its being a glyph of the story - an underline, a strikethrough, a paragraph rule, an automatic bullet or number - and text on a path stays text. false (when left out): text is text.

  Returns: the file written

  </details>

- **`kesExportTIFF(kesTo, [kesOptions], [kesColorSpace], [kesBounds])`** - Method, returns `File`  
  Writes this page, spread or page item to a TIFF file - exportFile has no TIFF - and returns the File written; a file there already is replaced.
  Samples: [export-pages-as-images.jsx](SAMPLES.md#export-pages-as-imagesjsx)
  <details><summary>More</summary>

  A page is its own box (with useDocumentBleeds, out to the document's bleed) or the part of it given as bounds, a spread the box round its pages, a page item what the item prints, its stroke and effects with it, wherever it stands: on a page, on the pasteboard, in a group, anchored in text. Drawn as InDesign's own PNG export draws: composed first, images at full resolution, guides and frame edges left out, what does not print left out - non-printing items, hidden and non-printing layers (an item asked for by itself is drawn all the same) - and the paper not drawn: where nothing prints the picture is white, under a tinted [Paper] too. Its pixels are those of InDesign's own PNG export of the same thing, but for an item with an effect - a drop shadow, a glow, a feather - whose edge can stand a fraction of a pixel off and whose effect a few levels of 255 apart. The file is InDesign's own TIFF - LZW-compressed, its resolution written, the colour profile embedded. Nothing in the document changes: it is not marked modified and no undo step is made, and app.pngExportPreferences is neither read nor written. Refused in words, with nothing written: a folder that is not there, a file that cannot be written, a resolution out of range, bounds given to what is no page, an item that stands on no spread or is hidden, and with transparentBackground a picture too big to hold in memory.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How it is drawn, by the names of app.pngExportPreferences: exportResolution (dots per inch, 1 to 2400; 72 when left out), antiAlias (true), useDocumentBleeds (false; a page's and a spread's), simulateOverprint (false), transparentBackground (false: true leaves what nothing covers transparent - an alpha in the file as Photoshop saves transparency, the colour multiplied by it: Photoshop opens a transparent layer, InDesign places it transparent), pngColorSpace (PNGColorSpaceEnum.RGB or GRAY). The preferences' other names are a PNG file's own and are let pass, so app.pngExportPreferences.properties can be given whole. A name the preferences do not have is dropped by InDesign before it is read here, without a word - mind the spelling.

  `kesColorSpace` (EPSExColorSpace or PNGExportColorSpace or String, optional): EPSColorSpace.RGB (when left out), CMYK or GRAY - PNGColorSpaceEnum's and JpegColorSpaceEnum's members are the same ones - or the words "RGB", "CMYK" or "Gray"; over the options' pngColorSpace. CMYK is the document's CMYK; where transparency is on the spread its numbers are those of the flattened spread.

  `kesBounds` (Any, optional): A page's only: the part of the page that is written - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file written

  </details>

- **`kesExportWebP(kesTo, [kesOptions], [kesQuality], [kesLossless], [kesBounds])`** - Method, returns `File`  
  Writes this page, spread or page item to a WebP file - exportFile has no WebP - and returns the File written; a file there already is replaced.
  Samples: [export-pages-as-images.jsx](SAMPLES.md#export-pages-as-imagesjsx)
  <details><summary>More</summary>

  What is drawn, and how, is kesExportTIFF's: a page's own box (or out to the bleed, or the part of it given as bounds), the box round a spread's pages, what a page item prints, drawn as InDesign's own PNG export draws. Encoded inside this plug-in by libwebp: lossy by default, at a quality, or lossless - then the file holds the pixels of InDesign's own PNG export of the same thing (but for an item with an effect, as kesExportTIFF says), and is smaller. Always RGB, the document's RGB, with no colour profile in the file; with transparentBackground it has an alpha. A WebP holds a side of 16383 pixels at the most: past that the call is refused with the resolution that fits. Nothing in the document changes: it is not marked modified and no undo step is made, and app.pngExportPreferences is neither read nor written. Refused in words, with nothing written: a folder that is not there, a file that cannot be written, a resolution or a quality out of range, bounds given to what is no page, an item that stands on no spread or is hidden, a picture too big to hold in memory.

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How it is drawn, by the names of app.pngExportPreferences: exportResolution (dots per inch, 1 to 2400; 72 when left out), antiAlias (true), useDocumentBleeds (false; a page's and a spread's), simulateOverprint (false), transparentBackground (false: true leaves what nothing covers transparent). The preferences' other names are let pass - pngColorSpace too, a WebP being RGB - so app.pngExportPreferences.properties can be given whole. A name the preferences do not have is dropped by InDesign before it is read here, without a word - mind the spelling.

  `kesQuality` (Number, optional): 0 to 100; 80 when left out. Lossy: the picture's quality - higher is nearer the page, and a bigger file. Lossless: how hard the file is compressed - the picture is the same, higher is a smaller file and takes longer.

  `kesLossless` (Boolean, optional): true: every pixel is kept. false (when left out): lossy.

  `kesBounds` (Any, optional): A page's only: the part of the page that is written - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file written

  </details>

- **`kesHeight`** - Read/write, `Measurement`  
  The height the Transform panel shows for this item (its H): the item's own box - with its stroke while the panel's Dimensions Include Stroke Weight is on - measured on the pasteboard along its own left edge, so rotating the item changes nothing, scaling it or a group it is in does, and a skewed item's is the length of its slanted side.
  Samples: [each-item-this-wide.jsx](SAMPLES.md#each-item-this-widejsx), [low-resolution-images.jsx](SAMPLES-2.md#low-resolution-imagesjsx), [transform-panel-values.jsx](SAMPLES-2.md#transform-panel-valuesjsx)
  <details><summary>More</summary>

  Answered for an item anchored in overset text, whose geometricBounds throws. Transformations are Totals does not change it. A line answers its box's height - a level line's is its stroke's weight with the stroke, else 0. In the script's units: app.scriptPreferences.measurementUnit, or the document's vertical ruler. Set it to resize the item as typing in the panel's H does: along its own left edge, about the panel's reference point, its width kept - as kesWidth does across. A level line's height is refused (InDesign has none to give).

  </details>

- **`kesMorph(kesMorphFrom, kesMorphTo, kesAmount)`** - Method, returns `Number`  
  Gives the item's path the shape between two other items' paths: at 0 the first, at 1 the second, at 0.5 halfway - where the two stand, so the shape travels from one to the other as it changes.
  Samples: [blend-two-shapes.jsx](SAMPLES.md#blend-two-shapesjsx), [demo-morph-shapes.jsx](SAMPLES.md#demo-morph-shapesjsx)
  <details><summary>More</summary>

  Each path is walked by its length and the places of the two matched one to one - two closed paths turned to lie nearest, two open ones matched end to end the nearer way - so any two shapes change into one another, whatever their points: a circle into a star, a letter's outline into another's. A shape of several paths (a letter with its holes, a word's outlines) is changed path by path: each path of the first is paired with the path of the second that stands most as it does in its shape - where it is and how large - and a path with no partner draws in to its own middle and is gone at 1, or grows out of its own from 0. The shape between is paths of few points, corners kept as corners; at 0 and at 1 it is the first or the second shape itself. An amount that changes from call to call is a shape changing - with app.kesShowNow, an animation; ease(t) or bounce(t) of app.kesWorkOut makes it move as a thing moves. The item may be one of the two shapes' copies, or any item: its fill, stroke and text stay. What it remembered of a formula or of a part (kesPlot, kesDrawPart) is let go. One undo step, Morph Path. Refused in words: a shape with no path of its own (a group), a shape of more than 100 paths, a locked item, an amount below -1 or above 2.

  `kesMorphFrom` (PageItem): The first shape: a page item of this document with a path of its own.

  `kesMorphTo` (PageItem): The second shape.

  `kesAmount` (Number): How far from the first to the second: 0 to 1; down to -1 and up to 2 the change carries on past either shape.

  Returns: the number of points the path has afterwards

  </details>

- **`kesNearestItems([kesMost], [kesReach])`** - Method, returns `Array of (Array of (Any | Measurement) (2))`  
  The items of this item's spread nearest to it, nearest first: [[item, distance], ...] - the distance is the room between their boxes (the ones visibleBounds reads) in the script's units, as geometricBounds is, 0 for one whose box meets this one's.
  <details><summary>More</summary>

  Never the item itself, nor - for a group - the items in it. The items asked are the ones kesOverlappingItems asks. No window needed.

  `kesMost` (Number, optional): How many to hand back at most (1 when left out).

  `kesReach` (Measurement, optional): None farther than this, in the script's units (a string such as "10mm" too; no limit when left out).

  Returns: [[item, distance], ...]

  </details>

- **`kesOffsetPath(kesOffset, [kesJoins], [kesMiterLimit])`** - Method, returns `PageItem`  
  Makes a new polygon whose outline is this item's moved out from it (a positive offset) or in (a negative one) - Illustrator's Object > Path > Offset Path, which InDesign has not.
  Samples: [die-cut-line.jsx](SAMPLES.md#die-cut-linejsx), [offset-path.jsx](SAMPLES-2.md#offset-pathjsx)
  <details><summary>More</summary>

  The outline is the item's as InDesign draws it, its corner options in it (a rounded rectangle's corners stay round, their radius grown or shrunk by the offset), curves kept as curves, a compound path's holes kept as holes (they shrink as the outline grows). An open path - a line - is offset out only, on both sides and round its ends as its end cap shapes them (as a stroke twice the offset wide). The offset is the eye's, on the spread, whatever the item's own scale. The new polygon goes just behind the item, in its layer and its group (an item anchored in text or held in a frame: next to that frame), with the item's fill, stroke and transparency, without its corner options; the item is left as it is. One undo step, Offset Path. Refused in words: an item with no path of its own (a group, an image), an offset of 0, an inward offset nothing is left of.

  `kesOffset` (Measurement): How far: out from the path (+) or in (-), in the script's units (a string such as "3mm" too).

  `kesJoins` (EndJoin or String, optional): The corners' shape where the outline turns: EndJoin.MITER_END_JOIN, ROUND_END_JOIN or BEVEL_END_JOIN - or the words "miter", "round" or "bevel" (left out: the item's own end join).

  `kesMiterLimit` (Number, optional): When a mitered corner is cut flat, 1 to 500, as a stroke's (left out: the item's own).

  Returns: the new polygon

  </details>

- **`kesOutlineStroke()`** - Method, returns `PageItem`  
  Makes a new polygon in the shape this item's stroke paints - Illustrator's Object > Path > Outline Stroke, which InDesign has not: as wide as the stroke and as its alignment (center, inside, outside) places it, its corners joined and an open path's ends capped as the stroke's end join, miter limit and end cap say, the item's corner options in it.
  Samples: [outline-stroke.jsx](SAMPLES-2.md#outline-strokejsx), [stroke-outlines-on-a-layer.jsx](SAMPLES-2.md#stroke-outlines-on-a-layerjsx)
  <details><summary>More</summary>

  The polygon is filled as the stroke was painted (its swatch, tint and overprint) and has no stroke of its own; it goes just in front of the item, in its layer and its group, with the item's transparency. The item is left as it is - take its stroke off (strokeColor = "None") or remove it when the outline is to stand alone. A solid stroke only: refused in words for a dashed, dotted or striped one, for arrowheads, for an item with no stroke (None or 0 pt) and for one with no path of its own. One undo step, Outline Stroke.

  Returns: the new polygon

  </details>

- **`kesOverlappingItems([kesBy], [kesStroke], [kesTouch])`** - Method, returns `Array of (Any | Array of Any (2))`  
  On a document: every two items of a spread that overlap - [[a, b], ...]; on a spread or a master spread: that spread's alone.
  <details><summary>More</summary>

  On a page item: the items of its spread this one overlaps - [item, ...] (a group: what any item of it overlaps, its own items left out). A spread's items are read once and asked of a spatial index, so a thousand items take a moment where a script's own loops compare every item with every other. by "shape" (default): the paths themselves as they stand on the spread - curves, a compound path's holes (the nonzero rule), an open path as the line it is; "bounds": the boxes that enclose them. stroke true (default): the stroke's width counts - a shape reaches as far outside its path as its stroke's weight and alignment put it, a box is the one visibleBounds reads; false: the path alone (geometricBounds). touch false (default): an edge or a point in common is no overlap; true: it is. The items are the ones that hold a path - rectangles, ovals, polygons, lines, frames of text or of a graphic. A group is looked into and is not handed back itself; a frame's graphic and items anchored in text are not asked; guides are not; hidden and locked items and layers count. Items of different spreads are never compared, and a document's master spreads are not asked (ask an item of one). Not counted in a shape: a dash's gaps, arrowheads, effects, miter corners. Places are taken to a millionth of a point, so two items made to meet do not overlap by what arithmetic leaves. At most 20000 pairs. No window needed.

  `kesBy` (String, optional): "shape" (default): the paths themselves; "bounds": the boxes that enclose them.

  `kesStroke` (Boolean, optional): true (default): the stroke's width counts; false: the path alone.

  `kesTouch` (Boolean, optional): false (default): an edge or a point in common is no overlap; true: it is.

  Returns: a document: the pairs; a page item: the items it overlaps

  </details>

- **`kesOverlaps(kesOther)`** - Method, returns `Boolean`  
  Whether this item's shape and another's meet - cross, touch, or one stand inside the other - from their paths as they stand on the spread, not their bounding boxes: the areas their paths enclose (a compound path's hole is no area; an open path, a line, is the path itself).
  Samples: [shapes-touch.jsx](SAMPLES-2.md#shapes-touchjsx)
  <details><summary>More</summary>

  Strokes' widths are not counted. A group: any item of it with any of the other's. A graphic in a frame: its own box (the frame's crop not taken). Both of one document. No window needed.

  `kesOther` (PageItem): The other page item.

  Returns: true when they meet

  </details>

- **`kesOverride(kesPage)`** - Method, returns `PageItem`  
  Overrides this master page item onto a page as InDesign's own Override All Master Page Items (the Pages panel menu) does - where the master shows it on that page.
  Samples: [override-master-items.jsx](SAMPLES-2.md#override-master-itemsjsx)
  <details><summary>More</summary>

  The DOM's override() lands off by the page's masterPageTransform's translation in some documents (one made in Letter and turned A4, facing pages: 5.9 mm, -8.8 mm), a bug reported in 2019 (UserVoice 38904757) and still there in 21.0.2. Returns the new page item, in one undo step. Refused in words where override() refuses: an item overridden on that page already, a group's child (override the group), an item that does not allow overrides, a page another master draws, an item that is not a master's. An item on a hidden or a locked layer is overridden; a threaded frame is overridden alone - as override() does.

  `kesPage` (Page): The page to override it onto - a page of this document (document.pages[n]).

  Returns: the new page item

  </details>

- **`kesPathLength`** - Read, `Measurement`  
  The length of this item's paths as drawn - Illustrator's pathItem.length: every segment, curves too, all its paths, a closed path's closing segment in, after its own and its groups' scaling and skewing.
  Samples: [demo-path-lengths.jsx](SAMPLES.md#demo-path-lengthsjsx), [die-cut-line.jsx](SAMPLES.md#die-cut-linejsx), [path-lengths.jsx](SAMPLES-2.md#path-lengthsjsx)
  <details><summary>More</summary>

  The path, not the stroke's outer edge. A group has no path of its own and is refused: ask its items. In the script's units. Read-only.

  </details>

- **`kesPlot(kesFormula, [kesScale], [kesStretch], [kesBack])`** - Method, returns `Number`  
  Gives the item's path the shape a formula draws.
  Samples: [demo-formula-shapes.jsx](SAMPLES.md#demo-formula-shapesjsx), [demo-grass-in-the-wind.jsx](SAMPLES.md#demo-grass-in-the-windjsx), [demo-koch-snowflake.jsx](SAMPLES.md#demo-koch-snowflakejsx), [demo-sierpinski-text.jsx](SAMPLES.md#demo-sierpinski-textjsx), [demo-snowflake-text.jsx](SAMPLES.md#demo-snowflake-textjsx), [demo-turning-shapes.jsx](SAMPLES.md#demo-turning-shapesjsx), [demo-words-in-the-grass.jsx](SAMPLES.md#demo-words-in-the-grassjsx)
  <details><summary>More</summary>

  The item stays what it is - a line, a rectangle, a text frame, a frame with a picture - its fill, stroke, text and picture with it, and its path becomes the curve, fitted into the box the path had: the largest that fits, in the middle, the formula's y going up as in a mathematics book. The curve is followed with as few Bezier curves as keep within 4 parts in 100,000 of its size (a circle is 8 points), corners kept as corners and a straight stretch as two points; where the formula has no value, or jumps, the pen lifts and the item has several paths. A formula is lines of name = expression, parted by ; or new lines (a comma between two will do) and worked out from the top for every point: "x = cos(3*t); y = sin(2*t)" is a curve by its x and y, "r = cos(4*t)" a polar curve, "y = sin(x)" a graph. The one name with no value runs along the curve from 0 to 2*pi, or give it a range: "t = 0 .. 10". A range with a step draws one curve for each value: "i = 1 .. 8 step 1; r = i/8". A formula that gives z too is a curve in space - z toward the eye - drawn as the eye sees it, held by its own plain values spin, tip, roll (degrees) and distance as kesTurn holds a shape: "x = cos(t); z = sin(t); y = t/8; t = 0 .. 8pi; tip = -20" is a spring seen from above; with back, its far part (behind its own upright axis) is drawn in another colour. Written as a person writes: 2t and 3cos(t) multiply, ^ is a power, pi, e, tau and phi are known, angles are radians; the functions are sin cos tan asin acos atan sinh cosh tanh exp ln log10 log2 sqrt cbrt abs sign floor ceil round frac mod min max pow hypot clamp lerp smoothstep if(test, then, otherwise) gcd lcm deg rad noise(x) noise(x, y) rand tri square saw gamma zeta(x) zetare(s, t) zetaim(s, t) (the real and imaginary parts of zeta at s + it: x = zetare(0.5, t), y = zetaim(0.5, t) is the critical line's spiral) hardyz(t) (Hardy's Z, 0 at zeta's zeros on that line). A second plot on the same item goes into the same box, so a loop that changes a number in the formula keeps the shape in its place - with app.kesShowNow, an animation. The item remembers its formula: item.extractLabel("kesFormula"). One undo step, Plot Formula. Refused in words that say what to write instead: a formula that cannot be read, one with no point anywhere, a curve that needs more than 20000 points, a locked item, an item with no path of its own.

  `kesFormula` (String): The formula, as a string.

  `kesScale` (Measurement, optional): How long one unit of the formula is, in the script's units (a string such as "10mm" too): the curve is drawn at that size with the formula's 0, 0 in the middle of the box, and is not fitted - so a curve that grows from call to call is seen to grow. Left out: fitted into the box.

  `kesStretch` (Boolean, optional): true: the curve fills the box both ways, wider or taller than the formula draws it. false (when left out): its proportions are kept.

  `kesBack` (Boolean or Number or Array of Number or Swatch or String, optional): A curve in space's far part - the places behind its own upright axis - in another colour: false (when left out) off, the whole curve in the item; true on, drawn by a second path item just behind the item, in its stroke colour at 35%; a tint from 0 to 100; a Swatch of the document, or its name; or a gradient by depth in steps, [the farthest tint, steps] - [20, 8]: eight bands of depth, each farther one an item of its own a step lighter (InDesign has no gradient along a stroke). The back items are made by the first plot that asks for them, used again by the plots after (true keeps the look given them) and taken away when the back is off. Refused for an item with text on its path.

  Returns: the number of points the path has afterwards

  </details>

- **`kesPointsAlong(kesCount)`** - Method, returns `Array of (Array of (Measurement | Number) (3))`  
  Places spaced evenly along the item's path, by its length - curves and all: [[x, y, angle], ...]. x and y are as the rulers give them, in the script's units, the way a pathPoint's anchor is given; angle is the way the path is going there, in degrees as rotationAngle counts them - 0 to the right, 90 up the page.
  Samples: [dots-along-a-path.jsx](SAMPLES.md#dots-along-a-pathjsx), [repeat-along-path.jsx](SAMPLES-2.md#repeat-along-pathjsx)
  <details><summary>More</summary>

  The first place is the path's beginning and the last its end; on one closed path the places go round it, the first where it begins and none twice. An item of several paths is one line, path after path. For setting things along a line a script cannot measure: frames or letters placed and turned along a curve, the stitches of a seam, the marks of a scale. Nothing in the document changes. An item with no path of its own is refused.

  `kesCount` (Number): How many places: a whole number, 1 to 20000.

  Returns: the places: [[x, y, angle], ...]

  </details>

- **`kesQRCodeColor`** - Read/write, `Swatch or String`  
  The swatch the QR code is drawn in - Black for one made with no swatch chosen, as Object > Edit QR Code shows it; null when this holds no QR code.
  Samples: [qr-codes-new-url.jsx](SAMPLES-2.md#qr-codes-new-urljsx)
  <details><summary>More</summary>

  Set it - a Swatch of this document or its name - to make the QR code again in that colour, its contents kept.

  </details>

- **`kesQRCodeContents`** - Read/write, `Array of String`  
  What the QR code holds, in the order of the matching create...QRCode method's arguments: Web [urlLink], Text [plainText], SMS [cellNumber, textMessage], Email [emailAddress, subject, body], vCard [firstName, lastName, jobTitle, cellPhone, phone, email, organisation, streetAddress, city, adrState, country, postalCode, website].
  Samples: [qr-codes-new-url.jsx](SAMPLES-2.md#qr-codes-new-urljsx)
  <details><summary>More</summary>

  Empty when it holds none. Set it to make the QR code again with the same kind and colour, as Object > Edit QR Code does: fewer strings change only the first fields and keep the rest ([newUrl] for a Web one). Set it on the frame: the EPS inside is replaced, so an EPS object held before is gone (isValid false).

  </details>

- **`kesQRCodeType`** - Read, `String`  
  The kind of QR code this frame (or EPS) holds, as Object > Generate QR Code names it: Web, Text, SMS, Email or vCard.
  Samples: [qr-codes-new-url.jsx](SAMPLES-2.md#qr-codes-new-urljsx)
  <details><summary>More</summary>

  Empty when it holds none. To go through a document's QR codes, loop over document.kesQRCodes (one frame each): doc.allPageItems lists each twice, a frame and its EPS. Without this plug-in every kes property reads undefined, not empty.

  </details>

- **`kesRecordWebP(kesTo, [kesOptions], [kesQuality], [kesLossless], [kesLoops], [kesBounds])`** - Method, returns `File`  
  Begins recording this page, spread or page item as an animated WebP - a moving picture a browser plays as it plays an animated GIF, in full colour and a smaller file.
  Samples: [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx)
  <details><summary>More</summary>

  From now on every app.kesShowNow(milliseconds) draws it once more into the animation, as a frame shown for those milliseconds (40 when none are given), and app.kesRecordEnd() writes the file. So a script that moves something and shows each step with kesShowNow - a demo's loop - is recorded by one line before the loop and one after it. What is drawn, and how, is kesExportWebP's, by the same options; its area - a part of a page, where bounds is given - is the one it has when the recording begins, and the frames are opaque (transparentBackground is not read). One recording at a time: beginning another lets go of one not yet ended, and nothing is written of it - and a recording ends with the script that began it (an app.doScript is one): one that script leaves going (it threw, somebody stopped it) is let go of the same way. A frame holds 4096 x 4096 pixels at the most. Nothing in the document changes. What goes wrong on the way - the document closed, what is recorded deleted, a frame that cannot be drawn - is said by kesRecordEnd, and stops the recording. Refused in words: what kesExportWebP refuses, loops out of range, and a frame of more pixels than that (with the resolution that fits).

  `kesTo` (File or String): The file to write: a File, or its full Windows path as a string - what File.fsName gives, not fullName's ~/ form. Its folder must be there.

  `kesOptions` (Object (PNGExportPreference properties), optional): How each frame is drawn, by the names of app.pngExportPreferences, as kesExportWebP's: exportResolution (72 when left out), antiAlias, useDocumentBleeds, simulateOverprint.

  `kesQuality` (Number, optional): 0 to 100; 80 when left out. Lossy: each frame's quality. Lossless: how hard the file is compressed.

  `kesLossless` (Boolean, optional): true: every pixel of every frame is kept. false (when left out): lossy.

  `kesLoops` (Number, optional): How many times the animation plays: a whole number, 0 to 65535. 0 (when left out): for ever.

  `kesBounds` (Any, optional): A page's only: the part of the page that is recorded - [y1, x1, y2, x2] where geometricBounds measures (the rulers', in the script's units, or strings with a unit), 15552 points a side at the most. The page's own box when left out.

  Returns: the file app.kesRecordEnd will write

  </details>

- **`kesRoundPath(kesRadius, [kesOf])`** - Method, returns `Number`  
  Rounds the item's paths: every corner melts into a curve of about the radius, the end of a thin stroke draws in and rounds, and what is straight or bends gently stays where it is - the two-dimensional kin of smoothing a mesh of polygons, for a shape drawn with corners or letters made into outlines (text.createOutlines()) that should be soft.
  Samples: [demo-snowflake-text.jsx](SAMPLES.md#demo-snowflake-textjsx), [demo-soft-letters.jsx](SAMPLES.md#demo-soft-lettersjsx)
  <details><summary>More</summary>

  Each path is walked by its length and every place moved to the weighted middle of the places near it along the path (a Gaussian), then fitted again with few points; every path of a compound path - a letter's holes, the letters of a word - is rounded by itself, closed paths staying closed and an open path keeping its two ends. The larger the radius, the rounder - and the more the shape draws in. With another item given, that item's paths are rounded and given to this one, where the other stands: called again and again with a growing radius it rounds the same shape more and more - with app.kesShowNow, square letters turning soft before the eye - and a radius of 0 gives the shape itself. What the item remembered of a formula or of a part (kesPlot, kesDrawPart) is let go - but not, when the paths are the item's own, the box its last plot was fitted into: plotted again it goes where it stood. One undo step, Round Path. Refused in words: an item with no path of its own (a group: its items one by one), a locked item, paths that would need more than 20000 points.

  `kesRadius` (Measurement): About how round a corner becomes: a length of 0 or more in the script's units (a string such as "2mm" too), measured in the path's own coordinates (a scaled item's are scaled with it).

  `kesOf` (PageItem, optional): Another page item of this document whose paths are rounded and given to this item. Left out: the item's own paths.

  Returns: the number of points the paths have afterwards

  </details>

- **`kesShape(kesShapeName, [kesValues], [kesScale], [kesStretch], [kesBack])`** - Method, returns `Number`  
  Gives the item's path a named shape - kesPlot with a formula that is already written. app.kesShapes lists the shapes, each with its values and its formula; among them circle, polygon, star, rose, spirograph, lissajous, superformula, superellipse, heart, butterfly, spiral, helix (a spring in space), harmonograph, gear, blob and guilloche.
  Samples: [demo-draw-a-path.jsx](SAMPLES.md#demo-draw-a-pathjsx), [demo-formula-shapes.jsx](SAMPLES.md#demo-formula-shapesjsx), [demo-helix.jsx](SAMPLES.md#demo-helixjsx), [demo-lights-along-a-path.jsx](SAMPLES.md#demo-lights-along-a-pathjsx), [demo-morph-shapes.jsx](SAMPLES.md#demo-morph-shapesjsx)
  <details><summary>More</summary>

  The values are what a caller changes, as a string of name = value parted by ;: frame.kesShape("rose", "n = 7") is a rose of seven petals, frame.kesShape("spirograph", "a = 8; b = 3; d = 5") a Spirograph's curve. A value may be worked out ("n = 3 + 2"), and one that changes from call to call changes the shape in its place - with app.kesShowNow, an animation. Everything else is kesPlot's: the box, the fit, what is refused, the undo step and the formula the item remembers (the shape's, written out).

  `kesShapeName` (KIDMCPShapeName or String): The shape: a KesShapeName member (KesShapeName.ROSE), or its name as app.kesShapes gives it - capitals do not matter.

  `kesValues` (String, optional): The values to change, name = value parted by ; or a comma - "n = 7; d = 2". Left out: the values app.kesShapes shows.

  `kesScale` (Measurement, optional): How long one unit of the formula is, in the script's units (a string such as "10mm" too): the shape is drawn at that size with the formula's 0, 0 in the middle of the box, and is not fitted. Left out: fitted into the box.

  `kesStretch` (Boolean, optional): true: the shape fills the box both ways. false (when left out): its proportions are kept.

  `kesBack` (Boolean or Number or Array of Number or Swatch or String, optional): A shape in space's far part (helix's far halves) in another colour - kesPlot's back: false (when left out) off; true on, at 35% of the item's stroke colour; a tint from 0 to 100; a Swatch, or its name; or [the farthest tint, steps] for a gradient by depth.

  Returns: the number of points the path has afterwards

  </details>

- **`kesSmoothPath([kesFidelity], [kesCornerAngle], [kesSmoothing], [kesNoiseLevel])`** - Method, returns `Number`  
  Fits a smooth curve through the item's path and puts it in the path's place - the Pencil tool's curve fitting, for a path that is already there: a jagged line of many points becomes a curve of few.
  Samples: [smooth-selected-paths.jsx](SAMPLES-2.md#smooth-selected-pathsjsx)
  <details><summary>More</summary>

  The path begins and ends where it did, and a closed path stays closed; one undo step, Smooth Path. An item of several paths (a compound path), a path of fewer than three points and a locked item - itself, its layer or what it stands in - are refused.

  `kesFidelity` (Number, optional): How far the curve may stray from the points, in points of the path's own (a scaled item's are scaled with it); 2.5 when left out. The smaller, the closer the fit and the more points are left.

  `kesCornerAngle` (Number, optional): 0 to 180 degrees; 180 when left out. The larger, the more of the path's sharp turns stay corners; a small angle rounds them all into one curve (measured on a zigzag: at 90 and above every corner stayed, at 60 and below none did).

  `kesSmoothing` (Number, optional): 0 to 200; 50 when left out, 0 turns smoothing off. As InDesign's curve fitting counts it: 0 to 40 smooths a great deal, 40 to 80 moderately, above 80 a little.

  `kesNoiseLevel` (Number, optional): 0 to 12 passes of the noise filter before the fit; 4 when left out, 0 turns it off. More passes take out more of a hand's tremble - and, past a point, the corners too.

  Returns: the number of points the path has afterwards

  </details>

- **`kesTaper(kesFormula, [kesOf])`** - Method, returns `Number`  
  Gives the item, as its path, the outline of a line that follows a path and is as wide at each place as a formula says - a stroke that swells and thins, which InDesign's own strokes do not: a brush's stroke that begins and ends in a point ("width = 8*sin(pi*u)"), a wedge ("width = 10*u"), a drop, a line that pulses.
  Samples: [taper-selected-lines.jsx](SAMPLES-2.md#taper-selected-linesjsx)
  <details><summary>More</summary>

  The path followed is the item's own - or another item's, given as the second argument, whose path is then left as it is, so a number that changes from call to call moves the stroke. The formula is kesPlot's kind, worked out at every place along the path from u (how far along its path the place is, 0 at its beginning and 1 at its end), s (the length up to it) and len (the path's whole length), both in the rulers' units, and p (the number of its path, for an item of several); it gives width, in the unit a stroke's weight is in. A width of 0, or less, is a point. Each path gives one closed outline - one side of the line out, across its end, the other side back; a closed path is followed from its beginning round to its beginning. Fill the outline and take its stroke away to see the line. One undo step, Taper Line. Refused in words: an item with no path, or locked; a formula that cannot be read or gives no width; a width that is no number.

  `kesFormula` (String): The formula, as a string: it gives width.

  `kesOf` (PageItem, optional): Another page item of this document, whose path the line follows; that path is left as it is. Left out: the item's own path.

  Returns: the number of points the path has afterwards

  </details>

- **`kesTurn(kesAngles, [kesZoom], [kesOf], [kesDistance])`** - Method, returns `Number`  
  Turns the item's flat shape in space and gives its path what the eye sees: spun round its upright axis like a coin (at 90 degrees edge-on, at 180 seen from behind), tipped back round its level axis, rolled in its own plane, made larger or smaller - seen from endlessly far, or from a distance, where what is nearer is larger.
  Samples: [demo-turning-shapes.jsx](SAMPLES.md#demo-turning-shapesjsx)
  <details><summary>More</summary>

  It is turned about the middle of its box, and a corner stays a corner: a straight side stays straight and a polygon keeps its points; a curve seen from near is cut into as many as keep within a small part of the shape's size. THE ITEM REMEMBERS ITS FLAT SHAPE (its label kesFlatPath) and every turn is of that, not of the last one: a loop of growing angles turns the same shape round and round with no drift, and kesTurn(0) gives it back exactly and forgets it. A path changed by anything else since is the new flat shape. With another item given, that item's shape is turned and given to this one, where the other stands; the other is left as it is. Text on the item's path stays on it. With app.kesShowNow, an animation. What the item remembered of a part (kesDrawPart) is let go; the box its last plot was fitted into is kept. One undo step, Turn Path. Refused in words: angles that are no numbers or more than three, a zoom of 0, a distance below 0, a shape that would come to the eye or behind it, an item with no path of its own (a group: its items one by one), a locked item, paths that would need more than 20000 points.

  `kesAngles` (Number or Array of Number): [spin, tip, roll] in degrees: spin round the upright axis (90: edge-on), tip round the level axis (the top goes away from the eye), roll in the shape's own plane, counterclockwise as the eye sees it - one, two or three numbers, or the spin alone.

  `kesZoom` (Number, optional): How many times as large the shape is seen: 1 when left out; below 0 it is turned through its middle as well.

  `kesOf` (PageItem, optional): Another page item of this document whose shape is turned and given to this item, where it stands. Left out: the item's own flat shape.

  `kesDistance` (Measurement, optional): How far the eye is from the shape's middle, in the script's units (a string such as "300mm" too): what is nearer is seen larger. 0 when left out: from endlessly far.

  Returns: the number of points the paths have afterwards

  </details>

- **`kesUsesTransparency`** - Read, `Boolean`  
  Whether what prints here uses transparency - what the Pages panel marks with its checkerboard, and what flattening deals with when the document is printed or exported to PDF/X-1a: on a spread, anything on it (its pasteboard too) that prints, its masters' items included; on a page, what prints within the page's bounds, its master's items included; on a page item, the item itself (its opacity, blend mode and effects, its stroke's, fill's and text's, a placed graphic's own transparency).
  Samples: [pages-that-use-transparency.jsx](SAMPLES-2.md#pages-that-use-transparencyjsx)
  <details><summary>More</summary>

  Hidden and non-printing layers do not count on a spread or a page. InDesign's own answer (the document's transparency manager); a script has to read every item's transparency settings and its masters'. pdf.kesHasTransparency is another question: whether a placed PDF's content holds transparency. Read-only.

  </details>

- **`kesWarp(kesFormula, [kesOf])`** - Method, returns `Number`  
  Moves every place of the item's paths by a formula of where it is: a line that sags as under its own weight, letters that drip, a shape that bulges or leans or waves.
  Samples: [demo-soft-letters.jsx](SAMPLES.md#demo-soft-lettersjsx)
  <details><summary>More</summary>

  The formula is kesPlot's kind, lines of name = expression parted by ; - worked out for each place from x and y (where it is in the shape's box, in the rulers' units from the box's bottom left, y going up as in a mathematics book), u (how far along its path it is, 0 to 1), w and h (the box's width and height) and p (the number of its path, from 0); what it gives as dx and dy is how far the place moves across and up, in the rulers' units too - so dy below 0 pulls down. "dy = -30*sin(pi*x/w)" hangs the middle of a line down; "dx = 0.3*y" leans a shape; "dy = -40*(1 - y/h)^2*max(0, sin(x/6))" lets its foot drip; "dx = 8*sin(y/10)" waves it. Each path is walked in small steps, every place moved and the line fitted again with few points: a corner stays a corner, and a straight stretch bends as the formula bends it. With another item given, that item's paths are warped and given to this one, where the other stands - called again and again with a number that grows, the same shape is pulled further and further: with app.kesShowNow, an animation. What the item remembered of a formula or of a part (kesPlot, kesDrawPart) is let go - but not, when the paths are the item's own, the box its last plot was fitted into: plotted again it goes where it stood. One undo step, Warp Path. Refused in words: a formula that cannot be read or gives neither dx nor dy, a value that is not a number, an item with no path of its own, a locked item.

  `kesFormula` (String): The formula, as a string: what it gives as dx and dy is how far each place moves.

  `kesOf` (PageItem, optional): Another page item of this document whose paths are warped and given to this item. Left out: the item's own paths.

  Returns: the number of points the paths have afterwards

  </details>

- **`kesWidth`** - Read/write, `Measurement`  
  The width the Transform panel shows for this item (its W): the item's own box - with its stroke while the panel's Dimensions Include Stroke Weight is on - measured on the pasteboard along its own top edge, so rotating the item changes nothing and scaling it, or a group it is in, does. geometricBounds is the box around the item as it stands - rotate it and that grows - and throws for an item anchored in overset text; this answers for one.
  Samples: [each-item-this-wide.jsx](SAMPLES.md#each-item-this-widejsx), [low-resolution-images.jsx](SAMPLES-2.md#low-resolution-imagesjsx), [transform-panel-values.jsx](SAMPLES-2.md#transform-panel-valuesjsx)
  <details><summary>More</summary>

  Transformations are Totals does not change it, as it does not change the panel's W. A line answers its box's width (the panel shows a line's length instead of W and H). In the script's units: app.scriptPreferences.measurementUnit, or the document's horizontal ruler. Set it to resize the item as typing in the panel's W does: along its own top edge, about the panel's reference point (which stays where it is), its height kept, so that this box measures the width given. A frame's content is not scaled (a picture is cropped, text composes again), a group's items are; an item anchored in text - in overset text too - is resized where it stands. Refused for a width InDesign does not change (a standing line has none), a locked item or one on a locked layer, 0 or less, and a size reaching more than a pasteboard past its spread's pasteboard.

  </details>

- **`kesX`** - Read/write, `Measurement`  
  The X the Transform panel shows for this item: where the panel's reference point (the nine-square proxy of the item's document window - layoutWindow.transformReferencePoint; top-left with no window) is on the box kesWidth and kesHeight measure - the item's own, its stroke in while Dimensions Include Stroke Weight is on - in the rulers' coordinates (the ruler origin and zero point in), as geometricBounds is.
  Samples: [round-positions.jsx](SAMPLES-2.md#round-positionsjsx), [transform-panel-values.jsx](SAMPLES-2.md#transform-panel-valuesjsx)
  <details><summary>More</summary>

  A rotated item's is its own corner, not the corner of the box around it that geometricBounds gives. An item anchored in overset text stands nowhere and is refused. In the script's units. Set it to move the item there, as typing in the panel's X does: across the pasteboard, its reference point to that X - the rulers' zero point taken where it stands before the move (with rulers per page, that page's). Refused for an item anchored in text, itself or a group it is in (InDesign places it from its anchor each time the text composes: set its anchoredObjectSettings), a locked item or one on a locked layer, and a place that takes it off the pasteboard.

  </details>

- **`kesY`** - Read/write, `Measurement`  
  The Y the Transform panel shows for this item - kesX's point, its vertical coordinate.
  Samples: [round-positions.jsx](SAMPLES-2.md#round-positionsjsx), [transform-panel-values.jsx](SAMPLES-2.md#transform-panel-valuesjsx)
  <details><summary>More</summary>

  In the script's units. Set it to move the item there, up or down, as kesX moves it across.

  </details>

## Group

- **`kesSolid(kesOf, kesThickness, kesAngles, [kesZoom], [kesDistance], [kesSides], [kesLight], [kesTints])`** - Method, returns `Number`  
  Makes another page item's shape a solid - pushed back the thickness, half before its plane and half behind - turns it in space as kesTurn turns a shape, and draws what the eye sees INTO THIS GROUP'S OWN PATH ITEMS, back to front, one part each: the walls that face the eye, far ones first, then the face in front of them.
  Samples: [demo-solid-letters.jsx](SAMPLES.md#demo-solid-lettersjsx)
  <details><summary>More</summary>

  No item is made or reordered (duplicate an item until the group has as many as the parts): a call changes paths and tints only, so a loop of growing angles is an animation. The items left over get a path of no area at the middle. The face is filled as the shape is, its tint too; the walls with the sides' colour - the shape's stroke colour (its fill's when it has none) unless one is given - at a tint from the light that falls on them: by default from the left, above, before the page, 100% with none and 30% facing it, in steps of 5. A round side is a row of walls; a hole is a hole. The items' strokes and the shape itself are left as they are. One undo step, Solid. Refused in words: a group with fewer path items than the parts, the shape one of the group's own items, a thickness below 0, angles that are no numbers or more than three, a zoom of 0, a distance below 0, a sides' colour that is no swatch of this document, a light that is not three numbers or all 0, tints that are not two numbers from 0 to 100, a solid that would come to the eye or behind it, a locked group or item, more than 2000 parts.

  `kesOf` (PageItem): The page item whose shape is made solid - letters made into outlines, a polygon - standing outside the group. It is left as it is.

  `kesThickness` (Measurement): How far the shape is pushed back, in the script's units (a string such as "5mm" too): 0 or more, half before its plane and half behind.

  `kesAngles` (Number or Array of Number): [spin, tip, roll] in degrees, as kesTurn's: spin round the upright axis, tip round the level axis (the top goes away from the eye), roll in the shape's own plane - one, two or three numbers, or the spin alone.

  `kesZoom` (Number, optional): How many times as large the solid is seen: 1 when left out.

  `kesDistance` (Measurement, optional): How far the eye is from the shape's middle, in the script's units (a string such as "300mm" too): what is nearer is seen larger. 0 when left out: from endlessly far.

  `kesSides` (Swatch or String, optional): The walls' colour: a Swatch of this document, or its name. Left out: the shape's stroke colour - its fill's when it has none.

  `kesLight` (Array of Number, optional): Where the light comes from: [x, y, z] - x to the right, y up, z toward the eye; only the way counts, not the length ([1, 1, 1]: from the upper right, before the page). Left out: [-0.45, 0.55, 0.7], from the upper left.

  `kesTints` (Array of Number, optional): The walls' tints in percent: [with no light, facing the light] - in steps about 5 apart, both ends exact; either may be the larger. Left out: [100, 30].

  Returns: the number of parts drawn

  </details>

## Image

- **`kesLayerComp`** - Read/write, `String`  
  The layer comp the image shows: a comp's name while its layers show as that comp says, "Last Document State" while they show as the file was saved, "[Custom]" once a layer was turned since (by hand, or by graphicLayers).
  Samples: [apply-layer-comp.jsx](SAMPLES.md#apply-layer-compjsx), [same-layer-comp-everywhere.jsx](SAMPLES-2.md#same-layer-comp-everywherejsx)
  <details><summary>More</summary>

  Set it to a comp's name to show that comp, as Object Layer Options' Layer Comp and OK do - one undo step; the image is placed again, so an Image object held from before is the old one: take it again from its frame (frame.images[0]). "Last Document State" shows the file as it was saved. A name that is no comp throws, naming the comps; "[Custom]" cannot be set. An image with no comps reads "Last Document State". The first read of an image just placed has InDesign read its layers first - a command, as graphicLayerOptions.graphicLayers does.

  </details>

- **`kesLayerComps`** - Read, `Array of (Array of (String | String) (2))`  
  The layer comps of a placed Photoshop file, as [name, comment] pairs in the order the file holds them - Object Layer Options' Layer Comp list, which scripting does not have.
  Samples: [apply-layer-comp.jsx](SAMPLES.md#apply-layer-compjsx), [same-layer-comp-everywhere.jsx](SAMPLES-2.md#same-layer-comp-everywherejsx)
  <details><summary>More</summary>

  Empty for an image with none (a PNG, a PSD saved without comps). Read-only. The first read of an image just placed has InDesign read its layers first - a command, as graphicLayerOptions.graphicLayers does.

  </details>

- **`kesPixelHeight`** - Read, `Number`  
  The image's own height in pixels (see kesPixelWidth).
  Samples: [low-resolution-images.jsx](SAMPLES-2.md#low-resolution-imagesjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesPixelWidth`** - Read, `Number`  
  The image's own width in pixels - the dimensions the Links panel's Info gives - whatever it is scaled, rotated or cropped to. actualPpi times the size, the usual way round, goes wrong once the image is rotated or skewed.
  Samples: [low-resolution-images.jsx](SAMPLES-2.md#low-resolution-imagesjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesSpotChannels`** - Read, `Array of (Array of (String | ColorSpace | Array of Number | Number | Swatch | NothingEnum) (5))`  
  The spot channels of this placed image - a Photoshop or TIFF file's - as InDesign read them placing it: [[name, colorSpace, colorValue, solidity, swatch], ...].
  Samples: [image-spot-channels.jsx](SAMPLES-2.md#image-spot-channelsjsx)
  <details><summary>More</summary>

  The name is the plate the channel prints on; colorSpace and colorValue say its colour as Color.space and Color.colorValue say one (colorSpace NothingEnum.NOTHING for a space ColorSpace does not name); solidity is Photoshop's (0-100); swatch is the document's swatch of that name, NothingEnum.NOTHING when it has none. Alpha channels are not spot channels and are left out: [] for an image without any. Read-only.

  </details>

## SVG

- **`kesConvertToPaths()`** - Method, returns `PageItem`  
  Replaces this placed SVG with InDesign's own paths, drawn from its file (through its link) where it stands - its place, size and turn, on its layer and in its place among the items there - and takes the SVG and its frame away, as kesPlaceSVG draws them: path items, groups, colours (unnamed), strokes, the even-odd fill rule and opacities; what is not drawn is said in the made item's label kesSvgReport.
  Samples: [convert-svg-to-paths.jsx](SAMPLES.md#convert-svg-to-pathsjsx)
  <details><summary>More</summary>

  One undo step, Convert SVG to Paths, which also brings the SVG back. Refused in words: a link whose file is not there (an SVG kept in the document is not read), a frame anchored in text or inside another frame, a locked layer, an SVG that draws nothing.

  Returns: the item made: one path item, or a group of what the SVG holds

  </details>

## PDF

- **`kesHasTransparency`** - Read, `Boolean`  
  Whether this placed PDF holds transparency (transparent objects, soft masks, blending), as InDesign read it when placing the PDF - what a PDF/X-1a workflow, or the Flattener Preview, cares about.
  Samples: [placed-pdf-report.jsx](SAMPLES-2.md#placed-pdf-reportjsx)

- **`kesSpotColors`** - Read, `Array of Swatch`  
  The spot colors this placed PDF uses: the swatches InDesign added for them when placing it (process colors get none).
  Samples: [placed-pdf-report.jsx](SAMPLES-2.md#placed-pdf-reportjsx)

## Story

- **`kesAfterTextChange`** - Event  
  Dispatched after a story's text or formatting changed through InDesign's text commands - typing, a script, a paste, find/change, a style - and after an undo or a redo of any of them, once the change is complete, never in the middle of a command.
  Samples: [story-edit-log.jsx](SAMPLES-2.md#story-edit-logjsx)
  <details><summary>More</summary>

  A MutationEvent: event.target is the story, event.attributeName is kesLastChange and event.attributeValue is [how, start, end, removed] (see Story.kesLastChange). It bubbles to the document and the application, so one listener there hears every story. A listener that changes the text gets an event for that too: change only what needs it. Listeners must live in a persistent engine (#targetengine). Not cancelable. Without this plug-in no such event comes.

  </details>

- **`kesAppliedTOCStyle`** - Read, `TOCStyle`  
  The TOC style the table of contents this story is was made from (Layout > Table of Contents, or document.createTOC) - what IDML writes as Story/@AppliedTOCStyle. null for a story no table of contents made, storyType TOC_STORY or not.
  Samples: [toc-styles-and-their-tables.jsx](SAMPLES-2.md#toc-styles-and-their-tablesjsx)

- **`kesChangeCount`** - Read, `Number`  
  Has it changed since you last looked - a document, or a story: a number that only goes up while InDesign runs and moves whenever it changed since the reading before - a command, an undo or a redo, by a script or by hand (a story: its text or formatting; a document: any command that named it, a save among them).
  Samples: [changed-since-last-look.jsx](SAMPLES.md#changed-since-last-lookjsx)
  <details><summary>More</summary>

  Keep it and compare with a later reading; it is not a count of changes, and a new run of InDesign starts it again. A document's moves once more after the call that changed it: InDesign runs some of a change's commands when the script that made it ends - read it after that call, not inside it. modified says whether a document differs from its file; this says whether it differs from your last reading. Read-only.

  </details>

- **`kesChangeCounts`** - Read, `Array of Number (3)`  
  What changed in the story: InDesign's own three counters - [characters put in, taken out or replaced; attributes (styles and overrides) that may have changed; the rest (tables, inlines)].
  Samples: [changed-since-last-look.jsx](SAMPLES.md#changed-since-last-lookjsx)
  <details><summary>More</summary>

  Each moves with its kind of change, and an undo or a redo takes it back with the text it restores - so a reading equal to an earlier one does NOT mean nothing changed: for that, read kesChangeCount. What a save or a new run of InDesign does to them is not promised. Read-only.

  </details>

- **`kesColorFrom(kesPicture, [kesShades], [kesStretch])`** - Method, returns `Number`  
  Gives every character of the text the colour a picture has where the character stands - a picture shown by the colours of ordinary text, as the plants of a field are grown to show one.
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [color-text-from-picture.jsx](SAMPLES.md#color-text-from-picturejsx), [demo-picture-in-text.jsx](SAMPLES.md#demo-picture-in-textjsx)
  <details><summary>More</summary>

  The picture is a page item of this document: a frame with a placed image, a shape, a group - whatever it draws. It is drawn by itself, as it prints, and a character takes, as its fill, the mean colour the picture draws over the character's place, as it shows on white paper. A character is left as it is where the picture draws on less than half of its place - off the picture, outside a star's points, through a hole - and where it is laid out nowhere (overset). The picture stands where the text stands, under it or over it; or stretch is true, and it is taken as lying over the box round the text, wherever it stands - on the pasteboard, on another page. The colours are held to a few shades each of red, green and blue (6 when left out; 2 to 16), so the document gains few colours - unnamed ones, one made once however many characters take it - and neighbours of one colour go in one command. Called on a story - all of it that is laid out, its tables' cells and footnotes too - or on any text: a paragraph, a selection, a cell's. Afterwards the picture may be hidden or removed, and the text keeps its colours. One undo step, Colour Text from Picture. Refused in words: an item of another document, a picture with no size, a picture that holds the text itself (the text's own frame: its characters would be drawn into the picture), text none of which stands on what the picture draws - a hidden picture draws nothing.

  `kesPicture` (PageItem): The picture: a page item of this document - a frame with an image, a shape, a group.

  `kesShades` (Number, optional): How many shades each of red, of green and of blue the colours are held to: 2 to 16. Left out: 6.

  `kesStretch` (Boolean, optional): true: the picture is taken as lying over the box round the text, stretched to it both ways, wherever the picture stands. false (when left out): the picture colours what stands on it.

  Returns: the number of characters given a colour

  </details>

- **`kesFindMissingGlyphs([kesLayers], [kesPasteboard], [kesNonprinting])`** - Method, returns `Array of Character`  
  The characters kesMissingGlyphs gives, in the scope the Missing Glyph preflight check takes (Preflight Options' Include): only frames on layers that are visible and printable, on a page, and not marked Nonprinting - by default, as the preflight's defaults.
  Samples: [missing-glyphs.jsx](SAMPLES-2.md#missing-glyphsjsx)
  <details><summary>More</summary>

  Text in no frame (overset, hidden conditional text, text deleted with Track Changes on) is always in it - the preflight does not look at it at all. kesMissingGlyphs is everything.

  `kesLayers` (ExportLayers or String, optional): Which layers' frames: ExportLayerOptions.EXPORT_VISIBLE_PRINTABLE_LAYERS (default), EXPORT_VISIBLE_LAYERS or EXPORT_ALL_LAYERS, as a PDF export's exportWhichLayers - or the words "visiblePrintable", "visible" or "all".

  `kesPasteboard` (Boolean, optional): true: frames on the pasteboard too. Default false.

  `kesNonprinting` (Boolean, optional): true: frames marked Nonprinting too. Default false.

  Returns: the characters

  </details>

- **`kesInk`** - Read, `Array of Number`  
  How much ink each character of the text puts on its place, as it is drawn: an array with a number for every character, 0 (nothing: a space) to 1 (its place all covered).
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx)
  <details><summary>More</summary>

  Measured, not guessed - the text's own frame is drawn by itself, as it prints, and each character's place read - so it is the character in its font, size and weight: W against a full stop, a dense kanji against a thin one. For putting characters in order from the thinnest to the densest, which kesTypeEach types a picture by. What else the frame draws on a character's place counts as ink - a frame's fill covers every place: read it from a frame with no fill. A character laid out nowhere (overset) is 0, and so is one in a hidden frame - it puts no ink down. A character that stands slanted - in a frame that is turned, on a curve, skewed - is read inside its own four corners. Read-only, and nothing in the document changes. Refused in words: text that stands in no frame of its own (a table's cells).

  </details>

- **`kesLastChange`** - Read, `Array of (String | Number) (4)`  
  The change the last kesAfterTextChange event of this story told: [how, start, end, removed]. how is edit, undo or redo; start and end are the characters the change may have touched in the text as it is now (for an undo or a redo the whole story - an undo tells no more); removed is how many characters went, -1 when not known.
  Samples: [story-edit-log.jsx](SAMPLES-2.md#story-edit-logjsx)
  <details><summary>More</summary>

  [none, -1, -1, -1] before the first.

  </details>

- **`kesLocked`** - Read/write, `Boolean`  
  Whether this story's text is locked against editing; true locks it, false unlocks it - the lock InDesign puts on a story checked in to InCopy, put on without exporting anything (no InCopy file, no link; story.lockState stays NONE).
  Samples: [demo-lock-stories.jsx](SAMPLES.md#demo-lock-storiesjsx), [lock-selected-stories.jsx](SAMPLES-2.md#lock-selected-storiesjsx)
  <details><summary>More</summary>

  A person cannot change its text then - typing, Delete, Backspace, cut and paste do nothing (measured) - and a script's contents, insertionPoints, and footnotes, notes, text variables and cross-reference sources added in it are refused with "Object is locked", and find and change passes it by. NOT held - InDesign's DOM does not look at the lock for these (measured): a script's remove() of its text or of the story, changecase(), duplicate() into it, a frame or a table added at an insertion point, convertToTable(), a table's rows added or removed, convertToText(), a cell's text removed, its formatting, and its frames (removing its last frame removes the story). This plug-in's own methods refuse it: kesMove, kesDuplicate and kesInsertGlyph. One undo step. It is SAVED WITH THE DOCUMENT, and InDesign's own menus have no command to take it off: set this false (with this plug-in), or save the document as IDML and open that (IDML has no place for it). A story InCopy manages is refused - check it in or out instead; true also when InCopy's lock holds it. The story's own text only: an anchored frame's text is a story of its own.

  </details>

- **`kesMissingGlyphs`** - Read, `Array of Character`  
  The characters whose glyph the font lacks - the ones InDesign draws as a pink box and the Missing Glyph preflight check lists - as Character objects in text order: of this story, of every story of this document, or of this text.
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [missing-glyphs.jsx](SAMPLES-2.md#missing-glyphsjsx)
  <details><summary>More</summary>

  Composed text is read from what InDesign drew, as the pink box is; overset text - which the preflight check does not look at - is checked against its font's characters, leaving out what InDesign draws itself (tab, return, em space, zero width space and the like). Text that is not drawn is in it too - overset text, hidden conditional text (its parent a HiddenText) and text deleted with Track Changes on (its parent a Change): parentTextFrames is empty for all three. An empty array when none is missing. Read-only.

  </details>

- **`kesOverrides`** - Read, `Array of (Array of (Text | Object (Text properties)) (2))`  
  What of this text's formatting is its own - the local overrides the Paragraph Styles and Character Styles panels mark with a "+": [[text, {property: value, ...}], ...], each run of the text with overrides of its own or of its paragraph, as a Text object, with the overridden properties by the DOM's own names and their values now, as text.properties gives them - so other.properties = run[1] puts the same overrides on other text; [] when it has none. styleOverridden says only whether there are any; a script finds which by comparing every property with its styles'.
  Samples: [what-formats-this-text.jsx](SAMPLES-2.md#what-formats-this-textjsx)
  <details><summary>More</summary>

  Read from the text's own attribute runs (IAttributeStrand) and the DOM's map from an attribute to its properties; an override no DOM property stands for is not listed. Read-only.

  </details>

- **`kesRunInStyles`** - Read, `Array of (Array of (Text | Array of CharacterStyle) (2))`  
  Which character styles this text's paragraphs give it by their nested styles, nested line styles and GREP styles - the formatting a person sees and appliedCharacterStyle and textStyleRanges never show: [[text, [characterStyle, ...]], ...], each run of the text such a style formats as a Text object, with the character styles on it in the order they apply (more than one where a GREP style lies over a nested one); [None] left out; [] when none does.
  Samples: [what-formats-this-text.jsx](SAMPLES-2.md#what-formats-this-textjsx)
  <details><summary>More</summary>

  Read as InDesign composes them (IRunInStylesUtils, the composer's own reckoning): a nested style's "through the first tab" or "up to 2 sentences", a GREP style's expression and a nested line style's lines as they fall now - the story is composed first where an edit left it. Read-only.

  </details>

- **`kesSpellingErrors`** - Read, `Array of (Array of (Text | KIDMCPSpellingErrorKind) (2))`  
  The words InDesign's spelling record marks - those Dynamic Spelling draws a wavy line under - as [text, kind] pairs in text order: of this story (its tables and footnotes too; notes, hidden conditional text and text deleted with Track Changes on left out), of every story of this document, or of this text (a word it touches counts whole: an insertion point inside a word gives the word; a text frame - read its texts[0], or its parentStory). kind is KesSpellingErrorKind.MISSPELLED, REPEATED (the two words as one), UNCAPITALIZED or UNCAPITALIZED_SENTENCE - each word checked in its own language's dictionary, as InDesign does (Japanese is recorded correct) - or UNCHECKED for text InDesign has not checked yet: it checks when it is idle, never while a script runs, and keeps no record at all of a story made while Edit > Spelling > Dynamic Spelling is off (app.spellPreferences.dynamicSpellCheck - turned on, it checks every open document within seconds).
  Samples: [list-spelling-errors.jsx](SAMPLES-2.md#list-spelling-errorsjsx)
  <details><summary>More</summary>

  Each text keeps to its words when text before it is edited, so the entries can be fixed in any order. Read-only.

  </details>

- **`kesStyleEach(kesFormula, [kesPicture], [kesStretch])`** - Method, returns `Array of String`  
  Gives every character of the text - a story, a paragraph, a word, any run of characters - its own size, width, rotation, colour and more by a formula of its number in the text - letters that swell along a line, turn one after another, run through the colours.
  Samples: [demo-can-label.jsx](SAMPLES.md#demo-can-labeljsx), [demo-digital-rain.jsx](SAMPLES.md#demo-digital-rainjsx), [demo-figures-into-words.jsx](SAMPLES.md#demo-figures-into-wordsjsx), [demo-lens-over-text.jsx](SAMPLES.md#demo-lens-over-textjsx), [demo-letters-by-formula.jsx](SAMPLES.md#demo-letters-by-formulajsx), [demo-lights-along-a-path.jsx](SAMPLES.md#demo-lights-along-a-pathjsx), [demo-mass-game.jsx](SAMPLES.md#demo-mass-gamejsx), [demo-ripples-in-text.jsx](SAMPLES.md#demo-ripples-in-textjsx), [rainbow-text.jsx](SAMPLES-2.md#rainbow-textjsx), [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx), [shade-text-by-picture.jsx](SAMPLES-2.md#shade-text-by-picturejsx)
  <details><summary>More</summary>

  The formula is kesPlot's kind, lines of name = expression parted by ; and worked out once for each character from names that have a value beforehand: i, the character's number in the text from 0; n, how many characters the text has; u, i / (n - 1), 0 at the first and 1 at the last; code, the character itself as its Unicode number; word and para, the numbers of its word and its paragraph from 0. And where it stands, for a formula that reads it: line (the number of its line, from 0) and lines (how many lines the text is laid out on); col (its number in its line), cols (how many of the text's characters that line holds) and v (0 at the line's first character, 1 at its last); x and y (the middle of the place it takes, in the rulers' units from the left and up from the bottom of the box round the text) and w and h (that box's width and height) - a label round a can is "a = (x/w - 0.5)*2.6; width = 100*cos(a)", a lens over a text a size that falls off with the distance from a place. Text laid out nowhere (overset) is refused for such a formula. What the formula gives by these names is set, each the number the DOM's own property takes - a length in the unit that property is in, the document's or the script's measurementUnit: size (pointSize), width and height (percent - horizontalScale and verticalScale), rotate (degrees - characterRotation), skew (degrees), shift (baselineShift), track (thousandths of an em - tracking), tint (0 to 100 - fillTint), stroke (strokeWeight) - the DOM's own names are taken for the short ones too (pointSize = 12) - and a fill colour as red, green and blue (0 to 255), or cyan, magenta, yellow and black (0 to 100), or hue (degrees), sat and bri (0 to 100). A name not among them is the formula's own: "a = sin(i/4); size = 12 + 4*a; shift = 3*a". A value past what InDesign takes for an attribute is held to its limit. Colours are unnamed ones, and one asked for twice is one colour. A number in the formula that changes from call to call moves the text - with app.kesShowNow, an animation: "rotate = 20*sin(i/2 + " + phase + ")". The functions and the way of writing are kesPlot's, with ease(t), easein(t), easeout(t), bounce(t) and elastic(t) for a movement from 0 to 1. One undo step, Style Each Character; at the most 100000 characters a call. Refused in words: a formula that cannot be read or gives none of these names, a value that is not a number, opacity (a character has none of its own: tint fades it towards the paper, and an item's opacity is the item's).

  `kesFormula` (String): The formula, as a string.

  `kesPicture` (PageItem, optional): A picture - a page item of this document: a frame with an image, a shape, a group - whose look where each character stands the formula reads by these names: dark (how dark the place shows on white paper: 0 the paper's white, 1 black), cover (how much of the place the picture draws on, 0 to 1), picred, picgreen and picblue (the place's colour as it shows on white paper, 0 to 255 each). A text whose sizes, tints or strokes follow a picture: "size = 6 + 10*dark", "tint = 100*dark", "stroke = 0.6*dark". The picture is drawn by itself, as it prints, and a character reads the mean over the middle of its place; where the picture draws nothing, and for a character laid out nowhere, dark and cover are 0 and the colour is the paper's white. It stands where the text stands, under it or over it - or stretch is true. Refused in words: a picture given to a formula that reads none of these names, and one of these names read with no picture given.

  `kesStretch` (Boolean, optional): true: the picture is taken as lying over the box round the text, stretched to it both ways, wherever the picture stands. false (when left out): each character reads what stands on it.

  Returns: the names of what was set - ["size", "rotate", "colour"]

  </details>

- **`kesTextCounts`** - Read, `Array of Number (16)`  
  The Info panel's counts of the document's stories or of this story, 16 numbers: the composed text's words, characters, lines, paragraphs, full-width, half-width, kana and kanji characters, then the same eight of the overset text.
  Samples: [count-words.jsx](SAMPLES.md#count-wordsjsx), [info-panel-counts.jsx](SAMPLES-2.md#info-panel-countsjsx)
  <details><summary>More</summary>

  A paragraph that runs on into the overset is counted once, where it ends (the Info panel shows it on both sides); an empty story counts nothing, and a story in no frame (document.xmlStories) is refused. The document is composed first. Read-only.

  </details>

- **`kesTypeEach(kesCharacters, kesFormula, [kesPicture], [kesStretch])`** - Method, returns `Number`  
  Types every character of the text over with one chosen from the characters given, by a formula - a picture typed in characters (its dark places the dense ones, its light places the thin: ASCII art, in kana or kanji as well), figures that keep changing, a text that turns into another's letters.
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx)
  <details><summary>More</summary>

  The formula is kesStyleEach's kind and reads the same names - i, n, u, code, word, para; line, lines, col, cols, v, x, y, w, h; with a picture given dark, cover, picred, picgreen, picblue - and count, how many characters there are to choose from. It gives pick - 0 to 1 along the characters given, 0 the first and 1 the last ("pick = dark") - or nth, the chosen one's number from 0, which goes round past the last ("nth = i + 3"). A negative pick or nth leaves that character as it is. Every character keeps its own formatting - size, colour, font - and what holds the text together is never typed over: the ends of lines and paragraphs, tabs, the marks of anchored items, notes and tables; a space is a character as any, and is typed over. The characters are taken in the order given; for a picture put them from the thinnest to the densest (text.kesInk measures that). One undo step, Type Each Character; nothing is changed, and no step made, when every character is the chosen one already. At the most 100000 characters a call. Refused in words: no characters to choose from, or one among them that cannot be typed (a line's end, a tab); a formula that gives neither pick nor nth, or both; a value that is no number.

  `kesCharacters` (String): The characters to choose from, as a string: " .:-=+*#%@", "0123456789".

  `kesFormula` (String): The formula, as a string: it gives pick or nth.

  `kesPicture` (PageItem, optional): A picture - a page item of this document - for a formula that reads dark, cover, picred, picgreen or picblue (kesStyleEach's argument of the same name says what they are).

  `kesStretch` (Boolean, optional): true: the picture is taken as lying over the box round the text. false (when left out): each character reads what stands on it.

  Returns: the number of characters changed

  </details>

- **`kesVertical`** - Read/write, `Boolean`  
  Whether this story is set vertically - its lines run from top to bottom, one after another from the right of the frame to the left; true sets it so, false horizontally.
  Samples: [demo-story-direction.jsx](SAMPLES.md#demo-story-directionjsx), [story-direction.jsx](SAMPLES-2.md#story-directionjsx), [story-right-to-left.jsx](SAMPLES-2.md#story-right-to-leftjsx), [story-vertical.jsx](SAMPLES-2.md#story-verticaljsx)
  <details><summary>More</summary>

  It is InDesign's own story orientation (a Japanese InDesign's storyPreferences.storyOrientation), on a Story in every language version: it is written the way an IDML file's StoryOrientation is read, by InDesign's own command, so the document keeps nothing of this plug-in and opens the same without it. Only the orientation: how the letters stand in the lines is the paragraph's composer's and the characters' own - a Japanese composer sets kana and kanji upright and Roman letters on their side. One undo step; setting what it is already does nothing. Made and measured on a Japanese InDesign; on other language versions it is not yet measured.

  </details>

- **`kesWordCount`** - Read, `Number`  
  The words in the document - every story a person can reach - or in this story, counted as InDesign's Info panel counts them: the overset text's too, and a story's footnotes and table cells.
  Samples: [count-words.jsx](SAMPLES.md#count-wordsjsx), [info-panel-counts.jsx](SAMPLES-2.md#info-panel-countsjsx)
  <details><summary>More</summary>

  A script's own count (words.length) cuts only at spaces, so a Japanese sentence reads as one word, and leaves the cells and footnotes out. kesTextCounts has the characters, lines and paragraphs, and keeps the overset apart. Only text in a frame is counted: a story in no frame (document.xmlStories - XML not placed yet) is refused. The document is composed first. Read-only.

  </details>

## Text

_characters, words, lines, paragraphs, insertion points and every other text object_

- **`kesCaret`** - Read, `Array of (PageItem | Cell | Number)`  
  The X and Y the Info panel shows with the caret placed here (Window > Info): [container, x, y] - the DOM's own point (horizontalOffset, baseline) in the axes of what holds the text, as it was before it was rotated or scaled, from the top-left of where it is laid out: the column of a text frame, inside the frame's insets (in a second column, from that column's left); a table cell's text area, inside the cell's insets; the path a text runs on, from the path's top-left.
  Samples: [caret-position.jsx](SAMPLES.md#caret-positionjsx)
  <details><summary>More</summary>

  The container is that frame, cell or path. In vertical text the axes turn with the lines: x runs down the line from the top, y across from the right. In the script's units (app.scriptPreferences.measurementUnit, or the document's rulers). At a longer text, its start. null where the text is overset. Read-only; composes the story to answer, as horizontalOffset does.

  </details>

- **`kesCaretLine`** - Read, `Array of (Page | Number)`  
  The caret InDesign draws before this text (at an insertion point, there; at a longer text, before its first character): [page, x1, y1, x2, y2], its two ends from that page's top-left in the script's units - the form app.kesPointer gives a point in, so [page, x1, y1] goes to layoutWindow.kesItemAt or pageItem.kesContains as it is; page.bounds[1] + x and page.bounds[0] + y are the document's coordinates.
  Samples: [caret-position.jsx](SAMPLES.md#caret-positionjsx)
  <details><summary>More</summary>

  The page under the caret; on the pasteboard, the nearest page of its spread. Upright in horizontal text, lying across the line in vertical text, turned with a rotated frame or a path - what a script cannot read (an insertion point's ascent and descent are 0). null where the text is overset. Read-only; composes the story to answer.

  </details>

- **`kesClearRuby()`** - Method, returns `String`  
  Removes every ruby attribute from this text - all thirty, so nothing is left behind that the scripting DOM cannot reach.
  Samples: [ruby-in-selection.jsx](SAMPLES-2.md#ruby-in-selectionjsx)
  <details><summary>More</summary>

  Call it on any text: app.selection[0] when text is selected, or a character, word, line or paragraph. Returns how many characters were cleared, or why none were.

  Returns: what was cleared, or the refusal

  </details>

- **`kesColorFrom(kesPicture, [kesShades], [kesStretch])`** - Method, returns `Number`  
  Gives every character of the text the colour a picture has where the character stands - a picture shown by the colours of ordinary text, as the plants of a field are grown to show one.
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [color-text-from-picture.jsx](SAMPLES.md#color-text-from-picturejsx), [demo-picture-in-text.jsx](SAMPLES.md#demo-picture-in-textjsx)
  <details><summary>More</summary>

  The picture is a page item of this document: a frame with a placed image, a shape, a group - whatever it draws. It is drawn by itself, as it prints, and a character takes, as its fill, the mean colour the picture draws over the character's place, as it shows on white paper. A character is left as it is where the picture draws on less than half of its place - off the picture, outside a star's points, through a hole - and where it is laid out nowhere (overset). The picture stands where the text stands, under it or over it; or stretch is true, and it is taken as lying over the box round the text, wherever it stands - on the pasteboard, on another page. The colours are held to a few shades each of red, green and blue (6 when left out; 2 to 16), so the document gains few colours - unnamed ones, one made once however many characters take it - and neighbours of one colour go in one command. Called on a story - all of it that is laid out, its tables' cells and footnotes too - or on any text: a paragraph, a selection, a cell's. Afterwards the picture may be hidden or removed, and the text keeps its colours. One undo step, Colour Text from Picture. Refused in words: an item of another document, a picture with no size, a picture that holds the text itself (the text's own frame: its characters would be drawn into the picture), text none of which stands on what the picture draws - a hidden picture draws nothing.

  `kesPicture` (PageItem): The picture: a page item of this document - a frame with an image, a shape, a group.

  `kesShades` (Number, optional): How many shades each of red, of green and of blue the colours are held to: 2 to 16. Left out: 6.

  `kesStretch` (Boolean, optional): true: the picture is taken as lying over the box round the text, stretched to it both ways, wherever the picture stands. false (when left out): the picture colours what stands on it.

  Returns: the number of characters given a colour

  </details>

- **`kesFindMissingGlyphs([kesLayers], [kesPasteboard], [kesNonprinting])`** - Method, returns `Array of Character`  
  The characters kesMissingGlyphs gives, in the scope the Missing Glyph preflight check takes (Preflight Options' Include): only frames on layers that are visible and printable, on a page, and not marked Nonprinting - by default, as the preflight's defaults.
  Samples: [missing-glyphs.jsx](SAMPLES-2.md#missing-glyphsjsx)
  <details><summary>More</summary>

  Text in no frame (overset, hidden conditional text, text deleted with Track Changes on) is always in it - the preflight does not look at it at all. kesMissingGlyphs is everything.

  `kesLayers` (ExportLayers or String, optional): Which layers' frames: ExportLayerOptions.EXPORT_VISIBLE_PRINTABLE_LAYERS (default), EXPORT_VISIBLE_LAYERS or EXPORT_ALL_LAYERS, as a PDF export's exportWhichLayers - or the words "visiblePrintable", "visible" or "all".

  `kesPasteboard` (Boolean, optional): true: frames on the pasteboard too. Default false.

  `kesNonprinting` (Boolean, optional): true: frames marked Nonprinting too. Default false.

  Returns: the characters

  </details>

- **`kesInk`** - Read, `Array of Number`  
  How much ink each character of the text puts on its place, as it is drawn: an array with a number for every character, 0 (nothing: a space) to 1 (its place all covered).
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx)
  <details><summary>More</summary>

  Measured, not guessed - the text's own frame is drawn by itself, as it prints, and each character's place read - so it is the character in its font, size and weight: W against a full stop, a dense kanji against a thin one. For putting characters in order from the thinnest to the densest, which kesTypeEach types a picture by. What else the frame draws on a character's place counts as ink - a frame's fill covers every place: read it from a frame with no fill. A character laid out nowhere (overset) is 0, and so is one in a hidden frame - it puts no ink down. A character that stands slanted - in a frame that is turned, on a curve, skewed - is read inside its own four corners. Read-only, and nothing in the document changes. Refused in words: text that stands in no frame of its own (a table's cells).

  </details>

- **`kesInsertGlyph(kesGlyph)`** - Method, returns `String`  
  Puts in, before this text (an insertion point: there), the glyph of this ID of the font applied there - one with no character of its own too, as the Glyphs panel does: a U+FFFD (U+001A for a non-Roman font) that draws the glyph.
  Samples: [insert-glyph-by-id.jsx](SAMPLES-2.md#insert-glyph-by-idjsx)
  <details><summary>More</summary>

  One undo step. Returns what was put in; when nothing could be (a glyph ID past the font's last, a place InDesign refuses it, text locked against editing - story.kesLocked or InCopy's lock), it throws, saying why.

  `kesGlyph` (Number): The glyph's ID (GID/CID) in the font applied there.

  Returns: what was put in

  </details>

- **`kesLineBoxes`** - Read, `Array of (Array of (Page | Array of Measurement (4)) (2))`  
  Where this text stands on the page, line by line: [[page, [y1, x1, y2, x2]], ...] - for each line it is laid out on, the box selecting it highlights there (from the caret before its first character on that line to the caret after its last, the line's full height), in the rulers' coordinates and the script's units as geometricBounds is written, so page.rectangles.add({ geometricBounds: box }) lies on it; with the page under it (on the pasteboard, the nearest page of its spread).
  Samples: [box-every-line.jsx](SAMPLES.md#box-every-linejsx)
  <details><summary>More</summary>

  A turned frame or a path gives the box round the turned line. A script has to build it from horizontalOffset, baseline and ascent, which go wrong in vertical text, on a path and in a turned frame, or measure outlines it makes and removes. Its lines in order; the lines laid out end it - [] where it is all overset. Read-only; composes the story to answer, as horizontalOffset does.

  </details>

- **`kesMissingGlyphs`** - Read, `Array of Character`  
  The characters whose glyph the font lacks - the ones InDesign draws as a pink box and the Missing Glyph preflight check lists - as Character objects in text order: of this story, of every story of this document, or of this text.
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [missing-glyphs.jsx](SAMPLES-2.md#missing-glyphsjsx)
  <details><summary>More</summary>

  Composed text is read from what InDesign drew, as the pink box is; overset text - which the preflight check does not look at - is checked against its font's characters, leaving out what InDesign draws itself (tab, return, em space, zero width space and the like). Text that is not drawn is in it too - overset text, hidden conditional text (its parent a HiddenText) and text deleted with Track Changes on (its parent a Change): parentTextFrames is empty for all three. An empty array when none is missing. Read-only.

  </details>

- **`kesOverrides`** - Read, `Array of (Array of (Text | Object (Text properties)) (2))`  
  What of this text's formatting is its own - the local overrides the Paragraph Styles and Character Styles panels mark with a "+": [[text, {property: value, ...}], ...], each run of the text with overrides of its own or of its paragraph, as a Text object, with the overridden properties by the DOM's own names and their values now, as text.properties gives them - so other.properties = run[1] puts the same overrides on other text; [] when it has none. styleOverridden says only whether there are any; a script finds which by comparing every property with its styles'.
  Samples: [what-formats-this-text.jsx](SAMPLES-2.md#what-formats-this-textjsx)
  <details><summary>More</summary>

  Read from the text's own attribute runs (IAttributeStrand) and the DOM's map from an attribute to its properties; an override no DOM property stands for is not listed. Read-only.

  </details>

- **`kesRunInStyles`** - Read, `Array of (Array of (Text | Array of CharacterStyle) (2))`  
  Which character styles this text's paragraphs give it by their nested styles, nested line styles and GREP styles - the formatting a person sees and appliedCharacterStyle and textStyleRanges never show: [[text, [characterStyle, ...]], ...], each run of the text such a style formats as a Text object, with the character styles on it in the order they apply (more than one where a GREP style lies over a nested one); [None] left out; [] when none does.
  Samples: [what-formats-this-text.jsx](SAMPLES-2.md#what-formats-this-textjsx)
  <details><summary>More</summary>

  Read as InDesign composes them (IRunInStylesUtils, the composer's own reckoning): a nested style's "through the first tab" or "up to 2 sentences", a GREP style's expression and a nested line style's lines as they fall now - the story is composed first where an edit left it. Read-only.

  </details>

- **`kesSpellingErrors`** - Read, `Array of (Array of (Text | KIDMCPSpellingErrorKind) (2))`  
  The words InDesign's spelling record marks - those Dynamic Spelling draws a wavy line under - as [text, kind] pairs in text order: of this story (its tables and footnotes too; notes, hidden conditional text and text deleted with Track Changes on left out), of every story of this document, or of this text (a word it touches counts whole: an insertion point inside a word gives the word; a text frame - read its texts[0], or its parentStory). kind is KesSpellingErrorKind.MISSPELLED, REPEATED (the two words as one), UNCAPITALIZED or UNCAPITALIZED_SENTENCE - each word checked in its own language's dictionary, as InDesign does (Japanese is recorded correct) - or UNCHECKED for text InDesign has not checked yet: it checks when it is idle, never while a script runs, and keeps no record at all of a story made while Edit > Spelling > Dynamic Spelling is off (app.spellPreferences.dynamicSpellCheck - turned on, it checks every open document within seconds).
  Samples: [list-spelling-errors.jsx](SAMPLES-2.md#list-spelling-errorsjsx)
  <details><summary>More</summary>

  Each text keeps to its words when text before it is edited, so the entries can be fixed in any order. Read-only.

  </details>

- **`kesStyleEach(kesFormula, [kesPicture], [kesStretch])`** - Method, returns `Array of String`  
  Gives every character of the text - a story, a paragraph, a word, any run of characters - its own size, width, rotation, colour and more by a formula of its number in the text - letters that swell along a line, turn one after another, run through the colours.
  Samples: [demo-can-label.jsx](SAMPLES.md#demo-can-labeljsx), [demo-digital-rain.jsx](SAMPLES.md#demo-digital-rainjsx), [demo-figures-into-words.jsx](SAMPLES.md#demo-figures-into-wordsjsx), [demo-lens-over-text.jsx](SAMPLES.md#demo-lens-over-textjsx), [demo-letters-by-formula.jsx](SAMPLES.md#demo-letters-by-formulajsx), [demo-lights-along-a-path.jsx](SAMPLES.md#demo-lights-along-a-pathjsx), [demo-mass-game.jsx](SAMPLES.md#demo-mass-gamejsx), [demo-ripples-in-text.jsx](SAMPLES.md#demo-ripples-in-textjsx), [rainbow-text.jsx](SAMPLES-2.md#rainbow-textjsx), [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx), [shade-text-by-picture.jsx](SAMPLES-2.md#shade-text-by-picturejsx)
  <details><summary>More</summary>

  The formula is kesPlot's kind, lines of name = expression parted by ; and worked out once for each character from names that have a value beforehand: i, the character's number in the text from 0; n, how many characters the text has; u, i / (n - 1), 0 at the first and 1 at the last; code, the character itself as its Unicode number; word and para, the numbers of its word and its paragraph from 0. And where it stands, for a formula that reads it: line (the number of its line, from 0) and lines (how many lines the text is laid out on); col (its number in its line), cols (how many of the text's characters that line holds) and v (0 at the line's first character, 1 at its last); x and y (the middle of the place it takes, in the rulers' units from the left and up from the bottom of the box round the text) and w and h (that box's width and height) - a label round a can is "a = (x/w - 0.5)*2.6; width = 100*cos(a)", a lens over a text a size that falls off with the distance from a place. Text laid out nowhere (overset) is refused for such a formula. What the formula gives by these names is set, each the number the DOM's own property takes - a length in the unit that property is in, the document's or the script's measurementUnit: size (pointSize), width and height (percent - horizontalScale and verticalScale), rotate (degrees - characterRotation), skew (degrees), shift (baselineShift), track (thousandths of an em - tracking), tint (0 to 100 - fillTint), stroke (strokeWeight) - the DOM's own names are taken for the short ones too (pointSize = 12) - and a fill colour as red, green and blue (0 to 255), or cyan, magenta, yellow and black (0 to 100), or hue (degrees), sat and bri (0 to 100). A name not among them is the formula's own: "a = sin(i/4); size = 12 + 4*a; shift = 3*a". A value past what InDesign takes for an attribute is held to its limit. Colours are unnamed ones, and one asked for twice is one colour. A number in the formula that changes from call to call moves the text - with app.kesShowNow, an animation: "rotate = 20*sin(i/2 + " + phase + ")". The functions and the way of writing are kesPlot's, with ease(t), easein(t), easeout(t), bounce(t) and elastic(t) for a movement from 0 to 1. One undo step, Style Each Character; at the most 100000 characters a call. Refused in words: a formula that cannot be read or gives none of these names, a value that is not a number, opacity (a character has none of its own: tint fades it towards the paper, and an item's opacity is the item's).

  `kesFormula` (String): The formula, as a string.

  `kesPicture` (PageItem, optional): A picture - a page item of this document: a frame with an image, a shape, a group - whose look where each character stands the formula reads by these names: dark (how dark the place shows on white paper: 0 the paper's white, 1 black), cover (how much of the place the picture draws on, 0 to 1), picred, picgreen and picblue (the place's colour as it shows on white paper, 0 to 255 each). A text whose sizes, tints or strokes follow a picture: "size = 6 + 10*dark", "tint = 100*dark", "stroke = 0.6*dark". The picture is drawn by itself, as it prints, and a character reads the mean over the middle of its place; where the picture draws nothing, and for a character laid out nowhere, dark and cover are 0 and the colour is the paper's white. It stands where the text stands, under it or over it - or stretch is true. Refused in words: a picture given to a formula that reads none of these names, and one of these names read with no picture given.

  `kesStretch` (Boolean, optional): true: the picture is taken as lying over the box round the text, stretched to it both ways, wherever the picture stands. false (when left out): each character reads what stands on it.

  Returns: the names of what was set - ["size", "rotate", "colour"]

  </details>

- **`kesTypeEach(kesCharacters, kesFormula, [kesPicture], [kesStretch])`** - Method, returns `Number`  
  Types every character of the text over with one chosen from the characters given, by a formula - a picture typed in characters (its dark places the dense ones, its light places the thin: ASCII art, in kana or kanji as well), figures that keep changing, a text that turns into another's letters.
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx)
  <details><summary>More</summary>

  The formula is kesStyleEach's kind and reads the same names - i, n, u, code, word, para; line, lines, col, cols, v, x, y, w, h; with a picture given dark, cover, picred, picgreen, picblue - and count, how many characters there are to choose from. It gives pick - 0 to 1 along the characters given, 0 the first and 1 the last ("pick = dark") - or nth, the chosen one's number from 0, which goes round past the last ("nth = i + 3"). A negative pick or nth leaves that character as it is. Every character keeps its own formatting - size, colour, font - and what holds the text together is never typed over: the ends of lines and paragraphs, tabs, the marks of anchored items, notes and tables; a space is a character as any, and is typed over. The characters are taken in the order given; for a picture put them from the thinnest to the densest (text.kesInk measures that). One undo step, Type Each Character; nothing is changed, and no step made, when every character is the chosen one already. At the most 100000 characters a call. Refused in words: no characters to choose from, or one among them that cannot be typed (a line's end, a tab); a formula that gives neither pick nor nth, or both; a value that is no number.

  `kesCharacters` (String): The characters to choose from, as a string: " .:-=+*#%@", "0123456789".

  `kesFormula` (String): The formula, as a string: it gives pick or nth.

  `kesPicture` (PageItem, optional): A picture - a page item of this document - for a formula that reads dark, cover, picred, picgreen or picblue (kesStyleEach's argument of the same name says what they are).

  `kesStretch` (Boolean, optional): true: the picture is taken as lying over the box round the text. false (when left out): each character reads what stands on it.

  Returns: the number of characters changed

  </details>

## Character

- **`kesActualFont`** - Read, `String or NothingEnum`  
  The font this character is drawn in, as Font.name gives one ("family<tab>style" - app.fonts.itemByName takes it): for a composite font, the font of its that draws this character (its kanji, kana or roman font, as the composite font's entries give it), which appliedFont - the composite font itself - does not say.
  Samples: [glyph-of-selected-characters.jsx](SAMPLES.md#glyph-of-selected-charactersjsx)
  <details><summary>More</summary>

  NothingEnum.NOTHING for a character no composed line holds (overset, hidden conditional text). Read from the composed lines. Read-only.

  </details>

- **`kesGlyphID`** - Read, `Number or NothingEnum`  
  The glyph InDesign draws for this character as composed - its GID, the number the Glyphs panel shows (GID, or CID for a CID font) and findGlyph's glyphID and kesInsertGlyph take: an alternate the Glyphs panel put in, an OpenType feature's substitute, a vertical form are read as drawn.
  Samples: [glyph-of-selected-characters.jsx](SAMPLES.md#glyph-of-selected-charactersjsx)
  <details><summary>More</summary>

  Two characters drawn as one ligature both read its GID. NothingEnum.NOTHING for a character no composed line holds (overset, hidden conditional text). Read from the composed lines - the story is composed first where an edit left it. Read-only.

  </details>

- **`kesRubyBase`** - Read, `String`  
  The base characters the ruby run covering this character sits on.
  Samples: [ruby-in-selection.jsx](SAMPLES-2.md#ruby-in-selectionjsx)
  <details><summary>More</summary>

  Empty when no visible ruby is here.

  </details>

- **`kesRubyOn`** - Read, `Boolean`  
  Whether ruby a reader would actually see sits on this character.
  Samples: [ruby-in-selection.jsx](SAMPLES-2.md#ruby-in-selectionjsx)
  <details><summary>More</summary>

  Unlike rubyFlag, an invisible reading counts as no ruby.

  </details>

## Line

- **`kesEndsWithHyphen`** - Read, `Boolean`  
  True when this line ends in a hyphen, of any of three kinds - its last character says which: a letter for the composer's own automatic hyphenation (the hyphen drawn there is no character of the text, so Find cannot find it and a script can only guess it from the words either side of the break), SpecialCharacters.DISCRETIONARY_HYPHEN for a discretionary hyphen used, "-" for a hard hyphen.
  Samples: [line-check.jsx](SAMPLES-2.md#line-checkjsx)
  <details><summary>More</summary>

  Automatic hyphenation needs the paragraph's hyphenation on and a language with a hyphenation dictionary (a Japanese paragraph's English words are not hyphenated). kesHyphenationViolation says whether the hyphen was one the paragraph's settings did not want. The line is read as composed now. Read-only.

  </details>

- **`kesHjViolation`** - Read, `Number`  
  The composer's own rating of how far this line breaks its paragraph's justification settings, kept with the line when it was set (0 none up to 100 complete) - measured 0, 60 or 100 only: 60 on nearly every justified line of a narrow column whatever its spacing, 100 on the worst lines of the Adobe Single-line Composer, 0 on ragged and Japanese lines.
  Samples: [line-check.jsx](SAMPLES-2.md#line-checkjsx)
  <details><summary>More</summary>

  It is NOT the shade of InDesign's H&J Violations highlight (measured 2026-11-08: in a very narrow column, highlighted and unhighlighted lines both read 60) - to see those, turn textPreferences.highlightHjViolations on. A line that is not justified has none to break. The line is read as composed now; a story waiting to be composed is composed first. Read-only.

  </details>

- **`kesHyphenationViolation`** - Read, `Boolean`  
  True when the composer had to end this line with a hyphen its paragraph's hyphenation settings did not want.
  Samples: [line-check.jsx](SAMPLES-2.md#line-checkjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesKeepsViolation`** - Read, `Boolean`  
  True when this line could not be placed as its paragraph's keep options ask - the line InDesign's Keeps Violations highlight (textPreferences.highlightKeeps) marks.
  Samples: [line-check.jsx](SAMPLES-2.md#line-checkjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesTightness`** - Read, `KIDMCPTightness`  
  How tight the composer set this line's spacing: KesTightness.VERY_LOOSE, LOOSE, NORMAL, TIGHT, VERY_TIGHT, or UNKNOWN - the rating the paragraph composer weighs to keep neighbouring lines alike.
  Samples: [line-check.jsx](SAMPLES-2.md#line-checkjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

## TextStyleRange

- **`kesFindMissingGlyphs([kesLayers], [kesPasteboard], [kesNonprinting])`** - Method, returns `Array of Character`  
  The characters kesMissingGlyphs gives, in the scope the Missing Glyph preflight check takes (Preflight Options' Include): only frames on layers that are visible and printable, on a page, and not marked Nonprinting - by default, as the preflight's defaults.
  Samples: [missing-glyphs.jsx](SAMPLES-2.md#missing-glyphsjsx)
  <details><summary>More</summary>

  Text in no frame (overset, hidden conditional text, text deleted with Track Changes on) is always in it - the preflight does not look at it at all. kesMissingGlyphs is everything.

  `kesLayers` (ExportLayers or String, optional): Which layers' frames: ExportLayerOptions.EXPORT_VISIBLE_PRINTABLE_LAYERS (default), EXPORT_VISIBLE_LAYERS or EXPORT_ALL_LAYERS, as a PDF export's exportWhichLayers - or the words "visiblePrintable", "visible" or "all".

  `kesPasteboard` (Boolean, optional): true: frames on the pasteboard too. Default false.

  `kesNonprinting` (Boolean, optional): true: frames marked Nonprinting too. Default false.

  Returns: the characters

  </details>

- **`kesMissingGlyphs`** - Read, `Array of Character`  
  The characters whose glyph the font lacks - the ones InDesign draws as a pink box and the Missing Glyph preflight check lists - as Character objects in text order: of this story, of every story of this document, or of this text.
  Samples: [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx), [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx), [missing-glyphs.jsx](SAMPLES-2.md#missing-glyphsjsx)
  <details><summary>More</summary>

  Composed text is read from what InDesign drew, as the pink box is; overset text - which the preflight check does not look at - is checked against its font's characters, leaving out what InDesign draws itself (tab, return, em space, zero width space and the like). Text that is not drawn is in it too - overset text, hidden conditional text (its parent a HiddenText) and text deleted with Track Changes on (its parent a Change): parentTextFrames is empty for all three. An empty array when none is missing. Read-only.

  </details>

- **`kesOverrides`** - Read, `Array of (Array of (Text | Object (Text properties)) (2))`  
  What of this text's formatting is its own - the local overrides the Paragraph Styles and Character Styles panels mark with a "+": [[text, {property: value, ...}], ...], each run of the text with overrides of its own or of its paragraph, as a Text object, with the overridden properties by the DOM's own names and their values now, as text.properties gives them - so other.properties = run[1] puts the same overrides on other text; [] when it has none. styleOverridden says only whether there are any; a script finds which by comparing every property with its styles'.
  Samples: [what-formats-this-text.jsx](SAMPLES-2.md#what-formats-this-textjsx)
  <details><summary>More</summary>

  Read from the text's own attribute runs (IAttributeStrand) and the DOM's map from an attribute to its properties; an override no DOM property stands for is not listed. Read-only.

  </details>

- **`kesRunInStyles`** - Read, `Array of (Array of (Text | Array of CharacterStyle) (2))`  
  Which character styles this text's paragraphs give it by their nested styles, nested line styles and GREP styles - the formatting a person sees and appliedCharacterStyle and textStyleRanges never show: [[text, [characterStyle, ...]], ...], each run of the text such a style formats as a Text object, with the character styles on it in the order they apply (more than one where a GREP style lies over a nested one); [None] left out; [] when none does.
  Samples: [what-formats-this-text.jsx](SAMPLES-2.md#what-formats-this-textjsx)
  <details><summary>More</summary>

  Read as InDesign composes them (IRunInStylesUtils, the composer's own reckoning): a nested style's "through the first tab" or "up to 2 sentences", a GREP style's expression and a nested line style's lines as they fall now - the story is composed first where an edit left it. Read-only.

  </details>

- **`kesSpellingErrors`** - Read, `Array of (Array of (Text | KIDMCPSpellingErrorKind) (2))`  
  The words InDesign's spelling record marks - those Dynamic Spelling draws a wavy line under - as [text, kind] pairs in text order: of this story (its tables and footnotes too; notes, hidden conditional text and text deleted with Track Changes on left out), of every story of this document, or of this text (a word it touches counts whole: an insertion point inside a word gives the word; a text frame - read its texts[0], or its parentStory). kind is KesSpellingErrorKind.MISSPELLED, REPEATED (the two words as one), UNCAPITALIZED or UNCAPITALIZED_SENTENCE - each word checked in its own language's dictionary, as InDesign does (Japanese is recorded correct) - or UNCHECKED for text InDesign has not checked yet: it checks when it is idle, never while a script runs, and keeps no record at all of a story made while Edit > Spelling > Dynamic Spelling is off (app.spellPreferences.dynamicSpellCheck - turned on, it checks every open document within seconds).
  Samples: [list-spelling-errors.jsx](SAMPLES-2.md#list-spelling-errorsjsx)
  <details><summary>More</summary>

  Each text keeps to its words when text before it is edited, so the entries can be fixed in any order. Read-only.

  </details>

## Table

- **`kesLabels`** - Read, `Array of (Array of String (2))`  
  Every label this object holds, as [key, value] pairs: the Script Label panel's own (key "Label" - what label reads) first when there is one, then each one insertLabel(key, value) put here, in the order kept. extractLabel needs the key and nothing else lists them.
  Samples: [labels-of-selection.jsx](SAMPLES-2.md#labels-of-selectionjsx)
  <details><summary>More</summary>

  A key whose value is set to "" is gone. [] for none. On every object that has insertLabel - documents, books, tables and cells too. Read-only.

  </details>

## Row

- **`kesDuplicate(kesReference, kesPosition)`** - Method, returns `Number`  
  Copies this row (or column) - or side-by-side rows, rows.itemByRange(a, b) - to another place of its table, as dragging it with Alt does: the copy has its cells' text, formatting, styles, graphics and anchored objects.
  Samples: [copy-column-to-the-end.jsx](SAMPLES.md#copy-column-to-the-endjsx), [duplicate-row-below.jsx](SAMPLES.md#duplicate-row-belowjsx)
  <details><summary>More</summary>

  One undo step, InDesign's own. Returns the copy's index (each one's, for several). Rows are copied within their part of the table (header, body or footer: the reference is a row of the same part), and a merged cell across the edge of what is copied, or of the place it goes, is refused in words (unmerge it first). A table in a locked story (story.kesLocked, or InCopy's lock) is refused.

  `kesReference` (Any): A row (for rows) or a column (for columns) of the same table.

  `kesPosition` (LocationOptions or String): LocationOptions.BEFORE or LocationOptions.AFTER the reference - or the words "before" or "after".

  Returns: the copy's index

  </details>

- **`kesMove(kesReference, kesPosition)`** - Method, returns `Number`  
  Moves this row (or column) - or side-by-side rows, rows.itemByRange(a, b) - to another place of its table, as dragging it does: its cells' text, formatting, styles, graphics and anchored objects go with it (a script otherwise adds a row, copies contents over and removes the old one, losing what contents does not carry).
  Samples: [move-rows-to-the-top.jsx](SAMPLES-2.md#move-rows-to-the-topjsx), [sort-table-rows.jsx](SAMPLES-2.md#sort-table-rowsjsx)
  <details><summary>More</summary>

  One undo step, InDesign's own. Returns its index after the move (each one's, for several). Rows move within their part of the table (header, body or footer: the reference is a row of the same part), and a merged cell across the edge of what moves, or of the place it goes, is refused in words (unmerge it first). A table in a locked story (story.kesLocked, or InCopy's lock) is refused.

  `kesReference` (Any): A row (for rows) or a column (for columns) of the same table, not one of those moved.

  `kesPosition` (LocationOptions or String): LocationOptions.BEFORE or LocationOptions.AFTER the reference - or the words "before" or "after".

  Returns: its index after the move

  </details>

- **`kesParentPage`** - Read, `Page`  
  The page the text frame this is laid out in stands on: null when it is overset (its row pushed out of the last frame) or the frame is on the pasteboard.
  Samples: [outline-a-cell.jsx](SAMPLES-2.md#outline-a-celljsx)
  <details><summary>More</summary>

  A header or footer row answers for the first frame of its table.

  </details>

- **`kesParentTextFrame`** - Read, `TextFrame`  
  The text frame this is laid out in: null when it is overset (its row pushed out of the last frame).
  Samples: [outline-a-cell.jsx](SAMPLES-2.md#outline-a-celljsx)
  <details><summary>More</summary>

  A header or footer row answers for the first frame of its table.

  </details>

## Column

- **`kesDuplicate(kesReference, kesPosition)`** - Method, returns `Number`  
  Copies this row (or column) - or side-by-side rows, rows.itemByRange(a, b) - to another place of its table, as dragging it with Alt does: the copy has its cells' text, formatting, styles, graphics and anchored objects.
  Samples: [copy-column-to-the-end.jsx](SAMPLES.md#copy-column-to-the-endjsx), [duplicate-row-below.jsx](SAMPLES.md#duplicate-row-belowjsx)
  <details><summary>More</summary>

  One undo step, InDesign's own. Returns the copy's index (each one's, for several). Rows are copied within their part of the table (header, body or footer: the reference is a row of the same part), and a merged cell across the edge of what is copied, or of the place it goes, is refused in words (unmerge it first). A table in a locked story (story.kesLocked, or InCopy's lock) is refused.

  `kesReference` (Any): A row (for rows) or a column (for columns) of the same table.

  `kesPosition` (LocationOptions or String): LocationOptions.BEFORE or LocationOptions.AFTER the reference - or the words "before" or "after".

  Returns: the copy's index

  </details>

- **`kesMove(kesReference, kesPosition)`** - Method, returns `Number`  
  Moves this row (or column) - or side-by-side rows, rows.itemByRange(a, b) - to another place of its table, as dragging it does: its cells' text, formatting, styles, graphics and anchored objects go with it (a script otherwise adds a row, copies contents over and removes the old one, losing what contents does not carry).
  Samples: [move-rows-to-the-top.jsx](SAMPLES-2.md#move-rows-to-the-topjsx), [sort-table-rows.jsx](SAMPLES-2.md#sort-table-rowsjsx)
  <details><summary>More</summary>

  One undo step, InDesign's own. Returns its index after the move (each one's, for several). Rows move within their part of the table (header, body or footer: the reference is a row of the same part), and a merged cell across the edge of what moves, or of the place it goes, is refused in words (unmerge it first). A table in a locked story (story.kesLocked, or InCopy's lock) is refused.

  `kesReference` (Any): A row (for rows) or a column (for columns) of the same table, not one of those moved.

  `kesPosition` (LocationOptions or String): LocationOptions.BEFORE or LocationOptions.AFTER the reference - or the words "before" or "after".

  Returns: its index after the move

  </details>

## Cell

- **`kesGeometricBounds`** - Read, `Array of Measurement (4)`  
  The cell's box as geometricBounds gives a rectangle's: [top, left, bottom, right] in the rulers' coordinates and the script's units, along the centres of its strokes - cell.width by cell.height. page.rectangles.add({geometricBounds: cell.kesGeometricBounds}) covers the cell.
  Samples: [outline-a-cell.jsx](SAMPLES-2.md#outline-a-celljsx)
  <details><summary>More</summary>

  A frame turned or skewed gives the box around the cell, as a turned rectangle's geometricBounds is. A merged cell answers for the whole of it. [] when the cell is laid out nowhere (its row pushed out of the last frame). Read-only.

  </details>

- **`kesLabels`** - Read, `Array of (Array of String (2))`  
  Every label this object holds, as [key, value] pairs: the Script Label panel's own (key "Label" - what label reads) first when there is one, then each one insertLabel(key, value) put here, in the order kept. extractLabel needs the key and nothing else lists them.
  Samples: [labels-of-selection.jsx](SAMPLES-2.md#labels-of-selectionjsx)
  <details><summary>More</summary>

  A key whose value is set to "" is gone. [] for none. On every object that has insertLabel - documents, books, tables and cells too. Read-only.

  </details>

- **`kesParentPage`** - Read, `Page`  
  The page the text frame this is laid out in stands on: null when it is overset (its row pushed out of the last frame) or the frame is on the pasteboard.
  Samples: [outline-a-cell.jsx](SAMPLES-2.md#outline-a-celljsx)
  <details><summary>More</summary>

  A header or footer row answers for the first frame of its table.

  </details>

- **`kesParentTextFrame`** - Read, `TextFrame`  
  The text frame this is laid out in: null when it is overset (its row pushed out of the last frame).
  Samples: [outline-a-cell.jsx](SAMPLES-2.md#outline-a-celljsx)
  <details><summary>More</summary>

  A header or footer row answers for the first frame of its table.

  </details>

## Footnote

- **`kesNoteNumberText`** - Read, `String`  
  The note's number as the note itself shows it at its start - it can differ from kesNumberText when the prefix and suffix are shown on one side only.
  Samples: [note-numbers.jsx](SAMPLES-2.md#note-numbersjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesNumber`** - Read, `Number`  
  The number InDesign gives this note as Footnote Options (or Endnote Options) count: from their Start At, restarting every page, spread or section where they say so - not its index in the story.
  Samples: [note-numbers.jsx](SAMPLES-2.md#note-numbersjsx)
  <details><summary>More</summary>

  The story is composed through the note's reference first, so an edit that moved the reference to another page is counted. Read-only.

  </details>

- **`kesNumberText`** - Read, `String`  
  The note's number as its reference in the text shows it: in the numbering style (1, i, a, *...) with the prefix and suffix where the options show them there.
  Samples: [note-numbers.jsx](SAMPLES-2.md#note-numbersjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

## EndnoteAnchor

- **`kesNoteNumberText`** - Read, `String`  
  The note's number as the note itself shows it at its start - it can differ from kesNumberText when the prefix and suffix are shown on one side only.
  Samples: [note-numbers.jsx](SAMPLES-2.md#note-numbersjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

- **`kesNumber`** - Read, `Number`  
  The number InDesign gives this note as Footnote Options (or Endnote Options) count: from their Start At, restarting every page, spread or section where they say so - not its index in the story.
  Samples: [note-numbers.jsx](SAMPLES-2.md#note-numbersjsx)
  <details><summary>More</summary>

  The story is composed through the note's reference first, so an edit that moved the reference to another page is counted. Read-only.

  </details>

- **`kesNumberText`** - Read, `String`  
  The note's number as its reference in the text shows it: in the numbering style (1, i, a, *...) with the prefix and suffix where the options show them there.
  Samples: [note-numbers.jsx](SAMPLES-2.md#note-numbersjsx)
  <details><summary>More</summary>

  Read-only.

  </details>

## ParagraphStyle

- **`kesShortcut`** - Read/write, `String`  
  The style's keyboard shortcut - the Shortcut field of its style options - spelled as InDesign spells it (Ctrl+Num 1, Shift+Alt+Z, Shift+F1); empty when it has none.
  Samples: [style-shortcuts.jsx](SAMPLES-2.md#style-shortcutsjsx)
  <details><summary>More</summary>

  Set it to keys - in any case and order, a named key in English too (Ctrl+Space, Shift+Up) whatever the UI's language - to assign them as the style options' OK does: one undo step, and the time stamp set to now - later than that of the style the key applied, so a shortcut another style already has goes to this one, even two set within one script (InDesign gives a shared shortcut to the newer, of any kind; the other still reads it - document.kesStyleForShortcut says which style a key applies now). An empty string clears it; spaces around it are dropped. It needs Ctrl, Alt or Shift; a root style ([No Paragraph Style], [None], [No Table Style]) takes none, though an empty string clears one it holds; what InDesign cannot read as a shortcut is refused. IDML carries a style's shortcut already, as InDesign's own KeyboardShortcut.

  </details>

- **`kesUseCount`** - Read, `Number`  
  How many paragraphs (a paragraph style) or characters (a character style) of this document's text have this style applied - every story, in a frame or in none, overset text, table cells, footnotes, notes and hidden conditional text alike; 0 when no text has it, and for the application's default styles.
  Samples: [delete-unused-paragraph-styles.jsx](SAMPLES.md#delete-unused-paragraph-stylesjsx), [demo-unused-styles.jsx](SAMPLES.md#demo-unused-stylesjsx), [style-use-counts.jsx](SAMPLES-2.md#style-use-countsjsx)
  <details><summary>More</summary>

  Read once for the document as it stands, so asking every style is quick. A style at 0 may still be another style's Based On or Next Style, or an object, cell, TOC, GREP or nested style's.

  </details>

## CharacterStyle

- **`kesShortcut`** - Read/write, `String`  
  The style's keyboard shortcut - the Shortcut field of its style options - spelled as InDesign spells it (Ctrl+Num 1, Shift+Alt+Z, Shift+F1); empty when it has none.
  Samples: [style-shortcuts.jsx](SAMPLES-2.md#style-shortcutsjsx)
  <details><summary>More</summary>

  Set it to keys - in any case and order, a named key in English too (Ctrl+Space, Shift+Up) whatever the UI's language - to assign them as the style options' OK does: one undo step, and the time stamp set to now - later than that of the style the key applied, so a shortcut another style already has goes to this one, even two set within one script (InDesign gives a shared shortcut to the newer, of any kind; the other still reads it - document.kesStyleForShortcut says which style a key applies now). An empty string clears it; spaces around it are dropped. It needs Ctrl, Alt or Shift; a root style ([No Paragraph Style], [None], [No Table Style]) takes none, though an empty string clears one it holds; what InDesign cannot read as a shortcut is refused. IDML carries a style's shortcut already, as InDesign's own KeyboardShortcut.

  </details>

- **`kesUseCount`** - Read, `Number`  
  How many paragraphs (a paragraph style) or characters (a character style) of this document's text have this style applied - every story, in a frame or in none, overset text, table cells, footnotes, notes and hidden conditional text alike; 0 when no text has it, and for the application's default styles.
  Samples: [delete-unused-paragraph-styles.jsx](SAMPLES.md#delete-unused-paragraph-stylesjsx), [demo-unused-styles.jsx](SAMPLES.md#demo-unused-stylesjsx), [style-use-counts.jsx](SAMPLES-2.md#style-use-countsjsx)
  <details><summary>More</summary>

  Read once for the document as it stands, so asking every style is quick. A style at 0 may still be another style's Based On or Next Style, or an object, cell, TOC, GREP or nested style's.

  </details>

## CellStyle

- **`kesShortcut`** - Read/write, `String`  
  The style's keyboard shortcut - the Shortcut field of its style options - spelled as InDesign spells it (Ctrl+Num 1, Shift+Alt+Z, Shift+F1); empty when it has none.
  Samples: [style-shortcuts.jsx](SAMPLES-2.md#style-shortcutsjsx)
  <details><summary>More</summary>

  Set it to keys - in any case and order, a named key in English too (Ctrl+Space, Shift+Up) whatever the UI's language - to assign them as the style options' OK does: one undo step, and the time stamp set to now - later than that of the style the key applied, so a shortcut another style already has goes to this one, even two set within one script (InDesign gives a shared shortcut to the newer, of any kind; the other still reads it - document.kesStyleForShortcut says which style a key applies now). An empty string clears it; spaces around it are dropped. It needs Ctrl, Alt or Shift; a root style ([No Paragraph Style], [None], [No Table Style]) takes none, though an empty string clears one it holds; what InDesign cannot read as a shortcut is refused. IDML carries a style's shortcut already, as InDesign's own KeyboardShortcut.

  </details>

## TableStyle

- **`kesShortcut`** - Read/write, `String`  
  The style's keyboard shortcut - the Shortcut field of its style options - spelled as InDesign spells it (Ctrl+Num 1, Shift+Alt+Z, Shift+F1); empty when it has none.
  Samples: [style-shortcuts.jsx](SAMPLES-2.md#style-shortcutsjsx)
  <details><summary>More</summary>

  Set it to keys - in any case and order, a named key in English too (Ctrl+Space, Shift+Up) whatever the UI's language - to assign them as the style options' OK does: one undo step, and the time stamp set to now - later than that of the style the key applied, so a shortcut another style already has goes to this one, even two set within one script (InDesign gives a shared shortcut to the newer, of any kind; the other still reads it - document.kesStyleForShortcut says which style a key applies now). An empty string clears it; spaces around it are dropped. It needs Ctrl, Alt or Shift; a root style ([No Paragraph Style], [None], [No Table Style]) takes none, though an empty string clears one it holds; what InDesign cannot read as a shortcut is refused. IDML carries a style's shortcut already, as InDesign's own KeyboardShortcut.

  </details>

## ObjectStyle

- **`kesShortcut`** - Read/write, `String`  
  The style's keyboard shortcut - the Shortcut field of its style options - spelled as InDesign spells it (Ctrl+Num 1, Shift+Alt+Z, Shift+F1); empty when it has none.
  Samples: [style-shortcuts.jsx](SAMPLES-2.md#style-shortcutsjsx)
  <details><summary>More</summary>

  Set it to keys - in any case and order, a named key in English too (Ctrl+Space, Shift+Up) whatever the UI's language - to assign them as the style options' OK does: one undo step, and the time stamp set to now - later than that of the style the key applied, so a shortcut another style already has goes to this one, even two set within one script (InDesign gives a shared shortcut to the newer, of any kind; the other still reads it - document.kesStyleForShortcut says which style a key applies now). An empty string clears it; spaces around it are dropped. It needs Ctrl, Alt or Shift; a root style ([No Paragraph Style], [None], [No Table Style]) takes none, though an empty string clears one it holds; what InDesign cannot read as a shortcut is refused. IDML carries a style's shortcut already, as InDesign's own KeyboardShortcut.

  </details>

## Font

- **`kesAscent`** - Read, `Number`  
  The font's ascent above the baseline, in ems: what Text.ascent reads once the font is composed.
  Samples: [demo-font-metrics.jsx](SAMPLES.md#demo-font-metricsjsx), [font-metrics-in-points.jsx](SAMPLES.md#font-metrics-in-pointsjsx)
  <details><summary>More</summary>

  A font not on this machine is refused.

  </details>

- **`kesBoundingBox`** - Read, `Array of Number (4)`  
  The box round every glyph of the font: [left, top, right, bottom] from the baseline, in ems, y growing downward.
  Samples: [font-metrics-in-points.jsx](SAMPLES.md#font-metrics-in-pointsjsx)
  <details><summary>More</summary>

  A font not on this machine is refused.

  </details>

- **`kesCapHeight`** - Read, `Number`  
  The height of the font's capitals above the baseline, in ems: times the size in points gives points.
  Samples: [demo-font-metrics.jsx](SAMPLES.md#demo-font-metricsjsx), [font-metrics-in-points.jsx](SAMPLES.md#font-metrics-in-pointsjsx)
  <details><summary>More</summary>

  A font not on this machine is refused.

  </details>

- **`kesCopyright`** - Read, `String`  
  The font's copyright notice, as the font carries it.
  Samples: [font-copyright-and-licence.jsx](SAMPLES.md#font-copyright-and-licencejsx)
  <details><summary>More</summary>

  "" where it has none. A font not on this machine answers "": font.status says it is missing.

  </details>

- **`kesDescent`** - Read, `Number`  
  The font's descent below the baseline, in ems, as a positive number: what Text.descent reads once the font is composed.
  Samples: [demo-font-metrics.jsx](SAMPLES.md#demo-font-metricsjsx), [font-metrics-in-points.jsx](SAMPLES.md#font-metrics-in-pointsjsx)
  <details><summary>More</summary>

  A font not on this machine is refused.

  </details>

- **`kesEmBox`** - Read, `Array of Number (4)`  
  The font's ideographic em box: [left, top, right, bottom] from the baseline, in ems, y growing downward.
  Samples: [demo-font-metrics.jsx](SAMPLES.md#demo-font-metricsjsx), [font-metrics-in-points.jsx](SAMPLES.md#font-metrics-in-pointsjsx)
  <details><summary>More</summary>

  Every font has one. A font not on this machine is refused.

  </details>

- **`kesFromAdobeFonts`** - Read, `Boolean`  
  true: the font was activated from Adobe Fonts - it is not a file a package can carry, and another machine has it only while its own Adobe Fonts does.
  Samples: [where-fonts-come-from.jsx](SAMPLES-2.md#where-fonts-come-fromjsx)
  <details><summary>More</summary>

  A font not on this machine answers false: font.status says it is missing.

  </details>

- **`kesHasColorGlyphs`** - Read, `Boolean`  
  true: the font carries colour glyphs as an SVG or sbix table - they print as pictures, not as the text colour.
  Samples: [where-fonts-come-from.jsx](SAMPLES-2.md#where-fonts-come-fromjsx)
  <details><summary>More</summary>

  (An emoji font coloured another way answers false here: kesIsEmojiFont.) A font not on this machine answers false: font.status says it is missing.

  </details>

- **`kesIcfBox`** - Read, `Array of Number (4)`  
  The font's ideographic character face box: [left, top, right, bottom] from the baseline, in ems, y growing downward.
  Samples: [font-metrics-in-points.jsx](SAMPLES.md#font-metrics-in-pointsjsx)
  <details><summary>More</summary>

  Every font has one. A font not on this machine is refused.

  </details>

- **`kesInstallTime`** - Read, `Number`  
  When the font's file was put on this machine, in seconds since 1970-01-01 UTC: new Date(n * 1000). 0 when InDesign cannot tell.
  Samples: [where-fonts-come-from.jsx](SAMPLES-2.md#where-fonts-come-fromjsx)
  <details><summary>More</summary>

  A font not on this machine answers 0: font.status says it is missing.

  </details>

- **`kesIsEmojiFont`** - Read, `Boolean`  
  true: InDesign takes the font for an emoji font.
  Samples: [where-fonts-come-from.jsx](SAMPLES-2.md#where-fonts-come-fromjsx)
  <details><summary>More</summary>

  A font not on this machine answers false: font.status says it is missing.

  </details>

- **`kesLicenseURL`** - Read, `String`  
  Where the font says its licence is to be read: a web address.
  Samples: [font-copyright-and-licence.jsx](SAMPLES.md#font-copyright-and-licencejsx)
  <details><summary>More</summary>

  "" where it has none. A font not on this machine answers "": font.status says it is missing.

  </details>

- **`kesVendor`** - Read, `String`  
  Who made the font, as the font says: its vendor tag of up to four characters - ADBE, MS, TMC.
  Samples: [where-fonts-come-from.jsx](SAMPLES-2.md#where-fonts-come-fromjsx)
  <details><summary>More</summary>

  "" where it has none. A font not on this machine answers "": font.status says it is missing.

  </details>

- **`kesXHeight`** - Read, `Number`  
  The height of the font's x above the baseline, in ems: times the size in points gives points.
  Samples: [demo-font-metrics.jsx](SAMPLES.md#demo-font-metricsjsx), [font-metrics-in-points.jsx](SAMPLES.md#font-metrics-in-pointsjsx)
  <details><summary>More</summary>

  A font not on this machine is refused.

  </details>

## Language

- **`kesAntonyms(kesWord)`** - Method, returns `Array of String`  
  A word's antonyms in this language's thesaurus (the one kesSynonyms asks).
  Samples: [ask-the-dictionary.jsx](SAMPLES.md#ask-the-dictionaryjsx), [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx), [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx)
  <details><summary>More</summary>

  Empty when it has none. Refused in words for a language with no thesaurus.

  `kesWord` (String): The word.

  Returns: the antonyms

  </details>

- **`kesHyphenate(kesWord)`** - Method, returns `String`  
  The word with a hyphen at every place this language's hyphenation would break it - its dictionary, the user dictionary and its hyphenation exceptions, and its rules for a word no dictionary has: "hyphenation" gives "hy-phen-ation" (the breaks as English: USA has them).
  Samples: [where-words-break.jsx](SAMPLES-2.md#where-words-breakjsx)
  <details><summary>More</summary>

  No minimum before or after a break is applied - a paragraph's hyphenateAfterFirst and hyphenateBeforeLast are its own to apply; a hyphen the word holds already is not doubled; a word with no break comes back as it is. A script has no way to it but setting the word in a frame narrowed until it breaks. Refused in words for a language with no hyphenation.

  `kesWord` (String): The word.

  Returns: the word, hyphenated

  </details>

- **`kesIsWordCorrect(kesWord)`** - Method, returns `Boolean`  
  Whether a word is spelled right in this language, asked of the language's spelling dictionary - any word, one no document holds too (text.appliedLanguage.kesIsWordCorrect("teh") is false in English).
  Samples: [ask-the-dictionary.jsx](SAMPLES.md#ask-the-dictionaryjsx), [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx), [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx)
  <details><summary>More</summary>

  The word as written: punctuation is not taken off. Refused in words for a language InDesign has no spelling dictionary for.

  `kesWord` (String): The word.

  Returns: true when it is spelled right

  </details>

- **`kesSpellingSuggestions(kesWord)`** - Method, returns `Array of String`  
  What this language's spelling dictionary suggests for a word ("teh" in English: the, th, eh, tech...) - the list InDesign's Check Spelling dialog offers, for any word.
  Samples: [ask-the-dictionary.jsx](SAMPLES.md#ask-the-dictionaryjsx), [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx), [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx)
  <details><summary>More</summary>

  Empty when it suggests nothing. Refused in words for a language InDesign has no spelling dictionary for.

  `kesWord` (String): The word.

  Returns: the suggestions

  </details>

- **`kesSynonyms(kesWord)`** - Method, returns `Array of String`  
  A word's synonyms in this language's thesaurus ("happy" in English: glad, cheerful, sunny...) - the thesaurus InCopy's Thesaurus panel asks, which InDesign has no panel for.
  Samples: [ask-the-dictionary.jsx](SAMPLES.md#ask-the-dictionaryjsx), [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx), [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx)
  <details><summary>More</summary>

  Empty when it has none. Refused in words for a language with no thesaurus.

  `kesWord` (String): The word.

  Returns: the synonyms

  </details>

## VendorLanguage

- **`kesAntonyms(kesWord)`** - Method, returns `Array of String`  
  A word's antonyms in this language's thesaurus (the one kesSynonyms asks).
  Samples: [ask-the-dictionary.jsx](SAMPLES.md#ask-the-dictionaryjsx), [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx), [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx)
  <details><summary>More</summary>

  Empty when it has none. Refused in words for a language with no thesaurus.

  `kesWord` (String): The word.

  Returns: the antonyms

  </details>

- **`kesHyphenate(kesWord)`** - Method, returns `String`  
  The word with a hyphen at every place this language's hyphenation would break it - its dictionary, the user dictionary and its hyphenation exceptions, and its rules for a word no dictionary has: "hyphenation" gives "hy-phen-ation" (the breaks as English: USA has them).
  Samples: [where-words-break.jsx](SAMPLES-2.md#where-words-breakjsx)
  <details><summary>More</summary>

  No minimum before or after a break is applied - a paragraph's hyphenateAfterFirst and hyphenateBeforeLast are its own to apply; a hyphen the word holds already is not doubled; a word with no break comes back as it is. A script has no way to it but setting the word in a frame narrowed until it breaks. Refused in words for a language with no hyphenation.

  `kesWord` (String): The word.

  Returns: the word, hyphenated

  </details>

- **`kesIsWordCorrect(kesWord)`** - Method, returns `Boolean`  
  Whether a word is spelled right in this language, asked of the language's spelling dictionary - any word, one no document holds too (text.appliedLanguage.kesIsWordCorrect("teh") is false in English).
  Samples: [ask-the-dictionary.jsx](SAMPLES.md#ask-the-dictionaryjsx), [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx), [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx)
  <details><summary>More</summary>

  The word as written: punctuation is not taken off. Refused in words for a language InDesign has no spelling dictionary for.

  `kesWord` (String): The word.

  Returns: true when it is spelled right

  </details>

- **`kesSpellingSuggestions(kesWord)`** - Method, returns `Array of String`  
  What this language's spelling dictionary suggests for a word ("teh" in English: the, th, eh, tech...) - the list InDesign's Check Spelling dialog offers, for any word.
  Samples: [ask-the-dictionary.jsx](SAMPLES.md#ask-the-dictionaryjsx), [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx), [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx)
  <details><summary>More</summary>

  Empty when it suggests nothing. Refused in words for a language InDesign has no spelling dictionary for.

  `kesWord` (String): The word.

  Returns: the suggestions

  </details>

- **`kesSynonyms(kesWord)`** - Method, returns `Array of String`  
  A word's synonyms in this language's thesaurus ("happy" in English: glad, cheerful, sunny...) - the thesaurus InCopy's Thesaurus panel asks, which InDesign has no panel for.
  Samples: [ask-the-dictionary.jsx](SAMPLES.md#ask-the-dictionaryjsx), [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx), [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx)
  <details><summary>More</summary>

  Empty when it has none. Refused in words for a language with no thesaurus.

  `kesWord` (String): The word.

  Returns: the synonyms

  </details>

## Hyperlink

- **`kesAltText`** - Read/write, `String`  
  The hyperlink's alternate text: the Hyperlink dialog's Accessibility > Alt Text, what an exported PDF gives its link for a screen reader to say.
  Samples: [hyperlink-alt-text.jsx](SAMPLES-2.md#hyperlink-alt-textjsx)
  <details><summary>More</summary>

  Empty when none is set. Set it to a string to write it as the dialog's OK does (one undo step, Update Hyperlink); an empty string clears it. IDML does not carry it - InDesign's own IDML has no such property either.

  </details>

## XRefSource

- **`kesDestinationState`** - Read, `KIDMCPDestinationState`  
  Where this cross-reference's destination stands: KesDestinationState.OK, or why its page number would not be valid - MISSING (deleted, or in a document not found), HIDDEN_LAYER, HIDDEN_CONDITION (in hidden conditional text), HIDDEN_ITEM, MASTER_PAGE, PASTEBOARD, OVERSET, DELETED (text deleted with Track Changes on), NOTE, OTHER_LOCATION - or UNKNOWN, a state a later InDesign has.
  Samples: [out-of-date-cross-references.jsx](SAMPLES-2.md#out-of-date-cross-referencesjsx)

- **`kesOutOfDate`** - Read, `Boolean`  
  Whether this cross-reference is out of date - update() would change it: its destination's text changed (InDesign's own verdict, the one its Hyperlinks panel warns of), its page or chapter number would read otherwise now (compared here: InDesign itself notices a moved page only when idle), or its destination is missing.
  Samples: [out-of-date-cross-references.jsx](SAMPLES-2.md#out-of-date-cross-referencesjsx)
  <details><summary>More</summary>

  A destination on a hidden layer is out of date only when a number would change (kesDestinationState says it is hidden). Read without updating it: update() changes the document, this does not (no undo step, and a saved document stays unmodified). kesUpdatedContents says what update() would write.

  </details>

- **`kesUpdatedContents`** - Read, `String`  
  The text update() would write, read without updating: the format's building blocks filled from the destination, its page and chapter numbers as they would read (sourceText.contents holds a special character where a page number stands).
  Samples: [out-of-date-cross-references.jsx](SAMPLES-2.md#out-of-date-cross-referencesjsx)
  <details><summary>More</summary>

  Text variables and anchored objects of a format are left out. Empty when the destination is missing, and for a destination in another document (InDesign's way to it there is not safe to take while that document is closed).

  </details>

## Annotation

- **`kesTarget`** - Read, `Text or PageItem or Page`  
  What this comment is on: its text (as kesText), a page item, or a page - one of the three, so ask which (target.constructor.name). null for an orphan (commentIsOrphan).
  Samples: [pdf-comments-and-what-they-are-on.jsx](SAMPLES-2.md#pdf-comments-and-what-they-are-onjsx)

- **`kesText`** - Read, `Text`  
  The text of the document this comment is on: the characters a highlight, an underline, a strike-through or a replacement covers, as text - InDesign picks the kind for the range: a Word, a Character, a Text (its contents, parentStory, index and parentTextFrames say what and where) - and for an insert-text comment the zero-width character InDesign puts where the text is to go.
  Samples: [pdf-comments-and-what-they-are-on.jsx](SAMPLES-2.md#pdf-comments-and-what-they-are-onjsx)
  <details><summary>More</summary>

  It follows the text as it is edited. null for a comment on a page or a page item (kesTarget has those), or an orphan (commentIsOrphan).

  </details>

## Assignment

- **`kesAddContent(kesItems)`** - Method, returns `String`  
  Puts page items into this assignment, as Add to Assignment in the Assignments panel does: a text frame whose story is not InCopy content yet is exported first, the way the panel does it - as ICML into the content folder beside the assignment's file, named after the document and the story's first characters, and linked - and an item in another assignment moves here.
  Samples: [add-selection-to-an-assignment.jsx](SAMPLES.md#add-selection-to-an-assignmentjsx)
  <details><summary>More</summary>

  Returns what was exported and how many were taken, by what the assignment holds afterwards, and what was left out. Save the document afterwards for InCopy users to see the stories linked.

  `kesItems` (PageItem or Array of PageItem): A page item of this document, or an array of them.

  Returns: What was done.

  </details>

## TOCStyle

- **`kesStories`** - Read, `Array of Story`  
  The tables of contents made from this TOC style and in the document now, as their stories - an empty array for a style never placed (a document can hold several TOC styles and use one).
  Samples: [toc-styles-and-their-tables.jsx](SAMPLES-2.md#toc-styles-and-their-tablesjsx)
  <details><summary>More</summary>

  Updating a table of contents keeps its story.

  </details>

## PathPoint

- **`kesSelected`** - Read/write, `Boolean`  
  Whether this point's anchor is selected in the front layout, as the Direct Selection tool selects it; set true or false to add it to the selection or take it away.
  Samples: [selected-path-points.jsx](SAMPLES-2.md#selected-path-pointsjsx)

## LayoutWindow

- **`kesItemAt(kesPoint, [kesLocked])`** - Method, returns `PageItem`  
  The page item at a point of what this window shows, as the selection tool finds it: the frontmost, and of a group the item inside - null when nothing is there, or the point is on no spread the window shows. locked true takes a locked item too (the selection tool's rule does not). point: [x, y] in pasteboard points (as kesViewCenter reads, and resolve(AnchorPoint.CENTER_ANCHOR, CoordinateSpaces.PASTEBOARD_COORDINATES)[0] gives whatever the units), or [page, x, y] from the page's top-left in the script's units (app.scriptPreferences.measurementUnit, or the document's rulers, as geometricBounds is written; a string with a unit, "75mm", too) - app.kesPointer's answer, so kesItemAt(app.kesPointer, true) is what is under the mouse, locked or not.
  Samples: [unlock-item-under-pointer.jsx](SAMPLES-2.md#unlock-item-under-pointerjsx), [what-is-under-the-pointer.jsx](SAMPLES-2.md#what-is-under-the-pointerjsx)
  <details><summary>More</summary>

  `kesPoint` (Any): [x, y] in pasteboard points, or [page, x, y] from that page's top-left in the script's units, the page of this window's document (app.kesPointer's [page, x, y, item] as it is).

  `kesLocked` (Boolean, optional): true: a locked item is taken too. Default false.

  Returns: the page item there, or null

  </details>

- **`kesSplit`** - Read/write, `Boolean`  
  Whether this layout window is split into two views, as Window > Arrange > Split Window (or the button at the window's bottom right) makes it.
  Samples: [split-or-join-window.jsx](SAMPLES-2.md#split-or-join-windowjsx)
  <details><summary>More</summary>

  Set true to split it, false to join it - any layout window, not only the one in front.

  </details>

- **`kesViewCenter`** - Read/write, `Array of Number (2)`  
  Where the window's view is looking: the point at its centre, [x, y] in pasteboard points - the same for every window of a document at any zoom, so one window can be made to look where another looks (w2.kesViewCenter = w1.kesViewCenter).
  Samples: [sync-windows.jsx](SAMPLES-2.md#sync-windowsjsx)
  <details><summary>More</summary>

  Set it to scroll there, in one move. A view does not scroll past the edge of the pasteboard: read it back to see where it went. The first view of a split window.

  </details>

- **`kesViewOrigin`** - Read/write, `Array of Number (2)`  
  Where the window's view is looking: the point at its top-left corner, [x, y] in pasteboard points.
  Samples: [windows-look-at-one-place.jsx](SAMPLES-2.md#windows-look-at-one-placejsx)
  <details><summary>More</summary>

  Set it to scroll so that point is at the top-left, in one move. Two windows of different sizes agree at their centres (kesViewCenter) or at their corners (this). The rectangle the view shows runs from this to the corner across its centre, [2 * kesViewCenter[0] - x, 2 * kesViewCenter[1] - y]; to show a rectangle, set zoomPercentage and then kesViewCenter. A view does not scroll past the edge of the pasteboard: read it back to see where it went. The first view of a split window.

  </details>

## Panel

- **`kesClosed`** - Read/write, `Boolean`  
  Whether the panel was closed by its close box - and not only hidden by icons or Tab, which visible cannot tell apart.
  Samples: [bring-a-panel-out.jsx](SAMPLES.md#bring-a-panel-outjsx)
  <details><summary>More</summary>

  Set it to true to close the panel as the close box of its tab does: the panel alone goes, the other panels of its tab group stay (visible = false hides it without the mark). Set it to false to take the mark off and open the panel again. Already so: nothing is done. Refused for a panel InDesign does not let be closed.

  </details>

- **`kesIconic`** - Read/write, `Boolean`  
  Whether the column the panel is in is folded into icons (visible is false then too).
  Samples: [bring-a-panel-out.jsx](SAMPLES.md#bring-a-panel-outjsx)
  <details><summary>More</summary>

  Set it to fold that column into icons, or to unfold it - the whole column, as its double arrow does: the other panels in it go with it. Nothing is opened or closed. Refused for a closed panel and for one in no column (the Tools and Control panels).

  </details>

- **`kesPlacement`** - Read, `String`  
  Where the panel is: dock:left / dock:right (or float@<window> for a floating palette), then its column, tab group and tab, each as n/of (c1/2 g2/3 t1/4); toolbar or controlbar for the Tools and Control panels.
  Samples: [bring-a-panel-out.jsx](SAMPLES.md#bring-a-panel-outjsx)
  <details><summary>More</summary>

  Then, when so: icons - its column folded into icons; dockvis=0 - the palette it is in is hidden (Tab hides every one, a workspace can); concealed / revealed - an icon's drawer; floating=0 or 1 - the panel and its dock disagree; closed - its close box closed it. visible is false for all of these. Empty when the panel stands in no palette.

  </details>

- **`kesScreenBounds`** - Read/write, `Array of Number (4)`  
  The panel's own box on the screen, [top, left, bottom, right] in screen pixels - as a window's bounds reads; [] while the panel is not on screen (closed, hidden, a tab behind another, its column folded into icons).
  <details><summary>More</summary>

  Set it to size the panel and, a floating panel, to move it: its width and height first, then its floating window moved until the panel's top-left stands where asked. The panel's own limits and its dock's column hold a size - read it back. A docked panel has no place of its own: given another top-left it is refused and nothing changes; given its present one it is sized. Refused while the panel is not on screen.

  </details>

## MenuAction

- **`kesAddShortcut(kesShortcut, [kesContext])`** - Method, returns `String`  
  Gives this action a keyboard shortcut, as Edit > Keyboard Shortcuts' Assign does, and returns the keys as InDesign spells them.
  Samples: [job-shortcut-set.jsx](SAMPLES-2.md#job-shortcut-setjsx)
  <details><summary>More</summary>

  Refused while another action holds the keys in that context - the message names it: take them from it first. In a set of the person's own the set's file is written at once, as the dialog's OK writes it. InDesign's own sets ([Default] and the others) cannot be changed in the dialog and are not written to their files - a key given to one lasts until InDesign quits: to keep a shortcut, make a set of your own first (app.kesNewShortcutSet, then app.applyShortcutSet).

  `kesShortcut` (String): The keys - Ctrl+N, Shift+Ctrl+Alt+F11, Num 1 - with Ctrl, Alt and Shift in any order, in any case, a named key as the dialog spells it or in English (Space, Up Arrow, Page Up, Esc) whatever the UI's language.

  `kesContext` (String, optional): Where the keys work: a context's name (app.kesShortcutContexts - DefaultContext, TextContext, TableContext...), or as the dialog shows it. Default DefaultContext.

  Returns: the keys as InDesign spells them

  </details>

- **`kesRemoveShortcut(kesShortcut, [kesContext])`** - Method, returns `String`  
  Takes a keyboard shortcut from this action, as Edit > Keyboard Shortcuts' Remove does, and returns the keys as InDesign spells them: from the context given, or from every context where this action has them.
  Samples: [job-shortcut-set.jsx](SAMPLES-2.md#job-shortcut-setjsx)
  <details><summary>More</summary>

  Refused when it has them nowhere - the message names the action that does. Written at once to a set of the person's own; InDesign's own sets are not written to their files (a key given to one is gone once InDesign quits).

  `kesShortcut` (String): The keys, as kesShortcuts spells them.

  `kesContext` (String, optional): The context to take them from; default every context where this action has them.

  Returns: the keys as InDesign spells them

  </details>

- **`kesShortcuts`** - Read, `Array of (Array of String (2))`  
  This action's keyboard shortcuts in the set in use, as Edit > Keyboard Shortcuts lists them under Current Shortcuts: [[context, keys], ...] - the context by its name (DefaultContext, TextContext...: app.kesShortcutContexts), the keys as the dialog spells them (Ctrl+N, Shift+Ctrl+Alt+F11) - in the UI's language: a Japanese InDesign spells the space bar and the arrows in Japanese, so keys are compared through app.kesActionIDForShortcut, not as text.
  Samples: [what-does-this-key-do.jsx](SAMPLES-2.md#what-does-this-key-dojsx)
  <details><summary>More</summary>

  An empty array when it has none. Tools and the Scripts panel's scripts are menu actions too. Read-only: kesAddShortcut and kesRemoveShortcut change them.

  </details>

## DatePreference

- **`kesEmperorDate`** - Read/write, `Boolean`  
  Whether this date variable (creation, modification or output date) counts years in the Japanese era calendar - 令和8年 for 2026 where the format has the era and the year (G, y) - as the Edit Text Variable dialog's 和暦 check box does; the format alone reads 西暦.
  Samples: [japanese-era-dates.jsx](SAMPLES-2.md#japanese-era-datesjsx)
  <details><summary>More</summary>

  Set it to switch, one undo step: the variable's instances change with it. Throws, read or set, once the variable is no date variable (its variableType changed after these options were taken - take variableOptions again).

  </details>

## KesCaptionPreference

- **`kesCaptionAlignment`** - Read/write, `String`  
  Where a caption stands: Below, Above, Left or Right.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)

- **`kesCaptionLayerName`** - Read/write, `String`  
  The layer a caption goes on, by name.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)

- **`kesCaptionLines`** - Collection, `Array of KesCaptionLine`  
  The lines of a caption.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)

- **`kesCaptionParagraphStyleID`** - Read/write, `Number`  
  The id of the caption's paragraph style.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx), [delete-unused-paragraph-styles.jsx](SAMPLES.md#delete-unused-paragraph-stylesjsx)

- **`kesFrameOffset`** - Read/write, `Number`  
  The offset of the caption from the image, in the vertical unit.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)

- **`kesGetInfoProviderDescriptionString(index)`** - Method, returns `String`  
  The name of a kind of metadata, as a caption line takes it.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)
  <details><summary>More</summary>

  `index` (Number): Which one, from 0.

  Returns: Its name.

  </details>

- **`kesGetNumInfoProviders()`** - Method, returns `Number`  
  How many kinds of metadata a caption line can show.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)
  <details><summary>More</summary>

  Returns: How many.

  </details>

- **`kesGroupCaptionWithImage`** - Read/write, `Boolean`  
  Whether a caption is grouped with its image.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)

## KesCaptionLine

- **`kesAfterString`** - Read/write, `String`  
  The text after the metadata.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)

- **`kesBeforeString`** - Read/write, `String`  
  The text before the metadata.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)

- **`kesLinkInfoProviderName`** - Read/write, `String`  
  The metadata: a name kesGetInfoProviderDescriptionString gives.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)

- **`kesRemove()`** - Method  
  Removes this line.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)
  <details><summary>More</summary>

  A caption keeps one at the least: the last one taken away leaves the first metadata there is, with nothing round it.

  </details>

## KesCaptionLines

- **`kesAdd(kesBeforeString, kesLinkInfoProviderName, kesAfterString)`** - Method  
  Adds a line at the end.
  Samples: [caption-setup.jsx](SAMPLES.md#caption-setupjsx)
  <details><summary>More</summary>

  `kesBeforeString` (String): The text before the metadata.

  `kesLinkInfoProviderName` (String): The metadata: a name kesGetInfoProviderDescriptionString gives.

  `kesAfterString` (String): The text after the metadata.

  </details>

## UIDBased

_every object with an id_

- **`kesLabels`** - Read, `Array of (Array of String (2))`  
  Every label this object holds, as [key, value] pairs: the Script Label panel's own (key "Label" - what label reads) first when there is one, then each one insertLabel(key, value) put here, in the order kept. extractLabel needs the key and nothing else lists them.
  Samples: [labels-of-selection.jsx](SAMPLES-2.md#labels-of-selectionjsx)
  <details><summary>More</summary>

  A key whose value is set to "" is gone. [] for none. On every object that has insertLabel - documents, books, tables and cells too. Read-only.

  </details>

## Samples

The code of every sample is on [SAMPLES.md](SAMPLES.md) and [SAMPLES-2.md](SAMPLES-2.md), to copy into a script of your own. Each says at its head what it needs (a document, a selection).

- [add-selection-to-an-assignment.jsx](SAMPLES.md#add-selection-to-an-assignmentjsx) - Put the selected page items into the front document's last assignment, as Add to Assignment in the Assignments panel does - a text frame whose story is not InCopy content yet is exported first, the way the panel does it. _(not yet run on InDesign)_
- [apply-layer-comp.jsx](SAMPLES.md#apply-layer-compjsx) - Apply one layer comp to every selected Photoshop image at once. _(not yet run on InDesign)_
- [ascii-art-from-picture.jsx](SAMPLES.md#ascii-art-from-picturejsx) - Type a picture in characters - ASCII art, in any characters: select a picture (a frame with an image, a shape, a group) and a text frame is made over it, filled with characters whose ink is as dense as the picture is dark there.
- [ask-the-dictionary.jsx](SAMPLES.md#ask-the-dictionaryjsx) - Ask InDesign's dictionaries about any words - no document, no text frame needed: whether each is spelled right in English: USA, what its spelling dictionary suggests, and its thesaurus's synonyms and antonyms (InCopy's Thesaurus panel's,...
- [blend-two-shapes.jsx](SAMPLES.md#blend-two-shapesjsx) - Blend two shapes: select two paths, and STEPS shapes are set between them, each a little further from the one to the other - in its form (pageItem.kesMorph), its fill's colour, its stroke's weight and its place in the stack.
- [box-every-line.jsx](SAMPLES.md#box-every-linejsx) - A thin box round each line of the selected text, where InDesign laid it out - the box selecting the line highlights, so it is right in vertical text, on a path and in a turned frame too, where a box built from baseline and ascent goes wr...
- [bring-a-panel-out.jsx](SAMPLES.md#bring-a-panel-outjsx) - Bring a panel out in full: open it when its close box closed it, unfold its column when the column is folded into icons, and say where it stands now.
- [caption-setup.jsx](SAMPLES.md#caption-setupjsx) - Set up captions for the front document by script (Object > Captions > Caption Setup): "Photo: <name> (<ppi>)", under the image, grouped with it, in the paragraph style "Caption" on the layer "Captions" (each made when missing).
- [caret-position.jsx](SAMPLES.md#caret-positionjsx) - Where the caret is: the X and Y the Info panel shows, and the line InDesign draws.
- [changed-since-last-look.jsx](SAMPLES.md#changed-since-last-lookjsx) - Has the front document changed since this script last looked?
- [color-text-from-picture.jsx](SAMPLES.md#color-text-from-picturejsx) - Give the text of the selected text frames the colours of a picture - a picture shown by the colours of ordinary text.
- [convert-svg-to-paths.jsx](SAMPLES.md#convert-svg-to-pathsjsx) - Convert Selected SVGs to Paths: each selected SVG replaced by InDesign's own paths where it stands - its place, size and turn, on its layer - which InDesign cannot do: it places an SVG as a picture (Kohaku InDesign MCP adds svg.kesConver...
- [copy-column-to-the-end.jsx](SAMPLES.md#copy-column-to-the-endjsx) - Copy the table column the text cursor is in to the right end of its table, whole, as Alt-dragging it does: its cells' text, formatting, styles, graphics and anchored objects come along (a script without kesDuplicate adds an empty column...
- [copy-link-addresses.jsx](SAMPLES.md#copy-link-addressesjsx) - Put every web address the front document's hyperlinks go to on the clipboard, one per line - ready to paste into a mail or a spreadsheet.
- [count-what-you-did.jsx](SAMPLES.md#count-what-you-didjsx) - Counts what you do - every undo step, by the name InDesign gives it - until you run it again, which shows the tally and stops.
- [count-words.jsx](SAMPLES.md#count-wordsjsx) - Count the words of the front document - or of every document of the open book - as InDesign's Info panel counts them (UserVoice 20357026: "a system by which one could simply and easily find out the total number of words in the document")... _(not yet run on InDesign)_
- [default-composer.jsx](SAMPLES.md#default-composerjsx) - Have the front document compose with the Adobe Japanese Paragraph Composer wherever its text sets no composer of its own, as Preferences > Advanced Type > Default Composer does for new documents - its root style and text defaults, which...
- [delete-unused-paragraph-styles.jsx](SAMPLES.md#delete-unused-paragraph-stylesjsx) - Delete the paragraph styles no text uses - in the front document, or in every document of the open book at once (UserVoice 39059389: "delete all unused paragraph styles in one fell swoop ...
- [demo-ascii-art.jsx](SAMPLES.md#demo-ascii-artjsx) - A demo that moves: a picture typed in characters - ASCII art that follows its picture.
- [demo-can-label.jsx](SAMPLES.md#demo-can-labeljsx) - A demo that moves: a label wrapped round a can.
- [demo-clipboard.jsx](SAMPLES.md#demo-clipboardjsx) - A demo: a new document with a price list in a table, put on the clipboard as text a spreadsheet takes - one row a line, the cells parted by tabs (kesClipboardText: an ExtendScript script can copy a selection and nothing else) - and what...
- [demo-digital-rain.jsx](SAMPLES.md#demo-digital-rainjsx) - A demo that moves: rain of green characters - or of the colour set below - down a dark page.
- [demo-draw-a-path.jsx](SAMPLES.md#demo-draw-a-pathjsx) - A demo that moves: a new document where a Spirograph's curve is drawn little by little, as a pen would draw it, and a line of text is set along a spiral as the spiral grows - on the page itself, in Preview, while the script runs.
- [demo-figures-into-words.jsx](SAMPLES.md#demo-figures-into-wordsjsx) - A demo that moves: a dark page full of figures that keep changing, and words that come out of them.
- [demo-font-metrics.jsx](SAMPLES.md#demo-font-metricsjsx) - A demo: big letters with a line drawn where the font says each of its measures stands - the baseline, the x-height, the cap height, how far its letters reach up (ascent) and down (descent) - and the em box round the first letter, each la...
- [demo-formula-shapes.jsx](SAMPLES.md#demo-formula-shapesjsx) - A demo: a new document with every named shape of Kohaku InDesign MCP on one page - a rose, a Spirograph's curve, a heart, a gear, a guilloche - each a path of a few Bezier points made from a formula (pageItem.kesShape), and under them th...
- [demo-grass-in-the-wind.jsx](SAMPLES.md#demo-grass-in-the-windjsx) - A demo that moves: grass in the wind, grown from rules.
- [demo-helix.jsx](SAMPLES.md#demo-helixjsx) - A demo that moves: a helix - a spring in space, kesShape("helix") - first in one colour, then lighter the farther its places are, in eight steps (the back argument [15, 8] - a gradient by depth: InDesign has none along a stroke), turning...
- [demo-inks.jsx](SAMPLES.md#demo-inksjsx) - A demo: a new document of overlapping colours - an overprint, a multiply blend, a tint over black, a rich black - with the ink each point prints written beside a cross at it (kesInksAt: overprints and transparency put together, as printed).
- [demo-koch-snowflake.jsx](SAMPLES.md#demo-koch-snowflakejsx) - A demo that moves: Koch's snowflake.
- [demo-lens-over-text.jsx](SAMPLES.md#demo-lens-over-textjsx) - A demo that moves: a lens passing over a block of text, as a fisheye.
- [demo-letters-by-formula.jsx](SAMPLES.md#demo-letters-by-formulajsx) - A demo that moves: a new document where a line of text waves, its letters swelling, turning and running through the colours - every character given its size, rotation, baseline shift and colour by a formula of its number in the text (tex...
- [demo-lights-along-a-path.jsx](SAMPLES.md#demo-lights-along-a-pathjsx) - A demo that moves: lights run along text on a path, as round a sign.
- [demo-lock-stories.jsx](SAMPLES.md#demo-lock-storiesjsx) - A demo: a new document with two stories, one locked against editing (kesLocked - the lock InCopy keeps a checked-in story with, set without InCopy) and one not: click in each with the Type tool and try typing, deleting or pasting.
- [demo-look-up-word.jsx](SAMPLES.md#demo-look-up-wordjsx) - A demo: a new document with an English sentence, and beside it what InDesign's own dictionaries say of three of its words - spelled right or not, the spelling check's suggestions, synonyms and antonyms (kesIsWordCorrect, kesSpellingSugge...
- [demo-mass-game.jsx](SAMPLES.md#demo-mass-gamejsx) - A demo that moves: a mass game played by the characters of a text - a stand of people with cards, seen from across the field.
- [demo-morph-shapes.jsx](SAMPLES.md#demo-morph-shapesjsx) - A demo that moves: a new document where one shape changes into another and another - a circle into a star, the star into a heart, the heart into a gear - travelling across the page as it goes.
- [demo-path-lengths.jsx](SAMPLES.md#demo-path-lengthsjsx) - A demo: a new document of shapes - a circle, a star, a curve, a rectangle - each with its length written beside it (kesPathLength: curves and all, after the item's own scaling).
- [demo-picture-in-text.jsx](SAMPLES.md#demo-picture-in-textjsx) - A demo: a picture shown by the colours of ordinary text, as the plants of a field are grown to show one.
- [demo-ripples-in-text.jsx](SAMPLES.md#demo-ripples-in-textjsx) - A demo that moves: ripples spread through a block of ordinary text, as from drops that fall into still water.
- [demo-sierpinski-text.jsx](SAMPLES.md#demo-sierpinski-textjsx) - A demo that moves: one line of text folded into Sierpinski's triangle.
- [demo-snowflake-text.jsx](SAMPLES.md#demo-snowflake-textjsx) - A demo that moves: the word Snowflake set round Koch's snowflake.
- [demo-soft-letters.jsx](SAMPLES.md#demo-soft-lettersjsx) - A demo that moves: a new document where large square letters turn soft, then melt: they sag, run down the page in drops and sink into themselves, as wax does.
- [demo-solid-letters.jsx](SAMPLES.md#demo-solid-lettersjsx) - A demo that moves: a word made into outlines becomes a solid - pushed back into the page, turned in space - turns round once and over once, and lies flat again.
- [demo-story-direction.jsx](SAMPLES.md#demo-story-directionjsx) - A demo: the same words set three ways on one page - vertical with the Roman letters upright, vertical with them on their side, and from right to left - each set before the eyes (app.kesShowNow).
- [demo-turning-shapes.jsx](SAMPLES.md#demo-turning-shapesjsx) - A demo that moves: flat shapes turned in space.
- [demo-unused-styles.jsx](SAMPLES.md#demo-unused-stylesjsx) - A demo: a new document with paragraph styles in use, styles no text uses, and unused ones something else still names - for delete-unused-paragraph-styles.jsx, run after it, to list what can go and what stays, and why.
- [demo-words-in-the-grass.jsx](SAMPLES.md#demo-words-in-the-grassjsx) - A demo that moves: words in the grass.
- [die-cut-line.jsx](SAMPLES.md#die-cut-linejsx) - A cutting line 3 mm outside each selected shape - a sticker's or a label's die line: a new path with no fill and a thin stroke in a spot colour named CutContour, overprinting, as a cutter's software looks for it - and the length of each...
- [dots-along-a-path.jsx](SAMPLES.md#dots-along-a-pathjsx) - Put dots at even distances along the selected path - round its curves and all: the places are worked out by the path's length (pageItem.kesPointsAlong), each with the way the path runs there.
- [duplicate-row-below.jsx](SAMPLES.md#duplicate-row-belowjsx) - Copy the table row the text cursor is in right below itself - the whole row, as Alt-dragging it does: its cells' formatting, styles, graphics and anchored objects come along (a script without kesDuplicate adds an empty row and copies con...
- [each-item-this-wide.jsx](SAMPLES.md#each-item-this-widejsx) - Make each selected item 60 mm wide, its height following in proportion - each item on its own, from its own reference point, as typing W in the Transform panel does for one item (with several selected the panel sizes the selection as one).
- [epub-cover-text-and-page-source.jsx](SAMPLES.md#epub-cover-text-and-page-sourcejsx) - Set three things the EPUB export keeps with the document and scripting has no name for: the alternative text of the cover picture, where the EPUB's page breaks come from (KesEpubPageBreakSource.NONE, ISBN or OTHER) and that source itself...
- [export-pages-as-images.jsx](SAMPLES.md#export-pages-as-imagesjsx) - Write every page of the front document as two pictures, in a folder beside the document's file: a WebP for the screen (150 dpi, lossless - less than half a PNG's bytes) and a CMYK TIFF for print (300 dpi, with the document's bleed).
- [export-selected-pages.jsx](SAMPLES.md#export-selected-pagesjsx) - Export to PDF the pages chosen in the Pages panel, and only them: a file is asked for, then InDesign's own Export Adobe PDF dialog opens with its range set to those pages, so the preset and everything else are chosen as ever (UserVoice 3...
- [export-selection-as-svg.jsx](SAMPLES.md#export-selection-as-svgjsx) - Write the selected page items as one SVG file - a format File > Export does not have.
- [font-copyright-and-licence.jsx](SAMPLES.md#font-copyright-and-licencejsx) - Say the copyright notice and the licence's web address of every font the front document uses, as the fonts themselves carry them - what is looked at before a font goes into a package, an EPUB or an app.
- [font-metrics-in-points.jsx](SAMPLES.md#font-metrics-in-pointsjsx) - The selected text's font metrics in points: the font gives them in ems, times the point size.
- [glyph-of-selected-characters.jsx](SAMPLES.md#glyph-of-selected-charactersjsx) - Say which glyph InDesign draws for each selected character and in which font - the glyph's number is the one the Glyphs panel shows, and the font is the one that really draws it (a composite font's kanji, kana or roman font; the font InD...
- [guard-pinned-items.jsx](SAMPLES.md#guard-pinned-itemsjsx) - Items labelled "pinned" stay put: moving one is undone, and so is deleting one - the deleted item comes back.
- [guess-encoding-of-a-text-file.jsx](SAMPLES.md#guess-encoding-of-a-text-filejsx) - Guess which encoding a text file is in - UTF-8, Shift_JIS, windows-1252 ...
- [halftone-dots-from-picture.jsx](SAMPLES-2.md#halftone-dots-from-picturejsx) - A picture as a newspaper prints one - dots, larger where it is dark: select a picture (a frame with an image, a shape, a group) and round dots are made over it, one in every CELL points, each as large as the picture is dark there.
- [hyperlink-alt-text.jsx](SAMPLES-2.md#hyperlink-alt-textjsx) - Give every hyperlink without alternate text one - what a screen reader says for the link in an exported PDF.
- [image-spot-channels.jsx](SAMPLES-2.md#image-spot-channelsjsx) - The spot channels of the selected image - a Photoshop or TIFF file's.
- [inflate-a-png-s-data.jsx](SAMPLES-2.md#inflate-a-png-s-datajsx) - Inflate the picture data of a PNG file - a zlib stream, as a PDF's FlateDecode streams are - and say how many bytes come out: the first IDAT chunk is found in the file, and what it holds is written inflated to the temporary folder.
- [info-panel-counts.jsx](SAMPLES-2.md#info-panel-countsjsx) - The Info panel's text counts of the front document, by script: the words, characters, lines and paragraphs of the composed text and of the overset text, with its full-width, half-width, kana and kanji characters - counted as the panel co...
- [inks-at-item-middles.jsx](SAMPLES-2.md#inks-at-item-middlesjsx) - The inks each selected item prints at its middle, as CMYK percents and their total - a placed image's own values, overprints and transparency put together, as a press would lay them down: to check a rich black or a total ink limit withou...
- [inks-under-the-pointer.jsx](SAMPLES-2.md#inks-under-the-pointerjsx) - Say the CMYK the point under the mouse pointer prints, and its total ink - give this script a keyboard shortcut and press it with the pointer over the page (from the ExtendScript Samples menu: Edit > Keyboard Shortcuts, Product Area: Pal...
- [insert-glyph-by-id.jsx](SAMPLES-2.md#insert-glyph-by-idjsx) - Put in, at the text cursor, the glyph of a given ID of the font applied there - one with no character of its own too (a ligature form, a swash, an ornament), as the Glyphs panel does.
- [japanese-era-dates.jsx](SAMPLES-2.md#japanese-era-datesjsx) - The front document's date variables - creation, modification and output date - in the Japanese era calendar (Reiwa 8 for 2026), as the Edit Text Variable dialog's Japanese-era check box does: a script has the format but not the box.
- [job-shortcut-set.jsx](SAMPLES-2.md#job-shortcut-setjsx) - Keys of your own for one job, kept apart from your usual ones.
- [join-pasted-lines.jsx](SAMPLES-2.md#join-pasted-linesjsx) - Text copied from a PDF has a line end at the end of every line.
- [journal-to-a-file.jsx](SAMPLES-2.md#journal-to-a-filejsx) - Writes a journal of your work to a file as you go - the time, the document, each undo step's name and what it touched (what a Delete took away too) - one line a step, added to "InDesign journal.txt" on the desktop.
- [labels-of-selection.jsx](SAMPLES-2.md#labels-of-selectionjsx) - Show every script label the selected item carries - the Script Label panel's own and each one insertLabel(key, value) put there, which extractLabel can read only when you already know the key.
- [line-check.jsx](SAMPLES-2.md#line-checkjsx) - Check every line of the selected story as the composer set it: justification, hyphens, keeps and spacing.
- [links-panel-selection.jsx](SAMPLES-2.md#links-panel-selectionjsx) - Links panel selection: read what is selected there, then select every missing link.
- [list-spelling-errors.jsx](SAMPLES-2.md#list-spelling-errorsjsx) - List the words InDesign marks with a wavy line in the front document - each with its kind and page - then offer to fix every repeated pair ("the the" -> "the").
- [lock-selected-stories.jsx](SAMPLES-2.md#lock-selected-storiesjsx) - Lock the text of the selected frames' stories against editing - or, when all of them are locked already, unlock them - in one undo step.
- [look-changes.jsx](SAMPLES-2.md#look-changesjsx) - Remember how every page of the front document looks, and on the next run say which pages look different, and where - a story that recomposed, a font put in for a missing one, a link brought up to date, or another script's work: whatever...
- [low-resolution-images.jsx](SAMPLES-2.md#low-resolution-imagesjsx) - List the placed images that print under 300 ppi - from each image's own pixels and the size it is placed at, what the Links panel's Info says one image at a time.
- [manage-plug-ins.jsx](SAMPLES-2.md#manage-plug-insjsx) - Manage Plug-Ins: every plug-in this InDesign has, what each one does, and which load at InDesign's next start - turned off and on here.
- [missing-glyphs.jsx](SAMPLES-2.md#missing-glyphsjsx) - Find the characters the font cannot show - the pink boxes - and select the first one: Preflight's Missing Glyph check, without opening Preflight (text in no frame is left out, as that check leaves it).
- [move-rows-to-the-top.jsx](SAMPLES-2.md#move-rows-to-the-topjsx) - Move the selected table rows - or the row the text cursor is in - to the top of the table's body, under its header rows, whole, as dragging them does: their cells' formatting, styles, graphics and anchored objects go with them (a script...
- [note-numbers.jsx](SAMPLES-2.md#note-numbersjsx) - The numbers the footnotes show - as Footnote Options count them (start number, restarts), not their places in the story.
- [offset-path.jsx](SAMPLES-2.md#offset-pathjsx) - Offset Path for the selected page items: Illustrator's Object > Path > Offset Path, which InDesign has not. _(not yet run on InDesign)_
- [out-of-date-cross-references.jsx](SAMPLES-2.md#out-of-date-cross-referencesjsx) - List the front document's cross-references that are out of date - and what each would read after updating - without updating any of them: update() changes the document, and a check before export should not.
- [outline-a-cell.jsx](SAMPLES-2.md#outline-a-celljsx) - Draw a red rectangle over the selected table cell - where it is laid out, on its own page.
- [outline-stroke.jsx](SAMPLES-2.md#outline-strokejsx) - Outline Stroke for the selected page items: Illustrator's Object > Path > Outline Stroke, which InDesign has not. _(not yet run on InDesign)_
- [override-master-items.jsx](SAMPLES-2.md#override-master-itemsjsx) - Override every master page item shown on the active page, each where the master shows it - InDesign's own Override All Master Page Items puts them there, and the DOM's override() can land them off (a document made in one page size and tu...
- [page-layout-grid.jsx](SAMPLES-2.md#page-layout-gridjsx) - Say whether the page in front follows its master's layout grid or has a grid of its own, and where its grid starts - the Layout Grid dialog's two settings scripting has no name for.
- [pages-that-look-different.jsx](SAMPLES-2.md#pages-that-look-differentjsx) - Say which pages of the front document look different from when remember-page-looks.jsx remembered them, and where on each page - then turn to the first one.
- [pages-that-use-transparency.jsx](SAMPLES-2.md#pages-that-use-transparencyjsx) - Say which pages of the front document use transparency - what the Pages panel marks with a checkerboard, and what is flattened when the document goes to PDF/X-1a or to a printer that knows no transparency.
- [path-lengths.jsx](SAMPLES-2.md#path-lengthsjsx) - Add up the length of the selected paths - a cutting line's or a stitching line's length, curves and all, as Illustrator's pathItem.length gives it, after the items' own scaling.
- [pdf-comments-and-what-they-are-on.jsx](SAMPLES-2.md#pdf-comments-and-what-they-are-onjsx) - For every PDF comment imported into the front document (File > Import PDF Comments), say what it is on: the text it highlights or strikes through, a page item, or a page - which scripting does not say. _(not yet run on InDesign)_
- [pdf-page-boxes.jsx](SAMPLES-2.md#pdf-page-boxesjsx) - Read a PDF file without placing it: the boxes of its first page as the file states them (media, crop, trim, bleed, art), its rotation - and, for a PDF InDesign exported, which InDesign pages each of its pages came from.
- [picture-as-a-table.jsx](SAMPLES-2.md#picture-as-a-tablejsx) - A picture as a table: select a picture (a frame with an image, a shape, a group) and a table is made over it whose cells are filled with the picture's colours - a mosaic, a pattern for cross-stitch or beads, pixel art that is a real tabl...
- [place-every-pdf-page.jsx](SAMPLES-2.md#place-every-pdf-pagejsx) - Place every page of a PDF, one to a page of the front document, adding pages as needed - in one undo step.
- [placed-pdf-report.jsx](SAMPLES-2.md#placed-pdf-reportjsx) - List the placed PDFs of the front document that hold transparency, and the spot colours each brought with it - what to look at before the file goes to print: a press that wants PDF/X-1a takes no live transparency, and a spot colour that...
- [plug-ins-report.jsx](SAMPLES-2.md#plug-ins-reportjsx) - Say what plug-ins this InDesign has and how many of them run: every plug-in InDesign knows of is loaded, or is not for a reason - not for this product, not for this feature set (a Japanese InDesign leaves some out, a Roman one others), f...
- [qr-codes-new-url.jsx](SAMPLES-2.md#qr-codes-new-urljsx) - Point every web QR code of the front document at a new address, keeping each one's colour.
- [rainbow-text.jsx](SAMPLES-2.md#rainbow-textjsx) - Colour the selected text - or the text of the selected frames - through the colours of the rainbow, from its first character to its last: every character is given its colour by a formula of how far along the text it is (text.kesStyleEach...
- [read-a-value-by-its-idml-name.jsx](SAMPLES-2.md#read-a-value-by-its-idml-namejsx) - Read a value InDesign keeps and an IDML file carries, by the name the IDML writes it under - for what scripting has no name for.
- [record-a-moving-picture.jsx](SAMPLES-2.md#record-a-moving-picturejsx) - Record what a script shows as an animated WebP - a moving picture any browser plays, as it plays an animated GIF: one line before the loop that moves things (page.kesRecordWebP), one after it (app.kesRecordEnd), and every app.kesShowNow...
- [recovery-interval.jsx](SAMPLES-2.md#recovery-intervaljsx) - How often is the recovery data written?
- [remember-page-looks.jsx](SAMPLES-2.md#remember-page-looksjsx) - Remember how every page of the front document looks now - for pages-that-look-different.jsx to compare with later: after relinking, a missing font found, a style redefined, another script's work - whatever changes the look, whether any v...
- [repeat-along-path.jsx](SAMPLES-2.md#repeat-along-pathjsx) - Set copies of a thing along a path: select the thing and the path - the larger of the two is taken as the path - and COUNT copies are set at even distances along it, by its length, round its curves (pageItem.kesPointsAlong), each turned...
- [reset-warning-dialogs.jsx](SAMPLES-2.md#reset-warning-dialogsjsx) - Bring back every warning dialog whose "Don't show again" was ticked - Preferences > General > Reset All Warning Dialogs, from a script (for a startup script, or before handing a machine to someone new). _(not yet run on InDesign)_
- [round-positions.jsx](SAMPLES-2.md#round-positionsjsx) - Tidy the selected items' positions: each one's X and Y as the Transform panel shows them - from its reference point, the rulers' zero point counting - moved onto the nearest whole millimetre, a nudge of half a millimetre at the most each...
- [ruby-in-selection.jsx](SAMPLES-2.md#ruby-in-selectionjsx) - List the ruby a reader sees in the selected text, then (after asking) remove every ruby attribute from it.
- [same-layer-comp-everywhere.jsx](SAMPLES-2.md#same-layer-comp-everywherejsx) - Show one layer comp in every placed Photoshop file of the front document that has it - a whole catalogue switched to its "Night" shots at once: the comp the selected image shows is the one, and each image with a comp of that name is set...
- [select-chapters-to-fix.jsx](SAMPLES-2.md#select-chapters-to-fixjsx) - In the Book panel, select the chapters of the book in front that need fixing - missing, or changed since the book last saw them - so the panel's own commands (Replace Document, Synchronize ...) take them at once.
- [select-pages-of-a-parent.jsx](SAMPLES-2.md#select-pages-of-a-parentjsx) - Select in the Pages panel every page based on the same parent as the page in view - so the panel's commands take them all at once: Apply Parent to Pages, Duplicate, Move Pages, Page Attributes.
- [select-then-read-the-panel.jsx](SAMPLES-2.md#select-then-read-the-paneljsx) - Select something and read what a panel shows for it in the same script - the Links panel's row for the selected frame's file.
- [selected-path-points.jsx](SAMPLES-2.md#selected-path-pointsjsx) - Which path points are selected?
- [shade-text-by-picture.jsx](SAMPLES-2.md#shade-text-by-picturejsx) - Shade a text by a picture: select a text frame and a picture that lies under it (or over it), and every character is tinted as the picture is dark where it stands - the picture shows in the text's own grey, and the text stays what it was...
- [shapes-touch.jsx](SAMPLES-2.md#shapes-touchjsx) - Do the two selected items really touch?
- [smooth-selected-paths.jsx](SAMPLES-2.md#smooth-selected-pathsjsx) - Smooth the selected paths - the Pencil tool's curve fitting, for paths that are there already (a traced outline, a line drawn by hand, a path made by a script). _(not yet run on InDesign)_
- [snap-rotation.jsx](SAMPLES-2.md#snap-rotationjsx) - Every rotation lands on the nearest 15-degree step - rotate freely, and it snaps as soon as you let go.
- [sort-table-rows.jsx](SAMPLES-2.md#sort-table-rowsjsx) - Sort the body rows of the table the cursor is in by their first column's text - each row moved whole, as dragging it does, so its cells keep their formatting, styles, graphics and anchored objects (a script without kesMove copies content...
- [split-or-join-window.jsx](SAMPLES-2.md#split-or-join-windowjsx) - Split the front layout window into two views - or join it again when it is split: Window > Arrange > Split Window, which scripting has no name for.
- [stamp-new-items.jsx](SAMPLES-2.md#stamp-new-itemsjsx) - Every new item is labelled with who made it and when, and a copy as a copy of what - for a document many hands touch.
- [story-direction.jsx](SAMPLES-2.md#story-directionjsx) - Set the way the story of the selected text frame (or of the text the cursor is in) runs: DIRECTION is "vertical"       - lines from top to bottom, one after another from the right of the frame to the left; "right to left"  - lines across...
- [story-edit-log.jsx](SAMPLES-2.md#story-edit-logjsx) - A log of the text changes in every open document, story by story - typing, a paste, Find/Change, a style, an undo or a redo: run once to start, run it again to stop and see the log.
- [story-right-to-left.jsx](SAMPLES-2.md#story-right-to-leftjsx) - Set the stories of the selected text frames (or the story the text cursor is in) from right to left - every character, Japanese and Roman alike, one after another from the right of the line to the left, as Japanese was once written acros...
- [story-vertical.jsx](SAMPLES-2.md#story-verticaljsx) - Set the stories of the selected text frames (or the story the text cursor is in) vertically - lines from top to bottom, one after another from the right of the frame to the left - or, when all of them are vertical already, horizontally a...
- [stroke-outlines-on-a-layer.jsx](SAMPLES-2.md#stroke-outlines-on-a-layerjsx) - The shape each selected item's stroke paints, as a filled polygon on a layer of its own - "Stroke outlines", made when missing - with the items left as they are: to see where a heavy stroke really reaches, or to hand the strokes to a foi...
- [style-shortcuts.jsx](SAMPLES-2.md#style-shortcutsjsx) - The keyboard shortcuts the front document's styles carry - the Shortcut field of each style's options.
- [style-use-counts.jsx](SAMPLES-2.md#style-use-countsjsx) - How much each paragraph style and character style of the front document is used - paragraphs for a paragraph style, characters for a character style, in every story, overset text, table cells, footnotes and notes alike - most used first,...
- [sync-windows.jsx](SAMPLES-2.md#sync-windowsjsx) - Make every window of the front document look where the active window looks, at the same zoom.
- [taper-selected-lines.jsx](SAMPLES-2.md#taper-selected-linesjsx) - Make the selected lines brush strokes: each begins in a point, swells and ends in a point - a stroke whose width changes along it, which InDesign's own strokes do not.
- [tell-what-was-deleted.jsx](SAMPLES-2.md#tell-what-was-deletedjsx) - After anything is deleted, say what it was - its kind, name, label and page - though nothing of it is left to ask.
- [toc-styles-and-their-tables.jsx](SAMPLES-2.md#toc-styles-and-their-tablesjsx) - Say which TOC styles of the front document have a table of contents made from them, and - for the selected frame - which TOC style its story was made from: the two ways between a table of contents and its style, which scripting has neith...
- [transform-panel-values.jsx](SAMPLES-2.md#transform-panel-valuesjsx) - Say the selected item's X, Y, W and H as the Transform panel shows them - from its reference point, with its stroke in or out as the panel's Dimensions Include Stroke Weight says, and the size a rotated item has itself (geometricBounds i...
- [type-text-in.jsx](SAMPLES-2.md#type-text-injsx) - Type Text In: the text of the selected frame (or of the story the caret stands in) appears a few letters at a time, as if it were being typed - on the page itself, while the script runs - and ends exactly as it was.
- [unicode-names-of-selection.jsx](SAMPLES-2.md#unicode-names-of-selectionjsx) - Say the Unicode name of each selected character, as the Glyphs panel shows it - LATIN SMALL LETTER A, HIRAGANA LETTER A, NO-BREAK SPACE: what a character that looks like another, or shows as nothing, really is.
- [unlock-item-under-pointer.jsx](SAMPLES-2.md#unlock-item-under-pointerjsx) - Unlock the item under the mouse pointer and select it - give this a keyboard shortcut (Edit > Keyboard Shortcuts) and press it with the pointer over a locked item: no hunting for its padlock. _(not yet run on InDesign)_
- [update-links-and-compare.jsx](SAMPLES-2.md#update-links-and-comparejsx) - Update every link of the front document whose file has changed, and say which of them now print differently: a hash of how the area of the link's frame prints, taken before the update and after.
- [watched-commands.jsx](SAMPLES-2.md#watched-commandsjsx) - Say which of InDesign's commands scripts have asked to be told of (app.kesWatchCommand, for the kesAfterCommand event), each with how many times it was named. _(not yet run on InDesign)_
- [wave-lines-from-picture.jsx](SAMPLES-2.md#wave-lines-from-picturejsx) - A picture drawn in lines that swell: select a picture (a frame with an image, a shape, a group) and lines are drawn across it, LINES of them, each a wave that is flat where the picture is light and high where it is dark - a portrait in o...
- [what-does-this-key-do.jsx](SAMPLES-2.md#what-does-this-key-dojsx) - What a keyboard shortcut runs now, and every key the same action has - as Edit > Keyboard Shortcuts shows them.
- [what-formats-this-text.jsx](SAMPLES-2.md#what-formats-this-textjsx) - What formats the selected text that the styles panels do not say: the character styles its paragraphs' nested styles, nested line styles and GREP styles put on it (appliedCharacterStyle reads [None] there), and its local overrides - the...
- [what-is-under-the-pointer.jsx](SAMPLES-2.md#what-is-under-the-pointerjsx) - What is under the mouse pointer - run it from a keyboard shortcut.
- [where-fonts-come-from.jsx](SAMPLES-2.md#where-fonts-come-fromjsx) - Where the document's fonts come from: who made each, whether Adobe Fonts brought it, and when its file was put on this machine.
- [where-words-break.jsx](SAMPLES-2.md#where-words-breakjsx) - Where InDesign would hyphenate each long word of the selected text - by its language's dictionary, the user dictionary and its hyphenation exceptions, then its rules - to check the breaks before they fall at the end of a line.
- [which-key.jsx](SAMPLES-2.md#which-keyjsx) - Which key is down? Press and hold a key within 5 seconds (ScriptUI.environment.keyboardState cannot tell: it keeps the keys as they were when the script began). _(not yet run on InDesign)_
- [windows-look-at-one-place.jsx](SAMPLES-2.md#windows-look-at-one-placejsx) - Make every layout window of the front document look where its first window looks: the windows are taken in the order they were opened (document.kesLayoutWindow - layoutWindows[n] puts the active one first), and each is scrolled so that t... _(not yet run on InDesign)_
- [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx) - For the selected word: is it spelled right, what the spelling dictionary suggests, its synonyms and its antonyms - asked of the language the text is set in (its appliedLanguage), as InDesign's Check Spelling dialog and InCopy's Thesaurus...
