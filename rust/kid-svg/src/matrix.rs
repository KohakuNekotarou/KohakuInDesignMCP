//! Affine maps and SVG's transform lists.

use std::f64::consts::PI;

use crate::lex::{is_space, join, number};

/// An affine map in SVG's order: x' = a x + c y + e, y' = b x + d y + f.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Matrix {
    pub a: f64,
    pub b: f64,
    pub c: f64,
    pub d: f64,
    pub e: f64,
    pub f: f64,
}

impl Default for Matrix {
    fn default() -> Self {
        Matrix::new(1.0, 0.0, 0.0, 1.0, 0.0, 0.0)
    }
}

impl Matrix {
    pub const fn new(a: f64, b: f64, c: f64, d: f64, e: f64, f: f64) -> Self {
        Matrix { a, b, c, d, e, f }
    }

    /// This map first, then `outer`.
    pub fn then(&self, outer: &Matrix) -> Matrix {
        times(outer, self)
    }

    pub fn apply(&self, x: f64, y: f64) -> (f64, f64) {
        (self.a * x + self.c * y + self.e, self.b * x + self.d * y + self.f)
    }

    /// How much it makes a length larger: the square root of its determinant's size - what a stroke's width is
    /// multiplied by.
    pub fn scale(&self) -> f64 {
        (self.a * self.d - self.b * self.c).abs().sqrt()
    }
}

/// M then N: N's map first, then M's (M x N).
fn times(m: &Matrix, n: &Matrix) -> Matrix {
    Matrix::new(
        m.a * n.a + m.c * n.b,
        m.b * n.a + m.d * n.b,
        m.a * n.c + m.c * n.d,
        m.b * n.c + m.d * n.d,
        m.a * n.e + m.c * n.f + m.e,
        m.b * n.e + m.d * n.f + m.f,
    )
}

/// An SVG transform list - matrix, translate, scale, rotate (with a centre), skewX, skewY, separated by spaces or commas.
/// The reason on a function it does not know, a missing parenthesis or the wrong number of numbers.
pub fn parse_transform(value: &[u8]) -> Result<Matrix, Vec<u8>> {
    let mut total = Matrix::default();
    let end = value.len();
    let mut p = 0;
    loop {
        while p < end && (is_space(value[p]) || value[p] == b',') {
            p += 1;
        }
        if p >= end {
            break;
        }
        let name_start = p;
        while p < end && value[p].is_ascii_alphabetic() {
            p += 1;
        }
        let name = &value[name_start..p];
        while p < end && is_space(value[p]) {
            p += 1;
        }
        if name.is_empty() || p >= end || value[p] != b'(' {
            return Err(join(&[b"the transform \"", value, b"\" has no function at \"", &value[name_start..], b"\""]));
        }
        p += 1;
        let mut args: Vec<f64> = Vec::new();
        loop {
            let before = p;
            match number(value, &mut p) {
                Some(x) => args.push(x),
                None => {
                    p = before;
                    break;
                }
            }
        }
        while p < end && is_space(value[p]) {
            p += 1;
        }
        if p >= end || value[p] != b')' {
            return Err(join(&[b"the transform function ", name, b"( is never closed, or holds something that is no number"]));
        }
        p += 1;
        let count = args.len();
        let m = match (name, count) {
            (b"matrix", 6) => Matrix::new(args[0], args[1], args[2], args[3], args[4], args[5]),
            (b"translate", 1 | 2) => Matrix::new(1.0, 0.0, 0.0, 1.0, args[0], if count == 2 { args[1] } else { 0.0 }),
            (b"scale", 1 | 2) => Matrix::new(args[0], 0.0, 0.0, if count == 2 { args[1] } else { args[0] }, 0.0, 0.0),
            (b"rotate", 1 | 3) => {
                let r = args[0] * PI / 180.0;
                let turn = Matrix::new(r.cos(), r.sin(), -r.sin(), r.cos(), 0.0, 0.0);
                if count == 3 {
                    times(
                        &times(&Matrix::new(1.0, 0.0, 0.0, 1.0, args[1], args[2]), &turn),
                        &Matrix::new(1.0, 0.0, 0.0, 1.0, -args[1], -args[2]),
                    )
                } else {
                    turn
                }
            }
            (b"skewX", 1) => Matrix::new(1.0, 0.0, (args[0] * PI / 180.0).tan(), 1.0, 0.0, 0.0),
            (b"skewY", 1) => Matrix::new(1.0, (args[0] * PI / 180.0).tan(), 0.0, 1.0, 0.0, 0.0),
            _ => {
                return Err(join(&[
                    b"the transform function ",
                    name,
                    b" with ",
                    count.to_string().as_bytes(),
                    b" number(s) is not one SVG has",
                ]));
            }
        };
        total = times(&total, &m); // a list's functions apply right to left: the last one first
    }
    Ok(total)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn near(a: f64, b: f64) -> bool {
        (a - b).abs() <= 1e-9
    }

    fn maps(list: &[u8], from: (f64, f64), to: (f64, f64)) -> bool {
        let (x, y) = parse_transform(list).unwrap().apply(from.0, from.1);
        near(x, to.0) && near(y, to.1)
    }

    #[test]
    fn transforms() {
        assert!(maps(b"translate(10 20) rotate(90)", (1.0, 0.0), (10.0, 21.0)));
        assert!(maps(b"rotate(90 50 50)", (100.0, 50.0), (50.0, 100.0)));
        assert!(maps(b"skewX(45)", (0.0, 10.0), (10.0, 10.0)));
        assert!(maps(b"matrix(1,2,3,4,5,6)", (1.0, 1.0), (9.0, 12.0)));
        assert!(near(parse_transform(b"scale(2)").unwrap().scale(), 2.0));
        let inner = parse_transform(b"translate(5 0)").unwrap();
        let outer = parse_transform(b"scale(2)").unwrap();
        let (x, y) = inner.then(&outer).apply(1.0, 1.0);
        assert!(near(x, 12.0) && near(y, 2.0));
    }

    #[test]
    fn refusals() {
        let why = |list: &[u8]| String::from_utf8(parse_transform(list).unwrap_err()).unwrap();
        assert_eq!(why(b"rotate("), "the transform function rotate( is never closed, or holds something that is no number");
        assert_eq!(why(b"spin(1)"), "the transform function spin with 1 number(s) is not one SVG has");
        assert_eq!(why(b"scale(1) 5"), "the transform \"scale(1) 5\" has no function at \"5\"");
    }
}
