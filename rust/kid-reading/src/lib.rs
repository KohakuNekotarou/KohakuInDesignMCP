//! The order a person reads a spread's page items in, and what each is for - a heading, the body, a caption, a running
//! head, a folio, a sidebar, a figure, a decoration - worked out from where the items stand and what they hold. Nothing
//! here knows InDesign: the caller (kid-xpath, from the document index's tables) hands over each page and each item as a
//! [Block], and gets one [Reading] back for each.
//!
//! An answer is a guess made from evidence, and says so: each [Reading] carries how sure it is and the evidence, in words.
//!
//! The order is worked out a page at a time, the pages of a spread in their document order: the page's items are cut
//! apart along the widest empty band between them (the "XY cut" of page analysis), across or down, again and again; what
//! cannot be cut apart is read from its reading corner.

#![forbid(unsafe_code)]

use std::collections::HashMap;

mod order;
mod roles;
#[cfg(test)]
mod tests;

pub use kid_spatial::Rect;

/// A page: its id, its spread's, its place in the document (its offset), and where it stands - in the same coordinates
/// as its items'.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Page {
    pub id: u32,
    pub spread: u32,
    pub offset: u32,
    pub rect: Rect,
}

/// Which way a story's text runs.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Direction {
    Horizontal,
    Vertical,
}

/// What an item holds.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Content {
    Text,
    Image,
    Empty,
}

/// A page item, as the reading needs it. The text's facts (chars, paragraphs, size, style) are its story's.
#[derive(Clone, Debug, PartialEq)]
pub struct Block {
    pub id: u32,
    /// The page it stands on (its id); None on the pasteboard.
    pub page: Option<u32>,
    pub rect: Rect,
    /// Its rotation in degrees.
    pub rotation: f64,
    pub content: Content,
    /// Its story, a text frame's.
    pub story: Option<u32>,
    /// Its place among its story's frames, 0 the first.
    pub thread: Option<u32>,
    /// Which way its story's text runs (not how the frame is turned).
    pub direction: Direction,
    /// Its story's length in characters.
    pub chars: usize,
    /// Its story's paragraphs.
    pub paragraphs: usize,
    /// The tables its story holds, one inside another's cell too (a table stands in its story's text as one character).
    pub tables: usize,
    /// The point size most of its story's characters are set in.
    pub size: f64,
    /// Its story's first paragraph style, by name.
    pub style: String,
    /// Whether it has a fill or a stroke.
    pub painted: bool,
    /// Whether it is an empty frame made for a picture (its content type graphic).
    pub for_a_picture: bool,
    /// Whether its text holds a page number InDesign fills in.
    pub page_number: bool,
    /// Whether it may be read at all: false for what is hidden, anchored in text, a button, a group itself.
    pub counted: bool,
    /// The group it stands in, if any.
    pub group: Option<u32>,
    /// The start of its story's text.
    pub text: String,
}

/// What an item is for.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Role {
    Heading,
    Body,
    Caption,
    RunningHead,
    Folio,
    Sidebar,
    Figure,
    Decoration,
    Unknown,
}

impl Role {
    /// The role's name, as the tree shows it.
    pub fn name(self) -> &'static str {
        match self {
            Self::Heading => "heading",
            Self::Body => "body",
            Self::Caption => "caption",
            Self::RunningHead => "running-head",
            Self::Folio => "folio",
            Self::Sidebar => "sidebar",
            Self::Figure => "figure",
            Self::Decoration => "decoration",
            Self::Unknown => "unknown",
        }
    }
}

/// How sure a reading is.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Certainty {
    Sure,
    Likely,
    Guess,
}

impl Certainty {
    /// The word for it.
    pub fn name(self) -> &'static str {
        match self {
            Self::Sure => "sure",
            Self::Likely => "likely",
            Self::Guess => "guess",
        }
    }
}

/// What the reading made of one item.
#[derive(Clone, Debug, PartialEq)]
pub struct Reading {
    pub id: u32,
    /// Its place in its spread's reading order, from 1; None for what is not read (the pasteboard, a background, a rule).
    pub order: Option<u32>,
    pub role: Role,
    /// The figure it is the caption of.
    pub caption_of: Option<u32>,
    pub certainty: Certainty,
    /// The evidence, in words.
    pub why: String,
}

/// The readings of blocks, one for each and in their order. pages: every page any block names. articles: the document's
/// articles, each its items' ids in the order the Articles panel holds them.
pub fn read(pages: &[Page], blocks: &[Block], articles: &[Vec<u32>]) -> Vec<Reading> {
    let mut readings: Vec<Reading> = blocks
        .iter()
        .map(|b| Reading { id: b.id, order: None, role: Role::Unknown, caption_of: None, certainty: Certainty::Guess, why: String::new() })
        .collect();
    let mut at: HashMap<u32, usize> = HashMap::new();
    for (i, b) in blocks.iter().enumerate() {
        at.entry(b.id).or_insert(i);
    }
    let mut in_order: Vec<&Page> = pages.iter().collect();
    in_order.sort_by_key(|p| (p.spread, p.offset, p.id));
    let mut by_articles: Vec<u32> = Vec::new();
    for spread in in_order.chunk_by(|a, b| a.spread == b.spread) {
        let mut ids: Vec<u32> = Vec::new();
        for page in spread {
            let on: Vec<&Block> = blocks.iter().filter(|b| b.page == Some(page.id) && order::is_read(b, &page.rect)).collect();
            ids.extend(order::page_order(&on, order::direction_of(&on)));
        }
        order::follow_threads(&mut ids, |id| {
            let b = &blocks[at[&id]];
            Some((b.story?, b.thread?))
        });
        by_articles.extend(order::follow_articles(&mut ids, articles, |id| blocks[at[&id]].group));
        for (n, id) in (1u32..).zip(ids) {
            readings[at[&id]].order = Some(n);
        }
    }
    let read: Vec<bool> = readings.iter().map(|r| r.order.is_some()).collect();
    for (r, found) in readings.iter_mut().zip(roles::roles(pages, blocks, &read)) {
        (r.role, r.caption_of, r.certainty, r.why) = (found.role, found.caption_of, found.certainty, found.why);
        if by_articles.contains(&r.id) {
            r.why.push_str("; read in the order of the Articles panel");
        }
    }
    // a decoration is not read: the numbers close up over it
    for spread in in_order.chunk_by(|a, b| a.spread == b.spread) {
        let on: Vec<u32> = spread.iter().map(|p| p.id).collect();
        let mut kept: Vec<(u32, usize)> = (0..blocks.len())
            .filter(|i| blocks[*i].page.is_some_and(|p| on.contains(&p)))
            .filter_map(|i| readings[i].order.map(|o| (o, i)))
            .collect();
        kept.sort_unstable();
        let mut n = 0;
        for (_, i) in kept {
            if readings[i].role == Role::Decoration {
                readings[i].order = None;
            } else {
                n += 1;
                readings[i].order = Some(n);
            }
        }
    }
    readings
}
