//! The answer the small parts share (`include/kid/kid.h`): whether it is a "yes", the reason of a "no", and three lists -
//! whole numbers, real numbers, texts - whose meaning each question's own header states. One shape for every part keeps
//! the boundary small: a part adds its questions, not another set of structures and accessors.

use std::ffi::c_int;
use std::panic::{self, AssertUnwindSafe};

use crate::{put, quiet_panics};

/// `KidSpan` of kid.h: bytes of a pool.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct KidSpan {
    pub off: usize,
    pub len: usize,
}

/// What a question came to.
#[derive(Default)]
pub struct KidAnswer {
    ok: bool,
    why: Vec<u8>,
    ints: Vec<i64>,
    reals: Vec<f64>,
    texts: Vec<Vec<u8>>,
}

impl KidAnswer {
    pub fn yes() -> Self {
        KidAnswer { ok: true, ..KidAnswer::default() }
    }

    pub fn no(why: impl Into<Vec<u8>>) -> Self {
        KidAnswer { why: why.into(), ..KidAnswer::default() }
    }

    /// A "yes", or a "no" with its reason - the lists filled either way by the caller.
    pub fn of(error: Option<Vec<u8>>) -> Self {
        match error {
            None => KidAnswer::yes(),
            Some(why) => KidAnswer::no(why),
        }
    }

    pub fn int(&mut self, value: impl Into<i64>) -> &mut Self {
        self.ints.push(value.into());
        self
    }

    pub fn flag(&mut self, value: bool) -> &mut Self {
        self.ints.push(i64::from(value));
        self
    }

    pub fn count(&mut self, value: usize) -> &mut Self {
        self.ints.push(i64::try_from(value).unwrap_or(i64::MAX));
        self
    }

    pub fn real(&mut self, value: f64) -> &mut Self {
        self.reals.push(value);
        self
    }

    pub fn text(&mut self, bytes: impl Into<Vec<u8>>) -> &mut Self {
        self.texts.push(bytes.into());
        self
    }
}

/// Runs a question and boxes its answer for the caller; a panic in it is a "no".
pub fn answered(work: impl FnOnce() -> KidAnswer) -> *mut KidAnswer {
    quiet_panics();
    let answer = panic::catch_unwind(AssertUnwindSafe(work)).unwrap_or_else(|_| KidAnswer::no(&b"an internal error of the Rust part stopped the work"[..]));
    Box::into_raw(Box::new(answer))
}

/// A span of the caller's pool; nothing, when the span does not lie in it.
pub fn of_pool(pool: &[u8], span: KidSpan) -> &[u8] {
    span.off.checked_add(span.len).and_then(|end| pool.get(span.off..end)).unwrap_or(&[])
}

/// The caller's array.
///
/// # Safety
/// items must be null or point to count readable T that stay valid and unchanged during the call.
pub unsafe fn array_arg<'a, T>(items: *const T, count: usize) -> &'a [T] {
    if items.is_null() || count == 0 {
        return &[];
    }
    // SAFETY: items is not null and, by the contract above, count items long.
    unsafe { std::slice::from_raw_parts(items, count) }
}

/// The answer behind a caller's pointer.
///
/// # Safety
/// answer must be null or an answer of this kind that this library returned and has not been given back.
unsafe fn answer_arg<'a>(answer: *const KidAnswer) -> Option<&'a KidAnswer> {
    // SAFETY: by the contract above, answer is null or points to a live KidAnswer.
    unsafe { answer.as_ref() }
}

/// Whether the answer is a "yes".
///
/// # Safety
/// answer must be null or a KidAnswer this library returned and not yet given back.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_ok(answer: *const KidAnswer) -> c_int {
    // SAFETY: passed on from the caller's contract.
    c_int::from(unsafe { answer_arg(answer) }.is_some_and(|a| a.ok))
}

/// The reason of a "no": len bytes, not terminated, and not text that must be UTF-8.
///
/// # Safety
/// answer as for kid_ok; text and len must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_why(answer: *const KidAnswer, text: *mut *const u8, len: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        let why: &[u8] = answer_arg(answer).map_or(&[], |a| a.why.as_slice());
        put(text, why.as_ptr());
        put(len, why.len());
    }
}

/// The answer's whole numbers.
///
/// # Safety
/// answer as for kid_ok; numbers and count must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_ints(answer: *const KidAnswer, numbers: *mut *const i64, count: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        let ints: &[i64] = answer_arg(answer).map_or(&[], |a| a.ints.as_slice());
        put(numbers, ints.as_ptr());
        put(count, ints.len());
    }
}

/// The answer's real numbers.
///
/// # Safety
/// answer as for kid_ok; numbers and count must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_reals(answer: *const KidAnswer, numbers: *mut *const f64, count: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        let reals: &[f64] = answer_arg(answer).map_or(&[], |a| a.reals.as_slice());
        put(numbers, reals.as_ptr());
        put(count, reals.len());
    }
}

/// How many texts the answer holds.
///
/// # Safety
/// answer as for kid_ok.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_texts(answer: *const KidAnswer) -> usize {
    // SAFETY: passed on from the caller's contract.
    unsafe { answer_arg(answer) }.map_or(0, |a| a.texts.len())
}

/// One of the answer's texts (index from 0): len bytes, not terminated; past the last, nothing.
///
/// # Safety
/// answer as for kid_ok; text and len must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_text(answer: *const KidAnswer, index: usize, text: *mut *const u8, len: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        let bytes: &[u8] = answer_arg(answer).and_then(|a| a.texts.get(index)).map_or(&[], Vec::as_slice);
        put(text, bytes.as_ptr());
        put(len, bytes.len());
    }
}

/// Gives an answer back (null is fine).
///
/// # Safety
/// answer must be null or a KidAnswer this library returned and not yet given back.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_free(answer: *mut KidAnswer) {
    if !answer.is_null() {
        // SAFETY: by the contract above, answer came from Box::into_raw in `answered` and is given back once.
        drop(unsafe { Box::from_raw(answer) });
    }
}
