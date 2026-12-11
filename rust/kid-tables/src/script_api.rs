//! The language side of what a script can reach, as a searchable table: what ExtendScript in InDesign has, lacks and
//! spells differently, each entry measured on the application (`MEASURED_ON` says when).
//!
//! The table was the plug-in's KIDMCPScriptApi.cpp until 2026-11-24 and was moved here by a script, entry for entry.
//! every row it gives was held against the C++'s.

use std::ffi::CStr;

/// One searchable fact. `kind` is what the dom tool prints in its left column, so it has to read as a category rather
/// than a sentence: absent, global, wrapper, enum.
struct Entry {
    kind: &'static str,
    name: &'static str,
    note: &'static str,
}

/// AN ENTRY EARNS ITS PLACE BY BEING SOMETHING A CALLER WILL REACH FOR BY REFLEX AND NOT FIND. Left out of this table
/// each of these is a bare ReferenceError; in it, the answer arrives with the replacement attached.
///
/// THE ORDER IS DELIBERATE AND IT IS NOT THE OBVIOUS ONE. The gaps come FIRST, ahead of ExtendScript's own riches,
/// because they are the ones that catch a caller who believes they already know this language - and that caller is the
/// common case. The model that wrote this table reached for .map twice while measuring the very absence.
#[rustfmt::skip]
static ENTRIES: &[Entry] = &[
    // ---- the language is ES3, and THIS is the part that actually bites -------------------
    // THIS SERVER PUTS IN WHAT THE ENGINE LACKS (2026-11-01: _ and JSON, before every run_extendscript and read_extendscript).
    //  Until 2026-11-02 these rows answered only the engine's absence - JSON "THROWS", "write a for loop" - while the server's own
    //  instructions said "use _.filter": dom contradicted the server it is part of. The helpers suite measures _ and JSON every run.
    Entry {
        kind: "absent",
        name: "Array.prototype.map / forEach / filter",
        note: concat!(
            "NOT HERE. This engine is ES3 - all three measured undefined. In an ExtendScript this server runs (then_script, wait_for's script) its _ ",
            "does it: _.map(list, f), _.filter(list, f), _.each(list, f) - list an array or a DOM collection, f a function, a ",
            "property path ('name') or a match ({label: 'x'}). See _.",
        ),
    },
    Entry {
        kind: "absent",
        name: "Array.prototype.indexOf / Array.isArray",
        note: "NOT HERE. This server's _.indexOf(list, v) and _.contains(list, v) are; test a type with (x instanceof Array).",
    },
    Entry {
        kind: "absent",
        name: "Object.keys",
        note: "NOT HERE. This server's _.keys(obj) and _.values(obj) are, or for (var k in obj).",
    },
    Entry {
        kind: "absent",
        name: "String.prototype.trim",
        note: "NOT HERE. This server's _.trim(s) is, or s.replace(/^\\s+|\\s+$/g, '').",
    },
    Entry {
        kind: "absent",
        name: "Function.prototype.bind",
        note: "NOT HERE. Capture the receiver in a closure instead.",
    },
    Entry {
        kind: "global",
        name: "JSON",
        note: concat!(
            "THIS SERVER'S, not the engine's: put in before an ExtendScript this server runs (then_script, wait_for's script; Python has json) - ",
            "JSON.stringify (a DOM object as its class and place, an enumerator by name, undefined left out) and JSON.parse ",
            "(by eval - text you trust only). ExtendScript itself has none: a COM DoScript, or any script run outside this ",
            "server, throws on JSON.stringify() - misdiagnosed as a crash in this project's own history, because that harness ",
            "reported it as one.",
        ),
    },
    Entry {
        kind: "global",
        name: "_",
        note: concat!(
            "THIS SERVER'S: lists and collections the lodash way. _(x) is a list of an array or a DOM collection; _.map / filter / ",
            "find / each / some / every / sum / max / min / uniq / sortBy / countBy / groupBy / pick / keys / values / trim / range / ",
            "zip / flat / round; _.doc(name) a document by its name; _.dump(obj, word) every property's value now; ",
            "_.using(obj, {...}, fn) sets, runs and puts back; _.uxp(code, args) modern JavaScript.",
        ),
    },
    Entry {
        kind: "global",
        name: "console.log / $.writeln",
        note: concat!(
            "THIS SERVER'S: what console.log (info, warn, error), $.writeln and $.write print comes back in the answer's ",
            "[console] - kept when a later line throws.",
        ),
    },

    // ---- modern-JavaScript habits that have no home in ES3, answered instead of faulting ----
    Entry {
        kind: "absent",
        name: "require / fs / os / path / import",
        note: "NOT HERE - no module system. Files are the File and Folder objects - see File.",
    },
    Entry {
        kind: "absent",
        name: "fetch / XMLHttpRequest / WebSocket",
        note: concat!(
            "NOT HERE. Socket is raw TCP with no TLS (https answers 400 Bad Request). HTTPS comes back on the call through ",
            "app.doScript(vbscript, ScriptLanguage.VISUAL_BASIC) with WinHttp.WinHttpRequest.5.1 and returnValue (measured). UXP's fetch ",
            "needs await, so not _.uxp: app.doScript(code, ScriptLanguage.UXPSCRIPT) returns at the first await, the result has to come from ",
            "a file, and what the rest changes is on no call's report.",
        ),
    },
    Entry {
        kind: "absent",
        name: "Promise / async / await / setTimeout / let / arrow functions",
        note: concat!(
            "NOT HERE - ES3 syntax only (var, function). Nothing here needs the asynchrony: this ",
            "engine is synchronous and hands its value back on the call. Modern JavaScript runs through ",
            "_.uxp(code, args), and hands its value back the same way.",
        ),
    },
    Entry {
        kind: "global",
        name: "const",
        note: "Here, but not block-scoped: a var that refuses a second assignment.",
    },
    Entry {
        kind: "absent",
        name: "navigator.clipboard / btoa / atob / Reflect",
        note: "NOT HERE.",
    },

    // ---- files, and the capability the whole engine choice turned on ----------------------
    Entry {
        kind: "global",
        name: "File",
        note: concat!(
            "A file, with open/read/readln/write/close/remove/copy. THE ENCODING IS SETTABLE - measured ",
            "SHIFT_JIS, UTF-16 and BINARY - which tagged text and data merge need, since neither ",
            "can be UTF-8.",
        ),
    },
    Entry {
        kind: "global",
        name: "item / itemByName / itemByID / itemByRange / everyItem / firstItem / lastItem / nextItem / previousItem / middleItem / anyItem / count / length",
        note: concat!(
            "ON EVERY COLLECTION (app.documents, page.textFrames, story.paragraphs), supplied by the engine ",
            "on top of the add/item the DOM lists per collection - measured 2026-09-02, all present. ",
            "[i] works too. everyItem() answers a specifier: one property write goes to every element.",
        ),
    },
    Entry {
        kind: "global",
        name: "Folder",
        note: "A directory. Folder.temp, Folder.desktop, Folder.myDocuments; .getFiles(mask).",
    },

    // ---- the ExtendScript host object -----------------------------------------------------
    Entry {
        kind: "global",
        name: "$",
        note: concat!(
            "The engine itself. Measured in InDesign 21.0 on Windows: $.version=4.5.6, $.locale=ja_JP, $.os='Windows ",
            "10/64'. Also $.writeln, $.sleep(ms), $.gc(), $.evalFile, $.screens.",
        ),
    },

    // ---- ExtendScript's own riches ----------------------------------------------------------
    Entry {
        kind: "global",
        name: "ScriptUI / Window",
        note: concat!(
            "Dialogs and panels built in script: Window('dialog'), add('edittext'), show(). A ",
            "'palette' is modeless and answer_modal_dialog action=close shuts it.",
        ),
    },
    Entry {
        kind: "global",
        name: "UnitValue",
        note: concat!(
            "A number WITH A UNIT: UnitValue(24,'pt').as('mm') - the honest way to convert a ",
            "measurement without knowing the document's ruler units.",
        ),
    },
    Entry {
        kind: "global",
        name: "XML / XMLList / Namespace / QName",
        note: "E4X - XML is a first-class type here: x = new XML('<a/>'); x.b = 1. (For data, this server's JSON is here too.)",
    },
    Entry {
        kind: "global",
        name: "Socket / ExternalObject",
        note: "Raw TCP (no TLS, so no https - see fetch), and loading a C library. Present; rarely what you want.",
    },
    Entry {
        kind: "global",
        name: "BridgeTalk",
        note: "Drive another Adobe application from inside this one.",
    },
    // (This row said "even at interaction=none and even with alert interception armed" until 2026-10-12 -
    //  an argument ignored since 2026-08-31 and an interception retired on 2026-10-11.)
    Entry {
        kind: "global",
        name: "alert / confirm / prompt",
        note: concat!(
            "Present, and THEY REACH THE SCREEN (measured): this server sets no interaction level and ",
            "intercepts no alert. An unattended run should not call them. If one does, the call returns ",
            "the dialog's own text after about two seconds and answer_modal_dialog closes it.",
        ),
    },
    Entry {
        kind: "global",
        name: "localize",
        note: "Adobe's string-localisation helper.",
    },

    // ---- what this server wraps around your script, which you can see from the inside ------
    Entry {
        kind: "wrapper",
        name: "app.doScript",
        note: concat!(
            "YOUR SCRIPT IS ALREADY RUNNING INSIDE ONE, in the ordinary undo mode (no bracket: each command ",
            "is its own undo step). That is what makes a syntax error catchable. The cost: $.fileName and ",
            "$.line see the doScript, not a file.",
        ),
    },
    Entry {
        kind: "wrapper",
        name: "finally",
        note: concat!(
            "DO NOT USE AT THE TOP LEVEL. Measured: try{42}finally{1} evaluates to 1 in this engine, so ",
            "cleanup silently REPLACES whatever your script was going to answer with.",
        ),
    },
    Entry {
        kind: "enum",
        name: "ScriptLanguage / UndoModes / UserInteractionLevels / ExportFormat",
        note: concat!(
            "All present, spelled in CAPITALS: ScriptLanguage.JAVASCRIPT, UndoModes.ENTIRE_SCRIPT, ",
            "UserInteractionLevels.NEVER_INTERACT, ExportFormat.INDESIGN_SNIPPET (all measured).",
        ),
    },
];

/// The day every entry was measured, for the line that says where an answer came from.
pub const MEASURED_ON: &CStr = c"2026-08-29 (InDesign 21.0.2.2, ExtendScript 4.5.6); this server's own _, JSON and console since 2026-11-01";

/// Case-insensitive substring test, ASCII only - every name in the table is ASCII.
fn contains(haystack: &[u8], needle: &[u8]) -> bool {
    needle.is_empty() || haystack.windows(needle.len()).any(|window| window.eq_ignore_ascii_case(needle))
}

/// Pads to the dom tool's column width so the two sources line up in one list.
fn pad(out: &mut Vec<u8>, text: &str, width: usize) {
    out.extend_from_slice(text.as_bytes());
    out.resize(out.len() + width.saturating_sub(text.len()).max(usize::from(text.len() >= width)), b' ');
}

/// One formatted row for every entry whose name or note contains `query` (matched without regard to case) - in the dom
/// tool's own shape: two spaces, a padded kind, a padded name, then the note - and how many entries matched.
///
/// The note is searched too, and that is what makes "clipboard" work: the name is navigator.clipboard, but somebody
/// looking for "how do I copy" will type the word that appears in the sentence, not the one in the API.
pub fn find(query: &[u8]) -> (i32, Vec<u8>) {
    let mut rows = Vec::new();
    let mut matched = 0;
    for entry in ENTRIES {
        if !contains(entry.name.as_bytes(), query) && !contains(entry.note.as_bytes(), query) {
            continue;
        }
        matched += 1;
        rows.extend_from_slice(b"  ");
        pad(&mut rows, entry.kind, 10);
        pad(&mut rows, entry.name, 34);
        rows.extend_from_slice(entry.note.as_bytes());
        rows.push(b'\n');
    }
    (matched, rows)
}

/// How many entries the table holds.
pub fn count() -> i32 {
    ENTRIES.len() as i32
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn rows_by_a_word_of_the_name_or_of_the_note() {
        assert_eq!(count(), 27);
        let (matched, rows) = find(b"OBJECT.KEYS");
        assert_eq!(matched, 1);
        assert!(rows.starts_with(b"  absent    Object.keys                       NOT HERE."), "{}", String::from_utf8_lossy(&rows));
        assert_eq!(find(b"").0, count());
        assert_eq!(find(b"no such word in it"), (0, Vec::new()));
        // A kind or a name as long as its column, or longer, is followed by one space.
        let mut out = Vec::new();
        pad(&mut out, "exactlyten", 10);
        pad(&mut out, "a", 3);
        assert_eq!(out, b"exactlyten a  ");
    }
}
