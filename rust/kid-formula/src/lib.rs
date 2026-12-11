//! A formula read and worked out, and the named shapes: the arithmetic behind pageItem.kesPlot and what draws with it.
//! The text is a person's, read inside InDesign: whatever is not understood is refused in words that say what to write
//! instead, and nothing here loops or allocates without a ceiling.
//!
//! It is the C++ the plug-in had until 2026-11-24 (KIDMCPFormula), moved line for line: the same curves to the last bit,
//! the same words.
//!
//! No unsafe code, and no other crate but kid-order (the order std::sort leaves things in).

#![forbid(unsafe_code)]
// A comparison is written as the C++ wrote it - !(a > b) is not (a <= b) when one of the two is no number, and which way
// such a number falls is part of what was moved.
#![allow(clippy::neg_cmp_op_on_partial_ord)]

pub mod curve;
mod functions;
use kid_order as order;
pub mod particles;
pub mod picture;
pub mod grow;
mod program;
mod shapes;
mod special;
mod shapes_table;
pub mod place;
pub mod solid;
mod text;
pub mod turn;

pub use program::Program;
pub use shapes::{Shape, shape_formula, shapes};

/// A value past this, either way, is no point of a curve: tan() on its way to a pole, a division by nearly nothing. The
/// curve breaks there, as it does where a value is not a number at all.
pub const WILD: f64 = 1.0e9;
/// The most curves one formula draws (the values of its stepped ranges, multiplied).
pub const MOST_CURVES: usize = 5000;

#[cfg(test)]
mod tests {
    use super::*;

    fn why(formula: &str) -> String {
        String::from_utf8(Program::new().compile(formula.as_bytes()).unwrap_err()).unwrap()
    }

    #[test]
    fn a_circle_a_rose_and_a_graph() {
        let mut p = Program::new();
        p.compile(b"x = 2cos(t); y = 2sin(t)").unwrap();
        assert_eq!((p.curves(), p.along(), p.polar(), p.equation(), p.deep()), (1, &b"t"[..], false, false, false));
        let (from, to) = p.begin(0).unwrap();
        assert_eq!((from, to), (0.0, 2.0 * std::f64::consts::PI));
        let (mut x, mut y) = (0.0, 0.0);
        assert!(p.at(0.0, &mut x, &mut y) && x == 2.0 && y == 0.0);

        p.compile(b"r = cos(4*theta)").unwrap();
        assert!(p.polar() && p.along() == b"theta");
        p.begin(0).unwrap();
        assert!(p.at(0.0, &mut x, &mut y) && x == 1.0 && y == 0.0);

        p.compile(b"y = x^2; x = -1 .. 3").unwrap();
        assert_eq!(p.begin(0).unwrap(), (-1.0, 3.0));
        assert!(p.at(3.0, &mut x, &mut y) && x == 3.0 && y == 9.0);
        p.compile(b"y = 1/x; x = -1 .. 1").unwrap();
        p.begin(0).unwrap();
        assert!(!p.at(0.0, &mut x, &mut y));
    }

    #[test]
    fn stepped_ranges_and_space() {
        let mut p = Program::new();
        p.compile(b"i = 1 .. 3 step 1; j = 0 .. 1 step 0.5; r = i + j").unwrap();
        assert_eq!(p.curves(), 9);
        let (mut x, mut y, mut z) = (0.0, 0.0, 0.0);
        p.begin(5).unwrap();
        assert!(p.at(0.0, &mut x, &mut y) && x == 3.0);
        p.compile(b"x = cos(t); y = sin(t); z = t").unwrap();
        assert!(p.deep());
        p.begin(0).unwrap();
        assert!(p.at3(1.0, &mut x, &mut y, &mut z) && z == 1.0);
    }

    #[test]
    fn an_equation() {
        let mut p = Program::new();
        p.compile(b"x^2 + y^2 = r^2; r = 2; x = 3 .. -3").unwrap();
        assert!(p.equation());
        assert_eq!(p.begin(0).unwrap(), (0.0, 1.0));
        assert_eq!(p.frame(), [-3.0, 3.0, -10.0, 10.0]);
        assert_eq!(p.residual(2.0, 0.0), 0.0);
        assert_eq!(p.residual(0.0, 0.0), -4.0);
        let (mut x, mut y) = (0.0, 0.0);
        assert!(!p.at(0.0, &mut x, &mut y));
    }

    #[test]
    fn contours_by_a_stepped_range() {
        // (2026-12-02) Level lines: one equation, a stepped range for its level - one curve each.
        let mut p = Program::new();
        p.compile(b"x^2 + y^2 = c; c = 1 .. 4 step 1; x = -3 .. 3").unwrap();
        assert!(p.equation());
        assert_eq!(p.curves(), 4);
        // and the zeta function's modulus on a plane - the level lines of |zeta(x + iy)|
        p.compile(b"hypot(zetare(x, y), zetaim(x, y)) = c; c = 0.5 .. 2 step 0.5; x = -2 .. 3").unwrap();
        assert!(p.equation());
        assert_eq!(p.curves(), 4);
    }

    #[test]
    fn values_from_names_given() {
        let mut p = Program::new();
        p.compile_values(b"size = 10 + 2n; lead = size * 1.5", &[b"n", b"count"]).unwrap();
        p.give(0, 3.0);
        p.work();
        assert_eq!((p.value(b"size"), p.value(b"lead")), (16.0, 24.0));
        assert!(p.gives(b"size") && !p.gives(b"n") && p.uses(b"n") && !p.uses(b"count"));
        assert_eq!(p.names(), vec![&b"size"[..], b"lead"]);
        let why = |formula: &str| String::from_utf8(Program::new().compile_values(formula.as_bytes(), &[b"n", b"count"]).unwrap_err()).unwrap();
        assert_eq!(why("n = 2"), "n is given beforehand and cannot be given another value: another name for this line");
        assert_eq!(why("a = k"), "k has no value where it is used: give it one on a line above (k = 2) - the names that have one beforehand are n and count");
        assert_eq!(why("a = 1 .. 2"), "a range (a = a .. b) has no meaning here: nothing runs along a curve - the values come from n and count");
    }

    #[test]
    fn refusals() {
        assert_eq!(why(""), "the formula is empty: x = cos(t); y = sin(t) draws a circle, r = cos(4*t) a rose");
        assert_eq!(why("x = "), "the formula stops where a value should come");
        assert_eq!(why("x = cos t"), "cos is a function: its value goes in brackets, cos(t)");
        assert_eq!(why("x = min(1)"), "min takes 2 to 8 values, and is given 1");
        assert_eq!(why("x = sin(1, 2)"), "sin takes 1 value, and is given 2");
        assert_eq!(why("x = (1"), "a ( is not closed: ) is missing before the end of the formula");
        assert_eq!(why("sin = 2"), "sin is a function's name and cannot be given a value: another name (sin1, say)");
        assert_eq!(why("x = a + b; y = 1"), "a and b have no value: give each one on a line above (a = 2), or a range to the one that runs along the curve (t = 0 .. 2*pi)");
        assert_eq!(why("x = t; y = t; t = 0 .. 1; t = 2 .. 3"), "t is given a range twice");
        assert_eq!(why("x = t; y = x2; x2 = 1"), "x2 is read above the line that gives it a value: the line of x2 goes higher");
        assert_eq!(why("i = 0 .. 9999 step 1; r = i"), "the stepped ranges make more than 5000 curves");
        assert_eq!(why("i = 0 .. 1 step 0; r = i"), "the stepped range of i (0 .. 1 step 0) never arrives: the step goes nowhere");
        assert_eq!(why(&"-".repeat(300)), "a line begins with a name and = (x = cos(t)): this one begins with '-'");
        assert_eq!(why(&format!("x = {}1", "-".repeat(300))), "the formula's signs go too deep");
        assert_eq!(why(&format!("x = {}", "2^".repeat(300))), "the formula's powers of powers go too deep");
        assert_eq!(why(&format!("x = {}1", "(".repeat(300))), "the formula's brackets go too deep");
        assert!(why("x = cosine(4t); y = 1").contains("cosine(...) is read as cosine times what is in the brackets: cosine is no function - the functions are sin, cos,"));
    }
}
