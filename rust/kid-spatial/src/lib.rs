//! A spatial index over rectangles: many things each standing in a rectangle - page items by their bounds - and the
//! questions asked of where they stand. Which touch a place, lie inside it, cover it, stand nearest to it; which touch
//! each other; which lie on top of each other; which hang out of a boundary.
//!
//! The index is built once from all the rectangles (a packed R-tree: sort-tile-recursive) and then only read; a thing
//! is named by its place in the list it was built from. Every answer comes in one fixed order, so two runs over the
//! same things say the same.
//!
//! Where a rectangle is too rough an answer - two round things whose rectangles overlap and which do not - the module
//! [shape] holds one thing against another by its outline, its stroke with it.
//!
//! SHARED: Kohaku MCP for Adobe InDesign holds this crate; another plug-in borrows it (its Rust half links it by path), so
//! a change here changes what another plug-in finds too.
//!
//! Coordinates are whatever the caller's are (InDesign's: y grows downward); the index asks only that left is not past
//! right and top not past bottom, which [Rect::new] sees to, and that every number is finite.

#![forbid(unsafe_code)]

pub mod shape;

use std::cmp::Ordering;
use std::collections::BinaryHeap;

/// How many things a leaf holds, and how many nodes a node.
const FAN: usize = 16;

/// A measure the caller gave - a tolerance, how far a stroke reaches: itself when it is a finite number above 0, else
/// otherwise.
pub(crate) fn positive_or(given: f64, otherwise: f64) -> f64 {
    if given.is_finite() && given > 0.0 {
        given
    } else {
        otherwise
    }
}

/// A rectangle with its sides along the axes. A line or a point is one with no width or no height.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Rect {
    pub left: f64,
    pub top: f64,
    pub right: f64,
    pub bottom: f64,
}

/// Whether two rectangles that only share an edge or a corner count as touching.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Touch {
    /// They do: an edge or a corner in common is enough.
    Counts,
    /// They do not: the two must share more than their boundary.
    Apart,
}

/// Where a thing stands against a boundary.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Place {
    /// Wholly inside it (on its edge counts as inside).
    Inside,
    /// Partly inside, partly out.
    Crossing,
    /// Wholly outside it.
    Outside,
}

impl Rect {
    /// The rectangle through two corners, whichever two. A number that is none (NaN) stays none - the rectangle is
    /// then not sound - where min and max would have dropped it for the other corner's.
    pub fn new(x1: f64, y1: f64, x2: f64, y2: f64) -> Rect {
        fn ordered(a: f64, b: f64) -> (f64, f64) {
            if a <= b {
                (a, b)
            } else if b < a {
                (b, a)
            } else {
                (f64::NAN, f64::NAN)
            }
        }
        let (left, right) = ordered(x1, x2);
        let (top, bottom) = ordered(y1, y2);
        Rect {
            left,
            top,
            right,
            bottom,
        }
    }

    /// Whether all four numbers are finite and in order.
    pub fn is_sound(&self) -> bool {
        self.left.is_finite()
            && self.top.is_finite()
            && self.right.is_finite()
            && self.bottom.is_finite()
            && self.left <= self.right
            && self.top <= self.bottom
    }

    /// Whether the two touch.
    pub fn touches(&self, other: &Rect, touch: Touch) -> bool {
        match touch {
            Touch::Counts => {
                self.left <= other.right
                    && other.left <= self.right
                    && self.top <= other.bottom
                    && other.top <= self.bottom
            }
            Touch::Apart => {
                self.left < other.right
                    && other.left < self.right
                    && self.top < other.bottom
                    && other.top < self.bottom
            }
        }
    }

    /// Whether other lies wholly inside this one (on its edge counts).
    pub fn holds(&self, other: &Rect) -> bool {
        self.left <= other.left
            && other.right <= self.right
            && self.top <= other.top
            && other.bottom <= self.bottom
    }

    /// The gap between the two: 0 when they touch.
    pub fn gap(&self, other: &Rect) -> f64 {
        let dx = (self.left - other.right)
            .max(other.left - self.right)
            .max(0.0);
        let dy = (self.top - other.bottom)
            .max(other.top - self.bottom)
            .max(0.0);
        dx.hypot(dy)
    }

    /// Where this one stands against a boundary.
    pub fn place_in(&self, boundary: &Rect) -> Place {
        // Crossing: some of it - as much as it has: an area, or for a line a length - lies inside. A line along the
        // boundary's edge that runs out past it is that (its part on the edge is inside); a box that only meets the
        // edge from outside is not (what it has inside is an edge, no area).
        let across = |a1: f64, a2: f64, b1: f64, b2: f64| {
            if a1 < a2 {
                a1 < b2 && b1 < a2
            } else {
                b1 <= a1 && a1 <= b2
            }
        };
        if boundary.holds(self) {
            Place::Inside
        } else if (self.left < self.right || self.top < self.bottom)
            && across(self.left, self.right, boundary.left, boundary.right)
            && across(self.top, self.bottom, boundary.top, boundary.bottom)
        {
            Place::Crossing
        } else {
            Place::Outside
        }
    }

    /// Whether the four sides each agree with other's within tolerance.
    pub fn same_as(&self, other: &Rect, tolerance: f64) -> bool {
        (self.left - other.left).abs() <= tolerance
            && (self.top - other.top).abs() <= tolerance
            && (self.right - other.right).abs() <= tolerance
            && (self.bottom - other.bottom).abs() <= tolerance
    }

    fn grown(&self, by: f64) -> Rect {
        Rect {
            left: self.left - by,
            top: self.top - by,
            right: self.right + by,
            bottom: self.bottom + by,
        }
    }

    fn joined(&self, other: &Rect) -> Rect {
        Rect {
            left: self.left.min(other.left),
            top: self.top.min(other.top),
            right: self.right.max(other.right),
            bottom: self.bottom.max(other.bottom),
        }
    }

    fn middle(&self) -> (f64, f64) {
        (
            (self.left + self.right) / 2.0,
            (self.top + self.bottom) / 2.0,
        )
    }
}

/// Why an index could not be built.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum BuildError {
    /// The rectangle at this place is not sound ([Rect::is_sound]).
    Unsound(usize),
    /// More things than a u32 can name.
    TooMany,
}

/// A thing found near a place: which, and how far.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Near {
    pub id: u32,
    pub distance: f64,
}

#[derive(Clone, Copy)]
struct Node {
    rect: Rect,
    first: u32,
    count: u32,
}

/// The index. Built once, then read.
pub struct Index {
    rects: Vec<Rect>,
    /// The things in the leaves' order.
    order: Vec<u32>,
    /// The first level the leaves (their children are places in order); each level above holds nodes of the one below.
    levels: Vec<Vec<Node>>,
}

/// What a slot of the nearest search holds.
#[derive(Clone, Copy)]
enum Held {
    /// A node still to open: its level, and its place in it.
    Node { level: usize, at: u32 },
    /// A thing found.
    Thing(u32),
}

/// One slot of the nearest search: what it holds, and how far that stands from the place asked.
#[derive(Clone, Copy)]
struct Slot {
    distance: f64,
    held: Held,
}

impl Slot {
    fn is_thing(&self) -> bool {
        matches!(self.held, Held::Thing(_))
    }

    /// What tells it from another at one distance: a node's place in its level, a thing's name.
    fn at(&self) -> u32 {
        match self.held {
            Held::Node { at, .. } | Held::Thing(at) => at,
        }
    }
}

impl PartialEq for Slot {
    fn eq(&self, other: &Slot) -> bool {
        self.cmp(other) == Ordering::Equal
    }
}

impl Eq for Slot {}

impl PartialOrd for Slot {
    fn partial_cmp(&self, other: &Slot) -> Option<Ordering> {
        Some(self.cmp(other))
    }
}

impl Ord for Slot {
    /// The heap gives its greatest first, so the nearest is the greatest: the smaller distance; at one distance a node
    /// before a thing (every node that can hold a thing as near is opened first), and then the smaller place.
    fn cmp(&self, other: &Slot) -> Ordering {
        other
            .distance
            .total_cmp(&self.distance)
            .then_with(|| self.is_thing().cmp(&other.is_thing()).reverse())
            .then_with(|| other.at().cmp(&self.at()))
    }
}

/// The places 0..count put in the order sort-tile-recursive packs them: slices by x, each slice by y.
fn tiled(count: usize, middle: impl Fn(usize) -> (f64, f64)) -> Vec<usize> {
    let mut places: Vec<usize> = (0..count).collect();
    places.sort_by(|&a, &b| middle(a).0.total_cmp(&middle(b).0).then(a.cmp(&b)));
    let groups = count.div_ceil(FAN);
    let slices = (groups as f64).sqrt().ceil() as usize;
    let slice = slices.max(1) * FAN;
    for part in places.chunks_mut(slice) {
        part.sort_by(|&a, &b| middle(a).1.total_cmp(&middle(b).1).then(a.cmp(&b)));
    }
    places
}

/// The nodes over count children taken FAN at a time, in order: each node's rectangle the one that holds its
/// children's.
fn nodes_over(count: usize, rect_of: impl Fn(usize) -> Rect) -> Vec<Node> {
    (0..count)
        .step_by(FAN)
        .map(|first| {
            let end = (first + FAN).min(count);
            let rect =
                (first + 1..end).fold(rect_of(first), |all, child| all.joined(&rect_of(child)));
            Node {
                rect,
                first: first as u32,
                count: (end - first) as u32,
            }
        })
        .collect()
}

impl Index {
    /// The index of these rectangles; a thing's name is its place in the list.
    pub fn build(rects: Vec<Rect>) -> Result<Index, BuildError> {
        // (a leaf's first place and its count are each a u32: room for the last leaf's)
        if rects.len() > u32::MAX as usize - FAN {
            return Err(BuildError::TooMany);
        }
        if let Some(bad) = rects.iter().position(|r| !r.is_sound()) {
            return Err(BuildError::Unsound(bad));
        }
        let order: Vec<u32> = tiled(rects.len(), |i| rects[i].middle())
            .into_iter()
            .map(|i| i as u32)
            .collect();
        let mut levels: Vec<Vec<Node>> = Vec::new();
        if !order.is_empty() {
            levels.push(nodes_over(order.len(), |place| {
                rects[order[place] as usize]
            }));
            while levels[levels.len() - 1].len() > 1 {
                let below = levels.len() - 1;
                // The level below put in tiles' order, so that a node's children stand side by side in it.
                let places = tiled(levels[below].len(), |i| levels[below][i].rect.middle());
                let sorted: Vec<Node> = places.iter().map(|&i| levels[below][i]).collect();
                let above = nodes_over(sorted.len(), |place| sorted[place].rect);
                levels[below] = sorted;
                levels.push(above);
            }
        }
        Ok(Index {
            rects,
            order,
            levels,
        })
    }

    /// How many things it holds.
    pub fn len(&self) -> usize {
        self.rects.len()
    }

    pub fn is_empty(&self) -> bool {
        self.rects.is_empty()
    }

    /// A thing's rectangle.
    pub fn rect(&self, id: u32) -> Option<Rect> {
        self.rects.get(id as usize).copied()
    }

    /// Walks down from the root: into every node may_hold says yes to, handing each thing under them to found.
    fn walk(&self, may_hold: &impl Fn(&Rect) -> bool, found: &mut impl FnMut(u32)) {
        let Some(top) = self.levels.len().checked_sub(1) else {
            return;
        };
        let mut open: Vec<(usize, u32)> = vec![(top, 0)];
        while let Some((level, at)) = open.pop() {
            let node = &self.levels[level][at as usize];
            if !may_hold(&node.rect) {
                continue;
            }
            let children = node.first..node.first + node.count;
            if level == 0 {
                for place in children {
                    found(self.order[place as usize]);
                }
            } else {
                open.extend(children.map(|child| (level - 1, child)));
            }
        }
    }

    fn sorted(mut ids: Vec<u32>) -> Vec<u32> {
        ids.sort_unstable();
        ids
    }

    /// The things that touch place, smallest name first.
    pub fn touching(&self, place: &Rect, touch: Touch) -> Vec<u32> {
        let mut ids = Vec::new();
        // (A node is asked as its things are: it holds each of them whole, so it touches whatever one of them does.)
        self.walk(&|node| node.touches(place, touch), &mut |id| {
            if self.rects[id as usize].touches(place, touch) {
                ids.push(id);
            }
        });
        Index::sorted(ids)
    }

    /// The things that lie wholly inside place, smallest name first.
    pub fn within(&self, place: &Rect) -> Vec<u32> {
        let mut ids = Vec::new();
        self.walk(&|node| node.touches(place, Touch::Counts), &mut |id| {
            if place.holds(&self.rects[id as usize]) {
                ids.push(id);
            }
        });
        Index::sorted(ids)
    }

    /// The things place lies wholly inside, smallest name first.
    pub fn covering(&self, place: &Rect) -> Vec<u32> {
        let mut ids = Vec::new();
        self.walk(&|node| node.holds(place), &mut |id| {
            if self.rects[id as usize].holds(place) {
                ids.push(id);
            }
        });
        Index::sorted(ids)
    }

    /// The things nearest to place - at most most of them, none farther than reach - nearest first, and at one
    /// distance the smaller name first. A thing that touches place is at distance 0.
    pub fn nearest(&self, place: &Rect, most: usize, reach: f64) -> Vec<Near> {
        let mut found = Vec::new();
        let Some(top) = self.levels.len().checked_sub(1) else {
            return found;
        };
        if most == 0 || reach.is_nan() || !place.is_sound() {
            return found;
        }
        let mut heap = BinaryHeap::new();
        heap.push(Slot {
            distance: self.levels[top][0].rect.gap(place),
            held: Held::Node { level: top, at: 0 },
        });
        while let Some(slot) = heap.pop() {
            if slot.distance > reach {
                break;
            }
            let (level, at) = match slot.held {
                Held::Thing(id) => {
                    found.push(Near {
                        id,
                        distance: slot.distance,
                    });
                    if found.len() == most {
                        break;
                    }
                    continue;
                }
                Held::Node { level, at } => (level, at),
            };
            let node = &self.levels[level][at as usize];
            for child in node.first..node.first + node.count {
                let (rect, held) = if level == 0 {
                    let id = self.order[child as usize];
                    (&self.rects[id as usize], Held::Thing(id))
                } else {
                    (
                        &self.levels[level - 1][child as usize].rect,
                        Held::Node {
                            level: level - 1,
                            at: child,
                        },
                    )
                };
                heap.push(Slot {
                    distance: rect.gap(place),
                    held,
                });
            }
        }
        found
    }

    /// Every two things that touch each other, each pair once with its smaller name first, the pairs in order.
    pub fn pairs(&self, touch: Touch) -> Vec<(u32, u32)> {
        let mut pairs = Vec::new();
        for (i, rect) in self.rects.iter().enumerate() {
            let i = i as u32;
            for j in self.touching(rect, touch) {
                if j > i {
                    pairs.push((i, j));
                }
            }
        }
        pairs
    }

    /// The things that stand in the same place: groups of two or more whose four sides agree within tolerance - each
    /// group smallest name first, the groups by their first name. Agreement is passed along: a with b and b with c
    /// make one group of the three.
    pub fn duplicates(&self, tolerance: f64) -> Vec<Vec<u32>> {
        let tolerance = positive_or(tolerance, 0.0);
        let mut group: Vec<u32> = (0..self.rects.len() as u32).collect();
        fn head(group: &mut [u32], mut of: u32) -> u32 {
            while group[of as usize] != of {
                group[of as usize] = group[group[of as usize] as usize];
                of = group[of as usize];
            }
            of
        }
        for (i, rect) in self.rects.iter().enumerate() {
            let i = i as u32;
            for j in self.touching(&rect.grown(tolerance), Touch::Counts) {
                if j > i && rect.same_as(&self.rects[j as usize], tolerance) {
                    let (a, b) = (head(&mut group, i), head(&mut group, j));
                    if a != b {
                        // (the smaller name leads, so a group is known by its first thing)
                        group[a.max(b) as usize] = a.min(b);
                    }
                }
            }
        }
        let mut groups: Vec<Vec<u32>> = vec![Vec::new(); self.rects.len()];
        for id in 0..self.rects.len() as u32 {
            let lead = head(&mut group, id);
            groups[lead as usize].push(id);
        }
        groups.into_iter().filter(|g| g.len() > 1).collect()
    }

    /// The things that are not wholly inside boundary, smallest name first: the ones that cross its edge, and with
    /// outside_too the ones that lie wholly outside it as well.
    pub fn leaving(&self, boundary: &Rect, outside_too: bool) -> Vec<u32> {
        let mut ids = Vec::new();
        for (i, rect) in self.rects.iter().enumerate() {
            match rect.place_in(boundary) {
                Place::Inside => {}
                Place::Crossing => ids.push(i as u32),
                Place::Outside => {
                    if outside_too {
                        ids.push(i as u32);
                    }
                }
            }
        }
        ids
    }
}

#[cfg(test)]
mod tests;
