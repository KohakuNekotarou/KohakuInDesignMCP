//! Points, one cubic Bezier, and a path as its Beziers.

use std::ops::{Add, Mul, Sub};

use super::{Knot, Path, Pt};

impl Add for Pt {
    type Output = Pt;
    fn add(self, b: Pt) -> Pt {
        Pt::new(self.x + b.x, self.y + b.y)
    }
}

impl Sub for Pt {
    type Output = Pt;
    fn sub(self, b: Pt) -> Pt {
        Pt::new(self.x - b.x, self.y - b.y)
    }
}

impl Mul<f64> for Pt {
    type Output = Pt;
    fn mul(self, k: f64) -> Pt {
        Pt::new(self.x * k, self.y * k)
    }
}

pub(crate) fn dot(a: Pt, b: Pt) -> f64 {
    a.x * b.x + a.y * b.y
}

pub(crate) fn norm(a: Pt) -> f64 {
    (a.x * a.x + a.y * a.y).sqrt()
}

pub(crate) fn dist(a: Pt, b: Pt) -> f64 {
    norm(a - b)
}

/// The larger of two as C++'s std::max gives it: the first, unless it is less than the second.
pub(crate) fn larger(a: f64, b: f64) -> f64 {
    if a < b { b } else { a }
}

/// The smaller of two as C++'s std::min gives it: the first, unless the second is less than it.
pub(crate) fn smaller(a: f64, b: f64) -> f64 {
    if b < a { b } else { a }
}

/// The unit vector of `v`; none when it is too short to have a direction.
pub(crate) fn unit(v: Pt, least: f64) -> Option<Pt> {
    let n = norm(v);
    if !(n > least) {
        return None;
    }
    Some(v * (1.0 / n))
}

/// The angle between two unit vectors, 0 to pi.
pub(crate) fn turn(a: Pt, b: Pt) -> f64 {
    (a.x * b.y - a.y * b.x).abs().atan2(dot(a, b))
}

#[derive(Clone, Copy, Debug, Default)]
pub(crate) struct Bezier {
    pub(crate) p0: Pt,
    pub(crate) p1: Pt,
    pub(crate) p2: Pt,
    pub(crate) p3: Pt,
}

pub(crate) fn on(b: &Bezier, u: f64) -> Pt {
    let v = 1.0 - u;
    let (w0, w1, w2, w3) = (v * v * v, 3.0 * v * v * u, 3.0 * v * u * u, u * u * u);
    Pt::new(w0 * b.p0.x + w1 * b.p1.x + w2 * b.p2.x + w3 * b.p3.x, w0 * b.p0.y + w1 * b.p1.y + w2 * b.p2.y + w3 * b.p3.y)
}

/// The curve's velocity at u (its derivative).
pub(crate) fn going(b: &Bezier, u: f64) -> Pt {
    let v = 1.0 - u;
    let (a, m, c) = (b.p1 - b.p0, b.p2 - b.p1, b.p3 - b.p2);
    (a * (v * v) + m * (2.0 * v * u) + c * (u * u)) * 3.0
}

/// How the curve's velocity is changing at u (its second derivative).
pub(crate) fn turning(b: &Bezier, u: f64) -> Pt {
    let a = b.p2 - b.p1 * 2.0 + b.p0;
    let c = b.p3 - b.p2 * 2.0 + b.p1;
    (a * (1.0 - u) + c * u) * 6.0
}

/// The part of `b` from u0 to u1, as a Bezier of its own (de Casteljau, twice).
pub(crate) fn sub(b: &Bezier, u0: f64, u1: f64) -> Bezier {
    // The left part, up to u1.
    let mut left = *b;
    if u1 < 1.0 {
        let (a, m, c) = (b.p0 + (b.p1 - b.p0) * u1, b.p1 + (b.p2 - b.p1) * u1, b.p2 + (b.p3 - b.p2) * u1);
        let (am, mc) = (a + (m - a) * u1, m + (c - m) * u1);
        left.p1 = a;
        left.p2 = am;
        left.p3 = am + (mc - am) * u1;
    }
    if !(u0 > 0.0) {
        return left;
    }
    // Of that, the right part from u0 / u1.
    let w = if u1 > 0.0 { u0 / u1 } else { 0.0 };
    let (a, m, c) = (left.p0 + (left.p1 - left.p0) * w, left.p1 + (left.p2 - left.p1) * w, left.p2 + (left.p3 - left.p2) * w);
    let (am, mc) = (a + (m - a) * w, m + (c - m) * w);
    Bezier { p0: am + (mc - am) * w, p1: mc, p2: c, p3: left.p3 }
}

/// The length from u0 to u1 by five points of Gauss and Legendre.
#[allow(clippy::excessive_precision)]
fn gauss(b: &Bezier, u0: f64, u1: f64) -> f64 {
    const AT: [f64; 5] = [0.0, -0.5384693101056831, 0.5384693101056831, -0.9061798459386640, 0.9061798459386640];
    const WEIGHT: [f64; 5] = [0.5688888888888889, 0.4786286704993665, 0.4786286704993665, 0.2369268850561891, 0.2369268850561891];
    let (half, mid) = ((u1 - u0) / 2.0, (u0 + u1) / 2.0);
    let mut sum = 0.0;
    for i in 0..5 {
        sum += WEIGHT[i] * norm(going(b, mid + half * AT[i]));
    }
    sum * half
}

fn refined(b: &Bezier, u0: f64, u1: f64, whole: f64, depth: i32) -> f64 {
    let mid = (u0 + u1) / 2.0;
    let (left, right) = (gauss(b, u0, mid), gauss(b, mid, u1));
    if depth >= 16 || (left + right - whole).abs() <= 1.0e-12 * (left + right) {
        return left + right;
    }
    refined(b, u0, mid, left, depth + 1) + refined(b, mid, u1, right, depth + 1)
}

/// The length of `b` from u0 to u1.
pub(crate) fn length_between(b: &Bezier, u0: f64, u1: f64) -> f64 {
    if !(u1 > u0) {
        return 0.0;
    }
    refined(b, u0, u1, gauss(b, u0, u1), 0)
}

/// Where along `b` (0 to 1) the length from its beginning is `length`; `whole` is all of its length.
pub(crate) fn parameter_at(b: &Bezier, length: f64, whole: f64) -> f64 {
    if !(length > 0.0) || !(whole > 0.0) {
        return 0.0;
    }
    if length >= whole {
        return 1.0;
    }
    let (mut low, mut high, mut u) = (0.0, 1.0, length / whole);
    for _ in 0..80 {
        let miss = length_between(b, 0.0, u) - length;
        if miss.abs() <= 1.0e-13 * whole {
            break;
        }
        if miss > 0.0 {
            high = u;
        } else {
            low = u;
        }
        let speed = norm(going(b, u));
        let mut next = if speed > 1.0e-12 * whole { u - miss / speed } else { (low + high) / 2.0 };
        if !(next > low && next < high) {
            next = (low + high) / 2.0;
        }
        if next == u {
            break;
        }
        u = next;
    }
    u
}

/// The curves of a path, in order - a closed path's last one comes back to its first knot.
pub(crate) fn beziers(path: &Path) -> Vec<Bezier> {
    let n = path.knots.len();
    if n < 2 {
        return Vec::new();
    }
    let count = if path.closed { n } else { n - 1 };
    (0..count)
        .map(|i| {
            let (a, b) = (&path.knots[i], &path.knots[(i + 1) % n]);
            Bezier { p0: a.at, p1: a.out, p2: b.into, p3: b.at }
        })
        .collect()
}

/// An open path of the curves in `list`, each beginning where the last one ended. `kinds` (when given) are the marks of
/// the knots: one more than the curves.
pub(crate) fn joined(list: &[Bezier], kinds: Option<&[i32]>) -> Path {
    let mut path = Path::default();
    if list.is_empty() {
        return path;
    }
    path.knots = vec![Knot::default(); list.len() + 1];
    for (i, z) in list.iter().enumerate() {
        path.knots[i].at = z.p0;
        path.knots[i].out = z.p1;
        path.knots[i + 1].into = z.p2;
        path.knots[i + 1].at = z.p3;
    }
    let last = path.knots.len() - 1;
    path.knots[0].into = path.knots[0].at;
    path.knots[last].out = path.knots[last].at;
    if let Some(kinds) = kinds {
        for (knot, kind) in path.knots.iter_mut().zip(kinds) {
            knot.kind = *kind;
        }
    }
    path
}

pub(crate) fn one_knot(at: Pt) -> Path {
    Path { knots: vec![Knot { into: at, at, out: at, kind: -1 }], closed: false }
}

/// A path measured: its curves and how long each is.
#[derive(Default)]
pub(crate) struct Measured {
    pub(crate) curves: Vec<Bezier>,
    pub(crate) lengths: Vec<f64>,
    pub(crate) total: f64,
}

pub(crate) fn measure(path: &Path) -> Measured {
    let curves = beziers(path);
    let lengths: Vec<f64> = curves.iter().map(|z| length_between(z, 0.0, 1.0)).collect();
    let mut total = 0.0;
    for length in &lengths {
        total += length;
    }
    Measured { curves, lengths, total }
}

/// Which curve of `m` the length `at` falls on, and where on it. `end` picks the earlier curve when `at` is where two
/// meet.
pub(crate) fn locate(m: &Measured, at: f64, end: bool) -> (usize, f64) {
    let mut begun = 0.0;
    for i in 0..m.curves.len() {
        let ends = begun + m.lengths[i];
        if (if end { at <= ends } else { at < ends }) || i + 1 == m.curves.len() {
            return (i, parameter_at(&m.curves[i], at - begun, m.lengths[i]));
        }
        begun = ends;
    }
    (0, 0.0)
}

/// The part of `path` from the length `a` to the length `b` (0 <= a <= b <= its whole length): the path itself when that
/// is all of it, an open path otherwise - one knot when a is b.
pub(crate) fn stretch(path: &Path, m: &Measured, a: f64, b: f64) -> Path {
    if path.knots.is_empty() {
        return path.clone();
    }
    if m.curves.is_empty() {
        return one_knot(path.knots[0].at);
    }
    if a <= 0.0 && b >= m.total {
        return path.clone();
    }
    let (ia, ua) = locate(m, a, false);
    if !(b > a) {
        return one_knot(on(&m.curves[ia], ua));
    }
    let (ib, ub) = locate(m, b, true);
    let n = path.knots.len();
    let mut list = Vec::new();
    let mut kinds = Vec::new();
    if ia == ib {
        list.push(sub(&m.curves[ia], ua, ub));
        kinds.extend([-1, -1]);
    } else {
        list.push(sub(&m.curves[ia], ua, 1.0));
        kinds.push(-1);
        for i in ia + 1..ib {
            list.push(m.curves[i]);
            kinds.push(path.knots[i % n].kind);
        }
        list.push(sub(&m.curves[ib], 0.0, ub));
        kinds.push(path.knots[ib % n].kind);
        kinds.push(-1);
    }
    joined(&list, Some(&kinds))
}
