//! Repeat Last Action's rules: what may be recorded as the last thing a person did, and the words the windows show.
//!
//! Nothing here talks to InDesign: the UI plug-in's KIDMCPUIRepeat.cpp turns the SDK's types into these - an action's
//! number, a database's address - and does everything that does. Every rule was measured on InDesign 21 (the dates
//! stand in the plug-in's header, ui/KIDMCPUIRepeatRules.h, which says what each one is for).
//!
//! No unsafe code, no other crate.

#![forbid(unsafe_code)]

use std::ffi::CStr;

/// Where an action that was just done came from, as far as its post-notification tells.
#[derive(Clone, Debug, Default)]
pub struct Context {
    /// DoAction's widget was not nil: from a panel (its menu, a button, a right-click in it).
    pub widget_given: bool,
    /// A script is running: a script's action, not the person's.
    pub script_active: bool,
    /// A call of this plug-in's runs on the main thread: the client's, not the person's.
    pub own_call_on_main_thread: bool,
    /// The action has words to show.
    pub named: bool,
    /// The action's area as InDesign keeps it - the key, untranslated ("KBSCE Object menu: Arrange: ").
    pub area: Vec<u8>,
    /// Its front document's undo history is the same after it as before it.
    pub changed_nothing: bool,
}

/// What `judge` made of an action just done - recorded, or the reason it was not. The numbers are the C++ enum's.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(i32)]
pub enum Verdict {
    Recorded = 0,
    Scripts,
    ToolCall,
    NoWords,
    Mined,
    OwnBand,
    Refused,
    TypingOrMoving,
    FromAPanel,
    ChangedNothing,
}

/// A verdict in words, for the heard listing; "?" for a number that is no verdict.
pub fn verdict_words(verdict: i32) -> &'static CStr {
    match verdict {
        0 => c"recorded",
        1 => c"not recorded: a script was running",
        2 => c"not recorded: a call of KIDMCP's on the main thread (the client's, not the person's)",
        3 => c"not recorded: it has no name to show",
        4 => c"not recorded: its state read crashes InDesign (26996-27002)",
        5 => c"not recorded: KIDMCP's own",
        6 => c"not recorded: undo, redo, or one that runs without checking its target",
        7 => c"not recorded: typing or moving about",
        8 => c"not recorded: from a panel, and neither a menu-bar item nor one of the panel items allowed",
        9 => c"not recorded: it changed nothing in the document - no undo step (a save, a copy, a window opened, a dialog left without OK)",
        // (Not a verdict the rules give: what the plug-in says when they could not be asked at all.)
        10 => c"not recorded: the rules themselves could not be asked",
        _ => c"?",
    }
}

/// The front document's undo history at one moment: which document (its database's address; 0 with none), how many undo
/// steps, how many redo steps, the top undo step's name.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct HistorySeal {
    pub doc: u64,
    pub undo: i32,
    pub redo: i32,
    pub top: Vec<u8>,
}

/// Did what ran between before and after add a step to the front document's undo history - an edit, which is what
/// Repeat Last Action records? The same document; a step there still; no more to redo than before (an Undo puts one
/// there); and more steps, or another on top (a step added while a low-memory purge took old ones away keeps the count).
pub fn changed_the_document(before: &HistorySeal, after: &HistorySeal) -> bool {
    if after.doc == 0 || after.doc != before.doc {
        return false;
    }
    if after.undo <= 0 || after.redo > before.redo {
        return false;
    }
    after.undo > before.undo || after.top != before.top
}

/// A seal taken in an action's pre-notification, waiting for its post-notification.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Before {
    pub id: i32,
    pub seal: HistorySeal,
}

/// At most this many held: a pre-notification whose post never came (the action threw) goes with the oldest.
pub const BEFORES_KEPT: usize = 16;

/// Holds seal for id, the newest last.
pub fn push_before(befores: &mut Vec<Before>, id: i32, seal: HistorySeal) {
    befores.push(Before { id, seal });
    if befores.len() > BEFORES_KEPT {
        befores.drain(..befores.len() - BEFORES_KEPT);
    }
}

/// The seal held for id (the newest such), taken out with everything held after it (an action run inside it whose post
/// never came) - None, nothing taken, when none is held for id.
pub fn take_before(befores: &mut Vec<Before>, id: i32) -> Option<HistorySeal> {
    let at = befores.iter().rposition(|before| before.id == id)?;
    let seal = befores[at].seal.clone();
    befores.truncate(at);
    Some(seal)
}

/// The seven actions whose state READ takes InDesign down - the Character panel's "set" entries.
pub fn is_mined_action(id: i32) -> bool {
    (26996..=27002).contains(&id)
}

/// Is this typing or moving about - Return, Backspace, the arrows in text, a cursor move or a select, a table cell's
/// move, an object nudged, Select All, a tool chosen, a zoom or a scroll, a view or window menu's item? By the area
/// InDesign files it in and, where one area holds commands too, by the bands of ids that move and select (InDesign 21's).
pub fn is_typing_or_moving_about(id: i32, area: &[u8]) -> bool {
    // Whole areas: the keys that type and move the text cursor, help, an alert's buttons, the structure's navigation,
    // and the dozen actions filed under no area at all.
    const WHOLE_AREAS: [&[u8]; 4] = [b"KBSCE Text Selection", b"KBSCE Alerts", b"KBSCE Structure navigation", b"KBSCE Help menu"];
    if WHOLE_AREAS.contains(&area) || area.is_empty() {
        return true;
    }
    const AREA_HEADS: [&[u8]; 4] = [b"KBSCE Views, Navigation", b"KBSCE Tools", b"KBSCE View menu", b"KBSCE Window menu"];
    if AREA_HEADS.iter().any(|head| area.starts_with(head)) {
        return true;
    }
    // Bands in areas that hold commands too:
    const BANDS: [(i32, i32); 12] = [
        (119556, 119582), // Text and Tables: a character, word, line, paragraph, story - moved over, selected, deleted
        (119661, 119661), // Text and Tables: select the line
        (119743, 119743), // Type > Insert Break Character > Paragraph Return - THE RETURN KEY in text
        (119584, 119584), // Type > Insert Break Character > Forced Line Break - Shift+Return
        (66847, 66852),   // Text and Tables: to a column's or row's first or last cell, a frame's first or last row
        (66855, 66865),   // Text and Tables: cell / text selection, the next and previous cell, the arrows in a table
        (66920, 66926),   // Text and Tables: an object in a cell moved with the arrows
        (276, 276),       // Edit > Select All
        (278, 278),       // Edit > Deselect All
        (280, 283),       // Object editing: nudge
        (425, 432),       // Object editing: nudge by a tenth, by ten
        (457, 468),       // Object editing: nudge a duplicate
    ];
    BANDS.iter().any(|&(lo, hi)| id >= lo && id <= hi)
}

/// Is the area a menu-bar menu's - "KBSCE <Name> menu", then the end, or ":" and its sub-areas? A panel's menu is
/// "KBSCE Palette Menus: ..." (capital, plural) and is not one.
pub fn made_for_the_menu_bar(area: &[u8]) -> bool {
    const HEAD: &[u8] = b"KBSCE ";
    if !area.starts_with(HEAD) {
        return false;
    }
    let colon = area.iter().position(|&c| c == b':').unwrap_or(area.len());
    area[HEAD.len()..colon].ends_with(b" menu")
}

/// The two bands of this plug-in's own actions, inclusive: the UI half's and the model half's.
#[derive(Clone, Copy, Debug)]
pub struct OwnBands {
    pub own: (i32, i32),
    pub model: (i32, i32),
}

/// May the action just done be the last action? A person's only - not a script's, not a tool call's - with words to
/// show; never one of `refused`, never this plug-in's own, never a mined one, never typing or moving about. From a
/// panel (a widget came with it) only when its area is a menu-bar menu's or it is one of `allowed_from_panel`.
pub fn judge(id: i32, context: &Context, refused: &[i32], allowed_from_panel: &[i32], bands: OwnBands) -> Verdict {
    if context.script_active {
        return Verdict::Scripts;
    }
    if context.own_call_on_main_thread {
        return Verdict::ToolCall;
    }
    if is_mined_action(id) {
        return Verdict::Mined;
    }
    if (id >= bands.own.0 && id <= bands.own.1) || (id >= bands.model.0 && id <= bands.model.1) {
        return Verdict::OwnBand;
    }
    if refused.contains(&id) {
        return Verdict::Refused;
    }
    if !context.named {
        return Verdict::NoWords;
    }
    if is_typing_or_moving_about(id, &context.area) {
        return Verdict::TypingOrMoving;
    }
    if context.widget_given && !made_for_the_menu_bar(&context.area) && !allowed_from_panel.contains(&id) {
        return Verdict::FromAPanel;
    }
    if context.changed_nothing {
        return Verdict::ChangedNothing;
    }
    Verdict::Recorded
}

fn trimmed(s: &[u8]) -> &[u8] {
    let blank = |c: &u8| *c == b' ' || *c == b'\t';
    let lo = s.iter().position(|c| !blank(c)).unwrap_or(s.len());
    let hi = s.iter().rposition(|c| !blank(c)).map_or(lo, |at| at + 1);
    &s[lo..hi]
}

/// A menu item's words as a person reads them, from InDesign's name for it (UTF-8, translated already): a lone "&" (the
/// keyboard accelerator) taken out and "&&" made one "&", a Japanese menu's accelerator in brackets ("(&D)") taken out
/// whole, a closing "..." or U+2026 taken off, the blanks at the ends too.
pub fn clean_name(utf8: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(utf8.len());
    let mut i = 0;
    while i < utf8.len() {
        // One ASCII mark between "(&" and ")" - a letter or digit, or "/" and "." - not "&" ("(&&)" is a literal "(&)").
        if utf8[i] == b'(' && i + 3 < utf8.len() && utf8[i + 1] == b'&' && utf8[i + 3] == b')' && utf8[i + 2].is_ascii_graphic() && utf8[i + 2] != b'&' && utf8[i + 2] != b')' {
            i += 4;
            continue;
        }
        if utf8[i] != b'&' {
            out.push(utf8[i]);
            i += 1;
            continue;
        }
        if i + 1 < utf8.len() && utf8[i + 1] == b'&' {
            out.push(b'&'); // "&&" is one real ampersand
            i += 1;
        }
        // a lone '&' marks the next character as the accelerator: dropped
        i += 1;
    }
    let mut out = trimmed(&out);
    // A closing "..." says a dialog follows - the item's own business, not its name.
    if out.ends_with(b"...") || out.ends_with("\u{2026}".as_bytes()) {
        out = &out[..out.len() - 3];
    }
    trimmed(out).to_vec()
}

/// One thing the person did that Repeat Last Action can do again.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Record {
    /// 0 = an action, 1 = a style applied.
    pub kind: i32,
    /// An action's id (kind 0).
    pub action_id: i32,
    /// A style's document: its database's address - compared, never followed (kind 1).
    pub db: u64,
    /// A style's UID (kind 1).
    pub style_uid: u32,
    /// 0 paragraph, 1 character, 2 object, 3 table, 4 cell; 5 a condition added to the text's, 6 a condition with the others
    /// taken off (kind 1).
    pub style_kind: i32,
    /// Something was selected when it was done.
    pub on_a_selection: bool,
    /// A style's full path, untranslated: the same style in every document. Empty until the style is named.
    pub style_key: Vec<u8>,
    /// The words its item shows.
    pub name: Vec<u8>,
}

/// Is r the same thing as other - the same action, or the same style: by its kind and full path when both are named (in
/// any document), else by its document, UID and kind.
fn same_thing(r: &Record, other: &Record) -> bool {
    if r.kind != other.kind {
        return false;
    }
    if r.kind == 0 {
        return r.action_id == other.action_id;
    }
    if r.style_kind != other.style_kind {
        return false;
    }
    if !r.style_key.is_empty() && !other.style_key.is_empty() {
        return r.style_key == other.style_key;
    }
    r.db == other.db && r.style_uid == other.style_uid
}

/// The text overrides a clear took off: the two strands' bits.
pub const CLEARS_PARAGRAPH: i32 = 1;
pub const CLEARS_CHARACTER: i32 = 2;

/// A clear's strand added to what is held.
pub fn note_clear(mask: i32, strand: i32) -> i32 {
    mask | (strand & (CLEARS_PARAGRAPH | CLEARS_CHARACTER))
}

/// Puts r first in recent: the same thing earlier in the list is taken out (one - the list keeps one of each), and the
/// list keeps the newest `most`.
pub fn remember(recent: &mut Vec<Record>, r: Record, most: usize) {
    if let Some(at) = recent.iter().position(|known| same_thing(known, &r)) {
        recent.remove(at);
    }
    recent.insert(0, r);
    recent.truncate(most);
}

/// Named at the rebuild, two records may turn out to be one style (applied in two documents): the newest is kept.
/// Returns whether any was taken out.
pub fn merge_same_styles(recent: &mut Vec<Record>) -> bool {
    let mut merged = false;
    let mut i = 0;
    while i < recent.len() {
        if recent[i].kind == 1 && !recent[i].style_key.is_empty() {
            let (kind, key) = (recent[i].style_kind, recent[i].style_key.clone());
            let mut j = i + 1;
            while j < recent.len() {
                if recent[j].kind == 1 && recent[j].style_kind == kind && recent[j].style_key == key {
                    recent.remove(j);
                    merged = true;
                } else {
                    j += 1;
                }
            }
        }
        i += 1;
    }
    merged
}

/// A style's full path as a person reads it: the group separator (U+E00B) written ":" ("G1:Head").
pub fn shown_path(path: &[u8]) -> Vec<u8> {
    const SEPARATOR: &[u8] = "\u{E00B}".as_bytes();
    let mut shown = Vec::with_capacity(path.len());
    let mut i = 0;
    while i < path.len() {
        if path[i..].starts_with(SEPARATOR) {
            shown.push(b':');
            i += SEPARATOR.len();
        } else {
            shown.push(path[i]);
            i += 1;
        }
    }
    shown
}

/// May r be done again now? One done on a selection only on a selection: with nothing selected InDesign's text and
/// object commands set the DOCUMENT'S DEFAULTS instead - "again" is not that.
pub fn may_do_again(on_a_selection: bool, selection_now: bool) -> bool {
    !on_a_selection || selection_now
}

/// A closing document's styles let go of it - at its close, not later: its database's address may be the next
/// document's. A named style stays, by its name only (address and UID 0); one not named yet goes. Returns whether any
/// was changed or taken out.
pub fn forget_document(recent: &mut Vec<Record>, db: u64) -> bool {
    let mut changed = false;
    recent.retain_mut(|record| {
        if record.kind != 1 || record.db != db || db == 0 {
            return true;
        }
        changed = true;
        if record.style_key.is_empty() {
            return false; // not named yet - nothing else can find it
        }
        record.db = 0; // named: kept by its name only
        record.style_uid = 0;
        true
    });
    changed
}

/// Which of `shown` records the column's slot n is: its index, or None when slot n showed nothing.
pub fn in_slot(shown: usize, slot: i32) -> Option<usize> {
    usize::try_from(slot).ok().filter(|&at| at < shown)
}

/// A style's words: Paragraph Style "X", Character Style "X", Object Style "X", Table Style "X", Cell Style "X" - and a
/// condition's (kinds 5 and 6): Condition "X" (added to the ones the text has), Condition "X" Only (the others removed).
pub fn style_words(style_kind: i32, style_name: &[u8]) -> Vec<u8> {
    const KINDS: [&str; 7] = ["Paragraph Style", "Character Style", "Object Style", "Table Style", "Cell Style", "Condition", "Condition"];
    let kind = usize::try_from(style_kind).ok().and_then(|at| KINDS.get(at)).copied().unwrap_or("Style");
    let mut out = Vec::from(kind.as_bytes());
    out.extend_from_slice(b" \"");
    out.extend_from_slice(style_name);
    out.push(b'"');
    if style_kind == 6 {
        out.extend_from_slice(b" Only");
    }
    out
}

/// The key a window's row shows beside its words, from its action's shortcuts (contexts[i] holds keys[i]): the default
/// context's first, else the first of any - empty when it has none.
pub fn shown_shortcut<'a>(contexts: &[&[u8]], keys: &[&'a [u8]]) -> &'a [u8] {
    let n = contexts.len().min(keys.len());
    match contexts[..n].iter().position(|context| *context == b"DefaultContext") {
        Some(at) => keys[at],
        None if n > 0 => keys[0],
        None => b"",
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_menu_items_words() {
        assert_eq!(clean_name(b"  &Save && Close...  "), b"Save & Close");
        assert_eq!(clean_name("\u{8907}\u{88FD}(&D)\u{2026}".as_bytes()), "\u{8907}\u{88FD}".as_bytes());
        assert_eq!(clean_name(b"(&&) (&/) x(&"), b"(&)  x(");
        assert_eq!(shown_path("G1\u{E00B}Head".as_bytes()), b"G1:Head");
        assert_eq!(style_words(6, b"X"), b"Condition \"X\" Only");
        assert_eq!(style_words(-1, b"X"), b"Style \"X\"");
    }

    #[test]
    fn what_is_recorded() {
        let bands = OwnBands { own: (1000, 1999), model: (2000, 2999) };
        let person = Context { named: true, area: b"KBSCE Object menu: Arrange: ".to_vec(), ..Context::default() };
        assert_eq!(judge(5, &person, &[9], &[], bands), Verdict::Recorded);
        assert_eq!(judge(9, &person, &[9], &[], bands), Verdict::Refused);
        assert_eq!(judge(27000, &person, &[], &[], bands), Verdict::Mined);
        assert_eq!(judge(2500, &person, &[], &[], bands), Verdict::OwnBand);
        assert_eq!(judge(276, &person, &[], &[], bands), Verdict::TypingOrMoving);
        let panel = Context { widget_given: true, area: b"KBSCE Palette Menus: Layers".to_vec(), ..person.clone() };
        assert_eq!(judge(5, &panel, &[], &[], bands), Verdict::FromAPanel);
        assert_eq!(judge(5, &panel, &[], &[5], bands), Verdict::Recorded);
        assert!(made_for_the_menu_bar(b"KBSCE Table menu") && !made_for_the_menu_bar(b"KBSCE Palette Menus: x menu"));
        assert_eq!(verdict_words(7), c"not recorded: typing or moving about");
    }

    #[test]
    fn the_lists() {
        let style = |db, uid, key: &str| Record { kind: 1, db, style_uid: uid, style_key: key.as_bytes().to_vec(), ..Record::default() };
        let mut recent = vec![style(1, 7, ""), Record { action_id: 5, ..Record::default() }, style(2, 8, "Head")];
        remember(&mut recent, style(3, 9, "Head"), 10);
        assert_eq!(recent.iter().map(|r| r.db).collect::<Vec<_>>(), [3, 1, 0]);
        assert!(forget_document(&mut recent, 1) && recent.len() == 2);
        assert!(forget_document(&mut recent, 3) && recent[0].db == 0 && recent[0].style_key == b"Head");
        recent.push(style(4, 1, "Head"));
        assert!(merge_same_styles(&mut recent) && recent.len() == 2);
        let mut befores = Vec::new();
        for id in 0..20 {
            push_before(&mut befores, id, HistorySeal { undo: id, ..HistorySeal::default() });
        }
        assert_eq!(befores.len(), BEFORES_KEPT);
        assert_eq!(take_before(&mut befores, 10).map(|seal| seal.undo), Some(10));
        assert_eq!(befores.len(), 6);
        assert_eq!(take_before(&mut befores, 10), None);
        assert_eq!((in_slot(2, 1), in_slot(2, 2), in_slot(2, -1)), (Some(1), None, None));
    }
}
