//! The fit: a curve given as a function followed with Bezier paths that stay within a tolerance of it.

use super::bezier::{Bezier, dist, dot, going, joined, larger, norm, on, one_knot, smaller, turn, turning, unit};
use super::{Path, Pt};

/// How finely the curve is looked over before it is fitted.
const GRID: usize = 4096;
/// Of the whole run: a piece narrower than this is taken as it is.
const LEAST_WIDTH: f64 = 1.0e-9;
const DEEPEST: i32 = 40;

/// A curve as a function: the point at t, written through the second argument - false where it has none.
pub type Curve<'a> = dyn FnMut(f64, &mut Pt) -> bool + 'a;

/// Why a fit did not come about: in words, and whether the ceiling on the knots is why.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct NoFit {
    pub why: Vec<u8>,
    pub too_many: bool,
}

#[derive(Clone, Copy, Default)]
struct Sample {
    /// 0 at `from`, 1 at `to`.
    s: f64,
    p: Pt,
}

struct Fitter<'a, 'c> {
    curve: &'a mut Curve<'c>,
    from: f64,
    to: f64,
    tolerance: f64,
    most: usize,
    made: usize,
    /// The larger side of the box round the grid's points.
    extent: f64,
    too_many: bool,
}

impl Fitter<'_, '_> {
    fn at(&mut self, s: f64, p: &mut Pt) -> bool {
        (self.curve)(self.from + (self.to - self.from) * s, p)
    }

    /// Between a place where the curve has a point (`good`) and one where it has none: the last place found that has one.
    fn edge(&mut self, mut good: f64, mut bad: f64) -> f64 {
        for _ in 0..44 {
            let mid = (good + bad) / 2.0;
            let mut p = Pt::default();
            if self.at(mid, &mut p) {
                good = mid;
            } else {
                bad = mid;
            }
        }
        good
    }

    /// Whether the curve jumps between `a` and `b`: halved towards the longer half, a jump keeps its size and a slope does
    /// not. `left` and `right` are then the two sides of it - or of the stretch with no points found inside.
    fn jump(&mut self, a: &Sample, b: &Sample, left: &mut Sample, right: &mut Sample) -> bool {
        let first = dist(a.p, b.p);
        *left = *a;
        *right = *b;
        for _ in 0..34 {
            let mut mid = Sample { s: (left.s + right.s) / 2.0, p: Pt::default() };
            if mid.s == left.s || mid.s == right.s {
                break;
            }
            if !self.at(mid.s, &mut mid.p) {
                // No point in the middle: the curve breaks in here. Its two edges.
                left.s = self.edge(left.s, mid.s);
                right.s = self.edge(right.s, mid.s);
                self.at(left.s, &mut left.p);
                self.at(right.s, &mut right.p);
                return true;
            }
            if dist(left.p, mid.p) >= dist(mid.p, right.p) {
                *right = mid;
            } else {
                *left = mid;
            }
            if dist(left.p, right.p) < 1.0e-3 * first {
                return false;
            }
        }
        dist(left.p, right.p) > 0.25 * first
    }

    /// The way the curve is going at `s`, by a chord across it - widened until the chord is long enough to have a direction
    /// (at a cusp the curve all but stands still). Kept inside low..high.
    fn direction(&mut self, s: f64, low: f64, high: f64) -> Option<Pt> {
        let mut h = 1.0e-8;
        for _ in 0..12 {
            let (a, b) = (larger(low, s - h), smaller(high, s + h));
            let (mut pa, mut pb) = (Pt::default(), Pt::default());
            if b > a && self.at(a, &mut pa) && self.at(b, &mut pb)
                && let Some(dir) = unit(pb - pa, 1.0e-7 * self.extent) {
                    return Some(dir);
                }
            h *= 4.0;
        }
        None
    }

    /// The way the curve is going just before `s` (or just after), by a chord that stays on that side.
    fn side_direction(&mut self, s: f64, before: bool, low: f64, high: f64) -> Option<Pt> {
        let mut h = 1.0e-6;
        for _ in 0..10 {
            let (a, b) = if before { (s - h, s - h / 4.0) } else { (s + h / 4.0, s + h) };
            if a < low || b > high {
                return None;
            }
            let (mut pa, mut pb) = (Pt::default(), Pt::default());
            if self.at(a, &mut pa) && self.at(b, &mut pb)
                && let Some(dir) = unit(pb - pa, 1.0e-7 * self.extent) {
                    return Some(dir);
                }
            h *= 4.0;
        }
        None
    }

    /// Whether the curve turns a corner (or comes to a cusp) near run[j], and where. The chords either side of run[j]
    /// disagree; the place is closed in on by asking, at the middle, which side's direction the curve has there.
    fn kink(&mut self, run: &[Sample], j: usize) -> Option<f64> {
        let (low, high) = (run[0].s, run[run.len() - 1].s);
        let (mut u, mut v) = (run[j - 1].s, run[j + 1].s);
        let before = match if j >= 2 { unit(run[j - 1].p - run[j - 2].p, 1.0e-9 * self.extent) } else { None } {
            Some(dir) => dir,
            None => self.side_direction(u, false, low, high)?,
        };
        let after = match if j + 2 < run.len() { unit(run[j + 2].p - run[j + 1].p, 1.0e-9 * self.extent) } else { None } {
            Some(dir) => dir,
            None => self.side_direction(v, true, low, high)?,
        };
        let mut i = 0;
        while i < 40 && v - u > 4.0e-9 {
            let mid = (u + v) / 2.0;
            let Some(dir) = self.direction(mid, low, high) else {
                // it stands still here: this is the place
                u = mid;
                v = mid;
                break;
            };
            if dot(dir, before) >= dot(dir, after) {
                u = mid;
            } else {
                v = mid;
            }
            i += 1;
        }
        let at = (u + v) / 2.0;
        let left = self.side_direction(at, true, low, high)?;
        let right = self.side_direction(at, false, low, high)?;
        (turn(left, right) > 0.14).then_some(at) // 8 degrees, between two places a hair apart
    }

    /// The corner itself, where the bisection has closed in on `at` (`here` is the curve's point there): where the line the
    /// curve comes in by crosses the line it goes out by. The bisection knows the place to a few billionths of the range -
    /// a corner taken from it would stand that far along one of its sides, and a polygon's side would not be straight.
    /// Where the two lines are nearly one (a cusp, a faint corner) there is no crossing to trust, and `here` it is.
    fn corner(&mut self, at: f64, here: Pt, low: f64, high: f64) -> Pt {
        let d = 1.0e-6;
        let (mut l1, mut l2, mut r1, mut r2) = (Pt::default(), Pt::default(), Pt::default(), Pt::default());
        if at - 4.0 * d < low
            || at + 4.0 * d > high
            || !self.at(at - 4.0 * d, &mut l1)
            || !self.at(at - d, &mut l2)
            || !self.at(at + d, &mut r1)
            || !self.at(at + 4.0 * d, &mut r2)
        {
            return here;
        }
        let (Some(inward), Some(outward)) = (unit(l2 - l1, 1.0e-10 * self.extent), unit(r2 - r1, 1.0e-10 * self.extent)) else {
            return here;
        };
        let cross = inward.x * outward.y - inward.y * outward.x;
        if cross.abs() < 0.05 {
            return here;
        }
        let gap = r1 - l2;
        let corner = l2 + inward * ((gap.x * outward.y - gap.y * outward.x) / cross);
        if !(dist(corner, here) <= 10.0 * (norm(gap) + dist(l2, here))) {
            return here;
        }
        corner
    }

    /// The way the curve is going (a unit vector) as it leaves `end` into a piece `width` wide - or as it arrives there -
    /// from points inside the piece only, so a corner's two sides each get their own. (0, 0) when it cannot be told.
    /// At a cusp the curve all but stands still and its velocity says nothing: the way it sets off is the next term of its
    /// motion, taken from two points with the term after that cancelled.
    fn way(&mut self, end: &Sample, width: f64, leaving: bool) -> Pt {
        let h = width * 1.0e-3 * if leaving { 1.0 } else { -1.0 };
        let (mut p1, mut p2) = (Pt::default(), Pt::default());
        if !self.at(end.s + h, &mut p1) || !self.at(end.s + 2.0 * h, &mut p2) {
            return Pt::default();
        }
        let sign = if leaving { 1.0 } else { -1.0 };
        let velocity = (end.p * -3.0 + p1 * 4.0 - p2) * sign; // 2|h| times it, to the second order
        let chord = (p1 - end.p) * sign;
        if norm(velocity) >= norm(chord) {
            // (moving steadily, it is twice the chord)
            if let Some(dir) = unit(velocity, 1.0e-12 * self.extent) {
                return dir;
            }
        }
        let mut half = Pt::default();
        if self.at(end.s + h / 2.0, &mut half)
            && let Some(dir) = unit(((half - end.p) * 8.0 - (p1 - end.p)) * sign, 1.0e-13 * self.extent) {
                return dir;
            }
        unit(chord, 1.0e-13 * self.extent).unwrap_or_default()
    }

    /// The way the curve is going through `mid`, the middle of a smooth piece `width` wide.
    fn way_across(&mut self, mid: &Sample, width: f64) -> Pt {
        let h = width * 0.5e-3;
        let (mut before, mut after) = (Pt::default(), Pt::default());
        if self.at(mid.s - h, &mut before) && self.at(mid.s + h, &mut after)
            && let Some(dir) = unit(after - before, 1.0e-13 * self.extent) {
                return dir;
            }
        Pt::default()
    }

    /// The Bezier from a to b that lies nearest `points` (the curve's own, in order, between the two), leaving a the way
    /// `da` and arriving at b the way `db`: the two handles' lengths are what is free, and they are the least squares'
    /// (Schneider's fit, Graphics Gems 1990) - each point's place along the Bezier guessed from the distances between the
    /// points, then moved to where the Bezier comes nearest it, a few times over. With it, how far the farthest point lies
    /// from it.
    fn shape(&self, a: &Sample, da: Pt, b: &Sample, db: Pt, points: &[Pt]) -> (Bezier, f64) {
        let (p0, p3) = (a.p, b.p);
        let (t1, t2) = (da, db * -1.0);
        let has_a = da.x != 0.0 || da.y != 0.0;
        let has_b = db.x != 0.0 || db.y != 0.0;
        let mut z = Bezier { p0, p1: p0, p2: p3, p3 };

        let mut u = vec![0.0f64; points.len()];
        let mut total = 0.0;
        let mut last = p0;
        for (i, point) in points.iter().enumerate() {
            total += dist(*point, last);
            u[i] = total;
            last = *point;
        }
        total += dist(p3, last);
        if !(total > 0.0) {
            return (z, 0.0); // it never moves
        }
        for along in &mut u {
            *along /= total;
        }

        let chord = dist(p0, p3);
        let mut worst = 0.0;
        for _ in 0..5 {
            let (mut c00, mut c01, mut c11, mut x0, mut x1) = (0.0, 0.0, 0.0, 0.0, 0.0);
            for (i, point) in points.iter().enumerate() {
                let w = u[i];
                let v = 1.0 - w;
                let (b0, b1, b2, b3) = (v * v * v, 3.0 * v * v * w, 3.0 * v * w * w, w * w * w);
                let rest = *point - (p0 * (b0 + b1) + p3 * (b2 + b3));
                c00 += b1 * b1 * dot(t1, t1);
                c01 += b1 * b2 * dot(t1, t2);
                c11 += b2 * b2 * dot(t2, t2);
                x0 += b1 * dot(t1, rest);
                x1 += b2 * dot(t2, rest);
            }
            let (mut alpha, mut beta) = (0.0, 0.0);
            let det = c00 * c11 - c01 * c01;
            if has_a && has_b && det > 1.0e-12 * c00 * c11 {
                alpha = (x0 * c11 - x1 * c01) / det;
                beta = (c00 * x1 - c01 * x0) / det;
            } else if has_a && c00 > 0.0 {
                alpha = x0 / c00;
            } else if has_b && c11 > 0.0 {
                beta = x1 / c11;
            }
            // A handle that points backwards is no fit: a third of the way each, and the piece will be halved.
            if (has_a && !(alpha > 1.0e-6 * chord)) || (has_b && !(beta > 1.0e-6 * chord)) {
                alpha = if has_a { chord / 3.0 } else { 0.0 };
                beta = if has_b { chord / 3.0 } else { 0.0 };
            }
            z.p1 = p0 + t1 * alpha;
            z.p2 = p3 + t2 * beta;

            worst = 0.0;
            for (i, point) in points.iter().enumerate() {
                let mut w = u[i];
                for _ in 0..3 {
                    let off = on(&z, w) - *point;
                    let speed = going(&z, w);
                    let slope = dot(speed, speed) + dot(off, turning(&z, w));
                    if !(slope > 0.0) {
                        break;
                    }
                    w -= dot(off, speed) / slope;
                    w = w.clamp(0.0, 1.0);
                }
                u[i] = w;
                worst = larger(worst, dist(on(&z, w), *point));
            }
            if worst <= self.tolerance {
                break;
            }
        }
        (z, worst)
    }

    fn take(&mut self, z: Bezier, out: &mut Vec<Bezier>) {
        self.made += 1;
        if self.made > self.most {
            self.too_many = true;
        } else {
            out.push(z);
        }
    }

    /// One smooth piece from `a` to `b`, going the way `da` at a and `db` at b: one Bezier when that lies within the
    /// tolerance of the curve, two pieces otherwise.
    #[allow(clippy::too_many_arguments)]
    fn piece(&mut self, run: &[Sample], a: &Sample, da: Pt, b: &Sample, db: Pt, depth: i32, out: &mut Vec<Bezier>) {
        if self.too_many {
            return;
        }
        let width = b.s - a.s;

        // The curve's points inside the piece: the grid's, which cost nothing - or, where the grid is too coarse for the
        // piece, seven of its own.
        let mut points: Vec<Pt> = Vec::new();
        let first = run.partition_point(|sample| !(a.s < sample.s));
        let inside = run[first..].iter().take_while(|sample| sample.s < b.s).count();
        if inside >= 7 {
            let stride = (inside / 64).max(1);
            let mut k = 0;
            while k < inside {
                points.push(run[first + k].p);
                k += stride;
            }
        } else {
            for k in 1..8 {
                let mut p = Pt::default();
                if self.at(a.s + width * f64::from(k) / 8.0, &mut p) {
                    points.push(p);
                }
            }
        }

        let (z, worst) = self.shape(a, da, b, db, &points);
        let mut mid = Sample { s: (a.s + b.s) / 2.0, p: Pt::default() };
        if worst <= self.tolerance || depth >= DEEPEST || width <= LEAST_WIDTH || !self.at(mid.s, &mut mid.p) {
            self.take(z, out);
            return;
        }
        let dm = self.way_across(&mid, width);
        self.piece(run, a, da, &mid, dm, depth + 1, out);
        self.piece(run, &mid, dm, b, db, depth + 1, out);
    }

    /// One run of the curve with a point everywhere and no jump: a path, its corners found first. False when it needs
    /// more knots than there may be.
    fn follow(&mut self, run: &[Sample], out: &mut Vec<Path>) -> bool {
        if run.len() < 2 || !(run[run.len() - 1].s > run[0].s) {
            return true;
        }
        let (first, last) = (run[0], run[run.len() - 1]);

        // The corners: where the chords either side of a grid point disagree, looked at closely.
        let mut corners: Vec<f64> = Vec::new();
        for j in 1..run.len() - 1 {
            let (Some(a), Some(b)) = (unit(run[j].p - run[j - 1].p, 1.0e-9 * self.extent), unit(run[j + 1].p - run[j].p, 1.0e-9 * self.extent)) else {
                continue;
            };
            if turn(a, b) < 0.1 {
                continue;
            }
            if let Some(at) = self.kink(run, j)
                && at - first.s > 1.0e-7 && last.s - at > 1.0e-7 && corners.last().is_none_or(|&before| at - before > 1.0e-6) {
                    corners.push(at);
                }
        }
        corners.sort_by(f64::total_cmp);

        let mut ends: Vec<Sample> = vec![first];
        for &at in &corners {
            let mut c = Sample { s: at, p: Pt::default() };
            if c.s - ends[ends.len() - 1].s > 1.0e-6 && self.at(c.s, &mut c.p) {
                c.p = self.corner(c.s, c.p, first.s, last.s);
                ends.push(c);
            }
        }
        ends.push(last);

        let mut list: Vec<Bezier> = Vec::new();
        let mut i = 0;
        while i + 1 < ends.len() && !self.too_many {
            let width = ends[i + 1].s - ends[i].s;
            let (a, b) = (ends[i], ends[i + 1]);
            let da = self.way(&a, width, true);
            let db = self.way(&b, width, false);
            self.piece(run, &a, da, &b, db, 0, &mut list);
            i += 1;
        }
        if self.too_many {
            return false;
        }

        // A straight stretch has no handles: both lie on the line from end to end, in order.
        for z in &mut list {
            let chord = z.p3 - z.p0;
            let length = norm(chord);
            if !(length > 0.0) {
                continue;
            }
            let slack = 1.0e-9 * larger(length, self.extent);
            let along = chord * (1.0 / length);
            let (a, b) = (z.p1 - z.p0, z.p2 - z.p0);
            let (off_a, off_b) = ((a.x * along.y - a.y * along.x).abs(), (b.x * along.y - b.y * along.x).abs());
            let (at_a, at_b) = (dot(a, along), dot(b, along));
            if off_a <= slack && off_b <= slack && at_a >= -slack && at_a <= at_b + slack && at_b <= length + slack {
                z.p1 = z.p0;
                z.p2 = z.p3;
            }
        }
        out.push(joined(&list, None));
        true
    }

    fn run(&mut self, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
        // The grid.
        let mut grid = vec![Sample::default(); GRID + 1];
        let mut has = vec![false; grid.len()];
        let (mut left, mut top, mut right, mut bottom) = (0.0, 0.0, 0.0, 0.0);
        let mut any = false;
        for i in 0..grid.len() {
            grid[i].s = i as f64 / GRID as f64;
            let mut p = Pt::default();
            let there = self.at(grid[i].s, &mut p);
            grid[i].p = p;
            if !there {
                continue;
            }
            has[i] = true;
            if !any {
                left = p.x;
                right = p.x;
                top = p.y;
                bottom = p.y;
                any = true;
            }
            left = smaller(left, p.x);
            right = larger(right, p.x);
            top = smaller(top, p.y);
            bottom = larger(bottom, p.y);
        }
        if !any {
            return Err(b"the curve has no point anywhere in its range: every value worked out is not a number (a square root of a negative, a division by 0) or is past a thousand million".to_vec());
        }
        self.extent = larger(right - left, bottom - top);
        if !(self.extent > 0.0) {
            out.push(one_knot(Pt::new(left, top))); // it never moves: one knot
            return Ok(());
        }
        if !(self.tolerance > 0.0) {
            self.tolerance = 1.0e-6 * self.extent;
        }

        // The runs that have a point everywhere, each carried out to where its points end.
        let mut runs: Vec<Vec<Sample>> = Vec::new();
        let mut i = 0;
        while i < grid.len() {
            if !has[i] {
                i += 1;
                continue;
            }
            let mut j = i;
            while j + 1 < grid.len() && has[j + 1] {
                j += 1;
            }
            let mut run: Vec<Sample> = Vec::new();
            if i > 0 {
                let mut edge = Sample { s: self.edge(grid[i].s, grid[i - 1].s), p: Pt::default() };
                if edge.s < grid[i].s && self.at(edge.s, &mut edge.p) {
                    run.push(edge);
                }
            }
            run.extend_from_slice(&grid[i..=j]);
            if j + 1 < grid.len() {
                let mut edge = Sample { s: self.edge(grid[j].s, grid[j + 1].s), p: Pt::default() };
                if edge.s > grid[j].s && self.at(edge.s, &mut edge.p) {
                    run.push(edge);
                }
            }
            runs.push(run);
            i = j + 1;
        }

        // A usual step of the grid, to know an unusual one by.
        let mut steps: Vec<f64> = Vec::new();
        for run in &runs {
            for pair in run.windows(2) {
                steps.push(dist(pair[0].p, pair[1].p));
            }
        }
        let mut usual = 0.0;
        if !steps.is_empty() {
            let middle = steps.len() / 2;
            // (The middle one by size: whichever way they are put in order, it is the same number.)
            steps.select_nth_unstable_by(middle, |a, b| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal));
            usual = steps[middle];
        }

        // Each run, parted where the curve jumps, and each part followed.
        let before = out.len();
        for run in &runs {
            let mut part: Vec<Sample> = vec![run[0]];
            for k in 0..run.len() - 1 {
                let step = dist(run[k].p, run[k + 1].p);
                let (mut l, mut m) = (Sample::default(), Sample::default());
                if step > 3.0 * usual && step > 1.0e-9 * self.extent && self.jump(&run[k], &run[k + 1], &mut l, &mut m) {
                    if l.s > part[part.len() - 1].s {
                        part.push(l);
                    }
                    if !self.follow(&part, out) {
                        break;
                    }
                    part.clear();
                    part.push(m);
                    if run[k + 1].s > m.s {
                        part.push(run[k + 1]);
                    }
                } else {
                    part.push(run[k + 1]);
                }
            }
            // (A part that could not be followed met the ceiling: the run ends there, and so do the runs.)
            if self.too_many || !self.follow(&part, out) {
                break;
            }
        }
        if self.too_many {
            out.truncate(before);
            return Err(format!("the curve needs more than {} points: a shorter range, or a formula that turns less often", self.most).into_bytes());
        }
        // (a run of a single point leaves nothing)
        let mut i = out.len();
        while i > before {
            i -= 1;
            if out[i].knots.is_empty() {
                out.remove(i);
            }
        }
        if out.len() == before {
            return Err(b"the curve has no stretch long enough to draw: it has points only at single places".to_vec());
        }

        // All one path, and its end on its beginning: closed, the last knot folded into the first.
        if out.len() == before + 1 && runs.len() == 1 && has[0] && has[grid.len() - 1] {
            let path = &mut out[before];
            let shut = larger(self.tolerance * 0.5, 1.0e-9 * self.extent);
            let n = path.knots.len();
            if n >= 3 && dist(path.knots[0].at, path.knots[n - 1].at) <= shut {
                path.knots[0].into = path.knots[n - 1].into + (path.knots[0].at - path.knots[n - 1].at);
                path.knots.pop();
                path.closed = true;
            }
        }
        Ok(())
    }
}

/// Follows `curve` from `from` to `to` with Bezier paths that stay within `tolerance` of it, adding them to `out`: one
/// path, or one for each run between the places the curve breaks or jumps. A path whose end meets its beginning is closed
/// (when the curve is all one path). `most_knots` is the ceiling on the knots added by this call.
/// Why not, when it does not: the curve has no point anywhere, or needs more knots than the ceiling (`too_many` says so).
pub fn fit(curve: &mut Curve, from: f64, to: f64, tolerance: f64, most_knots: usize, out: &mut Vec<Path>) -> Result<(), NoFit> {
    if !from.is_finite() || !to.is_finite() || from == to {
        return Err(NoFit { why: b"the curve's range goes nowhere".to_vec(), too_many: false });
    }
    let mut fitter = Fitter { curve, from, to, tolerance, most: most_knots, made: 0, extent: 0.0, too_many: false };
    let fitted = fitter.run(out);
    fitted.map_err(|why| NoFit { why, too_many: fitter.too_many })
}
