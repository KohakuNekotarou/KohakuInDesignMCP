//! The C entry points of the ruby notation (`include/kid/kid_ruby.h`).

use kid_ruby::Run;

use crate::answer::{KidAnswer, KidSpan, answered, array_arg, of_pool};
use crate::bytes_arg;

/// How many characters a UTF-8 string holds.
///
/// # Safety
/// utf8 must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_ruby_count_chars(utf8: *const u8, size: usize) -> i32 {
    // SAFETY: passed on from the caller's contract.
    let utf8 = unsafe { bytes_arg(utf8, size) };
    kid_ruby::count_chars(utf8)
}

/// One paragraph as notation. A run is three numbers of `runs` (at, len, group) and one span of `pool` (its reading).
/// The answer: text 0 is the notation.
///
/// # Safety
/// text must be null or point to size readable bytes; runs to 3 * run_count numbers; readings to run_count spans; pool
/// to pool_size bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_ruby_build(
    text: *const u8,
    size: usize,
    runs: *const i32,
    readings: *const KidSpan,
    run_count: usize,
    pool: *const u8,
    pool_size: usize,
) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (text, numbers, readings, pool) =
        unsafe { (bytes_arg(text, size), array_arg(runs, run_count.saturating_mul(3)), array_arg(readings, run_count), bytes_arg(pool, pool_size)) };
    answered(|| {
        let runs: Vec<Run> = numbers
            .as_chunks::<3>().0.iter()
            .zip(readings)
            .map(|(n, reading)| Run { at: n[0], len: n[1], reading: of_pool(pool, *reading).to_vec(), group: n[2] != 0 })
            .collect();
        let mut answer = KidAnswer::yes();
        answer.text(kid_ruby::build(text, &runs));
        answer
    })
}

/// One paragraph of notation read back. The answer - on a "no" too, as far as the reading got: text 0 is the plain
/// text; then for each run three whole numbers (at, len, group) and one text (its reading, texts 1 and on).
///
/// # Safety
/// markup must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_ruby_parse(markup: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let markup = unsafe { bytes_arg(markup, size) };
    answered(|| {
        let parsed = kid_ruby::parse(markup);
        let mut answer = KidAnswer::of(parsed.error);
        answer.text(parsed.text);
        for run in parsed.runs {
            answer.int(run.at).int(run.len).flag(run.group).text(run.reading);
        }
        answer
    })
}

/// An apply payload split into the paragraphs it names. The answer - on a "no" too, as far as it got: for each line one
/// whole number (its index) and one text (its notation).
///
/// # Safety
/// payload must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_ruby_split(payload: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let payload = unsafe { bytes_arg(payload, size) };
    answered(|| {
        let split = kid_ruby::split_numbered(payload);
        let mut answer = KidAnswer::of(split.error);
        for line in split.lines {
            answer.int(line.index).text(line.markup);
        }
        answer
    })
}
