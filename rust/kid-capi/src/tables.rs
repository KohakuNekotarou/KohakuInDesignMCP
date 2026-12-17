//! The C entry points of the plug-in's lookup tables (`include/kid/kid_tables.h`, rust/kid-tables).
//!
//! A name comes back as a pointer to a NUL-terminated text that stands for as long as the program runs - or null.

use std::ffi::{CStr, c_char, c_int};
use std::panic::{self, AssertUnwindSafe};
use std::ptr;

use kid_tables::{dtp_words, names, script_api};

use crate::answer::{KidAnswer, answered};
use crate::{bytes_arg, quiet_panics};

/// What `work` gives; `otherwise` when it faults.
fn guarded<T>(otherwise: T, work: impl FnOnce() -> T) -> T {
    quiet_panics();
    panic::catch_unwind(AssertUnwindSafe(work)).unwrap_or(otherwise)
}

fn pointer(name: Option<&'static CStr>) -> *const c_char {
    name.map_or(ptr::null(), CStr::as_ptr)
}

/// The rows of the script table whose name or note contains the query. The answer: whole number 0 is how many entries
/// matched, text 0 their rows.
///
/// # Safety
/// query must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_scriptapi_find(query: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let query = unsafe { bytes_arg(query, size) };
    answered(|| {
        let (matched, rows) = script_api::find(query);
        let mut answer = KidAnswer::yes();
        answer.int(matched).text(rows);
        answer
    })
}

/// A dom find with its Japanese words read as the English a search of the DOM needs (2026-12-17). The answer: text 0 the
/// find to search for, text 1 what was read ("U+30CEU+30F3U+30D6U+30EB = page number"); no texts when none of its words is one of them.
///
/// # Safety
/// find must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_dtp_words(find: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let find = unsafe { bytes_arg(find, size) };
    answered(|| {
        let mut answer = KidAnswer::yes();
        if let Some((english, read)) = dtp_words::english_for(find) {
            answer.text(english).text(read);
        }
        answer
    })
}

/// How many entries the script table holds.
#[unsafe(no_mangle)]
pub extern "C" fn kid_scriptapi_count() -> c_int {
    guarded(0, script_api::count)
}

/// The day every entry of the script table was measured.
#[unsafe(no_mangle)]
pub extern "C" fn kid_scriptapi_measured_on() -> *const c_char {
    script_api::MEASURED_ON.as_ptr()
}

/// A persistent boss's name by its ClassID; null for one the table does not have.
#[unsafe(no_mangle)]
pub extern "C" fn kid_class_name(class_id: u32) -> *const c_char {
    guarded(ptr::null(), || pointer(names::class_name(class_id)))
}

/// A service's name by its ServiceID; null for one the table does not have (2026-11-25, app.kesPlugInDetails).
#[unsafe(no_mangle)]
pub extern "C" fn kid_service_name(service_id: u32) -> *const c_char {
    guarded(ptr::null(), || pointer(names::service_name(service_id)))
}

/// How many ServiceIDs the table of registered ones holds (2026-12-02, the plug-in manager's services).
#[unsafe(no_mangle)]
pub extern "C" fn kid_service_id_count() -> c_int {
    guarded(0, || c_int::try_from(names::service_ids().len()).unwrap_or(0))
}

/// The n-th ServiceID of that table, from 0; 0 out of range.
#[unsafe(no_mangle)]
pub extern "C" fn kid_service_id_at(n: c_int) -> u32 {
    guarded(0, || usize::try_from(n).ok().and_then(|at| names::service_ids().get(at).copied()).unwrap_or(0))
}

/// What providing that service means, in plain English; null for a service the words table does not speak of.
#[unsafe(no_mangle)]
pub extern "C" fn kid_service_words(service_id: u32) -> *const c_char {
    guarded(ptr::null(), || pointer(names::service_words(service_id)))
}

/// The ClassID of the persistent boss of exactly that name; 0 when there is none.
///
/// # Safety
/// name must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_class_by_name(name: *const u8, size: usize) -> u32 {
    // SAFETY: passed on from the caller's contract.
    let name = unsafe { bytes_arg(name, size) };
    guarded(0, || names::class_by_name(name))
}

/// A command boss's name by its ClassID; null for one the table does not have.
#[unsafe(no_mangle)]
pub extern "C" fn kid_cmd_name(class_id: u32) -> *const c_char {
    guarded(ptr::null(), || pointer(names::cmd_name(class_id)))
}
