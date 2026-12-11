//! The C entry points of Repeat Last Action's rules (`include/kid/kid_repeat.h`, rust/kid-repeat) - the one part the UI
//! plug-in asks.
//!
//! A text crosses as a pointer and a length; a list of records or of held seals as an array of small structures going
//! in, and as an answer's two lists coming back (kid_repeat.h says what stands in them).

use std::ffi::{c_char, c_int};
use std::panic::{self, AssertUnwindSafe};

use kid_repeat::{Before, Context, HistorySeal, OwnBands, Record};

use crate::answer::{KidAnswer, KidSpan, answered, array_arg, of_pool};
use crate::{bytes_arg, quiet_panics};

/// What `work` gives; `otherwise` when it faults.
fn guarded<T>(otherwise: T, work: impl FnOnce() -> T) -> T {
    quiet_panics();
    panic::catch_unwind(AssertUnwindSafe(work)).unwrap_or(otherwise)
}

/// `KidRepeatSeal` of kid_repeat.h.
#[repr(C)]
pub struct KidRepeatSeal {
    doc: u64,
    undo: i32,
    redo: i32,
    top: *const u8,
    top_size: usize,
}

/// `KidRepeatBefore` of kid_repeat.h.
#[repr(C)]
pub struct KidRepeatBefore {
    id: i32,
    seal: KidRepeatSeal,
}

/// `KidRepeatRecord` of kid_repeat.h.
#[repr(C)]
pub struct KidRepeatRecord {
    kind: i32,
    action_id: i32,
    db: u64,
    style_uid: u32,
    style_kind: i32,
    on_a_selection: c_int,
    style_key: *const u8,
    style_key_size: usize,
    name: *const u8,
    name_size: usize,
}

/// # Safety
/// seal's text must be null or as long as the size beside it says.
unsafe fn seal_of(seal: &KidRepeatSeal) -> HistorySeal {
    // SAFETY: by the contract above.
    HistorySeal { doc: seal.doc, undo: seal.undo, redo: seal.redo, top: unsafe { bytes_arg(seal.top, seal.top_size) }.to_vec() }
}

/// # Safety
/// befores must be null or point to count structures whose texts are each null or as long as the size beside them.
unsafe fn befores_of(befores: *const KidRepeatBefore, count: usize) -> Vec<Before> {
    // SAFETY: by the contract above.
    unsafe { array_arg(befores, count).iter().map(|before| Before { id: before.id, seal: seal_of(&before.seal) }).collect() }
}

/// # Safety
/// records must be null or point to count structures whose texts are each null or as long as the size beside them.
unsafe fn records_of(records: *const KidRepeatRecord, count: usize) -> Vec<Record> {
    // SAFETY: by the contract above.
    unsafe {
        array_arg(records, count)
            .iter()
            .map(|record| Record {
                kind: record.kind,
                action_id: record.action_id,
                db: record.db,
                style_uid: record.style_uid,
                style_kind: record.style_kind,
                on_a_selection: record.on_a_selection != 0,
                style_key: bytes_arg(record.style_key, record.style_key_size).to_vec(),
                name: bytes_arg(record.name, record.name_size).to_vec(),
            })
            .collect()
    }
}

fn put_seal(answer: &mut KidAnswer, seal: &HistorySeal) {
    answer.int(seal.doc as i64).int(seal.undo).int(seal.redo).text(seal.top.as_slice());
}

fn put_befores(answer: &mut KidAnswer, befores: &[Before]) {
    answer.count(befores.len());
    for before in befores {
        answer.int(before.id);
        put_seal(answer, &before.seal);
    }
}

fn put_records(answer: &mut KidAnswer, records: &[Record]) {
    answer.count(records.len());
    for record in records {
        answer.int(record.kind).int(record.action_id).int(record.db as i64).int(record.style_uid).int(record.style_kind).flag(record.on_a_selection);
        answer.text(record.style_key.as_slice()).text(record.name.as_slice());
    }
}

/// 1 when the action is one of the seven whose state read takes InDesign down.
#[unsafe(no_mangle)]
pub extern "C" fn kid_repeat_is_mined(id: i32) -> c_int {
    guarded(0, || c_int::from(kid_repeat::is_mined_action(id)))
}

/// A verdict in words: a text that stands for as long as the program runs.
#[unsafe(no_mangle)]
pub extern "C" fn kid_repeat_verdict_words(verdict: c_int) -> *const c_char {
    kid_repeat::verdict_words(verdict).as_ptr()
}

/// 1 when what ran between the two seals added a step to the front document's undo history.
///
/// # Safety
/// before and after must each be null or point to a seal whose text is null or as long as the size beside it.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_changed_the_document(before: *const KidRepeatSeal, after: *const KidRepeatSeal) -> c_int {
    // SAFETY: by the contract above.
    let (Some(before), Some(after)) = (unsafe { before.as_ref() }, unsafe { after.as_ref() }) else { return 0 };
    // SAFETY: passed on from the caller's contract.
    guarded(0, || unsafe { c_int::from(kid_repeat::changed_the_document(&seal_of(before), &seal_of(after))) })
}

/// 1 when the action is typing or moving about.
///
/// # Safety
/// area must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_is_typing_or_moving_about(id: i32, area: *const u8, size: usize) -> c_int {
    // SAFETY: passed on from the caller's contract.
    let area = unsafe { bytes_arg(area, size) };
    guarded(0, || c_int::from(kid_repeat::is_typing_or_moving_about(id, area)))
}

/// 1 when the area is a menu-bar menu's.
///
/// # Safety
/// area must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_made_for_the_menu_bar(area: *const u8, size: usize) -> c_int {
    // SAFETY: passed on from the caller's contract.
    let area = unsafe { bytes_arg(area, size) };
    guarded(0, || c_int::from(kid_repeat::made_for_the_menu_bar(area)))
}

/// `KidRepeatJudged` of kid_repeat.h: what the action is asked with.
#[repr(C)]
pub struct KidRepeatJudged {
    widget_given: c_int,
    script_active: c_int,
    own_call_on_main_thread: c_int,
    named: c_int,
    changed_nothing: c_int,
    area: *const u8,
    area_size: usize,
    refused: *const i32,
    refused_count: usize,
    allowed_from_panel: *const i32,
    allowed_from_panel_count: usize,
    own_band_lo: i32,
    own_band_hi: i32,
    model_band_lo: i32,
    model_band_hi: i32,
}

/// The verdict on an action just done (the numbers of the header's enum); -1 when the question could not be read or
/// the Rust part faulted - which is no verdict, and the caller records nothing.
///
/// # Safety
/// asked must be null or point to a structure whose pointers are each null or as long as the count beside them.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_judge(id: i32, asked: *const KidRepeatJudged) -> c_int {
    // SAFETY: by the contract above.
    let Some(asked) = (unsafe { asked.as_ref() }) else { return -1 };
    // SAFETY: by the contract above.
    let (area, refused, allowed) = unsafe { (bytes_arg(asked.area, asked.area_size), array_arg(asked.refused, asked.refused_count), array_arg(asked.allowed_from_panel, asked.allowed_from_panel_count)) };
    guarded(-1, || {
        let context = Context {
            widget_given: asked.widget_given != 0,
            script_active: asked.script_active != 0,
            own_call_on_main_thread: asked.own_call_on_main_thread != 0,
            named: asked.named != 0,
            area: area.to_vec(),
            changed_nothing: asked.changed_nothing != 0,
        };
        let bands = OwnBands { own: (asked.own_band_lo, asked.own_band_hi), model: (asked.model_band_lo, asked.model_band_hi) };
        kid_repeat::judge(id, &context, refused, allowed, bands) as c_int
    })
}

/// A seal held for an action, the list one longer (and no longer than it may be). The answer: the list.
///
/// # Safety
/// befores as `befores_of` asks; seal must be null or point to a seal whose text is as long as the size beside it.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_push_before(befores: *const KidRepeatBefore, count: usize, id: i32, seal: *const KidRepeatSeal) -> *mut KidAnswer {
    answered(|| {
        // SAFETY: passed on from the caller's contract.
        let (mut held, seal) = unsafe { (befores_of(befores, count), seal.as_ref().map(|seal| seal_of(seal)).unwrap_or_default()) };
        kid_repeat::push_before(&mut held, id, seal);
        let mut answer = KidAnswer::yes();
        put_befores(&mut answer, &held);
        answer
    })
}

/// The seal held for an action, taken out. The answer: whole number 0 is 1 when one was held; then the seal (its
/// document, undo steps, redo steps; text 0 its top step) - zeros when none was; then the list as it now is.
///
/// # Safety
/// befores as `befores_of` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_take_before(befores: *const KidRepeatBefore, count: usize, id: i32) -> *mut KidAnswer {
    answered(|| {
        // SAFETY: passed on from the caller's contract.
        let mut held = unsafe { befores_of(befores, count) };
        let taken = kid_repeat::take_before(&mut held, id);
        let mut answer = KidAnswer::yes();
        answer.flag(taken.is_some());
        put_seal(&mut answer, &taken.unwrap_or_default());
        put_befores(&mut answer, &held);
        answer
    })
}

/// A menu item's words as a person reads them: text 0.
///
/// # Safety
/// utf8 must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_clean_name(utf8: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let utf8 = unsafe { bytes_arg(utf8, size) };
    answered(|| {
        let mut answer = KidAnswer::yes();
        answer.text(kid_repeat::clean_name(utf8));
        answer
    })
}

/// A clear's strand added to the strands held.
#[unsafe(no_mangle)]
pub extern "C" fn kid_repeat_note_clear(mask: c_int, strand: c_int) -> c_int {
    kid_repeat::note_clear(mask, strand)
}

/// `record` put first in the list, the same thing earlier in it taken out, the newest `most` kept. The answer: the list.
///
/// # Safety
/// records as `records_of` asks; record must be null or point to one such structure.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_remember(records: *const KidRepeatRecord, count: usize, record: *const KidRepeatRecord, most: usize) -> *mut KidAnswer {
    answered(|| {
        // SAFETY: passed on from the caller's contract.
        let (mut recent, new) = unsafe { (records_of(records, count), records_of(record, usize::from(!record.is_null()))) };
        let Some(new) = new.into_iter().next() else { return KidAnswer::no(&b"no record was given"[..]) };
        kid_repeat::remember(&mut recent, new, most);
        let mut answer = KidAnswer::yes();
        put_records(&mut answer, &recent);
        answer
    })
}

/// Two records that turned out to be one style made one. The answer: whole number 0 is 1 when any was taken out; then
/// the list.
///
/// # Safety
/// records as `records_of` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_merge_same_styles(records: *const KidRepeatRecord, count: usize) -> *mut KidAnswer {
    answered(|| {
        // SAFETY: passed on from the caller's contract.
        let mut recent = unsafe { records_of(records, count) };
        let merged = kid_repeat::merge_same_styles(&mut recent);
        let mut answer = KidAnswer::yes();
        answer.flag(merged);
        put_records(&mut answer, &recent);
        answer
    })
}

/// A closing document's styles let go of it. The answer: whole number 0 is 1 when any was changed or taken out; then
/// the list.
///
/// # Safety
/// records as `records_of` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_forget_document(records: *const KidRepeatRecord, count: usize, db: u64) -> *mut KidAnswer {
    answered(|| {
        // SAFETY: passed on from the caller's contract.
        let mut recent = unsafe { records_of(records, count) };
        let changed = kid_repeat::forget_document(&mut recent, db);
        let mut answer = KidAnswer::yes();
        answer.flag(changed);
        put_records(&mut answer, &recent);
        answer
    })
}

/// A style's full path as a person reads it: text 0.
///
/// # Safety
/// path must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_shown_path(path: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let path = unsafe { bytes_arg(path, size) };
    answered(|| {
        let mut answer = KidAnswer::yes();
        answer.text(kid_repeat::shown_path(path));
        answer
    })
}

/// 1 when a record done on a selection (or not) may be done again now.
#[unsafe(no_mangle)]
pub extern "C" fn kid_repeat_may_do_again(on_a_selection: c_int, selection_now: c_int) -> c_int {
    c_int::from(kid_repeat::may_do_again(on_a_selection != 0, selection_now != 0))
}

/// Which of `shown` records the column's slot is: its index, or -1 when the slot showed nothing.
#[unsafe(no_mangle)]
pub extern "C" fn kid_repeat_in_slot(shown: usize, slot: i32) -> isize {
    kid_repeat::in_slot(shown, slot).and_then(|at| isize::try_from(at).ok()).unwrap_or(-1)
}

/// A style's words: text 0.
///
/// # Safety
/// name must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_style_words(style_kind: i32, name: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let name = unsafe { bytes_arg(name, size) };
    answered(|| {
        let mut answer = KidAnswer::yes();
        answer.text(kid_repeat::style_words(style_kind, name));
        answer
    })
}

/// The key a window's row shows, from an action's shortcuts: text 0. The contexts and the keys are spans of one pool.
///
/// # Safety
/// contexts and keys must each be null or point to as many spans as the count beside them says; pool must be null or
/// point to pool_size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_repeat_shown_shortcut(contexts: *const KidSpan, context_count: usize, keys: *const KidSpan, key_count: usize, pool: *const u8, pool_size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (contexts, keys, pool) = unsafe { (array_arg(contexts, context_count), array_arg(keys, key_count), bytes_arg(pool, pool_size)) };
    answered(|| {
        let contexts: Vec<&[u8]> = contexts.iter().map(|&span| of_pool(pool, span)).collect();
        let keys: Vec<&[u8]> = keys.iter().map(|&span| of_pool(pool, span)).collect();
        let mut answer = KidAnswer::yes();
        answer.text(kid_repeat::shown_shortcut(&contexts, &keys));
        answer
    })
}
