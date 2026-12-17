//! Shapes: what a thing really covers, where its rectangle only says how far it reaches. An outline is a path's points
//! joined by straight lines (a curve is cut into short ones - [outline_of]); a shape is its outlines - several for a
//! compound path, an inner one turned the other way cutting a hole (the non-zero winding rule, as such a path is
//! filled) - and how far its stroke reaches outside its path. A path left open covers nothing but its line.
//!
//! Two shapes overlap when what they cover has a part in common: the fills, or one's stroke over the other. The fill is
//! taken for covered whether or not the thing is painted - the question is where it stands.
//!
//! WHERE TWO ONLY TOUCH is told with room for the numbers ([NEAR]): outlines nearer than that have no room between
//! them, and one shape reaches into the other only by more than that. Told by the numbers' own signs, a turned square's
//! corner that stands on another's side fell to one side of it or the other as its rounding went - and two things placed
//! side by side were answered as overlapping.

use crate::{Index, Rect, Touch, positive_or};

/// A point.
pub type Point = (f64, f64);

/// How near is the same place, in the caller's units: a hundred-thousandth. (The plug-in's are points, rounded to a
/// millionth: a corner turned onto another's side is then off it by about a millionth.)
pub const NEAR: f64 = 1e-5;

/// A path's point as a drawing program holds it: where the path passes, and the two handles that bend the path into
/// and out of it (each equal to the point itself for a corner).
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct PathPoint {
    pub left: Point,
    pub anchor: Point,
    pub right: Point,
}

/// One path of a shape, as straight lines.
#[derive(Clone, Debug, PartialEq)]
pub struct Outline {
    pub points: Vec<Point>,
    pub closed: bool,
}

/// A thing's shape: its outlines, and how far its stroke reaches outside its path (0 with no stroke, or one that lies
/// wholly inside; half its weight for one on the path's middle; all of it for one outside). Made by [Shape::new] or
/// [Shape::of_rect] alone, so its reach is always a finite number, 0 or above.
#[derive(Clone, Debug, PartialEq)]
pub struct Shape {
    pub outlines: Vec<Outline>,
    reach: f64,
}

/// A path's points as an outline: each curve between two points cut into straight lines that leave it by no more
/// than tolerance (a tolerance that is no positive number: a hundredth).
pub fn outline_of(points: &[PathPoint], closed: bool, tolerance: f64) -> Outline {
    let tolerance = positive_or(tolerance, 0.01);
    let mut out: Vec<Point> = Vec::new();
    let count = points.len();
    let spans = if closed && count > 1 {
        count
    } else {
        count.saturating_sub(1)
    };
    if let Some(first) = points.first() {
        out.push(first.anchor);
    }
    for i in 0..spans {
        let (a, b) = (&points[i], &points[(i + 1) % count]);
        let (p0, p1, p2, p3) = (a.anchor, a.right, b.left, b.anchor);
        // A straight piece - both handles on the line between its ends (a corner's handles are its own point) - is one
        // line. A curve: how far it bends from its chord, by its second differences.
        let straight =
            point_to_line(p1, p0, p3) <= tolerance && point_to_line(p2, p0, p3) <= tolerance;
        let bend =
            |u: Point, v: Point, w: Point| (u.0 - 2.0 * v.0 + w.0).hypot(u.1 - 2.0 * v.1 + w.1);
        let most = bend(p0, p1, p2).max(bend(p1, p2, p3));
        let steps = if straight || !most.is_finite() {
            1
        } else {
            (0.75 * most / tolerance).sqrt().ceil().clamp(1.0, 256.0) as usize
        };
        for k in 1..=steps {
            let t = k as f64 / steps as f64;
            let s = 1.0 - t;
            let at = |c: fn(Point) -> f64| {
                s * s * s * c(p0)
                    + 3.0 * s * s * t * c(p1)
                    + 3.0 * s * t * t * c(p2)
                    + t * t * t * c(p3)
            };
            out.push((at(|p| p.0), at(|p| p.1)));
        }
    }
    // (a closed path's last line comes back to its first point: that point is not held twice)
    if closed && out.len() > 1 && out.first() == out.last() {
        out.pop();
    }
    Outline {
        points: out,
        closed,
    }
}

/// Which side of the line a -> b the point p lies on: above 0 to its left, below 0 to its right, 0 on it.
fn side(a: Point, b: Point, p: Point) -> f64 {
    (b.0 - a.0) * (p.1 - a.1) - (b.1 - a.1) * (p.0 - a.0)
}

/// Whether p, known to lie on the line through a and b, lies between them.
fn between(a: Point, b: Point, p: Point) -> bool {
    p.0 >= a.0.min(b.0) && p.0 <= a.0.max(b.0) && p.1 >= a.1.min(b.1) && p.1 <= a.1.max(b.1)
}

fn point_to_line(p: Point, a: Point, b: Point) -> f64 {
    let (dx, dy) = (b.0 - a.0, b.1 - a.1);
    let length = dx * dx + dy * dy;
    let t = if length > 0.0 {
        (((p.0 - a.0) * dx + (p.1 - a.1) * dy) / length).clamp(0.0, 1.0)
    } else {
        0.0
    };
    (p.0 - (a.0 + t * dx)).hypot(p.1 - (a.1 + t * dy))
}

/// How two lines meet.
#[derive(Clone, Copy, PartialEq)]
enum Meeting {
    /// Each passes clean through the other: its two ends stand on the other's two sides, each farther from it than
    /// [NEAR].
    Through,
    /// Anything else, and how far apart the two are: 0 when they meet - an end on the other, one lying along the other,
    /// a crossing no deeper than [NEAR].
    Apart(f64),
}

fn meeting(a: Point, b: Point, c: Point, d: Point) -> Meeting {
    let (s1, s2, s3, s4) = (side(a, b, c), side(a, b, d), side(c, d, a), side(c, d, b));
    if ((s1 > 0.0 && s2 < 0.0) || (s1 < 0.0 && s2 > 0.0))
        && ((s3 > 0.0 && s4 < 0.0) || (s3 < 0.0 && s4 > 0.0))
    {
        // (side is how far the point stands from the line, times the line's length)
        let (ab, cd) = ((b.0 - a.0).hypot(b.1 - a.1), (d.0 - c.0).hypot(d.1 - c.1));
        let clear = |s: f64, length: f64| s.abs() > NEAR * length;
        return if clear(s1, ab) && clear(s2, ab) && clear(s3, cd) && clear(s4, cd) {
            Meeting::Through
        } else {
            Meeting::Apart(0.0)
        };
    }
    if (s1 == 0.0 && between(a, b, c))
        || (s2 == 0.0 && between(a, b, d))
        || (s3 == 0.0 && between(c, d, a))
        || (s4 == 0.0 && between(c, d, b))
    {
        return Meeting::Apart(0.0);
    }
    Meeting::Apart(
        point_to_line(a, c, d)
            .min(point_to_line(b, c, d))
            .min(point_to_line(c, a, b))
            .min(point_to_line(d, a, b)),
    )
}

/// Where a point stands against a shape's fill.
#[derive(Clone, Copy, PartialEq)]
enum Stand {
    Inside,
    Edge,
    Outside,
}

impl Outline {
    /// Its lines: each two points in a row, and for a closed one the last back to the first.
    fn lines(&self) -> impl Iterator<Item = (Point, Point)> + '_ {
        let count = self.points.len();
        let spans = if self.closed && count > 2 {
            count
        } else {
            count.saturating_sub(1)
        };
        (0..spans).map(move |i| (self.points[i], self.points[(i + 1) % count]))
    }

    /// Whether it bounds anything: closed, with three points at least.
    fn bounds_area(&self) -> bool {
        self.closed && self.points.len() > 2
    }
}

impl Shape {
    /// The shape of these outlines; a reach that is no positive number is none (0).
    pub fn new(outlines: Vec<Outline>, reach: f64) -> Shape {
        Shape {
            outlines,
            reach: positive_or(reach, 0.0),
        }
    }

    /// How far its stroke reaches outside its path.
    pub fn reach(&self) -> f64 {
        self.reach
    }

    /// A rectangle as a shape, for a thing whose path is not at hand.
    pub fn of_rect(rect: &Rect, reach: f64) -> Shape {
        let points = vec![
            (rect.left, rect.top),
            (rect.right, rect.top),
            (rect.right, rect.bottom),
            (rect.left, rect.bottom),
        ];
        Shape::new(
            vec![Outline {
                points,
                closed: true,
            }],
            reach,
        )
    }

    /// Whether every number is finite and there is a point at all.
    pub fn is_sound(&self) -> bool {
        self.points().next().is_some() && self.points().all(|p| p.0.is_finite() && p.1.is_finite())
    }

    fn points(&self) -> impl Iterator<Item = Point> + '_ {
        self.outlines.iter().flat_map(|o| o.points.iter().copied())
    }

    fn lines(&self) -> impl Iterator<Item = (Point, Point)> + '_ {
        self.outlines.iter().flat_map(|o| o.lines())
    }

    /// The rectangle it reaches, its stroke with it; none for a shape that is not sound.
    pub fn bounds(&self) -> Option<Rect> {
        if !self.is_sound() {
            return None;
        }
        let mut all = self.points();
        let first = all.next()?;
        let (mut l, mut t, mut r, mut b) = (first.0, first.1, first.0, first.1);
        for p in all {
            l = l.min(p.0);
            t = t.min(p.1);
            r = r.max(p.0);
            b = b.max(p.1);
        }
        // (finite points with a reach past f64's range reach no rectangle: an infinite one would make the whole list's
        // index refuse to build, and every shape's answer would be empty)
        Some(Rect {
            left: l - self.reach,
            top: t - self.reach,
            right: r + self.reach,
            bottom: b + self.reach,
        })
        .filter(Rect::is_sound)
    }

    /// Where p stands against the fill: on a line of it, or by how often the closed outlines wind round it.
    fn stand(&self, p: Point) -> Stand {
        let mut winding = 0i32;
        for outline in self.outlines.iter().filter(|o| o.bounds_area()) {
            for (a, b) in outline.lines() {
                let s = side(a, b, p);
                if s == 0.0 && between(a, b, p) {
                    return Stand::Edge;
                }
                if a.1 <= p.1 {
                    if b.1 > p.1 && s > 0.0 {
                        winding += 1;
                    }
                } else if b.1 <= p.1 && s < 0.0 {
                    winding -= 1;
                }
            }
        }
        // (an open path's line is an edge too: a point on it stands on the shape)
        for outline in self.outlines.iter().filter(|o| !o.bounds_area()) {
            if outline
                .lines()
                .any(|(a, b)| side(a, b, p) == 0.0 && between(a, b, p))
            {
                return Stand::Edge;
            }
        }
        if winding != 0 {
            Stand::Inside
        } else {
            Stand::Outside
        }
    }

    /// A point well inside the fill, when there is one to be found: on the level halfway through a band between two of
    /// its levels in a row - the tallest band first, the deepest there is to stand in - in the middle of the widest
    /// stretch of that level the fill covers.
    fn inner_point(&self) -> Option<Point> {
        let mut levels: Vec<f64> = self
            .outlines
            .iter()
            .filter(|o| o.bounds_area())
            .flat_map(|o| o.points.iter().map(|p| p.1))
            .collect();
        levels.sort_by(|a, b| a.total_cmp(b));
        levels.dedup();
        let mut bands: Vec<(f64, f64)> = levels.windows(2).map(|w| (w[0], w[1])).collect();
        bands.sort_by(|a, b| (b.1 - b.0).total_cmp(&(a.1 - a.0)));
        bands
            .into_iter()
            .find_map(|(top, bottom)| self.widest_on((top + bottom) / 2.0))
    }

    /// The middle of the widest stretch of the level y that the fill covers.
    fn widest_on(&self, y: f64) -> Option<Point> {
        // Where the level cuts the outlines, and which way each cut winds.
        let mut cuts: Vec<(f64, i32)> = Vec::new();
        for outline in self.outlines.iter().filter(|o| o.bounds_area()) {
            for (a, b) in outline.lines() {
                if (a.1 <= y) != (b.1 <= y) {
                    let x = a.0 + (y - a.1) / (b.1 - a.1) * (b.0 - a.0);
                    cuts.push((x, if b.1 > a.1 { 1 } else { -1 }));
                }
            }
        }
        cuts.sort_by(|a, b| a.0.total_cmp(&b.0));
        let mut winding = 0;
        let mut widest: Option<(f64, f64)> = None;
        for pair in cuts.windows(2) {
            winding += pair[0].1;
            let wide = pair[1].0 - pair[0].0;
            if winding != 0 && wide > 0.0 && widest.is_none_or(|(most, _)| wide > most) {
                widest = Some((wide, (pair[0].0 + pair[1].0) / 2.0));
            }
        }
        widest.map(|(_, x)| (x, y))
    }

    /// Whether p stands inside the fill, farther than [NEAR] from every line of the shape.
    fn holds_well(&self, p: Point) -> bool {
        self.stand(p) == Stand::Inside && self.lines().all(|(a, b)| point_to_line(p, a, b) > NEAR)
    }

    /// Whether a point of this shape's own - a corner, the middle of a line, a point of its fill - lies well inside
    /// other's fill.
    fn reaches_into(&self, other: &Shape) -> bool {
        let inside = |p: Point| other.holds_well(p);
        self.points().any(inside)
            || self
                .lines()
                .any(|(a, b)| inside(((a.0 + b.0) / 2.0, (a.1 + b.1) / 2.0)))
            || self.inner_point().is_some_and(inside)
    }

    /// Whether the two overlap. With [Touch::Apart] they must share more than an edge or a point: fills with a part in
    /// common, a line passing through the other, or - with strokes - less room between the paths than the strokes take
    /// (each by more than [NEAR]). With [Touch::Counts] meeting is enough: no more than [NEAR] between them. A shape
    /// that is not sound overlaps nothing.
    ///
    /// The answer of [Shape::overlaps_plain] - which holds every line against every line and every point against every
    /// line - worked out with less (2026-12-02: two curved things whose rectangles overlap took a millisecond and more,
    /// 13 seconds for 1,300 ovals):
    /// - a line farther from the other shape's rectangle than the strokes' room can neither cross it nor come within
    ///   that room of it, so it is held against nothing, and two lines whose rectangles stand that far apart are not
    ///   held against each other;
    /// - when every line of the one keeps clear of every line of the other (more than [NEAR] - the pairs not held are
    ///   farther still), an outline cannot pass from outside the other's fill to inside it: one point of each outline
    ///   says where all of it stands, and a fill that has a part in common with the other's has an outline of the one
    ///   inside the other. Two outlines that touch or cross go the plain way.
    pub fn overlaps(&self, other: &Shape, touch: Touch) -> bool {
        if !self.is_sound() || !other.is_sound() {
            return false;
        }
        let room = self.reach + other.reach;
        let near = room + NEAR;
        let (mine, theirs) = (self.lines_near(other, near), other.lines_near(self, near));
        let mut gap = f64::INFINITY;
        for &(a, b, box_ab) in &mine {
            for &(c, d, box_cd) in &theirs {
                if far_apart(&box_ab, &box_cd, near) {
                    continue;
                }
                match meeting(a, b, c, d) {
                    // (a line through the other: they overlap, whatever else is so)
                    Meeting::Through => return true,
                    Meeting::Apart(far) => gap = gap.min(far),
                }
            }
        }
        let lines_both = self.lines().next().is_some() && other.lines().next().is_some();
        if lines_both && gap > NEAR {
            if self.an_outline_well_inside(other) || other.an_outline_well_inside(self) {
                return true;
            }
        } else if self.reaches_into(other) || other.reaches_into(self) {
            return true;
        }
        // (a shape of one point has no line: its point against the other's lines - and, when neither has one, against
        // the other's points)
        if !lines_both {
            for p in self.points() {
                for (c, d) in other.lines() {
                    gap = gap.min(point_to_line(p, c, d));
                }
            }
            for p in other.points() {
                for (a, b) in self.lines() {
                    gap = gap.min(point_to_line(p, a, b));
                }
            }
            if gap.is_infinite() {
                for p in self.points() {
                    for q in other.points() {
                        gap = gap.min((p.0 - q.0).hypot(p.1 - q.1));
                    }
                }
            }
        }
        match touch {
            Touch::Counts => gap <= room + NEAR,
            Touch::Apart => gap < room - NEAR,
        }
    }

    /// Its lines that come within `near` of other's rectangle, each with its own rectangle.
    fn lines_near(&self, other: &Shape, near: f64) -> Vec<(Point, Point, Rect)> {
        let Some(there) = other.bounds() else {
            return Vec::new();
        };
        self.lines()
            .map(|(a, b)| (a, b, Rect::new(a.0, a.1, b.0, b.1)))
            .filter(|(_, _, line)| !far_apart(line, &there, near))
            .collect()
    }

    /// Whether the first point of one of its outlines lies well inside other's fill (as [Shape::holds_well] says).
    fn an_outline_well_inside(&self, other: &Shape) -> bool {
        self.outlines
            .iter()
            .filter_map(|o| o.points.first())
            .any(|&p| other.holds_well(p))
    }

    /// [Shape::overlaps] the plain way: every line against every line, every point against every line - kept for the
    /// tests to hold the quicker way against.
    #[cfg(test)]
    pub(crate) fn overlaps_plain(&self, other: &Shape, touch: Touch) -> bool {
        if !self.is_sound() || !other.is_sound() {
            return false;
        }
        let room = self.reach + other.reach;
        let mut through = false;
        let mut gap = f64::INFINITY;
        for (a, b) in self.lines() {
            for (c, d) in other.lines() {
                match meeting(a, b, c, d) {
                    Meeting::Through => through = true,
                    Meeting::Apart(far) => gap = gap.min(far),
                }
            }
        }
        if through || self.reaches_into(other) || other.reaches_into(self) {
            return true;
        }
        // (a shape of one point has no line: its point against the other's lines - and, when neither has one, against
        // the other's points)
        if gap.is_infinite() {
            for p in self.points() {
                for (c, d) in other.lines() {
                    gap = gap.min(point_to_line(p, c, d));
                }
            }
            for p in other.points() {
                for (a, b) in self.lines() {
                    gap = gap.min(point_to_line(p, a, b));
                }
            }
        }
        if gap.is_infinite() {
            for p in self.points() {
                for q in other.points() {
                    gap = gap.min((p.0 - q.0).hypot(p.1 - q.1));
                }
            }
        }
        match touch {
            Touch::Counts => gap <= room + NEAR,
            Touch::Apart => gap < room - NEAR,
        }
    }
}

/// Whether two rectangles stand more than `near` apart along one direction or the other (and so more than that apart).
fn far_apart(a: &Rect, b: &Rect, near: f64) -> bool {
    a.left - b.right > near || b.left - a.right > near || a.top - b.bottom > near || b.top - a.bottom > near
}

/// The shapes that are sound, by their places in the list, and an index over the rectangles they reach: a thing of the
/// index is a place in that list of places.
fn reach_index(shapes: &[Shape]) -> Option<(Vec<u32>, Index)> {
    let (sound, rects): (Vec<u32>, Vec<Rect>) = shapes
        .iter()
        .enumerate()
        // (each rectangle grown by NEAR: Touch::Counts holds two shapes as meeting up to NEAR apart, and two rectangles
        // the rounding of a millionth apart must not be dropped before the shapes are held)
        .filter_map(|(i, shape)| shape.bounds().map(|rect| rect.grown(NEAR)).filter(Rect::is_sound).map(|rect| (i as u32, rect)))
        .unzip();
    Index::build(rects).ok().map(|index| (sound, index))
}

/// Every two of these shapes that overlap, each pair once with its smaller place first, the pairs in order: the
/// rectangles they reach are asked first (an index over them), and only the pairs those leave are held shape against
/// shape. A shape that is not sound is in no pair.
pub fn overlapping_pairs(shapes: &[Shape], touch: Touch) -> Vec<(u32, u32)> {
    let Some((sound, index)) = reach_index(shapes) else {
        return Vec::new();
    };
    let near: Vec<(u32, u32)> = index
        .pairs(Touch::Counts)
        .into_iter()
        .map(|(a, b)| (sound[a as usize], sound[b as usize]))
        .collect();
    let held = |part: &[(u32, u32)]| -> Vec<(u32, u32)> {
        part.iter()
            .copied()
            .filter(|&(a, b)| shapes[a as usize].overlaps(&shapes[b as usize], touch))
            .collect()
    };
    // (2026-12-02) Many pairs are shared out among the processor's threads - each pair is held on its own, nothing is
    // written but each part's own list, and the lists are put together in their order: the same answer as one thread's.
    let threads = std::thread::available_parallelism().map_or(1, |n| n.get()).min(MOST_THREADS);
    let mut pairs = if threads > 1 && near.len() >= PAIRS_A_THREAD * 2 {
        let part = near.len().div_ceil(threads);
        std::thread::scope(|scope| {
            let parts: Vec<_> = near.chunks(part).map(|p| scope.spawn(move || held(p))).collect();
            let mut all = Vec::new();
            for p in parts {
                match p.join() {
                    Ok(found) => all.extend(found),
                    Err(why) => std::panic::resume_unwind(why),
                }
            }
            all
        })
    } else {
        held(&near)
    };
    pairs.sort_unstable();
    pairs
}

/// The most threads [overlapping_pairs] shares its pairs among.
const MOST_THREADS: usize = 8;
/// Fewer pairs than twice this are held on the calling thread alone: starting threads would cost more than it saves.
const PAIRS_A_THREAD: usize = 256;

/// The shapes one of them - the one at `of` - overlaps, smallest place first: the rectangles asked first, as
/// [overlapping_pairs]. None for a place past the list, or a shape that is not sound.
pub fn overlapping(shapes: &[Shape], of: usize, touch: Touch) -> Vec<u32> {
    let Some(bounds) = shapes.get(of).and_then(|s| s.bounds()) else {
        return Vec::new();
    };
    let Some((sound, index)) = reach_index(shapes) else {
        return Vec::new();
    };
    index
        .touching(&bounds, Touch::Counts)
        .into_iter()
        .map(|at| sound[at as usize])
        .filter(|&i| i as usize != of && shapes[of].overlaps(&shapes[i as usize], touch))
        .collect()
}

#[cfg(test)]
mod tests;
