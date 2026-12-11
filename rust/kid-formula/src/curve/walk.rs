//! A path walked by its length: a part of it, places along it, and what is made of the places - a path rounded, a line
//! that is wide along it.

use std::f64::consts::PI;

use super::bezier::{Measured, going, larger, locate, measure, norm, on, one_knot, smaller, stretch};
use super::fit::{NoFit, fit};
use super::{Path, Place, Pt, length};

/// A real number as C++ makes a long long of it on this processor: past what one holds (and what is not a number), the
/// lowest there is.
fn as_long(v: f64) -> i64 {
    if (-9.223_372_036_854_776e18..9.223_372_036_854_776e18).contains(&v) { v as i64 } else { i64::MIN }
}

/// The part of `whole` between the fractions `from` and `to` of its length.
/// - Several paths are one line drawn path after path - or, with `together`, each path gives its own part.
/// - 0 to 1 gives `whole` back as it is. Fractions are held to 0..1, and given the wrong way round they are turned - but
///   one closed path goes round: 0.9 to 1.1 is the part across where it begins.
/// - A part of no length is one knot where the pen stands.
pub fn part(whole: &[Path], from: f64, to: f64, together: bool) -> Vec<Path> {
    let mut out: Vec<Path> = Vec::new();
    if whole.is_empty() {
        return out;
    }
    let (mut from, mut to) = (from, to);
    if !from.is_finite() || !to.is_finite() {
        from = 0.0;
        to = 1.0;
    }
    if to < from {
        std::mem::swap(&mut from, &mut to);
    }

    let measured: Vec<Measured> = whole.iter().map(measure).collect();
    let mut total = 0.0;
    for m in &measured {
        total += m.total;
    }

    if whole.len() == 1 && whole[0].closed && measured[0].total > 0.0 {
        // One closed path goes round.
        let span = to - from;
        if span >= 1.0 - 1.0e-12 {
            return whole.to_vec();
        }
        let length = measured[0].total;
        let first = from - from.floor();
        let last = first + span;
        if last <= 1.0 {
            let mut piece = stretch(&whole[0], &measured[0], first * length, last * length);
            piece.closed = if first <= 0.0 && last >= 1.0 { whole[0].closed } else { false };
            out.push(piece);
            return out;
        }
        // Across where it begins: up to the end, then on from the beginning, the knot between them the path's first.
        let mut a = stretch(&whole[0], &measured[0], first * length, length);
        a.closed = false;
        let rest = (last - 1.0) * length;
        if rest > 0.0 && !a.knots.is_empty() {
            let b = stretch(&whole[0], &measured[0], 0.0, rest);
            if b.knots.len() >= 2 {
                let last_knot = a.knots.len() - 1;
                a.knots[last_knot].out = b.knots[0].out;
                a.knots[last_knot].kind = whole[0].knots[0].kind;
                a.knots.extend_from_slice(&b.knots[1..]);
            }
        }
        out.push(a);
        return out;
    }

    from = larger(0.0, smaller(1.0, from));
    to = larger(0.0, smaller(1.0, to));
    if from <= 0.0 && to >= 1.0 {
        return whole.to_vec();
    }
    if together {
        for (path, m) in whole.iter().zip(&measured) {
            let mut piece = stretch(path, m, from * m.total, to * m.total);
            if !(from <= 0.0 && to >= 1.0) {
                piece.closed = false;
            }
            out.push(piece);
        }
        return out;
    }
    let (first, last) = (from * total, to * total);
    let mut begun = 0.0;
    for (path, m) in whole.iter().zip(&measured) {
        let length = m.total;
        let a = larger(first, begun) - begun;
        let b = smaller(last, begun + length) - begun;
        if b > a {
            let all = a <= 0.0 && b >= length;
            let mut piece = stretch(path, m, a, b);
            if !all {
                piece.closed = false;
            }
            out.push(piece);
        }
        begun += length;
    }
    if out.is_empty() {
        // A part of no length: one knot where the pen stands.
        begun = 0.0;
        for (i, (path, m)) in whole.iter().zip(&measured).enumerate() {
            let length = m.total;
            if first <= begun + length || i + 1 == whole.len() {
                let at = larger(0.0, smaller(length, first - begun));
                let mut dot = stretch(path, m, at, at);
                dot.closed = false;
                if dot.knots.len() > 1 {
                    dot = one_knot(dot.knots[0].at);
                }
                out.push(dot);
                break;
            }
            begun += length;
        }
    }
    out
}

/// `count` places spaced evenly by length along `paths` (one line, path after path): the first at the beginning and the
/// last at the end - or, on one closed path, `count` places round it, the first where it begins.
pub fn points_along(paths: &[Path], count: usize) -> Vec<Place> {
    let mut out: Vec<Place> = Vec::new();
    if count == 0 || paths.is_empty() {
        return out;
    }
    let measured: Vec<Measured> = paths.iter().map(measure).collect();
    let mut total = 0.0;
    for m in &measured {
        total += m.total;
    }
    let round = paths.len() == 1 && paths[0].closed;
    out.reserve(count);
    for k in 0..count {
        let at = if round {
            total * k as f64 / count as f64
        } else if count == 1 {
            0.0
        } else {
            total * k as f64 / (count - 1) as f64
        };
        // The path it falls on.
        let mut begun = 0.0;
        let mut which = paths.len() - 1;
        for (i, m) in measured.iter().enumerate() {
            if at <= begun + m.total && !m.curves.is_empty() {
                which = i;
                break;
            }
            begun += m.total;
        }
        let mut place = Place { x: 0.0, y: 0.0, angle: 0.0 };
        let m = &measured[which];
        if m.curves.is_empty() {
            if let Some(knot) = paths[which].knots.first() {
                place.x = knot.at.x;
                place.y = knot.at.y;
            }
            out.push(place);
            continue;
        }
        let (curve, u) = locate(m, larger(0.0, smaller(m.total, at - begun)), false);
        let z = &m.curves[curve];
        let p = on(z, u);
        let mut way = going(z, u);
        if !(norm(way) > 1.0e-9 * (m.lengths[curve] + 1.0e-300)) {
            // It stands still here (a handle on its anchor): the way it goes just beside.
            let (a, b) = (larger(0.0, u - 1.0e-3), smaller(1.0, u + 1.0e-3));
            way = on(z, b) - on(z, a);
        }
        place.x = p.x;
        place.y = p.y;
        place.angle = if norm(way) > 0.0 { (-way.y).atan2(way.x) * 180.0 / PI } else { 0.0 };
        out.push(place);
    }
    out
}

/// What a fit of one path among several came to: its own words, unless the ceiling was why - then `ceiling`.
fn among(fitted: Result<(), NoFit>, short: bool, ceiling: impl FnOnce() -> Vec<u8>) -> Result<(), Vec<u8>> {
    match fitted {
        Ok(()) if !short => Ok(()),
        Err(no) if !short && !no.too_many => Err(no.why),
        // (A fit's own words name what was left of the ceiling for this path, and a formula.)
        _ => Err(ceiling()),
    }
}

/// Rounds every path of `paths`, adding the rounded ones to `out`: the two-dimensional kin of smoothing a mesh of
/// polygons. Each path is walked by its length in steps much smaller than `radius`, and every place moved to the weighted
/// middle of the places within reach of it along the path (a Gaussian) - so a corner melts into a curve of about `radius`,
/// the end of a thin stroke draws in and rounds, and what is straight or bends gently stays where it is. Then fitted
/// again. A closed path stays closed; an open path keeps its two ends. A radius of 0, or a path of no length, gives the
/// path back. Why not, when the rounded paths need more knots than `most_knots` - `out` is then as it was.
pub fn round(paths: &[Path], radius: f64, tolerance: f64, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    let before = out.len();
    let mut made: usize = 0;
    for path in paths {
        let long = length(path);
        if path.knots.len() < 2 || !(long > 0.0) || !(radius > 0.0) {
            out.push(path.clone());
            made += path.knots.len();
            continue;
        }
        // A Gaussian of this width leaves a right-angled corner a curve of about `radius` (its radius of curvature there
        // is 1.77 widths). Steps a sixteenth of the radius: the walked line turns little at each, and is fitted as a
        // curve.
        let sigma = radius * 0.565;
        let count = ((long / smaller(radius / 16.0, long / 512.0)).ceil() as usize).clamp(64, 40000);
        let step = long / if path.closed { count as f64 } else { (count - 1) as f64 };
        let walked = points_along(std::slice::from_ref(path), count);
        if walked.len() != count {
            out.push(path.clone());
            made += path.knots.len();
            continue;
        }
        let n = count as i64;
        let reach = as_long((3.0 * sigma / step).ceil()).min(n - 1).max(1);
        let mut weights = vec![0.0f64; reach as usize + 1];
        let mut total = 0.0;
        for k in 0..=reach {
            let at = k as f64 * step / sigma;
            weights[k as usize] = (-0.5 * at * at).exp();
            total += if k == 0 { weights[0] } else { 2.0 * weights[k as usize] };
        }
        let mut rounded = vec![Pt::default(); count];
        for i in 0..n {
            let (mut x, mut y) = (0.0, 0.0);
            for k in -reach..=reach {
                let j = i + k;
                let (qx, qy) = if path.closed {
                    let q = &walked[(((j % n) + n) % n) as usize];
                    (q.x, q.y)
                } else if j < 0 {
                    // Past an open path's end: the path turned about its end, so the end stays where it is and goes the
                    // way it went.
                    let q = &walked[(-j).min(n - 1) as usize];
                    (2.0 * walked[0].x - q.x, 2.0 * walked[0].y - q.y)
                } else if j >= n {
                    let q = &walked[(2 * (n - 1) - j).max(0) as usize];
                    (2.0 * walked[count - 1].x - q.x, 2.0 * walked[count - 1].y - q.y)
                } else {
                    (walked[j as usize].x, walked[j as usize].y)
                };
                let w = weights[k.unsigned_abs() as usize];
                x += w * qx;
                y += w * qy;
            }
            rounded[i as usize] = Pt::new(x / total, y / total);
        }
        let closed = path.closed;
        let mut curve = |s: f64, point: &mut Pt| -> bool {
            let size = rounded.len();
            let f = s * if closed { size as f64 } else { (size - 1) as f64 };
            let mut i = f.floor() as usize;
            let mut t = f - i as f64;
            if !closed && i >= size - 1 {
                i = size - 2;
                t = 1.0;
            }
            let (a, b) = (rounded[i % size], rounded[(i + 1) % size]);
            *point = Pt::new(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
            true
        };
        let had = out.len();
        let short = made >= most_knots;
        let fitted = if short { Ok(()) } else { fit(&mut curve, 0.0, 1.0, tolerance, most_knots - made, out) };
        if let Err(why) = among(fitted, short, || format!("the rounded paths need more than {most_knots} points").into_bytes()) {
            out.truncate(before);
            return Err(why);
        }
        for path in &out[had..] {
            made += path.knots.len();
        }
    }
    Ok(())
}

/// How wide a line is at a place of a path: u how far along its path the place is (0 to 1), s the length up to it, path
/// the number of its path; the width is written through the last argument - false where the rule gives no width.
pub type Width<'a> = dyn FnMut(f64, f64, usize, &mut f64) -> bool + 'a;

/// The outline of a line that follows every path of `paths` and is as wide at each place as `width` says, added to `out`:
/// one closed path for each path that has a length: one side of the line from the path's beginning to its end, across
/// the end, and the other side back (a width of 0 or less is a point). A closed path is followed from its beginning round
/// to its beginning. Why not, when the rule gives no width somewhere, no path has a length, or the outlines need more
/// knots than `most_knots` - `out` is then as it was.
pub fn taper(paths: &[Path], width: &mut Width, tolerance: f64, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    let before = out.len();
    let mut made: usize = 0;
    for (p, path) in paths.iter().enumerate() {
        let long = length(path);
        if path.knots.len() < 2 || !(long > 0.0) {
            continue; // a place has no line to be wide along
        }
        // Steps of a quarter of a point, 2048 of them at the least - warp's walk.
        let count = ((long / 0.25).ceil() as usize).clamp(2048, 40000);
        let mut walked = points_along(std::slice::from_ref(path), count);
        if path.closed && !walked.is_empty() {
            walked.push(walked[0]); // round to where it began
        }
        let size = walked.len();
        if size < 2 {
            continue;
        }
        // One side out, the other side back, and home: the way the path goes is (cos, -sin) where y grows downward, and
        // across it (-sin, -cos).
        let mut outline = vec![Pt::default(); size * 2 + 1];
        for i in 0..size {
            let u = i as f64 / (size - 1) as f64;
            let mut wide = 0.0;
            if !width(u, u * long, p, &mut wide) || !wide.is_finite() || wide.abs() > 1.0e6 {
                out.truncate(before);
                return Err(b"the formula's width is not a number at a place of the path - or is more than a million points".to_vec());
            }
            let half = larger(0.0, wide) / 2.0;
            let radians = walked[i].angle * PI / 180.0;
            let (nx, ny) = (-radians.sin(), -radians.cos());
            outline[i] = Pt::new(walked[i].x + nx * half, walked[i].y + ny * half);
            outline[size * 2 - 1 - i] = Pt::new(walked[i].x - nx * half, walked[i].y - ny * half);
        }
        outline[size * 2] = outline[0];
        // Followed at one pace - by its length, not by its points: the line's end is one long step among steps of a
        // quarter of a point, and a fit tells a corner by how the curve turns as it goes.
        let mut up_to = vec![0.0f64; outline.len()];
        for i in 1..outline.len() {
            up_to[i] = up_to[i - 1] + (outline[i].x - outline[i - 1].x).hypot(outline[i].y - outline[i - 1].y);
        }
        let around = up_to[up_to.len() - 1];
        let mut curve = |s: f64, point: &mut Pt| -> bool {
            let at = larger(0.0, smaller(1.0, s)) * around;
            // the first place past `at`
            let i = up_to.partition_point(|&reached| !(at < reached)).min(up_to.len() - 1).max(1);
            let span = up_to[i] - up_to[i - 1];
            let part = if span > 0.0 { (at - up_to[i - 1]) / span } else { 0.0 };
            let (a, b) = (outline[i - 1], outline[i]);
            *point = Pt::new(a.x + (b.x - a.x) * part, a.y + (b.y - a.y) * part);
            true
        };
        let had = out.len();
        let short = made >= most_knots;
        let fitted = if short { Ok(()) } else { fit(&mut curve, 0.0, 1.0, tolerance, most_knots - made, out) };
        if let Err(why) =
            among(fitted, short, || format!("the line's outline needs more than {most_knots} points: a formula whose width changes less often").into_bytes())
        {
            out.truncate(before);
            return Err(why);
        }
        for path in &out[had..] {
            made += path.knots.len();
        }
    }
    if out.len() == before {
        return Err(b"the path has no length for a line to follow".to_vec());
    }
    Ok(())
}

/// Where a place of a path goes: (x, y) its place, u how far along its path it is (0 to 1), path the number of its path;
/// where it goes is written through the last argument - false where the rule gives no place.
pub type Mover<'a> = dyn FnMut(f64, f64, f64, usize, &mut Pt) -> bool + 'a;

/// Moves every place of every path of `paths` by `mover`, adding the warped paths to `out`: each path walked by its length
/// in small steps, each place moved, and the line of moved places fitted again - a corner of the path a corner still, a
/// straight stretch bent as the rule bends it. A closed path whose end the rule leaves on its beginning stays closed. Why
/// not, when the rule gives no place somewhere, or the warped paths need more knots than `most_knots` - `out` is then as
/// it was.
pub fn warp(paths: &[Path], mover: &mut Mover, tolerance: f64, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    const NO_PLACE: &[u8] = b"the formula's value is not a number at a place of the path - or moves the place more than a million points";
    let before = out.len();
    let mut made: usize = 0;
    for (p, path) in paths.iter().enumerate() {
        let long = length(path);
        // One knot, or a path of no length: the one place moved.
        if path.knots.len() < 2 || !(long > 0.0) {
            let mut one = path.clone();
            for knot in &mut one.knots {
                let mut moved = Pt::default();
                if !mover(knot.at.x, knot.at.y, 0.0, p, &mut moved) {
                    out.truncate(before);
                    return Err(NO_PLACE.to_vec());
                }
                knot.into = moved;
                knot.at = moved;
                knot.out = moved;
            }
            made += one.knots.len();
            out.push(one);
            continue;
        }
        // Steps of a quarter of a point, 2048 of them at the least: a bend the rule makes is followed, and a turn of the
        // path itself is still told from a corner.
        let count = ((long / 0.25).ceil() as usize).clamp(2048, 40000);
        let walked = points_along(std::slice::from_ref(path), count);
        let mut moved = vec![Pt::default(); walked.len()];
        for i in 0..walked.len() {
            let u = if path.closed { i as f64 / walked.len() as f64 } else { i as f64 / (walked.len() - 1) as f64 };
            if !mover(walked[i].x, walked[i].y, u, p, &mut moved[i]) || !moved[i].x.is_finite() || !moved[i].y.is_finite() {
                out.truncate(before);
                return Err(NO_PLACE.to_vec());
            }
        }
        // A closed path stays one line round: the walk comes back to the first place as the rule moved it (u is 0 there,
        // not 1 - a rule that grows with u breaks the path where it begins, as it says).
        let closed = path.closed;
        let mut curve = |s: f64, point: &mut Pt| -> bool {
            let size = moved.len();
            let f = s * if closed { size as f64 } else { (size - 1) as f64 };
            let mut i = f.floor() as usize;
            let mut t = f - i as f64;
            if !closed && i >= size - 1 {
                i = size - 2;
                t = 1.0;
            }
            let (a, b) = (moved[i % size], moved[(i + 1) % size]);
            *point = Pt::new(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
            true
        };
        let had = out.len();
        let short = made >= most_knots;
        let fitted = if short { Ok(()) } else { fit(&mut curve, 0.0, 1.0, tolerance, most_knots - made, out) };
        if let Err(why) =
            among(fitted, short, || format!("the warped paths need more than {most_knots} points: a formula that bends them less often").into_bytes())
        {
            out.truncate(before);
            return Err(why);
        }
        for path in &out[had..] {
            made += path.knots.len();
        }
    }
    Ok(())
}
