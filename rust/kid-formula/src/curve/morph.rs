//! One shape on its way to another.

use super::bezier::{dist, larger, smaller};
use super::fit::{NoFit, fit};
use super::walk::points_along;
use super::{Path, Pt, bounds, length};
use crate::order::in_order;

/// How many places each path is walked by: a tight turn is still a turn, not a corner.
const PLACES: usize = 2048;
/// Of one shape: each pair's places are tried against each other every way round.
const MOST_PATHS: usize = 100;

/// PLACES places evenly apart along one path. A closed path taken as an open one (`closed` false) goes once round and
/// comes back to its first place.
fn walk(path: &Path, closed: bool) -> Vec<Pt> {
    let places = points_along(std::slice::from_ref(path), if path.closed && !closed { PLACES - 1 } else { PLACES });
    let mut out: Vec<Pt> = places.iter().map(|place| Pt::new(place.x, place.y)).collect();
    if path.closed && !closed && !out.is_empty() {
        out.push(out[0]);
    }
    out
}

fn middle(points: &[Pt]) -> Pt {
    let mut sum = Pt::default();
    for point in points {
        sum.x += point.x;
        sum.y += point.y;
    }
    let n = if points.is_empty() { 1.0 } else { points.len() as f64 };
    Pt::new(sum.x / n, sum.y / n)
}

/// Twice the area inside a closed line of points, signed by the way it goes round.
fn winding(points: &[Pt]) -> f64 {
    let mut sum = 0.0;
    for (i, a) in points.iter().enumerate() {
        let b = points[(i + 1) % points.len()];
        sum += a.x * b.y - b.x * a.y;
    }
    sum
}

/// How far apart two lines of places are, place by place, each measured from its own middle - `b` begun `shift` places
/// on. `every`: only every so many places are asked (1: all of them).
fn apart(a: &[Pt], ma: Pt, b: &[Pt], mb: Pt, shift: usize, every: usize) -> f64 {
    let mut sum = 0.0;
    let n = a.len();
    let mut i = 0;
    while i < n {
        let q = b[(i + shift) % n];
        let (dx, dy) = ((a[i].x - ma.x) - (q.x - mb.x), (a[i].y - ma.y) - (q.y - mb.y));
        sum += dx * dx + dy * dy;
        i += every;
    }
    sum
}

/// One path between two, added to `out`.
fn between(pa: &Path, pb: &Path, amount: f64, most_knots: usize, out: &mut Vec<Path>) -> Result<(), NoFit> {
    // Each walked by its length, and the places matched one to one. Two closed paths are made to go round the same way and
    // the second begun at the place that brings the two nearest; two open ones are matched end to end the nearer way.
    let closed = pa.closed && pb.closed;
    let a = walk(pa, closed);
    let mut b = walk(pb, closed);
    if a.len() != b.len() || a.len() < 3 {
        return Err(NoFit { why: b"the shapes could not be walked".to_vec(), too_many: false });
    }
    let n = a.len();
    let (ma, mb) = (middle(&a), middle(&b));
    if closed {
        if (winding(&a) < 0.0) != (winding(&b) < 0.0) {
            b[1..].reverse(); // the other way round, from the same first place
        }
        // Where the second begins: found coarsely first - every 16th place to begin at, an eighth of the places asked -
        // then every place for 16 either side of the best. (Every beginning against every place is four million sums a
        // pair: most of a call's time - too slow for a frame.)
        const STRIDE: usize = 16;
        let mut best = 0;
        let mut least = apart(&a, ma, &b, mb, 0, 8);
        let mut shift = STRIDE;
        while shift < n {
            let far = apart(&a, ma, &b, mb, shift, 8);
            if far < least {
                least = far;
                best = shift;
            }
            shift += STRIDE;
        }
        let around = best;
        least = apart(&a, ma, &b, mb, around, 1);
        for d in 1..=STRIDE {
            for shift in [(around + d) % n, (around + n - d) % n] {
                let far = apart(&a, ma, &b, mb, shift, 1);
                if far < least {
                    least = far;
                    best = shift;
                }
            }
        }
        b.rotate_left(best);
    } else {
        let turned: Vec<Pt> = b.iter().rev().copied().collect();
        if apart(&a, ma, &turned, mb, 0, 1) < apart(&a, ma, &b, mb, 0, 1) {
            b = turned;
        }
    }
    let mut line = vec![Pt::default(); n];
    let (mut left, mut top, mut right, mut bottom) = (0.0, 0.0, 0.0, 0.0);
    for i in 0..n {
        line[i] = Pt::new(a[i].x + (b[i].x - a[i].x) * amount, a[i].y + (b[i].y - a[i].y) * amount);
        left = if i == 0 { line[i].x } else { smaller(left, line[i].x) };
        right = if i == 0 { line[i].x } else { larger(right, line[i].x) };
        top = if i == 0 { line[i].y } else { smaller(top, line[i].y) };
        bottom = if i == 0 { line[i].y } else { larger(bottom, line[i].y) };
    }
    let mut curve = |s: f64, point: &mut Pt| -> bool {
        let count = line.len();
        let f = s * if closed { count as f64 } else { (count - 1) as f64 };
        let mut i = f.floor() as usize;
        let mut t = f - i as f64;
        if !closed && i >= count - 1 {
            i = count - 2;
            t = 1.0;
        }
        let (p, q) = (line[i % count], line[(i + 1) % count]);
        *point = Pt::new(p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t);
        true
    };
    let tolerance = larger(0.002, smaller(0.05, 4.0e-5 * larger(right - left, bottom - top)));
    fit(&mut curve, 0.0, 1.0, tolerance, most_knots, out)
}

/// A path of a shape, for pairing: where its middle stands in the shape and how large it is, both in the shape's own
/// measure.
struct PartOf {
    /// Which path of the shape.
    index: usize,
    /// As it stands.
    middle: Pt,
    /// Its middle from the shape's, in shape sizes.
    place: Pt,
    /// Its box's diagonal, in shape sizes.
    size: f64,
    winding: f64,
}

/// The paths of `shape` that can be walked (two points and some length), each with where it stands; the shape's own
/// middle. None when there is none.
fn parts(shape: &[Path]) -> Option<(Vec<PartOf>, Pt)> {
    let usable: Vec<usize> = (0..shape.len()).filter(|&i| shape[i].knots.len() >= 2 && length(&shape[i]) > 0.0).collect();
    let walkable: Vec<Path> = usable.iter().map(|&i| shape[i].clone()).collect();
    if usable.is_empty() {
        return None;
    }
    let (l, t, r, b) = bounds(&walkable)?;
    let centre = Pt::new((l + r) / 2.0, (t + b) / 2.0);
    let size = larger(larger(r - l, b - t), 1.0e-9);
    let mut out = Vec::with_capacity(usable.len());
    for index in usable {
        let walked = walk(&shape[index], shape[index].closed);
        let (pl, pt, pr, pb) = bounds(std::slice::from_ref(&shape[index])).unwrap_or((0.0, 0.0, 0.0, 0.0));
        let its_middle = middle(&walked);
        out.push(PartOf {
            index,
            middle: its_middle,
            place: Pt::new((its_middle.x - centre.x) / size, (its_middle.y - centre.y) / size),
            size: ((pr - pl) * (pr - pl) + (pb - pt) * (pb - pt)).sqrt() / size,
            winding: winding(&walked),
        });
    }
    Some((out, centre))
}

/// `path` going the other way: the same line, its last knot first.
fn turned(path: &Path) -> Path {
    let mut out = Path { knots: Vec::with_capacity(path.knots.len()), closed: path.closed };
    for knot in path.knots.iter().rev() {
        let mut knot = *knot;
        std::mem::swap(&mut knot.into, &mut knot.out);
        out.knots.push(knot);
    }
    out
}

/// `path` drawn in towards `centre` (by `scale`, 1 as it is) and carried by (dx, dy).
fn drawn_in(path: &Path, centre: Pt, scale: f64, dx: f64, dy: f64) -> Path {
    let mut drawn = path.clone();
    for knot in &mut drawn.knots {
        for point in [&mut knot.into, &mut knot.at, &mut knot.out] {
            point.x = centre.x + (point.x - centre.x) * scale + dx;
            point.y = centre.y + (point.y - centre.y) * scale + dy;
        }
    }
    drawn
}

/// The shape `amount` of the way from `first` to `second`, added to `out`: at 0 the first as it is, to the last point, at
/// 1 the second; past either end the change carries on. One path against one: each is walked by its length in as many
/// places and the places matched one to one - two closed paths made to go round the same way, the second begun at the
/// place that brings the two nearest; two open ones end to end the nearer way - and the line between them fitted again.
/// Several paths (a letter and its holes, a word): every path of the first is paired with the path of the second that
/// stands most as it does in its own shape - where in the shape it is, and how large - and a path left with no partner
/// draws in to its own middle as the first shape goes (or grows out of its own, as the second comes), travelling with the
/// shape. Why not: a shape with no path of two points and some length, more than 100 paths in one, or more knots than
/// `most_knots` - `out` is then as it was.
pub fn morph(first: &[Path], second: &[Path], amount: f64, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    let before = out.len();
    let (Some((a, ma)), Some((b, mb))) = (parts(first), parts(second)) else {
        return Err(b"each of the two shapes needs a path of two points or more that has some length".to_vec());
    };
    if a.len() > MOST_PATHS || b.len() > MOST_PATHS {
        return Err(format!(
            "a shape of more than {MOST_PATHS} paths is not changed into another (the first has {}, the second {}): a word or a line of letters at a time",
            a.len(),
            b.len()
        )
        .into_bytes());
    }
    if amount == 0.0 || amount == 1.0 {
        // the shapes themselves at either end, to the last point
        out.extend_from_slice(if amount == 0.0 { first } else { second });
        return Ok(());
    }

    // The second shape as it is walked: with paths left over on either side, turned as a whole when its largest path goes
    // round the other way from the first's - so a hole that comes or goes is a hole in the shape between too (InDesign
    // fills a compound path by the way its paths go round). One path against one is left as it is: the pair is turned by
    // itself.
    let mut other: Vec<Path> = second.to_vec();
    if a.len() != b.len() {
        let largest = |of: &[PartOf]| (1..of.len()).fold(0, |best, i| if of[i].size > of[best].size { i } else { best });
        if (a[largest(&a)].winding < 0.0) != (b[largest(&b)].winding < 0.0) {
            for part in &b {
                other[part.index] = turned(&second[part.index]);
            }
        }
    }

    // Each path of the first with the path of the second most as it is in its shape: the nearest pairs first.
    let mut partner_of_a: Vec<Option<usize>> = vec![None; a.len()];
    let mut partner_of_b: Vec<Option<usize>> = vec![None; b.len()];
    if a.len() == 1 && b.len() == 1 {
        partner_of_a[0] = Some(0);
        partner_of_b[0] = Some(0);
    } else {
        let mut pairings: Vec<(f64, usize, usize)> = Vec::with_capacity(a.len() * b.len());
        for (i, of_a) in a.iter().enumerate() {
            for (j, of_b) in b.iter().enumerate() {
                pairings.push((dist(of_a.place, of_b.place) + 0.5 * (of_a.size - of_b.size).abs(), i, j));
            }
        }
        pairings.sort_by(|x, y| in_order(x.0, y.0));
        for (_, i, j) in pairings {
            if partner_of_a[i].is_none() && partner_of_b[j].is_none() {
                partner_of_a[i] = Some(j);
                partner_of_b[j] = Some(i);
            }
        }
    }

    // How far the shape as a whole has travelled: a path with no partner goes with it.
    let (tx, ty) = ((mb.x - ma.x) * amount, (mb.y - ma.y) * amount);
    let ceiling = || format!("the shape between needs more than {most_knots} points").into_bytes();
    let mut made: usize = 0;
    for (i, of_a) in a.iter().enumerate() {
        let path = &first[of_a.index];
        let had = out.len();
        if let Some(partner) = partner_of_a[i] {
            let fitted = if made >= most_knots { Err(None) } else { between(path, &other[b[partner].index], amount, most_knots - made, out).map_err(Some) };
            if let Err(no) = fitted {
                out.truncate(before);
                return Err(match no {
                    Some(no) if !no.too_many => no.why,
                    _ => ceiling(),
                });
            }
        } else if 1.0 - amount > 0.0 {
            // draws in to its own middle as the first shape goes
            out.push(drawn_in(path, of_a.middle, 1.0 - amount, tx, ty));
        }
        for path in &out[had..] {
            made += path.knots.len();
        }
    }
    for (j, of_b) in b.iter().enumerate() {
        if partner_of_b[j].is_none() && amount > 0.0 {
            // grows out of its own middle as the second shape comes
            let grown = drawn_in(&other[of_b.index], of_b.middle, amount, (ma.x - mb.x) * (1.0 - amount), (ma.y - mb.y) * (1.0 - amount));
            made += grown.knots.len();
            out.push(grown);
        }
    }
    if made > most_knots {
        out.truncate(before);
        return Err(ceiling());
    }
    Ok(())
}
