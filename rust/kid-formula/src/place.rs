//! Putting an item somewhere, turned: the matrix app.kesPutEach and app.kesFall give an item - its shape as it was
//! (its home matrix: scale, shear and turn kept), turned about a point of it and that point put somewhere else - and the
//! text an item's label keeps its home in.
//!
//! A spread's frame: y goes down. A turn is counted as rotationAngle counts it - counterclockwise as the page shows it,
//! so 90 degrees takes what pointed right to pointing up the page. A matrix as InDesign holds one:
//! x' = a x + c y + tx, y' = b x + d y + ty.
//!
//! The C++ the plug-in had until 2026-11-24 (KIDMCPPlace), moved line for line - but for how a label's numbers are read,
//! which that C++ left to the C++ library's stream: here a number is a sign, digits with or without a point, and an
//! exponent, and nothing else (the stream also read a number written in sixteens - 0x1p3 - which `pack` never writes).

use std::f64::consts::PI;

use crate::curve::{Path, Pt, larger, smaller};
use crate::functions::percent_g;

#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Matrix {
    pub a: f64,
    pub b: f64,
    pub c: f64,
    pub d: f64,
    pub tx: f64,
    pub ty: f64,
}

impl Default for Matrix {
    fn default() -> Self {
        Matrix { a: 1.0, b: 0.0, c: 0.0, d: 1.0, tx: 0.0, ty: 0.0 }
    }
}

fn apply(m: &Matrix, p: Pt) -> Pt {
    Pt::new(m.a * p.x + m.c * p.y + m.tx, m.b * p.x + m.d * p.y + m.ty)
}

/// The way back: None for a matrix squashed flat.
fn invert(m: &Matrix) -> Option<Matrix> {
    let det = m.a * m.d - m.b * m.c;
    if !det.is_finite() || det.abs() <= 1.0e-12 {
        return None;
    }
    let (a, b, c, d) = (m.d / det, -m.b / det, -m.c / det, m.a / det);
    Some(Matrix { a, b, c, d, tx: -(a * m.tx + c * m.ty), ty: -(b * m.tx + d * m.ty) })
}

#[derive(Clone, Copy)]
struct Box4 {
    left: f64,
    top: f64,
    right: f64,
    bottom: f64,
}

impl Box4 {
    fn empty(&self) -> bool {
        self.right < self.left || self.bottom < self.top
    }

    fn area(&self) -> f64 {
        if self.empty() { 0.0 } else { (self.right - self.left) * (self.bottom - self.top) }
    }
}

/// A path's box: every anchor and handle in it.
fn box_of(path: &Path) -> Box4 {
    let mut found = Box4 { left: 0.0, top: 0.0, right: -1.0, bottom: -1.0 };
    let mut first = true;
    for knot in &path.knots {
        for point in [knot.into, knot.at, knot.out] {
            if first {
                found = Box4 { left: point.x, top: point.y, right: point.x, bottom: point.y };
                first = false;
            }
            found.left = smaller(found.left, point.x);
            found.right = larger(found.right, point.x);
            found.top = smaller(found.top, point.y);
            found.bottom = larger(found.bottom, point.y);
        }
    }
    found
}

/// Is the point inside the outline its anchors draw (even-odd: a ray to the right crosses it an odd number of times)?
fn inside(path: &Path, p: Pt) -> bool {
    let mut within = false;
    let mut j = path.knots.len().wrapping_sub(1);
    for (k, knot) in path.knots.iter().enumerate() {
        let (a, b) = (knot.at, path.knots[j].at);
        if (a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x {
            within = !within;
        }
        j = k;
    }
    within
}

/// `home` turned by `turn` degrees about (home_x, home_y) - a point where home puts the item, its middle - and that
/// point put at (x, y). The item keeps its shape: what home scales, shears and turns stays so, and the turn is added.
pub fn placed(home: &Matrix, home_x: f64, home_y: f64, x: f64, y: f64, turn: f64) -> Matrix {
    // The turn as the page shows it, in a frame whose y goes down: (1, 0) goes to (cos, -sin) - up the page for 90.
    let r = turn * PI / 180.0;
    let (cs, sn) = (r.cos(), r.sin());
    // The rotation R: x' = cs x + sn y, y' = -sn x + cs y. The new matrix takes a point q of the item to
    // R (home(q) - h) + p: its linear part R home, its move R (home's move - h) + p.
    let (mx, my) = (home.tx - home_x, home.ty - home_y);
    Matrix {
        a: cs * home.a + sn * home.b,
        b: -sn * home.a + cs * home.b,
        c: cs * home.c + sn * home.d,
        d: -sn * home.c + cs * home.d,
        tx: cs * mx + sn * my + x,
        ty: -sn * mx + cs * my + y,
    }
}

/// The turn a matrix shows, in degrees as rotationAngle counts them (-180 to 180): where it takes the item's own
/// rightward direction. A matrix that only scales shows none.
pub fn turn_of(m: &Matrix) -> f64 {
    // The item's own rightward direction (1, 0) goes to (a, b); up the page is -y.
    (-m.b).atan2(m.a) * 180.0 / PI
}

/// A matrix as a label keeps it - "1 a b c d tx ty", every number to the last bit.
pub fn pack(m: &Matrix) -> Vec<u8> {
    let mut text = String::from("1");
    for value in [m.a, m.b, m.c, m.d, m.tx, m.ty] {
        text.push(' ');
        text.push_str(&percent_g(value, 17));
    }
    text.into_bytes()
}

fn is_space(byte: u8) -> bool {
    matches!(byte, b' ' | b'\t' | b'\n' | 0x0B | 0x0C | b'\r')
}

/// The next number of a label, from `at` on: space before it passed over, then a sign, digits with or without a point,
/// and an exponent. None when there is none there, or it is too large to hold - or so small that it is held as 0 (as the
/// C++ library's stream refused it).
fn number(text: &[u8], at: &mut usize) -> Option<f64> {
    while text.get(*at).is_some_and(|&byte| is_space(byte)) {
        *at += 1;
    }
    let start = *at;
    let digits = |at: &mut usize| -> bool {
        let from = *at;
        while text.get(*at).is_some_and(u8::is_ascii_digit) {
            *at += 1;
        }
        *at > from
    };
    if matches!(text.get(*at), Some(b'+' | b'-')) {
        *at += 1;
    }
    let mut any = digits(at);
    if text.get(*at) == Some(&b'.') {
        *at += 1;
        any |= digits(at);
    }
    if !any {
        return None;
    }
    let nothing = text[start..*at].iter().all(|byte| !matches!(byte, b'1'..=b'9'));
    if matches!(text.get(*at), Some(b'e' | b'E')) {
        *at += 1;
        if matches!(text.get(*at), Some(b'+' | b'-')) {
            *at += 1;
        }
        if !digits(at) {
            return None;
        }
    }
    let value: f64 = std::str::from_utf8(&text[start..*at]).ok()?.parse().ok()?;
    (value.is_finite() && (value != 0.0 || nothing)).then_some(value)
}

/// What `pack` wrote, read back: None for any other text (nothing, another version, a word, too few or too many
/// numbers).
pub fn unpack(text: &[u8]) -> Option<Matrix> {
    let mut at = 0;
    while text.get(at).is_some_and(|&byte| is_space(byte)) {
        at += 1;
    }
    let version = at;
    while text.get(at).is_some_and(|&byte| !is_space(byte)) {
        at += 1;
    }
    if &text[version..at] != b"1" {
        return None;
    }
    let mut six = [0.0f64; 6];
    for value in &mut six {
        *value = number(text, &mut at)?;
    }
    if text[at..].iter().any(|&byte| !is_space(byte)) {
        return None;
    }
    Some(Matrix { a: six[0], b: six[1], c: six[2], d: six[3], tx: six[4], ty: six[5] })
}

/// An outlined line of text falls apart into its letters: which piece each of an item's paths belongs to - for each
/// path, the number of the path its piece is named by. A path lies within another - its box within the other's and its
/// box's middle inside the other's outline (its anchors) - and is then the outermost such path's: an "o"'s hole is the
/// "o"'s. A path within none is a piece of its own: so is an "i"'s dot, apart from its stem.
pub fn pieces(paths: &[Path]) -> Vec<usize> {
    let boxes: Vec<Box4> = paths.iter().map(box_of).collect();
    let mut out: Vec<usize> = (0..paths.len()).collect();
    for j in 0..paths.len() {
        if boxes[j].empty() {
            continue;
        }
        let middle = Pt::new((boxes[j].left + boxes[j].right) / 2.0, (boxes[j].top + boxes[j].bottom) / 2.0);
        let mut widest = -1.0;
        for i in 0..paths.len() {
            let outer = &boxes[i];
            if i == j
                || outer.empty()
                || outer.area() <= boxes[j].area()
                || boxes[j].left < outer.left
                || boxes[j].right > outer.right
                || boxes[j].top < outer.top
                || boxes[j].bottom > outer.bottom
                || !inside(&paths[i], middle)
            {
                continue;
            }
            if outer.area() > widest {
                // the outermost path it lies within names its piece
                widest = outer.area();
                out[j] = i;
            }
        }
    }
    out
}

/// The paths of one piece - those whose entry in `piece_of` is `piece` - turned by `turn` degrees about (home_x, home_y)
/// and that point put at (x, y): the points given on the pasteboard, the paths in the item's own frame, which
/// `inner_to_pasteboard` puts on the pasteboard. Every anchor and handle moves as the piece does. False, and nothing
/// moved, for a frame squashed flat (it has no way back).
#[allow(clippy::too_many_arguments)]
pub fn move_piece(paths: &mut [Path], piece_of: &[usize], piece: usize, inner_to_pasteboard: &Matrix, home_x: f64, home_y: f64, x: f64, y: f64, turn: f64) -> bool {
    let Some(back) = invert(inner_to_pasteboard) else {
        return false;
    };
    if piece_of.len() != paths.len() {
        return false;
    }
    // The item's own frame -> the pasteboard, the piece turned and put there -> the item's own frame again.
    let there = placed(inner_to_pasteboard, home_x, home_y, x, y, turn);
    for (path, &of) in paths.iter_mut().zip(piece_of) {
        if of != piece {
            continue;
        }
        for knot in &mut path.knots {
            knot.into = apply(&back, apply(&there, knot.into));
            knot.at = apply(&back, apply(&there, knot.at));
            knot.out = apply(&back, apply(&there, knot.out));
        }
    }
    true
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::curve::Knot;

    #[test]
    fn a_matrix_placed_and_kept() {
        let home = Matrix { a: 2.0, tx: 10.0, ty: 20.0, ..Matrix::default() };
        let there = placed(&home, 10.0, 20.0, 100.0, 200.0, 90.0);
        assert!((there.a).abs() < 1e-12 && (there.b + 2.0).abs() < 1e-12 && (there.tx - 100.0).abs() < 1e-9 && (there.ty - 200.0).abs() < 1e-9);
        assert!((turn_of(&there) - 90.0).abs() < 1e-9);
        let m = Matrix { a: 0.1, b: -1.0 / 3.0, c: 1e-300, d: 123456789.125, tx: -0.0, ty: 5e-324 };
        assert_eq!(pack(&Matrix::default()), b"1 1 0 0 1 0 0");
        assert_eq!(pack(&m), b"1 0.10000000000000001 -0.33333333333333331 1e-300 123456789.125 -0 4.9406564584124654e-324");
        assert_eq!(unpack(&pack(&m)), Some(m));
        assert_eq!(unpack(b" 1  1 0\t0 1\n0 .5e1 "), Some(Matrix { ty: 5.0, ..Matrix::default() }));
        for bad in [&b""[..], b"1", b"2 1 0 0 1 0 0", b"1 1 0 0 1 0", b"1 1 0 0 1 0 0 0", b"1 1 0 0 1 0 x", b"1 1 0 0 1 0 1e999", b"1 1 0 0 1 0 nan", b"1 1 0 0 1 0 1e", b"1 1 0 0 1 0 .", b"11 0 0 1 0 0 0"] {
            assert_eq!(unpack(bad), None, "{:?}", String::from_utf8_lossy(bad));
        }
    }

    #[test]
    fn letters_and_their_holes() {
        let ring = |cx: f64, half: f64| Path {
            knots: [(-1.0, -1.0), (1.0, -1.0), (1.0, 1.0), (-1.0, 1.0)].iter().map(|&(x, y)| Pt::new(cx + x * half, y * half)).map(|at| Knot { into: at, at, out: at, kind: -1 }).collect(),
            closed: true,
        };
        let mut paths = vec![ring(0.0, 10.0), ring(0.0, 4.0), ring(30.0, 10.0), ring(0.0, 1.0), Path::default()];
        assert_eq!(pieces(&paths), [0, 0, 2, 0, 4]);
        let piece_of = pieces(&paths);
        assert!(move_piece(&mut paths, &piece_of, 0, &Matrix::default(), 0.0, 0.0, 5.0, 0.0, 0.0));
        assert_eq!((paths[1].knots[0].at, paths[2].knots[0].at), (Pt::new(1.0, -4.0), Pt::new(20.0, -10.0)));
        assert!(!move_piece(&mut paths, &piece_of, 0, &Matrix { a: 0.0, ..Matrix::default() }, 0.0, 0.0, 5.0, 0.0, 0.0));
        assert!(!move_piece(&mut paths, &piece_of[..2], 0, &Matrix::default(), 0.0, 0.0, 5.0, 0.0, 0.0));
    }
}
