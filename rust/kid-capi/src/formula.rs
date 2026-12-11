//! The C entry points of the formula reader (`include/kid/kid_formula.h`).
//!
//! A program is held by the caller: made, copied and given back here, and asked point by point. The questions asked once
//! for a formula answer with kid.h's answer; the ones asked for every point of a curve answer straight, through the
//! pointers given - and a fault inside one of those is "no point", never a panic that leaves this library.

use std::panic::{self, AssertUnwindSafe};

use kid_formula::Program;

use crate::answer::{KidAnswer, KidSpan, answered, array_arg, of_pool};
use crate::{bytes_arg, put, quiet_panics};

/// `KidFormula` of kid_formula.h: one formula, read once and worked out as often as asked.
pub struct KidFormula(Program);

/// What `work` gives; `otherwise` when it faults.
fn guarded<T>(otherwise: T, work: impl FnOnce() -> T) -> T {
    quiet_panics();
    panic::catch_unwind(AssertUnwindSafe(work)).unwrap_or(otherwise)
}

/// The program behind a caller's pointer.
///
/// # Safety
/// program must be null or a program this module made and has not been given back, used by no other call meanwhile.
unsafe fn program_arg<'a>(program: *mut KidFormula) -> Option<&'a mut Program> {
    // SAFETY: by the contract above, program is null or points to a live KidFormula nothing else is using.
    unsafe { program.as_mut() }.map(|held| &mut held.0)
}

/// A program that has read nothing yet.
#[unsafe(no_mangle)]
pub extern "C" fn kid_formula_new() -> *mut KidFormula {
    guarded(std::ptr::null_mut(), || Box::into_raw(Box::new(KidFormula(Program::new()))))
}

/// A program like `program`, to be given back on its own (null: one that has read nothing).
///
/// # Safety
/// program as for kid_formula_free.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_clone(program: *const KidFormula) -> *mut KidFormula {
    // SAFETY: by the contract, program is null or points to a live KidFormula.
    let held = unsafe { program.as_ref() };
    guarded(std::ptr::null_mut(), || Box::into_raw(Box::new(KidFormula(held.map_or_else(Program::new, |held| held.0.clone())))))
}

/// Gives a program back (null is fine).
///
/// # Safety
/// program must be null or a program this module made and has not been given back.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_free(program: *mut KidFormula) {
    if !program.is_null() {
        // SAFETY: by the contract above, program came from Box::into_raw here and is given back once.
        drop(unsafe { Box::from_raw(program) });
    }
}

/// What a program says of itself after a reading, whether it read or not: three whole numbers (how many curves; deep;
/// 1 polar, 2 an equation, 0 neither) and one text (the name that runs along the curve).
fn state(answer: &mut KidAnswer, program: &Program) {
    answer.count(program.curves()).flag(program.deep()).int(if program.polar() { 1 } else if program.equation() { 2 } else { 0 }).text(program.along());
}

/// Reads a formula. The answer: yes, or why not - and, either way, the program's state (see `state`).
///
/// # Safety
/// program as for kid_formula_at; utf8 must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_compile(program: *mut KidFormula, utf8: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (program, utf8) = unsafe { (program_arg(program), bytes_arg(utf8, size)) };
    answered(|| {
        let Some(program) = program else {
            return KidAnswer::no(&b"no program was given"[..]);
        };
        let mut answer = KidAnswer::of(program.compile(utf8).err());
        state(&mut answer, program);
        answer
    })
}

/// Reads a formula as lines worked out from names given beforehand; the names are spans of `pool`. The answer as
/// kid_formula_compile's.
///
/// # Safety
/// program as for kid_formula_at; utf8 must be null or point to size readable bytes; given to given_count spans; pool
/// to pool_size bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_compile_values(
    program: *mut KidFormula,
    utf8: *const u8,
    size: usize,
    given: *const KidSpan,
    given_count: usize,
    pool: *const u8,
    pool_size: usize,
) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (program, utf8, given, pool) = unsafe { (program_arg(program), bytes_arg(utf8, size), array_arg(given, given_count), bytes_arg(pool, pool_size)) };
    answered(|| {
        let Some(program) = program else {
            return KidAnswer::no(&b"no program was given"[..]);
        };
        let given: Vec<&[u8]> = given.iter().map(|span| of_pool(pool, *span)).collect();
        let mut answer = KidAnswer::of(program.compile_values(utf8, &given).err());
        state(&mut answer, program);
        answer
    })
}

/// Makes curve `n` the one kid_formula_at walks. The answer: two real numbers (from, to) - or why not.
///
/// # Safety
/// program as for kid_formula_at.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_begin(program: *mut KidFormula, n: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let program = unsafe { program_arg(program) };
    answered(|| match program.map(|program| program.begin(n)) {
        Some(Ok((from, to))) => {
            let mut answer = KidAnswer::yes();
            answer.real(from).real(to);
            answer
        }
        Some(Err(why)) => KidAnswer::no(why),
        None => KidAnswer::no(&b"no program was given"[..]),
    })
}

/// The point at `t` of the curve kid_formula_begin chose, written to x and y where it has one (and where it has none
/// because a value is past what a curve holds). 1 where the curve has a point.
///
/// # Safety
/// program must be null or a program this module made and has not been given back, used by no other call meanwhile; x
/// and y must each point to a writable number.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_at(program: *mut KidFormula, t: f64, x: *mut f64, y: *mut f64) -> i32 {
    // SAFETY: passed on from the caller's contract.
    let (program, x, y) = unsafe { (program_arg(program), x.as_mut(), y.as_mut()) };
    let (Some(program), Some(x), Some(y)) = (program, x, y) else {
        return 0;
    };
    guarded(0, || i32::from(program.at(t, x, y)))
}

/// The same in space: z too.
///
/// # Safety
/// As kid_formula_at; z must point to a writable number.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_at3(program: *mut KidFormula, t: f64, x: *mut f64, y: *mut f64, z: *mut f64) -> i32 {
    // SAFETY: passed on from the caller's contract.
    let (program, x, y, z) = unsafe { (program_arg(program), x.as_mut(), y.as_mut(), z.as_mut()) };
    let (Some(program), Some(x), Some(y), Some(z)) = (program, x, y, z) else {
        return 0;
    };
    guarded(0, || i32::from(program.at3(t, x, y, z)))
}

/// The box an equation is looked for in: left, right, bottom, top.
///
/// # Safety
/// program as for kid_formula_at; out must be null or point to four writable numbers.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_frame(program: *mut KidFormula, out: *mut [f64; 4]) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        let frame = program_arg(program).map_or([-10.0, 10.0, -10.0, 10.0], |program| program.frame());
        put(out, frame);
    }
}

/// An equation's left side minus its right at (x, y); not a number where it has no value.
///
/// # Safety
/// program as for kid_formula_at.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_residual(program: *mut KidFormula, x: f64, y: f64) -> f64 {
    // SAFETY: passed on from the caller's contract.
    let program = unsafe { program_arg(program) };
    program.map_or(f64::NAN, |program| guarded(f64::NAN, || program.residual(x, y)))
}

/// The value of the nth name given beforehand, for the next kid_formula_work.
///
/// # Safety
/// program as for kid_formula_at.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_give(program: *mut KidFormula, n: usize, value: f64) {
    // SAFETY: passed on from the caller's contract.
    if let Some(program) = unsafe { program_arg(program) } {
        guarded((), || program.give(n, value));
    }
}

/// Every line worked out, from the top.
///
/// # Safety
/// program as for kid_formula_at.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_work(program: *mut KidFormula) {
    // SAFETY: passed on from the caller's contract.
    if let Some(program) = unsafe { program_arg(program) } {
        guarded((), || program.work());
    }
}

/// Whether a line gives `name` a value.
///
/// # Safety
/// program as for kid_formula_at; name must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_gives(program: *mut KidFormula, name: *const u8, size: usize) -> i32 {
    // SAFETY: passed on from the caller's contract.
    let (program, name) = unsafe { (program_arg(program), bytes_arg(name, size)) };
    program.map_or(0, |program| guarded(0, || i32::from(program.gives(name))))
}

/// Whether any line reads `name`.
///
/// # Safety
/// As kid_formula_gives.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_uses(program: *mut KidFormula, name: *const u8, size: usize) -> i32 {
    // SAFETY: passed on from the caller's contract.
    let (program, name) = unsafe { (program_arg(program), bytes_arg(name, size)) };
    program.map_or(0, |program| guarded(0, || i32::from(program.uses(name))))
}

/// The value of `name`; not a number when it has none.
///
/// # Safety
/// As kid_formula_gives.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_value(program: *mut KidFormula, name: *const u8, size: usize) -> f64 {
    // SAFETY: passed on from the caller's contract.
    let (program, name) = unsafe { (program_arg(program), bytes_arg(name, size)) };
    program.map_or(f64::NAN, |program| guarded(f64::NAN, || program.value(name)))
}

/// The names the lines give values to, each once, in the order they are first given. The answer: the names, as texts.
///
/// # Safety
/// program as for kid_formula_at.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_names(program: *mut KidFormula) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let program = unsafe { program_arg(program) };
    answered(|| {
        let mut answer = KidAnswer::yes();
        if let Some(program) = program {
            for name in program.names() {
                answer.text(name);
            }
        }
        answer
    })
}

/// Every named shape, in the order a list shows them. The answer: four texts a shape (its name, its values, its body,
/// what it is).
#[unsafe(no_mangle)]
pub extern "C" fn kid_formula_shapes() -> *mut KidAnswer {
    answered(|| {
        let mut answer = KidAnswer::yes();
        for shape in kid_formula::shapes() {
            answer.text(shape.name).text(shape.values).text(shape.body).text(shape.what);
        }
        answer
    })
}

/// The formula of a named shape with the values given. The answer: text 0 is the formula - or why not.
///
/// # Safety
/// name and values must each be null or point to as many readable bytes as the size beside it says.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_formula_shape(name: *const u8, name_size: usize, values: *const u8, values_size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (name, values) = unsafe { (bytes_arg(name, name_size), bytes_arg(values, values_size)) };
    answered(|| match kid_formula::shape_formula(name, values) {
        Ok(formula) => {
            let mut answer = KidAnswer::yes();
            answer.text(formula);
            answer
        }
        Err(why) => KidAnswer::no(why),
    })
}
