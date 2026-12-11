//! The C entry points of the arithmetic of paths (`include/kid/kid_curve.h`).
//!
//! Paths cross the boundary as two lists - whole numbers (how many paths; for each its closed mark, how many knots, and
//! every knot's kind) and real numbers (six a knot: the handle it arrives by, the anchor, the handle it leaves by) - both
//! ways: a caller gives them as a `KidPaths`, and an answer holds them in its own two lists. Lines of straight pieces
//! cross the same way with two numbers a point.
//!
//! The curve, field or rule a question works with is the caller's function, called back with the context the caller
//! gave. It must come back: nothing may be thrown through this library (the C++ side catches what its function throws,
//! says "no point" here, and throws it again when the question has come back).

use std::ffi::c_void;

use kid_formula::curve::{self, Knot, Path, Polyline, Pt};

use crate::answer::{KidAnswer, answered, array_arg};
use crate::bytes_arg;

/// `KidPaths` of kid_curve.h: paths, or lines of straight pieces, as the caller holds them.
#[repr(C)]
pub struct KidPaths {
    ints: *const i64,
    int_count: usize,
    reals: *const f64,
    real_count: usize,
}

/// The point at t of the caller's curve, written through x and y: 1 where it has one.
pub type KidCurveAt = Option<unsafe extern "C" fn(context: *mut c_void, t: f64, x: *mut f64, y: *mut f64) -> i32>;
/// The value of the caller's field at (x, y): not a number where it has none.
pub type KidCurveField = Option<unsafe extern "C" fn(context: *mut c_void, x: f64, y: f64) -> f64>;
/// Where the caller's rule moves a place, written through moved_x and moved_y: 1 where it gives a place.
pub type KidCurveMover = Option<unsafe extern "C" fn(context: *mut c_void, x: f64, y: f64, u: f64, path: usize, moved_x: *mut f64, moved_y: *mut f64) -> i32>;
/// How wide the caller's line is at a place, written through width: 1 where it has a width.
pub type KidCurveWidth = Option<unsafe extern "C" fn(context: *mut c_void, u: f64, s: f64, path: usize, width: *mut f64) -> i32>;

pub(crate) const UNREADABLE: &[u8] = b"the paths given to the Rust part could not be read";
const NO_FUNCTION: &[u8] = b"no function was given to the Rust part";

/// The two lists behind a caller's `KidPaths`.
///
/// # Safety
/// given must be null or point to a KidPaths whose two pointers are each null or as long as the count beside them,
/// valid and unchanged during the call.
pub(crate) unsafe fn lists<'a>(given: *const KidPaths) -> (&'a [i64], &'a [f64]) {
    // SAFETY: by the contract above.
    unsafe {
        match given.as_ref() {
            Some(given) => (array_arg(given.ints, given.int_count), array_arg(given.reals, given.real_count)),
            None => (&[], &[]),
        }
    }
}

/// The paths two lists hold; None when the lists end before the paths they announce do.
pub(crate) fn paths_of((ints, reals): (&[i64], &[f64])) -> Option<Vec<Path>> {
    let mut ints = ints.iter().copied();
    let mut reals = reals.as_chunks::<6>().0.iter();
    let count = usize::try_from(ints.next()?).ok()?;
    let mut paths = Vec::new();
    for _ in 0..count {
        let closed = ints.next()? != 0;
        let knots = usize::try_from(ints.next()?).ok()?;
        let mut path = Path { knots: Vec::new(), closed };
        for _ in 0..knots {
            let kind = ints.next()? as i32;
            let six = reals.next()?;
            path.knots.push(Knot { into: Pt::new(six[0], six[1]), at: Pt::new(six[2], six[3]), out: Pt::new(six[4], six[5]), kind });
        }
        paths.push(path);
    }
    Some(paths)
}

/// The lines of straight pieces two lists hold.
fn lines_of((ints, reals): (&[i64], &[f64])) -> Option<Vec<Polyline>> {
    let mut ints = ints.iter().copied();
    let mut reals = reals.as_chunks::<2>().0.iter();
    let count = usize::try_from(ints.next()?).ok()?;
    let mut lines = Vec::new();
    for _ in 0..count {
        let closed = ints.next()? != 0;
        let points = usize::try_from(ints.next()?).ok()?;
        let mut line = Polyline { points: Vec::new(), closed };
        for _ in 0..points {
            let two = reals.next()?;
            line.points.push(Pt::new(two[0], two[1]));
        }
        lines.push(line);
    }
    Some(lines)
}

pub(crate) fn put_paths(answer: &mut KidAnswer, paths: &[Path]) {
    answer.count(paths.len());
    for path in paths {
        answer.flag(path.closed).count(path.knots.len());
        for knot in &path.knots {
            answer.int(knot.kind);
            for value in [knot.into.x, knot.into.y, knot.at.x, knot.at.y, knot.out.x, knot.out.y] {
                answer.real(value);
            }
        }
    }
}

pub(crate) fn put_lines(answer: &mut KidAnswer, lines: &[Polyline]) {
    answer.count(lines.len());
    for line in lines {
        answer.flag(line.closed).count(line.points.len());
        for point in &line.points {
            answer.real(point.x).real(point.y);
        }
    }
}

/// A "yes" or a "no" with its reason, and - either way - the paths that were made.
pub(crate) fn with_paths(outcome: Result<(), Vec<u8>>, made: &[Path]) -> KidAnswer {
    let mut answer = KidAnswer::of(outcome.err());
    put_paths(&mut answer, made);
    answer
}

/// The caller's curve as the fit asks for one.
fn curve_of(at: unsafe extern "C" fn(*mut c_void, f64, *mut f64, *mut f64) -> i32, context: *mut c_void) -> impl FnMut(f64, &mut Pt) -> bool {
    // SAFETY: the caller's function is called as its declaration says, with its own context and two writable numbers.
    move |t, point| unsafe { at(context, t, &mut point.x, &mut point.y) != 0 }
}

/// The caller's field.
fn field_of(field: unsafe extern "C" fn(*mut c_void, f64, f64) -> f64, context: *mut c_void) -> impl FnMut(f64, f64) -> f64 {
    // SAFETY: the caller's function is called as its declaration says, with its own context.
    move |x, y| unsafe { field(context, x, y) }
}

/// Follows the caller's curve with Bezier paths. The answer: yes or why not; whole number 0 is whether the ceiling on the
/// knots is why not, and the paths made follow it (either way).
///
/// # Safety
/// at must be a function that may be called with context until this returns.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_fit(at: KidCurveAt, context: *mut c_void, from: f64, to: f64, tolerance: f64, most_knots: usize) -> *mut KidAnswer {
    answered(|| {
        let Some(at) = at else {
            return KidAnswer::no(NO_FUNCTION);
        };
        let mut made = Vec::new();
        let outcome = curve::fit(&mut curve_of(at, context), from, to, tolerance, most_knots, &mut made);
        let too_many = outcome.as_ref().is_err_and(|no| no.too_many);
        let mut answer = KidAnswer::of(outcome.err().map(|no| no.why));
        answer.flag(too_many);
        put_paths(&mut answer, &made);
        answer
    })
}

/// Looks for the lines where the caller's field is 0 inside a box. The answer: yes or why not, and the lines found.
///
/// # Safety
/// field must be a function that may be called with context until this returns.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_trace_lines(field: KidCurveField, context: *mut c_void, left: f64, bottom: f64, right: f64, top: f64) -> *mut KidAnswer {
    answered(|| {
        let Some(field) = field else {
            return KidAnswer::no(NO_FUNCTION);
        };
        let mut found = Vec::new();
        let outcome = curve::trace_lines(&mut field_of(field, context), left, bottom, right, top, &mut found);
        let mut answer = KidAnswer::of(outcome.err());
        put_lines(&mut answer, &found);
        answer
    })
}

/// Follows traced lines with Bezier paths that stay on the field's 0. The answer: yes or why not, and the paths made.
///
/// # Safety
/// field as for kid_curve_trace_lines; lines as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_fit_traced(field: KidCurveField, context: *mut c_void, lines: *const KidPaths, tolerance: f64, most_knots: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let lines = unsafe { lists(lines) };
    answered(|| {
        let (Some(field), Some(lines)) = (field, lines_of(lines)) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut made = Vec::new();
        let outcome = curve::fit_traced(&mut field_of(field, context), &lines, tolerance, most_knots, &mut made);
        with_paths(outcome, &made)
    })
}

/// Lines of straight pieces as paths. The answer: the paths.
///
/// # Safety
/// lines as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_from_polylines(lines: *const KidPaths) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let lines = unsafe { lists(lines) };
    answered(|| {
        let Some(lines) = lines_of(lines) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut made = Vec::new();
        curve::from_polylines(&lines, &mut made);
        with_paths(Ok(()), &made)
    })
}

/// A value as a fold. The answer: whole number 0 is the fold - or why it is none.
#[unsafe(no_mangle)]
pub extern "C" fn kid_curve_whole_fold(value: f64) -> *mut KidAnswer {
    answered(|| match curve::whole_fold(value) {
        Ok(fold) => {
            let mut answer = KidAnswer::yes();
            answer.int(fold);
            answer
        }
        Err(why) => KidAnswer::no(why),
    })
}

/// A picture with its images. The answer: yes or why not, and the paths made.
///
/// # Safety
/// paths as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_repeat(paths: *const KidPaths, fold: i32, mirror: i32, most_knots: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| {
        let Some(paths) = paths_of(paths) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut made = Vec::new();
        let outcome = curve::repeat(&paths, fold, mirror != 0, most_knots, &mut made);
        with_paths(outcome, &made)
    })
}

/// The box round the curves. The answer: yes with four real numbers (left, top, right, bottom) - no when there is no
/// knot.
///
/// # Safety
/// paths as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_bounds(paths: *const KidPaths) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| match paths_of(paths).as_deref().and_then(curve::bounds) {
        Some((left, top, right, bottom)) => {
            let mut answer = KidAnswer::yes();
            answer.real(left).real(top).real(right).real(bottom);
            answer
        }
        None => KidAnswer::no(&b"there is no knot"[..]),
    })
}

/// The length of each path. The answer: a real number a path.
///
/// # Safety
/// paths as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_lengths(paths: *const KidPaths) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| {
        let Some(paths) = paths_of(paths) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut answer = KidAnswer::yes();
        for path in &paths {
            answer.real(curve::length(path));
        }
        answer
    })
}

/// The part of paths between two fractions of their length. The answer: the paths of the part.
///
/// # Safety
/// whole as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_part(whole: *const KidPaths, from: f64, to: f64, together: i32) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let whole = unsafe { lists(whole) };
    answered(|| {
        let Some(whole) = paths_of(whole) else {
            return KidAnswer::no(UNREADABLE);
        };
        with_paths(Ok(()), &curve::part(&whole, from, to, together != 0))
    })
}

/// Places spaced evenly by length along paths. The answer: three real numbers a place (x, y, the angle).
///
/// # Safety
/// paths as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_points_along(paths: *const KidPaths, count: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| {
        let Some(paths) = paths_of(paths) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut answer = KidAnswer::yes();
        for place in curve::points_along(&paths, count) {
            answer.real(place.x).real(place.y).real(place.angle);
        }
        answer
    })
}

/// Paths rounded. The answer: yes or why not, and the paths made.
///
/// # Safety
/// paths as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_round(paths: *const KidPaths, radius: f64, tolerance: f64, most_knots: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| {
        let Some(paths) = paths_of(paths) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut made = Vec::new();
        let outcome = curve::round(&paths, radius, tolerance, most_knots, &mut made);
        with_paths(outcome, &made)
    })
}

/// Paths moved place by place by the caller's rule. The answer: yes or why not, and the paths made.
///
/// # Safety
/// paths as `lists` asks; mover must be a function that may be called with context until this returns.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_warp(paths: *const KidPaths, mover: KidCurveMover, context: *mut c_void, tolerance: f64, most_knots: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| {
        let (Some(mover), Some(paths)) = (mover, paths_of(paths)) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut made = Vec::new();
        // SAFETY: the caller's function is called as its declaration says, with its own context and two writable numbers.
        let mut rule = |x: f64, y: f64, u: f64, path: usize, moved: &mut Pt| unsafe { mover(context, x, y, u, path, &mut moved.x, &mut moved.y) != 0 };
        let outcome = curve::warp(&paths, &mut rule, tolerance, most_knots, &mut made);
        with_paths(outcome, &made)
    })
}

/// The outline of a line as wide at each place as the caller's rule says. The answer: yes or why not, and the paths
/// made.
///
/// # Safety
/// paths as `lists` asks; width must be a function that may be called with context until this returns.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_taper(paths: *const KidPaths, width: KidCurveWidth, context: *mut c_void, tolerance: f64, most_knots: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| {
        let (Some(width), Some(paths)) = (width, paths_of(paths)) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut made = Vec::new();
        // SAFETY: the caller's function is called as its declaration says, with its own context and a writable number.
        let mut rule = |u: f64, s: f64, path: usize, wide: &mut f64| unsafe { width(context, u, s, path, wide) != 0 };
        let outcome = curve::taper(&paths, &mut rule, tolerance, most_knots, &mut made);
        with_paths(outcome, &made)
    })
}

/// The shape some of the way from one to another. The answer: yes or why not, and the paths made.
///
/// # Safety
/// first and second as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_morph(first: *const KidPaths, second: *const KidPaths, amount: f64, most_knots: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (first, second) = unsafe { (lists(first), lists(second)) };
    answered(|| {
        let (Some(first), Some(second)) = (paths_of(first), paths_of(second)) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut made = Vec::new();
        let outcome = curve::morph(&first, &second, amount, most_knots, &mut made);
        with_paths(outcome, &made)
    })
}

/// A number that changes when any knot does. The answer: whole number 0 holds its 64 bits.
///
/// # Safety
/// paths as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_hash(paths: *const KidPaths) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| {
        let Some(paths) = paths_of(paths) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut answer = KidAnswer::yes();
        answer.int(curve::hash(&paths).cast_signed());
        answer
    })
}

/// Paths as text that kid_curve_unpack reads back to the last bit. The answer: text 0.
///
/// # Safety
/// paths as `lists` asks.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_pack(paths: *const KidPaths) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| {
        let Some(paths) = paths_of(paths) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut answer = KidAnswer::yes();
        answer.text(curve::pack(&paths));
        answer
    })
}

/// What kid_curve_pack wrote, read back. The answer: yes with the paths - no when the text is none of pack's.
///
/// # Safety
/// text must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_curve_unpack(text: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let text = unsafe { bytes_arg(text, size) };
    answered(|| match curve::unpack(text) {
        Some(paths) => with_paths(Ok(()), &paths),
        None => KidAnswer::no(&b"the text is none that holds paths"[..]),
    })
}
