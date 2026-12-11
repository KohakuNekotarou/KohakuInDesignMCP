//! The C entry points of the aki of a composed character (`include/kid/kid_aki.h`, rust/kid-aki) - text.kesAki's
//! arithmetic, which the plug-in's KIDMCPAki.cpp asks one composed line at a time.
//!
//! A line's glyphs cross as an array of small structures; the answer comes back in two arrays the caller gives, one
//! number for each glyph, NaN for a side that cannot be told.

use std::ffi::c_int;
use std::panic::{self, AssertUnwindSafe};

use kid_aki::Glyph;

use crate::answer::array_arg;
use crate::{put, quiet_panics};

/// `KidAkiGlyph` of kid_aki.h.
#[repr(C)]
#[derive(Clone, Copy, Debug, Default)]
pub struct KidAkiGlyph {
    selection: f64,
    offset: f64,
    advance: f64,
    em: f64,
    empty_before: f64,
    empty_after: f64,
    ink_from: f64,
    ink_to: f64,
    tsume: f64,
    track: f64,
    kern: f64,
    told: i32,
    metrics: i32,
    roman: i32,
}

impl From<&KidAkiGlyph> for Glyph {
    fn from(g: &KidAkiGlyph) -> Glyph {
        Glyph {
            selection: g.selection,
            offset: g.offset,
            advance: g.advance,
            em: g.em,
            empty_before: g.empty_before,
            empty_after: g.empty_after,
            ink_from: g.ink_from,
            ink_to: g.ink_to,
            tsume: g.tsume,
            track: g.track,
            kern: g.kern,
            told: g.told != 0,
            metrics: g.metrics != 0,
            roman: g.roman != 0,
        }
    }
}

/// The empty part before and after a full-width glyph's body by its mojikumi class, as fractions of the em.
///
/// # Safety
/// before and after must each be null or point to a writable double.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_aki_body(class: i32, before: *mut f64, after: *mut f64) {
    let (b, a) = kid_aki::body_by_class(class);
    // SAFETY: by the contract above.
    unsafe {
        put(before, b);
        put(after, a);
    }
}

/// 1 when the mojikumi class is a Roman one.
#[unsafe(no_mangle)]
pub extern "C" fn kid_aki_is_roman_class(class: i32) -> c_int {
    c_int::from(kid_aki::is_roman_class(class))
}

/// One composed line's glyphs, in order, into each one's two sides: percentages of its em, NaN where a side cannot be
/// told. 1 when written; 0 - nothing written - when a pointer is null with count above 0, or on an internal fault.
///
/// # Safety
/// glyphs must point to count readable structures, and before and after each to count writable doubles (any of them
/// may be null when count is 0).
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_aki_line(glyphs: *const KidAkiGlyph, count: usize, before: *mut f64, after: *mut f64) -> c_int {
    if count > 0 && (glyphs.is_null() || before.is_null() || after.is_null()) {
        return 0;
    }
    // SAFETY: by the contract above.
    let given: Vec<Glyph> = unsafe { array_arg(glyphs, count) }.iter().map(Glyph::from).collect();
    quiet_panics();
    let Ok(sides) = panic::catch_unwind(AssertUnwindSafe(|| kid_aki::line(&given))) else {
        return 0;
    };
    for (i, side) in sides.iter().enumerate() {
        // SAFETY: i < count, and before and after point to count doubles by the contract above.
        unsafe {
            before.add(i).write(side.before.unwrap_or(f64::NAN));
            after.add(i).write(side.after.unwrap_or(f64::NAN));
        }
    }
    1
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_line_through_the_c_entry() {
        let kana = KidAkiGlyph { selection: 20.0, advance: 20.0, em: 20.0, ink_from: 1.0, ink_to: 19.0, told: 1, ..KidAkiGlyph::default() };
        let comma = KidAkiGlyph { empty_after: 0.5, ..kana };
        let lost = KidAkiGlyph { told: 0, ..kana };
        let glyphs = [kana, comma, lost];
        let (mut before, mut after) = ([0.0f64; 3], [0.0f64; 3]);
        // SAFETY: three of each.
        let done = unsafe { kid_aki_line(glyphs.as_ptr(), 3, before.as_mut_ptr(), after.as_mut_ptr()) };
        assert_eq!(done, 1);
        assert_eq!((before[0], after[0]), (0.0, 0.0));
        assert_eq!((before[1], after[1]), (0.0, 50.0));
        assert!(before[2].is_nan() && after[2].is_nan());
        // SAFETY: nothing is read or written.
        assert_eq!(unsafe { kid_aki_line(std::ptr::null(), 2, std::ptr::null_mut(), std::ptr::null_mut()) }, 0);
        assert_eq!(unsafe { kid_aki_line(std::ptr::null(), 0, std::ptr::null_mut(), std::ptr::null_mut()) }, 1);
        let (mut b, mut a) = (0.0, 0.0);
        // SAFETY: two doubles.
        unsafe { kid_aki_body(27, &mut b, &mut a) };
        assert_eq!((b, a), (0.5, 0.0));
        assert_eq!(kid_aki_is_roman_class(18), 1);
    }
}
