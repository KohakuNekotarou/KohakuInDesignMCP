# Kohaku InDesign MCP (Scripts only) - samples, part 2

The rest of [SAMPLES.md](SAMPLES.md), where every sample is listed. They show the entries of [SCRIPTS.md](SCRIPTS.md) at work.

### halftone-dots-from-picture.jsx

A picture as a newspaper prints one - dots, larger where it is dark: select a picture (a frame with an image, a shape, a group) and round dots are made over it, one in every CELL points, each as large as the picture is dark there.

Shows: `kesColorsAt`, `kesDots`

<details><summary>Code</summary>

```javascript
// A picture as a newspaper prints one - dots, larger where it is dark: select a picture (a frame with an image, a shape, a
// group) and round dots are made over it, one in every CELL points, each as large as the picture is dark there.
// pageItem.kesColorsAt reads the picture's darkness at every cell in one call, and pageItem.kesDots makes all the dots
// in one - they are one item, a compound path: scale it, recolour it, print it at any size. One undo step.
// needs: Kohaku InDesign MCP, a picture selected

var CELL = 9;                   // the distance from dot to dot, in points
var WHITE = 0.03;               // a place lighter than this gets no dot
var HIDE = true;                // the picture hidden afterwards

var picture = app.selection.length ? app.selection[0] : null;
if (picture == null || !picture.hasOwnProperty("geometricBounds")) {
    alert("Select a picture first - a frame with an image, a shape, a group.");
} else {
    var doc = app.activeDocument, unit = app.scriptPreferences.measurementUnit, said = "";
    app.scriptPreferences.measurementUnit = MeasurementUnits.POINTS;
    try {
        app.doScript(function () {
            var b = picture.geometricBounds, where = picture.parentPage != null ? picture.parentPage : doc.layoutWindows[0].activeSpread;
            var places = [], row = 0;
            // Every other row stands half a cell aside, as a screen's dots do.
            for (var y = b[0] + CELL / 2; y < b[2]; y += CELL * 0.866, row++)
                for (var x = b[1] + (row % 2 ? CELL : CELL / 2); x < b[3]; x += CELL)
                    places.push([x, y, CELL, CELL]);
            if (places.length > 20000)
                throw new Error(places.length + " dots: make CELL larger (20000 dots at the most).");
            var seen = picture.kesColorsAt(places), dots = [];       // [[red, green, blue, cover, dark], ...]
            for (var i = 0; i < seen.length; i++)
                if (seen[i][4] >= WHITE)
                    dots.push([places[i][0], places[i][1], CELL * 1.24 * Math.sqrt(seen[i][4])]);   // the dot's AREA is the darkness; at black they just meet
            if (dots.length == 0)
                throw new Error("The picture is as light as paper everywhere: there is no dot to make.");
            // One item holds them all: an oval, made anywhere, whose path is given the dots.
            var holder = where.ovals.add({ geometricBounds: [b[0], b[1], b[0] + CELL, b[1] + CELL], fillColor: "Black", strokeColor: "None" });
            holder.name = "Halftone dots";
            holder.kesDots(dots);
            if (HIDE) picture.visible = false;
            app.select(holder);
            said = dots.length + " dots, one item." + (HIDE ? "\rThe picture is hidden: Object > Show All on Spread shows it again." : "");
        }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Halftone Dots from Picture");
    } catch (e) {
        said = e.message;
    } finally {
        app.scriptPreferences.measurementUnit = unit;
    }
    alert(said, "Halftone Dots from Picture");
}
```

</details>

### hyperlink-alt-text.jsx

Give every hyperlink without alternate text one - what a screen reader says for the link in an exported PDF.

Shows: `kesAltText`

<details><summary>Code</summary>

```javascript
// Give every hyperlink without alternate text one - what a screen reader says for the link in an exported PDF.
// needs: Kohaku InDesign MCP, a document with hyperlinks in front

var links = app.activeDocument.hyperlinks, done = [];
for (var i = 0; i < links.length; i++) {
    var h = links[i];
    if (h.kesAltText != "") continue;            // the Hyperlink dialog's Accessibility > Alt Text; empty when none
    var d = h.destination, text = h.name;
    if (d && d.hasOwnProperty("destinationURL")) text = "Link to " + d.destinationURL;
    h.kesAltText = text;                         // one undo step, as the dialog's OK writes it
    done.push(h.name + ": " + text);
}
alert(done.length ? done.length + " hyperlink(s) given alt text:\n" + done.slice(0, 30).join("\n") : "Every hyperlink has alt text.");
```

</details>

### image-spot-channels.jsx

The spot channels of the selected image - a Photoshop or TIFF file's.

Shows: `kesSpotChannels`

<details><summary>Code</summary>

```javascript
// The spot channels of the selected image - a Photoshop or TIFF file's.
// needs: Kohaku InDesign MCP, a placed image selected (or its frame)

var item = app.selection.length ? app.selection[0] : null;
var image = (item && item.hasOwnProperty("graphics") && item.graphics.length) ? item.graphics[0] : item;
if (!image || !image.hasOwnProperty("kesSpotChannels")) {
    alert("Select a placed image, or the frame it is in.");
} else {
    var channels = image.kesSpotChannels;   // [[name, colorSpace, colorValue, solidity, swatch], ...]
    var lines = [];
    for (var i = 0; i < channels.length; i++) {
        var c = channels[i];
        lines.push(c[0] + ": [" + c[2].join(", ") + "], solidity " + c[3] + "%");
    }
    alert(channels.length ? lines.join("\r") : "This image has no spot channel.");
}
```

</details>

### inflate-a-png-s-data.jsx

Inflate the picture data of a PNG file - a zlib stream, as a PDF's FlateDecode streams are - and say how many bytes come out: the first IDAT chunk is found in the file, and what it holds is written inflated to the temporary folder.

Shows: `kesInflate`

<details><summary>Code</summary>

```javascript
// Inflate the picture data of a PNG file - a zlib stream, as a PDF's FlateDecode streams are - and say how many bytes come
// out: the first IDAT chunk is found in the file, and what it holds is written inflated to the temporary folder. (A PNG
// whose data is spread over several IDAT chunks holds only the beginning of its stream in the first: that is refused in
// words.) FILE names the file; left empty, the script asks for one.
// needs: Kohaku InDesign MCP

var FILE = "";

var file = FILE ? File(FILE) : File.openDialog("A PNG file", "PNG:*.png");
if (file != null) {
    file.encoding = "BINARY";
    file.open("r");
    var bytes = file.read();
    file.close();
    var at = bytes.indexOf("IDAT");
    if (at < 4) {
        alert("No IDAT chunk in the file: is it a PNG?");
    } else {
        // a chunk is its length (four bytes, the first the greatest), its name, then that many bytes
        var length = ((bytes.charCodeAt(at - 4) * 256 + bytes.charCodeAt(at - 3)) * 256 + bytes.charCodeAt(at - 2)) * 256 + bytes.charCodeAt(at - 1);
        var out = File(Folder.temp + "/inflated-png-data.bin");
        try {
            var n = app.kesInflate(file, out, at + 4, length);
            alert(length + " bytes of the file inflate to " + n + " bytes:\r" + out.fsName, "Inflate");
        } catch (e) {
            alert(e.message, "Inflate");
        }
    }
}
```

</details>

### info-panel-counts.jsx

The Info panel's text counts of the front document, by script: the words, characters, lines and paragraphs of the composed text and of the overset text, with its full-width, half-width, kana and kanji characters - counted as the panel co...

Shows: `kesTextCounts`, `kesWordCount`

<details><summary>Code</summary>

```javascript
// The Info panel's text counts of the front document, by script: the words, characters, lines and paragraphs of the composed text
// and of the overset text, with its full-width, half-width, kana and kanji characters - counted as the panel counts them (a
// Japanese sentence is many words; table cells and footnotes are in) - and the stories with the most words.
// needs: Kohaku InDesign MCP, a document in front

var doc = app.activeDocument;
var c = doc.kesTextCounts;         // 16 numbers: eight of the composed text, then the same eight of the overset text
var names = ["words", "characters", "lines", "paragraphs", "full-width", "half-width", "kana", "kanji"], set = [], over = [];
for (var i = 0; i < 8; i++) { set.push(c[i] + " " + names[i]); over.push(c[i + 8] + " " + names[i]); }

var stories = [];
for (var j = 0; j < doc.stories.length; j++)
    try { stories.push([doc.stories[j].kesWordCount, doc.stories[j]]); } catch (e) {}     // a story in no frame is refused
stories.sort(function (a, b) { return b[0] - a[0]; });
var most = [];
for (var k = 0; k < stories.length && k < 5; k++)
    most.push(stories[k][0] + " words: \"" + String(stories[k][1].contents).substr(0, 30).replace(/\r/g, " ") + "\"");

alert("Composed: " + set.join(", ") + "\rOverset: " + over.join(", ") +
      "\r\rWords in all, the overset ones too: " + doc.kesWordCount + "\r" + most.join("\r"));
```

</details>

### inks-at-item-middles.jsx

The inks each selected item prints at its middle, as CMYK percents and their total - a placed image's own values, overprints and transparency put together, as a press would lay them down: to check a rich black or a total ink limit withou...

Shows: `kesInksAt`

<details><summary>Code</summary>

```javascript
// The inks each selected item prints at its middle, as CMYK percents and their total - a placed image's own values, overprints and
// transparency put together, as a press would lay them down: to check a rich black or a total ink limit without opening the
// Separations Preview. Nothing in the document changes.
// needs: Kohaku InDesign MCP, page items on a page selected

var items = app.selection, said = [];
for (var i = 0; i < items.length; i++) {
    var it = items[i], page = it.hasOwnProperty("parentPage") ? it.parentPage : null;
    if (!page) { said.push((i + 1) + ". " + it.constructor.name + ": not on a page"); continue; }
    var b = it.geometricBounds;                       // [y1, x1, y2, x2]: the rulers' coordinates kesInksAt takes too
    var ink = page.kesInksAt([(b[1] + b[3]) / 2, (b[0] + b[2]) / 2]);       // [x, y] -> [C, M, Y, K]
    said.push((i + 1) + ". " + it.constructor.name + ": C" + ink[0] + " M" + ink[1] + " Y" + ink[2] + " K" + ink[3] +
              " - " + (ink[0] + ink[1] + ink[2] + ink[3]) + "% in all");
}
alert(said.length ? said.join("\r") : "Select some page items first.");
```

</details>

### inks-under-the-pointer.jsx

Say the CMYK the point under the mouse pointer prints, and its total ink - give this script a keyboard shortcut and press it with the pointer over the page (from the ExtendScript Samples menu: Edit > Keyboard Shortcuts, Product Area: Pal...

Shows: `kesInksAt`, `kesPointer`

<details><summary>Code</summary>

```javascript
// Say the CMYK the point under the mouse pointer prints, and its total ink - give this script a keyboard shortcut and press it
// with the pointer over the page (from the ExtendScript Samples menu: Edit > Keyboard Shortcuts, Product Area: Palette Menus).
// Placed images' own values, overprints and transparency are put together; what does not print is not read. Kohaku Change
// Marker's Alt read gives the same numbers for the same point.
// needs: Kohaku InDesign MCP, the mouse pointer over a page of the front document

var at = app.kesPointer;              // [page, x, y, item], or [] off the pages
if (at.length == 0) {
    alert("Point at a page and press this command's keyboard shortcut (Edit > Keyboard Shortcuts gives it one): " +
          "chosen from a menu, the pointer is on the menu.");
} else {
    var inks = at[0].kesInksAt(at);      // [C, M, Y, K] in whole percents
    alert("C " + inks[0] + "  M " + inks[1] + "  Y " + inks[2] + "  K " + inks[3] +
          "\rTotal ink " + (inks[0] + inks[1] + inks[2] + inks[3]) + "%  (page " + at[0].name + ")");
}
```

</details>

### insert-glyph-by-id.jsx

Put in, at the text cursor, the glyph of a given ID of the font applied there - one with no character of its own too (a ligature form, a swash, an ornament), as the Glyphs panel does.

Shows: `kesInsertGlyph`

<details><summary>Code</summary>

```javascript
// Put in, at the text cursor, the glyph of a given ID of the font applied there - one with no character of its own too (a
// ligature form, a swash, an ornament), as the Glyphs panel does. The ID is the one the Glyphs panel's tooltip shows (GID).
// needs: Kohaku InDesign MCP, the text cursor in text

var t = app.selection.length ? app.selection[0] : null;
if (!t || !t.hasOwnProperty("insertionPoints")) {
    alert("Put the text cursor in text first.");
} else {
    var id = prompt("Glyph ID (GID) of " + t.insertionPoints[0].appliedFont.name + ":", "1", "Insert Glyph");
    if (id !== null) {
        if (!/^\d+$/.test(id))
            alert("A glyph ID is a whole number.");
        else
            alert(t.insertionPoints[0].kesInsertGlyph(Number(id)));    // what was put in, or it throws, saying why
    }
}
```

</details>

### japanese-era-dates.jsx

The front document's date variables - creation, modification and output date - in the Japanese era calendar (Reiwa 8 for 2026), as the Edit Text Variable dialog's Japanese-era check box does: a script has the format but not the box.

Shows: `kesEmperorDate`

<details><summary>Code</summary>

```javascript
// The front document's date variables - creation, modification and output date - in the Japanese era calendar (Reiwa 8 for
// 2026), as the Edit Text Variable dialog's Japanese-era check box does: a script has the format but not the box. A variable
// whose format has no era (G) is given the format Gy-year M-month d-day. Each variable changes in one undo step, wherever it stands.
// needs: Kohaku InDesign MCP, a document in front with date variables (Type > Text Variables)

var doc = app.activeDocument, said = [], vars = doc.textVariables.everyItem().getElements();
for (var i = 0; i < vars.length; i++) {
    var t = vars[i].variableType;
    if (t != VariableTypes.CREATION_DATE_TYPE && t != VariableTypes.MODIFICATION_DATE_TYPE && t != VariableTypes.OUTPUT_DATE_TYPE)
        continue;
    var o = vars[i].variableOptions;
    if (o.format.indexOf("G") < 0) o.format = "Gy\u5E74M\u6708d\u65E5";        // G the era, y its year; then the month and the day
    o.kesEmperorDate = true;
    var shown = vars[i].associatedInstances.length ? vars[i].associatedInstances[0].resultText : "(placed nowhere)";
    said.push(vars[i].name + ": " + shown);
}
alert(said.length ? said.join("\r") : "This document has no date variable.");
```

</details>

### job-shortcut-set.jsx

Keys of your own for one job, kept apart from your usual ones.

Shows: `kesShortcutSets`, `kesNewShortcutSet`, `kesAddShortcut`, `kesRemoveShortcut`, `kesDeleteShortcutSet`, `kesActionIDForShortcut`

<details><summary>Code</summary>

```javascript
// Keys of your own for one job, kept apart from your usual ones. The first run makes a keyboard shortcut set of your own - a copy
// of the set in use - puts it in use, and gives Fit Frame to Content one more key (taken from the action that holds it in that
// set, if one does). The second run puts the set you used before back in use and deletes the job's set. A set of your own is
// written to its file at once; InDesign's own sets never are, so a key a script gives one of them is gone when InDesign quits.
// needs: Kohaku InDesign MCP

var SET = "My job keys", KEYS = "Shift+Ctrl+Alt+F12";
var fit = app.menuActions.itemByID(11291);            // Object > Fitting > Fit Frame to Content (kFitFrameToContentActionID)
var sets = function (want) {                          // a set's name: the one in use (want true), or one named so
    var s = app.kesShortcutSets;                     // [[name, editable, inUse], ...]
    for (var i = 0; i < s.length; i++) if (want === true ? s[i][2] : s[i][0] == want) return s[i][0];
    return "";
};

if (sets(SET)) {
    var before = app.extractLabel("kesSampleJobKeysBefore") || "Default";
    app.applyShortcutSet(before);                     // the set in use cannot be deleted
    app.kesDeleteShortcutSet(SET);
    app.insertLabel("kesSampleJobKeysBefore", "");
    alert("\"" + SET + "\" is deleted; \"" + sets(true) + "\" is in use again.");
} else {
    app.insertLabel("kesSampleJobKeysBefore", sets(true));
    app.kesNewShortcutSet(SET);                      // a copy of the set in use, not put in use yet
    app.applyShortcutSet(SET);
    var holder = app.kesActionIDForShortcut(KEYS, "DefaultContext"), took = "";
    if (holder && holder != fit.id) {
        took = app.menuActions.itemByID(holder).name;
        app.menuActions.itemByID(holder).kesRemoveShortcut(KEYS, "DefaultContext");
    }
    var spelled = fit.kesAddShortcut(KEYS);         // DefaultContext - anywhere; returns the keys as InDesign spells them
    alert("\"" + SET + "\" is in use: " + fit.name + " has " + spelled + " too" + (took ? " (taken from " + took + ")" : "") +
          ".\rRun this script again to go back to \"" + app.extractLabel("kesSampleJobKeysBefore") + "\".");
}
```

</details>

### join-pasted-lines.jsx

Text copied from a PDF has a line end at the end of every line.

Shows: `kesClipboardText`

<details><summary>Code</summary>

```javascript
// Text copied from a PDF has a line end at the end of every line. This joins the clipboard's lines into running text - a line end
// becomes a space, a hyphen at a line end joins its word, an empty line stays a paragraph break - puts the result back on the
// clipboard (for any program), and types it where the text cursor is. A script has no clipboard of its own beyond copying and
// pasting a selection.
// needs: Kohaku InDesign MCP, text on the clipboard; the text cursor in a frame to have it typed there

var text = app.kesClipboardText;                    // the clipboard's plain text; "" when it holds none
if (text == "") {
    alert("The clipboard holds no text.");
} else {
    var paras = text.replace(/\r\n?/g, "\n").replace(/^\s+|\s+$/g, "").split(/\n\s*\n/);
    for (var i = 0; i < paras.length; i++)
        paras[i] = paras[i].replace(/-\n(?=[a-z])/g, "").replace(/\s*\n\s*/g, " ");
    app.kesClipboardText = paras.join("\r\n");      // replaces what was there, for InDesign and every other program
    var sel = (app.selection.length == 1) ? app.selection[0] : null, typed = false;
    if (sel && /^(InsertionPoint|Text|Character|Word|Line|Paragraph|TextStyleRange|TextColumn)$/.test(sel.constructor.name)) {
        sel.contents = paras.join("\r");
        typed = true;
    }
    alert(paras.length + " paragraph(s) on the clipboard" + (typed ? ", and typed at the text cursor." : ". Put the text cursor in a frame to have them typed there too."));
}
```

</details>

### journal-to-a-file.jsx

Writes a journal of your work to a file as you go - the time, the document, each undo step's name and what it touched (what a Delete took away too) - one line a step, added to "InDesign journal.txt" on the desktop.

Shows: `kesWatchCommand`, `kesUnwatchCommand`, `kesAfterCommand`

<details><summary>Code</summary>

```javascript
// Writes a journal of your work to a file as you go - the time, the document, each undo step's name and what it touched (what a
// Delete took away too) - one line a step, added to "InDesign journal.txt" on the desktop. Run once to start; run again to stop.
// needs: Kohaku InDesign MCP

#targetengine "kesSampleJournal"

if (typeof journalToFile != "undefined" && journalToFile != null) {
    journalToFile.listener.remove();
    app.kesUnwatchCommand("*");
    alert("The journal is closed: " + journalToFile.file.fsName);
    journalToFile = null;
} else {
    app.kesWatchCommand("*");                             // every step that makes an undo step of its own
    journalToFile = { file: new File(Folder.desktop + "/InDesign journal.txt"), listener: null };
    journalToFile.listener = app.addEventListener("kesAfterCommand", function (e) {
        try {
            var v = e.attributeValue, what = [];
            for (var i = 0; i < v[3].length && i < 10; i++) {        // [3] = the objects as they were before it: [id, kind, name, label, page]
                var w = v[3][i];
                what.push((w[1] || "?") + (w[2] ? " \"" + w[2] + "\"" : "") + (w[3] ? " [" + w[3] + "]" : "") + (w[4] ? " p." + w[4] : "") + " #" + w[0]);
            }
            if (v[3].length > 10) what.push("and " + (v[3].length - 10) + " more");
            var f = journalToFile.file;
            f.encoding = "UTF-8";
            f.open("a");
            f.writeln((new Date()).toLocaleString() + "\t" + e.target.name + "\t" + v[1] + "\t" + what.join(", "));
            f.close();
        } catch (x) {}
    });
    alert("Writing a journal of your work to\n" + journalToFile.file.fsName + "\nRun this script again to stop.");
}
```

</details>

### labels-of-selection.jsx

Show every script label the selected item carries - the Script Label panel's own and each one insertLabel(key, value) put there, which extractLabel can read only when you already know the key.

Shows: `kesLabels`

<details><summary>Code</summary>

```javascript
// Show every script label the selected item carries - the Script Label panel's own and each one insertLabel(key, value) put there,
// which extractLabel can read only when you already know the key. With text selected, its story's; with nothing, the document's.
// needs: Kohaku InDesign MCP, an item, a table or a cell selected - or text, or nothing in an open document

var o = app.selection.length ? app.selection[0] : (app.documents.length ? app.activeDocument : null);
if (o && /^(InsertionPoint|Character|Word|Line|Paragraph|TextColumn|TextStyleRange|Text)$/.test(o.constructor.name))
    o = o.parentStory;
if (!o) {
    alert("Select something, or open a document.");
} else {
    var labels = o.kesLabels, lines = [];
    for (var i = 0; i < labels.length; i++)
        lines.push(labels[i][0] + " = " + labels[i][1]);
    alert(labels.length ? o.constructor.name + ", " + labels.length + " label(s):\r" + lines.join("\r")
                        : "This " + o.constructor.name + " has no label.");
}
```

</details>

### line-check.jsx

Check every line of the selected story as the composer set it: justification, hyphens, keeps and spacing.

Shows: `kesHjViolation`, `kesHyphenationViolation`, `kesKeepsViolation`, `kesTightness`, `kesEndsWithHyphen`

<details><summary>Code</summary>

```javascript
// Check every line of the selected story as the composer set it: justification, hyphens, keeps and spacing.
// needs: Kohaku InDesign MCP, a text frame or text selected

var sel = app.selection[0];
if (!sel || !sel.hasOwnProperty("parentStory")) {
    alert("Select a text frame or some text first.");
} else {
    var lines = sel.parentStory.lines, found = [];
    for (var i = 0; i < lines.length; i++) {
        var l = lines[i], what = [];
        if (l.kesHjViolation > 50) what.push("H&J " + l.kesHjViolation);      // 0 none .. 100 a complete violation
        if (l.kesHyphenationViolation) what.push("unwanted hyphen");
        if (l.kesKeepsViolation) what.push("keep options broken");
        if (l.kesTightness == KesTightness.VERY_LOOSE) what.push("very loose");   // a KesTightness member
        if (l.kesTightness == KesTightness.VERY_TIGHT) what.push("very tight");
        if (l.kesEndsWithHyphen) what.push("ends with a hyphen");               // automatic ones too, which Find cannot see
        if (what.length) found.push("line " + (i + 1) + ": " + what.join(", ") + "   \"" + l.contents.substr(0, 30) + "\"");
    }
    alert(found.length ? found.slice(0, 30).join("\n") : "All " + lines.length + " line(s) are fine.");
}
```

</details>

### links-panel-selection.jsx

Links panel selection: read what is selected there, then select every missing link.

Shows: `kesSelectedLinks`

<details><summary>Code</summary>

```javascript
// Links panel selection: read what is selected there, then select every missing link.
// needs: Kohaku InDesign MCP, a document with placed files in front

var doc = app.activeDocument;

// Read: the links selected in the Links panel, in the panel's order ([] when the panel is hidden or shows another document).
var picked = doc.kesSelectedLinks;
var names = [];
for (var i = 0; i < picked.length; i++) names.push(picked[i].name);

// Write: select every missing link there. The Links panel is shown when it is hidden; [] would select none.
var missing = [];
for (var j = 0; j < doc.links.length; j++) {
    if (doc.links[j].status == LinkStatus.LINK_MISSING) missing.push(doc.links[j]);
}
doc.kesSelectedLinks = missing;

alert("Selected before: " + (names.length ? names.join(", ") : "none") +
      "\nNow selected in the Links panel: " + missing.length + " missing link(s).");
```

</details>

### list-spelling-errors.jsx

List the words InDesign marks with a wavy line in the front document - each with its kind and page - then offer to fix every repeated pair ("the the" -> "the").

Shows: `kesSpellingErrors`

<details><summary>Code</summary>

```javascript
// List the words InDesign marks with a wavy line in the front document - each with its kind and page - then offer to fix
// every repeated pair ("the the" -> "the"). The list is InDesign's own spelling record, as fresh as InDesign's last look: it
// checks when it is idle (never while a script runs), and keeps no record while Dynamic Spelling is off.
// needs: Kohaku InDesign MCP, a document in front, Edit > Spelling > Dynamic Spelling on a moment before

var list = app.activeDocument.kesSpellingErrors, lines = [], repeated = [], unchecked = 0;
for (var i = 0; i < list.length; i++) {
    var text = list[i][0], kind = list[i][1];        // each entry is [text, kind] - kind a KesSpellingErrorKind member
    if (kind == KesSpellingErrorKind.UNCHECKED) { unchecked++; continue; }
    var frames = text.parentTextFrames;              // (one frame's own: frame.texts[0].kesSpellingErrors)
    var where = frames.length == 0 ? "overset" : (frames[0].parentPage ? "page " + frames[0].parentPage.name : "pasteboard");
    lines.push(String(kind).toLowerCase().replace(/_/g, " ") + ": " + text.contents + " (" + where + ")");   // String(): the member's name
    if (kind == KesSpellingErrorKind.REPEATED) repeated.push(text);
}
if (unchecked > 0)
    lines.push(unchecked + " stretch(es) not checked yet - turn on Edit > Spelling > Dynamic Spelling, wait a moment, and run this again.");
alert(lines.length ? lines.join("\r") : "No word is marked.");

// Each entry keeps to its words when text before it is edited, so they can be fixed first to last.
if (repeated.length && confirm("Fix the " + repeated.length + " repeated pair(s) - keep the first word of each?")) {
    for (var r = 0; r < repeated.length; r++)
        repeated[r].contents = repeated[r].contents.split(" ")[0];
    alert(repeated.length + " fixed.");
}
```

</details>

### lock-selected-stories.jsx

Lock the text of the selected frames' stories against editing - or, when all of them are locked already, unlock them - in one undo step.

Shows: `kesLocked`

<details><summary>Code</summary>

```javascript
// Lock the text of the selected frames' stories against editing - or, when all of them are locked already, unlock them - in one
// undo step. A person cannot type, delete, cut or paste in a locked story, Find/Change passes it by, and a script cannot set its
// contents or insert into it; its formatting and its frames stay free (and a script's remove() and changecase() are not held).
// The lock is saved with the document and InDesign's menus cannot take it off: run this again (or open an IDML of the document)
// to unlock.
// needs: Kohaku InDesign MCP, text frames selected (or the text cursor in a story)

var stories = [], seen = {}, i;
for (i = 0; i < app.selection.length; i++)
    if (app.selection[i].hasOwnProperty("parentStory") && !seen[app.selection[i].parentStory.id]) {
        seen[app.selection[i].parentStory.id] = true;
        stories.push(app.selection[i].parentStory);
    }
if (stories.length == 0) {
    alert("Select text frames, or put the text cursor in a story, first.");
} else {
    var all = true, done = 0, refused = [];
    for (i = 0; i < stories.length; i++)
        if (!stories[i].kesLocked) all = false;
    app.doScript(function () {
        for (var s = 0; s < stories.length; s++) {
            try {
                stories[s].kesLocked = !all;
                done++;
            } catch (e) {
                refused.push(e.message);          // a story InCopy manages: check it in or out instead
            }
        }
    }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, all ? "Unlock Stories" : "Lock Stories");
    alert((all ? "Unlocked " : "Locked ") + done + " story(ies)." + (refused.length ? "\r" + refused.join("\r") : ""));
}
```

</details>

### look-changes.jsx

Remember how every page of the front document looks, and on the next run say which pages look different, and where - a story that recomposed, a font put in for a missing one, a link brought up to date, or another script's work: whatever...

Shows: `kesPixelHashGrid`

<details><summary>Code</summary>

```javascript
// Remember how every page of the front document looks, and on the next run say which pages look different, and where - a story
// that recomposed, a font put in for a missing one, a link brought up to date, or another script's work: whatever changes the
// look, whether a value says so or not. The grid is kept in the document's own script label, so the run after a save and an
// open compares too (keeping it changes the document - one undo step each run).
// needs: Kohaku InDesign MCP, a document open

var KEY = "kesLookGrid", COLS = 8, ROWS = 8;
if (app.documents.length == 0) {
    alert("Open a document first.");
} else {
    var doc = app.activeDocument, now = [], before = doc.extractLabel(KEY), lines = [];
    for (var i = 0; i < doc.pages.length; i++)
        now.push(doc.pages[i].kesPixelHashGrid(COLS, ROWS).join(","));
    if (before == "") {
        alert("Remembered how " + now.length + " page(s) look. Run this again to see what changed.");
    } else {
        var was = before.split("\n");
        for (var p = 0; p < now.length; p++) {
            if (p >= was.length) {
                lines.push("page " + doc.pages[p].name + ": new");
                continue;
            }
            var a = was[p].split(","), b = now[p].split(","), tiles = [];
            for (var t = 0; t < b.length; t++)
                if (a[t] != b[t])
                    tiles.push("column " + (t % COLS + 1) + " row " + (Math.floor(t / COLS) + 1));
            if (tiles.length)
                lines.push("page " + doc.pages[p].name + ": " + (tiles.length == COLS * ROWS ? "all of it" : tiles.join(", ")));
        }
        if (was.length > now.length)
            lines.push((was.length - now.length) + " page(s) fewer than before");
        alert(lines.length ? "Looks different (of " + COLS + " x " + ROWS + " tiles a page):\r" + lines.join("\r") : "Every page looks as it did.");
    }
    doc.insertLabel(KEY, now.join("\n"));
}
```

</details>

### low-resolution-images.jsx

List the placed images that print under 300 ppi - from each image's own pixels and the size it is placed at, what the Links panel's Info says one image at a time.

Shows: `kesPixelWidth`, `kesPixelHeight`, `kesWidth`, `kesHeight`

<details><summary>Code</summary>

```javascript
// List the placed images that print under 300 ppi - from each image's own pixels and the size it is placed at, what the Links
// panel's Info says one image at a time. Right for a rotated or skewed image too, where actualPpi times the size goes wrong.
// needs: Kohaku InDesign MCP, a document with placed images

var WANTED = 300;
if (app.documents.length == 0) {
    alert("Open a document first.");
} else {
    var keep = app.scriptPreferences.measurementUnit, low = [], images = 0;
    app.scriptPreferences.measurementUnit = MeasurementUnits.INCHES;      // kesWidth / kesHeight in inches: ppi straight off
    try {
        var graphics = app.activeDocument.allGraphics;
        for (var i = 0; i < graphics.length; i++) {
            var g = graphics[i];
            if (g.constructor.name != "Image")
                continue;
            images++;
            var ppi = Math.round(Math.min(g.kesPixelWidth / g.kesWidth, g.kesPixelHeight / g.kesHeight));
            if (ppi < WANTED)
                low.push((g.itemLink ? g.itemLink.name : "(embedded)") + ": " + ppi + " ppi (" + g.kesPixelWidth + " x " +
                         g.kesPixelHeight + " px" + (g.parentPage ? ", page " + g.parentPage.name : "") + ")");
        }
    } finally {
        app.scriptPreferences.measurementUnit = keep;
    }
    if (images == 0)
        alert("No placed image in this document.");
    else
        alert(low.length == 0 ? "All " + images + " image(s) print at " + WANTED + " ppi or more."
                              : low.length + " of " + images + " image(s) under " + WANTED + " ppi:\r" + low.join("\r"));
}
```

</details>

### manage-plug-ins.jsx

Manage Plug-Ins: every plug-in this InDesign has, what each one does, and which load at InDesign's next start - turned off and on here.

Shows: `kesPlugInList`, `kesPlugInDetails`, `kesTurnOffPlugIns`, `kesTurnOnPlugIns`, `kesShowInExplorer`, `kesBackUpPlugInConfig`

<details><summary>Code</summary>

```javascript
// Manage Plug-Ins: every plug-in this InDesign has, what each one does, and which load at InDesign's next start - turned off and
// on here. What a plug-in does is read from inside InDesign without taking it out: its menu items, panels, scripting, the data it
// keeps, what it works on, what it needs and what needs it. Turning off writes the plug-in's full path under =Exclude in
// PluginConfig.txt (the preferences folder) after a copy of the file is kept beside it; turning on takes the line away. Nothing
// changes before InDesign starts again. InDesign's required plug-ins and Kohaku InDesign MCP itself are never turned off, nor one
// that a plug-in staying on needs. InDesign warns as it starts when Adobe plug-ins are left out: its Ignore keeps them out, its
// Approve loads them all again. Taking an Adobe plug-in out may not take away what it shows: the menu items of the AI features,
// for one, are InDesign's own and stay when GenAI.apln is left out. Back Up Settings copies PluginConfig.txt beside itself, named with
// the date and time; Help says how all this works, and its Show the File in Explorer opens Explorer with PluginConfig.txt selected.
// needs: Kohaku InDesign MCP

(function () {
    var SHOW = ["Can be turned off", "Off at the next start", "Adobe's", "Others (third-party and your own)", "All"];
    var kindWord = function (k) {
        if (k == KesPlugInKind.REQUIRED) return "Required";
        if (k == KesPlugInKind.ADOBE) return "Adobe";
        if (k == KesPlugInKind.THIS) return "This one";
        return "Other";
    };
    var canTurn = function (row) { return row[2] == KesPlugInKind.ADOBE || row[2] == KesPlugInKind.OTHER; };
    var shown = function (row, which) {
        if (which == 0) return canTurn(row);
        if (which == 1) return !row[3];
        if (which == 2) return row[2] == KesPlugInKind.ADOBE;
        if (which == 3) return row[2] == KesPlugInKind.OTHER;
        return true;
    };

    var all = app.kesPlugInList;
    var w = new Window("dialog", "Manage Plug-Ins");
    w.alignChildren = "fill";
    var top = w.add("group");
    top.add("statictext", undefined, "Show:");
    var show = top.add("dropdownlist", undefined, SHOW);
    show.selection = 0;
    var count = top.add("statictext", undefined, "");
    count.characters = 40;
    var list = w.add("listbox", undefined, [], {
        numberOfColumns: 4, showHeaders: true, multiselect: true,
        columnTitles: ["Name", "Kind", "Next start", "What it does"], columnWidths: [230, 70, 75, 470]
    });
    list.preferredSize = [860, 260];
    w.add("statictext", undefined, "What the selected plug-in does:");
    var details = w.add("edittext", undefined, "", { multiline: true, readonly: true, scrolling: true });
    details.preferredSize = [860, 140];
    var said = w.add("statictext", undefined, "Changes take effect when InDesign starts again. When Adobe plug-ins are left out, InDesign warns as it starts: its Ignore keeps them out, its Approve loads them all again.", { multiline: true });
    said.preferredSize = [860, 34];
    var bottom = w.add("group");
    bottom.alignment = "fill";
    var files = bottom.add("group");
    files.alignment = ["left", "center"];
    var helpButton = files.add("button", undefined, "Help");
    var backUpButton = files.add("button", undefined, "Back Up Settings");
    var buttons = bottom.add("group");
    buttons.alignment = ["right", "center"];
    var offButton = buttons.add("button", undefined, "Turn Off at Next Start");
    var onButton = buttons.add("button", undefined, "Turn On at Next Start");
    var allButton = buttons.add("button", undefined, "Turn All Back On");
    buttons.add("button", undefined, "Close", { name: "cancel" });

    var fill = function () {
        list.removeAll();
        var n = 0, off = 0;
        for (var i = 0; i < all.length; i++) {
            if (!all[i][3]) off++;
            if (!shown(all[i], show.selection.index)) continue;
            var item = list.add("item", all[i][0]);
            item.subItems[0].text = kindWord(all[i][2]);
            item.subItems[1].text = all[i][3] ? "On" : "Off";
            item.subItems[2].text = all[i][5];
            item.row = all[i];
            n++;
        }
        count.text = n + " shown of " + all.length + " - " + off + " off at the next start";
        details.text = "";
    };
    var chosen = function () {
        var rows = [];
        if (list.selection)
            for (var i = 0; i < list.selection.length; i++) rows.push(list.selection[i].row);
        return rows;
    };
    show.onChange = fill;
    list.onChange = function () {
        var rows = chosen();
        if (!rows.length) { details.text = ""; return; }
        var lines = [], d = app.kesPlugInDetails(rows[0][1] || rows[0][0]);
        lines.push(rows[0][0] + " - " + kindWord(rows[0][2]) + (rows[0][1] ? " - " + rows[0][1] : ""));
        for (var i = 0; i < d.length; i++) lines.push(d[i][0] + ": " + d[i][1]);
        if (rows.length > 1) lines.push("", "(and " + (rows.length - 1) + " more selected)");
        details.text = lines.join("\r");
    };

    // Turns the rows off or on after asking; says what came of each, then reads the list again.
    var turn = function (off, rows) {
        var names = [], adobe = false, i;
        for (i = 0; i < rows.length; i++) {
            names.push(rows[i][1] || rows[i][0]);
            adobe = adobe || rows[i][2] == KesPlugInKind.ADOBE;
        }
        if (!names.length) { alert("Select one or more plug-ins first.", "Manage Plug-Ins"); return; }
        var shownNames = [];
        for (i = 0; i < rows.length && i < 15; i++) shownNames.push("   " + rows[i][0]);
        if (rows.length > 15) shownNames.push("   and " + (rows.length - 15) + " more");
        var ask = (off ? "Turn these off at InDesign's next start?" : "Turn these on again at InDesign's next start?") + "\r" + shownNames.join("\r") +
            "\r\rPluginConfig.txt is copied first, beside it." +
            (off && adobe ? "\rInDesign will warn as it starts that Adobe plug-ins are left out: press Ignore to keep them out (Approve loads them all again)." : "");
        if (!confirm(ask, false, "Manage Plug-Ins")) return;
        var answer = off ? app.kesTurnOffPlugIns(names) : app.kesTurnOnPlugIns(names), lines = [];
        for (i = 0; i < answer.length - 1; i++) lines.push((answer[i][1] ? "Done: " : "Not done: ") + answer[i][0] + " - " + answer[i][2]);
        lines.push("", answer[answer.length - 1][2]);
        alert(lines.join("\r"), "Manage Plug-Ins");
        all = app.kesPlugInList;
        fill();
    };
    // How it works, in a window of its own: what the list says, what a change writes, InDesign's warning, how to go back.
    helpButton.onClick = function () {
        var prefs = app.scriptPreferences.scriptsFolder.parent.parent;    // InDesign's preferences folder (InDesign Defaults is there)
        var config = File(prefs.fsName + "/PluginConfig.txt");
        var text = [
            "WHAT THE LIST SHOWS",
            "Every plug-in of this InDesign, those turned off too. Kind: Required - InDesign's own (.rpln), never turned off; Adobe - Adobe's (.apln); Other - a third party's or your own (.pln); This one - Kohaku InDesign MCP, never turned off here.",
            "What it does is read from inside InDesign, without taking the plug-in out: its menu items, panels, scripting, the data it keeps, what it works on, what it needs and what needs it. A plug-in not loaded now cannot be read.",
            "",
            "WHAT A CHANGE DOES",
            "Turn Off at Next Start writes the plug-in's full path under =Exclude in PluginConfig.txt; Turn On at Next Start takes the line away; Turn All Back On takes away every line this window wrote. Nothing changes until InDesign starts again.",
            "A plug-in another one needs is refused alone: turn the two off together.",
            "The file: " + config.fsName,
            "",
            "BACKUPS",
            "Before every change the file is copied to the folder Kohaku InDesign MCP Backups beside it, named with the date and time. Back Up Settings makes that copy now. To go back to one: quit InDesign, copy it over PluginConfig.txt (named without the date and time), start InDesign.",
            "",
            "ADOBE PLUG-INS",
            "With an Adobe plug-in left out, InDesign warns as it starts - each time it reads the plug-ins anew: after this change, an update, a plug-in installed or rebuilt. Its Ignore keeps them out; its Approve loads them all again, and the file keeps its lines (Turn On at Next Start or Turn All Back On takes them away).",
            "A plug-in left out cannot have its settings changed. InDesign keeps them in InDesign Defaults, in the same folder: InDesign holds that file while it runs, so copy it aside with InDesign quit.",
            "Taking an Adobe plug-in out may not take away what it shows: the AI features' menu items are InDesign's own, and stay when GenAI.apln is left out.",
            "",
            "IF INDESIGN DOES NOT START",
            "Delete the lines under =Exclude in PluginConfig.txt, or copy a backup over it, and start InDesign again."
        ].join("\r");
        var h = new Window("dialog", "How Manage Plug-Ins Works");
        h.alignChildren = "fill";
        var box = h.add("edittext", undefined, text, { multiline: true, readonly: true, scrolling: true });
        box.preferredSize = [640, 380];
        var row = h.add("group");
        row.alignment = "right";
        // The settings file's place (2026-11-25, the author: here in Help, not on the window): Explorer with PluginConfig.txt
        // selected - the preferences folder itself while there is no such file yet.
        var folderButton = row.add("button", undefined, "Show the File in Explorer");
        row.add("button", undefined, "OK", { name: "ok" });
        folderButton.onClick = function () {
            try { app.kesShowInExplorer(config.exists ? config.fsName : prefs.fsName); } catch (e) { alert(e.message, "Manage Plug-Ins"); }
        };
        h.show();
    };
    // A copy of PluginConfig.txt now, named with the date and time, shown in Explorer.
    backUpButton.onClick = function () {
        try {
            var copy = app.kesBackUpPlugInConfig();
            app.kesShowInExplorer(copy);
            alert("PluginConfig.txt was copied to\r" + copy + "\r\rTo go back to it: with InDesign quit, copy it over PluginConfig.txt (named without the date and time) in the folder above it.", "Manage Plug-Ins");
        } catch (e) {
            alert(e.message, "Manage Plug-Ins");
        }
    };
    offButton.onClick = function () { turn(true, chosen()); };
    onButton.onClick = function () { turn(false, chosen()); };
    allButton.onClick = function () {
        var rows = [];
        for (var i = 0; i < all.length; i++) if (all[i][6]) rows.push(all[i]);
        if (!rows.length) { alert("Nothing this window turned off is off now.", "Manage Plug-Ins"); return; }
        turn(false, rows);
    };

    fill();
    w.show();
})();
```

</details>

### missing-glyphs.jsx

Find the characters the font cannot show - the pink boxes - and select the first one: Preflight's Missing Glyph check, without opening Preflight (text in no frame is left out, as that check leaves it).

Shows: `kesFindMissingGlyphs`, `kesMissingGlyphs`

<details><summary>Code</summary>

```javascript
// Find the characters the font cannot show - the pink boxes - and select the first one: Preflight's Missing Glyph check, without
// opening Preflight (text in no frame is left out, as that check leaves it). With the text cursor in a story, that story's count
// is said too, overset text included.
// needs: Kohaku InDesign MCP, a document open

if (app.documents.length == 0) {
    alert("Open a document first.");
} else {
    var found = app.activeDocument.kesFindMissingGlyphs(), said = [];
    if (found.length == 0) {
        said.push("No missing glyph in this document.");
    } else {
        var first = found[0], s = String(first.contents), c = s.charCodeAt(0);
        if (c >= 0xD800 && c <= 0xDBFF && s.length > 1)
            c = (c - 0xD800) * 0x400 + (s.charCodeAt(1) - 0xDC00) + 0x10000;     // a character outside the BMP: its two halves
        var code = c.toString(16).toUpperCase();
        while (code.length < 4)
            code = "0" + code;
        app.select(first);
        said.push(found.length + " character(s) the font cannot show; the first is selected: U+" + code + " in " + first.appliedFont.name + ".");
    }
    var t = app.selection.length ? app.selection[0] : null;
    if (t && t.hasOwnProperty("parentStory"))
        said.push("This story: " + t.parentStory.kesMissingGlyphs.length + ", overset text included.");
    alert(said.join("\r"));
}
```

</details>

### move-rows-to-the-top.jsx

Move the selected table rows - or the row the text cursor is in - to the top of the table's body, under its header rows, whole, as dragging them does: their cells' formatting, styles, graphics and anchored objects go with them (a script...

Shows: `kesMove`

<details><summary>Code</summary>

```javascript
// Move the selected table rows - or the row the text cursor is in - to the top of the table's body, under its header rows, whole,
// as dragging them does: their cells' formatting, styles, graphics and anchored objects go with them (a script without kesMove
// copies contents over and loses what contents does not carry). One undo step.
// needs: Kohaku InDesign MCP, the text cursor in a table cell, or cells selected

var cell = null;
for (var o = app.selection.length ? app.selection[0] : null; o && o.constructor.name != "Application"; o = o.parent)
    if (o.constructor.name == "Cell") { cell = o; break; }

if (!cell) {
    alert("Put the text cursor in a table cell, or select cells.");
} else {
    var table = cell.parent, cells = cell.cells.everyItem().getElements(), first = table.rows.length, last = -1;
    for (var i = 0; i < cells.length; i++) {
        var r = cells[i].parentRow.index;
        if (r < first) first = r;
        if (r > last) last = r;
    }
    var top = table.headerRowCount;                   // the body's first row
    if (first == top) {
        alert("They are at the top already.");
    } else {
        var rows = (first == last) ? table.rows[first] : table.rows.itemByRange(first, last);
        try {
            rows.kesMove(table.rows[top], "before");     // side-by-side rows move together
            alert((last - first + 1) + " row(s) moved to the top of the body.");
        } catch (e) {
            alert(e.message);                         // a header or footer row; a merged cell across the edge
        }
    }
}
```

</details>

### note-numbers.jsx

The numbers the footnotes show - as Footnote Options count them (start number, restarts), not their places in the story.

Shows: `kesNumber`, `kesNumberText`, `kesNoteNumberText`

<details><summary>Code</summary>

```javascript
// The numbers the footnotes show - as Footnote Options count them (start number, restarts), not their places in the story.
// needs: Kohaku InDesign MCP, a document with footnotes in front

var doc = app.activeDocument, lines = [];
for (var s = 0; s < doc.stories.length; s++) {
    var notes = doc.stories[s].footnotes;
    for (var i = 0; i < notes.length; i++) {
        var fn = notes[i];
        // kesNumberText: as the reference in the text shows it; kesNoteNumberText: as the note itself starts.
        lines.push("note " + fn.kesNumber + ": in the text \"" + fn.kesNumberText + "\", at the note \"" + fn.kesNoteNumberText + "\"");
    }
}
alert(lines.length ? lines.slice(0, 40).join("\n") : "No footnotes in this document.");
```

</details>

### offset-path.jsx

Offset Path for the selected page items: Illustrator's Object > Path > Offset Path, which InDesign has not. _(not yet run on InDesign)_

Shows: `kesOffsetPath`

<details><summary>Code</summary>

```javascript
// Offset Path for the selected page items: Illustrator's Object > Path > Offset Path, which InDesign has not. Each selected item
// with a path of its own (a rectangle, an oval, a polygon, a line, a frame of text or of a graphic) gets a new polygon just
// behind it, its outline moved out from the item's - or in, for a negative offset - with the item's fill, stroke and
// transparency; its corner options are in the outline already. Kohaku InDesign MCP adds pageItem.kesOffsetPath, which makes it
// with the text wrap's own engine; a script alone can only borrow a contour text wrap for it. A selected group's items are
// offset one by one, a graphic's by its frame. All of it is one undo step.
// needs: Kohaku InDesign MCP, a document open, page items selected

(function () {
    if (app.documents.length == 0) {
        alert("Open a document first.");
        return;
    }
    var has = function (o, key) { return Object.prototype.hasOwnProperty.call(o, key); };

    // 1. The selected items with a path of their own - a group's items, each; a graphic's frame for the graphic.
    var items = [], seen = {}, i;
    var take = function (o) {
        if (o == null || !o.isValid)
            return;
        var kind = o.constructor.name;
        if (kind == "Group") {
            var inside = o.pageItems.everyItem().getElements();
            for (var g = 0; g < inside.length; g++)
                take(inside[g]);
            return;
        }
        if (kind == "Image" || kind == "EPS" || kind == "PDF" || kind == "ImportedPage" || kind == "WMF" || kind == "PICT")
            o = o.parent;
        if (!o.hasOwnProperty("paths") || has(seen, "u" + o.id))
            return;
        seen["u" + o.id] = true;
        items.push(o);
    };
    var selection = app.selection;
    for (i = 0; i < selection.length; i++)
        take(selection[i]);
    if (items.length == 0) {
        alert("Select a rectangle, an oval, a polygon, a line or a frame - or a group of them.", "Offset Path");
        return;
    }

    // 2. How far, and the corners - as Illustrator asks.
    var w = new Window("dialog", "Offset Path");
    w.alignChildren = "fill";
    w.add("statictext", undefined, items.length + " item(s): each gets a new polygon just behind it.");
    var row = w.add("group");
    row.add("statictext", undefined, "Offset:");
    var offset = row.add("edittext", undefined, "3 pt");
    offset.characters = 10;
    row.add("statictext", undefined, "(minus goes in)");
    var row2 = w.add("group");
    row2.add("statictext", undefined, "Joins:");
    var joins = row2.add("dropdownlist", undefined, ["Miter", "Round", "Bevel"]);
    joins.selection = 0;
    var row3 = w.add("group");
    row3.add("statictext", undefined, "Miter Limit:");
    var limit = row3.add("edittext", undefined, "4");
    limit.characters = 6;
    var buttons = w.add("group");
    buttons.alignment = "right";
    buttons.add("button", undefined, "OK", { name: "ok" });
    buttons.add("button", undefined, "Cancel", { name: "cancel" });
    if (w.show() != 1)
        return;
    // A bare number is in the rulers' unit, as InDesign's own fields take it; "3 pt", "2mm", "0.5in" as written.
    var text = offset.text.replace(/^\s+|\s+$/g, "");
    var amount = /^-?[0-9]*\.?[0-9]+$/.test(text) ? Number(text) : text;
    var miter = Number(limit.text);
    if (isNaN(miter) || miter < 1 || miter > 500) {
        alert("The miter limit is a number from 1 to 500.", "Offset Path");
        return;
    }

    // 3. Each item offset; the new ones selected.
    var made = [], failed = [];
    for (i = 0; i < items.length; i++) {
        try {
            made.push(items[i].kesOffsetPath(amount, joins.selection.text.toLowerCase(), miter));
        } catch (e) {
            failed.push((items[i].name != "" ? items[i].name : items[i].constructor.name) + ": " + String(e.message).replace(/^kes: /, ""));
        }
    }
    try { if (made.length > 0) app.select(made); } catch (e) {}
    if (failed.length > 0)
        alert(made.length + " item(s) offset.\rNot offset:\r" + failed.join("\r"), "Offset Path");
})();
```

</details>

### out-of-date-cross-references.jsx

List the front document's cross-references that are out of date - and what each would read after updating - without updating any of them: update() changes the document, and a check before export should not.

Shows: `kesOutOfDate`, `kesDestinationState`, `kesUpdatedContents`

<details><summary>Code</summary>

```javascript
// List the front document's cross-references that are out of date - and what each would read after updating - without updating
// any of them: update() changes the document, and a check before export should not. The page each source is on and where its
// destination stands (KesDestinationState.OK, MISSING, HIDDEN_LAYER...) are listed too.
// needs: Kohaku InDesign MCP, a document with cross-references in front

var doc = app.activeDocument, sources = doc.crossReferenceSources, lines = [];
for (var i = 0; i < sources.length; i++) {
    var s = sources[i];
    if (!s.kesOutOfDate) continue;
    var where = s.sourceText.parentTextFrames.length ? "page " + s.sourceText.parentTextFrames[0].parentPage.name : "overset";
    // kesUpdatedContents is the text as it will read (page numbers in); sourceText.contents holds a marker where a number stands,
    // so it is not printed. A destination in another document gives no text: its state is said instead.
    var will = s.kesUpdatedContents;
    lines.push(where + ": " + (will != "" ? "will read \"" + will + "\"" : "its destination is in another document, or missing") +
               (s.kesDestinationState == KesDestinationState.OK ? "" : " (destination: " + String(s.kesDestinationState).toLowerCase().replace(/_/g, " ") + ")"));
}
alert(lines.length ? lines.length + " of " + sources.length + " cross-reference(s) out of date:\r" + lines.join("\r")
                   : "All " + sources.length + " cross-reference(s) are up to date.");
```

</details>

### outline-a-cell.jsx

Draw a red rectangle over the selected table cell - where it is laid out, on its own page.

Shows: `kesGeometricBounds`, `kesParentPage`, `kesParentTextFrame`

<details><summary>Code</summary>

```javascript
// Draw a red rectangle over the selected table cell - where it is laid out, on its own page.
// needs: Kohaku InDesign MCP, a table cell selected (or the text cursor in one)

var sel = app.selection[0];
var cell = !sel ? null : (sel.constructor.name == "Cell" ? sel : (sel.parent && sel.parent.constructor.name == "Cell" ? sel.parent : null));
if (!cell) {
    alert("Select a table cell, or put the text cursor in one.");
} else {
    var page = cell.kesParentPage;              // null when the cell's row is overset or its frame is on the pasteboard
    if (!page) {
        alert("The cell is laid out on no page (" + (cell.kesParentTextFrame ? "its frame is on the pasteboard" : "overset") + ").");
    } else {
        // [top, left, bottom, right] in ruler coordinates and the script's units, as a rectangle's geometricBounds.
        var r = page.rectangles.add({ geometricBounds: cell.kesGeometricBounds, strokeColor: "None", fillColor: "None" });
        r.strokeColor = app.activeDocument.colors.itemByName("Red").isValid ? "Red" : "Black";
        r.strokeWeight = 1;
        alert("Outlined the cell on page " + page.name + " (frame " + cell.kesParentTextFrame.id + ").");
    }
}
```

</details>

### outline-stroke.jsx

Outline Stroke for the selected page items: Illustrator's Object > Path > Outline Stroke, which InDesign has not. _(not yet run on InDesign)_

Shows: `kesOutlineStroke`

<details><summary>Code</summary>

```javascript
// Outline Stroke for the selected page items: Illustrator's Object > Path > Outline Stroke, which InDesign has not. Each selected
// item's stroke becomes a filled polygon of exactly the shape it paints - as wide as the stroke and as its alignment places it,
// its corners and a line's ends as the stroke draws them - just in front of the item (pageItem.kesOutlineStroke, Kohaku
// InDesign MCP's). The item's own stroke is then taken off: its fill and what it holds stay, and an item left with nothing to
// show (no fill, nothing in it - a line, an empty frame) is removed. A solid stroke only: a dashed, dotted or striped one, or one
// with arrowheads, is left as it is, and said. A selected group's items are outlined one by one. All of it is one undo step.
// needs: Kohaku InDesign MCP, a document open, page items selected

(function () {
    if (app.documents.length == 0) {
        alert("Open a document first.");
        return;
    }
    var has = function (o, key) { return Object.prototype.hasOwnProperty.call(o, key); };

    // 1. The selected items with a path of their own - a group's items, each; a graphic's frame for the graphic.
    var items = [], seen = {}, i;
    var take = function (o) {
        if (o == null || !o.isValid)
            return;
        var kind = o.constructor.name;
        if (kind == "Group") {
            var inside = o.pageItems.everyItem().getElements();
            for (var g = 0; g < inside.length; g++)
                take(inside[g]);
            return;
        }
        if (kind == "Image" || kind == "EPS" || kind == "PDF" || kind == "ImportedPage" || kind == "WMF" || kind == "PICT")
            o = o.parent;
        if (!o.hasOwnProperty("paths") || has(seen, "u" + o.id))
            return;
        seen["u" + o.id] = true;
        items.push(o);
    };
    var selection = app.selection;
    for (i = 0; i < selection.length; i++)
        take(selection[i]);
    if (items.length == 0) {
        alert("Select a stroked rectangle, oval, polygon, line or frame - or a group of them.", "Outline Stroke");
        return;
    }

    // 2. Each stroke outlined, then taken off the item - the item itself removed when nothing of it would show.
    var made = [], failed = [], removed = 0;
    for (i = 0; i < items.length; i++) {
        var item = items[i];
        var label = (item.name != "") ? item.name : item.constructor.name;
        try {
            made.push(item.kesOutlineStroke());
        } catch (e) {
            failed.push(label + ": " + String(e.message).replace(/^kes: /, ""));
            continue;
        }
        var holds = (item.constructor.name == "TextFrame") || item.allPageItems.length > 0;
        if (!holds && item.fillColor.name == "None") {
            item.remove();
            removed++;
        } else
            item.strokeColor = "None";
    }
    try { if (made.length > 0) app.select(made); } catch (e) {}
    if (failed.length > 0)
        alert(made.length + " stroke(s) outlined" + (removed > 0 ? " (" + removed + " item(s) with nothing else to show removed)" : "") +
              ".\rNot outlined:\r" + failed.join("\r"), "Outline Stroke");
})();
```

</details>

### override-master-items.jsx

Override every master page item shown on the active page, each where the master shows it - InDesign's own Override All Master Page Items puts them there, and the DOM's override() can land them off (a document made in one page size and tu...

Shows: `kesOverride`

<details><summary>Code</summary>

```javascript
// Override every master page item shown on the active page, each where the master shows it - InDesign's own Override All
// Master Page Items puts them there, and the DOM's override() can land them off (a document made in one page size and turned
// another, facing pages: UserVoice 38904757). Items that cannot be overridden are counted, not stopped at.
// needs: Kohaku InDesign MCP, a document in front whose active page shows master page items

var page = app.activeWindow.activePage, items = page.masterPageItems, done = 0, skipped = [];
for (var i = 0; i < items.length; i++) {
    try {
        items[i].kesOverride(page);
        done++;
    } catch (e) {
        skipped.push(items[i].constructor.name + ": " + e.message);     // overridden already, not allowed to be...
    }
}
alert(done + " master item(s) overridden on page " + page.name + "." + (skipped.length ? "\r" + skipped.join("\r") : ""));
```

</details>

### page-layout-grid.jsx

Say whether the page in front follows its master's layout grid or has a grid of its own, and where its grid starts - the Layout Grid dialog's two settings scripting has no name for.

Shows: `kesUseMasterGrid`, `kesGridStartingPoint`

<details><summary>Code</summary>

```javascript
// Say whether the page in front follows its master's layout grid or has a grid of its own, and where its grid starts - the
// Layout Grid dialog's two settings scripting has no name for. (Both can be set: page.kesUseMasterGrid = false;
// page.kesGridStartingPoint = "TopInside";)
// needs: Kohaku InDesign MCP, a document

var page = app.activeWindow.activePage;
alert("Page " + page.name + (page.kesUseMasterGrid ? " follows its master's layout grid." : " has a layout grid of its own.") +
      "\rThe grid starts: " + page.kesGridStartingPoint, "Layout Grid");
```

</details>

### pages-that-look-different.jsx

Say which pages of the front document look different from when remember-page-looks.jsx remembered them, and where on each page - then turn to the first one.

Shows: `kesPixelHashGrid`

<details><summary>Code</summary>

```javascript
// Say which pages of the front document look different from when remember-page-looks.jsx remembered them, and where on each page
// - then turn to the first one. A story that reflowed, a font put in for a missing one, an image updated, a colour redefined:
// whatever changed the look, whether a value says so or not. Each page is drawn small as it prints and compared in 8 x 8 parts
// (kesPixelHashGrid). Nothing goes into the document.
// needs: Kohaku InDesign MCP, a document open whose looks remember-page-looks.jsx remembered

var COLS = 8, ROWS = 8;
var ACROSS = ["left", "middle", "right"], DOWN = ["top", "middle", "bottom"];

// Where a document's looks are kept (the same as remember-page-looks.jsx's).
function lookFile(doc) {
    var where;
    try { where = doc.fullName.fsName; } catch (e) { where = "unsaved " + doc.name; }
    var folder = Folder(Folder.temp + "/kes-page-looks");
    if (!folder.exists)
        folder.create();
    return File(folder + "/" + encodeURIComponent(where).replace(/[^A-Za-z0-9]/g, "_").slice(-120) + ".txt");
}

if (app.documents.length == 0) {
    alert("Open a document first.");
} else {
    var doc = app.activeDocument, f = lookFile(doc);
    if (!f.exists) {
        alert("Run Remember How the Pages Look first, change the document, then run this.");
    } else {
        f.encoding = "UTF-8";
        f.open("r");
        var was = f.read().split("\n"), when = was.shift(), lines = [], first = -1;
        f.close();
        for (var p = 0; p < doc.pages.length; p++) {
            var now = doc.pages[p].kesPixelHashGrid(COLS, ROWS), part = was[p] ? was[p].split("\t") : null;
            var before = part ? part[1].split(",") : [], places = {}, named = [], changed = 0;
            for (var t = 0; t < now.length; t++)
                if (now[t] != before[t]) {
                    changed++;
                    var place = DOWN[Math.floor(Math.floor(t / COLS) * 3 / ROWS)] + " " + ACROSS[Math.floor((t % COLS) * 3 / COLS)];
                    if (!places[place]) { places[place] = true; named.push(place); }
                }
            if (!part)
                lines.push("page " + doc.pages[p].name + ": a new page");
            else if (changed == now.length)
                lines.push("page " + doc.pages[p].name + ": all of it");
            else if (changed)
                lines.push("page " + doc.pages[p].name + ": " + named.join(", "));
            if ((changed || !part) && first < 0)
                first = p;
        }
        if (was.length > doc.pages.length)
            lines.push((was.length - doc.pages.length) + " page(s) fewer than then");
        if (first >= 0)
            try { app.activeWindow.activePage = doc.pages[first]; } catch (e) {}     // turn to the first one
        alert(lines.length ? "Looks different since " + when + ":\r" + lines.join("\r") : "Every page looks as it did at " + when + ".");
    }
}
```

</details>

### pages-that-use-transparency.jsx

Say which pages of the front document use transparency - what the Pages panel marks with a checkerboard, and what is flattened when the document goes to PDF/X-1a or to a printer that knows no transparency.

Shows: `kesUsesTransparency`

<details><summary>Code</summary>

```javascript
// Say which pages of the front document use transparency - what the Pages panel marks with a checkerboard, and what is
// flattened when the document goes to PDF/X-1a or to a printer that knows no transparency.
// needs: Kohaku InDesign MCP, a document

var doc = app.activeDocument, with_ = [];
for (var i = 0; i < doc.pages.length; i++)
    if (doc.pages[i].kesUsesTransparency) with_.push(doc.pages[i].name);
alert(with_.length ? with_.length + " of " + doc.pages.length + " page(s) use transparency:\r" + with_.join(", ") : "No page of the document uses transparency.", "Transparency");
```

</details>

### path-lengths.jsx

Add up the length of the selected paths - a cutting line's or a stitching line's length, curves and all, as Illustrator's pathItem.length gives it, after the items' own scaling.

Shows: `kesPathLength`

<details><summary>Code</summary>

```javascript
// Add up the length of the selected paths - a cutting line's or a stitching line's length, curves and all, as Illustrator's
// pathItem.length gives it, after the items' own scaling. A group is opened into its items; a text frame's path is its frame.
// Said in the document's horizontal ruler units (kesPathLength answers in the script's units, which follow the rulers).
// needs: Kohaku InDesign MCP, paths selected (lines, shapes, frames, groups of them)

var UNITS = {};
UNITS[MeasurementUnits.POINTS] = "pt";
UNITS[MeasurementUnits.PICAS] = "picas";
UNITS[MeasurementUnits.INCHES] = "in";
UNITS[MeasurementUnits.INCHES_DECIMAL] = "in";
UNITS[MeasurementUnits.MILLIMETERS] = "mm";
UNITS[MeasurementUnits.CENTIMETERS] = "cm";
UNITS[MeasurementUnits.CICEROS] = "ciceros";
UNITS[MeasurementUnits.PIXELS] = "px";
UNITS[MeasurementUnits.Q] = "Q";
UNITS[MeasurementUnits.HA] = "H";

var total = 0, count = 0;
var add = function (item) {
    if (item.constructor.name == "Group") {
        for (var i = 0; i < item.pageItems.length; i++)
            add(item.pageItems[i]);
        return;
    }
    try { total += item.kesPathLength; count++; } catch (e) {}     // not a path: text, an image
};
if (app.documents.length == 0) {
    alert("Open a document first.");
} else {
    var keep = app.scriptPreferences.measurementUnit, unit = app.activeDocument.viewPreferences.horizontalMeasurementUnits;
    if (!UNITS.hasOwnProperty(unit)) {
        unit = MeasurementUnits.POINTS;           // a unit of its own (custom, agates...): in points
    }
    app.scriptPreferences.measurementUnit = unit;
    try {
        for (var s = 0; s < app.selection.length; s++)
            add(app.selection[s]);
    } finally {
        app.scriptPreferences.measurementUnit = keep;
    }
    if (count == 0)
        alert("Select one or more paths first.");
    else
        alert(count + " path(s), " + Math.round(total * 100) / 100 + " " + UNITS[unit] + " long in all.");
}
```

</details>

### pdf-comments-and-what-they-are-on.jsx

For every PDF comment imported into the front document (File > Import PDF Comments), say what it is on: the text it highlights or strikes through, a page item, or a page - which scripting does not say. _(not yet run on InDesign)_

Shows: `kesTarget`, `kesText`

<details><summary>Code</summary>

```javascript
// For every PDF comment imported into the front document (File > Import PDF Comments), say what it is on: the text it
// highlights or strikes through, a page item, or a page - which scripting does not say.
// needs: Kohaku InDesign MCP, a document with imported PDF comments

var comments = app.activeDocument.pdfComments, lines = [];
for (var i = 0; i < comments.length && i < 15; i++) {
    var target = comments[i].kesTarget, text = comments[i].kesText;
    if (target == null) lines.push((i + 1) + ". on nothing (the place it was on is gone)");
    else if (text != null) lines.push((i + 1) + ". on the text \"" + String(text.contents).substr(0, 40) + "\"");
    else lines.push((i + 1) + ". on a " + target.constructor.name);
}
alert(comments.length ? lines.join("\r") : "The document has no imported PDF comment.", "PDF Comments");
```

</details>

### pdf-page-boxes.jsx

Read a PDF file without placing it: the boxes of its first page as the file states them (media, crop, trim, bleed, art), its rotation - and, for a PDF InDesign exported, which InDesign pages each of its pages came from.

Shows: `kesPDFPageBoxes`, `kesPDFSourcePages`

<details><summary>Code</summary>

```javascript
// Read a PDF file without placing it: the boxes of its first page as the file states them (media, crop, trim, bleed, art),
// its rotation - and, for a PDF InDesign exported, which InDesign pages each of its pages came from. FILE names the file;
// left empty, the script asks for one.
// needs: Kohaku InDesign MCP

var FILE = "";

var file = FILE ? File(FILE) : File.openDialog("A PDF file", "PDF:*.pdf");
if (file != null) {
    var boxes = app.kesPDFPageBoxes(file, 1), names = ["media", "crop", "trim", "bleed", "art"], lines = [];
    for (var i = 0; i < 5; i++)
        lines.push(names[i] + " box: " + (boxes[i] && boxes[i].length ? boxes[i].join(", ") : "(not stated)"));
    lines.push("rotation: " + boxes[5]);
    var from = app.kesPDFSourcePages(file);
    lines.push("", from.length ? "Exported by InDesign: page 1 came from the page(s) of id " + from[0][0].join(", ") : "Not a PDF InDesign exported (it says nothing of where its pages came from).");
    alert(lines.join("\r"), decodeURI(file.name) + ", page 1");
}
```

</details>

### picture-as-a-table.jsx

A picture as a table: select a picture (a frame with an image, a shape, a group) and a table is made over it whose cells are filled with the picture's colours - a mosaic, a pattern for cross-stitch or beads, pixel art that is a real tabl...

Shows: `kesColorsAt`

<details><summary>Code</summary>

```javascript
// A picture as a table: select a picture (a frame with an image, a shape, a group) and a table is made over it whose cells
// are filled with the picture's colours - a mosaic, a pattern for cross-stitch or beads, pixel art that is a real table: type
// in its cells, resize its rows. pageItem.kesColorsAt reads the picture's colour at every cell in one call. One undo step.
// needs: Kohaku InDesign MCP, a picture selected

var CELL = 10;                  // a cell's side, in points
var SHADES = 6;                 // how many shades of each of red, green and blue: few colours, as a pattern wants
var HIDE = true;                // the picture hidden afterwards

var picture = app.selection.length ? app.selection[0] : null;
if (picture == null || !picture.hasOwnProperty("geometricBounds")) {
    alert("Select a picture first - a frame with an image, a shape, a group.");
} else {
    var doc = app.activeDocument, unit = app.scriptPreferences.measurementUnit, redraw = app.scriptPreferences.enableRedraw, said = "";
    app.scriptPreferences.measurementUnit = MeasurementUnits.POINTS;
    // (the window is not drawn anew after each step: with the table in view, filling its cells took thirty times as long)
    app.scriptPreferences.enableRedraw = false;
    try {
        app.doScript(function () {
            var b = picture.geometricBounds, where = picture.parentPage != null ? picture.parentPage : doc.layoutWindows[0].activeSpread;
            var cols = Math.max(1, Math.floor((b[3] - b[1]) / CELL)), rows = Math.max(1, Math.floor((b[2] - b[0]) / CELL));
            if (cols > 200 || rows * cols > 10000)
                throw new Error(rows + " rows of " + cols + " cells: make CELL larger (200 columns, 10000 cells at the most).");
            var places = [], r, c;
            for (r = 0; r < rows; r++)
                for (c = 0; c < cols; c++)
                    places.push([b[1] + (c + 0.5) * CELL, b[0] + (r + 0.5) * CELL, CELL, CELL]);
            var seen = picture.kesColorsAt(places);                 // [[red, green, blue, cover, dark], ...]

            var frame = where.textFrames.add({ geometricBounds: [b[0], b[1], b[0] + rows * CELL + 2, b[1] + cols * CELL + 2] });
            frame.fillColor = "None";
            frame.strokeColor = "None";
            frame.parentStory.pointSize = 2;                         // (a row is no lower than its text is high)
            frame.parentStory.leading = 2;
            var table = frame.insertionPoints[0].tables.add({ bodyRowCount: rows, columnCount: cols });
            // No insets and no edges, by ONE cell style: the eight values set on every cell took four times as long.
            var plain = doc.cellStyles.itemByName("Picture as a Table");
            if (!plain.isValid)
                plain = doc.cellStyles.add({ name: "Picture as a Table", topInset: 0, bottomInset: 0, leftInset: 0, rightInset: 0,
                    topEdgeStrokeWeight: 0, bottomEdgeStrokeWeight: 0, leftEdgeStrokeWeight: 0, rightEdgeStrokeWeight: 0 });
            table.cells.everyItem().appliedCellStyle = plain;
            table.columns.everyItem().width = CELL;
            table.rows.everyItem().autoGrow = false;
            table.rows.everyItem().height = CELL;

            // Each cell's colour, held to SHADES shades - "" where the picture draws on less than half of the cell, which is
            // left empty. A colour is made once; a run of cells of one colour in a row is filled in one go.
            var names = [], values = {}, colours = {}, filled = 0, cells = table.cells, i;
            for (i = 0; i < seen.length; i++) {
                if (seen[i][3] < 0.5) { names.push(""); continue; }
                // (a grey - its red, green and blue within half a shade of each other - is held to ONE shade for all three: held
                //  each by itself, a grey that lies between two shades comes out tinted, a pale blue cell among the white)
                var v = [], low = Math.min(seen[i][0], seen[i][1], seen[i][2]), high = Math.max(seen[i][0], seen[i][1], seen[i][2]);
                var grey = (high - low) < 255 / (SHADES - 1) / 2, mean = (seen[i][0] + seen[i][1] + seen[i][2]) / 3;
                for (var part = 0; part < 3; part++)
                    v.push(Math.round(Math.round((grey ? mean : seen[i][part]) / 255 * (SHADES - 1)) / (SHADES - 1) * 255));
                var name = "Table " + v.join(" ");
                names.push(name);
                values[name] = v;
            }
            for (r = 0; r < rows; r++)
                for (c = 0; c < cols;) {
                    var run = names[r * cols + c], last = c;
                    while (last + 1 < cols && names[r * cols + last + 1] == run) last++;
                    if (run != "") {
                        if (!colours[run]) {
                            var had = doc.colors.itemByName(run);
                            colours[run] = had.isValid ? had : doc.colors.add({ name: run, model: ColorModel.PROCESS, space: ColorSpace.RGB, colorValue: values[run] });
                        }
                        cells.itemByRange(r * cols + c, r * cols + last).fillColor = colours[run];
                        filled += last - c + 1;
                    }
                    c = last + 1;
                }
            if (HIDE) picture.visible = false;
            said = rows + " rows of " + cols + " cells, " + filled + " filled." + (HIDE ? "\rThe picture is hidden: Object > Show All on Spread shows it again." : "");
        }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Picture as a Table");
    } catch (e) {
        said = e.message;
    } finally {
        app.scriptPreferences.measurementUnit = unit;
        app.scriptPreferences.enableRedraw = redraw;
    }
    alert(said, "Picture as a Table");
}
```

</details>

### place-every-pdf-page.jsx

Place every page of a PDF, one to a page of the front document, adding pages as needed - in one undo step.

Shows: `kesPDFPageCount`

<details><summary>Code</summary>

```javascript
// Place every page of a PDF, one to a page of the front document, adding pages as needed - in one undo step. A script cannot ask
// InDesign how many pages a PDF has - and for a page the file does not have, InDesign places page 1 again, silently - so the
// count comes first.
// needs: Kohaku InDesign MCP, a document open

if (app.documents.length == 0) {
    alert("Open a document first.");
} else {
    var f = File.openDialog("Choose a PDF to place", "*.pdf");
    if (f) {
        var doc = app.activeDocument, n = app.kesPDFPageCount(f), keep = app.pdfPlacePreferences.pageNumber;
        try {
            app.doScript(function () {
                for (var p = 1; p <= n; p++) {
                    app.pdfPlacePreferences.pageNumber = p;
                    var page = (p <= doc.pages.length) ? doc.pages[p - 1] : doc.pages.add();
                    page.place(f);
                }
            }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Place Every PDF Page");
        } finally {
            app.pdfPlacePreferences.pageNumber = keep;     // the application's setting, as it was
        }
        alert(n + " page(s) of " + decodeURI(f.name) + " placed.");
    }
}
```

</details>

### placed-pdf-report.jsx

List the placed PDFs of the front document that hold transparency, and the spot colours each brought with it - what to look at before the file goes to print: a press that wants PDF/X-1a takes no live transparency, and a spot colour that...

Shows: `kesHasTransparency`, `kesSpotColors`

<details><summary>Code</summary>

```javascript
// List the placed PDFs of the front document that hold transparency, and the spot colours each brought with it - what to look at
// before the file goes to print: a press that wants PDF/X-1a takes no live transparency, and a spot colour that should have been
// process prints on a plate of its own. What InDesign read of each PDF when it was placed.
// needs: Kohaku InDesign MCP, a document with placed PDFs

if (app.documents.length == 0) {
    alert("Open a document first.");
} else {
    var graphics = app.activeDocument.allGraphics, lines = [], pdfs = 0;
    for (var i = 0; i < graphics.length; i++) {
        var g = graphics[i];
        if (g.constructor.name != "PDF")
            continue;
        pdfs++;
        var spots = g.kesSpotColors, names = [];
        for (var k = 0; k < spots.length; k++)
            names.push(spots[k].name);
        if (!g.kesHasTransparency && names.length == 0)
            continue;
        var file = g.itemLink ? g.itemLink.name : "(embedded)";
        var where = g.parentPage ? "page " + g.parentPage.name : "the pasteboard";
        lines.push(file + " on " + where + ": " + (g.kesHasTransparency ? "transparency" : "no transparency") +
                   (names.length ? "; spot colours: " + names.join(", ") : ""));
    }
    if (pdfs == 0)
        alert("No placed PDF in this document.");
    else
        alert(lines.length == 0 ? pdfs + " placed PDF(s): no transparency and no spot colour in any."
                                : lines.length + " of " + pdfs + " placed PDF(s):\r" + lines.join("\r"));
}
```

</details>

### plug-ins-report.jsx

Say what plug-ins this InDesign has and how many of them run: every plug-in InDesign knows of is loaded, or is not for a reason - not for this product, not for this feature set (a Japanese InDesign leaves some out, a Roman one others), f...

Shows: `kesPlugIns`, `kesPlugInsWithData`

<details><summary>Code</summary>

```javascript
// Say what plug-ins this InDesign has and how many of them run: every plug-in InDesign knows of is loaded, or is not for a
// reason - not for this product, not for this feature set (a Japanese InDesign leaves some out, a Roman one others),
// failed. Then the plug-ins that have written into the front document, with whether each is here and whether InDesign
// warns of it when it is not.
// needs: Kohaku InDesign MCP

// Each plug-in is [name, version, file, state, company, why]: state a KesPlugInState member (String() gives its name), why
// what InDesign says of one that is not loaded.
function words(member) { return String(member).toLowerCase().replace(/_/g, " "); }
// What InDesign does with the document when the plug-in is missing - a KesPlugInImportance member.
function ifMissing(importance) {
    if (importance == KesPlugInImportance.CRITICAL) return "if missing: the document does not open";
    if (importance == KesPlugInImportance.IGNORE) return "if missing: nothing said";
    return "if missing: a warning";                                  // KesPlugInImportance.DEFAULT_VALUE
}
var all = app.kesPlugIns, states = {}, order = [], others = [];
for (var i = 0; i < all.length; i++) {
    var state = words(all[i][3]);
    if (!states[state]) { states[state] = 0; order.push(state); }
    states[state]++;
    if (all[i][3] != KesPlugInState.LOADED && others.length < 12) others.push("   " + all[i][0] + " - " + state + (all[i][5] ? ": " + all[i][5] : ""));
}
var lines = [all.length + " plug-ins:"];
for (i = 0; i < order.length; i++) lines.push("   " + states[order[i]] + " " + order[i]);
if (others.length) lines.push("Not loaded, the first of them:", others.join("\r"));
if (app.documents.length) {
    var mine = app.activeDocument.kesPlugInsWithData;
    lines.push("", "Written into " + app.activeDocument.name + ": " + mine.length);
    for (i = 0; i < mine.length && i < 12; i++)
        lines.push("   " + mine[i][0] + (mine[i][2] ? " - MISSING here" : "") + " (" + ifMissing(mine[i][3]) + ")");
}
alert(lines.join("\r"), "Plug-ins");
```

</details>

### qr-codes-new-url.jsx

Point every web QR code of the front document at a new address, keeping each one's colour.

Shows: `kesQRCodes`, `kesQRCodeType`, `kesQRCodeContents`, `kesQRCodeColor`

<details><summary>Code</summary>

```javascript
// Point every web QR code of the front document at a new address, keeping each one's colour.
// needs: Kohaku InDesign MCP, a document with QR codes in front

var OLD = "example.com", NEW = "example.org";
var codes = app.activeDocument.kesQRCodes;      // every QR code, as the frames that hold them - parent pages, groups, tables, hidden layers too
var changed = [];
for (var i = 0; i < codes.length; i++) {
    var frame = codes[i];
    // The contents in the order of the create...QRCode method's arguments: Web [urlLink], Text [plainText],
    // SMS [cellNumber, textMessage], Email [emailAddress, subject, body], vCard [firstName, lastName, ...].
    if (frame.kesQRCodeType != "Web") continue;
    var url = frame.kesQRCodeContents[0];
    if (url.indexOf(OLD) < 0) continue;
    frame.kesQRCodeContents = [url.split(OLD).join(NEW)];    // made again, same kind and colour, as Object > Edit QR Code does
    changed.push(frame.kesQRCodeContents[0] + " (" + frame.kesQRCodeColor.name + ")");
}
alert(codes.length + " QR code(s); " + changed.length + " changed" + (changed.length ? ":\n" + changed.join("\n") : "."));
```

</details>

### rainbow-text.jsx

Colour the selected text - or the text of the selected frames - through the colours of the rainbow, from its first character to its last: every character is given its colour by a formula of how far along the text it is (text.kesStyleEach...

Shows: `kesStyleEach`

<details><summary>Code</summary>

```javascript
// Colour the selected text - or the text of the selected frames - through the colours of the rainbow, from its first
// character to its last: every character is given its colour by a formula of how far along the text it is
// (text.kesStyleEach's u, 0 at the first character and 1 at the last). FORMULA can say other things of each character:
// "size = 8 + 10*u" grows the text, "shift = 3*sin(i/2)" sets it on a wave, "rotate = 12*sin(i)" rocks its letters.
// One undo step.
// needs: Kohaku InDesign MCP, text or text frames selected

var FORMULA = "hue = 300*u; sat = 90; bri = 85";

var texts = [], seen = {}, i;
for (i = 0; i < app.selection.length; i++) {
    var item = app.selection[i];
    if (item.constructor.name == "TextFrame") {
        if (!seen[item.parentStory.id]) {
            seen[item.parentStory.id] = true;
            texts.push(item.parentStory);
        }
    } else if (item.hasOwnProperty("characters") && item.hasOwnProperty("parentStory") && item.characters.length > 0) {
        texts.push(item);                         // selected text (the cursor alone has no character)
    }
}
if (texts.length == 0) {
    alert("Select some text, or text frames, first.");
} else {
    var done = 0, refused = [];
    app.doScript(function () {
        for (var t = 0; t < texts.length; t++) {
            try {
                texts[t].kesStyleEach(FORMULA);
                done += texts[t].characters.length;
            } catch (e) {
                refused.push(e.message);
            }
        }
    }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Rainbow Text");
    alert(done + " character(s) coloured." + (refused.length ? "\r" + refused.join("\r") : ""));
}
```

</details>

### read-a-value-by-its-idml-name.jsx

Read a value InDesign keeps and an IDML file carries, by the name the IDML writes it under - for what scripting has no name for.

Shows: `kesIdmlValue`

<details><summary>Code</summary>

```javascript
// Read a value InDesign keeps and an IDML file carries, by the name the IDML writes it under - for what scripting has no
// name for. NAME is the name, or a path through objects with / between; the object is the selected frame's story (a page,
// a style, a page item, the document do as well).
// needs: Kohaku InDesign MCP, a text frame selected

var NAME = "StoryPreference/StoryOrientation";

if (app.selection.length == 0 || !app.selection[0].hasOwnProperty("parentStory")) {
    alert("Select a text frame first.");
} else {
    try {
        alert(NAME + " = " + app.kesIdmlValue(app.selection[0].parentStory, NAME), "A Value by Its IDML Name");
    } catch (e) {
        alert(e.message, "A Value by Its IDML Name");     // no such name: the words list the names the object has
    }
}
```

</details>

### record-a-moving-picture.jsx

Record what a script shows as an animated WebP - a moving picture any browser plays, as it plays an animated GIF: one line before the loop that moves things (page.kesRecordWebP), one after it (app.kesRecordEnd), and every app.kesShowNow...

Shows: `kesRecordWebP`, `kesRecordEnd`, `kesShowNow`, `kesStyleEach`, `kesName`

<details><summary>Code</summary>

```javascript
// Record what a script shows as an animated WebP - a moving picture any browser plays, as it plays an animated GIF: one line
// before the loop that moves things (page.kesRecordWebP), one after it (app.kesRecordEnd), and every app.kesShowNow in
// between is a frame, shown for as long as kesShowNow was given. Here a line of letters waves and runs through the colours
// for two seconds; the file goes to the desktop, and its place is said.
// needs: Kohaku InDesign MCP

var FILE = "";                  // the file to write; "" - kes-moving-picture.webp on the desktop
var FRAMES = 50;                // how many pictures
var MILLISECONDS = 40;          // how long each is shown: 40 is 25 a second
var RESOLUTION = 96;            // pixels an inch

var P = MeasurementUnits.POINTS;
var doc = app.documents.add(true, undefined, { documentPreferences: { facingPages: false, pagesPerDocument: 1, pageWidth: "420pt", pageHeight: "150pt" },
    viewPreferences: { horizontalMeasurementUnits: P, verticalMeasurementUnits: P, textSizeMeasurementUnits: P, typographicMeasurementUnits: P,
                       strokeMeasurementUnits: P, rulerOrigin: RulerOrigin.PAGE_ORIGIN } });
try { doc.cjkGridPreferences.showAllLayoutGrids = false; } catch (e) {}
doc.kesName = "Moving Picture";
var page = doc.pages[0], win = doc.layoutWindows[0];
var frame = page.textFrames.add({ geometricBounds: [48, 20, 110, 400], contents: "A moving picture from InDesign" });
var story = frame.parentStory;
story.pointSize = 26;
story.justification = Justification.CENTER_ALIGN;
win.zoom(ZoomOptions.FIT_PAGE);

var file = FILE != "" ? new File(FILE) : new File(Folder.desktop + "/kes-moving-picture.webp");
var redraw = app.scriptPreferences.enableRedraw;
var mode = win.screenMode, written = null, said = "";
try {
    win.screenMode = ScreenModeOptions.PREVIEW_TO_PAGE;
    // Only kesShowNow draws while this moves: left to itself InDesign draws the window after a step of the script while the
    // page is in view, and what stands between two pictures shows for a moment.
    app.scriptPreferences.enableRedraw = false;
    page.kesRecordWebP(file, { exportResolution: RESOLUTION }, 80);        // from here on, every kesShowNow is a frame
    for (var k = 0; k < FRAMES; k++) {
        var phase = (2 * Math.PI * k / FRAMES).toFixed(4);                  // once round in FRAMES pictures: the end meets the beginning
        story.kesStyleEach("shift = 7*sin(i/2 - " + phase + "); hue = mod(360*u + " + (360 * k / FRAMES).toFixed(2) + ", 360); sat = 85; bri = 80");
        app.kesShowNow(MILLISECONDS);
    }
    written = app.kesRecordEnd();                                          // the file is written here
} catch (e) {
    said = e.message;
} finally {
    app.scriptPreferences.enableRedraw = redraw;
    win.screenMode = mode;
}
alert(written != null ? "Written:\r" + written.fsName + "\r\rDrop it on a browser to see it move." : said, "A Moving Picture");
```

</details>

### recovery-interval.jsx

How often is the recovery data written?

Shows: `kesMiniSaveInterval`

<details><summary>Code</summary>

```javascript
// How often is the recovery data written? (Neither Preferences nor scripting shows it.)
// needs: Kohaku InDesign MCP

var lines = ["New documents: every " + app.kesMiniSaveInterval / 1000 + " s"];
if (app.documents.length)
    lines.push(app.activeDocument.name + ": every " + app.activeDocument.kesMiniSaveInterval / 1000 + " s");
alert(lines.join("\r") + "\r\r(To change it: app.activeDocument.kesMiniSaveInterval = 120000; - milliseconds, 0 to 300000.)");
```

</details>

### remember-page-looks.jsx

Remember how every page of the front document looks now - for pages-that-look-different.jsx to compare with later: after relinking, a missing font found, a style redefined, another script's work - whatever changes the look, whether any v...

Shows: `kesPixelHashGrid`

<details><summary>Code</summary>

```javascript
// Remember how every page of the front document looks now - for pages-that-look-different.jsx to compare with later: after
// relinking, a missing font found, a style redefined, another script's work - whatever changes the look, whether any value says
// so or not. Each page is drawn small as it prints and kept as 8 x 8 parts' hashes (kesPixelHashGrid), in a file of the
// temporary folder: nothing goes into the document, and it outlasts closing the document and InDesign. Run it again to remember
// afresh.
// needs: Kohaku InDesign MCP, a document open

var COLS = 8, ROWS = 8;

// Where a document's looks are kept: a file in the temporary folder, named from where the document is saved (or its name).
function lookFile(doc) {
    var where;
    try { where = doc.fullName.fsName; } catch (e) { where = "unsaved " + doc.name; }   // a document never saved has no file
    var folder = Folder(Folder.temp + "/kes-page-looks");
    if (!folder.exists)
        folder.create();
    return File(folder + "/" + encodeURIComponent(where).replace(/[^A-Za-z0-9]/g, "_").slice(-120) + ".txt");
}

if (app.documents.length == 0) {
    alert("Open a document first.");
} else {
    var doc = app.activeDocument, lines = [new Date().toString()];
    for (var i = 0; i < doc.pages.length; i++)
        lines.push(doc.pages[i].name + "\t" + doc.pages[i].kesPixelHashGrid(COLS, ROWS).join(","));
    var f = lookFile(doc);
    f.encoding = "UTF-8";
    f.open("w");
    f.write(lines.join("\n"));
    f.close();
    alert("Remembered how the " + doc.pages.length + " page(s) of " + doc.name + " look.\r" +
          "Change what you like, then run Show Pages That Look Different.");
}
```

</details>

### repeat-along-path.jsx

Set copies of a thing along a path: select the thing and the path - the larger of the two is taken as the path - and COUNT copies are set at even distances along it, by its length, round its curves (pageItem.kesPointsAlong), each turned...

Shows: `kesPointsAlong`

<details><summary>Code</summary>

```javascript
// Set copies of a thing along a path: select the thing and the path - the larger of the two is taken as the path - and COUNT
// copies are set at even distances along it, by its length, round its curves (pageItem.kesPointsAlong), each turned the way
// the path runs there. Beads on a string, the teeth of a zip, the marks of a scale, leaves on a stem. One undo step.
// needs: Kohaku InDesign MCP, two page items selected: a thing and a path

var COUNT = 12;
var TURN = true;                // each copy turned the way the path runs; false: all stand as the thing stands

function size(item) {
    var b = item.geometricBounds;
    return (b[2] - b[0]) + (b[3] - b[1]);
}

if (app.selection.length != 2 || !app.selection[0].hasOwnProperty("geometricBounds") || !app.selection[1].hasOwnProperty("geometricBounds")) {
    alert("Select two page items first: the thing to repeat, and the path to set it along (the larger of the two).");
} else {
    var a = app.selection[0], b = app.selection[1];
    var path = size(a) >= size(b) ? a : b, thing = (path == a) ? b : a, made = [], said = "";
    try {
        app.doScript(function () {
            var places = path.kesPointsAlong(COUNT), box = thing.geometricBounds;
            var cx = (box[1] + box[3]) / 2, cy = (box[0] + box[2]) / 2;
            for (var i = 0; i < places.length; i++) {
                var copy = thing.duplicate();
                copy.move(undefined, [places[i][0] - cx, places[i][1] - cy]);
                if (TURN && places[i][2] != 0)
                    copy.transform(CoordinateSpaces.PASTEBOARD_COORDINATES, AnchorPoint.CENTER_ANCHOR,
                                   app.transformationMatrices.add({ counterclockwiseRotationAngle: places[i][2] }));
                made.push(copy);
            }
        }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Repeat Along Path");
        app.select(made);
    } catch (e) {
        said = e.message;           // the larger item has no path of its own: a group, a text frame
    }
    if (said != "") alert(said, "Repeat Along Path");
}
```

</details>

### reset-warning-dialogs.jsx

Bring back every warning dialog whose "Don't show again" was ticked - Preferences > General > Reset All Warning Dialogs, from a script (for a startup script, or before handing a machine to someone new). _(not yet run on InDesign)_

Shows: `kesResetWarningDialogs`

<details><summary>Code</summary>

```javascript
// Bring back every warning dialog whose "Don't show again" was ticked - Preferences > General > Reset All Warning Dialogs, from a
// script (for a startup script, or before handing a machine to someone new). It asks first: it cannot be undone, and InDesign
// keeps no list of what was hidden to put back.
// needs: Kohaku InDesign MCP

if (confirm("Show every warning dialog again - also the ones you ticked \"Don't show again\" on? This cannot be undone.",
            true /*No is the default*/, "Reset All Warning Dialogs")) {
    app.kesResetWarningDialogs();
    alert("Every warning dialog will show again.");
}
```

</details>

### round-positions.jsx

Tidy the selected items' positions: each one's X and Y as the Transform panel shows them - from its reference point, the rulers' zero point counting - moved onto the nearest whole millimetre, a nudge of half a millimetre at the most each...

Shows: `kesX`, `kesY`

<details><summary>Code</summary>

```javascript
// Tidy the selected items' positions: each one's X and Y as the Transform panel shows them - from its reference point, the rulers'
// zero point counting - moved onto the nearest whole millimetre, a nudge of half a millimetre at the most each way.
// needs: Kohaku InDesign MCP, page items selected

var items = app.selection, moved = 0, said = [];
var was = app.scriptPreferences.measurementUnit;
app.scriptPreferences.measurementUnit = MeasurementUnits.MILLIMETERS;    // X and Y in mm (put back below)
try {
    for (var i = 0; i < items.length; i++) {
        try {
            var x = items[i].kesX, y = items[i].kesY, off = false;
            if (Math.abs(Math.round(x) - x) > 0.0005) { items[i].kesX = Math.round(x); off = true; }
            if (Math.abs(Math.round(y) - y) > 0.0005) { items[i].kesY = Math.round(y); off = true; }
            if (off) moved++;
        } catch (e) {
            said.push(items[i].constructor.name + ": " + e.message);             // anchored in text, locked ...
        }
    }
} finally {
    app.scriptPreferences.measurementUnit = was;
}
alert(moved + " of " + items.length + " item(s) moved onto whole millimetres." + (said.length ? "\r" + said.join("\r") : ""));
```

</details>

### ruby-in-selection.jsx

List the ruby a reader sees in the selected text, then (after asking) remove every ruby attribute from it.

Shows: `kesRubyOn`, `kesRubyBase`, `kesClearRuby`

<details><summary>Code</summary>

```javascript
// List the ruby a reader sees in the selected text, then (after asking) remove every ruby attribute from it.
// needs: Kohaku InDesign MCP, text selected

var t = app.selection[0];
if (!t || !t.hasOwnProperty("characters")) {
    alert("Select some text first.");
} else {
    var seen = [], last = "";
    for (var i = 0; i < t.characters.length; i++) {
        var c = t.characters[i];
        // kesRubyOn: ruby a reader would see - an invisible reading counts as none, unlike rubyFlag.
        if (c.kesRubyOn && c.kesRubyBase != last) {
            last = c.kesRubyBase;                 // the base characters the ruby run covering this character sits on
            seen.push(last + " (" + c.rubyString + ")");
        }
    }
    if (seen.length == 0) {
        alert("No visible ruby in the selection.");
    } else if (confirm("Ruby in the selection:\n" + seen.join("\n") + "\n\nRemove it all?")) {
        alert(t.kesClearRuby());                  // all thirty ruby attributes, those the DOM cannot reach too
    }
}
```

</details>

### same-layer-comp-everywhere.jsx

Show one layer comp in every placed Photoshop file of the front document that has it - a whole catalogue switched to its "Night" shots at once: the comp the selected image shows is the one, and each image with a comp of that name is set...

Shows: `kesLayerComps`, `kesLayerComp`

<details><summary>Code</summary>

```javascript
// Show one layer comp in every placed Photoshop file of the front document that has it - a whole catalogue switched to its "Night"
// shots at once: the comp the selected image shows is the one, and each image with a comp of that name is set to it (Object Layer
// Options sets one image at a time, and the DOM has no layer comp at all). One undo step for each image.
// needs: Kohaku InDesign MCP, a placed Photoshop image with layer comps selected (or its frame)

var sel = (app.selection.length == 1) ? app.selection[0] : null, image = null;
if (sel && sel.constructor.name == "Image") image = sel;
else if (sel && sel.hasOwnProperty("images") && sel.images.length) image = sel.images[0];

if (!image || image.kesLayerComps.length == 0) {
    alert("Select a placed Photoshop image with layer comps, or its frame.");
} else if (image.kesLayerComp == "[Custom]") {
    alert("The selected image shows no comp: a layer was turned since. Choose a comp for it first.");
} else {
    var comp = image.kesLayerComp, set = 0, already = 0, lack = 0;       // a comp's name, or "Last Document State"
    var all = app.activeDocument.allGraphics;
    for (var i = 0; i < all.length; i++) {
        if (all[i].constructor.name != "Image") continue;
        var comps = all[i].kesLayerComps, has = comps.length > 0 && comp == "Last Document State";     // [[name, comment], ...]
        for (var j = 0; j < comps.length && !has; j++) has = (comps[j][0] == comp);
        if (!has) { if (comps.length) lack++; continue; }
        if (all[i].kesLayerComp == comp) { already++; continue; }
        all[i].kesLayerComp = comp;          // placed again: an Image object held from before is the old one now
        set++;
    }
    alert("\"" + comp + "\": " + set + " image(s) switched, " + already + " showing it already" + (lack ? ", " + lack + " with no comp of that name" : "") + ".");
}
```

</details>

### select-chapters-to-fix.jsx

In the Book panel, select the chapters of the book in front that need fixing - missing, or changed since the book last saw them - so the panel's own commands (Replace Document, Synchronize ...) take them at once.

Shows: `kesFrontBook`, `kesSelectedBookContents`

<details><summary>Code</summary>

```javascript
// In the Book panel, select the chapters of the book in front that need fixing - missing, or changed since the book last saw them -
// so the panel's own commands (Replace Document, Synchronize ...) take them at once. The book's tab is brought to the front first:
// a tab behind another has no list of chapters to select in. activeBook stays as it was.
// needs: Kohaku InDesign MCP, a book open

var book = app.kesFrontBook || (app.books.length ? app.activeBook : null);    // the tab in front; null when no Book panel is
if (!book) {
    alert("Open a book first.");
} else {
    try {
        app.kesFrontBook = book;                     // its tab to the front, as a click on it does
        var pick = [], names = [], all = book.bookContents.everyItem().getElements();
        for (var i = 0; i < all.length; i++)
            if (all[i].status == BookContentStatus.MISSING_DOCUMENT || all[i].status == BookContentStatus.DOCUMENT_OUT_OF_DATE) {
                pick.push(all[i]);
                names.push(all[i].name);
            }
        book.kesSelectedBookContents = pick;        // [] selects none
        alert(pick.length ? "Selected in " + book.name + ": " + names.join(", ") : "Every chapter of " + book.name + " is as it should be.");
    } catch (e) {
        alert(e.message);                             // its column folded into icons; the Home screen up
    }
}
```

</details>

### select-pages-of-a-parent.jsx

Select in the Pages panel every page based on the same parent as the page in view - so the panel's commands take them all at once: Apply Parent to Pages, Duplicate, Move Pages, Page Attributes.

Shows: `kesSelectedPages`

<details><summary>Code</summary>

```javascript
// Select in the Pages panel every page based on the same parent as the page in view - so the panel's commands take them all at
// once: Apply Parent to Pages, Duplicate, Move Pages, Page Attributes. The panel comes out when it is hidden; the layout's own
// selection and the page in view stay as they are.
// needs: Kohaku InDesign MCP, a document in front

var doc = app.activeDocument, parent = doc.layoutWindows[0].activePage.appliedMaster, pick = [];
var key = function (m) { return m ? m.id : -1; };       // [None] has no parent spread
for (var i = 0; i < doc.pages.length; i++)
    if (key(doc.pages[i].appliedMaster) == key(parent)) pick.push(doc.pages[i]);

doc.kesSelectedPages = pick;                           // [] would select none
var now = doc.kesSelectedPages, names = [];            // read back: what the panel holds
for (var j = 0; j < now.length; j++) names.push(now[j].name);
alert("Based on " + (parent ? parent.name : "[None]") + ", selected in the Pages panel: page(s) " + names.join(", "));
```

</details>

### select-then-read-the-panel.jsx

Select something and read what a panel shows for it in the same script - the Links panel's row for the selected frame's file.

Shows: `kesSendSelection`, `kesSelectedLinks`

<details><summary>Code</summary>

```javascript
// Select something and read what a panel shows for it in the same script - the Links panel's row for the selected
// frame's file. InDesign tells the panels about a new selection only when it is idle; kesSendSelection tells them now.
// needs: Kohaku InDesign MCP, a document with placed files in front

var doc = app.activeDocument;
var frame = null;
for (var i = 0; i < doc.allGraphics.length && !frame; i++) if (doc.allGraphics[i].itemLink) frame = doc.allGraphics[i].parent;
for (var j = 0; j < doc.textFrames.length && !frame; j++) {
    var s = doc.textFrames[j].parentStory;
    if (s.itemLink && s.itemLink.isValid) frame = doc.textFrames[j];      // a text file placed as a link
}
if (!frame) {
    alert("No placed file in this document.");
} else {
    app.select(frame);
    app.kesSendSelection();                 // without this line the Links panel below still shows the selection before
    var rows = doc.kesSelectedLinks;        // the rows the Links panel has selected now
    alert("Selected " + frame.constructor.name + " " + frame.id + "; the Links panel shows: " +
          (rows.length ? rows[0].name : "nothing (is the panel open?)"));
}
```

</details>

### selected-path-points.jsx

Which path points are selected?

Shows: `kesSelectedPathPoints`, `kesSelected`

<details><summary>Code</summary>

```javascript
// Which path points are selected? Select some anchors with the Direct Selection tool, then run this.
// needs: Kohaku InDesign MCP, a document in front

var points = app.kesSelectedPathPoints;   // app.selection gives only the polygon
var lines = [];
for (var i = 0; i < points.length; i++) {
    var p = points[i];
    lines.push("point " + p.index + " of " + p.parent.parent.constructor.name + ": [" + p.anchor.join(", ") + "]");
}
alert(points.length ? lines.join("\r") : "No path point is selected - select anchors with the Direct Selection tool.");
```

</details>

### shade-text-by-picture.jsx

Shade a text by a picture: select a text frame and a picture that lies under it (or over it), and every character is tinted as the picture is dark where it stands - the picture shows in the text's own grey, and the text stays what it was...

Shows: `kesStyleEach`

<details><summary>Code</summary>

```javascript
// Shade a text by a picture: select a text frame and a picture that lies under it (or over it), and every character is
// tinted as the picture is dark where it stands - the picture shows in the text's own grey, and the text stays what it was:
// its words, its lines, its sizes (text.kesStyleEach reads the picture's darkness by the name dark). With STRETCH the
// picture is taken as lying over the whole text, wherever it stands. One undo step.
// needs: Kohaku InDesign MCP, a text frame and a picture selected

var LIGHTEST = 12;              // the tint, 0 to 100, where the picture is white
var STRETCH = false;            // true: the picture taken as lying over the box round the text

var frame = null, picture = null;
for (var s = 0; s < app.selection.length; s++) {
    var item = app.selection[s];
    if (frame == null && item.constructor.name == "TextFrame") frame = item;
    else if (picture == null && item.hasOwnProperty("geometricBounds")) picture = item;
}
if (frame == null || picture == null) {
    alert("Select a text frame and a picture first.");
} else {
    var said = "";
    try {
        var set = frame.parentStory.kesStyleEach("tint = " + LIGHTEST + " + " + (100 - LIGHTEST) + "*dark", picture, STRETCH);
        if (set.length == 0) said = "Nothing was set.";
    } catch (e) {
        said = e.message;       // text laid out nowhere, a picture of another document
    }
    if (said != "") alert(said, "Shade Text by Picture");
}
```

</details>

### shapes-touch.jsx

Do the two selected items really touch?

Shows: `kesOverlaps`

<details><summary>Code</summary>

```javascript
// Do the two selected items really touch? Their shapes, not their bounding boxes - an oval and a frame near its corner
// overlap as boxes and may not as shapes.
// needs: Kohaku InDesign MCP, two page items selected

if (app.selection.length != 2) {
    alert("Select two page items.");
} else {
    var a = app.selection[0], b = app.selection[1];
    var gb = a.geometricBounds, hb = b.geometricBounds;
    var boxes = !(gb[2] < hb[0] || hb[2] < gb[0] || gb[3] < hb[1] || hb[3] < gb[1]);
    alert("Bounding boxes overlap: " + boxes + "\nShapes overlap: " + a.kesOverlaps(b));
}
```

</details>

### smooth-selected-paths.jsx

Smooth the selected paths - the Pencil tool's curve fitting, for paths that are there already (a traced outline, a line drawn by hand, a path made by a script). _(not yet run on InDesign)_

Shows: `kesSmoothPath`

<details><summary>Code</summary>

```javascript
// Smooth the selected paths - the Pencil tool's curve fitting, for paths that are there already (a traced outline, a line
// drawn by hand, a path made by a script). The path begins and ends where it did. CORNER_ANGLE says which sharp turns stay
// corners: at 180 - what kesSmoothPath takes when nothing is given - every one stays, and a zigzag stays a zigzag; at 60
// and below they are rounded into the curve. FIDELITY is how far the curve may stray from the points. One undo step.
// needs: Kohaku InDesign MCP, paths selected

var FIDELITY = 2.5, CORNER_ANGLE = 60;

var lines = [], items = app.selection;
app.doScript(function () {
    for (var i = 0; i < items.length; i++) {
        if (!items[i].hasOwnProperty("paths")) continue;
        try {
            var before = items[i].paths[0].pathPoints.length;
            items[i].kesSmoothPath(FIDELITY, CORNER_ANGLE);
            lines.push(before + " points -> " + items[i].paths[0].pathPoints.length);
        } catch (e) {
            lines.push(e.message);               // a compound path, a path of fewer than three points, a locked item
        }
    }
}, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Smooth Paths");
alert(lines.length ? lines.join("\r") : "Select one or more paths first.", "Smooth Paths");
```

</details>

### snap-rotation.jsx

Every rotation lands on the nearest 15-degree step - rotate freely, and it snaps as soon as you let go.

Shows: `kesWatchCommand`, `kesUnwatchCommand`, `kesAfterCommand`

<details><summary>Code</summary>

```javascript
// Every rotation lands on the nearest 15-degree step - rotate freely, and it snaps as soon as you let go.
// Run once to start; run again to stop. The snap is an undo step of its own: one Undo takes it back, the next the rotation.
// needs: Kohaku InDesign MCP

#targetengine "kesSampleSnapRotation"

var STEP = 15;      // degrees

if (typeof snapRotation != "undefined" && snapRotation != null) {
    snapRotation.remove();
    app.kesUnwatchCommand("TransformRotateItem");
    snapRotation = null;
    alert("Rotations no longer snap.");
} else {
    app.kesWatchCommand("TransformRotateItem");            // InDesign's rotation command - what a script's rotationAngle runs too
    snapRotation = app.addEventListener("kesAfterCommand", function (e) {
        try {
            if (e.attributeValue[1] != "TransformRotateItem") return;
            var objects = e.attributeValue[2];
            for (var i = 0; i < objects.length; i++) {
                var a = objects[i].rotationAngle, s = Math.round(a / STEP) * STEP;
                if (Math.abs(a - s) > 0.001)
                    objects[i].rotationAngle = s;           // (this rotation is the listener's own: it is not told - no loop)
            }
        } catch (x) {}
    });
    alert("Rotations snap to " + STEP + " degrees now. Run this script again to stop.");
}
```

</details>

### sort-table-rows.jsx

Sort the body rows of the table the cursor is in by their first column's text - each row moved whole, as dragging it does, so its cells keep their formatting, styles, graphics and anchored objects (a script without kesMove copies content...

Shows: `kesMove`

<details><summary>Code</summary>

```javascript
// Sort the body rows of the table the cursor is in by their first column's text - each row moved whole, as dragging it does, so
// its cells keep their formatting, styles, graphics and anchored objects (a script without kesMove copies contents over and
// loses what contents does not carry). Numbers go by their value, other text as the language orders it; a table already in
// order is turned round (run it twice for Z to A). The header and footer rows stay where they are. One undo step for the sort.
// needs: Kohaku InDesign MCP, the text cursor in a table cell (or a cell selected)

var sel = app.selection.length ? app.selection[0] : null, table = null;
for (var o = sel; o && o.constructor.name != "Application"; o = o.parent)
    if (o.constructor.name == "Table") { table = o; break; }
if (!table) {
    alert("Put the text cursor in a table first.");
} else {
    var first = table.headerRowCount, last = table.rows.length - table.footerRowCount - 1, moved = 0;
    // A cell merged down across body rows holds them together: no row of them can move alone (2026-11-07: kesMove refused, and
    // the person saw a JavaScript error) - said before anything moves. A row's cells spanning fewer columns than the table has
    // means a merged cell from a row above covers it.
    var mergedDown = false;
    for (var m = first; m <= last && !mergedDown; m++) {
        var cs = table.rows[m].cells, across = 0;
        for (var n = 0; n < cs.length; n++) {
            across += cs[n].columnSpan;
            if (cs[n].rowSpan > 1) mergedDown = true;
        }
        if (across < table.columns.length) mergedDown = true;
    }
    var text = function (r) { return String(table.rows[r].cells[0].contents); };
    var before = function (a, b) {          // a goes before b: numbers by their value, other text as the language orders it
        var x = parseFloat(a), y = parseFloat(b);
        if (!isNaN(x) && !isNaN(y) && x != y)
            return x < y;
        return a.localeCompare(b) < 0;
    };
    var down = true;                        // already A to Z? Then Z to A this time.
    for (var r = first; r < last; r++)
        if (before(text(r + 1), text(r))) { down = false; break; }
    var goesFirst = down ? function (a, b) { return before(b, a); } : before;
    var texts = [];                         // the body rows' first cells, read once and kept in the rows' order as they move
    for (var r = first; r <= last; r++)
        texts.push(text(r));
    // A selection sort: the first of the rest goes to the top of the rest - n moves at most. Run as one script step, so one
    // Edit > Undo takes the whole sort back (each kesMove alone is an undo step of its own).
    if (mergedDown) {
        alert("This table has cells merged down across its body rows: the rows they join cannot be moved apart. Unmerge them, then sort.",
              "Sort Table Rows");
    } else {
        try {
            app.doScript(function () {
                for (var top = first; top < last; top++) {
                    var pick = top;
                    for (var k = top + 1; k <= last; k++)
                        if (goesFirst(texts[k - first], texts[pick - first])) pick = k;
                    if (pick != top) {
                        table.rows[pick].kesMove(table.rows[top], "before");
                        texts.splice(top - first, 0, texts.splice(pick - first, 1)[0]);
                        moved++;
                    }
                }
            }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Sort Rows");
            alert(moved + " row(s) moved" + (down ? ", Z to A." : ", A to Z."));
        } catch (e) {
            // the step's error leaves doScript, so the step is undone: no row moved
            alert("The rows could not be sorted, and none moved: " + e.message, "Sort Table Rows");
        }
    }
}
```

</details>

### split-or-join-window.jsx

Split the front layout window into two views - or join it again when it is split: Window > Arrange > Split Window, which scripting has no name for.

Shows: `kesSplit`

<details><summary>Code</summary>

```javascript
// Split the front layout window into two views - or join it again when it is split: Window > Arrange > Split Window, which
// scripting has no name for.
// needs: Kohaku InDesign MCP, a document's window in front

var w = app.documents.length ? app.activeWindow : null;
if (w == null || w.constructor.name != "LayoutWindow") {
    alert("Bring a document's layout window to the front first.");
} else {
    w.kesSplit = !w.kesSplit;
}
```

</details>

### stamp-new-items.jsx

Every new item is labelled with who made it and when, and a copy as a copy of what - for a document many hands touch.

Shows: `kesWatchCommand`, `kesUnwatchCommand`, `kesAfterCommand`

<details><summary>Code</summary>

```javascript
// Every new item is labelled with who made it and when, and a copy as a copy of what - for a document many hands touch.
// Run once to start; run again to stop. Only an item with no label yet is labelled. See them in Window > Utilities > Script Label.
// needs: Kohaku InDesign MCP

#targetengine "kesSampleStampNewItems"

var WATCH = ["Add New Item", "kDuplicateCmdBoss"];          // a new item; a copy (Edit > Duplicate, a script's duplicate())

function stampNow() {
    var d = new Date();
    function two(n) { return (n < 10 ? "0" : "") + n; }
    return d.getFullYear() + "-" + two(d.getMonth() + 1) + "-" + two(d.getDate()) + " " + two(d.getHours()) + ":" + two(d.getMinutes());
}

if (typeof stampNewItems != "undefined" && stampNewItems != null) {
    stampNewItems.remove();
    app.kesUnwatchCommand(WATCH);
    stampNewItems = null;
    alert("New items are no longer labelled.");
} else {
    app.kesWatchCommand(WATCH);
    stampNewItems = app.addEventListener("kesAfterCommand", function (e) {
        try {
            var v = e.attributeValue, objects = v[2], who = app.userName || "someone";   // [2] = the new items, or the copies
            var isCopy = (v[0] == "kDuplicateCmdBoss");
            if (!isCopy && v[1] != "Add New Item") return;
            for (var i = 0; i < objects.length; i++) {
                var o = objects[i], kind = o.constructor.name;
                if (kind != "Rectangle" && kind != "Oval" && kind != "Polygon" && kind != "GraphicLine" && kind != "TextFrame" && kind != "Group")
                    continue;                               // a page item only
                // A copy takes its original's name and label along: a label this script wrote is written again, a person's own is left.
                if (o.label == "" || (isCopy && o.label.indexOf("made by ") == 0))
                    o.label = "made by " + who + " at " + stampNow() + (isCopy ? " - a copy" + (o.name ? " of \"" + o.name + "\"" : "") : "");
            }
        } catch (x) {}
    });
    alert("New items are labelled with who made them and when. Run this script again to stop.");
}
```

</details>

### story-direction.jsx

Set the way the story of the selected text frame (or of the text the cursor is in) runs: DIRECTION is "vertical"       - lines from top to bottom, one after another from the right of the frame to the left; "right to left"  - lines across...

Shows: `kesVertical`, `kesSetIdmlValue`

<details><summary>Code</summary>

```javascript
// Set the way the story of the selected text frame (or of the text the cursor is in) runs: DIRECTION is
//   "vertical"       - lines from top to bottom, one after another from the right of the frame to the left;
//   "right to left"  - lines across the page, every character from the right of the line to the left, Japanese and Roman
//                      alike - as Japanese was once written across a page;
//   "left to right"  - as text usually is: either of the two undone.
// Everything it sets is InDesign's own - the story's orientation, the composer, the paragraphs' and the characters'
// direction - so the document keeps nothing of this plug-in and opens the same without it. What the plug-in adds is the way
// to the orientation: story.kesVertical is on a Story in every language version of InDesign (InDesign's own
// storyOrientation is in a Japanese InDesign's scripting only).
// UPRIGHT true also stands Roman letters and figures upright in vertical lines, one under another (InDesign's own "rotate
// Roman in vertical text", and its Japanese composer - the one that sets vertical text); false leaves them on their side.
// (Made and run on a Japanese InDesign - all three ways. On other language versions it is not yet measured.)
// needs: Kohaku InDesign MCP, a text frame selected or the cursor in text

var DIRECTION = "vertical", UPRIGHT = true;

// The story of what is selected: a text frame's, or the story the selected text or the cursor is in.
function storyOf(thing) {
    try { if (thing.parentStory && thing.parentStory.isValid) return thing.parentStory; } catch (e) {}
    return null;
}
// A value InDesign's scripting has a name for in some language versions only: by that name where it is there, and the way
// an IDML file names it (app.kesSetIdmlValue) where it is not. false when neither way took it.
function put(object, name, idmlName, value) {
    try { object[name] = value; return true; } catch (e) {}
    try { app.kesSetIdmlValue(object, idmlName, value); return true; } catch (e2) { return false; }
}

var story = (app.documents.length && app.selection.length) ? storyOf(app.selection[0]) : null;
if (story == null) {
    alert("Select a text frame, or put the cursor in its text.");
} else {
    var said = [];
    // Left to right first, whichever is wanted: the two other ways are not for one story at once.
    story.kesVertical = false;
    story.characterDirection = CharacterDirectionOptions.DEFAULT_DIRECTION;
    story.paragraphDirection = ParagraphDirectionOptions.LEFT_TO_RIGHT_DIRECTION;
    if (DIRECTION == "vertical") {
        story.kesVertical = true;
        if (UPRIGHT) {
            // The Japanese composer, by the name every language version takes, and Roman characters upright.
            try { story.composer = "$ID/HL Composer J"; } catch (e) { said.push("The Japanese composer could not be set: " + e.message); }
            if (!put(story.texts[0], "rotateSingleByteCharacters", "RotateSingleByteCharacters", true))
                said.push("The Roman letters could not be stood upright.");
        }
    } else if (DIRECTION == "right to left") {
        // The three are set together: with another composer, or without the characters' direction, a line stays as it was.
        story.composer = "$ID/HL Composer Optyca";         // the World-Ready paragraph composer, by the name every language takes
        story.paragraphDirection = ParagraphDirectionOptions.RIGHT_TO_LEFT_DIRECTION;
        story.characterDirection = CharacterDirectionOptions.RIGHT_TO_LEFT_DIRECTION;
        story.justification = Justification.RIGHT_ALIGN;  // a line that is not full begins at the right
    }
    var how = "from left to right";
    if (story.kesVertical) how = "vertically";
    else if (DIRECTION == "right to left") how = "from right to left";
    alert("The story now runs " + how + "." + (said.length ? "\r" + said.join("\r") : ""));
}
```

</details>

### story-edit-log.jsx

A log of the text changes in every open document, story by story - typing, a paste, Find/Change, a style, an undo or a redo: run once to start, run it again to stop and see the log.

Shows: `kesAfterTextChange`, `kesLastChange`

<details><summary>Code</summary>

```javascript
// A log of the text changes in every open document, story by story - typing, a paste, Find/Change, a style, an undo or a redo:
// run once to start, run it again to stop and see the log. The event comes once a change is complete (never in the middle of a
// command), one for each story it changed, and story.kesLastChange keeps what the last one said: [how, start, end, removed].
// needs: Kohaku InDesign MCP

#targetengine "kesSampleStoryEditLog"

if (typeof storyEditLog != "undefined" && storyEditLog != null) {
    storyEditLog.listener.remove();
    var lines = [];
    for (var key in storyEditLog.stories) {
        var s = storyEditLog.stories[key], said = s.edit + " edit(s), " + s.undo + " undo(s), " + s.redo + " redo(s)";
        if (s.story.isValid) {
            var last = s.story.kesLastChange;      // [how, start, end, removed] - removed is -1 when not known
            said = "\"" + String(s.story.contents).substr(0, 24).replace(/\r/g, " ") + "\": " + said + " - the last: " + last[0] +
                   ", characters " + last[1] + " to " + last[2] + (last[3] >= 0 ? ", " + last[3] + " removed" : "");
        } else {
            said = key + ": " + said + " - deleted since";
        }
        lines.push(said);
    }
    storyEditLog = null;
    alert(lines.length ? lines.join("\r") : "No text changed.");
} else {
    storyEditLog = { stories: {}, listener: null };
    // On the application: the event bubbles up from each story through its document, so one listener hears them all.
    storyEditLog.listener = app.addEventListener("kesAfterTextChange", function (e) {
        try {
            var story = e.target, key = story.parent.name + ", story " + story.id;
            if (!storyEditLog.stories[key]) storyEditLog.stories[key] = { story: story, edit: 0, undo: 0, redo: 0 };
            storyEditLog.stories[key][e.attributeValue[0]]++;       // edit, undo or redo
        } catch (x) {}
    });
    alert("Logging text changes. Run this script again to stop and see them.");
}
```

</details>

### story-right-to-left.jsx

Set the stories of the selected text frames (or the story the text cursor is in) from right to left - every character, Japanese and Roman alike, one after another from the right of the line to the left, as Japanese was once written acros...

Shows: `kesVertical`

<details><summary>Code</summary>

```javascript
// Set the stories of the selected text frames (or the story the text cursor is in) from right to left - every character,
// Japanese and Roman alike, one after another from the right of the line to the left, as Japanese was once written across
// a page - or, when all of them run so already, from left to right again. One undo step.
// What it sets is InDesign's own - the World-Ready composer, the paragraphs' direction and the characters' direction are
// in InDesign's scripting, though on few language versions' panels - so the document keeps nothing of this plug-in. The
// three are set together: with another composer, or without the characters' direction, a line stays as it was. A vertical
// story is made horizontal first (story.kesVertical): right to left is a way of horizontal lines. (Set from left to right
// again, the story keeps the World-Ready composer: Edit > Undo is the way back to all it was.)
// needs: Kohaku InDesign MCP, text frames selected (or the text cursor in a story)

function leftward(story) {
    return story.characters.length > 0 && story.characters[0].characterDirection == CharacterDirectionOptions.RIGHT_TO_LEFT_DIRECTION;
}

var stories = [], seen = {}, i;
for (i = 0; i < app.selection.length; i++)
    if (app.selection[i].hasOwnProperty("parentStory") && !seen[app.selection[i].parentStory.id]) {
        seen[app.selection[i].parentStory.id] = true;
        stories.push(app.selection[i].parentStory);
    }
if (stories.length == 0) {
    alert("Select text frames, or put the text cursor in a story, first.");
} else {
    var all = true, done = 0, said = [];
    for (i = 0; i < stories.length; i++)
        if (!leftward(stories[i])) all = false;
    app.doScript(function () {
        for (var s = 0; s < stories.length; s++) {
            try {
                var story = stories[s];
                if (!all) {
                    story.kesVertical = false;
                    story.composer = "$ID/HL Composer Optyca";          // the World-Ready paragraph composer, by the name every language takes
                    story.paragraphDirection = ParagraphDirectionOptions.RIGHT_TO_LEFT_DIRECTION;
                    story.characterDirection = CharacterDirectionOptions.RIGHT_TO_LEFT_DIRECTION;
                    story.justification = Justification.RIGHT_ALIGN;   // a line that is not full begins at the right
                } else {
                    story.characterDirection = CharacterDirectionOptions.DEFAULT_DIRECTION;
                    story.paragraphDirection = ParagraphDirectionOptions.LEFT_TO_RIGHT_DIRECTION;
                    story.justification = Justification.LEFT_ALIGN;
                }
                done++;
            } catch (e) {
                said.push(e.message);
            }
        }
    }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, all ? "Story Left to Right" : "Story Right to Left");
    alert(done + " story(ies) now run from " + (all ? "left to right" : "right to left") + "." + (said.length ? "\r" + said.join("\r") : ""));
}
```

</details>

### story-vertical.jsx

Set the stories of the selected text frames (or the story the text cursor is in) vertically - lines from top to bottom, one after another from the right of the frame to the left - or, when all of them are vertical already, horizontally a...

Shows: `kesVertical`, `kesSetIdmlValue`

<details><summary>Code</summary>

```javascript
// Set the stories of the selected text frames (or the story the text cursor is in) vertically - lines from top to bottom,
// one after another from the right of the frame to the left - or, when all of them are vertical already, horizontally
// again. The orientation is InDesign's own, and story.kesVertical is on a Story in every language version of InDesign:
// the document keeps nothing of this plug-in and opens the same without it.
// UPRIGHT true also stands Roman letters and figures upright in the vertical lines, one under another (InDesign's own
// "rotate Roman in vertical text", and its Japanese composer - the one that sets vertical text); false leaves them on
// their side, as vertical text has them. One undo step. (Set horizontal again, the story keeps the composer UPRIGHT gave
// it: Edit > Undo is the way back to all it was.)
// (Made and run on a Japanese InDesign. On other language versions it is not yet measured.)
// needs: Kohaku InDesign MCP, text frames selected (or the text cursor in a story)

var UPRIGHT = true;

// A value InDesign's scripting has a name for in some language versions only: by that name where it is there, and the way
// an IDML file names it (app.kesSetIdmlValue) where it is not. false when neither way took it.
function put(object, name, idmlName, value) {
    try { object[name] = value; return true; } catch (e) {}
    try { app.kesSetIdmlValue(object, idmlName, value); return true; } catch (e2) { return false; }
}

var stories = [], seen = {}, i;
for (i = 0; i < app.selection.length; i++)
    if (app.selection[i].hasOwnProperty("parentStory") && !seen[app.selection[i].parentStory.id]) {
        seen[app.selection[i].parentStory.id] = true;
        stories.push(app.selection[i].parentStory);
    }
if (stories.length == 0) {
    alert("Select text frames, or put the text cursor in a story, first.");
} else {
    var all = true, done = 0, said = [];
    for (i = 0; i < stories.length; i++)
        if (!stories[i].kesVertical) all = false;
    app.doScript(function () {
        for (var s = 0; s < stories.length; s++) {
            try {
                stories[s].kesVertical = !all;
                done++;
                if (!all && UPRIGHT) {
                    // The Japanese composer, by the name every language version takes, and Roman characters upright.
                    try { stories[s].composer = "$ID/HL Composer J"; } catch (e1) { said.push("The Japanese composer could not be set: " + e1.message); }
                    if (!put(stories[s].texts[0], "rotateSingleByteCharacters", "RotateSingleByteCharacters", true))
                        said.push("The Roman letters could not be stood upright.");
                }
            } catch (e) {
                said.push(e.message);
            }
        }
    }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, all ? "Story Horizontal" : "Story Vertical");
    alert(done + " story(ies) now " + (all ? "horizontal" : "vertical") + "." + (said.length ? "\r" + said.join("\r") : ""));
}
```

</details>

### stroke-outlines-on-a-layer.jsx

The shape each selected item's stroke paints, as a filled polygon on a layer of its own - "Stroke outlines", made when missing - with the items left as they are: to see where a heavy stroke really reaches, or to hand the strokes to a foi...

Shows: `kesOutlineStroke`

<details><summary>Code</summary>

```javascript
// The shape each selected item's stroke paints, as a filled polygon on a layer of its own - "Stroke outlines", made when missing -
// with the items left as they are: to see where a heavy stroke really reaches, or to hand the strokes to a foil plate or a cutter
// apart from the rest. InDesign has no Outline Stroke of its own.
// needs: Kohaku InDesign MCP, page items with a solid stroke selected

var doc = app.activeDocument, items = app.selection, made = 0, said = [];
var layer = doc.layers.itemByName("Stroke outlines");
if (!layer.isValid) layer = doc.layers.add({ name: "Stroke outlines" });
for (var i = 0; i < items.length; i++) {
    try {
        var shape = items[i].kesOutlineStroke();       // filled as the stroke was painted, with no stroke of its own
        shape.itemLayer = layer;
        made++;
    } catch (e) {
        said.push(items[i].constructor.name + ": " + e.message);     // a dashed stroke, arrowheads, no stroke at all ...
    }
}
alert(made + " stroke(s) outlined on the layer \"" + layer.name + "\"." + (said.length ? "\r" + said.join("\r") : ""));
```

</details>

### style-shortcuts.jsx

The keyboard shortcuts the front document's styles carry - the Shortcut field of each style's options.

Shows: `kesShortcut`, `kesStyleForShortcut`

<details><summary>Code</summary>

```javascript
// The keyboard shortcuts the front document's styles carry - the Shortcut field of each style's options.
// needs: Kohaku InDesign MCP, a document in front

var doc = app.activeDocument;
var styles = doc.allParagraphStyles.concat(doc.allCharacterStyles, doc.allObjectStyles);
var lines = [];
for (var i = 0; i < styles.length; i++) {
    var keys = styles[i].kesShortcut;    // as InDesign spells it (Ctrl+Num 1, Shift+Alt+Z ...); empty when none
    if (keys) lines.push(keys + "   " + styles[i].constructor.name + " \"" + styles[i].name + "\"");
}
// Which style a shortcut applies now - two styles can hold one; InDesign applies the one that took it last.
var who = doc.kesStyleForShortcut("Ctrl+Num 1");
alert((lines.length ? lines.join("\n") : "No style of this document has a keyboard shortcut.") +
      "\n\nCtrl+Num 1 applies: " + (who ? who.name : "nothing"));
```

</details>

### style-use-counts.jsx

How much each paragraph style and character style of the front document is used - paragraphs for a paragraph style, characters for a character style, in every story, overset text, table cells, footnotes and notes alike - most used first,...

Shows: `kesUseCount`

<details><summary>Code</summary>

```javascript
// How much each paragraph style and character style of the front document is used - paragraphs for a paragraph style, characters
// for a character style, in every story, overset text, table cells, footnotes and notes alike - most used first, the ones no
// text has listed last. The document is counted once, so asking every style is quick even in a long book chapter.
// needs: Kohaku InDesign MCP, a document in front

var doc = app.activeDocument, said = [];
var list = function (styles, what) {
    var used = [], unused = [];
    for (var i = 1; i < styles.length; i++) {                   // [0] is [No Paragraph Style] / [None]
        var n = styles[i].kesUseCount;
        if (n) used.push([n, styles[i].name]); else unused.push(styles[i].name);
    }
    used.sort(function (a, b) { return b[0] - a[0]; });
    for (var j = 0; j < used.length; j++) used[j] = used[j][0] + "  " + used[j][1];
    said.push(what + ":\r" + (used.length ? used.join("\r") : "(none used)") + (unused.length ? "\rNot used: " + unused.join(", ") : ""));
};
list(doc.allParagraphStyles, "Paragraph styles - paragraphs");
list(doc.allCharacterStyles, "Character styles - characters");
alert(said.join("\r\r"));
```

</details>

### sync-windows.jsx

Make every window of the front document look where the active window looks, at the same zoom.

Shows: `kesViewCenter`

<details><summary>Code</summary>

```javascript
// Make every window of the front document look where the active window looks, at the same zoom.
// needs: Kohaku InDesign MCP, a document with two or more windows (Window > Arrange > New Window)

var windows = app.activeDocument.layoutWindows;
var front = windows[0];                         // layoutWindows puts the active window first
for (var i = 1; i < windows.length; i++) {
    windows[i].zoomPercentage = front.zoomPercentage;
    windows[i].kesViewCenter = front.kesViewCenter;   // [x, y] in pasteboard points, the same at any zoom
}
alert((windows.length - 1) + " window(s) now look at " + front.kesViewCenter.join(", ") + " pt.");
```

</details>

### taper-selected-lines.jsx

Make the selected lines brush strokes: each begins in a point, swells and ends in a point - a stroke whose width changes along it, which InDesign's own strokes do not.

Shows: `kesTaper`

<details><summary>Code</summary>

```javascript
// Make the selected lines brush strokes: each begins in a point, swells and ends in a point - a stroke whose width changes
// along it, which InDesign's own strokes do not. The line's path becomes the stroke's outline (pageItem.kesTaper), filled
// with what the stroke's colour was; FORMULA says the width at each place from u, 0 at the line's beginning and 1 at its
// end, and W, the widest. One undo step.
// needs: Kohaku InDesign MCP, lines (open paths with a stroke) selected

var WIDEST = 6;                             // how many times the line's own weight the stroke is at its widest
var FORMULA = "width = W*sin(pi*u)^0.6";    // a brush: "width = W*u" a wedge, "width = W*(1 - u)^2" a comet's tail

var lines = [], items = app.selection, said = [];
for (var s = 0; s < items.length; s++)
    if (items[s].hasOwnProperty("paths") && items[s].hasOwnProperty("strokeWeight")) lines.push(items[s]);
if (lines.length == 0) {
    alert("Select one or more lines first.");
} else {
    app.doScript(function () {
        for (var i = 0; i < lines.length; i++) {
            try {
                var w = Math.max(lines[i].strokeWeight, 0.25) * WIDEST, colour = lines[i].strokeColor;
                lines[i].kesTaper(FORMULA.split("W").join(String(w)));
                lines[i].fillColor = (colour.name == "None") ? "Black" : colour;
                lines[i].strokeColor = "None";
            } catch (e) {
                said.push(e.message);           // a locked item, an item with no path
            }
        }
    }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Taper Lines");
    if (said.length) alert(said.join("\r"), "Taper Lines");
}
```

</details>

### tell-what-was-deleted.jsx

After anything is deleted, say what it was - its kind, name, label and page - though nothing of it is left to ask.

Shows: `kesWatchCommand`, `kesUnwatchCommand`, `kesAfterCommand`, `kesLastCommand`

<details><summary>Code</summary>

```javascript
// After anything is deleted, say what it was - its kind, name, label and page - though nothing of it is left to ask.
// Run once to start; run again to stop.
// needs: Kohaku InDesign MCP

#targetengine "kesSampleTellDeleted"

if (typeof tellDeleted != "undefined" && tellDeleted != null) {
    tellDeleted.remove();                       // stop: the listener taken away...
    app.kesUnwatchCommand("kDeleteCmdBoss");   // ...and the watch with it (another script's watch of the same name stays)
    tellDeleted = null;
    alert("No longer telling what is deleted.");
} else {
    app.kesWatchCommand("kDeleteCmdBoss");     // Delete - a script's remove() and Edit > Clear alike
    tellDeleted = app.addEventListener("kesAfterCommand", function (e) {
        var v = e.attributeValue;               // [class, InDesign's name, [objects still there], [as they were when it began]]
        if (v[0] != "kDeleteCmdBoss") return;   // another script's watched commands come here too
        var went = v[3], lines = [];
        for (var i = 0; i < went.length; i++) {
            var w = went[i];                    // [id, kind, name, label, page]
            lines.push((w[1] || "An object") + (w[2] ? " \"" + w[2] + "\"" : "") + (w[3] ? " (label: " + w[3] + ")" : "")
                + (w[4] ? " on page " + w[4] : " on the pasteboard") + " - id " + w[0]);
        }
        alert("Deleted from " + e.target.name + ":\n" + lines.join("\n"));
    });
    alert("Telling what is deleted. Run this script again to stop.");
}
```

</details>

### toc-styles-and-their-tables.jsx

Say which TOC styles of the front document have a table of contents made from them, and - for the selected frame - which TOC style its story was made from: the two ways between a table of contents and its style, which scripting has neith...

Shows: `kesStories`, `kesAppliedTOCStyle`

<details><summary>Code</summary>

```javascript
// Say which TOC styles of the front document have a table of contents made from them, and - for the selected frame - which
// TOC style its story was made from: the two ways between a table of contents and its style, which scripting has neither
// of.
// needs: Kohaku InDesign MCP, a document

var doc = app.activeDocument, lines = [];
for (var i = 0; i < doc.tocStyles.length; i++) {
    var made = doc.tocStyles[i].kesStories;
    lines.push(doc.tocStyles[i].name + ": " + (made.length ? made.length + " table(s) of contents" : "none made"));
}
if (app.selection.length && app.selection[0].hasOwnProperty("parentStory")) {
    var style = app.selection[0].parentStory.kesAppliedTOCStyle;
    lines.push("", "The selected story " + (style != null ? "was made from the TOC style " + style.name + "." : "is no table of contents."));
}
alert(lines.join("\r"), "Tables of Contents");
```

</details>

### transform-panel-values.jsx

Say the selected item's X, Y, W and H as the Transform panel shows them - from its reference point, with its stroke in or out as the panel's Dimensions Include Stroke Weight says, and the size a rotated item has itself (geometricBounds i...

Shows: `kesX`, `kesY`, `kesWidth`, `kesHeight`

<details><summary>Code</summary>

```javascript
// Say the selected item's X, Y, W and H as the Transform panel shows them - from its reference point, with its stroke in or out as
// the panel's Dimensions Include Stroke Weight says, and the size a rotated item has itself (geometricBounds is the box around a
// rotated item, not its size).
// needs: Kohaku InDesign MCP, one page item selected

var item = (app.selection.length == 1) ? app.selection[0] : null, w;
try { w = item ? item.kesWidth : undefined; } catch (e) { w = undefined; }
if (w === undefined) {
    alert("Select one page item first (a frame, a shape, a line, a group, an image).");
} else {
    var r = function (v) { return Math.round(v * 1000) / 1000; };
    alert("X " + r(item.kesX) + "   Y " + r(item.kesY) + "\rW " + r(item.kesWidth) + "   H " + r(item.kesHeight) +
          "\r(in the units the script measures in - the rulers', unless app.scriptPreferences.measurementUnit says otherwise)");
}
```

</details>

### type-text-in.jsx

Type Text In: the text of the selected frame (or of the story the caret stands in) appears a few letters at a time, as if it were being typed - on the page itself, while the script runs - and ends exactly as it was.

Shows: `kesShowNow`

<details><summary>Code</summary>

```javascript
// Type Text In: the text of the selected frame (or of the story the caret stands in) appears a few letters at a time, as if
// it were being typed - on the page itself, while the script runs - and ends exactly as it was. For a screen recording of a
// page coming to life. The text keeps its formatting throughout: nothing is deleted and typed again - the part not yet
// "typed" is held back as hidden conditional text (a condition of the script's own, removed at the end), so the lines break
// as they would while typing. app.kesShowNow(40) of Kohaku InDesign MCP draws the window in the middle of the script and
// keeps the pace; without it a script's changes are not seen until it ends.
// needs: Kohaku InDesign MCP, a document open, a text frame selected or the caret in a story

(function () {
    if (app.documents.length == 0 || app.selection.length == 0) {
        alert("Select a text frame, or put the caret in a story, first.");
        return;
    }
    var sel = app.selection[0], story = null;
    try { story = sel.parentStory; } catch (e) {}
    if (!story || story.characters.length == 0) {
        alert("Select a text frame with text in it, or put the caret in a story.");
        return;
    }
    var doc = app.activeDocument;
    var total = story.characters.length;
    var step = Math.max(1, Math.ceil(total / 200));         // letters a picture: 200 pictures at the most - 8 seconds
    var name = "Typing (Type Text In)";
    var old = doc.conditions.itemByName(name);
    if (old.isValid) old.remove();
    var cond = doc.conditions.add({ name: name });

    function without(list) {                               // a character's conditions, less the script's own
        var out = [];
        for (var i = 0; i < list.length; i++)
            if (list[i].name != name) out.push(list[i]);
        return out;
    }

    try {
        // All of it held back: the condition on every character (its own conditions kept), then hidden.
        story.texts[0].applyConditions([cond]);
        cond.visible = false;
        app.kesShowNow();
        for (var typed = 0; typed < total; typed += step) {
            // The next letters let go of the condition. Hidden text is out of the story, so the condition is shown first.
            cond.visible = true;
            var last = Math.min(total, typed + step) - 1;
            for (var c = typed; c <= last; c++) {
                var ch = story.characters[c];
                ch.applyConditions(without(ch.appliedConditions), true);
            }
            cond.visible = false;
            app.kesShowNow(40);
        }
    } finally {
        // As it was: everything shown, the script's condition gone from the text and from the document.
        cond.visible = true;
        cond.remove();
    }
})();
```

</details>

### unicode-names-of-selection.jsx

Say the Unicode name of each selected character, as the Glyphs panel shows it - LATIN SMALL LETTER A, HIRAGANA LETTER A, NO-BREAK SPACE: what a character that looks like another, or shows as nothing, really is.

Shows: `kesUnicodeName`

<details><summary>Code</summary>

```javascript
// Say the Unicode name of each selected character, as the Glyphs panel shows it - LATIN SMALL LETTER A, HIRAGANA LETTER A,
// NO-BREAK SPACE: what a character that looks like another, or shows as nothing, really is. The Character objects are
// given, not their contents (a special character's contents is no string).
// needs: Kohaku InDesign MCP, some text selected

var sel = app.selection.length ? app.selection[0] : null;
if (sel == null || !sel.hasOwnProperty("characters") || sel.characters.length == 0) {
    alert("Select a character, or some text, first.");
} else {
    var lines = [];
    for (var i = 0; i < sel.characters.length && i < 15; i++)
        lines.push(app.kesUnicodeName(sel.characters[i]));
    alert(lines.join("\r"), "Unicode Names");
}
```

</details>

### unlock-item-under-pointer.jsx

Unlock the item under the mouse pointer and select it - give this a keyboard shortcut (Edit > Keyboard Shortcuts) and press it with the pointer over a locked item: no hunting for its padlock. _(not yet run on InDesign)_

Shows: `kesPointer`, `kesItemAt`

<details><summary>Code</summary>

```javascript
// Unlock the item under the mouse pointer and select it - give this a keyboard shortcut (Edit > Keyboard Shortcuts) and press it
// with the pointer over a locked item: no hunting for its padlock. A locked group it is in is unlocked with it; an item on a
// locked layer is only said to be (unlocking the layer would free everything on it). One undo step.
// needs: Kohaku InDesign MCP, the mouse pointer over a page of the front document

var at = app.kesPointer;                           // [page, x, y, item], or [] off the pages
if (at.length == 0) {
    alert("Point at a locked item and press this command's keyboard shortcut (Edit > Keyboard Shortcuts gives it one): " +
          "chosen from a menu, the pointer is on the menu.");
} else {
    // Asked of a window showing the page's document: the front one when it does (a Story Editor or another document's window
    // in front would answer nothing, or throw), that document's own otherwise.
    var doc = at[0].parent.parent, win = app.activeWindow;
    if (win.constructor.name != "LayoutWindow" || win.parent.id != doc.id)
        win = doc.layoutWindows[0];
    var item = win.kesItemAt([at[0], at[1], at[2]], true);     // locked ones too
    if (!item) {
        alert("Nothing is under the pointer.");
    } else if (item.itemLayer.locked) {
        alert("It is on the locked layer \"" + item.itemLayer.name + "\" - unlock the layer in the Layers panel.");
    } else {
        app.doScript(function () {
            for (var o = item; o && o.hasOwnProperty("locked"); o = o.parent)
                if (o.locked) o.locked = false;       // the item, and any locked group round it
        }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Unlock Item");
        app.select(item);
    }
}
```

</details>

### update-links-and-compare.jsx

Update every link of the front document whose file has changed, and say which of them now print differently: a hash of how the area of the link's frame prints, taken before the update and after.

Shows: `kesPixelHash`

<details><summary>Code</summary>

```javascript
// Update every link of the front document whose file has changed, and say which of them now print differently: a hash of how the
// area of the link's frame prints, taken before the update and after. A new version that looks the same - its metadata or its
// date changed, nothing a reader sees - reads "looks the same". The hashes themselves change nothing and are no undo step.
// needs: Kohaku InDesign MCP, a document in front with links whose files changed (the Links panel's warning triangle)

var frameOf = function (link) {                       // the frame a link's content stands in on the page
    var p = link.parent;                              // an image, a PDF, an EPS - or the story a text file was placed in
    if (p.constructor.name == "Story") return p.textContainers.length ? p.textContainers[0] : null;
    return p.parent;
};
var links = app.activeDocument.links.everyItem().getElements(), said = [];
for (var i = 0; i < links.length; i++) {
    if (links[i].status != LinkStatus.LINK_OUT_OF_DATE) continue;
    var name = links[i].name, frame = frameOf(links[i]), page = frame ? frame.parentPage : null;
    if (!page) { links[i].update(); said.push(name + ": updated - on no page, not compared"); continue; }
    var area = frame.geometricBounds;                 // [y1, x1, y2, x2], as geometricBounds measures
    var before = page.kesPixelHash(area, 150);       // 16 hex digits; at 150 dpi (72 when left out)
    links[i].update();
    said.push(name + ": " + (page.kesPixelHash(area, 150) == before ? "looks the same" : "LOOKS DIFFERENT") + " (page " + page.name + ")");
}
alert(said.length ? said.join("\r") : "No link of this document has changed.");
```

</details>

### watched-commands.jsx

Say which of InDesign's commands scripts have asked to be told of (app.kesWatchCommand, for the kesAfterCommand event), each with how many times it was named. _(not yet run on InDesign)_

Shows: `kesWatchedCommands`

<details><summary>Code</summary>

```javascript
// Say which of InDesign's commands scripts have asked to be told of (app.kesWatchCommand, for the kesAfterCommand
// event), each with how many times it was named.
// needs: Kohaku InDesign MCP

var watched = app.kesWatchedCommands, lines = [];
for (var i = 0; i < watched.length; i++) lines.push(watched[i][0] + "  x " + watched[i][1]);
alert(watched.length ? lines.join("\r") : "No command is watched.", "Watched Commands");
```

</details>

### wave-lines-from-picture.jsx

A picture drawn in lines that swell: select a picture (a frame with an image, a shape, a group) and lines are drawn across it, LINES of them, each a wave that is flat where the picture is light and high where it is dark - a portrait in o...

Shows: `kesColorsAt`

<details><summary>Code</summary>

```javascript
// A picture drawn in lines that swell: select a picture (a frame with an image, a shape, a group) and lines are drawn across
// it, LINES of them, each a wave that is flat where the picture is light and high where it is dark - a portrait in one kind
// of stroke, as an engraver cuts one (pageItem.kesColorsAt reads the picture's darkness along a line in one call). One
// undo step.
// needs: Kohaku InDesign MCP, a picture selected

var LINES = 60;                 // how many lines, from the picture's top to its bottom
var WAVE = 5;                   // the length of one wave, in points
var WEIGHT = 0.4;               // the lines' weight, in points
var HIDE = true;                // the picture hidden afterwards

var picture = app.selection.length ? app.selection[0] : null;
if (picture == null || !picture.hasOwnProperty("geometricBounds")) {
    alert("Select a picture first - a frame with an image, a shape, a group.");
} else {
    var doc = app.activeDocument, unit = app.scriptPreferences.measurementUnit, redraw = app.scriptPreferences.enableRedraw, said = "";
    app.scriptPreferences.measurementUnit = MeasurementUnits.POINTS;
    app.scriptPreferences.enableRedraw = false;             // (the window is not drawn anew after each line)
    try {
        app.doScript(function () {
            var b = picture.geometricBounds, where = picture.parentPage != null ? picture.parentPage : doc.layoutWindows[0].activeSpread;
            var high = (b[2] - b[0]) / LINES, step = WAVE / 8, across = Math.max(2, Math.floor((b[3] - b[1]) / step));
            if (LINES * across > 100000)
                throw new Error("Too fine: fewer LINES, or a longer WAVE (" + (LINES * across) + " places to read; 100000 at the most).");
            // The picture's darkness at every step of a line - a box a step wide and a line high - read a line at a time:
            // ExtendScript is slow with a large array (the places of all the lines at once, some forty thousand, took
            // it twelve seconds to build and fourteen to read; a line at a time, the sixty lines take two).
            var drawn = [], line, i;
            for (line = 0; line < LINES; line++) {
                var middle = b[0] + (line + 0.5) * high, places = [], points = [];
                for (i = 0; i <= across; i++)
                    places.push([b[1] + i * step, middle, step, high]);
                var seen = picture.kesColorsAt(places);
                for (i = 0; i <= across; i++)
                    points.push([b[1] + i * step, middle + 0.48 * high * seen[i][4] * Math.sin(2 * Math.PI * i * step / WAVE)]);
                var one = where.graphicLines.add({ strokeColor: "Black", strokeWeight: WEIGHT, fillColor: "None" });
                one.paths[0].entirePath = points;
                drawn.push(one);
            }
            if (drawn.length > 1) where.groups.add(drawn).name = "Wave lines";
            if (HIDE) picture.visible = false;
            said = LINES + " lines of " + (across + 1) + " points." + (HIDE ? "\rThe picture is hidden: Object > Show All on Spread shows it again." : "");
        }, ScriptLanguage.JAVASCRIPT, [], UndoModes.ENTIRE_SCRIPT, "Wave Lines from Picture");
    } catch (e) {
        said = e.message;
    } finally {
        app.scriptPreferences.measurementUnit = unit;
        app.scriptPreferences.enableRedraw = redraw;
    }
    alert(said, "Wave Lines from Picture");
}
```

</details>

### what-does-this-key-do.jsx

What a keyboard shortcut runs now, and every key the same action has - as Edit > Keyboard Shortcuts shows them.

Shows: `kesActionIDForShortcut`, `kesShortcuts`, `kesShortcutContexts`, `kesAllShortcuts`

<details><summary>Code</summary>

```javascript
// What a keyboard shortcut runs now, and every key the same action has - as Edit > Keyboard Shortcuts shows them.
// needs: Kohaku InDesign MCP

var KEYS = "Ctrl+Shift+F12";          // spelled in any case and order; named keys in English (Ctrl+Space, Shift+Up) whatever the UI's language

// With no context: as the keys would run now (the selection's context first, then those it falls back to).
var id = app.kesActionIDForShortcut(KEYS);
if (id == 0) {
    // Free in every context? Ask each one by name (the names the Context list holds).
    var contexts = app.kesShortcutContexts, taken = [];
    for (var i = 0; i < contexts.length; i++) {
        var other = app.kesActionIDForShortcut(KEYS, contexts[i][0]);
        if (other != 0) taken.push(contexts[i][1] + ": " + app.menuActions.itemByID(other).name);
    }
    alert(KEYS + " runs nothing here" + (taken.length ? ", but it is taken in:\n" + taken.join("\n") : ", in any context."));
} else {
    var action = app.menuActions.itemByID(id), all = [];
    var keys = action.kesShortcuts;    // [[context, keys], ...] in the set in use
    for (var j = 0; j < keys.length; j++) all.push(keys[j][1] + " (" + keys[j][0] + ")");
    alert(KEYS + " runs \"" + action.name + "\" (" + action.area + ").\nIts shortcuts: " + all.join(", ") +
          "\n\nThe set in use has " + app.kesAllShortcuts.length + " shortcut(s) in all.");
}
```

</details>

### what-formats-this-text.jsx

What formats the selected text that the styles panels do not say: the character styles its paragraphs' nested styles, nested line styles and GREP styles put on it (appliedCharacterStyle reads [None] there), and its local overrides - the...

Shows: `kesRunInStyles`, `kesOverrides`

<details><summary>Code</summary>

```javascript
// What formats the selected text that the styles panels do not say: the character styles its paragraphs' nested styles, nested
// line styles and GREP styles put on it (appliedCharacterStyle reads [None] there), and its local overrides - the "+" by a style's
// name - property by property, with their values. A run's overrides can be put on other text as they are: other.properties = run[1].
// needs: Kohaku InDesign MCP, text selected (a text frame: its story)

var sel = (app.selection.length == 1) ? app.selection[0] : null, text = null;
if (sel && sel.constructor.name == "TextFrame") text = sel.parentStory;
else if (sel && sel.hasOwnProperty("kesOverrides")) text = sel;

if (!text) {
    alert("Select some text, or a text frame.");
} else {
    var show = function (v) {                                   // a value as words: a swatch or a font by its name
        if (v instanceof Array) { var a = []; for (var i = 0; i < v.length; i++) a.push(show(v[i])); return "[" + a.join(", ") + "]"; }
        if (v && typeof v == "object" && v.hasOwnProperty("name")) return String(v.name);
        return String(v);
    };
    var bit = function (t) { var s = String(t.contents).replace(/\r/g, " "); return "\"" + (s.length > 24 ? s.substr(0, 24) + "..." : s) + "\""; };
    var said = [];

    var runs = text.kesRunInStyles;                            // [[text, [characterStyle, ...]], ...]
    for (var i = 0; i < runs.length; i++) {
        var names = [];
        for (var j = 0; j < runs[i][1].length; j++) names.push(runs[i][1][j].name);
        said.push(bit(runs[i][0]) + " is styled by " + names.join(" + "));
    }
    if (!runs.length) said.push("No nested, line or GREP style formats it.");

    var own = text.kesOverrides;                               // [[text, {property: value, ...}], ...]
    for (var k = 0; k < own.length; k++) {
        var props = [];
        for (var p in own[k][1]) props.push(p + " = " + show(own[k][1][p]));
        said.push(bit(own[k][0]) + " overrides " + props.join(", "));
    }
    if (!own.length) said.push("No local overrides.");
    alert(said.join("\r"));
}
```

</details>

### what-is-under-the-pointer.jsx

What is under the mouse pointer - run it from a keyboard shortcut.

Shows: `kesPointer`, `kesItemAt`, `kesContains`

<details><summary>Code</summary>

```javascript
// What is under the mouse pointer - run it from a keyboard shortcut. Off the layout, the page's centre is asked instead.
// needs: Kohaku InDesign MCP, a document in front

var doc = app.activeDocument;
var where = app.kesPointer;                       // [page, x, y, item] - x and y from the page's top-left, script units; [] off the layout
if (where.length == 0) {
    var page = doc.layoutWindows[0].activePage;
    var b = page.bounds;                           // [top, left, bottom, right]
    where = [page, (b[3] - b[1]) / 2, (b[2] - b[0]) / 2];
}
var point = [where[0], where[1], where[2]];        // a point given as [page, x, y]; [x, y] alone means pasteboard points

// The page item the selection tool would take at that point (locked items too when the second argument is true).
var item = doc.layoutWindows[0].kesItemAt(point, false);
var said = "Page " + where[0].name + ", x " + Math.round(where[1] * 100) / 100 + ", y " + Math.round(where[2] * 100) / 100;
if (!item) {
    alert(said + ": nothing there.");
} else {
    // Exactly, from the item's path - not its bounding box: in the area its path encloses, and in the band its stroke paints.
    alert(said + ": " + item.constructor.name + " " + item.id +
          "\ninside its fill: " + item.kesContains(point, "fill") + ", on its stroke: " + item.kesContains(point, "stroke"));
}
```

</details>

### where-fonts-come-from.jsx

Where the document's fonts come from: who made each, whether Adobe Fonts brought it, and when its file was put on this machine.

Shows: `kesVendor`, `kesFromAdobeFonts`, `kesHasColorGlyphs`, `kesIsEmojiFont`, `kesInstallTime`

<details><summary>Code</summary>

```javascript
// Where the document's fonts come from: who made each, whether Adobe Fonts brought it, and when its file was put on this machine.
// needs: Kohaku InDesign MCP, a document open (with no document: every font InDesign has)

// everyItem() asks every font in one call a property - an array back, however many fonts there are. Asked one by one as
// app.fonts[i], InDesign looks the font up again at each index (measured: 125 ms a property, against 0.25 ms this way).
var where = app.documents.length ? app.activeDocument : app;
var count = where.fonts.length;
if (!count) {
    alert("This document uses no font.");
} else {
    var all = where.fonts.everyItem();
    var name = all.name, status = all.status, vendor = all.kesVendor, adobe = all.kesFromAdobeFonts,
        colour = all.kesHasColorGlyphs, emoji = all.kesIsEmojiFont, when = all.kesInstallTime;
    var two = function (n) { return (n < 10 ? "0" : "") + n; };
    var day = function (seconds) { var d = new Date(seconds * 1000); return d.getFullYear() + "-" + two(d.getMonth() + 1) + "-" + two(d.getDate()); };
    var lines = [], fromAdobe = 0, missing = 0;
    for (var i = 0; i < count; i++) {
        var said = name[i].replace("\t", " ") + ": ";
        if (status[i] != FontStatus.INSTALLED) {        // nothing is known of a font that is not on this machine
            missing++;
            said += "not on this machine";
        } else {
            if (adobe[i]) fromAdobe++;
            said += (vendor[i] ? "by " + vendor[i] : "maker not said") + (adobe[i] ? ", from Adobe Fonts" : "") +
                    (emoji[i] ? ", an emoji font" : (colour[i] ? ", colour glyphs" : "")) + (when[i] ? ", here since " + day(when[i]) : "");
        }
        lines.push(said);
    }
    var most = 30;
    alert((app.documents.length ? "The fonts of " + where.name : "Every font InDesign has") + ": " + count +
          " (" + fromAdobe + " from Adobe Fonts, " + missing + " not on this machine)\n" +
          lines.slice(0, most).join("\n") + (count > most ? "\n... and " + (count - most) + " more" : ""));
}
```

</details>

### where-words-break.jsx

Where InDesign would hyphenate each long word of the selected text - by its language's dictionary, the user dictionary and its hyphenation exceptions, then its rules - to check the breaks before they fall at the end of a line.

Shows: `kesHyphenate`

<details><summary>Code</summary>

```javascript
// Where InDesign would hyphenate each long word of the selected text - by its language's dictionary, the user dictionary and its
// hyphenation exceptions, then its rules - to check the breaks before they fall at the end of a line. A script alone finds a
// break only by narrowing a frame until the word breaks.
// needs: Kohaku InDesign MCP, text selected (a text frame: its story)

var sel = (app.selection.length == 1) ? app.selection[0] : null, text = null;
if (sel && sel.constructor.name == "TextFrame") text = sel.parentStory;
else if (sel && sel.hasOwnProperty("words")) text = sel;

if (!text) {
    alert("Select some text, or a text frame.");
} else {
    var seen = {}, said = [], words = text.words.everyItem().getElements();
    for (var i = 0; i < words.length && said.length < 40; i++) {
        var w = String(words[i].contents).replace(/[^A-Za-z\u00C0-\u024F-]/g, "");       // its letters, without punctuation
        if (w.length < 7 || seen[w]) continue;
        seen[w] = true;
        try { said.push(words[i].appliedLanguage.kesHyphenate(w)); }                    // "hy-phen-ation"
        catch (e) { said.push(w + ": " + e.message); }                                    // a language with no hyphenation
    }
    alert(said.length ? said.join("\r") : "No word of seven letters or more.");
}
```

</details>

### which-key.jsx

Which key is down? Press and hold a key within 5 seconds (ScriptUI.environment.keyboardState cannot tell: it keeps the keys as they were when the script began). _(not yet run on InDesign)_

Shows: `kesKeyDown`

<details><summary>Code</summary>

```javascript
// Which key is down? Press and hold a key within 5 seconds (ScriptUI.environment.keyboardState cannot tell: it keeps the keys as
// they were when the script began).
// needs: Kohaku InDesign MCP

var keys = ["escape", "space", "enter", "tab", "shift", "ctrl", "alt", "left", "right", "up", "down"];
for (var i = 0; i < 26; i++) keys.push(String.fromCharCode(97 + i));   // a to z
for (var i = 1; i <= 12; i++) keys.push("f" + i);                       // f1 to f12

var found = "";
var end = new Date().getTime() + 5000;
while (found == "" && new Date().getTime() < end) {
    for (var k = 0; k < keys.length; k++) {
        if (app.kesKeyDown(keys[k])) {    // read the moment it is asked
            found = keys[k];
            break;
        }
    }
    $.sleep(20);
}
alert(found != "" ? "Pressed: " + found : "Nothing was pressed in 5 seconds.");
```

</details>

### windows-look-at-one-place.jsx

Make every layout window of the front document look where its first window looks: the windows are taken in the order they were opened (document.kesLayoutWindow - layoutWindows[n] puts the active one first), and each is scrolled so that t... _(not yet run on InDesign)_

Shows: `kesLayoutWindow`, `kesViewOrigin`

<details><summary>Code</summary>

```javascript
// Make every layout window of the front document look where its first window looks: the windows are taken in the order
// they were opened (document.kesLayoutWindow - layoutWindows[n] puts the active one first), and each is scrolled so that
// the same point of the pasteboard is at its top left (layoutWindow.kesViewOrigin).
// needs: Kohaku InDesign MCP, a document (Window > Arrange > New Window opens a second window)

var doc = app.activeDocument, n = doc.layoutWindows.length;
var at = doc.kesLayoutWindow(0).kesViewOrigin;
for (var i = 1; i < n; i++)
    doc.kesLayoutWindow(i).kesViewOrigin = at;
alert(n + " window(s). The first looks at " + Math.round(at[0]) + ", " + Math.round(at[1]) + " on the pasteboard" + (n > 1 ? "; the others now do too." : "."));
```

</details>

### words-for-the-selection.jsx

For the selected word: is it spelled right, what the spelling dictionary suggests, its synonyms and its antonyms - asked of the language the text is set in (its appliedLanguage), as InDesign's Check Spelling dialog and InCopy's Thesaurus...

Shows: `kesIsWordCorrect`, `kesSpellingSuggestions`, `kesSynonyms`, `kesAntonyms`

<details><summary>Code</summary>

```javascript
// For the selected word: is it spelled right, what the spelling dictionary suggests, its synonyms and its antonyms - asked of the
// language the text is set in (its appliedLanguage), as InDesign's Check Spelling dialog and InCopy's Thesaurus panel would
// answer. Any word can be asked of any language: app.languagesWithVendors.itemByName("English: USA").kesSynonyms("happy") - the
// untranslated name works in every language of InDesign.
// needs: Kohaku InDesign MCP, a word selected in English (or another language with a dictionary and a thesaurus)

var t = app.selection[0];
if (!t || !t.hasOwnProperty("appliedLanguage") || String(t.contents) == "") {
    alert("Select a word first.");
} else {
    var word = String(t.contents), lang = t.appliedLanguage, said = [];
    try {
        said.push(lang.kesIsWordCorrect(word) ? "\"" + word + "\" is spelled right." : "\"" + word + "\" is not in the dictionary.");
        var sug = lang.kesSpellingSuggestions(word);
        if (sug.length) said.push("Suggested: " + sug.slice(0, 8).join(", "));
    } catch (e) {
        said.push(e.message);                 // no spelling dictionary for that language
    }
    try {
        var syn = lang.kesSynonyms(word), ant = lang.kesAntonyms(word);
        said.push(syn.length ? "Synonyms: " + syn.slice(0, 10).join(", ") : "No synonyms.");
        said.push(ant.length ? "Antonyms: " + ant.slice(0, 10).join(", ") : "No antonyms.");
    } catch (e) {
        said.push(e.message);                 // no thesaurus for that language
    }
    alert(lang.name + "\r" + said.join("\r"));
}
```

</details>
