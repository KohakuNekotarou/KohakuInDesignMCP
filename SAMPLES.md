# Kohaku InDesign MCP (Scripts only) - samples

Scripts that show the entries of [SCRIPTS.md](SCRIPTS.md) at work. To run one, copy its code into a .jsx file in the Scripts panel's folder. Each says at its head what it needs (a document, a selection).

- [add-selection-to-an-assignment.jsx](#add-selection-to-an-assignmentjsx) - Put the selected page items into the front document's last assignment, as Add to Assignment in the Assignments panel does - a text frame whose story is not InCopy content yet is exported first, the way the panel does it.
- [apply-layer-comp.jsx](#apply-layer-compjsx) - Apply one layer comp to every selected Photoshop image at once.
- [ascii-art-from-picture.jsx](#ascii-art-from-picturejsx) - Type a picture in characters - ASCII art, in any characters: select a picture (a frame with an image, a shape, a group) and a text frame is made over it, filled with characters whose ink is as dense as the picture is dark there.
- [ask-the-dictionary.jsx](#ask-the-dictionaryjsx) - Ask InDesign's dictionaries about any words - no document, no text frame needed: whether each is spelled right in English: USA, what its spelling dictionary suggests, and its thesaurus's synonyms and antonyms (InCopy's Thesaurus panel's,...
- [blend-two-shapes.jsx](#blend-two-shapesjsx) - Blend two shapes: select two paths, and STEPS shapes are set between them, each a little further from the one to the other - in its form (pageItem.kesMorph), its fill's colour, its stroke's weight and its place in the stack.
- [box-every-line.jsx](#box-every-linejsx) - A thin box round each line of the selected text, where InDesign laid it out - the box selecting the line highlights, so it is right in vertical text, on a path and in a turned frame too, where a box built from baseline and ascent goes wr...
- [bring-a-panel-out.jsx](#bring-a-panel-outjsx) - Bring a panel out in full: open it when its close box closed it, unfold its column when the column is folded into icons, and say where it stands now.
- [caption-setup.jsx](#caption-setupjsx) - Set up captions for the front document by script (Object > Captions > Caption Setup): "Photo: <name> (<ppi>)", under the image, grouped with it, in the paragraph style "Caption" on the layer "Captions" (each made when missing).
- [caret-position.jsx](#caret-positionjsx) - Where the caret is: the X and Y the Info panel shows, and the line InDesign draws.
- [changed-since-last-look.jsx](#changed-since-last-lookjsx) - Has the front document changed since this script last looked?
- [color-text-from-picture.jsx](#color-text-from-picturejsx) - Give the text of the selected text frames the colours of a picture - a picture shown by the colours of ordinary text.
- [convert-svg-to-paths.jsx](#convert-svg-to-pathsjsx) - Convert Selected SVGs to Paths: each selected SVG replaced by InDesign's own paths where it stands - its place, size and turn, on its layer - which InDesign cannot do: it places an SVG as a picture (Kohaku InDesign MCP adds svg.kesConver...
- [copy-column-to-the-end.jsx](#copy-column-to-the-endjsx) - Copy the table column the text cursor is in to the right end of its table, whole, as Alt-dragging it does: its cells' text, formatting, styles, graphics and anchored objects come along (a script without kesDuplicate adds an empty column...
- [copy-link-addresses.jsx](#copy-link-addressesjsx) - Put every web address the front document's hyperlinks go to on the clipboard, one per line - ready to paste into a mail or a spreadsheet.
- [count-what-you-did.jsx](#count-what-you-didjsx) - Counts what you do - every undo step, by the name InDesign gives it - until you run it again, which shows the tally and stops.
- [count-words.jsx](#count-wordsjsx) - Count the words of the front document - or of every document of the open book - as InDesign's Info panel counts them (UserVoice 20357026: "a system by which one could simply and easily find out the total number of words in the document")...
- [default-composer.jsx](#default-composerjsx) - Have the front document compose with the Adobe Japanese Paragraph Composer wherever its text sets no composer of its own, as Preferences > Advanced Type > Default Composer does for new documents - its root style and text defaults, which...
- [delete-unused-paragraph-styles.jsx](#delete-unused-paragraph-stylesjsx) - Delete the paragraph styles no text uses - in the front document, or in every document of the open book at once (UserVoice 39059389: "delete all unused paragraph styles in one fell swoop ...
- [demo-ascii-art.jsx](#demo-ascii-artjsx) - A demo that moves: a picture typed in characters - ASCII art that follows its picture.
- [demo-can-label.jsx](#demo-can-labeljsx) - A demo that moves: a label wrapped round a can.
- [demo-clipboard.jsx](#demo-clipboardjsx) - A demo: a new document with a price list in a table, put on the clipboard as text a spreadsheet takes - one row a line, the cells parted by tabs (kesClipboardText: an ExtendScript script can copy a selection and nothing else) - and what...
- [demo-digital-rain.jsx](#demo-digital-rainjsx) - A demo that moves: rain of green characters - or of the colour set below - down a dark page.
- [demo-draw-a-path.jsx](#demo-draw-a-pathjsx) - A demo that moves: a new document where a Spirograph's curve is drawn little by little, as a pen would draw it, and a line of text is set along a spiral as the spiral grows - on the page itself, in Preview, while the script runs.
- [demo-figures-into-words.jsx](#demo-figures-into-wordsjsx) - A demo that moves: a dark page full of figures that keep changing, and words that come out of them.
- [demo-font-metrics.jsx](#demo-font-metricsjsx) - A demo: big letters with a line drawn where the font says each of its measures stands - the baseline, the x-height, the cap height, how far its letters reach up (ascent) and down (descent) - and the em box round the first letter, each la...
- [demo-formula-shapes.jsx](#demo-formula-shapesjsx) - A demo: a new document with every named shape of Kohaku InDesign MCP on one page - a rose, a Spirograph's curve, a heart, a gear, a guilloche - each a path of a few Bezier points made from a formula (pageItem.kesShape), and under them th...
- [demo-grass-in-the-wind.jsx](#demo-grass-in-the-windjsx) - A demo that moves: grass in the wind, grown from rules.
- [demo-helix.jsx](#demo-helixjsx) - A demo that moves: a helix - a spring in space, kesShape("helix") - first in one colour, then lighter the farther its places are, in eight steps (the back argument [15, 8] - a gradient by depth: InDesign has none along a stroke), turning...
- [demo-inks.jsx](#demo-inksjsx) - A demo: a new document of overlapping colours - an overprint, a multiply blend, a tint over black, a rich black - with the ink each point prints written beside a cross at it (kesInksAt: overprints and transparency put together, as printed).
- [demo-koch-snowflake.jsx](#demo-koch-snowflakejsx) - A demo that moves: Koch's snowflake.
- [demo-lens-over-text.jsx](#demo-lens-over-textjsx) - A demo that moves: a lens passing over a block of text, as a fisheye.
- [demo-letters-by-formula.jsx](#demo-letters-by-formulajsx) - A demo that moves: a new document where a line of text waves, its letters swelling, turning and running through the colours - every character given its size, rotation, baseline shift and colour by a formula of its number in the text (tex...
- [demo-lights-along-a-path.jsx](#demo-lights-along-a-pathjsx) - A demo that moves: lights run along text on a path, as round a sign.
- [demo-lock-stories.jsx](#demo-lock-storiesjsx) - A demo: a new document with two stories, one locked against editing (kesLocked - the lock InCopy keeps a checked-in story with, set without InCopy) and one not: click in each with the Type tool and try typing, deleting or pasting.
- [demo-look-up-word.jsx](#demo-look-up-wordjsx) - A demo: a new document with an English sentence, and beside it what InDesign's own dictionaries say of three of its words - spelled right or not, the spelling check's suggestions, synonyms and antonyms (kesIsWordCorrect, kesSpellingSugge...
- [demo-mass-game.jsx](#demo-mass-gamejsx) - A demo that moves: a mass game played by the characters of a text - a stand of people with cards, seen from across the field.
- [demo-morph-shapes.jsx](#demo-morph-shapesjsx) - A demo that moves: a new document where one shape changes into another and another - a circle into a star, the star into a heart, the heart into a gear - travelling across the page as it goes.
- [demo-path-lengths.jsx](#demo-path-lengthsjsx) - A demo: a new document of shapes - a circle, a star, a curve, a rectangle - each with its length written beside it (kesPathLength: curves and all, after the item's own scaling).
- [demo-picture-in-text.jsx](#demo-picture-in-textjsx) - A demo: a picture shown by the colours of ordinary text, as the plants of a field are grown to show one.
- [demo-ripples-in-text.jsx](#demo-ripples-in-textjsx) - A demo that moves: ripples spread through a block of ordinary text, as from drops that fall into still water.
- [demo-sierpinski-text.jsx](#demo-sierpinski-textjsx) - A demo that moves: one line of text folded into Sierpinski's triangle.
- [demo-snowflake-text.jsx](#demo-snowflake-textjsx) - A demo that moves: the word Snowflake set round Koch's snowflake.
- [demo-soft-letters.jsx](#demo-soft-lettersjsx) - A demo that moves: a new document where large square letters turn soft, then melt: they sag, run down the page in drops and sink into themselves, as wax does.
- [demo-solid-letters.jsx](#demo-solid-lettersjsx) - A demo that moves: a word made into outlines becomes a solid - pushed back into the page, turned in space - turns round once and over once, and lies flat again.
- [demo-story-direction.jsx](#demo-story-directionjsx) - A demo: the same words set three ways on one page - vertical with the Roman letters upright, vertical with them on their side, and from right to left - each set before the eyes (app.kesShowNow).
- [demo-turning-shapes.jsx](#demo-turning-shapesjsx) - A demo that moves: flat shapes turned in space.
- [demo-unused-styles.jsx](#demo-unused-stylesjsx) - A demo: a new document with paragraph styles in use, styles no text uses, and unused ones something else still names - for delete-unused-paragraph-styles.jsx, run after it, to list what can go and what stays, and why.
- [demo-words-in-the-grass.jsx](#demo-words-in-the-grassjsx) - A demo that moves: words in the grass.
- [die-cut-line.jsx](#die-cut-linejsx) - A cutting line 3 mm outside each selected shape - a sticker's or a label's die line: a new path with no fill and a thin stroke in a spot colour named CutContour, overprinting, as a cutter's software looks for it - and the length of each...
- [dots-along-a-path.jsx](#dots-along-a-pathjsx) - Put dots at even distances along the selected path - round its curves and all: the places are worked out by the path's length (pageItem.kesPointsAlong), each with the way the path runs there.
- [duplicate-row-below.jsx](#duplicate-row-belowjsx) - Copy the table row the text cursor is in right below itself - the whole row, as Alt-dragging it does: its cells' formatting, styles, graphics and anchored objects come along (a script without kesDuplicate adds an empty row and copies con...
- [each-item-this-wide.jsx](#each-item-this-widejsx) - Make each selected item 60 mm wide, its height following in proportion - each item on its own, from its own reference point, as typing W in the Transform panel does for one item (with several selected the panel sizes the selection as one).
- [epub-cover-text-and-page-source.jsx](#epub-cover-text-and-page-sourcejsx) - Set three things the EPUB export keeps with the document and scripting has no name for: the alternative text of the cover picture, where the EPUB's page breaks come from (KesEpubPageBreakSource.NONE, ISBN or OTHER) and that source itself...
- [export-pages-as-images.jsx](#export-pages-as-imagesjsx) - Write every page of the front document as two pictures, in a folder beside the document's file: a WebP for the screen (150 dpi, lossless - less than half a PNG's bytes) and a CMYK TIFF for print (300 dpi, with the document's bleed).
- [export-selected-pages.jsx](#export-selected-pagesjsx) - Export to PDF the pages chosen in the Pages panel, and only them: a file is asked for, then InDesign's own Export Adobe PDF dialog opens with its range set to those pages, so the preset and everything else are chosen as ever (UserVoice 3...
- [export-selection-as-svg.jsx](#export-selection-as-svgjsx) - Write the selected page items as one SVG file - a format File > Export does not have.
- [font-copyright-and-licence.jsx](#font-copyright-and-licencejsx) - Say the copyright notice and the licence's web address of every font the front document uses, as the fonts themselves carry them - what is looked at before a font goes into a package, an EPUB or an app.
- [font-metrics-in-points.jsx](#font-metrics-in-pointsjsx) - The selected text's font metrics in points: the font gives them in ems, times the point size.
- [glyph-of-selected-characters.jsx](#glyph-of-selected-charactersjsx) - Say which glyph InDesign draws for each selected character and in which font - the glyph's number is the one the Glyphs panel shows, and the font is the one that really draws it (a composite font's kanji, kana or roman font; the font InD...
- [guard-pinned-items.jsx](#guard-pinned-itemsjsx) - Items labelled "pinned" stay put: moving one is undone, and so is deleting one - the deleted item comes back.
- [guess-encoding-of-a-text-file.jsx](#guess-encoding-of-a-text-filejsx) - Guess which encoding a text file is in - UTF-8, Shift_JIS, windows-1252 ...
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
- [offset-path.jsx](SAMPLES-2.md#offset-pathjsx) - Offset Path for the selected page items: Illustrator's Object > Path > Offset Path, which InDesign has not.
- [out-of-date-cross-references.jsx](SAMPLES-2.md#out-of-date-cross-referencesjsx) - List the front document's cross-references that are out of date - and what each would read after updating - without updating any of them: update() changes the document, and a check before export should not.
- [outline-a-cell.jsx](SAMPLES-2.md#outline-a-celljsx) - Draw a red rectangle over the selected table cell - where it is laid out, on its own page.
- [outline-stroke.jsx](SAMPLES-2.md#outline-strokejsx) - Outline Stroke for the selected page items: Illustrator's Object > Path > Outline Stroke, which InDesign has not.
- [override-master-items.jsx](SAMPLES-2.md#override-master-itemsjsx) - Override every master page item shown on the active page, each where the master shows it - InDesign's own Override All Master Page Items puts them there, and the DOM's override() can land them off (a document made in one page size and tu...
- [page-layout-grid.jsx](SAMPLES-2.md#page-layout-gridjsx) - Say whether the page in front follows its master's layout grid or has a grid of its own, and where its grid starts - the Layout Grid dialog's two settings scripting has no name for.
- [pages-that-look-different.jsx](SAMPLES-2.md#pages-that-look-differentjsx) - Say which pages of the front document look different from when remember-page-looks.jsx remembered them, and where on each page - then turn to the first one.
- [pages-that-use-transparency.jsx](SAMPLES-2.md#pages-that-use-transparencyjsx) - Say which pages of the front document use transparency - what the Pages panel marks with a checkerboard, and what is flattened when the document goes to PDF/X-1a or to a printer that knows no transparency.
- [path-lengths.jsx](SAMPLES-2.md#path-lengthsjsx) - Add up the length of the selected paths - a cutting line's or a stitching line's length, curves and all, as Illustrator's pathItem.length gives it, after the items' own scaling.
- [pdf-comments-and-what-they-are-on.jsx](SAMPLES-2.md#pdf-comments-and-what-they-are-onjsx) - For every PDF comment imported into the front document (File > Import PDF Comments), say what it is on: the text it highlights or strikes through, a page item, or a page - which scripting does not say.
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
- [reset-warning-dialogs.jsx](SAMPLES-2.md#reset-warning-dialogsjsx) - Bring back every warning dialog whose "Don't show again" was ticked - Preferences > General > Reset All Warning Dialogs, from a script (for a startup script, or before handing a machine to someone new).
- [round-positions.jsx](SAMPLES-2.md#round-positionsjsx) - Tidy the selected items' positions: each one's X and Y as the Transform panel shows them - from its reference point, the rulers' zero point counting - moved onto the nearest whole millimetre, a nudge of half a millimetre at the most each...
- [ruby-in-selection.jsx](SAMPLES-2.md#ruby-in-selectionjsx) - List the ruby a reader sees in the selected text, then (after asking) remove every ruby attribute from it.
- [same-layer-comp-everywhere.jsx](SAMPLES-2.md#same-layer-comp-everywherejsx) - Show one layer comp in every placed Photoshop file of the front document that has it - a whole catalogue switched to its "Night" shots at once: the comp the selected image shows is the one, and each image with a comp of that name is set...
- [select-chapters-to-fix.jsx](SAMPLES-2.md#select-chapters-to-fixjsx) - In the Book panel, select the chapters of the book in front that need fixing - missing, or changed since the book last saw them - so the panel's own commands (Replace Document, Synchronize ...) take them at once.
- [select-pages-of-a-parent.jsx](SAMPLES-2.md#select-pages-of-a-parentjsx) - Select in the Pages panel every page based on the same parent as the page in view - so the panel's commands take them all at once: Apply Parent to Pages, Duplicate, Move Pages, Page Attributes.
- [select-then-read-the-panel.jsx](SAMPLES-2.md#select-then-read-the-paneljsx) - Select something and read what a panel shows for it in the same script - the Links panel's row for the selected frame's file.
- [selected-path-points.jsx](SAMPLES-2.md#selected-path-pointsjsx) - Which path points are selected?
- [shade-text-by-picture.jsx](SAMPLES-2.md#shade-text-by-picturejsx) - Shade a text by a picture: select a text frame and a picture that lies under it (or over it), and every character is tinted as the picture is dark where it stands - the picture shows in the text's own grey, and the text stays what it was...
- [shapes-touch.jsx](SAMPLES-2.md#shapes-touchjsx) - Do the two selected items really touch?
- [smooth-selected-paths.jsx](SAMPLES-2.md#smooth-selected-pathsjsx) - Smooth the selected paths - the Pencil tool's curve fitting, for paths that are there already (a traced outline, a line drawn by hand, a path made by a script).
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
- [unlock-item-under-pointer.jsx](SAMPLES-2.md#unlock-item-under-pointerjsx) - Unlock the item under the mouse pointer and select it - give this a keyboard shortcut (Edit > Keyboard Shortcuts) and press it with the pointer over a locked item: no hunting for its padlock.
- [update-links-and-compare.jsx](SAMPLES-2.md#update-links-and-comparejsx) - Update every link of the front document whose file has changed, and say which of them now print differently: a hash of how the area of the link's frame prints, taken before the update and after.
- [watched-commands.jsx](SAMPLES-2.md#watched-commandsjsx) - Say which of InDesign's commands scripts have asked to be told of (app.kesWatchCommand, for the kesAfterCommand event), each with how many times it was named.
- [wave-lines-from-picture.jsx](SAMPLES-2.md#wave-lines-from-picturejsx) - A picture drawn in lines that swell: select a picture (a frame with an image, a shape, a group) and lines are drawn across it, LINES of them, each a wave that is flat where the picture is light and high where it is dark - a portrait in o...
- [what-does-this-key-do.jsx](SAMPLES-2.md#what-does-this-key-dojsx) - What a keyboard shortcut runs now, and every key the same action has - as Edit > Keyboard Shortcuts shows them.
- [what-formats-this-text.jsx](SAMPLES-2.md#what-formats-this-textjsx) - What formats the selected text that the styles panels do not say: the character styles its paragraphs' nested styles, nested line styles and GREP styles put on it (appliedCharacterStyle reads [None] there), and its local overrides - the...
- [what-is-under-the-pointer.jsx](SAMPLES-2.md#what-is-under-the-pointerjsx) - What is under the mouse pointer - run it from a keyboard shortcut.
- [where-fonts-come-from.jsx](SAMPLES-2.md#where-fonts-come-fromjsx) - Where the document's fonts come from: who made each, whether Adobe Fonts brought it, and when its file was put on this machine.
- [where-words-break.jsx](SAMPLES-2.md#where-words-breakjsx) - Where InDesign would hyphenate each long word of the selected text - by its language's dictionary, the user dictionary and its hyphenation exceptions, then its rules - to check the breaks before they fall at the end of a line.
- [which-key.jsx](SAMPLES-2.md#which-keyjsx) - Which key is down? Press and hold a key within 5 seconds (ScriptUI.environment.keyboardState cannot tell: it keeps the keys as they were when the script began).
- [windows-look-at-one-place.jsx](SAMPLES-2.md#windows-look-at-one-placejsx) - Make every layout window of the front document look where its first window looks: the windows are taken in the order they were opened (document.kesLayoutWindow - layoutWindows[n] puts the active one first), and each is scrolled so that t...
- [words-for-the-selection.jsx](SAMPLES-2.md#words-for-the-selectionjsx) - For the selected word: is it spelled right, what the spelling dictionary suggests, its synonyms and its antonyms - asked of the language the text is set in (its appliedLanguage), as InDesign's Check Spelling dialog and InCopy's Thesaurus...

### add-selection-to-an-assignment.jsx

Put the selected page items into the front document's last assignment, as Add to Assignment in the Assignments panel does - a text frame whose story is not InCopy content yet is exported first, the way the panel does it. _(not yet run on InDesign)_

Shows: `kesAddContent`

<details><summary>Code</summary>

```javascript
// Put the selected page items into the front document's last assignment, as Add to Assignment in the Assignments panel
// does - a text frame whose story is not InCopy content yet is exported first, the way the panel does it. Make the
// assignment in the Assignments panel first (Window > Editorial > Assignments).
// needs: Kohaku InDesign MCP, an assignment in the document, page items selected

var doc = app.activeDocument, items = [];
for (var i = 0; i < app.selection.length; i++)
    if (app.selection[i].hasOwnProperty("geometricBounds")) items.push(app.selection[i]);
if (doc.assignments.length < 2) {
    alert("The document has no assignment of its own yet: make one in the Assignments panel first.");
} else if (items.length == 0) {
    alert("Select page items first.");
} else {
    try {
        var assignment = doc.assignments[doc.assignments.length - 1];
        alert(assignment.kesAddContent(items), "Added to " + assignment.name);
    } catch (e) {
        alert(e.message, "Add to Assignment");
    }
}
```

</details>

### apply-layer-comp.jsx

Apply one layer comp to every selected Photoshop image at once. _(not yet run on InDesign)_

Shows: `kesLayerComps`, `kesLayerComp`

<details><summary>Code</summary>

```javascript
// Apply one layer comp to every selected Photoshop image at once. Object > Object Layer Options sets one image at a time, and a
// script cannot choose a comp at all - the DOM has no layer comp (UserVoice 31341538 "Make layercompositions targetable with
// scripting"); Kohaku InDesign MCP adds image.kesLayerComps, which lists an image's comps, and image.kesLayerComp, which shows
// one and says which one shows, as Object Layer Options does. The selection may hold the images, their frames, groups of them,
// or text with them anchored in it. The comps of the selected images are listed to choose from (the first one chosen to begin
// with, and Last Document State - the file as it was saved); an image that has no comp of that name is left as it is, and said.
// All of it is one undo step.
// needs: Kohaku InDesign MCP, a document open, placed Photoshop files with layer comps selected

(function () {
    var LAST = "Last Document State";
    var has = function (o, key) { return Object.prototype.hasOwnProperty.call(o, key); };
    if (app.documents.length == 0) {
        alert("Open a document first.");
        return;
    }

    // 1. The selected images - an image itself, or what a frame, a group or a text holds - each once.
    var images = [], seen = {}, without = 0, i, j;
    var take = function (o) {
        if (o == null || !o.isValid)
            return;
        if (o.constructor.name == "Image") {
            if (has(seen, "u" + o.id))
                return;
            seen["u" + o.id] = true;
            if (o.kesLayerComps.length > 0)
                images.push(o);
            else
                without++;
            return;
        }
        if (o.hasOwnProperty("allGraphics")) {
            var graphics = o.allGraphics;
            for (var g = 0; g < graphics.length; g++)
                take(graphics[g]);
        }
    };
    var selection = app.selection;
    for (i = 0; i < selection.length; i++)
        take(selection[i]);
    if (images.length == 0) {
        alert(without > 0 ? "None of the selected images has layer comps - only a Photoshop file saved with comps has them."
                          : "Select placed Photoshop files that have layer comps - the images, their frames, or a group of them.",
              "Apply Layer Comp");
        return;
    }

    // 2. The comps they have, in the order met, and how many of the images have each.
    var names = [], count = {};
    for (i = 0; i < images.length; i++) {
        var comps = images[i].kesLayerComps, mine = {};
        for (j = 0; j < comps.length; j++) {
            var key = "c" + comps[j][0];
            if (has(mine, key))
                continue;                     // one image's two comps of the same name count once
            mine[key] = true;
            if (!has(count, key)) {
                names.push(comps[j][0]);
                count[key] = 0;
            }
            count[key]++;
        }
    }

    // 3. Which one.
    var w = new Window("dialog", "Apply Layer Comp");
    w.alignChildren = "fill";
    w.add("statictext", undefined, images.length + " selected image(s) have layer comps" +
          (without > 0 ? "; " + without + " other selected image(s) have none." : "."));
    var row = w.add("group");
    row.add("statictext", undefined, "Layer Comp:");
    var list = row.add("dropdownlist", undefined, names.concat(["-", LAST]));
    list.selection = 0;
    var note = w.add("statictext", undefined, "");
    note.characters = 52;
    var tell = function () {
        if (list.selection == null)
            return;
        var n = (list.selection.text == LAST) ? images.length : count["c" + list.selection.text];
        note.text = (n == images.length) ? "Every one of them has it." : n + " of them have it; the others are left as they are.";
    };
    list.onChange = tell;
    tell();
    var buttons = w.add("group");
    buttons.alignment = "right";
    buttons.add("button", undefined, "OK", { name: "ok" });
    buttons.add("button", undefined, "Cancel", { name: "cancel" });
    if (w.show() != 1 || list.selection == null)
        return;

    // 4. Applied. Each image is placed again by it - a new object in the same frame - so the frames are what is selected after.
    var chosen = list.selection.text, done = 0, left = 0, failed = [], frames = [];
    for (i = 0; i < images.length; i++) {
        var image = images[i], frame = image.parent, ok = (chosen == LAST);
        var label = "an image";
        try { label = image.itemLink.name; } catch (e) {}
        var its = image.kesLayerComps;
        for (j = 0; !ok && j < its.length; j++)
            if (its[j][0] == chosen)
                ok = true;
        if (frame.hasOwnProperty("geometricBounds"))
            frames.push(frame);
        if (!ok) {
            left++;
            continue;
        }
        try {
            image.kesLayerComp = chosen;
            done++;
        } catch (e) {
            failed.push(label + ": " + e.message);
        }
    }
    try { if (frames.length > 0) app.select(frames); } catch (e) {}
    if (left > 0 || failed.length > 0)
        alert("\"" + chosen + "\" was applied to " + done + " image(s)." +
              (left > 0 ? "\r" + left + " image(s) have no comp of that name and were left as they are." : "") +
              (failed.length > 0 ? "\rNot applied:\r" + failed.join("\r") : ""),
              "Apply Layer Comp");
})();
```

</details>

### ascii-art-from-picture.jsx

Type a picture in characters - ASCII art, in any characters: select a picture (a frame with an image, a shape, a group) and a text frame is made over it, filled with characters whose ink is as dense as the picture is dark there.

Shows: `kesTypeEach`, `kesInk`, `kesMissingGlyphs`, `kesColorFrom`

<details><summary>Code</summary>

```javascript
// Type a picture in characters - ASCII art, in any characters: select a picture (a frame with an image, a shape, a group)
// and a text frame is made over it, filled with characters whose ink is as dense as the picture is dark there. WHICH
// characters is said by a regular expression for one character - kanji only (~K), hiragana, katakana, the alphabet, your
// own ([A-Z], [+*#], \p{Han}) - or by the characters themselves (" .:-=+*#%@"). They are measured, not guessed: each is
// set in the font, how much ink it puts on its place is read (text.kesInk), and the picture is typed with them from the
// thinnest to the densest (text.kesTypeEach). One undo step.
// needs: Kohaku InDesign MCP, a picture selected

var ASK = true;                 // false: no dialog - the values below as they stand
var CHARACTERS = "";            // a regular expression for ONE character, or the characters themselves; "" - kanji (~K) on a
                                // Japanese InDesign, signs and figures on any other (its fonts may have no kanji)
var SIZE = 7;                   // the characters' size, in points
var FONT = "";                  // "family<tab>style", as app.fonts names one; "" - the document's own (Courier New for ASCII alone)
var COLOR = false;              // true: each character also takes the picture's colour there
var WHITE = 0.04;               // a place lighter than this (0 the paper's white, 1 black) is left empty
var HIDE = true;                // the picture hidden afterwards, so the characters are what shows
var MOST = 300;                 // how many of the characters the expression finds are measured, at the most

function chr(code) { return String.fromCharCode(code); }

var HAN = chr(0x3400) + "-" + chr(0x4DBF) + chr(0x4E00) + "-" + chr(0x9FFF) + chr(0xF900) + "-" + chr(0xFAFF);
var HIRAGANA = chr(0x3041) + "-" + chr(0x3096), KATAKANA = chr(0x30A1) + "-" + chr(0x30FA);
var PRESETS = [["Kanji", "~K"], ["Hiragana", "\\p{Hiragana}"], ["Katakana", "\\p{Katakana}"], ["Alphabet", "[A-Za-z]"],
               ["Signs and figures", "[!-@\\[-`{-~]"], ["Blocks and shapes", "[" + chr(0x2580) + "-" + chr(0x25FF) + "]"],
               ["My own, below", ""]];

// The expression as JavaScript's: InDesign's ~K and \p{Han}, \p{Hiragana}, \p{Katakana} are ranges of characters here, and
// \x{3042} the character of that number. (Find/Change is not used: it would leave this expression in the person's own
// Find/Change settings.)
function asRegExp(pattern) {
    var named = [["~K", HAN], ["\\p{Han}", HAN], ["\\p{Hiragana}", HIRAGANA], ["\\p{Katakana}", KATAKANA]];
    var out = "", inClass = false, i = 0;
    while (i < pattern.length) {
        var hit = null;
        for (var n = 0; n < named.length; n++)
            if (pattern.substr(i, named[n][0].length) == named[n][0]) hit = named[n];
        if (hit != null) {
            out += inClass ? hit[1] : "[" + hit[1] + "]";
            i += hit[0].length;
            continue;
        }
        var c = pattern.charAt(i);
        if (c == "\\" && pattern.substr(i, 3) == "\\x{" && pattern.indexOf("}", i) > 0) {
            var end = pattern.indexOf("}", i);
            out += chr(parseInt(pattern.substring(i + 3, end), 16));
            i = end + 1;
            continue;
        }
        if (c == "\\") {                        // an escaped character goes over as it is
            out += pattern.substr(i, 2);
            i += 2;
            continue;
        }
        if (c == "[") inClass = true;
        else if (c == "]") inClass = false;
        out += c;
        i++;
    }
    return new RegExp("^(" + out + ")$");
}

// The 2,965 kanji of JIS X 0208's first level - the common ones - stand in a row in Shift_JIS (889F to 9872): written as
// bytes and read back as Shift_JIS they need no list here. Where that fails, the first 2,000 of Unicode's.
function commonKanji() {
    var bytes = "", text = "", out = "", i;
    for (var hi = 0x88; hi <= 0x98; hi++)
        for (var lo = 0x40; lo <= 0xFC; lo++)
            if (lo != 0x7F && !(hi == 0x88 && lo < 0x9F) && !(hi == 0x98 && lo > 0x72))
                bytes += chr(hi) + chr(lo);
    try {
        var file = new File(Folder.temp + "/kes-common-kanji.txt");
        file.encoding = "BINARY";
        file.open("w");
        file.write(bytes);
        file.close();
        file.encoding = "Shift_JIS";
        file.open("r");
        text = file.read();
        file.close();
        file.remove();
    } catch (e) {
        text = "";
    }
    for (i = 0; i < text.length; i++)
        if (text.charCodeAt(i) >= 0x4E00 && text.charCodeAt(i) <= 0x9FFF) out += text.charAt(i);
    if (out.length < 1000) {
        out = "";
        for (i = 0; i < 2000; i++) out += chr(0x4E00 + i);
    }
    return out;
}

// What an expression is tried on: the signs, figures and letters of ASCII and Latin-1, box lines, blocks and shapes, kana,
// the full-width forms, the common kanji.
function pool() {
    var ranges = [[0x21, 0x7E], [0xA1, 0xAC], [0xAE, 0xFF], [0x2500, 0x25FF], [0x3041, 0x3096], [0x30A1, 0x30FA], [0xFF01, 0xFF5E]], out = "";
    for (var r = 0; r < ranges.length; r++)
        for (var c = ranges[r][0]; c <= ranges[r][1]; c++) out += chr(c);
    return out + commonKanji();
}

// The characters to type with: those of the pool - and of the expression itself, so a class may name a rare one - that the
// expression takes; or, when it takes fewer than two (it is no expression for one character), its characters themselves.
function candidates(pattern) {
    var all = pool() + pattern, seen = {}, out = [], re = null, i, c;
    try { re = asRegExp(pattern); } catch (e) { re = null; }
    if (re != null)
        for (i = 0; i < all.length; i++) {
            c = all.charAt(i);
            if (!seen["c" + c] && c.charCodeAt(0) > 0x20 && re.test(c)) {
                seen["c" + c] = true;
                out.push(c);
            }
        }
    if (out.length < 2) {
        seen = {};
        out = [];
        for (i = 0; i < pattern.length; i++) {
            c = pattern.charAt(i);
            if (!seen["c" + c] && c.charCodeAt(0) > 0x20) {
                seen["c" + c] = true;
                out.push(c);
            }
        }
    }
    if (out.length > MOST) {                    // MOST of them, taken evenly
        var some = [];
        for (i = 0; i < MOST; i++) some.push(out[Math.floor(i * out.length / MOST)]);
        out = some;
    }
    return out;
}

// A story set as a grid: one size, lines as far apart as the size, nothing moved between the characters.
function setLook(story, size, font) {
    if (font != "") {
        try { story.appliedFont = font; } catch (e) {}
    }
    story.pointSize = size;
    story.leading = size;
    story.tracking = 0;
    story.justification = Justification.LEFT_ALIGN;
    try { story.kerningMethod = "$ID/None"; } catch (e) {}
    try { story.ligatures = false; } catch (e) {}
    try { story.hyphenation = false; } catch (e) {}
    try { story.mojikumi = MojikumiTableDefaults.NOTHING; } catch (e) {}
}

function make(doc, picture) {
    var where = picture.parentPage != null ? picture.parentPage : doc.layoutWindows[0].activeSpread;
    var found = candidates(CHARACTERS), i;
    if (found.length < 2)
        throw new Error("\"" + CHARACTERS + "\" names fewer than two characters to type with.");
    var ascii = true;
    for (i = 0; i < found.length; i++)
        if (found[i].charCodeAt(0) > 0x7E) ascii = false;
    var font = FONT != "" ? FONT : (ascii ? "Courier New\tRegular" : "");

    // Measured: set in the font beside the page, twelve to a line, and the ink each puts on its place read.
    var PER = 12, MEASURE = 24, rows = [];
    for (i = 0; i < found.length; i += PER) rows.push(found.slice(i, i + PER).join(""));
    var scratch = where.textFrames.add({ geometricBounds: [0, -PER * MEASURE * 1.6 - 60, rows.length * MEASURE * 1.5 + 30, -60], contents: rows.join("\r") });
    scratch.fillColor = "None";
    scratch.strokeColor = "None";
    var s = scratch.parentStory;
    setLook(s, MEASURE, font);
    s.leading = MEASURE * 1.5;
    var ink = s.kesInk, lacking = {}, gone = [];
    try { gone = s.kesMissingGlyphs; } catch (e) { gone = []; }
    for (i = 0; i < gone.length; i++) lacking[gone[i].index] = true;
    var measured = [];
    for (i = 0; i < found.length; i++) {
        var at = i + Math.floor(i / PER);       // (a paragraph's end stands after every twelve)
        if (!lacking[at] && ink[at] > 0) measured.push([ink[at], found[i], at]);
    }
    if (measured.length < 2) {
        scratch.remove();
        throw new Error("The font has fewer than two of these characters.");
    }
    measured.sort(function (a, b) { return a[0] - b[0]; });
    var widest = 0, step = Math.max(1, Math.floor(measured.length / 16));
    for (i = 0; i < measured.length; i += step) {
        var one = s.characters[measured[i][2]];
        widest = Math.max(widest, one.endHorizontalOffset - one.horizontalOffset);
    }
    scratch.remove();
    var cell = widest * SIZE / MEASURE;

    // From the thinnest to the densest, in even steps of ink - a character may stand for several steps.
    var LEVELS = Math.min(64, measured.length), lo = measured[0][0], hi = measured[measured.length - 1][0], ramp = "", k = 0;
    for (var level = 0; level < LEVELS; level++) {
        var want = lo + (hi - lo) * level / (LEVELS - 1);
        while (k + 1 < measured.length && Math.abs(measured[k + 1][0] - want) <= Math.abs(measured[k][0] - want)) k++;
        ramp += measured[k][1];
    }

    // The frame over the picture: lines of blanks as wide as the characters, each line a paragraph.
    var b = picture.geometricBounds;
    var cols = Math.max(1, Math.floor((b[3] - b[1]) / cell)), lines = Math.max(1, Math.floor((b[2] - b[0]) / SIZE));
    var blank = cell > SIZE * 0.8 ? chr(0x3000) : " ", row = "", all = [];
    for (i = 0; i < cols; i++) row += blank;
    for (i = 0; i < lines; i++) all.push(row);
    var frame = where.textFrames.add({ geometricBounds: [b[0], b[1], b[2] + SIZE, b[3] + cell], contents: all.join("\r") });
    frame.fillColor = "None";
    frame.strokeColor = "None";
    var story = frame.parentStory;
    setLook(story, SIZE, font);

    // Typed: a place as dark as WHITE and lighter keeps its blank (a negative pick leaves the character).
    var typed = story.kesTypeEach(ramp, "pick = (dark - " + WHITE + ")/(1 - " + WHITE + ")", picture);
    if (COLOR) story.kesColorFrom(picture, 6);
    if (HIDE) picture.visible = false;
    app.select(frame);
    return typed + " of " + (cols * lines) + " places typed, with " + measured.length + " characters - from \"" + ramp.charAt(0) + "\" (the thinnest) to \""
         + ramp.charAt(ramp.length - 1) + "\" (the densest)." + (HIDE ? "\rThe picture is hidden: Object > Show All on Spread shows it again." : "");
}

function ask() {
    var dialog = app.dialogs.add({ name: "ASCII Art from Picture" }), column = dialog.dialogColumns.add(), names = [], chosen = PRESETS.length - 1, i;
    for (i = 0; i < PRESETS.length; i++) {
        names.push(PRESETS[i][0]);
        if (PRESETS[i][1] == CHARACTERS) chosen = i;
    }
    var row = column.dialogRows.add();
    row.staticTexts.add({ staticLabel: "Characters:" });
    var kind = row.dropdowns.add({ stringList: names, selectedIndex: chosen });
    row = column.dialogRows.add();
    row.staticTexts.add({ staticLabel: "My own:" });
    var own = row.textEditboxes.add({ editContents: CHARACTERS, minWidth: 260 });
    row = column.dialogRows.add();
    row.staticTexts.add({ staticLabel: "Size (points):" });
    var size = row.realEditboxes.add({ editValue: SIZE, minimumValue: 2, maximumValue: 72 });
    row = column.dialogRows.add();
    var colour = row.checkboxControls.add({ staticLabel: "Colour the characters from the picture", checkedState: COLOR });
    var ok = dialog.show();
    if (ok) {
        CHARACTERS = PRESETS[kind.selectedIndex][1] != "" ? PRESETS[kind.selectedIndex][1] : own.editContents;
        SIZE = size.editValue;
        COLOR = colour.checkedState;
    }
    dialog.destroy();
    return ok;
}

function main() {
    var picture = app.selection.length ? app.selection[0] : null;
    if (picture == null || !picture.hasOwnProperty("geometricBounds")) {
        alert("Select a picture first - a frame with an image, a shape, a group.");
        return;
    }
    if (CHARACTERS == "") CHARACTERS = (app.locale == Locale.JAPANESE_LOCALE) ? "~K" : PRESETS[4][1];
    if (ASK && !ask()) return;
    var doc = app.activeDocument, unit = app.scriptPreferences.measurementUnit, said = "";
    app.scriptPreferences.measurementUnit = MeasurementUnits.POINTS;
    try {
        app.doScript(function () { said = make(doc, picture); }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "ASCII Art from Picture");
    } catch (e) {
        said = e.message;
    } finally {
        app.scriptPreferences.measurementUnit = unit;
    }
    alert(said, "ASCII Art from Picture");
}

main();
```

</details>

### ask-the-dictionary.jsx

Ask InDesign's dictionaries about any words - no document, no text frame needed: whether each is spelled right in English: USA, what its spelling dictionary suggests, and its thesaurus's synonyms and antonyms (InCopy's Thesaurus panel's,...

Shows: `kesIsWordCorrect`, `kesSpellingSuggestions`, `kesSynonyms`, `kesAntonyms`

<details><summary>Code</summary>

```javascript
// Ask InDesign's dictionaries about any words - no document, no text frame needed: whether each is spelled right in English: USA,
// what its spelling dictionary suggests, and its thesaurus's synonyms and antonyms (InCopy's Thesaurus panel's, which InDesign has
// no panel for). The untranslated language name works in every language of InDesign.
// needs: Kohaku InDesign MCP

var lang = app.languagesWithVendors.itemByName("English: USA");
var words = ["recieve", "happy", "quick"], said = [];
var some = function (list, n, none) { return list.length ? list.slice(0, n).join(", ") : none; };
for (var i = 0; i < words.length; i++) {
    var w = words[i];
    if (!lang.kesIsWordCorrect(w))
        said.push(w + ": not in the dictionary - " + some(lang.kesSpellingSuggestions(w), 5, "no suggestion") + "?");
    else
        said.push(w + ": like " + some(lang.kesSynonyms(w), 5, "(no synonym)") + "; unlike " + some(lang.kesAntonyms(w), 3, "(no antonym)"));
}
alert(lang.name + "\r" + said.join("\r"));
```

</details>

### blend-two-shapes.jsx

Blend two shapes: select two paths, and STEPS shapes are set between them, each a little further from the one to the other - in its form (pageItem.kesMorph), its fill's colour, its stroke's weight and its place in the stack.

Shows: `kesMorph`

<details><summary>Code</summary>

```javascript
// Blend two shapes: select two paths, and STEPS shapes are set between them, each a little further from the one to the other
// - in its form (pageItem.kesMorph), its fill's colour, its stroke's weight and its place in the stack. What Illustrator's
// Blend does, which InDesign has no command for. The two shapes may have any points: a circle and a star blend. One undo step.
// needs: Kohaku InDesign MCP, two paths selected

var STEPS = 8;

// The colour `amount` of the way from one colour to another - when both are colours of one kind (CMYK and CMYK, RGB and
// RGB); otherwise null, and the step keeps the first shape's.
function between(doc, a, b, amount) {
    if (a == null || b == null || a.constructor.name != "Color" || b.constructor.name != "Color" || a.space != b.space || a.colorValue.length != b.colorValue.length)
        return null;
    var values = [];
    for (var i = 0; i < a.colorValue.length; i++)
        values.push(Math.round((a.colorValue[i] + (b.colorValue[i] - a.colorValue[i]) * amount) * 100) / 100);
    var name = "Blend " + values.join(" ");
    var had = doc.colors.itemByName(name);
    return had.isValid ? had : doc.colors.add({ name: name, model: ColorModel.PROCESS, space: a.space, colorValue: values });
}

var picked = [];
for (var s = 0; s < app.selection.length; s++)
    if (app.selection[s].hasOwnProperty("paths")) picked.push(app.selection[s]);
if (picked.length != 2) {
    alert("Select two paths first - two shapes, two lines.");
} else {
    var doc = app.activeDocument, first = picked[0], second = picked[1], made = [], said = "";
    try {
        app.doScript(function () {
            var before = first;
            for (var k = 1; k <= STEPS; k++) {
                var amount = k / (STEPS + 1), step = first.duplicate();
                step.kesMorph(first, second, amount);
                var fill = between(doc, first.fillColor, second.fillColor, amount), stroke = between(doc, first.strokeColor, second.strokeColor, amount);
                if (fill != null) step.fillColor = fill;
                if (stroke != null) step.strokeColor = stroke;
                step.strokeWeight = first.strokeWeight + (second.strokeWeight - first.strokeWeight) * amount;
                step.bringToFront(before);          // each step just above the one before it
                before = step;
                made.push(step);
            }
        }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Blend Two Shapes");
        app.select(made);
    } catch (e) {
        said = e.message;
    }
    if (said != "") alert(said, "Blend Two Shapes");
}
```

</details>

### box-every-line.jsx

A thin box round each line of the selected text, where InDesign laid it out - the box selecting the line highlights, so it is right in vertical text, on a path and in a turned frame too, where a box built from baseline and ascent goes wr...

Shows: `kesLineBoxes`

<details><summary>Code</summary>

```javascript
// A thin box round each line of the selected text, where InDesign laid it out - the box selecting the line highlights, so it is
// right in vertical text, on a path and in a turned frame too, where a box built from baseline and ascent goes wrong. Each run
// takes the boxes of the run before away; run it with nothing selected to take them away only.
// needs: Kohaku InDesign MCP, text selected (a text frame: its text; the text cursor: its paragraph)

var doc = app.activeDocument, LABEL = "kes line box", gone = 0;
var old = doc.rectangles.everyItem().getElements();
for (var i = 0; i < old.length; i++)
    if (old[i].label == LABEL) { old[i].remove(); gone++; }

var sel = (app.selection.length == 1) ? app.selection[0] : null, text = null;
if (sel && sel.constructor.name == "TextFrame") text = sel.texts[0];
else if (sel && sel.constructor.name == "InsertionPoint") text = sel.paragraphs[0];
else if (sel && sel.hasOwnProperty("kesLineBoxes")) text = sel;

if (!text) {
    alert(gone ? gone + " line box(es) taken away." : "Select some text, or a text frame.");
} else {
    var lines = text.kesLineBoxes;     // [[page, [y1, x1, y2, x2]], ...] - the lines laid out; overset ones are left out
    for (var j = 0; j < lines.length; j++)
        lines[j][0].rectangles.add({ geometricBounds: lines[j][1], label: LABEL, fillColor: "None", strokeColor: "Magenta", strokeWeight: "0.5pt" });
    alert(lines.length + " line(s) boxed" + (gone ? ", " + gone + " old box(es) taken away" : "") + ".");
}
```

</details>

### bring-a-panel-out.jsx

Bring a panel out in full: open it when its close box closed it, unfold its column when the column is folded into icons, and say where it stands now.

Shows: `kesClosed`, `kesIconic`, `kesPlacement`

<details><summary>Code</summary>

```javascript
// Bring a panel out in full: open it when its close box closed it, unfold its column when the column is folded into icons, and say
// where it stands now. A panel's visible is false in each of those cases alike; kesClosed and kesIconic tell them apart, and
// kesIconic = false unfolds the column as its double arrow does - the other panels in that column come out with it.
// needs: Kohaku InDesign MCP

// The Layers panel by the key of its name: a panel's name is in the language of InDesign's menus, and "$ID/<key>" is translated
// into that language first, so this finds it in every one (app.findKeyStrings(panel.name) lists the keys a name comes from).
var panel = app.panels.itemByName("$ID/#LayerHierPanelName");
if (!panel.isValid) {
    alert("There is no such panel.");
} else {
    var did = [];
    if (panel.kesClosed) { panel.visible = true; did.push("opened"); }
    if (panel.kesIconic) { panel.kesIconic = false; did.push("its column unfolded"); }
    if (!panel.visible) { panel.visible = true; did.push("shown"); }       // hidden with the others (Tab), or in a closed drawer
    alert(panel.name + ": " + (did.length ? did.join(", ") : "out already") + ".\rWhere it stands: " + panel.kesPlacement);
}
```

</details>

### caption-setup.jsx

Set up captions for the front document by script (Object > Captions > Caption Setup): "Photo: <name> (<ppi>)", under the image, grouped with it, in the paragraph style "Caption" on the layer "Captions" (each made when missing).

Shows: `kesCaptionPreferences`, `kesGetNumInfoProviders`, `kesGetInfoProviderDescriptionString`, `kesCaptionAlignment`, `kesFrameOffset`, `kesGroupCaptionWithImage`, `kesCaptionLines`, `kesAdd`, `kesRemove`, `kesBeforeString`, `kesLinkInfoProviderName`, `kesAfterString`, `kesCaptionParagraphStyleID`, `kesCaptionLayerName`

<details><summary>Code</summary>

```javascript
// Set up captions for the front document by script (Object > Captions > Caption Setup): "Photo: <name> (<ppi>)",
// under the image, grouped with it, in the paragraph style "Caption" on the layer "Captions" (each made when missing).
// needs: Kohaku InDesign MCP, a document in front

var doc = app.activeDocument, prefs = doc.kesCaptionPreferences;   // app.kesCaptionPreferences: the defaults new documents take

// The kinds of metadata a line can show, by the names a line takes - InDesign's own keys, the same in every language:
// #LinkInfoNameStr (the link's name), #LinkInfoStatusStr, #LinkInfoPageNumberStr, #LinkInfoPPIStr ...
var kinds = [];
for (var i = 0; i < prefs.kesGetNumInfoProviders(); i++) kinds.push(prefs.kesGetInfoProviderDescriptionString(i));

var lines = prefs.kesCaptionLines;
while (lines.length > 1) lines[lines.length - 1].kesRemove();    // a caption keeps one line at the least
lines[0].kesBeforeString = "Photo: ";
lines[0].kesLinkInfoProviderName = "#LinkInfoNameStr";          // the link's name
lines[0].kesAfterString = "";
lines.kesAdd(" (", "#LinkInfoPPIStr", ")");                    // before, kind, after: " (300 ppi)" after the name

prefs.kesCaptionAlignment = "Below";            // Below, Above, Left or Right
prefs.kesFrameOffset = 6;                        // from the image, in the vertical ruler's units
prefs.kesGroupCaptionWithImage = true;

// The caption's paragraph style, by its id, and the layer captions go on, by its name.
var style = doc.paragraphStyles.itemByName("Caption");
if (!style.isValid) style = doc.paragraphStyles.add({ name: "Caption", pointSize: "8pt" });
prefs.kesCaptionParagraphStyleID = style.id;
var layer = doc.layers.itemByName("Captions");
if (!layer.isValid) layer = doc.layers.add({ name: "Captions" });
prefs.kesCaptionLayerName = layer.name;

var said = [];
for (var j = 0; j < lines.length; j++) said.push("\"" + lines[j].kesBeforeString + "\" " + lines[j].kesLinkInfoProviderName + " \"" + lines[j].kesAfterString + "\"");
alert("Caption Setup:\n" + said.join("\n") + "\n" + prefs.kesCaptionAlignment + ", offset " + prefs.kesFrameOffset +
      ", grouped " + prefs.kesGroupCaptionWithImage + "\nStyle " + doc.paragraphStyles.itemByID(prefs.kesCaptionParagraphStyleID).name +
      ", layer " + prefs.kesCaptionLayerName + "\n\nKinds of metadata: " + kinds.join(", "));
```

</details>

### caret-position.jsx

Where the caret is: the X and Y the Info panel shows, and the line InDesign draws.

Shows: `kesCaret`, `kesCaretLine`

<details><summary>Code</summary>

```javascript
// Where the caret is: the X and Y the Info panel shows, and the line InDesign draws.
// needs: Kohaku InDesign MCP, the Type tool's caret placed in text (or text selected - its start is asked)

var t = app.selection[0];
if (!t || !t.hasOwnProperty("kesCaret")) {
    alert("Place the text cursor in some text first.");
} else {
    var info = t.kesCaret;        // [container, x, y]: the frame, table cell or path the text is laid out in - null when overset
    var line = t.kesCaretLine;    // [page, x1, y1, x2, y2] from the page's top-left, in the script's units
    if (!info) {
        alert("The text is overset - it is laid out nowhere.");
    } else {
        alert("Info panel: X " + info[1] + "  Y " + info[2] + " in the " + info[0].constructor.name +
              "\nCaret on page " + line[0].name + ": from (" + line[1] + ", " + line[2] + ") to (" + line[3] + ", " + line[4] + ")");
    }
}
```

</details>

### changed-since-last-look.jsx

Has the front document changed since this script last looked?

Shows: `kesChangeCount`, `kesChangeCounts`

<details><summary>Code</summary>

```javascript
// Has the front document changed since this script last looked? Run it twice.
// needs: Kohaku InDesign MCP, a document in front

var doc = app.activeDocument;
var key = "kesSample.changeCount." + doc.id;      // kept on the application, so the document is not changed by keeping it
var now = doc.kesChangeCount;                     // only goes up while InDesign runs; moves whenever the document changed
var then = app.extractLabel(key);
app.insertLabel(key, String(now));

if (then === "") {
    alert("Remembered. Run this again later to learn whether the document changed.");
} else if (Number(then) == now) {
    alert("Nothing changed since the last look.");
} else {
    // A story's three counters say what kind of change - text, attributes or the rest. Equal counters do not prove
    // nothing changed (an undo takes them back); kesChangeCount is the one to compare.
    var lines = [];
    for (var i = 0; i < doc.stories.length && i < 10; i++) {
        var c = doc.stories[i].kesChangeCounts;   // [text, attributes, other]
        lines.push("story " + doc.stories[i].id + ": text " + c[0] + ", attributes " + c[1] + ", other " + c[2]);
    }
    alert("The document changed since the last look.\n" + lines.join("\n"));
}
```

</details>

### color-text-from-picture.jsx

Give the text of the selected text frames the colours of a picture - a picture shown by the colours of ordinary text.

Shows: `kesColorFrom`

<details><summary>Code</summary>

```javascript
// Give the text of the selected text frames the colours of a picture - a picture shown by the colours of ordinary text.
// Select the text frame (or frames) AND the picture that lies under or over the text - a frame with an image, a shape, a
// group: every character takes the colour the picture has where the character stands, and where the picture draws nothing
// the text is left as it is. Afterwards the picture can be hidden or deleted - the colours are the text's own. One undo step.
// needs: Kohaku InDesign MCP, text frames and one picture selected

var stories = [], seen = {}, picture = null, i;
for (i = 0; i < app.selection.length; i++) {
    var item = app.selection[i];
    if (item.constructor.name == "TextFrame") {
        if (!seen[item.parentStory.id]) {
            seen[item.parentStory.id] = true;
            stories.push(item.parentStory);
        }
    } else if (picture == null && item.hasOwnProperty("geometricBounds")) {
        picture = item;                           // the first selected thing that is no text frame
    }
}
if (stories.length == 0 || picture == null) {
    alert("Select the text frame and the picture under it - a frame with an image, a shape, a group - both, first.");
} else {
    var done = 0, refused = [];
    app.doScript(function () {
        for (var s = 0; s < stories.length; s++) {
            try {
                done += stories[s].kesColorFrom(picture);
            } catch (e) {
                refused.push(e.message);          // text that stands nowhere on the picture, a picture that draws nothing ...
            }
        }
    }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Color Text from Picture");
    alert(done + " character(s) took the picture's colours." + (refused.length ? "\r" + refused.join("\r") : ""));
}
```

</details>

### convert-svg-to-paths.jsx

Convert Selected SVGs to Paths: each selected SVG replaced by InDesign's own paths where it stands - its place, size and turn, on its layer - which InDesign cannot do: it places an SVG as a picture (Kohaku InDesign MCP adds svg.kesConver...

Shows: `kesConvertToPaths`

<details><summary>Code</summary>

```javascript
// Convert Selected SVGs to Paths: each selected SVG replaced by InDesign's own paths where it stands - its place, size and turn,
// on its layer - which InDesign cannot do: it places an SVG as a picture (Kohaku InDesign MCP adds svg.kesConvertToPaths). The
// paths are path items and groups with the SVG's colours (unnamed - no swatch is added), strokes, the even-odd fill rule and
// opacities, read from the SVG's file through its link. Select a frame that holds an SVG, the SVG itself, or a group of them.
// What an SVG holds that is not drawn as paths (text, pictures, filters and masks; a gradient is drawn flat in its first colour)
// is said. All of it is one undo step.
// needs: Kohaku InDesign MCP, a document open, placed SVGs selected

(function () {
    if (app.documents.length == 0) {
        alert("Open a document first.");
        return;
    }
    var has = function (o, key) { return Object.prototype.hasOwnProperty.call(o, key); };

    // 1. The SVGs in the selection: a selected SVG, and every SVG in a selected frame or group.
    var svgs = [], seen = {}, i;
    var add = function (g) {
        if (g != null && g.isValid && g.constructor.name == "SVG" && !has(seen, "u" + g.id)) {
            seen["u" + g.id] = true;
            svgs.push(g);
        }
    };
    var selection = app.selection;
    for (i = 0; i < selection.length; i++) {
        var o = selection[i];
        if (o == null || !o.isValid)
            continue;
        if (o.constructor.name == "SVG") {
            add(o);
            continue;
        }
        if (o.hasOwnProperty("allGraphics")) {
            var held = o.allGraphics;
            for (var g = 0; g < held.length; g++) {
                try { add(held[g].getElements()[0]); } catch (e) {}
            }
        }
    }
    if (svgs.length == 0) {
        alert("Select a frame that holds a placed SVG (File > Place an .svg file), the SVG itself, or a group of them.", "Convert Selected SVGs to Paths");
        return;
    }

    // 2. Each one replaced by its paths - its name read first, as the SVG is gone after; what was not drawn kept to be said.
    var made = [], failed = [], notes = [];
    for (i = 0; i < svgs.length; i++) {
        var svg = svgs[i], name = "SVG " + (i + 1);
        try { if (svg.itemLink != null && svg.itemLink.isValid) name = svg.itemLink.name; } catch (e) {}
        try {
            var paths = svg.kesConvertToPaths();
            made.push(paths);
            var report = paths.extractLabel("kesSvgReport"), at = report.indexOf("; ");
            if (at >= 0)
                notes.push(name + ": " + report.substr(at + 2));
        } catch (e) {
            failed.push(name + ": " + String(e.message).replace(/^kes: /, ""));
        }
    }
    try { if (made.length > 0) app.select(made); } catch (e) {}
    if (failed.length > 0 || notes.length > 0)
        alert(made.length + " SVG(s) converted to paths." + (notes.length > 0 ? "\rNot all of it is drawn:\r" + notes.join("\r") : "") +
              (failed.length > 0 ? "\rNot converted:\r" + failed.join("\r") : ""), "Convert Selected SVGs to Paths");
})();
```

</details>

### copy-column-to-the-end.jsx

Copy the table column the text cursor is in to the right end of its table, whole, as Alt-dragging it does: its cells' text, formatting, styles, graphics and anchored objects come along (a script without kesDuplicate adds an empty column...

Shows: `kesDuplicate`

<details><summary>Code</summary>

```javascript
// Copy the table column the text cursor is in to the right end of its table, whole, as Alt-dragging it does: its cells' text,
// formatting, styles, graphics and anchored objects come along (a script without kesDuplicate adds an empty column and copies
// contents over, losing what contents does not carry). One undo step.
// needs: Kohaku InDesign MCP, the text cursor in a table cell (or a cell selected)

var cell = null;
for (var o = app.selection.length ? app.selection[0] : null; o && o.constructor.name != "Application"; o = o.parent)
    if (o.constructor.name == "Cell") { cell = o; break; }

if (!cell) {
    alert("Put the text cursor in a table cell first.");
} else {
    var table = cell.parent, column = cell.parentColumn, from = column.index;
    try {
        var at = column.kesDuplicate(table.columns[-1], "after");     // returns the copy's index
        alert("Column " + (from + 1) + " copied: the copy is column " + (at + 1) + " of " + table.columns.length + ".");
    } catch (e) {
        alert(e.message);                             // a merged cell across its edge: unmerge it first
    }
}
```

</details>

### copy-link-addresses.jsx

Put every web address the front document's hyperlinks go to on the clipboard, one per line - ready to paste into a mail or a spreadsheet.

Shows: `kesClipboardText`

<details><summary>Code</summary>

```javascript
// Put every web address the front document's hyperlinks go to on the clipboard, one per line - ready to paste into a
// mail or a spreadsheet. ExtendScript has no clipboard of its own beyond copying a selection.
// needs: Kohaku InDesign MCP, a document with hyperlinks in front

if (app.documents.length == 0) {
    alert("Open a document first.");
} else {
    var links = app.activeDocument.hyperlinks, seen = {}, urls = [];
    for (var i = 0; i < links.length; i++) {
        var d = links[i].destination;
        if (d && d.hasOwnProperty("destinationURL") && !seen[d.destinationURL]) {
            seen[d.destinationURL] = true;
            urls.push(d.destinationURL);
        }
    }
    if (urls.length == 0) {
        alert("No web addresses in this document's hyperlinks.");
    } else {
        app.kesClipboardText = urls.join("\r\n");   // replaces what the clipboard held, for every program, as a copy does
        alert(urls.length + " web address(es) copied, one per line - paste them anywhere.");
    }
}
```

</details>

### count-what-you-did.jsx

Counts what you do - every undo step, by the name InDesign gives it - until you run it again, which shows the tally and stops.

Shows: `kesWatchCommand`, `kesUnwatchCommand`, `kesAfterCommand`

<details><summary>Code</summary>

```javascript
// Counts what you do - every undo step, by the name InDesign gives it - until you run it again, which shows the tally and stops.
// needs: Kohaku InDesign MCP

#targetengine "kesSampleCountWhatYouDid"

if (typeof countWhatYouDid != "undefined" && countWhatYouDid != null) {
    countWhatYouDid.listener.remove();
    app.kesUnwatchCommand("*");
    var rows = [], total = 0;
    for (var name in countWhatYouDid.tally) {
        rows.push([countWhatYouDid.tally[name], name]);
        total += countWhatYouDid.tally[name];
    }
    rows.sort(function (a, b) { return b[0] - a[0]; });
    var lines = [];
    for (var i = 0; i < rows.length && i < 20; i++) lines.push(rows[i][0] + "  " + rows[i][1]);
    var minutes = Math.round(((new Date()).getTime() - countWhatYouDid.since) / 60000);
    alert(total + " step(s) in " + minutes + " minute(s)" + (rows.length > 20 ? " - the 20 most:" : ":") + "\n" + lines.join("\n"));
    countWhatYouDid = null;
} else {
    app.kesWatchCommand("*");                             // * = every command not inside another that makes an undo step of its own
    countWhatYouDid = { tally: {}, since: (new Date()).getTime(), listener: null };
    countWhatYouDid.listener = app.addEventListener("kesAfterCommand", function (e) {
        try {
            var name = e.attributeValue[1];                 // InDesign's own (English) name for it: TransformMoveItem, Add New Item ...
            countWhatYouDid.tally[name] = (countWhatYouDid.tally[name] || 0) + 1;
        } catch (x) {}
    });
    alert("Counting what you do. Run this script again to see the tally.");
}
```

</details>

### count-words.jsx

Count the words of the front document - or of every document of the open book - as InDesign's Info panel counts them (UserVoice 20357026: "a system by which one could simply and easily find out the total number of words in the document")... _(not yet run on InDesign)_

Shows: `kesWordCount`, `kesTextCounts`

<details><summary>Code</summary>

```javascript
// Count the words of the front document - or of every document of the open book - as InDesign's Info panel counts them (UserVoice
// 20357026: "a system by which one could simply and easily find out the total number of words in the document"), with the
// characters, paragraphs and lines, the overset text's said apart; and for Japanese text the full-width and half-width characters,
// the kana and the kanji. A script's own count (words.length) cuts only at spaces, so a Japanese sentence reads as one word, and
// leaves table cells and footnotes out. A book's closed documents are opened without a window, counted and closed unchanged.
// needs: Kohaku InDesign MCP, a document or a book open

(function () {
    var W = 0, C = 1, L = 2, P = 3, FULL = 4, HALF = 5, KANA = 6, KANJI = 7, O = 8;      // kesTextCounts: composed 0-7, overset 8-15
    var n = function (v) { return String(v).replace(/\B(?=(\d{3})+(?!\d))/g, ","); };     // 12,345
    var all = function (c, k) { return c[k] + c[O + k]; };                                // composed and overset together
    var say = function (c) {
        var out = [n(all(c, W)) + " words" + (c[O + W] ? " (" + n(c[O + W]) + " of them in overset text)" : "")];
        out.push(n(all(c, C)) + " characters, " + n(all(c, P)) + " paragraphs, " + n(c[L]) + " lines" +
                 (c[O + L] ? " (and " + n(c[O + L]) + " overset)" : ""));
        if (all(c, FULL) > 0)
            out.push("Full-width " + n(all(c, FULL)) + " (kana " + n(all(c, KANA)) + ", kanji " + n(all(c, KANJI)) + "), half-width " + n(all(c, HALF)));
        return out.join("\r");
    };

    // 1. Where: the front document, or every document of the front book (asked when both are open)
    var book = app.books.length ? app.activeBook : null, front = null, useBook = false;
    try { if (app.documents.length) front = app.activeDocument; } catch (e) {}
    if (!book && !front) {
        alert("Open a document or a book first.");
        return;
    }
    if (book && front) {
        var ask = new Window("dialog", "Count Words");
        ask.alignChildren = "left";
        var inFront = ask.add("radiobutton", undefined, "The front document: " + front.name);
        var inBook = ask.add("radiobutton", undefined, "Every document of the book " + book.name + " (" + book.bookContents.length + ")");
        inFront.value = true;
        var row = ask.add("group");
        row.alignment = "right";
        row.add("button", undefined, "OK", { name: "ok" });
        row.add("button", undefined, "Cancel", { name: "cancel" });
        if (ask.show() != 1)
            return;
        useBook = inBook.value;
    } else {
        useBook = (book != null);
    }
    if (!useBook) {
        alert(front.name + "\r" + say(front.kesTextCounts), "Count Words");
        return;
    }

    // 2. A book: each document counted - an open one as it stands, a closed one opened without a window and its dialogs (missing
    //  fonts, links), counted and closed unchanged - and the whole
    var level = app.scriptPreferences.userInteractionLevel, total = [], each = [], skipped = [], i, j;
    for (i = 0; i < 16; i++)
        total.push(0);
    for (i = 0; i < book.bookContents.length; i++) {
        var item = book.bookContents[i], open = null, doc = null, counts = null;
        if (item.status == BookContentStatus.MISSING_DOCUMENT) {
            skipped.push(item.name + " (missing)");
            continue;
        }
        for (j = 0; j < app.documents.length; j++)
            try { if (app.documents[j].fullName.fsName == item.fullName.fsName) open = app.documents[j]; } catch (e) {}
        try {
            if (open) {
                counts = open.kesTextCounts;
            } else {
                app.scriptPreferences.userInteractionLevel = UserInteractionLevels.NEVER_INTERACT;
                try { doc = app.open(item.fullName, false); } finally { app.scriptPreferences.userInteractionLevel = level; }
                counts = doc.kesTextCounts;
            }
        } catch (e) {
            skipped.push(item.name + " (" + e.message + ")");
        } finally {
            if (doc)
                doc.close(SaveOptions.NO);
        }
        if (counts) {
            for (j = 0; j < 16; j++)
                total[j] += counts[j];
            each.push(item.name + ": " + n(all(counts, W)) + " words");
        }
    }
    alert(book.name + " - " + each.length + " document(s)\r" + say(total) + "\r\r" + each.slice(0, 30).join("\r") +
          (each.length > 30 ? "\r..." : "") + (skipped.length ? "\r\rNot counted: " + skipped.join(", ") : ""), "Count Words");
})();
```

</details>

### default-composer.jsx

Have the front document compose with the Adobe Japanese Paragraph Composer wherever its text sets no composer of its own, as Preferences > Advanced Type > Default Composer does for new documents - its root style and text defaults, which...

Shows: `kesDefaultComposer`

<details><summary>Code</summary>

```javascript
// Have the front document compose with the Adobe Japanese Paragraph Composer wherever its text sets no composer of its own, as
// Preferences > Advanced Type > Default Composer does for new documents - its root style and text defaults, which a script setting
// [Basic Paragraph]'s composer leaves as they were. Says what it was, and the application's default that new documents start from.
// needs: Kohaku InDesign MCP, a document in front

var doc = app.activeDocument, was = doc.kesDefaultComposer;
doc.kesDefaultComposer = "$ID/HL Composer J";      // the composer's key, the same in every language (its name works too)
alert("This document's default composer: " + was + " -> " + doc.kesDefaultComposer +
      "\rNew documents start from: " + app.kesDefaultComposer);
```

</details>

### delete-unused-paragraph-styles.jsx

Delete the paragraph styles no text uses - in the front document, or in every document of the open book at once (UserVoice 39059389: "delete all unused paragraph styles in one fell swoop ...

Shows: `kesUseCount`, `kesCaptionPreferences`, `kesCaptionParagraphStyleID`

<details><summary>Code</summary>

```javascript
// Delete the paragraph styles no text uses - in the front document, or in every document of the open book at once (UserVoice
// 39059389: "delete all unused paragraph styles in one fell swoop ... instead of a file by file case"; in a book, a style used in
// any of its documents is kept in all of them). kesUseCount counts a style's paragraphs in all of a document's text in one pass:
// stories in no frame, overset text, table cells, footnotes, notes, hidden conditional text. A style no paragraph has is kept all
// the same when something kept names it - a kept style's Based On or Next Style, an object, cell or TOC style, Footnote or
// Endnote Options (an endnotes title's style too), a running header variable, the text defaults, an XML import or export map,
// Caption Setup (which the DOM does not show: kesCaptionPreferences) - and the dialog says which. The styles found are listed
// to choose from before anything goes. An open document's styles go in one undo step; a book's documents that are closed are
// opened without a window, changed, saved and closed again - that cannot be undone, and the dialog says so first; one that
// cannot be saved is left as it was, and said.
// needs: Kohaku InDesign MCP, a document or a book open

(function () {
    var SEP = "\u0001";                       // between a style's groups and its name, inside this script
    var has = function (o, key) { return Object.prototype.hasOwnProperty.call(o, key); };
    var show = function (key) { return key.split(SEP).join(" / "); };
    var keyOf = function (style) {           // the style's name with its groups': the same style in each of a book's documents
        var key = style.name;
        for (var p = style.parent; p && p.constructor.name == "ParagraphStyleGroup"; p = p.parent)
            key = p.name + SEP + key;
        return key;
    };
    var isStyle = function (o) { return o != null && typeof o == "object" && o.constructor.name == "ParagraphStyle"; };

    // What one document holds: each paragraph style it could lose, with its paragraphs, Based On and Next Style - and what else
    // in it names a paragraph style.
    var survey = function (doc) {
        var none = doc.paragraphStyles[0], basic = doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle");
        var all = doc.allParagraphStyles, styles = {}, named = [], collected = [], i, j, key;
        var name = function (style, why) { if (isStyle(style)) named.push([keyOf(style), why]); };
        for (i = 0; i < all.length; i++) {
            var s = all[i];
            if (s.id == none.id || s.id == basic.id)
                continue;                     // [No Paragraph Style] and [Basic Paragraph] cannot be deleted
            styles[keyOf(s)] = { count: s.kesUseCount, basedOn: isStyle(s.basedOn) ? keyOf(s.basedOn) : "",
                                 next: isStyle(s.nextStyle) ? keyOf(s.nextStyle) : "" };
        }
        try { name(doc.textDefaults.appliedParagraphStyle, "the text defaults"); } catch (e) {}
        try { name(doc.footnoteOptions.footnoteTextStyle, "Footnote Options"); } catch (e) {}
        try { name(doc.endnoteOptions.endnoteTextStyle, "Endnote Options"); } catch (e) {}
        try { name(doc.endnoteOptions.endnoteTitleStyle, "Endnote Options (the title)"); } catch (e) {}
        // Caption Setup's paragraph style - Caption Setup is not in the DOM; Kohaku InDesign MCP reads it, the style by its id
        try {
            var captionStyle = doc.kesCaptionPreferences.kesCaptionParagraphStyleID;
            for (i = 0; i < all.length; i++)
                if (all[i].id == captionStyle) name(all[i], "Caption Setup");
        } catch (e) {}
        var objects = doc.allObjectStyles;
        for (i = 0; i < objects.length; i++)
            try { if (objects[i].enableParagraphStyle) name(objects[i].appliedParagraphStyle, "object style " + objects[i].name); } catch (e) {}
        var cells = doc.allCellStyles;
        for (i = 0; i < cells.length; i++)
            try { name(cells[i].appliedParagraphStyle, "cell style " + cells[i].name); } catch (e) {}
        for (i = 0; i < doc.tocStyles.length; i++) {
            var toc = doc.tocStyles[i], entries = toc.tocStyleEntries;
            try { name(toc.titleStyle, "TOC style " + toc.name); } catch (e) {}
            for (j = 0; j < entries.length; j++) {
                try { name(entries[j].formatStyle, "TOC style " + toc.name); } catch (e) {}
                collected.push([entries[j].name, "TOC style " + toc.name]);     // the style an entry collects, by its name
            }
        }
        for (i = 0; i < doc.textVariables.length; i++)
            try {
                var v = doc.textVariables[i];
                if (v.variableType == VariableTypes.MATCH_PARAGRAPH_STYLE_TYPE)
                    name(v.variableOptions.appliedParagraphStyle, "text variable " + v.name);
            } catch (e) {}
        for (i = 0; i < doc.xmlImportMaps.length; i++)
            try { name(doc.xmlImportMaps[i].mappedStyle, "an XML import map"); } catch (e) {}
        for (i = 0; i < doc.xmlExportMaps.length; i++)
            try { name(doc.xmlExportMaps[i].mappedStyle, "an XML export map"); } catch (e) {}
        // A TOC entry gives its style's name ("Group:Style" for one in a group): every style answering to it is named.
        for (key in styles)
            for (j = 0; j < collected.length; j++)
                if (collected[j][0] == key.split(SEP).join(":") || collected[j][0] == key.split(SEP).pop())
                    named.push([key, collected[j][1]]);
        return { styles: styles, named: named };
    };

    // Which styles stay: one text uses in any of the documents, one something names, and a kept style's Based On and Next Style.
    var decide = function (surveys) {
        var why = {}, used = {}, d, i, key, s, more, unused = [], kept = [], seen = {};
        for (d = 0; d < surveys.length; d++)
            for (key in surveys[d].styles)
                if (surveys[d].styles[key].count > 0)
                    used[key] = (has(used, key) ? used[key] : 0) + surveys[d].styles[key].count;
        for (key in used)
            why[key] = "";                    // used by text: not listed
        for (d = 0; d < surveys.length; d++)
            for (i = 0; i < surveys[d].named.length; i++)
                if (!has(why, surveys[d].named[i][0]))
                    why[surveys[d].named[i][0]] = "named by " + surveys[d].named[i][1];
        do {
            more = false;
            for (d = 0; d < surveys.length; d++)
                for (key in surveys[d].styles)
                    if (has(why, key)) {
                        s = surveys[d].styles[key];
                        if (s.basedOn != "" && !has(why, s.basedOn)) { why[s.basedOn] = "Based On of " + show(key); more = true; }
                        if (s.next != "" && !has(why, s.next)) { why[s.next] = "Next Style of " + show(key); more = true; }
                    }
        } while (more);
        for (d = 0; d < surveys.length; d++)
            for (key in surveys[d].styles)
                if (!has(seen, key)) {
                    seen[key] = true;
                    if (!has(why, key))
                        unused.push(key);
                    else if (why[key] != "")
                        kept.push(show(key) + "   (" + why[key] + ")");
                }
        unused.sort();
        kept.sort();
        return { unused: unused, kept: kept };
    };

    // Deletes the styles of keys a document has, noting each in gone. [Basic Paragraph] takes their place - in nothing, as no
    // text has them. Returns how many went from this document.
    var removeFrom = function (doc, keys, gone) {
        var basic = doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle"), all = doc.allParagraphStyles, byKey = {}, n = 0, i;
        for (i = 0; i < all.length; i++)
            byKey[keyOf(all[i])] = all[i];
        for (i = 0; i < keys.length; i++)
            if (has(byKey, keys[i]))
                try { byKey[keys[i]].remove(basic); gone[keys[i]] = true; n++; } catch (e) {}
        return n;
    };

    // A closed document of the book, opened without a window and without its dialogs (missing fonts, links).
    var level = app.scriptPreferences.userInteractionLevel;
    var openQuietly = function (file) {
        app.scriptPreferences.userInteractionLevel = UserInteractionLevels.NEVER_INTERACT;
        try { return app.open(file, false); } finally { app.scriptPreferences.userInteractionLevel = level; }
    };

    // 1. Where: the front document, or every document of the front book (asked when both are open).
    var book = app.books.length ? app.activeBook : null, front = null, useBook = false, i, j;
    try { if (app.documents.length) front = app.activeDocument; } catch (e) {}
    if (!book && !front) {
        alert("Open a document or a book first.");
        return;
    }
    if (book && front) {
        var ask = new Window("dialog", "Delete Unused Paragraph Styles");
        ask.alignChildren = "left";
        var inFront = ask.add("radiobutton", undefined, "In the front document: " + front.name);
        var inBook = ask.add("radiobutton", undefined, "In every document of the book " + book.name + " (" + book.bookContents.length + ")");
        inFront.value = true;
        var row = ask.add("group");
        row.alignment = "right";
        row.add("button", undefined, "OK", { name: "ok" });
        row.add("button", undefined, "Cancel", { name: "cancel" });
        if (ask.show() != 1)
            return;
        useBook = inBook.value;
    } else {
        useBook = (book != null);
    }

    var targets = [], skipped = [], closed = 0;
    if (useBook) {
        for (i = 0; i < book.bookContents.length; i++) {
            var c = book.bookContents[i], open = null;
            if (c.status == BookContentStatus.MISSING_DOCUMENT || c.status == BookContentStatus.DOCUMENT_IN_USE) {
                skipped.push(c.name + (c.status == BookContentStatus.MISSING_DOCUMENT ? " (missing)" : " (in use)"));
                continue;
            }
            for (j = 0; j < app.documents.length; j++)
                try { if (app.documents[j].fullName.fsName == c.fullName.fsName) open = app.documents[j]; } catch (e) {}
            targets.push({ doc: open, file: c.fullName, name: c.name });
            if (!open)
                closed++;
        }
    } else {
        targets.push({ doc: front, file: null, name: front.name });
    }
    var where = useBook ? "the book " + book.name : front.name;

    // 2. What no text uses (a closed document is opened, read and closed again unchanged).
    var surveys = [];
    for (i = 0; i < targets.length; i++) {
        if (targets[i].doc) {
            surveys.push(survey(targets[i].doc));
        } else {
            var reading = openQuietly(targets[i].file);
            try { surveys.push(survey(reading)); } finally { reading.close(SaveOptions.NO); }
        }
    }
    var found = decide(surveys);
    if (found.unused.length == 0) {
        alert("Every paragraph style of " + where + " is used." + (found.kept.length ? "\r\rKept, though no text uses them:\r" + found.kept.join("\r") : ""));
        return;
    }

    // 3. Which to delete: all of them, unless the person says otherwise.
    var w = new Window("dialog", "Delete Unused Paragraph Styles");
    w.alignChildren = "fill";
    w.add("statictext", undefined, "No text in " + where + " uses these " + found.unused.length + " paragraph style(s). The selected ones are deleted:");
    var shown = [];
    for (i = 0; i < found.unused.length; i++)
        shown.push(show(found.unused[i]));
    var list = w.add("listbox", undefined, shown, { multiselect: true });
    list.preferredSize = [520, 220];
    for (i = 0; i < list.items.length; i++)
        list.items[i].selected = true;
    if (found.kept.length) {
        w.add("statictext", undefined, "Kept, though no text uses them:");
        w.add("listbox", undefined, found.kept).preferredSize = [520, 110];
    }
    if (closed)
        w.add("statictext", undefined, closed + " closed document(s) of the book will be opened, changed, saved and closed: that cannot be undone.");
    var buttons = w.add("group");
    buttons.alignment = "right";
    buttons.add("button", undefined, "Delete", { name: "ok" });
    buttons.add("button", undefined, "Cancel", { name: "cancel" });
    if (w.show() != 1)
        return;
    var chosen = [];
    for (i = 0; i < list.items.length; i++)
        if (list.items[i].selected)
            chosen.push(found.unused[i]);
    if (chosen.length == 0)
        return;

    // 4. Delete: an open document in one undo step; a closed one opened, changed, saved and closed.
    var gone = {}, styles = 0, changed = 0, key;
    for (i = 0; i < targets.length; i++) {
        var t = targets[i], n = 0;
        if (t.doc) {
            app.doScript(function () { n = removeFrom(t.doc, chosen, gone); },
                         ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Delete Unused Paragraph Styles");
        } else {
            // One that cannot be opened or saved (read-only, say) is left as it was and said - the rest still go on.
            var doc = null, here = {};
            try {
                doc = openQuietly(t.file);
                if (doc.converted) {
                    skipped.push(t.name + " (made by an older InDesign: open and save it first)");
                } else if ((n = removeFrom(doc, chosen, here)) > 0) {
                    doc.save();
                    for (key in here)
                        gone[key] = true;
                }
            } catch (e) {
                n = 0;
                skipped.push(t.name + " (" + e.message + ")");
            } finally {
                if (doc)
                    doc.close(SaveOptions.NO);
            }
        }
        if (n)
            changed++;
    }
    for (key in gone)
        styles++;                             // a style deleted from several of a book's documents is one style
    alert(styles + " paragraph style(s) deleted" + (useBook ? " from " + changed + " document(s)" : "") + "." +
          (skipped.length ? "\rLeft as they were: " + skipped.join(", ") : ""));
})();
```

</details>

### demo-ascii-art.jsx

A demo that moves: a picture typed in characters - ASCII art that follows its picture.

Shows: `kesTypeEach`, `kesInk`, `kesMissingGlyphs`, `kesShowNow`, `kesRecordWebP`, `kesRecordEnd`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a picture typed in characters - ASCII art that follows its picture. At the top of the page stands a
// small picture, drawn here with a few shapes: a ball over a floor. Below it lies ordinary text, a grid of characters, and
// every character is typed over with one as dense as the picture is dark at that place (text.kesTypeEach, its formula
// "pick = dark"). Which character is denser than which is measured, not guessed: the characters are set in the face, and
// the ink each puts on its place is read (text.kesInk). Then the ball bounces across, and the text is typed again for
// every picture; at the end the same picture is typed with other characters - capitals and figures, then the letters of
// one word. With RECORD true the whole of it is written as a moving picture as well, an animated WebP on the desktop.
// It asks for nothing a language version lacks: the characters are ASCII, the face a fixed-width one every Windows has.
// A script alone cannot read how dark a picture is at a place (the DOM has no pixel), nor how much ink a character puts
// down.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 92, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("ASCII Art Demo", "A Picture Typed in Characters",
    "The small picture is shapes. The text below it is ordinary text: every character is typed over with one as dense as the picture is dark there - story.kesTypeEach(characters, \"pick = dark\", picture) - and typed again whenever the picture changes.");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The grid: COLUMNS characters on each of ROWS lines, every character in a cell CELL wide and SIZE high.
var COLUMNS = 78, ROWS = 46, SIZE = 10, CELL = 6;
// How many pictures the ball's way across takes.
var FRAMES = 36;
// The characters each part is typed with - any that the face has; they are put in order by their ink below.
var SIGNS = ".,:;-=+*#%@&$", CAPITALS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789", WORD = "InDesign";
// true: what the demo shows is also written as a moving picture - an animated WebP on the desktop, which any browser
// plays (page.kesRecordWebP: from there on every app.kesShowNow is one of its pictures; app.kesRecordEnd writes it).
var RECORD = false;

// A fixed-width face (the first there is): every character as wide as the next, so the lines stand as a grid.
function face(names) {
    for (var i = 0; i < names.length; i++) {
        var font = app.fonts.itemByName(names[i]);
        try { if (font.isValid && font.status == FontStatus.INSTALLED) return font; } catch (e) {}
    }
    return null;
}
var font = face(["Consolas\tBold", "Courier New\tBold", "Courier New\tRegular", "Courier\tRegular", "Letter Gothic Std\tBold"]);
// A story set as a grid: one size, lines as far apart as the size, nothing moved between the characters.
// ("$ID/None" is the name every language of InDesign takes - "None" is refused by a Japanese one)
function look(story, size) {
    if (font != null) story.appliedFont = font;
    story.pointSize = size;
    story.leading = size;
    story.justification = Justification.LEFT_ALIGN;
    try { story.kerningMethod = "$ID/None"; } catch (e) {}
    try { story.ligatures = false; } catch (e) {}
    try { story.hyphenation = false; } catch (e) {}
}

// The picture: a sky that lightens toward the floor, a floor that darkens toward the front, a ball lit from the upper
// left, and its shadow - plain shapes, grouped. Its box is as the grid's is, at half the size.
function grey(level) { return doc.colors.add({ name: "Grey " + level, space: ColorSpace.RGB, colorValue: [level, level, level] }); }
function blend(name, type, from, to) {
    var g = doc.gradients.add({ name: name, type: type });
    g.gradientStops[0].stopColor = from;
    g.gradientStops[1].stopColor = to;
    return g;
}
var white = grey(255), black = grey(0);
var W = COLUMNS * CELL / 2, H = ROWS * SIZE / 2, L = (595 - W) / 2, T = 98, FLOOR = T + H * 0.72;
// (where a blend begins, how long it is and which way it runs are said for each: left as they come, a new shape's blend
//  showed as one flat colour)
function downward(item, top, length) {
    item.gradientFillStart = [L + W / 2, top];
    item.gradientFillLength = length;
    item.gradientFillAngle = -90;
}
var sky = p.rectangles.add({ geometricBounds: [T, L, FLOOR, L + W], fillColor: blend("Sky", GradientType.LINEAR, grey(170), white), strokeColor: "None" });
downward(sky, T, FLOOR - T);
var floor = p.rectangles.add({ geometricBounds: [FLOOR, L, T + H, L + W], fillColor: blend("Floor", GradientType.LINEAR, grey(235), grey(110)), strokeColor: "None" });
downward(floor, FLOOR, T + H - FLOOR);
var BALL = H * 0.42;
var shadow = p.ovals.add({ geometricBounds: [FLOOR + 14, L + 8, FLOOR + 30, L + 8 + BALL], fillColor: grey(70), strokeColor: "None" });
var ball = p.ovals.add({ geometricBounds: [FLOOR + 22 - BALL, L + 8, FLOOR + 22, L + 8 + BALL], fillColor: blend("Ball", GradientType.RADIAL, white, black), strokeColor: "None" });
ball.gradientFillStart = [L + 8 + BALL * 0.36, FLOOR + 22 - BALL * 0.66];
ball.gradientFillLength = BALL * 0.74;
var picture = p.groups.add([sky, floor, shadow, ball]);

// The text: ROWS lines of COLUMNS full stops, each line a paragraph of its own. The tracking makes up what the face's own
// width leaves of a cell (read back from the first two characters), so the grid is the same whatever the face.
var line = "";
for (var c = 0; c < COLUMNS; c++) line += ".";
var lines = [];
for (var r = 0; r < ROWS; r++) lines.push(line);
var said = p.textFrames.add({ geometricBounds: [T + H + 4, 63, T + H + 18, 532], contents: " " });
said.parentStory.pointSize = 8;
var frame = p.textFrames.add({ geometricBounds: [T + H + 22, (595 - COLUMNS * CELL) / 2, T + H + 26 + ROWS * SIZE, (595 + COLUMNS * CELL) / 2 + CELL], contents: lines.join("\r") });
var story = frame.parentStory;
look(story, SIZE);
var wide = story.characters[1].horizontalOffset - story.characters[0].horizontalOffset;
story.tracking = Math.round((CELL - wide) / SIZE * 1000);

// The characters put in order from the thinnest to the densest, as measured: set beside the page in the face, the ink each
// puts on its place read, and those the face lacks left out. A space - no ink at all - goes first: the paper's white.
function byInk(characters) {
    var scratch = p.textFrames.add({ geometricBounds: [0, -760, 40, -40], contents: characters, fillColor: "None", strokeColor: "None" });
    var s = scratch.parentStory;
    look(s, 24);
    var ink = s.kesInk, lacking = {}, gone = [], found = [], had = {}, order = " ", i;
    try { gone = s.kesMissingGlyphs; } catch (e) { gone = []; }
    for (i = 0; i < gone.length; i++) lacking[gone[i].index] = true;
    for (i = 0; i < characters.length; i++)
        if (!lacking[i] && ink[i] > 0 && !had["c" + characters.charAt(i)]) {      // (each character once: a word may hold one twice)
            had["c" + characters.charAt(i)] = true;
            found.push([ink[i], characters.charAt(i)]);
        }
    scratch.remove();
    found.sort(function (a, b) { return a[0] - b[0]; });
    for (i = 0; i < found.length; i++) order += found[i][1];
    return order;
}
// The picture typed with the characters given: the picture's box is taken as lying over the box round the text (the last
// argument), wherever the picture stands.
function type(order, with_) {
    // (the story's contents, not the frame's: a frame's are only what shows in it)
    said.parentStory.contents = with_ + ", the thinnest first, as text.kesInk measures them:  " + order.substr(1);
    story.kesTypeEach(order, "pick = dark", picture, true);
}

// The picture as it stands; then the ball's way across - up and down three times, its shadow smaller the higher it is -
// typed again for each picture; then the same picture in other characters.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode, written = "";
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    // (the last argument is the part of the page that is recorded - [y1, x1, y2, x2] as geometricBounds is written: the
    //  picture and the text under it, without the heading. Left out, the whole page is recorded.)
    if (RECORD) p.kesRecordWebP(new File(Folder.desktop + "/kes-ascii-art.webp"), { exportResolution: 96 }, 80, false, 0, [T - 8, 55, T + H + 34 + ROWS * SIZE, 540]);
    app.kesShowNow(600);
    var signs = byInk(SIGNS);
    type(signs, "Signs");
    app.kesShowNow(700);
    var way = W - 16 - BALL, high = FLOOR + 22 - BALL - T - 6, wasX = 0, wasY = 0, wasS = 1;
    for (var k = 1; k <= FRAMES; k++) {
        var u = k / FRAMES, x = way * u, y = -high * Math.abs(Math.sin(3 * Math.PI * u)), s = 1 - 0.55 * (-y / high);
        ball.move(undefined, [x - wasX, y - wasY]);
        shadow.move(undefined, [x - wasX, 0]);
        shadow.resize(CoordinateSpaces.PASTEBOARD_COORDINATES, AnchorPoint.CENTER_ANCHOR, ResizeMethods.MULTIPLYING_CURRENT_DIMENSIONS_BY, [s / wasS, s / wasS]);
        wasX = x; wasY = y; wasS = s;
        story.kesTypeEach(signs, "pick = dark", picture, true);
        // (a recorded picture is shown for as long as kesShowNow is given: on the screen the typing itself takes the time)
        if (RECORD) app.kesShowNow(70); else app.kesShowNow();
    }
    app.kesShowNow(700);
    type(byInk(CAPITALS), "Capitals and figures");
    app.kesShowNow(1100);
    type(byInk(WORD), "The letters of one word");
    app.kesShowNow(1100);
    type(signs, "Signs");
    app.kesShowNow(600);
    if (RECORD) written = "Written:\r" + app.kesRecordEnd().fsName + "\r\rDrop it on a browser to see it move.";
} catch (e) {
    if (!RECORD) throw e;
    written = e.message;        // (what stopped the recording, in words)
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
if (written != "") alert(written, "ASCII Art Demo");
```

</details>

### demo-can-label.jsx

A demo that moves: a label wrapped round a can.

Shows: `kesStyleEach`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a label wrapped round a can. The label is live text, flat at first; then every character is given the
// width and the rise it has seen round a cylinder - a formula of WHERE THE CHARACTER STANDS in the label
// (text.kesStyleEach's x and w): a letter round the side is narrower (width = 100*cos(a)), and the line of letters dips in
// front as a can's rim does seen from a little above (shift). The can bends the label more and more from flat, so the
// label is seen to wrap. The text stays text: it can still be edited. (The letters are not turned: seen so, a can's upright
// strokes stay upright - and InDesign widens the advance of a turned character, which would undo the narrowing.)
// A script alone has a character's width but not where the character stands, and would set each character by hand.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Can Label Demo", "A Label Round a Can",
    "The label is live text. Each character's width and rise come from where it stands in the label - text.kesStyleEach(\"a = (x - w/2)/radius; width = 100*cos(a); ...\") - so the flat label wraps round the can.");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The can: a body, a rim on top and a foot below - plain shapes.
var left = 150, right = 445, top = 190, bottom = 700, rim = 34;
var grey = doc.colors.add({ name: "Can", space: ColorSpace.RGB, colorValue: [205, 210, 216] });
var dark = doc.colors.add({ name: "Can Rim", space: ColorSpace.RGB, colorValue: [150, 156, 164] });
var band = doc.colors.add({ name: "Can Label", space: ColorSpace.RGB, colorValue: [250, 240, 205] });
p.ovals.add({ geometricBounds: [bottom - rim, left, bottom + rim, right], fillColor: grey, strokeColor: dark, strokeWeight: 1 });
p.rectangles.add({ geometricBounds: [top, left, bottom, right], fillColor: grey, strokeColor: "None" });
p.graphicLines.add({ strokeColor: dark, strokeWeight: 1 }).paths[0].entirePath = [[left, top], [left, bottom]];
p.graphicLines.add({ strokeColor: dark, strokeWeight: 1 }).paths[0].entirePath = [[right, top], [right, bottom]];
// The label's paper: a band round the can. Seen from a little above, a ring round a can is an ellipse whose front half
// is its lower half - so the band's lower edge is an ellipse's lower half below it, and its upper edge is cut by one
// in the can's own colour.
p.rectangles.add({ geometricBounds: [300, left, 610, right], fillColor: band, strokeColor: "None" });
p.ovals.add({ geometricBounds: [610 - rim, left, 610 + rim, right], fillColor: band, strokeColor: "None" });
p.ovals.add({ geometricBounds: [300 - rim, left, 300 + rim, right], fillColor: grey, strokeColor: "None" });
p.ovals.add({ geometricBounds: [top - rim, left, top + rim, right], fillColor: grey, strokeColor: dark, strokeWeight: 1 });

// The label's text: its lines centred, wider than the can so that the wrapped label reaches round the sides.
var label = p.textFrames.add({ geometricBounds: [330, left - 90, 600, right + 90],
    contents: "KOHAKU\rFINEST TOMATO SOUP\rSLOW COOKED IN SMALL BATCHES\rNET WT 400 g" });
var story = label.parentStory;
story.justification = Justification.CENTER_ALIGN;
story.pointSize = 20;
story.paragraphs[0].pointSize = 74;
story.paragraphs[1].pointSize = 30;
story.paragraphs[3].pointSize = 16;
story.paragraphs.everyItem().spaceAfter = 10;
label.textFramePreferences.verticalJustification = VerticalJustification.CENTER_ALIGN;

// The formula. a: the angle round the can at the character's place - 0 in front - which is how far the character stands
// from the label's middle, over the can's radius (x and w: where it stands in the label and how wide the label is, as
// the rulers measure). Seen from the front a character at angle a is cos(a) as wide, and the ring it stands on lifts it by
// RIM*(1 - cos(a)). The label is laid flat before every picture: x and w are where the characters stand NOW.
var radius = (right - left) / 2;
var formula = "a = (x - w/2)*BEND; width = 100*cos(a); shift = RIM*(1 - cos(a))";
function flat() { story.horizontalScale = 100; story.baselineShift = 0; }
// bend: 0 the flat label, 1 the label round this can (1 / radius is how much a can of that radius bends it).
function wrap(bend) {
    flat();
    story.kesStyleEach(formula.replace(/BEND/g, (bend / radius).toFixed(6)).replace(/RIM/g, (rim * bend).toFixed(3)));
}

// 36 pictures: the label bends from flat to the can's own roundness, easing out. (A picture takes its time - the label laid
// flat, composed and bent again - so no wait is asked between them.) Preview while it runs.
var mode = win.screenMode, frames = 36, redraw = app.scriptPreferences.enableRedraw;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    app.kesShowNow(600);
    // Only kesShowNow draws from here on: left to itself InDesign draws the window after a step while the page is in view,
    // so the label laid flat between two pictures showed, and the bending twitched.
    app.scriptPreferences.enableRedraw = false;
    for (var k = 1; k <= frames; k++) {
        var t = k / frames;
        wrap(1 - (1 - t) * (1 - t));
        app.kesShowNow();
    }
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-clipboard.jsx

A demo: a new document with a price list in a table, put on the clipboard as text a spreadsheet takes - one row a line, the cells parted by tabs (kesClipboardText: an ExtendScript script can copy a selection and nothing else) - and what...

Shows: `kesClipboardText`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo: a new document with a price list in a table, put on the clipboard as text a spreadsheet takes - one row a line, the
// cells parted by tabs (kesClipboardText: an ExtendScript script can copy a selection and nothing else) - and what the clipboard
// holds then written on the page, read back from it. Paste it into a spreadsheet or a mail. Nothing goes beyond this computer.
// Note: it replaces what the clipboard held, as a copy does.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 140, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 10;
    head.parentStory.paragraphs[0].pointSize = 20;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Clipboard Demo", "A Table onto the Clipboard",
    "The price list below has been put on the clipboard as text a spreadsheet takes - one row a line, the cells parted by tabs. " +
    "Paste it into a spreadsheet or a mail now. What the clipboard holds is written underneath, read back from it. A script can " +
    "copy a selection and nothing else; kesClipboardText writes text. Nothing goes beyond this computer.");
var p = doc.pages[0];
var rows = [["Item", "Price", "In stock"], ["Apple", "1.20", "34"], ["Banana", "0.80", "120"], ["Cherry", "4.50", "12"], ["Lemon", "0.60", "48"]];
var table = p.textFrames.add({ geometricBounds: [160, 36, 300, 400] }).insertionPoints[0].tables.add({ headerRowCount: 1, bodyRowCount: rows.length - 1, columnCount: 3 });
for (var r = 0; r < rows.length; r++)
    for (var c = 0; c < 3; c++) {
        table.rows[r].cells[c].contents = rows[r][c];
        table.rows[r].cells[c].texts[0].pointSize = 12;
    }
var lines = [];
for (r = 0; r < table.rows.length; r++) {
    var cells = [];
    for (c = 0; c < table.columns.length; c++)
        cells.push(String(table.rows[r].cells[c].contents));
    lines.push(cells.join("\t"));
}
app.kesClipboardText = lines.join("\r\n");
var back = p.textFrames.add({ geometricBounds: [330, 36, 520, 559], contents: "On the clipboard now:\r" + app.kesClipboardText.split("\r\n").join("\r") });
back.parentStory.pointSize = 12;
back.parentStory.paragraphs[0].pointSize = 14;
doc.layoutWindows[0].zoom(ZoomOptions.FIT_PAGE);
```

</details>

### demo-digital-rain.jsx

A demo that moves: rain of green characters - or of the colour set below - down a dark page.

Shows: `kesStyleEach`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: rain of green characters - or of the colour set below - down a dark page. The page holds ordinary horizontal text, a grid of
// characters - ROWS lines of COLUMNS characters each; every character is given its colour by a formula of WHERE IT STANDS -
// which column (text.kesStyleEach's col: its number in its line) and how far down (line): each column has a drop of its
// own speed, the character at the drop is white, those above it turn green and are darker the further behind (how quickly
// is set below: TAIL, WHITE, CURVE), and the rest are
// as dark as the page. The time is the one number that changes from picture to picture (app.kesShowNow), and a character
// is changed for another as it runs.
// It asks for nothing a language version lacks: no vertical text, and where no Japanese face is installed the rain is of
// figures and capitals in a fixed-width face.
// A script alone would set every character's colour by hand, a swatch for every shade; here a dark stretch goes in one
// command and the shades are unnamed colours, each made once.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it.
var P = MeasurementUnits.POINTS;
var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
    viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                       strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
doc.kesName = demoName("Digital Rain Demo");      // named, not saved: document.name is read-only to a script
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The rain's colour: a hue, in degrees round the colour wheel - 125 green, 200 blue, 0 red, 45 gold, 290 purple.
var HUE = 125;
// How a drop's colour changes along its tail:
//  TAIL  - how many characters long the tail is;
//  WHITE - over how many characters the white of the drop turns into the rain's colour (1: the character behind the drop
//          is the full colour at once; 3: it is a pale colour, the next a fuller one, the third the colour itself);
//  CURVE - how the tail darkens: 1 evenly along it; 2 as a curve of the second degree - quickly behind the drop, then
//          slowly, a long dim tail; 0.5 the other way - bright for long, dark at the very end.
var TAIL = 16, WHITE = 3, CURVE = 2;

// The face, and the characters that fall: a Japanese sans serif face where one is installed - katakana and full-width
// figures, every one as wide as it is tall - and otherwise a fixed-width face, with figures and capitals. (LATIN_ONLY true
// tries the second on a machine that has the first.)
var LATIN_ONLY = false;
function face(names) {
    for (var i = 0; i < names.length; i++) {
        var font = app.fonts.itemByName(names[i]);
        try { if (font.isValid && font.status == FontStatus.INSTALLED) return font; } catch (e) {}
    }
    return null;
}
var font = LATIN_ONLY ? null : face(["Kozuka Gothic Pr6N\tR", "Yu Gothic\tRegular", "MS Gothic\tRegular"]);
var glyphs = "";
if (font != null) {
    // by their codes: U+30A2 on, the large kana, and U+FF10 to U+FF19
    for (var code = 0x30A2; code <= 0x30C2; code += 2) glyphs += String.fromCharCode(code);
    for (code = 0x30C4; code <= 0x30C8; code += 2) glyphs += String.fromCharCode(code);
    for (code = 0x30CA; code <= 0x30CE; code++) glyphs += String.fromCharCode(code);
    for (code = 0x30CF; code <= 0x30DB; code += 3) glyphs += String.fromCharCode(code);
    for (code = 0x30DE; code <= 0x30E2; code++) glyphs += String.fromCharCode(code);
    for (code = 0xFF10; code <= 0xFF19; code++) glyphs += String.fromCharCode(code);
} else {
    font = face(["Consolas\tBold", "Courier New\tBold", "Courier New\tRegular", "Courier\tRegular", "Letter Gothic Std\tBold"]);
    glyphs = "0123456789ABCDEFGHJKLMNPQRSTUVWXYZ+=<>#%";
}
function glyph() { return glyphs.charAt(Math.floor(Math.random() * glyphs.length)); }

// The dark page, and on it one frame of text: ROWS lines of COLUMNS characters, each line a paragraph of its own. Every
// character takes a cell CELL wide: the tracking makes up what the face's own width leaves of it (read back from the first
// two characters), so the columns stand straight whatever the face.
var COLUMNS = 16, ROWS = 26, SIZE = 26, CELL = 34;
p.rectangles.add({ geometricBounds: [0, 0, 842, 595], fillColor: "Black", strokeColor: "None" });
var rows = [];
for (var r = 0; r < ROWS; r++) {
    var s = "";
    for (var c = 0; c < COLUMNS; c++) s += glyph();
    rows.push(s);
}
var frame = p.textFrames.add({ geometricBounds: [20, 20, 822, 575], contents: rows.join("\r") });
var story = frame.parentStory;
if (font != null) story.appliedFont = font;
story.pointSize = SIZE;
story.leading = 30;
story.fillColor = "Black";
story.justification = Justification.LEFT_ALIGN;
// (no kerning between pairs: every character keeps the width the cell was measured for. "$ID/None" is the name every
//  language of InDesign takes - "None" is refused by a Japanese one)
try { story.kerningMethod = "$ID/None"; } catch (e) {}
try { story.ligatures = false; } catch (e) {}
var wide = story.characters[1].horizontalOffset - story.characters[0].horizontalOffset;
story.tracking = Math.round((CELL - wide) / SIZE * 1000);
frame.textFramePreferences.insetSpacing = [6, (555 - COLUMNS * CELL) / 2, 0, 0];

// The formula, for the time T: col is the character's column, line how far down the page its line is.
//  speed, start: each column's own, the same every time (rand of the column's number).
//  drop: where the column's drop is now - it falls past the foot by the tail's length, then begins again at the top.
//  behind: how far above the drop the character is; within the tail it is lit. The character at the drop itself is white
//  (no colour in it at all), and the colour comes in over the WHITE characters behind it; the brightness falls along the
//  tail by the curve - in ten steps, so a step is one colour, made once, and neighbours of one step go in one command.
var formula = "speed = 9 + 14*rand(col); start = (lines + TAIL)*rand(col + 0.5); drop = mod(start + speed*T, lines + TAIL); " +
              "behind = drop - line; lit = and(behind >= 0, behind < TAIL); " +
              "hue = HUE; sat = if(lit, 100*min(1, floor(behind)/WHITE), 100); bri = if(lit, 10*round(10*(1 - behind/TAIL)^CURVE), 0)";
formula = formula.replace(/TAIL/g, String(TAIL)).replace(/HUE/g, String(HUE)).replace(/WHITE/g, String(WHITE)).replace(/CURVE/g, String(CURVE));

// 110 pictures, and one character changed for another before each. A picture takes about a fifth of a second however
// little is asked: InDesign composes the text again whenever its characters are styled (measured: 100 ms for 839
// characters) - so the page holds few characters, large, and no wait is asked between the pictures. Preview while it runs.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode, frames = 110;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    for (var k = 0; k <= frames; k++) {
        // (a line is COLUMNS characters and the paragraph's end: the character at this number is never an end)
        story.characters[Math.floor(Math.random() * ROWS) * (COLUMNS + 1) + Math.floor(Math.random() * COLUMNS)].contents = glyph();
        story.kesStyleEach(formula.replace(/\bT\b/g, (k * 0.1).toFixed(3)));
        app.kesShowNow();
    }
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-draw-a-path.jsx

A demo that moves: a new document where a Spirograph's curve is drawn little by little, as a pen would draw it, and a line of text is set along a spiral as the spiral grows - on the page itself, in Preview, while the script runs.

Shows: `kesDrawPart`, `kesShowNow`, `kesShape`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a new document where a Spirograph's curve is drawn little by little, as a pen would draw it, and a
// line of text is set along a spiral as the spiral grows - on the page itself, in Preview, while the script runs.
// pageItem.kesDrawPart(0, part) leaves the part of a path up to a fraction of its length (the whole path is kept with the
// item, and (0, 1) puts it back); text on the path grows with it. app.kesShowNow(40) draws the window in the middle of the
// script and keeps the pace - 25 pictures a second - so a screen recording of it is a film of the drawing.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Draw a Path Demo", "A Path Drawn Little by Little",
    "The curve above is drawn as a pen would draw it - line.kesDrawPart(0, part), then app.kesShowNow(40) - and the text below is set along its spiral as the spiral grows.");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

var curve = p.graphicLines.add({ strokeColor: "Black", strokeWeight: 0.75 });
curve.geometricBounds = [110, 150, 410, 450];
curve.kesShape("spirograph", "a = 11; b = 4; d = 6");

var spiral = p.graphicLines.add({ strokeColor: "None" });
spiral.geometricBounds = [440, 150, 800, 510];
spiral.kesShape("spiral", "turns = 3");
var words = "Text on a path grows with its path: as the line is drawn, the words that fit on it are set one after another, round and round, out from the middle of the spiral. ";
spiral.textPaths.add({ contents: words + words });
spiral.textPaths[0].parentStory.pointSize = 12;

// Both at nothing, then grown together: 100 pictures, 40 ms each - four seconds. Preview while it runs, so no frame edges
// or guides are in the picture; the window's own mode comes back afterwards, whatever happens.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode, frames = 100;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    curve.kesDrawPart(0, 0);
    spiral.kesDrawPart(0, 0);
    app.kesShowNow();
    for (var k = 1; k <= frames; k++) {
        var part = k / frames;
        curve.kesDrawPart(0, part);
        spiral.kesDrawPart(0, part);
        app.kesShowNow(40);
    }
} finally {
    curve.kesDrawPart(0, 1);          // the whole paths, as they were made
    spiral.kesDrawPart(0, 1);
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-figures-into-words.jsx

A demo that moves: a dark page full of figures that keep changing, and words that come out of them.

Shows: `kesStyleEach`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a dark page full of figures that keep changing, and words that come out of them. Every character of
// the text is a figure at first - another one in every picture - and one after another the characters settle into the
// letters they were to be, line by line down the page, in no order within a line; the rows of figures between the lines of
// words go dark as the words above them settle. At the end only the words stand.
// The text is set again for every picture (story.contents), in a fixed-width face so that no line moves; the colours are
// a formula of each character's number and the time (text.kesStyleEach): a character flashes white as it settles.
// needs: Kohaku InDesign MCP

// The words - any will do, a line each (a line too long for the page at SIZE is cut); the size of the characters, in
// points; and the colour: a hue, in degrees round the colour wheel - 125 green, 200 blue, 45 gold.
var WORDS = ["Kohaku InDesign MCP", "words out of figures", "every character is a figure", "another in every picture",
             "then it settles into", "the letter it was to be"];
var SIZE = 24, HUE = 125;
// The face: a fixed-width one, so that no line moves as the characters change - the first of these that is installed, each
// named as app.fonts names it, the family and the style with a tab between. A Bold at the front gives heavier characters.
var FACES = ["Courier New\tRegular", "Consolas\tRegular", "Courier\tRegular", "MS Gothic\tRegular"];
// The figures a character is before it settles, and how many pictures the whole takes.
var FIGURES = "0123456789", PICTURES = 70;

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it.
var P = MeasurementUnits.POINTS;
var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
    viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                       strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
doc.kesName = demoName("Figures into Words Demo");      // named, not saved: document.name is read-only to a script
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The dark page and the frame, in the fixed-width face: every figure and every letter as wide as another, so no line
// moves as they change. How wide one character is at SIZE is read back from the first two, and that says how many go to
// a line (COLS).
var WIDTH = 535, LINES = 2 * WORDS.length + 1;
p.rectangles.add({ geometricBounds: [0, 0, 842, 595], fillColor: "Black", strokeColor: "None" });
var frame = p.textFrames.add({ geometricBounds: [40, 30, 802, 30 + WIDTH], contents: "00" });
var story = frame.parentStory;
for (var fi = 0; fi < FACES.length; fi++) {
    var font = app.fonts.itemByName(FACES[fi]);
    try { if (font.isValid && font.status == FontStatus.INSTALLED) { story.appliedFont = font; break; } } catch (e) {}
}
story.pointSize = SIZE;
story.leading = Math.min(2 * SIZE, Math.floor(740 / LINES));
// (left-aligned, the block set in the frame's middle by the inset: a centred line would move as its figures turn into
//  spaces - the spaces that end a line are not counted)
story.justification = Justification.LEFT_ALIGN;
story.fillColor = "Paper";
try { story.kerningMethod = "$ID/None"; } catch (e) {}
try { story.ligatures = false; } catch (e) {}
try { story.hyphenation = false; } catch (e) {}
var wide = story.characters[1].horizontalOffset - story.characters[0].horizontalOffset;
var COLS = Math.max(8, Math.floor(WIDTH / wide));
frame.textFramePreferences.insetSpacing = [0, Math.max(0, (WIDTH - COLS * wide) / 2), 0, 0];
frame.textFramePreferences.verticalJustification = VerticalJustification.CENTER_ALIGN;

// The lines: each line of words between two rows of figures; every line COLS characters long (the words in its middle), so
// the text is one block. A row of figures has gaps in it, and what a row is at the end is nothing but spaces.
var lines = [], isWords = [];
function row(n) {                           // figures with gaps: "#" a figure's place, " " a gap
    var s = "";
    for (var c = 0; c < COLS; c++) s += ((c * 7 + n * 3) % 5 == 0 || (c + n) % 9 == 0) ? " " : "#";
    return s;
}
function centred(words) {
    words = words.substr(0, COLS);
    var left = Math.floor((COLS - words.length) / 2), s = "";
    for (var c = 0; c < COLS; c++) s += (c >= left && c < left + words.length) ? words.charAt(c - left) : " ";
    return s;
}
for (var w = 0; w < WORDS.length; w++) {
    lines.push(row(2 * w)); isWords.push(false);
    lines.push(centred(WORDS[w])); isWords.push(true);
}
lines.push(row(2 * WORDS.length)); isWords.push(false);

// When each character settles, 0 to 1: its line's turn, and within the line a place of its own that is the same every
// time (the golden ratio's multiples) - the formula below works the same number out for the colour.
function settles(line, i) { return (line + 0.9 * ((i * 0.6180339887) % 1)) / LINES; }
function figure() { return FIGURES.charAt(Math.floor(Math.random() * FIGURES.length)); }
// The whole text at the time T: a settled character is what it is to be (a row's figure: a space), another a figure.
function textAt(T) {
    var out = [], i = 0;
    for (var l = 0; l < LINES; l++) {
        var s = "";
        for (var c = 0; c < COLS; c++, i++) {
            var is = lines[l].charAt(c);
            if (is == " ") s += " ";
            else if (T >= settles(l, i)) s += isWords[l] ? is : " ";
            else s += figure();
        }
        out.push(s);
        i++;                                // the mark that ends the line is a character too
    }
    return out.join("\r");
}

// The colours, for the time T: a character not yet settled is dim, a settled one bright - and white for a moment as it
// settles, for a picture or two (the same number the script settles it by: para is the line, i the character's number in
// the text).
var formula = "s = (para + 0.9*mod(i*0.6180339887, 1))/LINES; done = T >= s; flash = and(done, T < s + FLASH); " +
              "hue = HUE; sat = if(flash, 0, 100); bri = if(done, if(flash, 100, 85), 45)";
formula = formula.replace(/LINES/g, String(LINES)).replace(/HUE/g, String(HUE)).replace(/FLASH/g, (1.5 / PICTURES).toFixed(4));

// The pictures: the text set again, then its colours. Preview while it runs; the window's own mode comes back afterwards.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    for (var k = -6; k <= PICTURES + 4; k++) {
        var T = k / PICTURES;
        story.contents = textAt(T);
        story.kesStyleEach(formula.replace(/\bT\b/g, T.toFixed(4)));
        app.kesShowNow();
    }
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-font-metrics.jsx

A demo: big letters with a line drawn where the font says each of its measures stands - the baseline, the x-height, the cap height, how far its letters reach up (ascent) and down (descent) - and the em box round the first letter, each la...

Shows: `kesXHeight`, `kesCapHeight`, `kesAscent`, `kesDescent`, `kesEmBox`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo: big letters with a line drawn where the font says each of its measures stands - the baseline, the x-height, the cap
// height, how far its letters reach up (ascent) and down (descent) - and the em box round the first letter, each labelled with
// its value, read from the font itself (kesXHeight, kesCapHeight, kesAscent, kesDescent, kesEmBox - in ems, times the
// size). A script has no way to ask a font for these; the Glyphs panel and the Character panel do not show them either.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 140, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 10;
    head.parentStory.paragraphs[0].pointSize = 20;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var SIZE = 160;
var doc = demoDocument("Font Metrics Demo", "Font Metrics",
    "Each line stands where the font says its measure is, read from the font itself and multiplied by the size: the baseline, the " +
    "x-height, the cap height, how far its letters reach up (ascent) and down (descent); the dashed box round the H is the font's " +
    "em box. A script cannot ask a font for these, and no panel shows them.");
var p = doc.pages[0];
// A Latin font, when one of these is there; the document's own otherwise.
var names = ["Minion Pro\tRegular", "Myriad Pro\tRegular", "Times New Roman\tRegular", "Arial\tRegular"], latin = null;
for (var i = 0; i < names.length && latin == null; i++) {
    var f = app.fonts.itemByName(names[i]);
    if (f.isValid && f.status == FontStatus.INSTALLED) latin = f;
}
var text = p.textFrames.add({ geometricBounds: [300, 60, 560, 555], contents: "Hxgy" });
text.parentStory.pointSize = SIZE;
if (latin != null) text.parentStory.appliedFont = latin;
var first = text.parentStory.characters[0], font = first.appliedFont;
if (typeof font == "string") font = app.fonts.itemByName(font);
var base = first.baseline, x0 = first.horizontalOffset;
var colour = function (name, v) { return doc.colors.add({ name: name, model: ColorModel.PROCESS, space: ColorSpace.CMYK, colorValue: v }); };
var measures = [
    ["ascent", base - Math.abs(font.kesAscent) * SIZE, Math.abs(font.kesAscent), colour("Demo Orange", [0, 60, 100, 0])],
    ["cap height", base - font.kesCapHeight * SIZE, font.kesCapHeight, colour("Demo Green", [70, 0, 90, 0])],
    ["x-height", base - font.kesXHeight * SIZE, font.kesXHeight, colour("Demo Blue", [90, 40, 0, 0])],
    ["baseline", base, 0, "Black"],
    ["descent", base + Math.abs(font.kesDescent) * SIZE, Math.abs(font.kesDescent), colour("Demo Purple", [50, 90, 0, 0])]];
for (i = 0; i < measures.length; i++) {
    var m = measures[i], y = m[1];
    p.graphicLines.add({ strokeColor: m[3], strokeWeight: 1.5 }).paths[0].entirePath = [[40, y], [555, y]];
    var label = p.textFrames.add({ geometricBounds: [y - 16, 400, y - 2, 555],
        contents: m[0] + (m[2] ? "  " + Math.round(m[2] * 1000) / 1000 + " em = " + Math.round(m[2] * SIZE * 10) / 10 + " pt" : "") });
    label.parentStory.pointSize = 9;
    label.parentStory.fillColor = m[3];
}
var em = font.kesEmBox;                   // [left, top, right, bottom] from the baseline, y growing downward, in ems
var box = p.rectangles.add({ geometricBounds: [base + em[1] * SIZE, x0 + em[0] * SIZE, base + em[3] * SIZE, x0 + em[2] * SIZE],
    strokeColor: "Black", strokeWeight: 0.75, fillColor: "None" });
try { box.strokeType = "$ID/Dashed"; } catch (e) {}            // a stroke style of that name, when there is one
p.textFrames.add({ geometricBounds: [base + em[3] * SIZE + 4, x0 + em[0] * SIZE, base + em[3] * SIZE + 20, x0 + em[2] * SIZE + 100],
    contents: "em box  (" + font.name.replace("\t", " ") + ", " + SIZE + " pt)" }).parentStory.pointSize = 9;
doc.layoutWindows[0].zoom(ZoomOptions.FIT_PAGE);
```

</details>

### demo-formula-shapes.jsx

A demo: a new document with every named shape of Kohaku InDesign MCP on one page - a rose, a Spirograph's curve, a heart, a gear, a guilloche - each a path of a few Bezier points made from a formula (pageItem.kesShape), and under them th...

Shows: `kesShape`, `kesPlot`, `kesShapes`, `kesName`, `kesWorkOut`

<details><summary>Code</summary>

```javascript
// A demo: a new document with every named shape of Kohaku InDesign MCP on one page - a rose, a Spirograph's curve, a heart,
// a gear, a guilloche - each a path of a few Bezier points made from a formula (pageItem.kesShape), and under them three
// shapes from formulas written here (pageItem.kesPlot): a frame of text with a formula's outline among them. A script alone
// can work a formula out, but only into a polygon of thousands of corners; here the curve is followed with curves.
// app.kesShapes lists the shapes with their values and formulas: change a value - kesShape("rose", "n = 7") - or write
// your own formula.
// Page 2 is Riemann's zeta function, drawn by the same formulas: zeta along the critical line as a spiral that runs through 0
// at each zero, the level lines of |zeta(s)| closing in on the zeros, and Hardy's Z crossing its axis at them - zeta,
// zetare, zetaim and hardyz are functions of the formula language, and app.kesWorkOut works a few values out.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Formula Shapes Demo", "Shapes from Formulas",
    "Every named shape of app.kesShapes, each a path of a few points fitted to its formula - frame.kesShape(\"rose\", \"n = 7\") changes a value. " +
    "The three at the bottom are formulas written in the script: frame.kesPlot(\"r = ...\"). Page 2: zeta.");
var p = doc.pages[0];
var shapes = app.kesShapes;
// As many rows as the shapes need, in the room above the three formulas at the foot of the page (they and their notes take 182
// points of it): more shapes make the cells smaller, never the page longer.
var cols = 7, cell = 74, left = 36, top = 106;
var rows = Math.ceil(shapes.length / cols), rowHeight = Math.min(94, (842 - 36 - 182 - top) / rows);
var size = Math.min(56, rowHeight - 22);
for (var i = 0; i < shapes.length; i++) {
    var x = left + (i % cols) * cell, y = top + Math.floor(i / cols) * rowHeight;
    var f = p.rectangles.add({ geometricBounds: [y, x, y + size, x + size], strokeColor: "Black", strokeWeight: 0.35, fillColor: "None" });
    f.kesShape(shapes[i][0]);
    var label = p.textFrames.add({ geometricBounds: [y + size + 3, x - 9, y + size + 16, x + size + 9], contents: shapes[i][0] });
    label.parentStory.pointSize = 7;
    label.parentStory.justification = Justification.CENTER_ALIGN;
}

// Three formulas of the script's own. The first is a frame of text: any item keeps what it is and takes the outline.
var y0 = top + rows * rowHeight + 14;
var words = "A frame of text takes a formula's outline and is still a frame of text. ";
var t = p.textFrames.add({ geometricBounds: [y0, 36, y0 + 150, 196], contents: words + words + words + words + words + words });
t.parentStory.pointSize = 7;
t.parentStory.leading = 8.5;       // said, not left to the document's own: a Japanese InDesign's is wider, and the text ran over
t.parentStory.justification = Justification.CENTER_ALIGN;
t.kesPlot("r = 1 + 0.12*cos(8*t)");
var a = p.rectangles.add({ geometricBounds: [y0, 216, y0 + 150, 376], strokeColor: "Black", strokeWeight: 0.35, fillColor: "None" });
a.kesPlot("i = 0 .. 23 step 1; x = cos(t) + 0.45*cos(7*t + 2*pi*i/24); y = sin(t) + 0.45*sin(7*t + 2*pi*i/24)");
var b = p.rectangles.add({ geometricBounds: [y0, 396, y0 + 150, 556], strokeColor: "Black", strokeWeight: 0.35, fillColor: "None" });
b.kesPlot("t = 0 .. 12*pi; r = 1 + 0.5*noise(2*cos(t/6), 2*sin(t/6)) + 0.08*sin(40*t)");
var notes = ["r = 1 + 0.12*cos(8*t)  (a text frame)", "24 curves from one formula:  i = 0 .. 23 step 1", "noise() and a fast sine"];
for (i = 0; i < 3; i++) {
    var note = p.textFrames.add({ geometricBounds: [y0 + 154, 36 + i * 180, y0 + 168, 196 + i * 180], contents: notes[i] });
    note.parentStory.pointSize = 7;
    note.parentStory.justification = Justification.CENTER_ALIGN;
}
// ---- Page 2: Riemann's zeta function, by the formula language's zeta, zetare, zetaim and hardyz.
// A frame of text at [top, left, bottom, right], its first paragraph larger when a size is given for it.
function writeText(page, bounds, text, size, firstSize) {
    var f = page.textFrames.add({ geometricBounds: bounds, contents: text });
    f.parentStory.pointSize = size;
    f.parentStory.leading = size * 1.25;
    if (firstSize) {
        f.parentStory.paragraphs[0].pointSize = firstSize;
        f.parentStory.paragraphs[0].leading = firstSize * 1.25;
    }
    return f;
}
var p2 = doc.pages.add(LocationOptions.AT_END);
writeText(p2, [28, 36, 96, 559], "Riemann's Zeta Function\r" +
    "zeta(s) = 1 + 1/2^s + 1/3^s + ... - and for a complex s = sigma + i*t its two parts, zetare(sigma, t) and zetaim(sigma, t): " +
    "functions of the formula language like sin and cos, worked out in the plug-in itself and drawn by kesPlot with few Bezier points.", 9, 18);

// zeta along the critical line, Re(s) = 1/2, from t = 0 to 40 - and, as a second curve of the same formula, a small ring
// around 0, so that where the spiral runs through it is seen.
var spiral = p2.rectangles.add({ geometricBounds: [106, 36, 336, 266], strokeColor: "Black", strokeWeight: 0.5, fillColor: "None" });
spiral.kesPlot("i = 0 .. 1 step 1; x = (1 - i)*zetare(0.5, t) + i*0.08*cos(pi*t/20); y = (1 - i)*zetaim(0.5, t) + i*0.08*sin(pi*t/20); t = 0 .. 40");
var v = app.kesWorkOut("z2 = zeta(2); z3 = zeta(3); zm1 = zeta(-1); g5 = gamma(5)")[1];
writeText(p2, [112, 286, 336, 559],
    "x = zetare(0.5, t); y = zetaim(0.5, t); t = 0 .. 40\r" +
    "zeta(1/2 + i*t), the critical line. The small ring is 0: each time the spiral runs through it, t is a zero of zeta - " +
    "14.13, 21.02, 25.01, 30.42, 32.94, 37.59 here. Riemann's hypothesis (1859, still open) is that every zero off the " +
    "real line lies on this line.\r\r" +
    "Worked out by app.kesWorkOut:\r" +
    "zeta(2) = " + v[0].toFixed(10) + "   pi^2/6 = " + (Math.PI * Math.PI / 6).toFixed(10) + "\r" +
    "zeta(3) = " + v[1].toFixed(10) + "   (Apery's constant)\r" +
    "zeta(-1) = " + v[2].toFixed(10) + "   = -1/12\r" +
    "gamma(5) = " + v[3].toFixed(6) + "   = 4!", 8);

// The level lines of |zeta(s)| on a band of the plane: Im(s) from 0 to 40 across, Re(s) from -1 to 2 upwards (y/2).
var band = p2.rectangles.add({ geometricBounds: [356, 36, 476, 559], strokeColor: "Black", strokeWeight: 0.5, fillColor: "None" });
band.kesPlot("hypot(zetare(y/2, x), zetaim(y/2, x)) = c; c = 0.5 .. 2 step 0.5; x = 0 .. 40; y = -2 .. 4");
writeText(p2, [480, 36, 516, 559],
    "hypot(zetare(y/2, x), zetaim(y/2, x)) = c; c = 0.5 .. 2 step 0.5; x = 0 .. 40; y = -2 .. 4  - the level lines of |zeta(s)| " +
    "for Im(s) from 0 to 40 (across) and Re(s) from -1 to 2 (up): the small rings close in on the zeros, all on the middle " +
    "line Re(s) = 1/2. At the far left, the pole at s = 1.", 7);

// Hardy's Z: real on the critical line, |Z(t)| = |zeta(1/2 + i*t)| - and its axis, the formula's second curve.
var hardy = p2.rectangles.add({ geometricBounds: [536, 36, 756, 559], strokeColor: "Black", strokeWeight: 0.5, fillColor: "None" });
hardy.kesPlot("i = 0 .. 1 step 1; x = t; y = (1 - i)*2*hardyz(t); t = 0 .. 50");
// The axis runs from t = 0 to t = 50: where the zeros stand on it, a hairline down to the number.
var axis = hardy.paths[1].pathPoints, a0 = axis[0].anchor, a1 = axis[axis.length - 1].anchor;
var foot = hardy.geometricBounds[2];
var zeros = [14.1347, 21.0220, 25.0109, 30.4249, 32.9351, 37.5862, 40.9187, 43.3271, 48.0052, 49.7738];
for (i = 0; i < zeros.length; i++) {
    var zx = a0[0] + (a1[0] - a0[0]) * zeros[i] / 50;
    p2.graphicLines.add({ strokeColor: "Black", strokeWeight: 0.25, strokeTint: 40 }).paths[0].entirePath = [[zx, a0[1]], [zx, foot + 3]];
    var n = writeText(p2, [foot + 4, zx - 14, foot + 13, zx + 14], zeros[i].toFixed(2), 6);
    n.parentStory.justification = Justification.CENTER_ALIGN;
}
writeText(p2, [foot + 18, 36, foot + 46, 559],
    "x = t; y = 2*hardyz(t); t = 0 .. 50  - Hardy's Z function, real wherever s is on the critical line, with |Z(t)| = " +
    "|zeta(1/2 + i*t)|: it crosses its axis at each zero, ten of them before t = 50.", 7);

doc.layoutWindows[0].activePage = p2;
doc.layoutWindows[0].zoom(ZoomOptions.FIT_PAGE);
```

</details>

### demo-grass-in-the-wind.jsx

A demo that moves: grass in the wind, grown from rules.

Shows: `kesPlot`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: grass in the wind, grown from rules. One plant - "X -> F+[[X]-X]-F[-FX]+X; F -> FF", written out six
// times over into some six thousand strokes - fills the page and sways: its foot stays, its top moves most (lean), and its
// branches' angle flutters a little. Every picture is the same rules with other numbers, plotted again (pageItem.kesPlot);
// app.kesShowNow draws each. At the end the wind drops and the grass comes to rest.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Grass in the Wind Demo", "Grass in the Wind",
    "Grown from rules - item.kesPlot(\"heading = 84; lean = 0.1; start: X; X -> F+[[X]-X]-F[-FX]+X; F -> FF; angle = 25; " +
    "depth = 6\", scale) - and swaying: the same rules with other numbers, plotted again. Its foot stays, its top moves most.");
var page = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);
var green = doc.colors.add({ name: "kes grass", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [40, 130, 60] });

var FOOT_Y = 805, TALL = 640, WIDE = 470, MIDDLE_X = 297.5;     // where it stands, how tall, and how wide at the most

function grass(angle, lean) {
    return "heading = 84; lean = " + lean.toFixed(4) + "; start: X; X -> F+[[X]-X]-F[-FX]+X; F -> FF; angle = " + angle.toFixed(3) + "; depth = 6";
}

// A small box whose middle is where the picture's foot stands: plotted with a scale, the rules' 0, 0 - where the turtle sets
// off - stands on the middle of the item's box (without a scale a picture is fitted into the box, middle on middle, and
// grass that leans would slide about).
function holder(x) {
    var item = page.rectangles.add({ geometricBounds: [FOOT_Y - 5, x - 5, FOOT_Y + 5, x + 5] });
    item.fillColor = "None";
    item.strokeWeight = 0.35;
    item.strokeColor = green;
    return item;
}

// Its size at rest, from a first picture at one point a unit: the scale that makes it TALL points tall (and no wider than
// WIDE), and where its foot goes for the picture to stand in the middle of the page.
var trial = holder(MIDDLE_X);
trial.kesPlot(grass(25, 0.02), 1);
var b = trial.geometricBounds;
var scale = Math.min(TALL / Math.max(b[2] - b[0], 1e-6), WIDE / Math.max(b[3] - b[1], 1e-6));
var footX = MIDDLE_X - ((b[1] + b[3]) / 2 - MIDDLE_X) * scale;
trial.remove();
var plant = holder(footX);
plant.kesPlot(grass(25, 0.02), scale);

function ease(u) {
    return u * u * (3 - 2 * u);
}

var SECONDS = 16, CALM = 3;          // how long it sways, and over how many of the last seconds the wind drops
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    app.kesShowNow(400);
    var start = new Date().getTime();
    for (;;) {
        var t = (new Date().getTime() - start) / 1000;
        if (t >= SECONDS)
            break;
        // the wind: a slow swell with a quicker gust on it, dropping at the end; the branches flutter a little
        var strength = (t < SECONDS - CALM) ? 1 : 1 - ease((t - (SECONDS - CALM)) / CALM);
        var gust = strength * (0.65 * Math.sin(1.3 * t + 0.9) + 0.35 * Math.sin(2.9 * t + 1.5));
        var flutter = strength * Math.sin(3.7 * t + 0.9);
        plant.kesPlot(grass(25 + 1.0 * flutter, 0.02 + 0.13 * gust), scale);
        app.kesShowNow(40);
    }
    plant.kesPlot(grass(25, 0.02), scale);         // at rest
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-helix.jsx

A demo that moves: a helix - a spring in space, kesShape("helix") - first in one colour, then lighter the farther its places are, in eight steps (the back argument [15, 8] - a gradient by depth: InDesign has none along a stroke), turning...

Shows: `kesShape`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a helix - a spring in space, kesShape("helix") - first in one colour, then lighter the farther its places are,
// in eight steps (the back argument [15, 8] - a gradient by depth: InDesign has none along a stroke), turning round once; its top
// growing three times as wide as its foot (grow); tipped toward the eye and back; and one colour again.
// Every picture is one call: frame.kesShape("helix", "spin = 30; grow = 2", undefined, undefined, [15, 8]) sees the spring as
// kesTurn sees a shape and draws its nearest band into the frame and every farther band into an item of its own just behind the
// nearer one - made by the first picture that asks for them, used again by every picture after, taken away when not asked for.
// A script alone would work out the spring's points, turn them, part them by their depth and keep nine items in step.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Helix Demo", "A Helix in Space",
    "Each picture is one call - frame.kesShape(\"helix\", \"spin = ...; grow = ...\", undefined, undefined, back): the spring seen as it " +
    "turns; back [15, 8] draws its depth in eight steps, each an item of its own a step lighter, down to 15%.");
var page = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);
var teal = doc.colors.add({ name: "kes helix teal", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [20, 130, 160] });
// The spring is drawn into this frame's box, the same box every picture (kesPlot keeps the box of its first plot).
var spring = page.rectangles.add({ geometricBounds: [150, 160, 750, 435], fillColor: "None", strokeColor: teal, strokeWeight: 5 });
spring.endCap = EndCap.ROUND_END_CAP;
var note = page.textFrames.add({ geometricBounds: [770, 36, 800, 559], contents: " " });
note.parentStory.pointSize = 14;
note.parentStory.justification = Justification.CENTER_ALIGN;

function helix(spin, tip, back, grow) {
    spring.kesShape("helix", "turns = 6; pitch = 0.5; grow = " + grow + "; spin = " + spin + "; tip = " + tip, undefined, undefined, back);
}
function say(words) {
    if (note.contents != words)
        note.contents = words;
}
function ease(u) {
    return u * u * (3 - 2 * u);
}
// One part of the film: draw(u) with u from 0 to 1 by the clock, a picture each time - a part takes its seconds however long a
// picture takes to draw.
function play(seconds, draw) {
    var start = new Date().getTime();
    for (;;) {
        var u = Math.min(1, (new Date().getTime() - start) / (seconds * 1000));
        if (draw)
            draw(u);
        app.kesShowNow(40);
        if (u >= 1)
            return;
    }
}

var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the page
    // is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    var STEPS = [15, 8];
    helix(0, -20, false, 1);
    say("back: false - one item, one colour");
    play(2);
    helix(0, -20, STEPS, 1);
    say("back: [15, 8] - lighter the farther, in eight steps of depth");
    play(2.5);
    play(8, function (u) { helix(360 * ease(u), -20, STEPS, 1); });                         // 1. once round, a gradient by depth
    say("grow = 3 - its top three times as wide as its foot");
    play(4, function (u) { helix(0, -20, STEPS, 1 + 2 * ease(u)); });                       // 2. the top grown wide
    play(4, function (u) { helix(0, -20 - 40 * Math.sin(Math.PI * ease(u)), STEPS, 3); }); // 3. tipped toward the eye and back
    helix(0, -20, false, 3);
    say("back: false - one colour again, the other items taken away");
    play(2);
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-inks.jsx

A demo: a new document of overlapping colours - an overprint, a multiply blend, a tint over black, a rich black - with the ink each point prints written beside a cross at it (kesInksAt: overprints and transparency put together, as printed).

Shows: `kesInksAt`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo: a new document of overlapping colours - an overprint, a multiply blend, a tint over black, a rich black - with the ink
// each point prints written beside a cross at it (kesInksAt: overprints and transparency put together, as printed). InDesign
// shows these only in Separations Preview, one point at a time under the pointer; Inks Under the Pointer reads any point of a
// document of your own from a keyboard shortcut.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 140, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 10;
    head.parentStory.paragraphs[0].pointSize = 20;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Inks Demo", "Inks Under the Pointer",
    "The ink each cross prints, as it will print: an overprint adds its inks, a multiply blend mixes them, a tint over black lets the " +
    "black through. Separations Preview shows this one point at a time; give Actions > Inks Under the Pointer a keyboard shortcut " +
    "(Edit > Keyboard Shortcuts) and press it with the pointer anywhere on a page of your own.");
var p = doc.pages[0];
var cmyk = function (name, v) { return doc.colors.add({ name: name, model: ColorModel.PROCESS, space: ColorSpace.CMYK, colorValue: v }); };
var richBlack = cmyk("Demo Rich Black", [60, 40, 40, 100]);
p.rectangles.add({ geometricBounds: [170, 40, 330, 240], fillColor: "Cyan", strokeColor: "None" });
var over = p.rectangles.add({ geometricBounds: [250, 160, 410, 360], fillColor: "Magenta", strokeColor: "None" });
over.overprintFill = true;                                              // overprinted: cyan + magenta where they meet
p.rectangles.add({ geometricBounds: [460, 40, 620, 240], fillColor: "Yellow", strokeColor: "None" });
var mult = p.rectangles.add({ geometricBounds: [540, 160, 700, 360], fillColor: "Cyan", strokeColor: "None" });
mult.transparencySettings.blendingSettings.blendMode = BlendMode.MULTIPLY;   // a blend: yellow and cyan mixed
p.rectangles.add({ geometricBounds: [170, 400, 330, 555], fillColor: "Black", strokeColor: "None" });
var tint = p.rectangles.add({ geometricBounds: [250, 430, 410, 555], fillColor: "Yellow", strokeColor: "None" });
tint.transparencySettings.blendingSettings.opacity = 50;                 // half see-through over black
p.rectangles.add({ geometricBounds: [480, 400, 640, 555], fillColor: richBlack, strokeColor: "None" });

var points = [[200, 100, "cyan"], [300, 210, "cyan + magenta, overprinted"], [380, 320, "magenta"], [500, 100, "yellow"],
              [600, 200, "yellow x cyan, multiply"], [680, 300, "cyan"], [200, 470, "black"], [300, 480, "50% yellow over black"],
              [380, 500, "50% yellow"], [560, 470, "rich black"]];
for (var i = 0; i < points.length; i++) {
    var y = points[i][0], x = points[i][1], ink = p.kesInksAt([p, x, y]);     // [page, x, y] from the page's top-left
    p.graphicLines.add({ strokeColor: "Registration", strokeWeight: 0.5 }).paths[0].entirePath = [[x - 6, y], [x + 6, y]];
    p.graphicLines.add({ strokeColor: "Registration", strokeWeight: 0.5 }).paths[0].entirePath = [[x, y - 6], [x, y + 6]];
    var label = p.textFrames.add({ geometricBounds: [y + 4, x + 4, y + 40, x + 150], fillColor: "Paper",
        contents: points[i][2] + "\rC" + ink[0] + " M" + ink[1] + " Y" + ink[2] + " K" + ink[3] + " = " + (ink[0] + ink[1] + ink[2] + ink[3]) + "%" });
    label.parentStory.pointSize = 7;
    label.fit(FitOptions.FRAME_TO_CONTENT);
}
doc.layoutWindows[0].zoom(ZoomOptions.FIT_PAGE);
```

</details>

### demo-koch-snowflake.jsx

A demo that moves: Koch's snowflake.

Shows: `kesPlot`, `kesDrawPart`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: Koch's snowflake. A pen draws its outline, it fills, and then its shape changes - snowflake, triangle,
// the snowflake turned inward, triangle, snowflake. Every picture is grown from three short rules by pageItem.kesPlot:
// "start: F--F--F; F -> F+<F--F>+F; angle = 60". The bump's two sides are a step of another length (ratio = 1/r): r = 1
// is Koch's own, r near 0 a straight side, and the bump on the other side is the snowflake turned inward - so one number
// carries the shape from one to the other, its three corners never moving. A script alone would work out every corner
// itself and write the path point by point.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Koch Snowflake Demo", "Koch's Snowflake, Moving",
    "A pen draws the outline, it fills, and its shape changes: snowflake, triangle, the snowflake turned inward, and back. " +
    "Each picture is grown from rules - item.kesPlot(\"start: F--F--F; F -> F+<F--F>+F; angle = 60; ratio = ...\", scale).");
var page = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);
var ice = doc.colors.add({ name: "kes ice", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [40, 110, 200] });
var pale = doc.colors.add({ name: "kes pale ice", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [196, 224, 250] });

var SIDE = 380, DEPTH = 4, MIDDLE_X = 297.6, MIDDLE_Y = 470;
// How far the snowflake turns inward at the most, against Koch's own bump (1): turned inward whole, its waists pinch almost
// shut. Outward it goes the whole way.
var INWARD = 0.6;
// The triangle stands on its base: the turtle sets off from its lower left corner, heading 60 degrees up. With a scale, the
// rules' 0, 0 - where the turtle sets off - stands on the middle of the item's box: a small box there.
var x0 = MIDDLE_X - SIDE / 2, y0 = MIDDLE_Y + SIDE / (2 * Math.sqrt(3));
var item = page.rectangles.add({ geometricBounds: [y0 - 5, x0 - 5, y0 + 5, x0 + 5] });
item.fillColor = "None";
item.strokeWeight = 0.8;
item.strokeColor = ice;

// The rules for a bump of size r (1 Koch's, 0 none, below 0 inward), and the scale that keeps a side SIDE points long.
function koch(r) {
    var size = Math.abs(r);
    if (size < 0.004)
        return ["heading = 60; start: F--F--F; angle = 60; depth = 0", SIDE];
    var bump = (r > 0) ? "F+<F--F>+F" : "F-<F++F>-F";
    return ["heading = 60; start: F--F--F; F -> " + bump + "; angle = 60; ratio = " + (1 / size).toFixed(6) + "; depth = " + DEPTH,
            SIDE / Math.pow(2 + size, DEPTH)];
}

function shape(r) {
    var rules = koch(r);
    item.kesPlot(rules[0], rules[1]);
}

function ease(u) {
    return u * u * (3 - 2 * u);
}

// One part of the film: draw(u) with u from 0 to 1 by the clock, a picture each time - a part takes its seconds however long
// a picture takes to draw.
function play(seconds, draw) {
    var start = new Date().getTime();
    for (;;) {
        var u = Math.min(1, (new Date().getTime() - start) / (seconds * 1000));
        if (draw)
            draw(u);
        app.kesShowNow(40);
        if (u >= 1)
            return;
    }
}

var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    shape(1);
    play(4, function (u) { item.kesDrawPart(0, Math.max(0.002, ease(u))); });      // 1. the pen draws the outline
    item.kesDrawPart(0, 1);
    item.fillColor = pale;
    play(1.2, function (u) { item.fillTint = 100 * u; });                           // 2. it fills
    for (var turn = 0; turn < 2; turn++)                                            // 3. its shape changes, twice round,
        play(9, function (u) {                                                      //    resting a little at each end
            var r = Math.cos(2 * Math.PI * u);
            shape(r < 0 ? -INWARD * Math.pow(-r, 0.8) : Math.pow(r, 0.8));
        });
    shape(1);
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-lens-over-text.jsx

A demo that moves: a lens passing over a block of text, as a fisheye.

Shows: `kesStyleEach`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a lens passing over a block of text, as a fisheye. Every character is given its own size by a formula
// of WHERE IT STANDS in the block - its line and how far along the line it is (text.kesStyleEach's line, lines and v) -
// larger the nearer it is to the lens's middle, and the lens's middle moves on a little for every picture
// (app.kesShowNow). The text stays text; the lines open up round the lens because their leading follows the largest letter.
// A script alone can set a size, one character at a time, and does not know which line a character is on without asking
// for every line's characters.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Lens over Text Demo", "A Lens over Text",
    "Each character's size comes from how far it stands from the lens's middle - text.kesStyleEach(\"d = ...; size = 12*(1 + 1.7*exp(-(d/0.22)^2))\") with the character's line and its place along the line - and the lens moves on for every picture.");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The block: thirteen lines of about the same length, each a paragraph of its own (a line that grows does not run on into
// the next), centred in a frame with room either side.
var words = ("a lens passes over these lines and every letter under it swells while the letters round it make room " +
             "the text is still text and each letter has only been given a size of its own by a formula of where it stands " +
             "its line and how far along the line it is so the middle of the lens can be set anywhere and moved for every picture ").split(" ");
var lines = [], at = 0;
for (var l = 0; l < 13; l++) {
    var line = "";
    while (line.length < 38) { line += (line == "" ? "" : " ") + words[at % words.length]; at++; }
    lines.push(line);
}
var block = p.textFrames.add({ geometricBounds: [150, 40, 780, 555], contents: lines.join("\r") });
var story = block.parentStory;
story.justification = Justification.CENTER_ALIGN;
story.pointSize = 12;                  // (large enough to fill the page's width under the lens: at 8 pt the block was a small patch in its middle)
story.leading = Leading.AUTO;
story.autoLeading = 130;               // said, not left to the document's own: a Japanese InDesign's lines stand further apart
block.textFramePreferences.verticalJustification = VerticalJustification.CENTER_ALIGN;

// The formula. (v, line/(lines - 1)) is where the character stands in the block, both 0 to 1; the block is about 1.5 times
// as wide as it is tall, so across counts 1.5 times as much as down and the lens is round. Sizes go in whole points, so
// the letters far from the lens - all of one size - go in one command, and so do neighbours under it.
var formula = "dx = 1.5*(v - CX); dy = line/(lines - 1) - CY; d = sqrt(dx^2 + dy^2); size = round(12*(1 + 1.7*exp(-(d/0.22)^2)))";

// 70 pictures: the lens's middle goes round a figure of eight. (A picture takes about a tenth of a second - InDesign composes
// the text again when its characters are given their sizes - so no wait is asked between them.) Preview while it runs.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode, frames = 70;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    for (var k = 0; k <= frames; k++) {
        var t = 2 * Math.PI * k / frames;
        var cx = 0.5 + 0.38 * Math.sin(t), cy = 0.5 + 0.34 * Math.sin(2 * t);
        story.kesStyleEach(formula.replace(/CX/g, cx.toFixed(4)).replace(/CY/g, cy.toFixed(4)));
        app.kesShowNow();
    }
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-letters-by-formula.jsx

A demo that moves: a new document where a line of text waves, its letters swelling, turning and running through the colours - every character given its size, rotation, baseline shift and colour by a formula of its number in the text (tex...

Shows: `kesStyleEach`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a new document where a line of text waves, its letters swelling, turning and running through the
// colours - every character given its size, rotation, baseline shift and colour by a formula of its number in the text
// (text.kesStyleEach), and the formula's phase moved on a little for each picture (app.kesShowNow). A script alone sets a
// character one property at a time and needs a swatch for every colour; here a run of characters goes in one command and
// the colours are unnamed ones.
// The names a formula may give: size, width, height, rotate, skew, shift, track, tint, stroke, and a colour as red, green,
// blue - or cyan, magenta, yellow, black - or hue, sat, bri. It is worked out from i (the character's number), n, u, code,
// word and para.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Letters by Formula Demo", "Letters by Formula",
    "Each letter's size, turn, rise and colour come from a formula of its number in the line - text.kesStyleEach(\"size = ...; rotate = ...; hue = ...\") - and the wave moves on a little for every picture.");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

var lines = ["A wave runs along this line of letters", "and this one swells and turns", "and this one runs through the colours"];
var formulas = [
    "shift = 9*sin(i/2.5 - PHASE)",
    "a = sin(i/3 - PHASE); size = 20 + 7*a; rotate = 14*a",
    "hue = 360*u + 60*PHASE; sat = 85; bri = 85; width = 100 + 25*sin(i/4 - PHASE)"
];
var texts = [];
for (var i = 0; i < lines.length; i++) {
    var f = p.textFrames.add({ geometricBounds: [150 + i * 150, 50, 270 + i * 150, 545], contents: lines[i] });
    f.parentStory.pointSize = 22;
    f.parentStory.justification = Justification.CENTER_ALIGN;
    f.textFramePreferences.verticalJustification = VerticalJustification.CENTER_ALIGN;
    texts.push(f.parentStory.texts[0]);
}

// 75 pictures, 40 ms each - three seconds; the phase is the one number that changes. Preview while it runs.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode, frames = 75;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    for (var k = 0; k <= frames; k++) {
        var phase = (2 * Math.PI * k / 25).toFixed(4);
        for (i = 0; i < texts.length; i++)
            texts[i].kesStyleEach(formulas[i].replace(/PHASE/g, phase));
        app.kesShowNow(40);
    }
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-lights-along-a-path.jsx

A demo that moves: lights run along text on a path, as round a sign.

Shows: `kesStyleEach`, `kesShape`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: lights run along text on a path, as round a sign. The words are set along a spiral and do not move;
// every character is given its colour by a formula of HOW FAR ALONG THE TEXT IT IS (text.kesStyleEach's u: 0 at the first
// character, 1 at the last) and of the time: a character at a light is white, those behind it are of the light's colour
// and darker the further behind, and the rest glow faintly. The time is the one number that changes from picture to picture
// (app.kesShowNow) - the colours change, and the lights are seen to run.
// The same formula runs along any text: a line, a paragraph, a story. A script alone would set every character's colour by
// hand, a swatch for every shade; here a dim stretch goes in one command and the shades are unnamed colours, each made once.
// needs: Kohaku InDesign MCP

// The lights: how many run along the text at once, how long each one's tail is (a part of the way to the light behind it,
// 0 to 1), their colour (a hue, in degrees round the colour wheel - 45 gold, 125 green, 200 blue, 0 red, 290 purple), and
// how many times each runs the text's whole length while the demo plays (negative: from the end to the beginning).
var LIGHTS = 4, TAIL = 0.6, HUE = 45, RUNS = 1;

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it.
var P = MeasurementUnits.POINTS;
var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
    viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                       strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
doc.kesName = demoName("Lights along a Path Demo");      // named, not saved: document.name is read-only to a script
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The dark page, and on it a spiral with the words along it - as many of them as the spiral holds.
p.rectangles.add({ geometricBounds: [0, 0, 842, 595], fillColor: "Black", strokeColor: "None" });
var spiral = p.graphicLines.add({ strokeColor: "None" });
spiral.geometricBounds = [171, 48, 671, 548];
spiral.kesShape("spiral", "turns = 4");
var words = "The words stand still and the lights run along them: every character is given its colour again for every picture, by how far along the text it is and by the time. ";
var path = spiral.textPaths.add({ contents: words + words + words + words });
var story = path.parentStory;
story.pointSize = 15;
// A bold sans serif face where there is one: the heavier the characters, the more light they show.
var faces = ["Arial\tBold", "Helvetica\tBold", "Myriad Pro\tBold", "Yu Gothic\tBold", "Kozuka Gothic Pr6N\tB"];
for (var fi = 0; fi < faces.length; fi++) {
    var font = app.fonts.itemByName(faces[fi]);
    try { if (font.isValid && font.status == FontStatus.INSTALLED) { story.appliedFont = font; break; } } catch (e) {}
}
// (what the spiral does not hold is taken off, a few words at a time: u then runs over what shows)
for (var cut = 0; cut < 60 && story.overflows && story.characters.length > 40; cut++)
    story.characters.itemByRange(story.characters.length - 12, story.characters.length - 1).remove();
var text = path.texts[0];

// The formula, for the time T (0 to 1 through the demo).
//  behind: how far behind the nearest light ahead of it the character is - 0 at a light, 1 just before the next one;
//  lit: within the tail; the light itself (the first twentieth) is white, the tail of the lights' colour in five shades, so
//  a shade is one colour, made once, and neighbours of one shade go in one command.
// (LIGHTS is added inside mod() so that what it is given is never below 0, whichever way the lights run.)
var formula = "behind = mod(LIGHTS*(RUNS*T - u) + LIGHTS*(abs(RUNS) + 1), 1); lit = behind < TAIL; " +
              "hue = HUE; sat = if(behind < 0.05, 0, 90); bri = if(lit, 100 - 14*round(5*behind/TAIL), 24)";
formula = formula.replace(/LIGHTS/g, String(LIGHTS)).replace(/TAIL/g, String(TAIL)).replace(/HUE/g, String(HUE)).replace(/RUNS/g, "(" + RUNS + ")");

// 120 pictures. Preview while it runs, so no frame edges or guides are in the picture; the window's own mode comes back
// afterwards, whatever happens.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode, frames = 120;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    for (var k = 0; k <= frames; k++) {
        text.kesStyleEach(formula.replace(/\bT\b/g, (k / frames).toFixed(4)));
        app.kesShowNow();
    }
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-lock-stories.jsx

A demo: a new document with two stories, one locked against editing (kesLocked - the lock InCopy keeps a checked-in story with, set without InCopy) and one not: click in each with the Type tool and try typing, deleting or pasting.

Shows: `kesLocked`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo: a new document with two stories, one locked against editing (kesLocked - the lock InCopy keeps a checked-in story
// with, set without InCopy) and one not: click in each with the Type tool and try typing, deleting or pasting. Outside InCopy,
// InDesign has no way to lock a story's text; Lock or Unlock Selected Stories locks and unlocks those of a document of your own.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 140, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 10;
    head.parentStory.paragraphs[0].pointSize = 20;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Story Lock Demo", "Lock or Unlock Selected Stories",
    "The left story is locked: click in it with the Type tool and try typing, deleting or pasting - it will not change, and " +
    "Find/Change passes it by. Its formatting and its frame stay free. The right one is not locked. To unlock, select the frame " +
    "and choose Actions > Lock or Unlock Selected Stories (the lock is kept when the document is saved).");
var p = doc.pages[0];
var locked = p.textFrames.add({ geometricBounds: [170, 36, 330, 280], contents: "This story is locked. Try to type in it." });
var free = p.textFrames.add({ geometricBounds: [170, 315, 330, 559], contents: "This story is not locked. Typing here works as ever." });
locked.parentStory.pointSize = free.parentStory.pointSize = 16;
locked.strokeColor = free.strokeColor = "Black";
locked.strokeWeight = free.strokeWeight = 0.5;
locked.parentStory.kesLocked = true;
p.textFrames.add({ geometricBounds: [340, 36, 360, 280], contents: "locked: " + locked.parentStory.kesLocked });
p.textFrames.add({ geometricBounds: [340, 315, 360, 559], contents: "locked: " + free.parentStory.kesLocked });
doc.layoutWindows[0].zoom(ZoomOptions.FIT_PAGE);
```

</details>

### demo-look-up-word.jsx

A demo: a new document with an English sentence, and beside it what InDesign's own dictionaries say of three of its words - spelled right or not, the spelling check's suggestions, synonyms and antonyms (kesIsWordCorrect, kesSpellingSugge...

Shows: `kesIsWordCorrect`, `kesSpellingSuggestions`, `kesSynonyms`, `kesAntonyms`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo: a new document with an English sentence, and beside it what InDesign's own dictionaries say of three of its words -
// spelled right or not, the spelling check's suggestions, synonyms and antonyms (kesIsWordCorrect, kesSpellingSuggestions,
// kesSynonyms, kesAntonyms). InDesign has a thesaurus but no panel for it (InCopy has one); Look Up the Selected Word asks it
// of the word selected in a document of your own.
// needs: Kohaku InDesign MCP, InDesign's English: USA dictionary

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 140, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 10;
    head.parentStory.paragraphs[0].pointSize = 20;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var english = null;
for (var i = 0; i < app.languagesWithVendors.length; i++)
    if (app.languagesWithVendors[i].icuLocaleName == "en_US") english = app.languagesWithVendors[i];
var doc = demoDocument("Word Look-Up Demo", "Look Up the Selected Word",
    "What InDesign's own dictionaries say of three words of the sentence: spelled right or not, what the spelling check would " +
    "suggest, and the thesaurus's synonyms and antonyms - a thesaurus InDesign has but shows no panel for. Select any word of a " +
    "document of your own and choose Actions > Look Up the Selected Word.");
var p = doc.pages[0];
var text = p.textFrames.add({ geometricBounds: [160, 36, 220, 559], contents: "The quick fox will recieve a happy welcome." });
text.parentStory.pointSize = 18;
if (english)
    text.parentStory.appliedLanguage = english;
var lines = [], words = ["quick", "recieve", "happy"];
for (i = 0; i < words.length; i++) {
    var w = words[i], said = [w.toUpperCase()];
    try {
        said.push(english.kesIsWordCorrect(w) ? "spelled right" : "not in the dictionary");
        var sug = english.kesSpellingSuggestions(w);
        if (sug.length) said.push("suggested: " + sug.slice(0, 6).join(", "));
        var syn = english.kesSynonyms(w), ant = english.kesAntonyms(w);
        said.push("synonyms: " + (syn.length ? syn.slice(0, 8).join(", ") : "none"));
        said.push("antonyms: " + (ant.length ? ant.slice(0, 6).join(", ") : "none"));
    } catch (e) {
        said.push(e.message);                 // no dictionary for the language
    }
    lines.push(said.join("\r"));
}
var answer = p.textFrames.add({ geometricBounds: [240, 36, 760, 559], contents: lines.join("\r\r") });
answer.parentStory.pointSize = 11;
doc.layoutWindows[0].zoom(ZoomOptions.FIT_PAGE);
```

</details>

### demo-mass-game.jsx

A demo that moves: a mass game played by the characters of a text - a stand of people with cards, seen from across the field.

Shows: `kesStyleEach`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a mass game played by the characters of a text - a stand of people with cards, seen from across the
// field. Hundreds of squares stand in rows and columns, each a character of ordinary text: a card, with a picture on its
// front and another on its back. Every one is given its width, its size and its colour by a formula of its row and its
// column (text.kesStyleEach's line and col), all at once, picture after picture (app.kesShowNow). The cards turn over
// from the left of the stand to the right - each grows narrow, shows its other side, grows wide again - and the stand's
// picture changes: a calm sea, a swell, rings from a stone dropped in still water, a banner in the wind, the sun rising
// over the waves. The swell, the rings and the banner move for a while once they are shown.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Mass Game Demo", "A Mass Game of Characters",
    "Every square is a character of one text - a card - given its width, size and colour by a formula of its row and column: story.kesStyleEach(\"... line ... col ...\"), all at once, picture after picture. The cards turn over from left to right, each growing narrow and showing its other side, and the picture changes: a swell, rings in water, a banner, the sun over the waves.");
var p = doc.pages[0], win = doc.layoutWindows[0];
p.textFrames[0].geometricBounds = [28, 36, 114, 559];      // (the heading's four lines, at a Japanese InDesign's leading too)
win.zoom(ZoomOptions.FIT_PAGE);

// The first of the faces that is installed, or null (the document's own).
function face(names) {
    for (var i = 0; i < names.length; i++) {
        var font = app.fonts.itemByName(names[i]);
        try { if (font.isValid && font.status == FontStatus.INSTALLED) return font; } catch (e) {}
    }
    return null;
}

// The stand: ROWS lines of COLS cards, each line a paragraph of its own. A card is U+25A0, a black square, in a face that
// has one - and a bullet, which every face has, where none of those faces is installed. Every card takes a cell CELL wide
// and a line LEAD high whatever its width and size: the tracking makes up what the card's own width leaves of the cell
// (its width at full size is read back from the first two characters), so rows and columns stand still while the cards
// turn. A card stands at the left of its cell: turning, it grows narrow towards that edge, as a card held by one side.
var COLS = 30, ROWS = 26, CELL = 17, LEAD = 22, BIG = 30;
var font = face(["Arial\tRegular", "Kozuka Gothic Pr6N\tR", "Yu Gothic\tRegular", "MS Gothic\tRegular"]);
var card = String.fromCharCode(font != null ? 0x25A0 : 0x2022);
var row = "", rows = [];
for (var c = 0; c < COLS; c++) row += card;
for (var r = 0; r < ROWS; r++) rows.push(row);
var field = p.textFrames.add({ geometricBounds: [118, 40, 118 + ROWS * LEAD + 14, 555], contents: rows.join("\r") });
field.textFramePreferences.firstBaselineOffset = FirstBaseline.LEADING_OFFSET;     // the first line takes a line's room too, not its face's height
var story = field.parentStory;
story.justification = Justification.LEFT_ALIGN;
story.pointSize = BIG;
story.leading = LEAD;
if (font != null) story.appliedFont = font;
// (no kerning between pairs: every character keeps the width the cell was measured for. "$ID/None" is the name every
//  language of InDesign takes - "None" is refused by a Japanese one)
try { story.kerningMethod = "$ID/None"; } catch (e) {}
// (measured with the cards drawn close: at their own width a line of them is wider than the frame, has no place to break,
//  and nothing of the text is laid out - a character that is laid out nowhere has no place to read)
var CLOSE = -300;
story.tracking = CLOSE;
var wide = story.characters[1].horizontalOffset - story.characters[0].horizontalOffset - CLOSE / 1000 * BIG;
var ADV = wide / BIG;                      // a card's own width, in ems
story.tracking = Math.round((CELL - wide) / BIG * 1000);
field.textFramePreferences.insetSpacing = [0, (515 - COLS * CELL) / 2, 0, 0];

// Where a card stands, for every picture: nx across and ny up, both -1 to 1 from the stand's middle.
// (col counts a line's characters from 0 and line the lines; the capitals are written in as numbers - written(), below.)
var place = "nx = (col - (COLS - 1)/2)/((COLS - 1)/2); ny = ((ROWS - 1)/2 - line)/((ROWS - 1)/2); ";
// What a picture says of a card: wide, how much of its width shows (1 facing us, near 0 edge on); big, how large it is;
// and its colour. The card's width and size follow, the tracking that keeps its cell (the cell less the card's own width
// as it is then), and the shift that keeps its middle where it was (a card's middle is MID of an em above the line).
var MID = 0.33;
var stand = "; size = BIG*big; width = 100*wide; track = 1000*(CELL/size - ADV*wide); shift = MID*(BIG - size)";

// The pictures: the colour a card has in each, by where it stands - h, s and b (hue in degrees, the others 0 to 100) -
// and k, 0 to 1, what a picture that moves makes small and large. # is written A or B: a card turning has two pictures,
// its front's and its back's. PH is where a moving picture is in its movement, 0 to 1 and round again. Colours and sizes
// go in few steps, so neighbours alike go in one command and a picture is drawn quickly.
var calm = "h# = 214; s# = 86; b# = 58; k# = 1";
// a swell rolling across the sea, slantwise: crests pale, troughs deep
var swell = "w# = sin(5.5*nx + 3.2*ny + 2*pi*PH); k# = round(4*(0.5 + 0.5*w#))/4; h# = 208; s# = 95 - 55*k#; b# = 56 + 36*k#";
// rings from a stone dropped in still water, dying away towards the edges
var rings = "d# = sqrt(nx^2 + (0.85*ny)^2); w# = cos(11*d# - 2*pi*PH)*(1 - 0.4*d#); k# = round(4*(0.5 + 0.5*w#))/4; h# = 186 + 26*k#; s# = 92 - 50*k#; b# = 56 + 36*k#";
// a banner in the wind: its stripes run across, and a wave runs along them - the folds shaded
var banner = "f# = ny + 0.17*sin(4.5*nx - 2*pi*PH); on# = mod(floor(2.5*(f# + 1.3)), 2); k# = round(3*(0.5 + 0.5*cos(4.5*nx - 2*pi*PH)))/3; h# = if(on#, 6, 204); s# = 82; b# = 64 + 28*k#";
// the sun rising over three lines of waves
var sunrise = "e1# = -0.02 + 0.09*sin(7*nx + 1); e2# = -0.36 + 0.10*sin(6*nx + 3); e3# = -0.70 + 0.11*sin(5*nx + 5); sun# = (1.25*nx^2 + (ny - 0.04)^2) < 0.2; " +
    "h# = if(ny < e3#, 222, if(ny < e2#, 214, if(ny < e1#, 204, if(sun#, 5, 40)))); s# = if(ny < e1#, 88, if(sun#, 85, 62)); " +
    "b# = if(ny < e3#, 52, if(ny < e2#, 72, if(ny < e1#, 86, if(sun#, 92, 100)))); k# = 1";
function written(formula) {
    return formula.replace(/\bCOLS\b/g, String(COLS)).replace(/\bROWS\b/g, String(ROWS)).replace(/\bBIG\b/g, String(BIG))
                  .replace(/\bCELL\b/g, String(CELL)).replace(/\bADV\b/g, ADV.toFixed(5)).replace(/\bMID\b/g, String(MID));
}
function side(picture, letter, phase) {
    return picture.replace(/#/g, letter).replace(/\bPH\b/g, phase.toFixed(4)) + "; ";
}
// One picture, every card facing us. A picture that moves swells as it goes: its small cards as small as `swelling` makes
// them (0 not at all - as it stands when the cards turn).
function shown(picture, phase, swelling) {
    return written(place + side(picture, "A", phase) + "wide = 1; big = 1 - " + swelling.toFixed(3) + "*(1 - kA); hue = hA; sat = sA; bri = bA" + stand);
}
// Two pictures and the turning between them, which has come `far` of its way (0 to 1) from the stand's left to its right:
// BAND columns are turning at a time - the nearer the left, the further round - and a card shows its front until it is
// edge on, then its back.
var BAND = 9;
function turning(front, back, far) {
    return written(place + side(front, "A", 0) + side(back, "B", 0) +
        "pr = (" + (far * (COLS + BAND)).toFixed(3) + " - col)/" + BAND + "; pc = if(pr < 0, 0, if(pr > 1, 1, pr)); turn = cos(pi*pc); " +
        "thin = round(6*abs(turn))/6; wide = if(thin < 0.12, 0.12, thin); big = 1; " +
        "hue = if(turn > 0, hA, hB); sat = if(turn > 0, sA, sB); bri = if(turn > 0, bA, bB)" + stand);
}

var show = [calm, swell, rings, banner, sunrise], TURNS = 9, MOVES = 8;
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    story.kesStyleEach(shown(show[0], 0, 0));
    app.kesShowNow(500);
    for (var n = 1; n < show.length; n++) {
        for (var k = 1; k <= TURNS; k++) {
            story.kesStyleEach(turning(show[n - 1], show[n], k / TURNS));
            app.kesShowNow();
        }
        if (show[n].indexOf("PH") >= 0)                    // a picture that moves: once round, swelling and settling again
            for (k = 1; k <= MOVES; k++) {
                story.kesStyleEach(shown(show[n], k / MOVES, 0.6 * Math.sin(Math.PI * k / MOVES)));
                app.kesShowNow();
            }
    }
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-morph-shapes.jsx

A demo that moves: a new document where one shape changes into another and another - a circle into a star, the star into a heart, the heart into a gear - travelling across the page as it goes.

Shows: `kesMorph`, `kesWorkOut`, `kesShowNow`, `kesShape`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a new document where one shape changes into another and another - a circle into a star, the star into
// a heart, the heart into a gear - travelling across the page as it goes. pageItem.kesMorph(from, to, amount) gives an
// item's path the shape between two other items' paths, whatever their points; app.kesWorkOut works the amount out with
// ease(t), so the change starts and stops as a thing does; app.kesShowNow(40) draws each picture. Round the shape, twelve
// small frames are placed, turned and faded by a table worked out from one formula - an item's opacity is its own.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Morph Shapes Demo", "One Shape into Another",
    "The black shape is given the path between two of the grey ones - shape.kesMorph(first, second, amount) - and the amount eases from 0 to 1. " +
    "The frames round the middle are placed, turned and faded by a table from app.kesWorkOut.");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// Four shapes to pass through, where each stands; grey and thin, so the way is seen.
var names = ["circle", "star", "heart", "gear"], places = [[60, 130], [395, 130], [395, 620], [60, 620]], stops = [];
for (var i = 0; i < names.length; i++) {
    var s = p.rectangles.add({ geometricBounds: [places[i][1], places[i][0], places[i][1] + 140, places[i][0] + 140], strokeColor: "Black", strokeTint: 35, strokeWeight: 0.5, fillColor: "None" });
    s.kesShape(names[i]);
    stops.push(s);
}
var shape = stops[0].duplicate();
shape.properties = { strokeTint: 100, strokeWeight: 1.5 };

// Twelve frames round the middle of the page from one formula: where, how far turned, how faint.
var table = app.kesWorkOut("x = 297 + 75*cos(2*pi*i/n); y = 445 + 75*sin(2*pi*i/n); turn = -360*i/n; fade = 100 - 85*u", 12);
for (i = 1; i < table.length; i++) {
    var f = p.rectangles.add({ geometricBounds: [table[i][1] - 7, table[i][0] - 16, table[i][1] + 7, table[i][0] + 16], fillColor: "Black", strokeColor: "None" });
    f.rotationAngle = table[i][2];
    f.transparencySettings.blendingSettings.opacity = table[i][3];
}

// From each shape to the next and round again: 30 pictures a change, the amount eased. Preview while it runs.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode, frames = 30;
var eased = app.kesWorkOut("amount = ease(u)", frames + 1);
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    app.kesShowNow();
    for (i = 0; i < stops.length; i++) {
        var from = stops[i], to = stops[(i + 1) % stops.length];
        for (var k = 1; k <= frames; k++) {
            shape.kesMorph(from, to, eased[k + 1][0]);
            app.kesShowNow(40);
        }
    }
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-path-lengths.jsx

A demo: a new document of shapes - a circle, a star, a curve, a rectangle - each with its length written beside it (kesPathLength: curves and all, after the item's own scaling).

Shows: `kesPathLength`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo: a new document of shapes - a circle, a star, a curve, a rectangle - each with its length written beside it
// (kesPathLength: curves and all, after the item's own scaling). InDesign shows no path length anywhere (Illustrator has
// pathItem.length); Length of Selected Paths adds up the selected paths of a document of your own - a die line, a stitch line.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 140, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 10;
    head.parentStory.paragraphs[0].pointSize = 20;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Path Lengths Demo", "Length of Selected Paths",
    "The length of each shape's path, curves and all - InDesign shows it nowhere. The circle is 200 pt across: 200 x pi is 628.32, " +
    "and InDesign draws a circle with four curves a hair longer than a true one. " +
    "Select paths of a document of your own (a die line, a stitch line, a group of them) and choose Actions > Length of Selected Paths.");
var p = doc.pages[0];
var shapes = [];
shapes.push(p.ovals.add({ geometricBounds: [170, 40, 370, 240], strokeColor: "Black", strokeWeight: 1, fillColor: "None" }));
var star = p.polygons.add({ strokeColor: "Black", strokeWeight: 1, fillColor: "None" }), pts = [];
for (var i = 0; i < 10; i++) {
    var a = Math.PI / 2 + i * Math.PI / 5, r = (i % 2) ? 40 : 100;
    pts.push([440 + r * Math.cos(a), 270 - r * Math.sin(a)]);
}
star.paths[0].entirePath = pts;
shapes.push(star);
var curve = p.graphicLines.add({ strokeColor: "Black", strokeWeight: 1 });
curve.paths[0].entirePath = [[[40, 520], [40, 520], [120, 420]], [[200, 620], [280, 520], [280, 520]], [[360, 420], [440, 520], [440, 520]]];
shapes.push(curve);
shapes.push(p.rectangles.add({ geometricBounds: [660, 40, 760, 240], strokeColor: "Black", strokeWeight: 1, fillColor: "None" }));
for (i = 0; i < shapes.length; i++) {
    var b = shapes[i].geometricBounds, len = shapes[i].kesPathLength;
    var label = p.textFrames.add({ geometricBounds: [b[2] + 4, b[1], b[2] + 24, b[1] + 220],
        contents: Math.round(len * 100) / 100 + " pt  (" + Math.round(len * 25.4 / 72 * 10) / 10 + " mm)" });
    label.parentStory.pointSize = 11;
}
doc.layoutWindows[0].zoom(ZoomOptions.FIT_PAGE);
```

</details>

### demo-picture-in-text.jsx

A demo: a picture shown by the colours of ordinary text, as the plants of a field are grown to show one.

Shows: `kesColorFrom`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo: a picture shown by the colours of ordinary text, as the plants of a field are grown to show one. A page of plain
// text lies over a picture - Mount Fuji at dawn over a lake, here drawn with plain shapes; a placed photograph does as well -
// and every character takes the colour the picture has where the character stands (text.kesColorFrom). Then the picture
// is hidden, and the text alone shows it. The text is still text: it can be edited, and read.
// A script alone cannot read a picture's colours at all (the DOM has no pixel), and would colour a character at a time
// with a swatch for every shade.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Picture in Text Demo", "A Picture in the Colours of Text",
    "The words below are ordinary text. Each character has taken the colour the picture had where the character stands - story.kesColorFrom(picture) - and the picture itself is hidden.");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The picture: Mount Fuji at dawn over a lake, in plain shapes, grouped - the sky in bands from deep blue down to the
// horizon's rose, a red sun at the mountain's shoulder, the mountain itself (long skirts that steepen towards a flat top),
// snow running down its gullies, mist across its foot, a dark shore of trees, and the mountain again in the water.
function ink(name, r, g, b) { return doc.colors.add({ name: name, space: ColorSpace.RGB, colorValue: [r, g, b] }); }
function shape(points, colour) {
    var s = p.polygons.add({ fillColor: colour, strokeColor: "None" });
    s.paths[0].entirePath = points;
    return s;
}
function box(top, left, bottom, right, colour) {
    return p.rectangles.add({ geometricBounds: [top, left, bottom, right], fillColor: colour, strokeColor: "None" });
}
var L = 60, T = 130, R = 535, B = 790;
var parts = [];
// The sky, and the sun in it.
// (every colour is deep enough to read as text on white paper: the pale ones of a painting would show as nearly nothing)
var HORIZON = 600, SKY = [[40, 84, 170], [62, 112, 196], [92, 144, 216], [130, 172, 226], [190, 168, 200], [238, 158, 116]];
for (var s = 0; s < SKY.length; s++)
    parts.push(box(T + (HORIZON - T) * s / SKY.length, L, T + (HORIZON - T) * (s + 1) / SKY.length, R,
                   ink("Sky " + (s + 1), SKY[s][0], SKY[s][1], SKY[s][2])));
parts.push(p.ovals.add({ geometricBounds: [212, 404, 292, 484], fillColor: ink("Sun", 236, 72, 48), strokeColor: "None" }));
// The mountain's side, from one height to another (0 at its foot, 1 at its top): it runs in evenly and rises by a power of
// the way, so the skirts are long and the last of the climb is steep.
var CX = (L + R) / 2, TOP = 300, HALF = 232, CREST = 30;
function side(dir, from, to, steps) {
    var pts = [];
    for (var i = 0; i <= steps; i++) {
        var t = from + (to - from) * i / steps;
        pts.push([CX + dir * (HALF - (HALF - CREST) * t), HORIZON - (HORIZON - TOP) * Math.pow(t, 1.9)]);
    }
    return pts;
}
// (the top is flat, with the crater's rim notched into it)
var crest = [[CX - 17, TOP + 5], [CX - 5, TOP - 2], [CX + 9, TOP + 4], [CX + 20, TOP - 1]];
parts.push(shape(side(-1, 0, 1, 14).concat(crest, side(1, 1, 0, 14)), ink("Mountain", 46, 66, 128)));
// The snow: the mountain's top down to a line, and below the line down the gullies - long teeth and short ones.
// (no white in the picture: a character that took white would be no character on white paper)
var SNOW = 0.8, teeth = [26, 10, 42, 14, 32, 8, 46, 12, 24], edge = side(1, SNOW, SNOW, 1)[0], lower = [];
for (var k = 0; k < teeth.length; k++) {
    var x = edge[0] - (2 * (edge[0] - CX)) * (k + 0.5) / teeth.length;
    lower.push([x + (edge[0] - CX) / teeth.length * 0.5, edge[1] - 6]);
    lower.push([x, edge[1] + teeth[k]]);
}
parts.push(shape(side(-1, SNOW, 1, 6).concat(crest, side(1, 1, SNOW, 6), lower), ink("Snow", 172, 194, 232)));
// Mist across the foot, in two long wisps.
var mist = ink("Mist", 204, 208, 232);
parts.push(p.ovals.add({ geometricBounds: [512, 84, 530, 318], fillColor: mist, strokeColor: "None" }));
parts.push(p.ovals.add({ geometricBounds: [540, 262, 556, 522], fillColor: mist, strokeColor: "None" }));
// The lake, the mountain in it (upside down and shorter, as water shows it), and the ripples across both.
var SHORE = 608, DEEP = 0.55;
parts.push(box(HORIZON, L, B, R, ink("Lake", 72, 132, 204)));
function mirrored(points) {
    var pts = [];
    for (var i = 0; i < points.length; i++)
        pts.push([points[i][0], SHORE + (HORIZON - points[i][1]) * DEEP]);
    return pts;
}
parts.push(shape(mirrored(side(-1, 0, 1, 14).concat(crest, side(1, 1, 0, 14))), ink("Mountain in the Lake", 54, 94, 164)));
parts.push(shape(mirrored(side(-1, SNOW, 1, 6).concat(crest, side(1, 1, SNOW, 6), lower)), ink("Snow in the Lake", 150, 178, 220)));
var ripple = ink("Ripple", 116, 168, 226);
for (var w = 0; w < 5; w++)
    parts.push(box(640 + w * 30, L + 24 + w * 9, 647 + w * 30, R - 20 - w * 14, ripple));
// The shore: a dark line of trees, their tops uneven.
var trees = [[L, SHORE + 6]];
for (var x2 = L; x2 <= R; x2 += 19)
    trees.push([x2, HORIZON - (((x2 - L) / 19) % 2 ? 16 : 7) - 4 * Math.sin(x2 / 37)]);
trees.push([R, SHORE + 6]);
parts.push(shape(trees, ink("Trees", 34, 84, 62)));
var picture = p.groups.add(parts);

// The text: plain words, small and close, filling the picture's box from edge to edge.
var words = "A field is planted with rice of several kinds, each a different green or red or near black, and from the hill beside it the plants are seen to make a picture. " +
            "Here the plants are the characters of ordinary text: each has taken the colour of the picture at the place where it stands, and nothing else about it has changed. ";
var body = "";
while (body.length < 16000) body += words;
var frame = p.textFrames.add({ geometricBounds: [T, L, B, R], contents: body });
var story = frame.parentStory;
story.pointSize = 7.5;
story.leading = 8;
story.justification = Justification.FULLY_JUSTIFIED;
// A bold sans serif face where there is one: the heavier the characters, the more of the picture they show.
var faces = ["Arial\tBold", "Helvetica\tBold", "Myriad Pro\tBold", "Yu Gothic\tBold", "Kozuka Gothic Pr6N\tB"];
for (var fi = 0; fi < faces.length; fi++) {
    var font = app.fonts.itemByName(faces[fi]);
    try { if (font.isValid && font.status == FontStatus.INSTALLED) { story.appliedFont = font; break; } } catch (e) {}
}
// Only what shows is coloured, and only what shows is kept: the words past the frame's foot are taken off.
if (frame.overflows) {
    var last = frame.characters[-1].index;
    story.characters.itemByRange(last + 1, story.characters.length - 1).remove();
}

// The picture and the black text over it; then the text in the picture's colours; then the picture hidden.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    app.kesShowNow(900);
    story.kesColorFrom(picture, 8);
    app.kesShowNow(900);
    picture.visible = false;
    app.kesShowNow(900);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-ripples-in-text.jsx

A demo that moves: ripples spread through a block of ordinary text, as from drops that fall into still water.

Shows: `kesStyleEach`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: ripples spread through a block of ordinary text, as from drops that fall into still water. The words
// do not move; every character is given its colour by a formula of WHERE IT STANDS (text.kesStyleEach's x and y - the
// middle of the character's place, from the left and up from the bottom of the box round the text) and of the time: how
// far it is from where a drop fell, and whether the ring that spreads from there is passing it. The time is the one number
// that changes from picture to picture (app.kesShowNow) - the colours change, and the rings are seen to spread.
// A script alone would read every character's place and set its colour by hand, a swatch for every shade; here the places
// are the formula's own names, neighbours of one shade go in one command, and the shades are unnamed colours, each made
// once.
// needs: Kohaku InDesign MCP

// The water's colour: a hue, in degrees round the colour wheel - 200 blue, 170 sea green, 290 purple, 20 orange.
var HUE = 200;
// The drops: where each falls - across and up, as parts of the block (0 to 1) - and when (0 to 1 through the demo).
var DROPS = [[0.32, 0.62, 0.0], [0.72, 0.30, 0.38]];

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Ripples in Text Demo", "Ripples in Text",
    "The words below stand still. Every character is given its colour again for every picture, by where it stands and by the time - story.kesStyleEach(\"... x ... y ...\") - and rings are seen to spread from where two drops fell.");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The block of text: plain words, bold where a bold face is, filling a square frame and no more.
var words = "Still water shows whatever falls into it: a ring spreads from the place, and a second ring behind the first, and where two rings meet they cross and go on. ";
var body = "";
while (body.length < 2000) body += words;
var frame = p.textFrames.add({ geometricBounds: [150, 60, 625, 535], contents: body });
var story = frame.parentStory;
story.pointSize = 16;
story.leading = 19;
story.justification = Justification.FULLY_JUSTIFIED;
var faces = ["Arial\tBold", "Helvetica\tBold", "Myriad Pro\tBold", "Yu Gothic\tBold", "Kozuka Gothic Pr6N\tB"];
for (var fi = 0; fi < faces.length; fi++) {
    var font = app.fonts.itemByName(faces[fi]);
    try { if (font.isValid && font.status == FontStatus.INSTALLED) { story.appliedFont = font; break; } } catch (e) {}
}
// (what the frame does not hold is taken off: a formula that reads where a character stands needs every one laid out)
if (frame.overflows)
    story.characters.itemByRange(frame.characters[-1].index + 1, story.characters.length - 1).remove();

// The formula, for the time T (0 to 1 through the demo). For each drop:
//  d: how far the character is from where the drop fell, in points; front: how far the first ring has spread by now;
//  k: how high the water stands there - a wave WAVE points long behind the front (long enough for a crest to be some
//  lines of text thick: a thinner one is lost among the lines), two waves deep, weaker the further it has spread, and
//  nothing before the drop falls or ahead of the front.
// The highest of the drops' waves is the character's: in five shades, from the pale grey of still water to the water's
// colour, deep.
var SPEED = 620, WAVE = 170;
function drop(n, d) {
    return "d# = sqrt((x - " + d[0] + "*w)^2 + (y - " + d[1] + "*h)^2); back# = SPEED*(T - " + d[2] + ") - d#; " +
           "k# = if(and(back# > 0, back# < 2*WAVE), (0.5 - 0.5*cos(2*pi*back#/WAVE))*exp(-d#/600), 0); ";
}
var formula = "", highest = "0";
for (var n = 0; n < DROPS.length; n++) {
    formula += drop(n, DROPS[n]).replace(/#/g, String(n));
    highest = "max(" + highest + ", k" + n + ")";
}
formula += "s = round(5*" + highest + ")/5; hue = HUE; sat = 100*s; bri = 78 - 18*s";
formula = formula.replace(/SPEED/g, String(SPEED)).replace(/WAVE/g, String(WAVE)).replace(/HUE/g, String(HUE));

// 80 pictures. Preview while it runs, so no frame edges or guides are in the picture; the window's own mode comes back
// afterwards, whatever happens.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode, frames = 80;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    for (var k = 0; k <= frames; k++) {
        story.kesStyleEach(formula.replace(/\bT\b/g, (1.5 * k / frames).toFixed(4)));
        app.kesShowNow();
    }
    // What the document is left with: the rings in full spread (the movement's own last picture is still water again,
    // nearly all of one grey - a page that shows nothing of what it did).
    story.kesStyleEach(formula.replace(/\bT\b/g, "0.7500"));
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-sierpinski-text.jsx

A demo that moves: one line of text folded into Sierpinski's triangle.

Shows: `kesPlot`, `kesDrawPart`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: one line of text folded into Sierpinski's triangle. A pen draws the triangle - one line that never
// crosses itself, the arrowhead curve, grown from rules by pageItem.kesPlot - a line of text is set along it, the line fades
// and the text alone is the triangle; then the text unfolds into one straight line that can be read, folds back, and breathes.
// The angle of the curve's turns is the only number that changes (60 the triangle, 0 a straight line); for every angle the
// script walks the same turtle itself to learn where the line ends, and writes the rules so that its two ends lie level and
// the picture stays on the page.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 on its side in points, named after the demo without saving it, its heading saying what it
// shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "842pt", pageHeight: "595pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [24, 36, 92, 806], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Sierpinski Text Demo", "One Line of Text, Folded into a Triangle",
    "The text stands on one path that never crosses itself - the arrowhead curve, grown from rules by item.kesPlot(\"start: F; " +
    "F -> G-F-G; G -> F+G+F; angle = 60; depth = 5\", scale). The angle of its turns is the only number that changes: at 0 the text " +
    "is one straight line, at 60 Sierpinski's triangle comes back.");
var page = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);
var ice = doc.colors.add({ name: "kes ice", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [40, 110, 200] });

var DEPTH = 5;                      // 3^5 = 243 steps; the triangle's side is 2^5 = 32 of them
var START_X = 154, BASE_Y = 565;    // where the line's first end stays (the triangle's lower left corner); the second lies level with it, to its right
var UNIT = 16.7;                    // points a step is, at most: the triangle, 32 steps wide, stands in the middle of the page
// The most the picture reaches: to the right and to the left (places on the page), above the line between its ends - below the
// heading - and below it.
var RIGHT = 822, LEFT = 15, HIGHEST = 465, LOWEST = 22;
var SIZE = 8;                       // the text's size
var WORDS = "This is one line of text. It is set along a single path that never crosses itself, and yet the path draws " +
    "Sierpinski's triangle: a triangle of triangles, each with a triangle missing from its middle. Pull the path straight and " +
    "the text is an ordinary line; turn it by sixty degrees at every step, this way and that, and the triangle comes back. ";

// The rows of the rules, written out DEPTH times - the turtle's steps.
function row(mirrored) {
    var f = mirrored ? "G+F+G" : "G-F-G", g = mirrored ? "F-G-F" : "F+G+F", text = "F";
    for (var d = 0; d < DEPTH; d++) {
        var next = [];
        for (var i = 0; i < text.length; i++) {
            var c = text.charAt(i);
            next.push(c == "F" ? f : (c == "G" ? g : c));      // (an ExtendScript ternary inside another needs its brackets)
        }
        text = next.join("");
    }
    return text;
}
var ROWS = [row(false), row(true)];

// The places the turtle visits for this angle (y up, + a turn to the left), setting off from 0, 0 along x.
function walk(angle, mirrored) {
    var steps = ROWS[mirrored ? 1 : 0], x = 0, y = 0, heading = 0, turn = angle * Math.PI / 180, places = [[0, 0]];
    for (var i = 0; i < steps.length; i++) {
        var c = steps.charAt(i);
        if (c == "+")
            heading += turn;
        else if (c == "-")
            heading -= turn;
        else {
            x += Math.cos(heading);
            y += Math.sin(heading);
            places.push([x, y]);
        }
    }
    return places;
}

// With the line's two ends level: which way the second lay from the first, how far the line reaches from its first end - to
// the right, to the left, above the way between the ends and below it - and how high it stands on the whole.
function reach(angle, mirrored) {
    var places = walk(angle, mirrored), end = places[places.length - 1];
    var way = Math.atan2(end[1], end[0]), c = Math.cos(way), s = Math.sin(way);
    var r = { way: way, right: 0, left: 0, above: 0, below: 0, middle: 0 };
    for (var i = 0; i < places.length; i++) {
        var across = places[i][0] * c + places[i][1] * s, up = -places[i][0] * s + places[i][1] * c;
        r.right = Math.max(r.right, across);
        r.left = Math.max(r.left, -across);
        r.above = Math.max(r.above, up);
        r.below = Math.max(r.below, -up);
        r.middle += up / places.length;
    }
    return r;
}

// The triangle is to stand above the line between its two ends.
var MIRRORED = reach(60, false).middle < 0;

// The rules for this angle, and the scale that keeps the picture on the page.
function rules(angle) {
    var r = reach(angle, MIRRORED);
    var f = MIRRORED ? "G+F+G" : "G-F-G", g = MIRRORED ? "F-G-F" : "F+G+F";
    var text = "heading = " + (-r.way * 180 / Math.PI).toFixed(5) + "; start: F; F -> " + f + "; G -> " + g +
               "; angle = " + angle.toFixed(5) + "; depth = " + DEPTH;
    var scale = Math.min(UNIT, (RIGHT - START_X) / r.right, (START_X - LEFT) / Math.max(r.left, 1e-9),
                         HIGHEST / Math.max(r.above, 1e-9), LOWEST / Math.max(r.below, 1e-9));
    return [text, scale];
}

function ease(u) {
    return u * u * (3 - 2 * u);
}

// A line whose box's middle is where the rules' 0, 0 goes.
function holder(colour) {
    var item = page.graphicLines.add();
    item.geometricBounds = [BASE_Y - 5, START_X - 5, BASE_Y + 5, START_X + 5];
    // (The weight first: a weight given to an item whose stroke is None gives it a black stroke - InDesign's own way.)
    item.strokeWeight = 0.5;
    item.strokeColor = colour;
    return item;
}

// One part of the film: draw(u) with u from 0 to 1 by the clock, a picture each time - a part takes its seconds however long
// a picture takes to draw.
function play(seconds, draw) {
    var start = new Date().getTime();
    for (;;) {
        var u = Math.min(1, (new Date().getTime() - start) / (seconds * 1000));
        if (draw)
            draw(u);
        app.kesShowNow(40);
        if (u >= 1)
            return;
    }
}

var line = holder(ice);             // the line the pen draws
var words = holder("None");         // the same path, unseen, with the text on it
var whole = rules(60);
line.kesPlot(whole[0], whole[1]);
words.kesPlot(whole[0], whole[1]);
var lineOfText = "";
for (var k = 0; k < 6; k++)
    lineOfText += WORDS;
var onPath = words.textPaths.add({ contents: lineOfText });
onPath.parentStory.pointSize = SIZE;

function fold(angle) {
    var r = rules(angle);
    words.kesPlot(r[0], r[1]);
}

var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    words.kesDrawPart(0, 0);
    play(5, function (u) { line.kesDrawPart(0, Math.max(0.002, ease(u))); });      // 1. the pen draws the triangle
    play(6, function (u) { words.kesDrawPart(0, u); });                            // 2. the text is set along it
    play(1.2, function (u) { line.strokeTint = 100 - 100 * u; });                   // 3. the line fades
    line.remove();
    play(1);
    play(7, function (u) { fold(60 * (1 - ease(u))); });                            // 4. it unfolds into a straight line,
    play(2);                                                                        //    rests,
    play(7, function (u) { fold(60 * ease(u)); });                                  //    folds back,
    play(5, function (u) { fold(60 - 6 * Math.sin(4 * Math.PI * u) * (1 - u)); });  //    and breathes
    fold(60);
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-snowflake-text.jsx

A demo that moves: the word Snowflake set round Koch's snowflake.

Shows: `kesPlot`, `kesRoundPath`, `kesDrawPart`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: the word Snowflake set round Koch's snowflake. A pen draws the outline, the text is set along it, the
// outline fades - the text alone is the flake, nothing filled - and then its shape changes: snowflake, triangle, the snowflake
// turned inward, and back, the text riding the rim (more of it shows as the rim grows longer). The outline is grown from rules
// (pageItem.kesPlot), and the text does not stand on it but on a copy with its corners rounded (kesRoundPath(radius, outline)
// - the outline's paths rounded and given to the item that holds the text), and centred on that path: the letters keep apart
// at the corners. A script alone would work out every corner itself, and round none of them.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Snowflake Text Demo", "Snowflake, in Words",
    "The word set round Koch's snowflake, grown from rules (item.kesPlot), on a copy of its outline with the corners rounded - " +
    "words.kesRoundPath(7, outline) - so the letters keep apart. Then the shape changes, the text on its rim.");
var page = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);
var ice = doc.colors.add({ name: "kes ice", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [40, 110, 200] });

var SIDE = 470, DEPTH = 3, MIDDLE_X = 297.6, MIDDLE_Y = 470;
// How far the snowflake turns inward at the most, against Koch's own bump (1): turned inward whole, its waists pinch almost
// shut. Outward it goes the whole way.
var INWARD = 0.6;
var SIZE = 9;               // the text's size
var ROUND = 7;              // how round the corners under the text are, in points (0: sharp)
var WORDS = "";
for (var w = 0; w < 130; w++)
    WORDS += "Snowflake ";

// The triangle stands on its base: the turtle sets off from its lower left corner, heading 60 degrees up. With a scale, the
// rules' 0, 0 - where the turtle sets off - stands on the middle of the item's box: a small box there.
var x0 = MIDDLE_X - SIDE / 2, y0 = MIDDLE_Y + SIDE / (2 * Math.sqrt(3));

function holder(stroke) {
    var item = page.rectangles.add({ geometricBounds: [y0 - 5, x0 - 5, y0 + 5, x0 + 5] });
    item.fillColor = "None";
    // (The weight first: a weight given to an item whose stroke is None gives it a black stroke - InDesign's own way.)
    item.strokeWeight = 0.6;
    item.strokeColor = stroke;
    return item;
}

// TWO ITEMS. The outline is plotted, and stays the picture of its rules. The text's item is given the outline's paths,
// rounded - an item whose own paths were rounded is no longer its rules' picture, and plotted again it would stand somewhere
// else each time.
var outline = holder(ice);
var words = holder("None");

// The rules for a bump of size r (1 Koch's, 0 none, below 0 inward), and the scale that keeps a side SIDE points long.
function koch(r) {
    var size = Math.abs(r);
    if (size < 0.004)
        return ["heading = 60; start: F--F--F; angle = 60; depth = 0", SIDE];
    var bump = (r > 0) ? "F+<F--F>+F" : "F-<F++F>-F";
    return ["heading = 60; start: F--F--F; F -> " + bump + "; angle = 60; ratio = " + (1 / size).toFixed(6) + "; depth = " + DEPTH,
            SIDE / Math.pow(2 + size, DEPTH)];
}

// The outline for a bump of size r, and under the text the same with its corners rounded.
function shape(r) {
    var rules = koch(r);
    outline.kesPlot(rules[0], rules[1]);
    words.kesRoundPath(ROUND, outline);
}

function ease(u) {
    return u * u * (3 - 2 * u);
}

// One part of the film: draw(u) with u from 0 to 1 by the clock, a picture each time - a part takes its seconds however long
// a picture takes to draw.
function play(seconds, draw) {
    var start = new Date().getTime();
    for (;;) {
        var u = Math.min(1, (new Date().getTime() - start) / (seconds * 1000));
        if (draw)
            draw(u);
        app.kesShowNow(40);
        if (u >= 1)
            return;
    }
}

function change(u) {
    var r = Math.cos(2 * Math.PI * u);
    shape(r < 0 ? -INWARD * Math.pow(-r, 0.8) : Math.pow(r, 0.8));
    // Stopped at once should the text ever leave the page, rather than run on off it.
    var b = words.geometricBounds;
    if (!(b[1] > -100 && b[1] < 700 && b[0] > -100 && b[0] < 950))
        throw new Error("The text has left the page: it stands at " + b.join(", ") + ". Nothing else was changed.");
}

shape(1);
var onPath = words.textPaths.add({ contents: WORDS });
onPath.parentStory.pointSize = SIZE;
onPath.textAlignment = TextTypeAlignments.CENTER_TEXT_ALIGNMENT;

var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    words.kesDrawPart(0, 0);
    play(4, function (u) { outline.kesDrawPart(0, Math.max(0.002, ease(u))); });   // 1. the pen draws the outline
    outline.kesDrawPart(0, 1);
    play(5, function (u) { words.kesDrawPart(0, u); });                            // 2. the text is set along it
    play(1.5, function (u) { outline.strokeTint = 100 - 100 * u; });                // 3. the outline fades
    outline.strokeColor = "None";
    play(0.8);
    play(11, change);                                                               // 4. its shape changes, the text on its rim
    play(11, change);
    shape(1);
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-soft-letters.jsx

A demo that moves: a new document where large square letters turn soft, then melt: they sag, run down the page in drops and sink into themselves, as wax does.

Shows: `kesRoundPath`, `kesWarp`, `kesWorkOut`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a new document where large square letters turn soft, then melt: they sag, run down the page in drops and
// sink into themselves, as wax does. The word is made into outlines (text.createOutlines - one compound path, every letter
// and every hole a path of its own), and a copy of them is given the outlines rounded more and more
// (pageItem.kesRoundPath(radius, original) - the two-dimensional kin of smoothing a mesh of polygons), then moved by a
// formula of where each place of the path is (pageItem.kesWarp(formula, rounded)): down, most at a letter's foot and in
// drops along the line, the top sinking after it, the whole spreading. app.kesShowNow(40) draws each picture, in Preview.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Soft Letters Demo", "Square Letters Turned Soft",
    "The grey outlines are the letters as they were set. The black copy is given them rounded more and more - soft.kesRoundPath(radius, original) - and then melted by a formula: soft.kesWarp(\"dy = ...; dx = ...\", rounded).");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The word, large; its outlines one compound path. The frame of text is kept out of the way, unseen.
var frame = p.textFrames.add({ geometricBounds: [150, 40, 330, 555], contents: "SOFT" });
frame.parentStory.pointSize = 150;
frame.parentStory.justification = Justification.CENTER_ALIGN;
var original = frame.createOutlines(false)[0];
frame.visible = false;
original.properties = { fillColor: "None", strokeColor: "Black", strokeTint: 35, strokeWeight: 0.5 };
var rounded = original.duplicate();                 // the letters rounded as far as they go, to be warped from
rounded.visible = false;
var soft = original.duplicate();                    // the one that is seen to change
soft.properties = { fillColor: "Black", strokeColor: "None" };
soft.move(undefined, [0, 300]);
original.move(undefined, [0, 300]);
rounded.move(undefined, [0, 300]);

// 40 pictures of rounding, the radius eased from 0 to 9 points; then 110 of melting: the letters go on rounding (to 24
// points), their feet run down the page in drops, their tops sink and their bodies spread. Each picture is made from the
// shape before it changed, not from the picture before.
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
var radii = app.kesWorkOut("r = 9*ease(u)", 41), melts = app.kesWorkOut("m = easein(u)", 111);
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    app.kesShowNow();
    for (var k = 1; k <= 40; k++) {
        soft.kesRoundPath(radii[k + 1][0], original);
        app.kesShowNow(40);
    }
    for (k = 1; k <= 110; k++) {
        var m = melts[k + 1][0];
        rounded.kesRoundPath(9 + 15 * m, original);
        // f is 1 at a letter's foot and 0 at its top. drip: down, most at the foot, in drops along the line. sink: the top
        // comes down after it. dx: the whole spreads from its middle, most at the foot, and sways a little as it goes.
        soft.kesWarp("m = " + m.toFixed(4) + "; f = 1 - max(0, min(1, y/h)); drip = 190*m^2*f^2*(0.25 + 0.75*max(0, sin(x/9))^2); "
                    + "sink = 0.5*h*m*(1 - f)^1.5; dy = -drip - sink; dx = 0.1*w*m*((x - w/2)/w)*f + 3*m*sin(y/12 + x/50)", rounded);
        app.kesShowNow(40);
    }
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-solid-letters.jsx

A demo that moves: a word made into outlines becomes a solid - pushed back into the page, turned in space - turns round once and over once, and lies flat again.

Shows: `kesSolid`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: a word made into outlines becomes a solid - pushed back into the page, turned in space - turns round once
// and over once, and lies flat again. Every picture is one call: group.kesSolid(word, thickness, [spin, tip, roll], zoom,
// distance) works out which walls of the letters the eye sees, and the face, and draws them into the group's own path items, back
// to front - the face in the word's fill, the walls in its stroke colour at a tint from the light (from the upper left, before
// the page). No item is made or reordered while it moves: before it, the group is asked each pose while it is too small - the
// refusal says how many parts the pose takes, and nothing is drawn - then grown to the most (the group doubled, one duplicate a
// step, and the extra items taken off).
// A script alone would work out every wall of every letter, sort them by their depth and light them, for every picture.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var WORD = "Solid", SIZE = 150, THICK = 36, DISTANCE = 900;     // the word, its size and depth in points; how far the eye is

// (The heading's frame holds four lines of this: a longer one ran over it - 11 characters overset, 2026-11-16's first run.)
var doc = demoDocument("Solid Letters Demo", "Letters Made Solid",
    "Each picture is one call - group.kesSolid(word, thickness, [spin, tip, roll], 1, distance): the walls and the face the " +
    "eye sees, drawn into one group's path items back to front and lit from the upper left.");
var page = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);
var face = doc.colors.add({ name: "kes ember", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [235, 120, 50] });
var side = doc.colors.add({ name: "kes ember deep", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [125, 45, 20] });

// The word made into outlines: its fill is the solid's face, its stroke colour the walls'. It stays where it is, hidden - the solid
// is drawn where it stands.
var typed = page.textFrames.add({ geometricBounds: [330, 20, 560, 575], contents: WORD });
typed.parentStory.pointSize = SIZE;
typed.parentStory.justification = Justification.CENTER_ALIGN;
// Myriad Pro Bold comes with InDesign (its own fonts): few curves, so few walls a picture.
try { typed.parentStory.appliedFont = "Myriad Pro\tBold"; } catch (e) {}
var word = typed.createOutlines(true)[0];
word.fillColor = face;
word.strokeColor = side;
word.visible = false;

// The group the solid is drawn into: two path items to begin with (a group holds two at the least).
var group = page.groups.add([page.rectangles.add({ geometricBounds: [0, 0, 1, 1] }), page.rectangles.add({ geometricBounds: [0, 0, 1, 1] })]);
group.splineItems.everyItem().strokeColor = "None";

// The group grown to `count` path items: doubled - the group duplicated, the two grouped, each taken apart inside the new one (an
// item of a group duplicated alone lands on the spread, not in the group) - and the items over the count taken off.
function grow(count) {
    while (group.splineItems.length < count) {
        var copy = group.duplicate();
        var both = page.groups.add([group, copy]);
        group.ungroup();
        copy.ungroup();
        group = both;
    }
    var items = group.splineItems;
    if (items.length > count)
        items.itemByRange(count, items.length - 1).remove();
}
// How many parts the solid takes at a thickness and a pose: a group with fewer items is refused in words that say it ("the solid
// has N parts and this group M path items"), and nothing is drawn; one that can take them draws them.
function partsOf(thick, pose) {
    try {
        return group.kesSolid(word, thick, pose, 1, DISTANCE);
    } catch (e) {
        var m = /has (\d+) parts/.exec(e.message);
        if (!m)
            throw e;
        return +m[1];
    }
}
// One picture: the solid at a thickness and a pose - and should a pose between the ones asked before take more parts than the
// group has, the group grows to them first.
function solid(thick, pose) {
    var parts = partsOf(thick, pose);
    if (parts > group.splineItems.length) {
        grow(parts);
        partsOf(thick, pose);
    }
}

function ease(u) {
    return u * u * (3 - 2 * u);
}

// One part of the film: draw(u) with u from 0 to 1 by the clock, a picture each time - a part takes its seconds however long
// a picture takes to draw.
function play(seconds, draw) {
    var start = new Date().getTime();
    for (;;) {
        var u = Math.min(1, (new Date().getTime() - start) / (seconds * 1000));
        if (draw)
            draw(u);
        app.kesShowNow(40);
        if (u >= 1)
            return;
    }
}

var SPIN = 35, TIP = 18;        // the pose the solid is turned to before it goes round
function push(u) {              // pushed back into the page while it turns a little: the walls come out of the face
    var e = ease(u);
    solid(THICK * e, [SPIN * e, TIP * e]);
}
function round(u) {             // once round its upright axis
    solid(THICK, [SPIN + 360 * ease(u), TIP]);
}
function over(u) {              // once over its level axis - the top goes away, the bottom comes up
    solid(THICK, [SPIN, TIP + 360 * ease(u)]);
}
function flat(u) {              // back to the page: the face alone again
    var e = 1 - ease(u);
    solid(THICK * e, [SPIN * e, TIP * e]);
}

var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    // The most parts a picture takes, asked of the group while it has two items (refused: nothing drawn) - every 15 degrees round
    // and over, and the way in - and the group grown to that and a few more, before the film.
    var most = partsOf(0, [0]);
    for (var k = 1; k <= 4; k++)
        most = Math.max(most, partsOf(THICK * k / 4, [SPIN * k / 4, TIP * k / 4]));
    for (var a = 0; a < 360; a += 15) {
        most = Math.max(most, partsOf(THICK, [SPIN + a, TIP]));
        most = Math.max(most, partsOf(THICK, [SPIN, TIP + a]));
    }
    grow(most + 6);
    solid(0, [0]);              // the face alone: the word as it was, flat
    play(1.2);                  // the word, flat
    play(3, push);              // 1. pushed back into the page: a solid
    play(10, round);            // 2. once round
    play(10, over);             // 3. once over
    play(3, flat);              // 4. flat again
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-story-direction.jsx

A demo: the same words set three ways on one page - vertical with the Roman letters upright, vertical with them on their side, and from right to left - each set before the eyes (app.kesShowNow).

Shows: `kesVertical`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo: the same words set three ways on one page - vertical with the Roman letters upright, vertical with them on their
// side, and from right to left - each set before the eyes (app.kesShowNow). Everything set is InDesign's own: the story's
// orientation (story.kesVertical - on a Story in every language version of InDesign; InDesign's own storyOrientation is in
// a Japanese InDesign's scripting only), its Japanese composer and "rotate Roman in vertical text" for the upright letters,
// and for right to left its World-Ready composer with the paragraphs' and the characters' direction. The document keeps
// nothing of this plug-in.
// (Made and run on a Japanese InDesign. On other language versions it is not yet measured.)
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 92, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Story Direction Demo", "The Way a Story Runs",
    "The same words three ways: vertical with the Roman letters upright, vertical with them on their side, and from right to left. Everything set is InDesign's own.");
var p = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);

// The words: Roman letters and figures, and a few Japanese ones (by their codes).
var japanese = String.fromCharCode(0x7E26, 0x306B, 0x7D44, 0x3080, 0x6587, 0x7AE0, 0x3082);
var words = "THE RAIN FALLS DOWN and so do these words, 123 of them.\r" + japanese + " one under another.";
function caption(top, left, text) {
    // (as wide as the page allows: a caption that does not fit is a red mark on a page meant to be looked at)
    var c = p.textFrames.add({ geometricBounds: [top, left, top + 16, Math.min(535, left + 470)], contents: text });
    c.parentStory.pointSize = 9;
}
function frame(bounds) {
    var f = p.textFrames.add({ geometricBounds: bounds, contents: words, strokeColor: "Black", strokeWeight: 0.25 });
    f.parentStory.pointSize = 16;
    f.textFramePreferences.insetSpacing = [6, 6, 6, 6];
    return f.parentStory;
}
// A value InDesign's scripting has a name for in some language versions only: by that name where it is there, and the way
// an IDML file names it (app.kesSetIdmlValue) where it is not.
function put(object, name, idmlName, value) {
    try { object[name] = value; return true; } catch (e) {}
    try { app.kesSetIdmlValue(object, idmlName, value); return true; } catch (e2) { return false; }
}

caption(96, 60, "kesVertical, the Roman letters upright");
var a = frame([114, 60, 370, 280]);
app.kesShowNow(700);
a.kesVertical = true;
try { a.composer = "$ID/HL Composer J"; } catch (e) {}
put(a.texts[0], "rotateSingleByteCharacters", "RotateSingleByteCharacters", true);
app.kesShowNow(900);

caption(96, 310, "kesVertical, the Roman letters on their side");
var b = frame([114, 310, 370, 530]);
app.kesShowNow(700);
b.kesVertical = true;
app.kesShowNow(900);

caption(400, 60, "from right to left: the World-Ready composer, and the characters' direction");
var c = frame([418, 60, 540, 530]);
app.kesShowNow(700);
c.composer = "$ID/HL Composer Optyca";
c.paragraphDirection = ParagraphDirectionOptions.RIGHT_TO_LEFT_DIRECTION;
c.characterDirection = CharacterDirectionOptions.RIGHT_TO_LEFT_DIRECTION;
c.justification = Justification.RIGHT_ALIGN;
app.kesShowNow(900);
```

</details>

### demo-turning-shapes.jsx

A demo that moves: flat shapes turned in space.

Shows: `kesTurn`, `kesPlot`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: flat shapes turned in space. Koch's snowflake spins like a coin, a ring of text tips back and turns - the text
// turned over while the ring shows its back - and a word made into outlines turns round its upright axis and then over backwards,
// into the depth - and then all three at once, and each comes back flat. Every picture is one call:
// item.kesTurn([spin, tip, roll], zoom, undefined, distance) gives the item's path what the eye sees of its flat shape turned
// so, from a distance where what is nearer is larger. The item keeps its flat shape, so every turn is of that one: the loop
// turns it round and round with no drift, and whole turns give it back exactly. The text stays on the ring as it turns.
// A script alone would work out every point of every path itself, for every picture.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Turning Shapes Demo", "Shapes Turned in Space",
    "Each picture is one call - item.kesTurn([spin, tip, roll], zoom, undefined, distance) - the item's flat shape turned and " +
    "seen from 900 points away. The flat shape stays with the item, so whole turns give it back exactly; the text keeps to its ring.");
var page = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);
var ice = doc.colors.add({ name: "kes ice", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [40, 110, 200] });
var ember = doc.colors.add({ name: "kes ember", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [225, 105, 40] });
var slate = doc.colors.add({ name: "kes slate", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [70, 80, 95] });

var DISTANCE = 900;         // how far the eye is from each shape's middle, in points: nearer parts look larger

// 1. KOCH'S SNOWFLAKE, grown from rules: the turtle sets off from the triangle's lower left corner, 60 degrees up; with a
// scale the rules' 0, 0 stands on the middle of the item's box - a small box there.
var SIDE = 250, FLAKE_X = 297.6, FLAKE_Y = 320, DEPTH = 3;
var fx = FLAKE_X - SIDE / 2, fy = FLAKE_Y + SIDE / (2 * Math.sqrt(3));
var flake = page.rectangles.add({ geometricBounds: [fy - 5, fx - 5, fy + 5, fx + 5] });
flake.fillColor = "None";
// (The weight first: a weight given to an item whose stroke is None gives it a black stroke - InDesign's own way.)
flake.strokeWeight = 1.2;
flake.strokeColor = ice;
flake.kesPlot("heading = 60; start: F--F--F; F -> F+<F--F>+F; angle = 60; ratio = 1; depth = " + DEPTH, SIDE / Math.pow(3, DEPTH));

// 2. A RING OF TEXT: an oval, its own text path all round it.
var RING_X = 165, RING_Y = 640, RING_R = 92;
var ring = page.ovals.add({ geometricBounds: [RING_Y - RING_R, RING_X - RING_R, RING_Y + RING_R, RING_X + RING_R] });
ring.fillColor = "None";
ring.strokeWeight = 0.5;
ring.strokeColor = slate;
ring.strokeTint = 40;
var RING_TEXT = "";
for (var w = 0; w < 4; w++)
    RING_TEXT += "TURNING \u00B7 IN \u00B7 SPACE \u00B7 ";
var onRing = ring.textPaths.add({ contents: RING_TEXT });
onRing.parentStory.pointSize = 10.5;
onRing.parentStory.fillColor = slate;
onRing.parentStory.justification = Justification.FULLY_JUSTIFIED;    // spread all round the ring, not three quarters of it
// Edge on, the ring's path is shorter than its text: the paragraph composer would then break the text into two lines of a length
// and show only the first - half the letters gone at once. The single-line composer keeps every word that fits.
try { onRing.parentStory.composer = "$ID/HL Single"; } catch (e) {}  // a composer this InDesign lacks: its own default stays

// 3. A WORD MADE INTO OUTLINES: one item, its letters' paths.
var typed = page.textFrames.add({ geometricBounds: [570, 330, 720, 570], contents: "Turn" });
typed.parentStory.pointSize = 104;
typed.parentStory.justification = Justification.CENTER_ALIGN;
var word = typed.createOutlines(true)[0];
word.fillColor = ember;
word.strokeColor = "None";

function ease(u) {
    return u * u * (3 - 2 * u);
}

// One part of the film: draw(u) with u from 0 to 1 by the clock, a picture each time - a part takes its seconds however long
// a picture takes to draw.
function play(seconds, draw) {
    var start = new Date().getTime();
    for (;;) {
        var u = Math.min(1, (new Date().getTime() - start) / (seconds * 1000));
        if (draw)
            draw(u);
        app.kesShowNow(40);
        if (u >= 1)
            return;
    }
}

// Each shape's turn at u (0 to 1): whole turns at u = 1, so each part ends where it began - flat.
function coin(u) {          // the snowflake spins twice round its upright axis, tipping a little on the way
    flake.kesTurn([720 * ease(u), 16 * Math.sin(Math.PI * u)], 1, undefined, DISTANCE);
}
function tipped(u) {        // the ring tips back, turns once round, and stands up again
    ring.kesTurn([360 * ease(u), 62 * Math.sin(Math.PI * u)], 1, undefined, DISTANCE);
}
function depth(u) {         // the word turns once round its upright axis, and then once over backwards - into the depth both times
    if (u < 0.5)
        word.kesTurn([360 * ease(2 * u), 0], 1, undefined, DISTANCE);
    else
        word.kesTurn([0, 360 * ease(2 * u - 1)], 1, undefined, DISTANCE);
}
function together(u) {      // all three at once, each its own way
    flake.kesTurn([720 * u, 22 * Math.sin(2 * Math.PI * u), 0], 1, undefined, DISTANCE);
    ring.kesTurn([-360 * u, 55 * Math.sin(Math.PI * u)], 1, undefined, DISTANCE);
    word.kesTurn([360 * u, 360 * u, 0], 1, undefined, DISTANCE);    // round and over at once: it tumbles
}

var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    play(1.2);                  // the three shapes, flat
    play(6, coin);              // 1. the snowflake spins like a coin
    play(6, tipped);            // 2. the ring of text tips back and turns
    play(8, depth);             // 3. the word turns into the depth: round, then over
    play(9, together);          // 4. all three at once
    flake.kesTurn(0);          // whole turns: each is its flat shape again, exactly
    ring.kesTurn(0);
    word.kesTurn(0);
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### demo-unused-styles.jsx

A demo: a new document with paragraph styles in use, styles no text uses, and unused ones something else still names - for delete-unused-paragraph-styles.jsx, run after it, to list what can go and what stays, and why.

Shows: `kesUseCount`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo: a new document with paragraph styles in use, styles no text uses, and unused ones something else still names - for
// delete-unused-paragraph-styles.jsx, run after it, to list what can go and
// what stays, and why. The page says which is which.
// needs: Kohaku InDesign MCP; then delete-unused-paragraph-styles.jsx

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 140, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 10;
    head.parentStory.paragraphs[0].pointSize = 20;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Unused Styles Demo", "Delete Unused Paragraph Styles",
    "This document's paragraph styles: Heading and Body are used. Old Heading and Archive / Quote are used by nothing - the list " +
    "offers them. Body Base (Body's Based On), After Heading (Heading's Next Style) and Caption (the Photo object style's) are used " +
    "by no text but named by something kept - they stay, and the list says why. In a book, a style used in any document is kept " +
    "in all of them.");
var styles = doc.paragraphStyles;
var base = styles.add({ name: "Body Base", pointSize: 11 });
var after = styles.add({ name: "After Heading" });
var heading = styles.add({ name: "Heading", pointSize: 18, nextStyle: after });
var body = styles.add({ name: "Body", basedOn: base });
var caption = styles.add({ name: "Caption", pointSize: 8 });
styles.add({ name: "Old Heading", pointSize: 24 });
doc.paragraphStyleGroups.add({ name: "Archive" }).paragraphStyles.add({ name: "Quote" });
doc.objectStyles.add({ name: "Photo", enableParagraphStyle: true, appliedParagraphStyle: caption });
var text = doc.pages[0].textFrames.add({ geometricBounds: [170, 36, 400, 559],
    contents: "A heading in Heading\rBody text in Body, which is based on Body Base.\rMore body text." });
text.parentStory.paragraphs[0].appliedParagraphStyle = heading;
text.parentStory.paragraphs[1].appliedParagraphStyle = body;
text.parentStory.paragraphs[2].appliedParagraphStyle = body;
doc.layoutWindows[0].zoom(ZoomOptions.FIT_PAGE);
```

</details>

### demo-words-in-the-grass.jsx

A demo that moves: words in the grass.

Shows: `kesPlot`, `kesDrawPart`, `kesPutEach`, `kesFall`, `kesShowNow`, `kesName`

<details><summary>Code</summary>

```javascript
// A demo that moves: words in the grass. The grass of Grass in the Wind sways and comes to rest; a line of a poem grows along
// each of its longest branches; the grass itself fades, and the words alone are the grass; the wind rises and the words sway
// with it; then it drops, and every letter lets go and falls to the ground, where they pile up.
// The grass is ONE item of some two thousand lines - a branch each - and InDesign puts no text on an item of several lines.
// So each long branch is copied to a line of its own (pathItem.entirePath, from the grass's paths in the order the rules
// drew them - the same branch has the same number in every picture), and the words stand on that line. Once grown, each
// line's words are made into outlines where they stand - ONE item a line - which sway as shapes, turned about where they
// begin as their branch turns (app.kesPutEach: every line in one call), and fall: app.kesFall lets each fall apart, letter
// by letter.
// needs: Kohaku InDesign MCP

// The demo's document's name - the demo's own, so its window says which demo it is; "... 2" while a document of that name is
// open already (an earlier run's, left as it is).
function demoName(name) {
    for (var n = 1; ; n++) {
        var candidate = name + (n > 1 ? " " + n : ""), open = false;
        for (var i = 0; i < app.documents.length; i++)
            if (app.documents[i].name == candidate) open = true;
        if (!open)
            return candidate;
    }
}

// A new document for the demo, A4 in points, named after the demo without saving it, its heading saying what it shows.
function demoDocument(name, title, about) {
    var P = MeasurementUnits.POINTS;
    var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "595pt", pageHeight: "842pt" },
        viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                           strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
    try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
    // A Japanese InDesign justifies [Basic Paragraph]: left-aligned here, so only text a demo justifies is justified.
    doc.paragraphStyles.itemByName("$ID/NormalParagraphStyle").justification = Justification.LEFT_ALIGN;
    var head = doc.pages[0].textFrames.add({ geometricBounds: [28, 36, 96, 559], contents: title + "\r" + about });
    head.parentStory.pointSize = 9;
    head.parentStory.paragraphs[0].pointSize = 18;
    doc.kesName = demoName(name);         // named, not saved: document.name is read-only to a script
    return doc;
}

var doc = demoDocument("Words in the Grass Demo", "Words in the Grass",
    "The grass of item.kesPlot(\"... X -> F+[[X]-X]-F[-FX]+X; F -> FF; depth = 6\", scale) sways; words grow along its longest " +
    "branches, the grass fades, the words sway - and app.kesFall(outlines, rules, t) lets every letter fall to the ground.");
var page = doc.pages[0], win = doc.layoutWindows[0];
win.zoom(ZoomOptions.FIT_PAGE);
var green = doc.colors.add({ name: "kes grass", model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: [40, 130, 60] });

var POEM = "A child said What is the grass? fetching it to me with full hands; How could I answer the child? I do not know " +
    "what it is any more than he. I guess it must be the flag of my disposition, out of hopeful green stuff woven. Or I guess " +
    "it is the handkerchief of the Lord, A scented gift and remembrancer designedly dropt, Bearing the owner's name someway in " +
    "the corners, that we may see and remark, and say Whose? Or I guess the grass is itself a child, the produced babe of the " +
    "vegetation. And now it seems to me the beautiful uncut hair of graves. Tenderly will I use you curling grass, It may " +
    "be you transpire from the breasts of young men, It may be if I had known them I would have loved them, It may be you " +
    "are from old people, or from offspring taken soon out of their mothers' laps, And here you are the mothers' laps. ";
                                       // Walt Whitman, Song of Myself, 6 (Leaves of Grass)
var BRANCHES = 40, SIZE = 6;
var FOOT_Y = 805, TALL = 640, WIDE = 530, MIDDLE_X = 297.5;   // (wide enough for the words: the width is what sets its size)
var APART = 6.5;      // a branch's words run where it is this far or more from the words chosen already...
var SHORTEST = 24;  // ... on its longest such stretch - when that is this long
// How the letters fall: from the top first, as leaves go, and to the ground the grass stands on (the rules' y is the rulers'
// height turned up: -805 is 805 points down the page).
var FALL_RULES = "gravity = 1500; rebound = 0.3; friction = 0.6; spin = 240 * (rand(i) - 0.5); vx = 40 * (rand(i + 5000) - 0.5); " +
    "start = 0.8 * (1 - (y + 805) / 640) + 0.4 * rand(i + 9000); ground = -812";
var FALL_SECONDS = 2.8;    // every letter rests by then; the fall is worked out from 0 at every call, so a longer one costs more

function grassRules(angle, lean) {
    return "heading = 84; lean = " + lean.toFixed(4) + "; start: X; X -> F+[[X]-X]-F[-FX]+X; F -> FF; angle = " + angle.toFixed(3) + "; depth = 6";
}

function holder(x) {
    var item = page.rectangles.add({ geometricBounds: [FOOT_Y - 5, x - 5, FOOT_Y + 5, x + 5] });
    item.fillColor = "None";
    item.strokeWeight = 0.35;
    item.strokeColor = green;
    return item;
}

// Its size at rest, from a first picture at one point a unit (as Grass in the Wind measures it).
var trial = holder(MIDDLE_X);
trial.kesPlot(grassRules(25, 0.02), 1);
var b = trial.geometricBounds;
var scale = Math.min(TALL / Math.max(b[2] - b[0], 1e-6), WIDE / Math.max(b[3] - b[1], 1e-6));
var footX = MIDDLE_X - ((b[1] + b[3]) / 2 - MIDDLE_X) * scale;
trial.remove();
var grass = holder(footX);
grass.kesPlot(grassRules(25, 0.02), scale);

// A point of entirePath is [x, y], or [left handle, anchor, right handle] on a curve.
function anchorOf(p) {
    return (p[0] instanceof Array) ? p[1] : p;
}
function lengthOf(points) {
    var total = 0;
    for (var k = 1; k < points.length; k++) {
        var a = anchorOf(points[k - 1]), c = anchorOf(points[k]);
        total += Math.sqrt((c[0] - a[0]) * (c[0] - a[0]) + (c[1] - a[1]) * (c[1] - a[1]));
    }
    return total;
}
// The same line the other way round: text on a branch that goes leftward would read upside down.
function reversed(points) {
    var out = [];
    for (var k = points.length - 1; k >= 0; k--) {
        var p = points[k];
        out.push((p[0] instanceof Array) ? [p[2], p[1], p[0]] : p);
    }
    return out;
}
// Points every 3 points of length along the line: where its words will stand.
function samples(points) {
    var out = [];
    for (var k = 1; k < points.length; k++) {
        var a = anchorOf(points[k - 1]), c = anchorOf(points[k]);
        var steps = Math.max(1, Math.ceil(Math.sqrt((c[0] - a[0]) * (c[0] - a[0]) + (c[1] - a[1]) * (c[1] - a[1])) / 3));
        for (var s = 0; s < steps; s++)
            out.push([a[0] + (c[0] - a[0]) * s / steps, a[1] + (c[1] - a[1]) * s / steps]);
    }
    return out;
}

// The branches the words go on: the longest first, each on its longest stretch that runs clear of the words kept already -
// a grid of APART-sized cells holds their samples, so a sample looks in its own cell and the eight around it. A branch lies
// on its parent at its fork: that part of it is never clear, and falls away by itself.
var all = grass.paths.everyItem().entirePath, measured = [];
for (var i = 0; i < all.length; i++)
    measured.push({ index: i, length: lengthOf(all[i]), points: all[i] });
measured.sort(function (p, q) { return q.length - p.length; });
var grid = {}, chosen = [];
function cellOf(p) { return Math.floor(p[0] / APART) + "," + Math.floor(p[1] / APART); }
function near(p) {
    var cx = Math.floor(p[0] / APART), cy = Math.floor(p[1] / APART);
    for (var dx = -1; dx <= 1; dx++)
        for (var dy = -1; dy <= 1; dy++) {
            var there = grid[(cx + dx) + "," + (cy + dy)];
            if (there)
                for (var k = 0; k < there.length; k++)
                    if ((there[k][0] - p[0]) * (there[k][0] - p[0]) + (there[k][1] - p[1]) * (there[k][1] - p[1]) < APART * APART)
                        return true;
        }
    return false;
}
for (i = 0; i < measured.length && chosen.length < BRANCHES && measured[i].length >= SHORTEST; i++) {
    var m = measured[i], pts = m.points, clear = [];
    // A point is clear when the branch there - the point and the way from the one before - runs clear of the words kept.
    for (var k = 0; k < pts.length; k++) {
        var ok = !near(anchorOf(pts[k]));
        if (ok && k > 0) {
            var way = samples([pts[k - 1], pts[k]]);
            for (var s = 0; s < way.length && ok; s++)
                ok = !near(way[s]);
        }
        clear.push(ok);
    }
    m.from = -1;
    var longest = 0, from = -1;
    for (k = 0; k <= pts.length; k++) {
        if (k < pts.length && clear[k]) {
            if (from < 0)
                from = k;
            continue;
        }
        if (from >= 0 && lengthOf(pts.slice(from, k)) > longest) {
            longest = lengthOf(pts.slice(from, k));
            m.from = from;
            m.to = k - 1;
        }
        from = -1;
    }
    if (longest < SHORTEST)
        continue;
    var kept = pts.slice(m.from, m.to + 1), where = samples(kept);
    for (s = 0; s < where.length; s++) {
        var key = cellOf(where[s]);
        (grid[key] = grid[key] || []).push(where[s]);
    }
    var first = anchorOf(kept[0]), last = anchorOf(kept[kept.length - 1]);
    m.flip = last[0] < first[0];
    m.lowest = Math.max(first[1], last[1]);
    m.length = lengthOf(kept);
    chosen.push(m);
}
// Read from the foot upward: the stem first, then the branches from the lowest fork.
var stem = chosen.shift();
chosen.sort(function (p, q) { return q.lowest - p.lowest; });
chosen.unshift(stem);

// Each branch as the line its words stand on: its clear stretch, the right way round to read.
function lineOf(c, points) {
    var kept = points.slice(c.from, c.to + 1);
    return c.flip ? reversed(kept) : kept;
}

// A line of its own for each, unseen, with the words of the poem that fit it. A stretch too short for the next word carries
// none, and goes (a story with no text makes no outlines).
var words = POEM.split(" "), next = 0, carrying = [];
for (i = 0; i < chosen.length; i++) {
    var c = chosen[i];
    if (Math.floor(c.length / (SIZE * 0.47)) < words[next % words.length].length + 1)
        continue;
    carrying.push(c);
    c.line = page.graphicLines.add();
    c.line.strokeWeight = 0.35;
    c.line.strokeColor = "None";
    c.line.paths[0].entirePath = lineOf(c, c.points);
    var room = Math.floor(c.length / (SIZE * 0.47)), text = "";
    while (text.length + words[next % words.length].length + 1 <= room) {
        text += words[next % words.length] + " ";
        next++;
    }
    var onPath = c.line.textPaths.add({ contents: text });
    onPath.textAlignment = TextTypeAlignments.CENTER_TEXT_ALIGNMENT;
    onPath.parentStory.pointSize = SIZE;
    onPath.parentStory.fillColor = green;
    // The count of letters is a guess: a word that does not fit goes back to the poem (overset text makes no outlines). The
    // grass at rest is the shape the words are outlined in at the end, so what fits now fits then.
    while (onPath.parentStory.overflows && text.length) {
        text = text.replace(/\S+ $/, "");
        onPath.parentStory.contents = text;
        next--;
    }
    if (!text.length) {
        c.line.remove();
        carrying.pop();
        continue;
    }
    c.line.kesDrawPart(0, 0);
    c.text = onPath;
}
chosen = carrying;

// A stretch's direction, from its first point to its last, in degrees as rotationAngle counts them (up the page is 90).
function angleOf(points) {
    var a = anchorOf(points[0]), z = anchorOf(points[points.length - 1]);
    return Math.atan2(-(z[1] - a[1]), z[0] - a[0]) * 180 / Math.PI;
}

// A line's words made into outlines where they stand - one item a line - and the line with its text away: the words look
// as they did, and from now on they move as shapes. Where its words begin, and their direction, at rest are kept with it.
var outlined = 0, letters = [];
function outlineNext() {
    var c = chosen[outlined++];
    c.text.startBracket = 0;                        // the whole line's words: overset text makes no outlines
    c.text.endBracket = 100000;
    c.items = c.text.parentStory.createOutlines(false);
    c.middles = [];
    for (var m = 0; m < c.items.length; m++) {
        var gb = c.items[m].geometricBounds;
        c.middles.push([(gb[1] + gb[3]) / 2, (gb[0] + gb[2]) / 2]);
        letters.push(c.items[m]);
    }
    var kept = c.points.slice(c.from, c.to + 1);
    c.begins = anchorOf(kept[0]);
    c.restAngle = angleOf(kept);
    c.line.remove();
}

// The words as the grass stands now: each line's outlines turned about where they begin by as much as their stretch of the
// branch has turned, and moved with that point - every line in one call (one command).
function follow() {
    var items = [], places = [];
    for (var k = 0; k < chosen.length; k++) {
        var c = chosen[k], kept = grass.paths[c.index].entirePath.slice(c.from, c.to + 1), begins = anchorOf(kept[0]);
        var turn = angleOf(kept) - c.restAngle, r = turn * Math.PI / 180, cs = Math.cos(r), sn = Math.sin(r);
        for (var m = 0; m < c.items.length; m++) {
            var dx = c.middles[m][0] - c.begins[0], dy = c.middles[m][1] - c.begins[1];
            items.push(c.items[m]);
            places.push([begins[0] + cs * dx + sn * dy, begins[1] - sn * dx + cs * dy, turn]);   // turned as the page shows it, y down
        }
    }
    app.kesPutEach(items, places);
}

function ease(u) {
    return u * u * (3 - 2 * u);
}

// One part of the film: draw(u) with u from 0 to 1 by the clock, a picture each time.
function play(seconds, draw) {
    var start = new Date().getTime();
    for (;;) {
        var u = Math.min(1, (new Date().getTime() - start) / (seconds * 1000));
        if (draw)
            draw(u);
        app.kesShowNow(40);
        if (u >= 1)
            return;
    }
}

// The wind at t seconds, as Grass in the Wind blows it, at a strength from 0 (still) to 1.
function blow(t, strength) {
    var gust = strength * (0.65 * Math.sin(1.3 * t + 0.9) + 0.35 * Math.sin(2.9 * t + 1.5));
    var flutter = strength * Math.sin(3.7 * t + 0.9);
    grass.kesPlot(grassRules(25 + 1.0 * flutter, 0.02 + 0.13 * gust), scale);
}

var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode;
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    app.kesShowNow(400);
    play(6, function (u) { blow(6 * u, u < 0.7 ? 1 : 1 - ease((u - 0.7) / 0.3)); });     // 1. the grass sways, and rests
    blow(0, 0);
    // 2. words grow along the branches - one after another from the foot up, a few at a time: a line's words set again cost
    //    some ten milliseconds, so the lines not growing in a picture are not touched in it.
    var GROW = 4.5, EACH = 0.7;
    play(GROW, function (u) {
        for (var k = 0; k < chosen.length; k++) {
            var began = k * (GROW - EACH) / Math.max(1, chosen.length - 1);
            var v = Math.max(0, Math.min(1, (GROW * u - began) / EACH));
            if (v > 0 && v != chosen[k].grown) {
                chosen[k].line.kesDrawPart(0, ease(v));
                chosen[k].grown = v;
            }
        }
    });
    for (var k = 0; k < chosen.length; k++)
        if (chosen[k].grown != 1)
            chosen[k].line.kesDrawPart(0, 1);
    play(3, function (u) {                                                              // 3. the grass fades, the words become shapes
        grass.strokeTint = 100 - 100 * u;
        while (outlined < Math.min(chosen.length, Math.ceil(u * chosen.length) + 1))     // (keeping pace with the fade)
            outlineNext();
    });
    while (outlined < chosen.length)
        outlineNext();
    grass.strokeColor = "None";
    play(8, function (u) {                                                              // 4. the wind rises, the words sway - and it drops
        blow(8 * u, (u < 0.75) ? ease(Math.min(1, u * 4)) : 1 - ease((u - 0.75) / 0.25));
        follow();
    });
    blow(0, 0);
    follow();
    app.kesShowNow(300);
    play(FALL_SECONDS, function (u) { app.kesFall(letters, FALL_RULES, FALL_SECONDS * u); });     // 5. every letter falls
    app.kesShowNow(400);
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
```

</details>

### die-cut-line.jsx

A cutting line 3 mm outside each selected shape - a sticker's or a label's die line: a new path with no fill and a thin stroke in a spot colour named CutContour, overprinting, as a cutter's software looks for it - and the length of each...

Shows: `kesOffsetPath`, `kesPathLength`

<details><summary>Code</summary>

```javascript
// A cutting line 3 mm outside each selected shape - a sticker's or a label's die line: a new path with no fill and a thin stroke
// in a spot colour named CutContour, overprinting, as a cutter's software looks for it - and the length of each line, to price
// the cutting. The offset follows the shape's own outline, its round corners and curves too; InDesign has no Offset Path.
// needs: Kohaku InDesign MCP, shapes selected (rectangles, ovals, polygons, frames)

var doc = app.activeDocument, OUT = "3mm", items = app.selection, said = [];
var cut = doc.colors.itemByName("CutContour");
if (!cut.isValid) cut = doc.colors.add({ name: "CutContour", model: ColorModel.SPOT, space: ColorSpace.CMYK, colorValue: [0, 100, 0, 0] });

var was = app.scriptPreferences.measurementUnit;
app.scriptPreferences.measurementUnit = MeasurementUnits.MILLIMETERS;       // lengths in mm for this script (put back below)
try {
    for (var i = 0; i < items.length; i++) {
        try {
            var line = items[i].kesOffsetPath(OUT, "round");                   // a new polygon just behind the item
            line.properties = { fillColor: "None", strokeColor: cut, strokeWeight: "0.25pt", overprintStroke: true, label: "die line" };
            said.push(items[i].constructor.name + ": " + Math.round(line.kesPathLength * 10) / 10 + " mm");
        } catch (e) {
            said.push(items[i].constructor.name + ": " + e.message);            // a group, an image: no path of its own
        }
    }
} finally {
    app.scriptPreferences.measurementUnit = was;
}
alert(said.length ? "Die lines " + OUT + " out:\r" + said.join("\r") : "Select the shapes first.");
```

</details>

### dots-along-a-path.jsx

Put dots at even distances along the selected path - round its curves and all: the places are worked out by the path's length (pageItem.kesPointsAlong), each with the way the path runs there.

Shows: `kesPointsAlong`

<details><summary>Code</summary>

```javascript
// Put dots at even distances along the selected path - round its curves and all: the places are worked out by the path's
// length (pageItem.kesPointsAlong), each with the way the path runs there. COUNT is how many. One undo step.
// needs: Kohaku InDesign MCP, a path selected

var COUNT = 12;

var item = app.selection.length ? app.selection[0] : null;
if (item == null || !item.hasOwnProperty("paths")) {
    alert("Select a path - a line, a frame, a shape - first.");
} else {
    var places = item.kesPointsAlong(COUNT), b = item.geometricBounds;
    var r = Math.max(b[2] - b[0], b[3] - b[1]) / 60, where = item.parentPage || item.parent;     // the dot's radius: a sixtieth of the item
    app.doScript(function () {
        for (var i = 0; i < places.length; i++)
            where.ovals.add({ geometricBounds: [places[i][1] - r, places[i][0] - r, places[i][1] + r, places[i][0] + r], fillColor: "Black", strokeColor: "None" });
    }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Dots along a Path");
    alert(places.length + " dots along the path.");
}
```

</details>

### duplicate-row-below.jsx

Copy the table row the text cursor is in right below itself - the whole row, as Alt-dragging it does: its cells' formatting, styles, graphics and anchored objects come along (a script without kesDuplicate adds an empty row and copies con...

Shows: `kesDuplicate`

<details><summary>Code</summary>

```javascript
// Copy the table row the text cursor is in right below itself - the whole row, as Alt-dragging it does: its cells' formatting,
// styles, graphics and anchored objects come along (a script without kesDuplicate adds an empty row and copies contents over,
// losing what contents does not carry). A header or footer row is copied within its own part. One undo step.
// needs: Kohaku InDesign MCP, the text cursor in a table cell (or a cell selected)

var cell = null;
for (var o = app.selection.length ? app.selection[0] : null; o && o.constructor.name != "Application"; o = o.parent)
    if (o.constructor.name == "Cell") { cell = o; break; }
if (!cell) {
    alert("Put the text cursor in a table cell first.");
} else {
    // A row that a cell merged down holds together with another - its own cell spans rows, or one from above covers it (its
    // cells span fewer columns than the table has) - is not copied alone (2026-11-07: kesDuplicate refused, and the person
    // saw a JavaScript error).
    var row = cell.parentRow, table = row.parent, cs = row.cells, across = 0, mergedDown = false;
    for (var n = 0; n < cs.length; n++) {
        across += cs[n].columnSpan;
        if (cs[n].rowSpan > 1) mergedDown = true;
    }
    if (mergedDown || across < table.columns.length) {
        alert("This row is joined to another by a cell merged down: it cannot be copied alone. Unmerge the cell, then copy the row.",
              "Duplicate Table Row Below");
    } else {
        try {
            var at = row.kesDuplicate(row, "after");     // the copy's index
            alert("Row " + (row.index + 1) + " copied: the copy is row " + (at + 1) + ".");
        } catch (e) {
            alert("The row could not be copied: " + e.message, "Duplicate Table Row Below");
        }
    }
}
```

</details>

### each-item-this-wide.jsx

Make each selected item 60 mm wide, its height following in proportion - each item on its own, from its own reference point, as typing W in the Transform panel does for one item (with several selected the panel sizes the selection as one).

Shows: `kesWidth`, `kesHeight`

<details><summary>Code</summary>

```javascript
// Make each selected item 60 mm wide, its height following in proportion - each item on its own, from its own reference point, as
// typing W in the Transform panel does for one item (with several selected the panel sizes the selection as one). A turned item
// is sized along its own sides; the width is the panel's, with or without the stroke as its Dimensions Include Stroke Weight says.
// needs: Kohaku InDesign MCP, page items selected

var WIDTH = 60, items = app.selection, done = 0, said = [];        // in mm
var was = app.scriptPreferences.measurementUnit;
app.scriptPreferences.measurementUnit = MeasurementUnits.MILLIMETERS;    // kesWidth and kesHeight in mm (put back below)
try {
    for (var i = 0; i < items.length; i++) {
        try {
            var w = items[i].kesWidth, h = items[i].kesHeight;
            items[i].kesWidth = WIDTH;
            done++;
            try { if (h > 0) items[i].kesHeight = h * WIDTH / w; } catch (e) {}     // a straight line has no height to set
        } catch (e) {
            said.push(items[i].constructor.name + ": " + e.message);             // locked, its layer locked ...
        }
    }
} finally {
    app.scriptPreferences.measurementUnit = was;
}
alert(done + " item(s) now " + WIDTH + " mm wide." + (said.length ? "\r" + said.join("\r") : ""));
```

</details>

### epub-cover-text-and-page-source.jsx

Set three things the EPUB export keeps with the document and scripting has no name for: the alternative text of the cover picture, where the EPUB's page breaks come from (KesEpubPageBreakSource.NONE, ISBN or OTHER) and that source itself...

Shows: `kesEpubCoverAltText`, `kesEpubPageBreakSource`, `kesEpubPageBreakSourceText`

<details><summary>Code</summary>

```javascript
// Set three things the EPUB export keeps with the document and scripting has no name for: the alternative text of the cover
// picture, where the EPUB's page breaks come from (KesEpubPageBreakSource.NONE, ISBN or OTHER) and that source itself - the
// print edition's ISBN.
// needs: Kohaku InDesign MCP, a document

var ALT = "The cover: a mountain under a red sun", SOURCE = KesEpubPageBreakSource.ISBN, SOURCE_TEXT = "978-4-00-000000-0";

var doc = app.activeDocument;
doc.kesEpubCoverAltText = ALT;
doc.kesEpubPageBreakSource = SOURCE;
doc.kesEpubPageBreakSourceText = SOURCE_TEXT;
// String() of a member is its name (ISBN); joined with + it would be its number.
alert("Cover's alternative text: " + doc.kesEpubCoverAltText + "\rPage breaks from: " + String(doc.kesEpubPageBreakSource) + " " + doc.kesEpubPageBreakSourceText,
      "EPUB Settings of " + doc.name);
```

</details>

### export-pages-as-images.jsx

Write every page of the front document as two pictures, in a folder beside the document's file: a WebP for the screen (150 dpi, lossless - less than half a PNG's bytes) and a CMYK TIFF for print (300 dpi, with the document's bleed).

Shows: `kesExportWebP`, `kesExportTIFF`

<details><summary>Code</summary>

```javascript
// Write every page of the front document as two pictures, in a folder beside the document's file: a WebP for the screen (150 dpi,
// lossless - less than half a PNG's bytes) and a CMYK TIFF for print (300 dpi, with the document's bleed). File > Export offers
// neither format. A page is drawn as InDesign's own PNG export draws it; the document is not changed, and Export PNG's own settings
// are neither read nor written.
// needs: Kohaku InDesign MCP, a document in front that has been saved (the folder goes beside its file)

var doc = app.activeDocument;
if (!doc.saved) alert("Save the document first: the pictures go in a folder beside its file.");
else {
    var folder = new Folder(doc.filePath.fsName + "/" + doc.name.replace(/\.[^.]+$/, "") + " pages");
    folder.create();
    var pages = doc.pages.everyItem().getElements(), said = [];
    for (var i = 0; i < pages.length; i++) {
        var name = ("00" + (i + 1)).slice(-3) + "_" + pages[i].name.replace(/[\\\/:*?"<>|]/g, "_");    // 001_1, 002_2, 003_iii ...
        var webp = pages[i].kesExportWebP(new File(folder.fsName + "/" + name + ".webp"), { exportResolution: 150 }, undefined, true);    // (to, options, quality, lossless)
        var tiff = pages[i].kesExportTIFF(new File(folder.fsName + "/" + name + ".tif"), { exportResolution: 300, useDocumentBleeds: true }, "CMYK");
        said.push(name + ": WebP " + Math.ceil(webp.length / 1024) + " KB, TIFF " + Math.ceil(tiff.length / 1024) + " KB");
    }
    alert(pages.length + " page(s) written to " + folder.fsName + "\r" + said.join("\r"));
}
```

</details>

### export-selected-pages.jsx

Export to PDF the pages chosen in the Pages panel, and only them: a file is asked for, then InDesign's own Export Adobe PDF dialog opens with its range set to those pages, so the preset and everything else are chosen as ever (UserVoice 3...

Shows: `kesSelectedPages`

<details><summary>Code</summary>

```javascript
// Export to PDF the pages chosen in the Pages panel, and only them: a file is asked for, then InDesign's own Export Adobe PDF
// dialog opens with its range set to those pages, so the preset and everything else are chosen as ever (UserVoice 31859596
// "Export selected pages"). The range is written in absolute page numbers (+1, +3-+5), so a section's own numbering, its prefix
// or a number used twice does not stand in the way. Which pages are chosen in the Pages panel a script cannot read without this
// plug-in. The PDF export range of the application is put back afterwards.
// needs: Kohaku InDesign MCP, a document in front, pages chosen in its Pages panel

(function () {
    if (app.documents.length == 0) {
        alert("Open a document first.");
        return;
    }
    var doc = app.activeDocument, chosen = doc.kesSelectedPages, numbers = [];
    // The document's own pages - a parent page is chosen in the same panel, and is no page of the export.
    for (var i = 0; i < chosen.length; i++)
        if (chosen[i].parent.constructor.name == "Spread")
            numbers.push(chosen[i].documentOffset + 1);
    if (numbers.length == 0) {
        alert("Choose the pages to export in the Pages panel first (Window > Pages) - Shift+click for a run of them, Ctrl+click " +
              "for one more." + (chosen.length ? "\r\rOnly parent pages are chosen now: they are not exported." : ""),
              "Export Selected Pages");
        return;
    }
    numbers.sort(function (a, b) { return a - b; });
    // Runs of pages one after another written as one: +1, +3-+5.
    var parts = [], from = numbers[0], to = numbers[0];
    for (i = 1; i <= numbers.length; i++) {
        if (i < numbers.length && numbers[i] == to + 1) {
            to = numbers[i];
            continue;
        }
        parts.push(from == to ? "+" + from : "+" + from + "-+" + to);
        if (i < numbers.length)
            from = to = numbers[i];
    }
    var range = parts.join(", ");

    // Where it goes: beside the document when it is saved, the desktop otherwise - asked as File > Export asks.
    var base = doc.name.replace(/\.[^.]*$/, ""), folder = Folder.desktop;
    try { if (doc.saved) folder = doc.filePath; } catch (e) {}
    var file = File(folder.fsName + "/" + base + ".pdf").saveDlg("Export Selected Pages (" + range + ")", "Adobe PDF:*.pdf");
    if (!file)
        return;
    if (!/\.pdf$/i.test(file.name))
        file = File(file.fsName + ".pdf");

    var before = app.pdfExportPreferences.pageRange;
    try {
        app.pdfExportPreferences.pageRange = range;
        doc.exportFile(ExportFormat.PDF_TYPE, file, true);     // true: InDesign's own dialog, its range already these pages
    } catch (e) {
        // Cancel in InDesign's dialog ends the export with an error of its own: nothing to say then.
        if (!/cancel/i.test(String(e.message)))
            alert("The pages were not exported: " + e.message, "Export Selected Pages");
    } finally {
        app.pdfExportPreferences.pageRange = before;            // the application's range as it was
    }
})();
```

</details>

### export-selection-as-svg.jsx

Write the selected page items as one SVG file - a format File > Export does not have.

Shows: `kesExportSVG`

<details><summary>Code</summary>

```javascript
// Write the selected page items as one SVG file - a format File > Export does not have. Shapes are written as paths with
// their fill, stroke and opacity, text as text. The file goes beside the document, or to the temporary folder for a
// document never saved, and its place is said.
// needs: Kohaku InDesign MCP, page items selected

var items = app.selection;
if (items.length == 0 || !items[0].hasOwnProperty("geometricBounds")) {
    alert("Select one or more page items first.");
} else {
    var doc = app.activeDocument, folder = doc.saved ? doc.filePath : Folder.temp;
    var file = File(folder + "/" + (items[0].name || "selection") + ".svg"), rest = [];
    for (var i = 1; i < items.length; i++) rest.push(items[i]);
    try {
        var written = rest.length ? items[0].kesExportSVG(file, rest) : items[0].kesExportSVG(file);
        alert("Written:\r" + written.fsName, "SVG");
    } catch (e) {
        alert(e.message, "SVG");                 // a placed image alone, an empty frame ...
    }
}
```

</details>

### font-copyright-and-licence.jsx

Say the copyright notice and the licence's web address of every font the front document uses, as the fonts themselves carry them - what is looked at before a font goes into a package, an EPUB or an app.

Shows: `kesCopyright`, `kesLicenseURL`

<details><summary>Code</summary>

```javascript
// Say the copyright notice and the licence's web address of every font the front document uses, as the fonts themselves
// carry them - what is looked at before a font goes into a package, an EPUB or an app.
// needs: Kohaku InDesign MCP, a document

var fonts = app.activeDocument.fonts, lines = [];
for (var i = 0; i < fonts.length && lines.length < 10; i++) {
    var f = fonts[i];
    lines.push(f.name.replace("\t", " ") + "\r   " + (f.kesCopyright || "(no copyright notice)") + "\r   " + (f.kesLicenseURL || "(no licence address)"));
}
alert(lines.length ? lines.join("\r") : "The document uses no font.", "Fonts' Copyright and Licence");
```

</details>

### font-metrics-in-points.jsx

The selected text's font metrics in points: the font gives them in ems, times the point size.

Shows: `kesXHeight`, `kesCapHeight`, `kesAscent`, `kesDescent`, `kesEmBox`, `kesIcfBox`, `kesBoundingBox`

<details><summary>Code</summary>

```javascript
// The selected text's font metrics in points: the font gives them in ems, times the point size.
// needs: Kohaku InDesign MCP, text selected (its first character is asked)

var t = app.selection[0];
if (!t || !t.hasOwnProperty("appliedFont")) {
    alert("Select some text first.");
} else {
    var c = t.characters[0], font = c.appliedFont, size = c.pointSize;
    if (typeof font == "string") font = app.fonts.itemByName(font);        // a font name when the font is missing
    var pt = function (em) { return Math.round(em * size * 100) / 100; };
    var box = function (b) { return "[" + pt(b[0]) + ", " + pt(b[1]) + ", " + pt(b[2]) + ", " + pt(b[3]) + "]"; };  // left, top, right, bottom
    alert(font.name + " at " + size + " pt" +
          "\nx-height " + pt(font.kesXHeight) + " pt, cap height " + pt(font.kesCapHeight) + " pt" +
          "\nascent " + pt(font.kesAscent) + " pt, descent " + pt(font.kesDescent) + " pt" +
          "\nem box " + box(font.kesEmBox) + "\nICF box " + box(font.kesIcfBox) + "\nbounding box " + box(font.kesBoundingBox) +
          "\n(boxes from the baseline, y growing downward)");
}
```

</details>

### glyph-of-selected-characters.jsx

Say which glyph InDesign draws for each selected character and in which font - the glyph's number is the one the Glyphs panel shows, and the font is the one that really draws it (a composite font's kanji, kana or roman font; the font InD...

Shows: `kesGlyphID`, `kesActualFont`

<details><summary>Code</summary>

```javascript
// Say which glyph InDesign draws for each selected character and in which font - the glyph's number is the one the Glyphs
// panel shows, and the font is the one that really draws it (a composite font's kanji, kana or roman font; the font
// InDesign fell back on where the applied one has no such glyph).
// needs: Kohaku InDesign MCP, some text selected

var sel = app.selection.length ? app.selection[0] : null;
if (sel == null || !sel.hasOwnProperty("characters") || sel.characters.length == 0) {
    alert("Select a character, or some text, first.");
} else {
    var lines = [];
    for (var i = 0; i < sel.characters.length && i < 12; i++) {
        var c = sel.characters[i];
        lines.push("\"" + String(c.contents) + "\"   glyph " + c.kesGlyphID + "   in " + String(c.kesActualFont).replace("\t", " "));
    }
    alert(lines.join("\r"), "Glyphs of the Selection");
}
```

</details>

### guard-pinned-items.jsx

Items labelled "pinned" stay put: moving one is undone, and so is deleting one - the deleted item comes back.

Shows: `kesWatchCommand`, `kesUnwatchCommand`, `kesAfterCommand`

<details><summary>Code</summary>

```javascript
// Items labelled "pinned" stay put: moving one is undone, and so is deleting one - the deleted item comes back.
// Run once to start; run again to stop. Label an item "pinned" in Window > Utilities > Script Label.
// needs: Kohaku InDesign MCP

#targetengine "kesSampleGuardPinned"

var WATCH = ["TransformMoveItem", "kDeleteCmdBoss"];       // a move; a delete - a script's remove() and Edit > Clear alike

if (typeof guardPinned != "undefined" && guardPinned != null) {
    guardPinned.remove();
    app.kesUnwatchCommand(WATCH);                          // only this script's watch - another script's of the same names stays
    guardPinned = null;
    alert("Pinned items are no longer guarded.");
} else {
    app.kesWatchCommand(WATCH);
    guardPinned = app.addEventListener("kesAfterCommand", function (e) {
        try {
            var v = e.attributeValue, pinned = "", i;
            if (v[1] == "TransformMoveItem") {
                for (i = 0; i < v[2].length; i++)           // [2] = the objects, still there
                    if (v[2][i].label == "pinned") pinned = "moved";
            } else if (v[0] == "kDeleteCmdBoss") {
                for (i = 0; i < v[3].length; i++)           // [3] = the objects as they were before it: [id, kind, name, label, page]
                    if (v[3][i][3] == "pinned") pinned = "deleted";
            }
            // The step that moved or deleted it, undone - the whole step: a script that did more in the same step loses that too.
            if (pinned != "")
                e.target.undo();                            // (an undo is not told: no event comes back of it)
        } catch (x) {}
    });
    alert("Items labelled \"pinned\" are guarded now: moving or deleting one is undone. Run this script again to stop.");
}
```

</details>

### guess-encoding-of-a-text-file.jsx

Guess which encoding a text file is in - UTF-8, Shift_JIS, windows-1252 ...

Shows: `kesGuessEncoding`

<details><summary>Code</summary>

```javascript
// Guess which encoding a text file is in - UTF-8, Shift_JIS, windows-1252 ... - and read its first line in the likeliest
// one: the name of a guess is what File.encoding takes. FILE names the file; left empty, the script asks for one.
// needs: Kohaku InDesign MCP

var FILE = "";

var file = FILE ? File(FILE) : File.openDialog("A text file whose encoding is not known");
if (file != null) {
    var guesses = app.kesGuessEncoding(file), lines = [];
    for (var i = 0; i < guesses.length && i < 5; i++)
        lines.push(guesses[i][0] + "   confidence " + guesses[i][1] + (guesses[i][2] ? "   (" + guesses[i][2] + ")" : ""));
    var first = "";
    if (guesses.length) {
        file.encoding = guesses[0][0];
        file.open("r");
        first = file.readln();
        file.close();
    }
    alert(lines.join("\r") + (guesses.length ? "\r\rRead as " + guesses[0][0] + ", its first line:\r" + first : "No guess."), "Encoding of " + decodeURI(file.name));
}
```

</details>
