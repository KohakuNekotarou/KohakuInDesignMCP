//! The arithmetic of paths: a curve given as a function followed with Bezier paths, a path measured, cut, walked,
//! rounded, warped, made a line with a width, changed into another, an equation's line traced, a picture repeated - and
//! paths as a number and as text. The C++ the plug-in had until 2026-11-24 (KIDMCPCurveMath), moved line for line: the
//! same knots to the last bit, the same words.
//!
//! The curves, fields and rules a caller gives are functions it is called back through; they answer by writing through
//! their last argument and saying whether there was an answer, as the C++ ones did.

mod bezier;
mod fit;
mod morph;
mod pack;
mod trace;
mod walk;

pub use fit::{Curve, NoFit, fit};
pub use morph::morph;
pub use pack::{hash, pack, unpack};
pub use trace::{Field, fit_traced, trace_lines};
pub use walk::{Mover, Width, part, points_along, round, taper, warp};

use std::f64::consts::PI;

pub(crate) use bezier::{larger, smaller};
use bezier::{beziers, measure, on};

use crate::functions::percent_g;

#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Pt {
    pub x: f64,
    pub y: f64,
}

impl Pt {
    pub const fn new(x: f64, y: f64) -> Self {
        Pt { x, y }
    }
}

/// A path point: the anchor, and the handles the curve arrives by (`into`) and leaves by (`out`). A handle on its anchor
/// is none.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Knot {
    pub into: Pt,
    pub at: Pt,
    pub out: Pt,
    /// The caller's own mark, carried and never read here; -1 on a knot made here.
    pub kind: i32,
}

impl Default for Knot {
    fn default() -> Self {
        Knot { into: Pt::default(), at: Pt::default(), out: Pt::default(), kind: -1 }
    }
}

#[derive(Clone, Debug, Default, PartialEq)]
pub struct Path {
    pub knots: Vec<Knot>,
    pub closed: bool,
}

/// A line of straight pieces. A closed one goes on from its last point to its first.
#[derive(Clone, Debug, Default, PartialEq)]
pub struct Polyline {
    pub points: Vec<Pt>,
    pub closed: bool,
}

/// A place on a path, and the way the path is going there.
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Place {
    pub x: f64,
    pub y: f64,
    /// Degrees, counterclockwise as the eye sees it when y grows downward (a page's way).
    pub angle: f64,
}

/// The box round the curves themselves (not their handles): left, top, right, bottom. None when there is no knot.
pub fn bounds(paths: &[Path]) -> Option<(f64, f64, f64, f64)> {
    let mut found: Option<(f64, f64, f64, f64)> = None;
    let mut take = |p: Pt| {
        let (left, top, right, bottom) = found.unwrap_or((p.x, p.y, p.x, p.y));
        found = Some((smaller(left, p.x), smaller(top, p.y), larger(right, p.x), larger(bottom, p.y)));
    };
    for path in paths {
        if let Some(first) = path.knots.first() {
            take(first.at);
        }
        for z in beziers(path) {
            take(z.p0);
            take(z.p3);
            // Where the curve turns back, across and down: the roots of its velocity, a quadratic in each.
            for (p0, p1, p2, p3) in [(z.p0.x, z.p1.x, z.p2.x, z.p3.x), (z.p0.y, z.p1.y, z.p2.y, z.p3.y)] {
                let (a, b, c) = ((p1 - p0) - 2.0 * (p2 - p1) + (p3 - p2), 2.0 * ((p2 - p1) - (p1 - p0)), p1 - p0);
                let mut roots = [None, None];
                if a.abs() < 1.0e-14 * (b.abs() + c.abs()) || a == 0.0 {
                    if b != 0.0 {
                        roots[0] = Some(-c / b);
                    }
                } else {
                    let disc = b * b - 4.0 * a * c;
                    if disc >= 0.0 {
                        let root = disc.sqrt();
                        let q = -0.5 * (b + if b >= 0.0 { root } else { -root });
                        roots[0] = Some(q / a);
                        if q != 0.0 {
                            roots[1] = Some(c / q);
                        }
                    }
                }
                for r in roots.into_iter().flatten() {
                    if r > 0.0 && r < 1.0 {
                        take(on(&z, r));
                    }
                }
            }
        }
    }
    found
}

/// The length of one path.
pub fn length(path: &Path) -> f64 {
    measure(path).total
}

/// The length of all of `paths`.
pub fn length_of_all(paths: &[Path]) -> f64 {
    let mut total = 0.0;
    for path in paths {
        total += length(path);
    }
    total
}

/// `lines` as paths, added to `out`: every point a corner, with no handle.
pub fn from_polylines(lines: &[Polyline], out: &mut Vec<Path>) {
    for line in lines {
        let knots: Vec<Knot> = line.points.iter().map(|&point| Knot { into: point, at: point, out: point, kind: -1 }).collect();
        if !knots.is_empty() {
            out.push(Path { knots, closed: line.closed });
        }
    }
}

/// `value` as a fold - how many of a picture stand round the middle: a whole number from 1 to 360. Why not, when it is
/// none.
pub fn whole_fold(value: f64) -> Result<i32, Vec<u8>> {
    if !(1.0..=360.0).contains(&value) || value != value.floor() {
        return Err(format!("fold is how many of the picture stand round the middle: a whole number from 1 to 360 (it is {})", percent_g(value, 10)).into_bytes());
    }
    Ok(value as i32)
}

/// A picture with its images, added to `out`: with `mirror`, each path and then its image across the x axis; and `fold`
/// of all that, each turned 360 / fold degrees on from the last about 0, 0 (counterclockwise where y is up). fold 1 and no
/// mirror: the picture as it is. Why not, and nothing added: a fold that is not 1 to 360, or more knots than
/// `most_knots`.
pub fn repeat(paths: &[Path], fold: i32, mirror: bool, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    whole_fold(f64::from(fold))?;
    let mut knots: usize = 0;
    for path in paths {
        knots += path.knots.len();
    }
    let copies = fold as usize * if mirror { 2 } else { 1 };
    if knots.wrapping_mul(copies) > most_knots {
        return Err(format!("the picture and its {} images need more than {most_knots} points: a smaller fold, or a simpler picture", copies - 1).into_bytes());
    }
    let turn = 2.0 * PI / f64::from(fold);
    for k in 0..fold {
        // (A whole number of quarter turns is exact: a square's corner is not a hair off its place.)
        let (mut c, mut s) = ((turn * f64::from(k)).cos(), (turn * f64::from(k)).sin());
        if fold % 4 == 0 && k % (fold / 4) == 0 {
            const COS: [f64; 4] = [1.0, 0.0, -1.0, 0.0];
            const SIN: [f64; 4] = [0.0, 1.0, 0.0, -1.0];
            c = COS[(k / (fold / 4)) as usize];
            s = SIN[(k / (fold / 4)) as usize];
        } else if fold % 2 == 0 && k == fold / 2 {
            c = -1.0;
            s = 0.0;
        }
        for image in 0..if mirror { 2 } else { 1 } {
            for path in paths {
                let mut path = path.clone();
                for knot in &mut path.knots {
                    for point in [&mut knot.into, &mut knot.at, &mut knot.out] {
                        let (x, y) = (point.x, if image == 1 { -point.y } else { point.y });
                        point.x = x * c - y * s;
                        point.y = x * s + y * c;
                    }
                }
                out.push(path);
            }
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn circle(t: f64, p: &mut Pt) -> bool {
        *p = Pt::new(t.cos(), t.sin());
        true
    }

    #[test]
    fn a_circle_is_four_knots_and_closed() {
        let mut out = Vec::new();
        fit(&mut circle, 0.0, 2.0 * PI, 0.001, 100, &mut out).unwrap();
        assert_eq!(out.len(), 1);
        assert!(out[0].closed && out[0].knots.len() >= 4 && out[0].knots.len() <= 12, "{} {}", out[0].closed, out[0].knots.len());
        let (left, top, right, bottom) = bounds(&out).unwrap();
        assert!((left + 1.0).abs() < 1e-2 && (top + 1.0).abs() < 1e-2 && (right - 1.0).abs() < 1e-2 && (bottom - 1.0).abs() < 1e-2);
        assert!((length(&out[0]) - 2.0 * PI).abs() < 1e-2);
        let places = points_along(&out, 4);
        assert!((places[1].x.abs() < 1e-2) && (places[1].y - 1.0).abs() < 1e-2);
        assert_eq!(unpack(&pack(&out)).unwrap(), out);
    }

    #[test]
    fn a_square_has_corners_and_too_few_knots_is_said() {
        let mut square = |t: f64, p: &mut Pt| {
            let side = t.floor().clamp(0.0, 3.0);
            let f = t - side;
            *p = match side as i32 {
                0 => Pt::new(f, 0.0),
                1 => Pt::new(1.0, f),
                2 => Pt::new(1.0 - f, 1.0),
                _ => Pt::new(0.0, 1.0 - f),
            };
            true
        };
        let mut out = Vec::new();
        fit(&mut square, 0.0, 4.0, 0.0, 100, &mut out).unwrap();
        assert_eq!((out.len(), out[0].closed, out[0].knots.len()), (1, true, 4));
        let no = fit(&mut circle, 0.0, 2.0 * PI, 0.0, 2, &mut out).unwrap_err();
        assert!(no.too_many && no.why == b"the curve needs more than 2 points: a shorter range, or a formula that turns less often");
        let no = fit(&mut |_, _| false, 0.0, 1.0, 0.0, 100, &mut out).unwrap_err();
        assert!(!no.too_many && no.why.starts_with(b"the curve has no point anywhere in its range"));
        assert_eq!(fit(&mut circle, 1.0, 1.0, 0.0, 100, &mut out).unwrap_err().why, b"the curve's range goes nowhere");
    }

    #[test]
    fn an_equation_s_line_and_a_picture_repeated() {
        let mut field = |x: f64, y: f64| x * x + y * y - 1.0;
        let mut lines = Vec::new();
        trace_lines(&mut field, -2.0, -2.0, 2.0, 2.0, &mut lines).unwrap();
        assert!(lines.len() == 1 && lines[0].closed);
        let mut paths = Vec::new();
        fit_traced(&mut field, &lines, 0.001, 1000, &mut paths).unwrap();
        assert!(paths.len() == 1 && paths[0].closed && (length(&paths[0]) - 2.0 * PI).abs() < 0.01);
        assert!(trace_lines(&mut |_, _| 1.0, -2.0, -2.0, 2.0, 2.0, &mut lines).unwrap_err().starts_with(b"the equation holds nowhere in the box it was looked for in (x from -2 to 2, y from -2 to 2)"));
        let mut all = Vec::new();
        repeat(&paths, 4, true, 100_000, &mut all).unwrap();
        assert_eq!(all.len(), 8);
        assert_eq!(whole_fold(2.5).unwrap_err(), b"fold is how many of the picture stand round the middle: a whole number from 1 to 360 (it is 2.5)");
        assert_eq!(whole_fold(360.0), Ok(360));
    }
}
