//! What each item is for, from evidence: where it stands against its page and the figures near it, how much text it
//! holds and how large, whether it carries InDesign's page number, its group, and the words of its style's name. A
//! style's name is strong evidence but never the only evidence: when the layout says the same, the answer is sure;
//! when only one of them speaks, likely; when they disagree, the name's answer is a guess.

use std::collections::HashMap;

use crate::{Block, Certainty, Content, Page, Rect, Role};

/// The farthest a caption stands from its figure, in points.
const CAPTION_REACH: f64 = 24.0;
/// The farthest a text named a caption is paired with a figure, in points.
const NAMED_CAPTION_REACH: f64 = 72.0;
const CAPTION_MOST_CHARS: usize = 300;
const CAPTION_MOST_PARAGRAPHS: usize = 4;
/// A folio stands within this share of its page's height from the top or the foot.
const FOLIO_EDGE: f64 = 0.10;
/// A running head stands within this share of its page's height from the top or the foot.
const RUNNING_EDGE: f64 = 0.08;
/// ... and lies wholly within this share of it, from that edge: a tall frame whose top is near the page's top is no running
/// head (a vertical line of verse set from the top down).
const RUNNING_DEPTH: f64 = 0.15;
const RUNNING_MOST_CHARS: usize = 40;
/// A running head is set no larger than this many times the body's size.
const RUNNING_MOST_SCALE: f64 = 1.1;
/// How near two running heads' places on their pages are, in points; and how near two figures stand to a caption for
/// its place against them (below, above, beside, on) to choose between them.
const SAME_PLACE: f64 = 2.0;
/// How much nearer a figure counts on the side of it a page sets its captions on, in points.
const SIDE_HABIT: f64 = 8.0;
const HEADING_MOST_CHARS: usize = 80;
/// A heading is set at least this many times the body's size.
const HEADING_SCALE: f64 = 1.3;
const BODY_LEAST_CHARS: usize = 200;
/// A text frame of no more characters than this that is not a folio is an ornament (a large initial, a number) - unless
/// they are all letters: two letters are a word (a two-character title in Japanese).
const ORNAMENT_MOST_CHARS: usize = 2;
/// A folio's text: digits only, no more than this many.
const FOLIO_MOST_DIGITS: usize = 4;
/// What covers at least this share of its page is its background.
const BACKGROUND_SHARE: f64 = 0.5;

/// Words in a style's name that say nothing of a role.
const SAYS_NOTHING: [&str; 2] = ["header", "ヘッダー"];
/// The words of a style's name that say what its text is for, the first match deciding.
const NAMES: [(Role, &[&str]); 6] = [
    (Role::RunningHead, &["柱", "running", "footer", "フッター"]),
    (Role::Folio, &["ノンブル", "folio", "page number", "pagenumber", "ページ番号"]),
    (Role::Caption, &["キャプション", "caption"]),
    (Role::Sidebar, &["囲み", "sidebar", "callout", "コールアウト", "box"]),
    (Role::Heading, &["見出し", "タイトル", "head", "title"]),
    (Role::Body, &["本文", "body"]),
];

/// What the reading made of an item's role.
pub(crate) struct Found {
    pub role: Role,
    pub caption_of: Option<u32>,
    pub certainty: Certainty,
    pub why: String,
}

struct Layout {
    role: Role,
    caption_of: Option<u32>,
    certainty: Certainty,
    evidence: Vec<String>,
}

impl Layout {
    fn new(role: Role, certainty: Certainty, evidence: Vec<String>) -> Self {
        Layout { role, caption_of: None, certainty, evidence }
    }
}

fn named(style: &str) -> Option<Role> {
    // "Header" names a page's running head in one document and its headline in the next: it says nothing (nor is it a
    // "head")
    let style = SAYS_NOTHING.iter().fold(style.to_lowercase(), |s, w| s.replace(w, " "));
    NAMES.iter().find(|(_, words)| words.iter().any(|w| style.contains(w))).map(|(role, _)| *role)
}

fn area(r: &Rect) -> f64 {
    (r.right - r.left).max(0.0) * (r.bottom - r.top).max(0.0)
}

fn gap(a: &Rect, b: &Rect) -> f64 {
    let across = (b.left - a.right).max(a.left - b.right).max(0.0);
    let down = (b.top - a.bottom).max(a.top - b.bottom).max(0.0);
    across.hypot(down)
}

fn inside(outer: &Rect, inner: &Rect) -> bool {
    inner.left >= outer.left - 0.5 && inner.top >= outer.top - 0.5 && inner.right <= outer.right + 0.5 && inner.bottom <= outer.bottom + 0.5
}

/// Whether an item runs across its page from edge to edge, one way or the other.
fn across(r: &Rect, page: &Rect) -> bool {
    (r.left <= page.left + 0.5 && r.right >= page.right - 0.5) || (r.top <= page.top + 0.5 && r.bottom >= page.bottom - 0.5)
}

fn turned_a_quarter(rotation: f64) -> bool {
    (rotation.rem_euclid(180.0) - 90.0).abs() <= 1.0
}

/// How far from its page's top or foot an item stands, as a share of the page's height, and which.
fn from_edge(r: &Rect, page: &Rect) -> (f64, &'static str) {
    let height = (page.bottom - page.top).max(f64::MIN_POSITIVE);
    let (top, foot) = ((r.top - page.top) / height, (page.bottom - r.bottom) / height);
    if top <= foot { (top, "head") } else { (foot, "foot") }
}

/// The body's size on each spread: the size most of its text characters are set in (the median, weighted by length).
fn body_sizes(pages: &HashMap<u32, &Page>, blocks: &[Block]) -> HashMap<u32, f64> {
    let mut sizes: HashMap<u32, Vec<(f64, usize)>> = HashMap::new();
    for b in blocks.iter().filter(|b| b.content == Content::Text && b.chars > 0 && b.size > 0.0) {
        if let Some(page) = b.page.and_then(|p| pages.get(&p)) {
            sizes.entry(page.spread).or_default().push((b.size, b.chars));
        }
    }
    sizes
        .into_iter()
        .map(|(spread, mut s)| {
            s.sort_by(|a, b| a.0.total_cmp(&b.0));
            let total: usize = s.iter().map(|x| x.1).sum();
            let mut seen = 0;
            let median = s.iter().find(|x| {
                seen += x.1;
                seen * 2 >= total
            });
            (spread, median.map_or(0.0, |x| x.0))
        })
        .collect()
}

/// The roles of blocks, one for each and in their order. read: whether each is in its spread's reading order.
pub(crate) fn roles(pages: &[Page], blocks: &[Block], read: &[bool]) -> Vec<Found> {
    let pages: HashMap<u32, &Page> = pages.iter().map(|p| (p.id, p)).collect();
    let body = body_sizes(&pages, blocks);
    let mut frames: HashMap<u32, usize> = HashMap::new();
    for story in blocks.iter().filter_map(|b| b.story) {
        *frames.entry(story).or_insert(0) += 1;
    }
    let page_of = |b: &Block| b.page.and_then(|p| pages.get(&p).copied());
    // the blocks of each page and of each group, so that each block is weighed against its neighbours only
    let mut by_page: HashMap<Option<u32>, Vec<usize>> = HashMap::new();
    let mut by_group: HashMap<u32, Vec<usize>> = HashMap::new();
    for (i, b) in blocks.iter().enumerate() {
        by_page.entry(b.page).or_default().push(i);
        if let Some(g) = b.group {
            by_group.entry(g).or_default().push(i);
        }
    }
    let on_page = |page: Option<u32>| by_page.get(&page).map_or(&[][..], Vec::as_slice).iter().map(|&j| (j, &blocks[j]));
    let holds = |outer: &Block, what: fn(&Block) -> bool| on_page(outer.page).any(|(_, b)| b.id != outer.id && what(b) && inside(&outer.rect, &b.rect));
    // the figures: pictures, and empty painted frames that are read and hold nothing
    let figure: Vec<bool> = blocks
        .iter()
        .zip(read)
        .map(|(b, read)| match (b.content, page_of(b)) {
            (Content::Image, Some(page)) => area(&b.rect) < area(&page.rect) * BACKGROUND_SHARE,
            (Content::Empty, Some(_)) => *read && b.painted && !holds(b, |x| x.content != Content::Empty),
            _ => false,
        })
        .collect();
    // short texts near a page's top or foot, by style: running heads repeat at the same place on other pages
    let near_edge: Vec<(usize, u32, f64)> = blocks
        .iter()
        .enumerate()
        .filter_map(|(i, b)| {
            let page = page_of(b)?;
            let short = b.content == Content::Text && (1..=RUNNING_MOST_CHARS).contains(&b.chars);
            // (a title set large at the same place on two pages is two titles, not a running head)
            let body_size = body.get(&page.spread).copied().unwrap_or(0.0);
            let small = body_size <= 0.0 || b.size <= 0.0 || b.size <= body_size * RUNNING_MOST_SCALE;
            let (edge, end) = from_edge(&b.rect, &page.rect);
            let height = (page.rect.bottom - page.rect.top).max(f64::MIN_POSITIVE);
            let depth = if end == "head" { (b.rect.bottom - page.rect.top) / height } else { (page.rect.bottom - b.rect.top) / height };
            (short && small && edge <= RUNNING_EDGE && depth <= RUNNING_DEPTH).then_some((i, page.id, b.rect.top - page.rect.top))
        })
        .collect();
    let repeated = |i: usize| {
        let &(_, page, top) = near_edge.iter().find(|x| x.0 == i)?;
        near_edge
            .iter()
            .find(|(j, other, t)| *other != page && blocks[*j].style == blocks[i].style && (t - top).abs() <= SAME_PLACE)
            .map(|(j, _, _)| blocks[*j].id)
    };
    // the figures a text could be the caption of: within reach, and no other text standing between them
    let candidates = |b: &Block, reach: f64| -> Vec<(f64, &Block, &'static str)> {
        on_page(b.page)
            .filter(|(j, f)| figure[*j] && f.id != b.id)
            .map(|(_, f)| (gap(&b.rect, &f.rect), f, place(&b.rect, &f.rect)))
            .filter(|(g, f, _)| *g <= reach && !on_page(b.page).any(|(_, x)| x.id != b.id && x.content == Content::Text && x.chars > 0 && between(&b.rect, &f.rect, &x.rect)))
            .collect()
    };
    // the side of their figures a page sets its captions on: what the texts named captions that can stand by one
    // figure only say, the side most of them stand on
    let mut habit: HashMap<Option<u32>, &'static str> = HashMap::new();
    for (page, members) in &by_page {
        let mut votes: HashMap<&'static str, usize> = HashMap::new();
        for &i in members {
            let b = &blocks[i];
            if b.content == Content::Text
                && named(&b.style) == Some(Role::Caption)
                && let [(_, _, side)] = candidates(b, NAMED_CAPTION_REACH)[..]
            {
                *votes.entry(side).or_insert(0) += 1;
            }
        }
        let most = votes.values().copied().max().unwrap_or(0);
        let sides: Vec<&'static str> = votes.iter().filter(|(_, n)| **n == most).map(|(side, _)| *side).collect();
        if let [side] = sides[..] {
            habit.insert(*page, side);
        }
    }
    // the figure a text is the caption of: the nearest - a figure on the page's side for captions counting nearer -
    // and of those as near, the one it stands below, above, beside, on
    let nearest_figure = |b: &Block, reach: f64| {
        let found = candidates(b, reach);
        let cost = |g: f64, side: &str| if habit.get(&b.page) == Some(&side) { g - SIDE_HABIT } else { g };
        let least = found.iter().map(|(g, _, side)| cost(*g, side)).fold(f64::INFINITY, f64::min);
        found
            .into_iter()
            .filter(|(g, _, side)| cost(*g, side) <= least + SAME_PLACE)
            .min_by(|a, b| rank(a.2).cmp(&rank(b.2)).then(a.0.total_cmp(&b.0)))
            .map(|(g, f, _)| (g, f))
    };

    blocks
        .iter()
        .enumerate()
        .map(|(i, b)| {
            let Some(page) = page_of(b) else {
                let why = if b.page.is_some() { "its page is not among the pages read" } else { "on the pasteboard" };
                return Found { role: Role::Unknown, caption_of: None, certainty: Certainty::Guess, why: format!("guess: {why}") };
            };
            let body_size = body.get(&page.spread).copied().unwrap_or(0.0);
            let layout = match b.content {
                Content::Image if figure[i] => Layout::new(Role::Figure, Certainty::Sure, vec!["holds a picture".to_owned()]),
                Content::Image => {
                    let share = area(&b.rect) / area(&page.rect).max(f64::MIN_POSITIVE);
                    Layout::new(Role::Figure, Certainty::Likely, vec![format!("a picture over {:.0}% of its page: its background, not read", share * 100.0)])
                }
                Content::Empty if figure[i] => {
                    let what = if b.for_a_picture { "an empty frame made for a picture" } else { "an empty painted frame where a picture would stand" };
                    Layout::new(Role::Figure, Certainty::Likely, vec![what.to_owned()])
                }
                Content::Empty if b.painted && holds(b, |x| x.content != Content::Empty) => {
                    Layout::new(Role::Decoration, Certainty::Likely, vec!["a painted box behind other items".to_owned()])
                }
                Content::Empty => Layout::new(Role::Decoration, Certainty::Likely, vec!["holds nothing".to_owned()]),
                Content::Text => {
                    let around = Around {
                        repeats: repeated(i),
                        near: nearest_figure(b, CAPTION_REACH),
                        grouped: b
                            .group
                            .and_then(|g| by_group.get(&g))
                            .and_then(|members| members.iter().find(|&&j| figure[j] && blocks[j].id != b.id))
                            .map(|&j| &blocks[j]),
                        // (a box over half its page is the page's background, and a band across the page from edge to
                        // edge is part of its design: neither is a sidebar's box)
                        on_a_box: on_page(b.page).any(|(_, x)| {
                            x.id != b.id
                                && x.content == Content::Empty
                                && x.painted
                                && area(&x.rect) < area(&page.rect) * BACKGROUND_SHARE
                                && !across(&x.rect, &page.rect)
                                && inside(&x.rect, &b.rect)
                        }),
                    };
                    text_layout(b, page, body_size, &frames, around)
                }
            };
            let name = if b.content == Content::Text { named(&b.style) } else { None };
            let says = |role: Role| format!("its style \"{}\" says {}", b.style, role.name());
            let (role, caption_of, certainty, evidence) = match name {
                Some(n) if n == layout.role => {
                    let mut evidence = layout.evidence;
                    evidence.push(says(n));
                    (n, layout.caption_of, Certainty::Sure, evidence)
                }
                Some(n) if layout.certainty != Certainty::Sure => {
                    let caption_of = if n == Role::Caption { nearest_figure(b, NAMED_CAPTION_REACH).map(|(_, f)| f.id) } else { None };
                    if layout.role == Role::Unknown {
                        (n, caption_of, Certainty::Likely, vec![says(n)])
                    } else {
                        let layout_says = format!("the layout says {}: {}", layout.role.name(), layout.evidence.join(", "));
                        (n, caption_of, Certainty::Guess, vec![says(n), layout_says])
                    }
                }
                Some(n) => {
                    let mut evidence = layout.evidence;
                    evidence.push(says(n));
                    (layout.role, layout.caption_of, layout.certainty, evidence)
                }
                None => (layout.role, layout.caption_of, layout.certainty, layout.evidence),
            };
            Found { role, caption_of, certainty, why: format!("{}: {}", certainty.name(), evidence.join("; ")) }
        })
        .collect()
}

/// What stands around a text frame.
struct Around<'a> {
    /// The item at its place on another page, set in the same style (a running head's twin).
    repeats: Option<u32>,
    /// The nearest figure on its page within a caption's reach, and how far.
    near: Option<(f64, &'a Block)>,
    /// A figure in its group.
    grouped: Option<&'a Block>,
    /// Whether it stands on an empty painted box.
    on_a_box: bool,
}

/// A text frame's role by its layout alone.
fn text_layout(b: &Block, page: &Page, body_size: f64, frames: &HashMap<u32, usize>, around: Around) -> Layout {
    let Around { repeats, near, grouped, on_a_box } = around;
    if b.chars == 0 {
        return Layout::new(Role::Unknown, Certainty::Guess, vec!["an empty text frame".to_owned()]);
    }
    let (edge, end) = from_edge(&b.rect, &page.rect);
    let digits = b.text.trim();
    let digits_only = !digits.is_empty() && digits.chars().count() <= FOLIO_MOST_DIGITS && digits.chars().all(|c| c.is_ascii_digit());
    if b.page_number || (digits_only && edge <= FOLIO_EDGE) {
        let mut evidence = vec![if b.page_number { "holds InDesign's page number".to_owned() } else { format!("only the digits \"{digits}\"") }];
        if edge <= FOLIO_EDGE {
            evidence.push(format!("at the {end} of its page"));
        }
        let certainty = if b.page_number && edge <= FOLIO_EDGE { Certainty::Sure } else { Certainty::Likely };
        return Layout::new(Role::Folio, certainty, evidence);
    }
    if let Some(other) = repeats {
        let evidence = vec![format!("{} characters at the {end} of its page", b.chars), format!("the same style at the same place as {other} on another page")];
        return Layout::new(Role::RunningHead, Certainty::Likely, evidence);
    }
    let word = b.chars > 1 && {
        let letters: Vec<char> = b.text.trim().chars().collect();
        letters.len() == b.chars && letters.iter().all(|c| c.is_alphabetic())
    };
    // (a table stands in its story's text as one character: a frame that holds one is no ornament, nor a caption)
    if b.chars <= ORNAMENT_MOST_CHARS && !word && b.tables == 0 {
        return Layout::new(Role::Decoration, Certainty::Likely, vec![format!("{} character(s) in a frame of their own: an ornament", b.chars)]);
    }
    let short = b.chars <= CAPTION_MOST_CHARS && b.paragraphs <= CAPTION_MOST_PARAGRAPHS;
    let smaller = body_size > 0.0 && b.size > 0.0 && b.size < body_size;
    if short && b.tables == 0 {
        let figure = grouped.map(|f| (gap(&b.rect, &f.rect), f)).or(near);
        if let Some((distance, f)) = figure {
            let turned = turned_a_quarter(b.rotation);
            if grouped.is_some() || smaller || turned {
                let mut evidence = Vec::new();
                if grouped.is_some() {
                    evidence.push(format!("grouped with figure {}", f.id));
                }
                evidence.push(match place(&b.rect, &f.rect) {
                    "on" => format!("on figure {}", f.id),
                    side => format!("{side} figure {} by {distance:.0}pt", f.id),
                });
                evidence.push(format!("{} characters", b.chars));
                if smaller {
                    evidence.push(format!("smaller than the body ({}pt < {}pt)", b.size, body_size));
                }
                if turned {
                    evidence.push("turned a quarter along it".to_owned());
                }
                return Layout { role: Role::Caption, caption_of: Some(f.id), certainty: Certainty::Likely, evidence };
            }
        }
    }
    let first = b.thread.is_none_or(|n| n == 0);
    if b.chars <= HEADING_MOST_CHARS && body_size > 0.0 && b.size >= body_size * HEADING_SCALE && first {
        let evidence = vec![format!("{} characters", b.chars), format!("set at {}pt against the body's {}pt", b.size, body_size)];
        return Layout::new(Role::Heading, Certainty::Likely, evidence);
    }
    if b.painted || on_a_box {
        let evidence = vec![if b.painted { "a painted text frame".to_owned() } else { "on a painted box".to_owned() }, format!("{} characters", b.chars)];
        return Layout::new(Role::Sidebar, Certainty::Likely, evidence);
    }
    let threaded = b.story.and_then(|s| frames.get(&s)).is_some_and(|n| *n > 1);
    if b.chars >= BODY_LEAST_CHARS || threaded || b.tables > 0 {
        let mut evidence = vec![format!("{} characters", b.chars)];
        if b.tables > 0 {
            evidence.push(format!("holds {} table(s)", b.tables));
        }
        if threaded {
            evidence.push("its story runs through more than one frame".to_owned());
        }
        return Layout::new(Role::Body, Certainty::Likely, evidence);
    }
    Layout::new(Role::Unknown, Certainty::Guess, vec![format!("{} characters; nothing decides", b.chars)])
}

/// How a caption's place against its figure ranks among places as near: below first.
fn rank(place: &str) -> u8 {
    match place {
        "below" => 0,
        "above" => 1,
        "beside" => 2,
        _ => 3,
    }
}

/// Whether a third item stands between a caption and its figure: in the gap between them, across the stretch they
/// share (one over the other, or side by side).
fn between(caption: &Rect, figure: &Rect, x: &Rect) -> bool {
    let (left, right) = (caption.left.max(figure.left), caption.right.min(figure.right));
    let (top, bottom) = (caption.top.max(figure.top), caption.bottom.min(figure.bottom));
    if left < right {
        // one over the other: the gap runs down from the upper one's foot to the lower one's top
        let (upper, lower) = if caption.top < figure.top { (caption, figure) } else { (figure, caption) };
        x.left < right && x.right > left && x.top >= upper.bottom - 0.5 && x.bottom <= lower.top + 0.5
    } else if top < bottom {
        let (first, second) = if caption.left < figure.left { (caption, figure) } else { (figure, caption) };
        x.top < bottom && x.bottom > top && x.left >= first.right - 0.5 && x.right <= second.left + 0.5
    } else {
        false
    }
}

/// Where a caption stands against its figure.
fn place(caption: &Rect, figure: &Rect) -> &'static str {
    if caption.top >= figure.bottom - 1.0 {
        "below"
    } else if caption.bottom <= figure.top + 1.0 {
        "above"
    } else if inside(figure, caption) {
        "on"
    } else {
        "beside"
    }
}
