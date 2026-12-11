//! The reading order of a page's items: the XY cut. The items are cut apart along the widest empty band between them -
//! across the page (between rows) or down it (between columns) - at every band of that width at once, and each part is
//! cut again; rows are read top to bottom, columns left to right in horizontal text and right to left in vertical. In
//! horizontal text a band between rows nearly as wide as the gutter goes first where the rows part into columns unevenly
//! (a grid of pictures and texts is read row by row). What no band parts is read from its reading corner.

use crate::{Block, Content, Direction, Rect};

/// The narrowest empty band that parts items, in points.
const MIN_GAP: f64 = 1.0;
/// How near two items' reading corners stand to be read as one line, in points.
const SAME_LINE: f64 = 2.0;
/// How wide a band between rows must be, as a share of the gutter's width, to go first where the rows part into
/// columns unevenly.
const ROW_GUTTER_SHARE: f64 = 2.0 / 3.0;
/// The deepest the cutting goes; past it, the reading corner.
const MOST_DEPTH: usize = 64;
/// An empty painted item of at least this share of its page holds the place of a figure, and is read in its place (one
/// made for a picture does at any size).
const PLACEHOLDER_SHARE: f64 = 0.04;
/// What holds no text and covers at least this share of its page is a background, and is not read.
const BACKGROUND_SHARE: f64 = 0.5;

fn area(r: &Rect) -> f64 {
    (r.right - r.left).max(0.0) * (r.bottom - r.top).max(0.0)
}

/// Whether a block is read on its page (page: where that page stands).
pub(crate) fn is_read(b: &Block, page: &Rect) -> bool {
    if !b.counted || b.page.is_none() || !b.rect.is_sound() {
        return false;
    }
    let share = area(&b.rect) / area(page).max(f64::MIN_POSITIVE);
    match b.content {
        Content::Text => b.chars > 0,
        Content::Image => share < BACKGROUND_SHARE,
        Content::Empty => b.painted && share < BACKGROUND_SHARE && (b.for_a_picture || share >= PLACEHOLDER_SHARE),
    }
}

/// Which way a page reads: the way most of its text characters run (a frame's turn is no part of it).
pub(crate) fn direction_of(blocks: &[&Block]) -> Direction {
    let (mut across, mut down) = (0usize, 0usize);
    for b in blocks.iter().filter(|b| b.content == Content::Text) {
        match b.direction {
            Direction::Horizontal => across += b.chars,
            Direction::Vertical => down += b.chars,
        }
    }
    if down > across { Direction::Vertical } else { Direction::Horizontal }
}

/// A story's later frame read before its earlier one is moved to just after it: the text runs that way whatever the
/// frames' places. frame: a read block's story and its place among the story's frames.
pub(crate) fn follow_threads(ids: &mut Vec<u32>, frame: impl Fn(u32) -> Option<(u32, u32)>) {
    let mut frames: Vec<(u32, u32, u32)> = ids.iter().filter_map(|id| frame(*id).map(|(story, n)| (story, n, *id))).collect();
    frames.sort_unstable();
    for k in 1..frames.len() {
        let (story, n, id) = frames[k];
        let (before_story, before_n, before) = frames[k - 1];
        if before_story != story || before_n + 1 != n {
            continue;
        }
        let at = |x: u32, ids: &[u32]| ids.iter().position(|i| *i == x);
        if let (Some(i), Some(j)) = (at(id, ids), at(before, ids))
            && i < j
        {
            ids.remove(i);
            ids.insert(j, id);
        }
    }
}

/// The Articles panel's order put first: each article's members in turn (a member that is a group brings the read
/// items in it, in their order), then what no article names, in its order. The ids moved, returned.
pub(crate) fn follow_articles(ids: &mut Vec<u32>, articles: &[Vec<u32>], group: impl Fn(u32) -> Option<u32>) -> Vec<u32> {
    let mut first: Vec<u32> = Vec::new();
    for member in articles.iter().flatten() {
        let brought: Vec<u32> = if ids.contains(member) {
            vec![*member]
        } else {
            ids.iter().copied().filter(|id| group(*id) == Some(*member)).collect()
        };
        for id in brought {
            if !first.contains(&id) {
                first.push(id);
            }
        }
    }
    if !first.is_empty() {
        let rest: Vec<u32> = ids.iter().copied().filter(|id| !first.contains(id)).collect();
        *ids = first.iter().copied().chain(rest).collect();
    }
    first
}

/// The ids of a page's read blocks in their reading order, the page's text running direction.
pub(crate) fn page_order(blocks: &[&Block], direction: Direction) -> Vec<u32> {
    let items: Vec<(u32, Rect)> = blocks.iter().map(|b| (b.id, cut_place(b, blocks))).collect();
    let mut out = Vec::with_capacity(items.len());
    cut(items, direction, 0, &mut out);
    out
}

/// Where a block stands for the cut: a painted box behind read items no further than they reach - it holds them
/// together, but its paint is the page's design, and may run on over a gutter.
fn cut_place(b: &Block, blocks: &[&Block]) -> Rect {
    if b.content != Content::Empty {
        return b.rect;
    }
    let within = |x: &Rect| x.left >= b.rect.left - 0.5 && x.top >= b.rect.top - 0.5 && x.right <= b.rect.right + 0.5 && x.bottom <= b.rect.bottom + 0.5;
    blocks
        .iter()
        .filter(|x| x.id != b.id && x.content != Content::Empty && within(&x.rect))
        .map(|x| x.rect)
        .reduce(|a, x| Rect::new(a.left.min(x.left), a.top.min(x.top), a.right.max(x.right), a.bottom.max(x.bottom)))
        .unwrap_or(b.rect)
}

/// Where the widest empty bands between spans lie: their width, and the middle of each band of that width.
fn widest_bands(items: &[(u32, Rect)], span: fn(&Rect) -> (f64, f64)) -> Option<(f64, Vec<f64>)> {
    let bands = bands(items, span);
    let widest = bands.iter().map(|b| b.1 - b.0).fold(f64::NEG_INFINITY, f64::max);
    if bands.is_empty() {
        return None;
    }
    Some((widest, bands.iter().filter(|b| b.1 - b.0 >= widest - 1e-9).map(|b| (b.0 + b.1) / 2.0).collect()))
}

/// The empty bands between spans: where each begins and ends.
fn bands(items: &[(u32, Rect)], span: fn(&Rect) -> (f64, f64)) -> Vec<(f64, f64)> {
    let mut spans: Vec<(f64, f64)> = items.iter().map(|(_, r)| span(r)).collect();
    spans.sort_by(|a, b| a.0.total_cmp(&b.0));
    let Some(first) = spans.first() else { return Vec::new() };
    let mut reach = first.1;
    let mut out = Vec::new();
    for s in &spans[1..] {
        if s.0 - reach >= MIN_GAP {
            out.push((reach, s.0));
        }
        reach = reach.max(s.1);
    }
    out
}

/// Whether the rows cut at the middles given part into columns alike: gutters at least so wide, as many, in the same
/// places.
fn even_rows(items: &[(u32, Rect)], at: &[f64], least: f64) -> bool {
    let mut rows: Vec<Vec<(u32, Rect)>> = vec![Vec::new(); at.len() + 1];
    for item in items {
        rows[at.iter().filter(|a| **a < item.1.top).count()].push(*item);
    }
    let gutters: Vec<Vec<(f64, f64)>> =
        rows.iter().map(|row| bands(row, columns).into_iter().filter(|g| g.1 - g.0 >= least - 1e-9).collect()).collect();
    gutters.windows(2).all(|w| w[0].len() == w[1].len() && w[0].iter().zip(&w[1]).all(|(a, b)| a.0 < b.1 && b.0 < a.1))
}

fn rows(r: &Rect) -> (f64, f64) {
    (r.top, r.bottom)
}

fn columns(r: &Rect) -> (f64, f64) {
    (r.left, r.right)
}

fn cut(items: Vec<(u32, Rect)>, direction: Direction, depth: usize, out: &mut Vec<u32>) {
    if items.len() <= 1 || depth >= MOST_DEPTH {
        corner(items, direction, out);
        return;
    }
    let by_rows = match (widest_bands(&items, rows), widest_bands(&items, columns)) {
        (None, None) => {
            corner(items, direction, out);
            return;
        }
        (Some(r), None) => Some(r).map(|r| (true, r.1)),
        (None, Some(c)) => Some(c).map(|c| (false, c.1)),
        (Some(r), Some(c)) => {
            let rows_first = r.0 > c.0 + 1e-9
                || ((r.0 - c.0).abs() <= 1e-9 && direction == Direction::Horizontal)
                || (direction == Direction::Horizontal && r.0 >= c.0 * ROW_GUTTER_SHARE && !even_rows(&items, &r.1, r.0));
            Some(if rows_first { (true, r.1) } else { (false, c.1) })
        }
    };
    let Some((by_rows, at)) = by_rows else { return };
    let mut parts: Vec<Vec<(u32, Rect)>> = vec![Vec::new(); at.len() + 1];
    for item in items {
        let start = if by_rows { item.1.top } else { item.1.left };
        parts[at.iter().filter(|a| **a < start).count()].push(item);
    }
    if !by_rows && direction == Direction::Vertical {
        parts.reverse();
    }
    for part in parts {
        cut(part, direction, depth + 1, out);
    }
}

/// Items no band parts, read from their reading corner: in horizontal text top then left, in vertical text right then
/// top - corners within SAME_LINE of a line's first read as that line.
fn corner(mut items: Vec<(u32, Rect)>, direction: Direction, out: &mut Vec<u32>) {
    let line = |r: &Rect| if direction == Direction::Horizontal { r.top } else { -r.right };
    let along = |r: &Rect| if direction == Direction::Horizontal { r.left } else { r.top };
    items.sort_by(|a, b| line(&a.1).total_cmp(&line(&b.1)).then(along(&a.1).total_cmp(&along(&b.1))).then(a.0.cmp(&b.0)));
    let mut i = 0;
    while i < items.len() {
        let first = line(&items[i].1);
        let mut j = i + 1;
        while j < items.len() && line(&items[j].1) - first <= SAME_LINE {
            j += 1;
        }
        items[i..j].sort_by(|a, b| along(&a.1).total_cmp(&along(&b.1)).then(a.0.cmp(&b.0)));
        i = j;
    }
    out.extend(items.iter().map(|(id, _)| *id));
}
