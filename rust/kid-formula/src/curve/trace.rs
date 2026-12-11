//! The line of an equation: where a value that changes from place to place is 0.

use super::bezier::{larger, smaller};
use super::fit::fit;
use super::{Path, Polyline, Pt};
use crate::functions::percent_g;

/// A side of the grid an equation's line is looked for on.
const CELLS: usize = 256;
/// The most separate lines one trace gives.
const MOST_TRACED: usize = 4000;

/// A value at a place: what an equation's two sides differ by there - not a number where it has none.
pub type Field<'a> = dyn FnMut(f64, f64) -> f64 + 'a;

/// Where the field is 0 on the stretch from a (value fa) to b (value fb), the two of opposite signs or one of them 0:
/// halved until it stands still. None where the value does not go to 0 there - a jump (floor) keeps its size and a pole
/// (tan) grows, though the signs differ.
fn crossing(field: &mut Field, mut a: Pt, mut fa: f64, mut b: Pt, mut fb: f64) -> Option<Pt> {
    if fa == 0.0 {
        return Some(a);
    }
    if fb == 0.0 {
        return Some(b);
    }
    let size = larger(fa.abs(), fb.abs());
    for _ in 0..60 {
        let middle = Pt::new((a.x + b.x) * 0.5, (a.y + b.y) * 0.5);
        let fm = field(middle.x, middle.y);
        if !fm.is_finite() {
            return None;
        }
        if fm == 0.0 {
            return Some(middle);
        }
        if (fm > 0.0) == (fa > 0.0) {
            a = middle;
            fa = fm;
        } else {
            b = middle;
            fb = fm;
        }
    }
    (larger(fa.abs(), fb.abs()) <= 1.0e-6 * size).then(|| Pt::new((a.x + b.x) * 0.5, (a.y + b.y) * 0.5))
}

/// Draws a place back onto where the field is 0: down the slope, a few steps, none of them longer than `reach`. False -
/// and the place left as it was - where the field has no slope to go by (a line that crosses itself, a cusp), no value,
/// or the way leads off.
fn onto(field: &mut Field, place: &mut Pt, reach: f64) -> bool {
    if !(reach > 0.0) {
        return false;
    }
    // (The slope is measured over a stretch a thousandth of the reach - or, for a reach so short that the places either
    //  side would be the same numbers, the shortest stretch the place's own size tells apart.)
    let h = larger(reach * 1.0e-3, 1.0e-8 * larger(1.0, larger(place.x.abs(), place.y.abs())));
    let mut at = *place;
    let mut value = field(at.x, at.y);
    if !value.is_finite() {
        return false;
    }
    let mut i = 0;
    while i < 4 && value != 0.0 {
        let east = field(at.x + h, at.y);
        let west = field(at.x - h, at.y);
        let north = field(at.x, at.y + h);
        let south = field(at.x, at.y - h);
        if !east.is_finite() || !west.is_finite() || !north.is_finite() || !south.is_finite() {
            return false;
        }
        let (gx, gy) = ((east - west) / (2.0 * h), (north - south) / (2.0 * h));
        let steep = gx * gx + gy * gy;
        if !(steep > 0.0) || !steep.is_finite() {
            return false;
        }
        let (dx, dy) = (-value * gx / steep, -value * gy / steep);
        if !(dx.hypot(dy) <= reach) {
            return false;
        }
        let next = Pt::new(at.x + dx, at.y + dy);
        let there = field(next.x, next.y);
        if !there.is_finite() || there.abs() > value.abs() {
            return false;
        }
        at = next;
        value = there;
        if dx.hypot(dy) <= 1.0e-4 * reach {
            break; // it has arrived: the next step would not be seen
        }
        i += 1;
    }
    if (at.x - place.x).hypot(at.y - place.y) > reach {
        return false;
    }
    *place = at;
    true
}

/// The places from a to b along the field's 0, a itself left out and b the last: halved while the middle, drawn back onto
/// the 0, stands further than a quarter of the tolerance from the straight piece.
fn places_between(field: &mut Field, a: Pt, b: Pt, tolerance: f64, depth: i32, out: &mut Vec<Pt>) {
    let middle = Pt::new((a.x + b.x) * 0.5, (a.y + b.y) * 0.5);
    let reach = (b.x - a.x).hypot(b.y - a.y);
    let mut on = middle;
    if depth < 10 && onto(field, &mut on, reach) && (on.x - middle.x).hypot(on.y - middle.y) > tolerance * 0.25 {
        places_between(field, a, on, tolerance, depth + 1, out);
        places_between(field, on, b, tolerance, depth + 1, out);
        return;
    }
    out.push(b);
}

/// Looks for the lines where `field` is 0 inside a box, adding them to `out` - each a run of the places where the line
/// crosses a grid laid over the box (256 cells a side), in order: closed when it comes back on itself, open where it
/// leaves the box or the field stops having a value. A place where the field only changes sign - a jump, a pole - is no
/// part of a line. y as the field has it (up, for a formula). Why not: a box of no width or height, or the field is 0
/// nowhere in it.
pub fn trace_lines(field: &mut Field, left: f64, bottom: f64, right: f64, top: f64, out: &mut Vec<Polyline>) -> Result<(), Vec<u8>> {
    if !(right > left) || !(top > bottom) || !(right - left).is_finite() || !(top - bottom).is_finite() {
        return Err(b"the box an equation is looked for in has no width or no height".to_vec());
    }
    let n = CELLS;
    let (dx, dy) = ((right - left) / n as f64, (top - bottom) / n as f64);
    let row = n + 1;
    let mut value = vec![0.0f64; row * row];
    for j in 0..=n {
        for i in 0..=n {
            value[j * row + i] = field(left + dx * i as f64, bottom + dy * j as f64);
        }
    }
    let node = |i: usize, j: usize| Pt::new(left + dx * i as f64, bottom + dy * j as f64);
    let at = |i: usize, j: usize| value[j * row + i];

    // The crossings: one to a grid edge at most. An edge lying along the row j from column i is numbered first, one
    // standing up the column i from row j after them.
    #[derive(Clone, Copy, PartialEq)]
    enum Edge {
        NotLookedAt,
        /// No crossing (a jump, a pole).
        None,
        At(usize),
    }
    let across = n * row;
    let mut edge = vec![Edge::NotLookedAt; across * 2];
    let mut crossings: Vec<Pt> = Vec::new();
    let mut cross = |field: &mut Field, along: bool, i: usize, j: usize| -> Option<usize> {
        let id = if along { j * n + i } else { across + i * n + j };
        if edge[id] == Edge::NotLookedAt {
            let (i2, j2) = if along { (i + 1, j) } else { (i, j + 1) };
            edge[id] = match crossing(field, node(i, j), at(i, j), node(i2, j2), at(i2, j2)) {
                Some(found) => {
                    crossings.push(found);
                    Edge::At(crossings.len() - 1)
                }
                None => Edge::None,
            };
        }
        match edge[id] {
            Edge::At(which) => Some(which),
            _ => None,
        }
    };

    // Each cell: its four corners' signs say which of its edges the line crosses, and the pieces join crossing to
    // crossing.
    let mut pieces: Vec<(usize, usize)> = Vec::new();
    let mut join = |from: Option<usize>, to: Option<usize>| {
        if let (Some(from), Some(to)) = (from, to)
            && from != to {
                pieces.push((from, to));
            }
    };
    for j in 0..n {
        for i in 0..n {
            let (f0, f1, f2, f3) = (at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1));
            if !f0.is_finite() || !f1.is_finite() || !f2.is_finite() || !f3.is_finite() {
                continue;
            }
            let (s0, s1, s2, s3) = (f0 >= 0.0, f1 >= 0.0, f2 >= 0.0, f3 >= 0.0);
            let (below, east, above, west) = (s0 != s1, s1 != s2, s3 != s2, s0 != s3);
            let count = usize::from(below) + usize::from(east) + usize::from(above) + usize::from(west);
            if count == 0 {
                continue;
            }
            let b = if below { cross(field, true, i, j) } else { None };
            let e = if east { cross(field, false, i + 1, j) } else { None };
            let a = if above { cross(field, true, i, j + 1) } else { None };
            let w = if west { cross(field, false, i, j) } else { None };
            if count == 2 {
                let mut ends = [None, None];
                let mut got = 0;
                for (crossed, end) in [(below, b), (east, e), (above, a), (west, w)] {
                    if crossed {
                        ends[got] = end;
                        got += 1;
                    }
                }
                join(ends[0], ends[1]);
            } else if count == 4 {
                // Two lines pass through the cell: the value at its middle says which corners they part.
                let middle = field(left + dx * (i as f64 + 0.5), bottom + dy * (j as f64 + 0.5));
                if middle.is_finite() && (middle >= 0.0) == s0 {
                    join(b, e);
                    join(a, w);
                } else {
                    join(w, b);
                    join(e, a);
                }
            }
        }
    }

    // The pieces joined end to end: a crossing has two pieces at most.
    let mut next: Vec<[Option<usize>; 2]> = vec![[None, None]; crossings.len()];
    for &(from, to) in &pieces {
        for (end, other) in [(from, to), (to, from)] {
            let slot = &mut next[end];
            if slot[0].is_none() {
                slot[0] = Some(other);
            } else if slot[1].is_none() {
                slot[1] = Some(other);
            }
        }
    }
    let same = 1.0e-12 * larger(right - left, top - bottom);
    let mut used = vec![false; crossings.len()];
    let before = out.len();
    let walk = |start: usize, closed: bool, used: &mut [bool], out: &mut Vec<Polyline>| {
        let mut line = Polyline { points: Vec::new(), closed };
        let mut prev: Option<usize> = None;
        let mut here = Some(start);
        while let Some(now) = here.filter(|&now| !used[now]) {
            used[now] = true;
            let place = crossings[now];
            if line.points.last().is_none_or(|last| (place.x - last.x).hypot(place.y - last.y) > same) {
                line.points.push(place);
            }
            let slot = next[now];
            let onward = if slot[0].is_some() && slot[0] != prev {
                slot[0]
            } else if slot[1].is_some() && slot[1] != prev {
                slot[1]
            } else {
                None
            };
            prev = Some(now);
            here = onward;
        }
        let count = line.points.len();
        if closed && count > 2 && (line.points[0].x - line.points[count - 1].x).hypot(line.points[0].y - line.points[count - 1].y) <= same {
            line.points.pop();
        }
        if line.points.len() >= 2 {
            out.push(line);
        }
    };
    // the open lines, from their ends
    for v in 0..crossings.len() {
        if !used[v] && next[v][0].is_none() != next[v][1].is_none() {
            walk(v, false, &mut used, out);
        }
    }
    // what is left goes round
    for v in 0..crossings.len() {
        if !used[v] && next[v][0].is_some() && next[v][1].is_some() {
            walk(v, true, &mut used, out);
        }
    }

    if out.len() == before {
        return Err(format!(
            "the equation holds nowhere in the box it was looked for in (x from {} to {}, y from {} to {}): another box (x = -2 .. 2; y = -2 .. 2), or another equation",
            percent_g(left, 6),
            percent_g(right, 6),
            percent_g(bottom, 6),
            percent_g(top, 6)
        )
        .into_bytes());
    }
    if out.len() - before > MOST_TRACED {
        out.truncate(before);
        return Err(format!("the equation's line is in more than {MOST_TRACED} pieces in this box: a smaller box").into_bytes());
    }
    Ok(())
}

/// Follows each of `lines` - traced from `field` by trace_lines - with Bezier paths that stay within `tolerance` of where
/// the field is 0, adding them to `out`: between two of a line's points the places are drawn back onto the field's 0, as
/// closely spaced as the bend there asks, and that line is fitted. Why not, when they need more knots than `most_knots` -
/// `out` is then as it was.
pub fn fit_traced(field: &mut Field, lines: &[Polyline], tolerance: f64, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    let before = out.len();
    let mut made: usize = 0;
    for line in lines {
        if line.points.len() < 2 {
            continue;
        }
        // The line with the places between its points drawn back onto the field's 0, and how far along each stands.
        let mut fine: Vec<Pt> = vec![line.points[0]];
        let count = line.points.len();
        let mut i = 0;
        while i + 1 < count + usize::from(line.closed) {
            places_between(field, line.points[i % count], line.points[(i + 1) % count], tolerance, 0, &mut fine);
            i += 1;
        }
        let mut along = vec![0.0f64; fine.len()];
        for i in 1..fine.len() {
            along[i] = along[i - 1] + (fine[i].x - fine[i - 1].x).hypot(fine[i].y - fine[i - 1].y);
        }
        let length = along[along.len() - 1];
        if !(length > 0.0) {
            continue;
        }
        // What is fitted is the field's own line, not the fine line's straight pieces: each place asked for is drawn back
        // onto the 0 (within half the tolerance - the fine line is that near already, and a place that cannot be drawn
        // back stays on its piece). The pieces each lean a fraction of a degree off the line they follow, and a fit takes
        // the way the curve is going at each Bezier's ends from the curve: fitted to the pieces, a circle took 50 points.
        let within = tolerance * 0.5;
        let mut curve = |s: f64, point: &mut Pt| -> bool {
            let want = smaller(larger(s, 0.0), 1.0) * length;
            let i = along.partition_point(|&reached| !(want < reached)).max(1).min(fine.len() - 1);
            let piece = along[i] - along[i - 1];
            let t = if piece > 0.0 { (want - along[i - 1]) / piece } else { 0.0 };
            *point = Pt::new(fine[i - 1].x + (fine[i].x - fine[i - 1].x) * t, fine[i - 1].y + (fine[i].y - fine[i - 1].y) * t);
            if t > 0.0 && t < 1.0 {
                onto(field, point, within); // (the fine line's own points stand on the 0 already)
            }
            true
        };
        let had = out.len();
        let short = made >= most_knots;
        let fitted = if short { None } else { Some(fit(&mut curve, 0.0, 1.0, tolerance, most_knots - made, out)) };
        match fitted {
            Some(Ok(())) => {}
            Some(Err(no)) if !no.too_many => {
                out.truncate(before);
                return Err(no.why);
            }
            _ => {
                out.truncate(before);
                return Err(format!("the equation's lines need more than {most_knots} points: a smaller box, or an equation that turns less often").into_bytes());
            }
        }
        for path in &out[had..] {
            made += path.knots.len();
        }
    }
    Ok(())
}
