//! The reading order and the roles (kid-reading) worked out from the index's tables, for the items' @order, @role,
//! @caption-of and @why - only for an expression that names one of them (Wants::reading).

use std::collections::HashMap;

use kid_reading::{Block, Content, Direction, Page, Reading, Rect};

use super::{GRAPHIC_CLASSES, MOST_DEPTH, Objects, PageRow, Table, real, view, whole};

/// The classes that are no block of their own: a group (its items are read).
const CONTAINERS: [&str; 1] = ["Group"];
/// The classes never read in the order: a button, a multi-state object.
const NOT_READ: [&str; 2] = ["Button", "MultiStateObject"];
/// A swatch's name for no paint.
const NO_PAINT: [&str; 5] = ["", "None", "[None]", "\u{306a}\u{3057}", "[\u{306a}\u{3057}]"];
/// InDesign's page number marker in a story's text.
const PAGE_NUMBER: char = '\u{18}';
/// The characters of a story's text kept as evidence.
const TEXT_KEPT: usize = 64;

/// What the reading needs of a story.
#[derive(Default)]
struct StoryFacts<'a> {
    chars: usize,
    paragraphs: usize,
    /// (start, style) of its first paragraph.
    first: Option<(i64, &'a str)>,
    /// Characters set at each size.
    sizes: Vec<(f64, usize)>,
    /// The tables it holds, one inside another's cell too.
    tables: usize,
    text: String,
}

impl StoryFacts<'_> {
    /// The size most of its characters are set in.
    fn size(&self) -> f64 {
        self.sizes.iter().max_by_key(|s| s.1).map_or(0.0, |s| s.0)
    }
}

fn id(text: &str) -> Option<u32> {
    whole(text).and_then(|v| u32::try_from(v).ok())
}

fn stories<'a>(tables: &'a [Table]) -> Result<HashMap<&'a str, StoryFacts<'a>>, String> {
    let mut facts: HashMap<&str, StoryFacts> = HashMap::new();
    if let Some(sv) = view(tables, "stories", &["id"], &["length", "contents"])? {
        for r in sv.rows {
            let f = facts.entry(sv.cell(r, 0).trim()).or_default();
            f.chars = whole(sv.cell(r, 1)).and_then(|n| usize::try_from(n).ok()).unwrap_or(0);
            f.text = sv.cell(r, 2).chars().take(TEXT_KEPT).collect();
        }
    }
    if let Some(pv) = view(tables, "paragraphs", &["story", "start", "style"], &["contents"])? {
        for r in pv.rows {
            let f = facts.entry(pv.cell(r, 0).trim()).or_default();
            f.paragraphs += 1;
            let start = whole(pv.cell(r, 1)).unwrap_or(i64::MAX);
            if f.first.is_none_or(|(s, _)| start < s) {
                f.first = Some((start, pv.cell(r, 2)));
            }
            if f.text.is_empty() && start == 0 {
                f.text = pv.cell(r, 3).chars().take(TEXT_KEPT).collect();
            }
        }
    }
    // (a table stands in its story's text as one character, so its frame's length says nothing of it: text_nodes opens each)
    if let Some(nv) = view(tables, "text_nodes", &["story", "op", "what"], &[])? {
        for r in nv.rows {
            if matches!(nv.cell(r, 1).trim(), "o" | "n") && nv.cell(r, 2).trim() == "table" {
                facts.entry(nv.cell(r, 0).trim()).or_default().tables += 1;
            }
        }
    }
    if let Some(rv) = view(tables, "runs", &["story", "length"], &["size"])? {
        for r in rv.rows {
            let (Some(size), Some(length)) = (real(rv.cell(r, 2)), whole(rv.cell(r, 1)).and_then(|n| usize::try_from(n).ok())) else { continue };
            let f = facts.entry(rv.cell(r, 0).trim()).or_default();
            match f.sizes.iter_mut().find(|s| s.0 == size) {
                Some(s) => s.1 += length,
                None => f.sizes.push((size, length)),
            }
        }
    }
    Ok(facts)
}

/// Each text frame's story, place among its story's frames, and which way its story runs (the table text_frames: vertical is
/// story.kesVertical, 1 or 0).
fn frames(tables: &[Table]) -> Result<HashMap<&str, (u32, u32, Direction)>, String> {
    let mut out = HashMap::new();
    if let Some(fv) = view(tables, "text_frames", &["story", "n", "id"], &["vertical"])? {
        for r in fv.rows {
            let (Some(story), Some(n)) = (id(fv.cell(r, 0)), id(fv.cell(r, 1))) else { continue };
            // (the index writes a true one as 1; one it could not read - null, empty - is horizontal)
            let vertical = fv.cell(r, 3).trim();
            let direction = if vertical == "1" || vertical.eq_ignore_ascii_case("true") { Direction::Vertical } else { Direction::Horizontal };
            out.insert(fv.cell(r, 2).trim(), (story, n, direction));
        }
    }
    Ok(out)
}

/// The Articles panel's articles, each its members' ids in order (the table article_members).
fn articles(tables: &[Table]) -> Result<Vec<Vec<u32>>, String> {
    let mut order: Vec<&str> = Vec::new();
    let mut members: HashMap<&str, Vec<(i64, u32)>> = HashMap::new();
    if let Some(av) = view(tables, "article_members", &["article", "n", "item"], &[])? {
        for r in av.rows {
            let article = av.cell(r, 0).trim();
            let Some(item) = id(av.cell(r, 2)) else { continue };
            if !order.contains(&article) {
                order.push(article);
            }
            members.entry(article).or_default().push((whole(av.cell(r, 1)).unwrap_or(0), item));
        }
    }
    Ok(order
        .into_iter()
        .map(|a| {
            let mut m = members.remove(a).unwrap_or_default();
            m.sort_unstable();
            m.into_iter().map(|(_, item)| item).collect()
        })
        .collect())
}

/// The readings of the objects' items, by their ids.
pub(super) fn readings<'a>(tables: &'a [Table], pages: &[PageRow<'a>], objects: &Objects<'a>) -> Result<HashMap<&'a str, Reading>, String> {
    let facts = stories(tables)?;
    let frames = frames(tables)?;
    let articles = articles(tables)?;
    let items = &objects.items;
    let at: HashMap<&str, usize> = items.iter().enumerate().map(|(i, item)| (item.id, i)).collect();
    // whether an item stands, through its groups, on a spread of the document's (Some(false): a parent spread's; None:
    // in text, or nowhere the tables say)
    let on_document = |i: usize| {
        let mut k = i;
        for _ in 0..=MOST_DEPTH {
            let item = &items[k];
            match item.parent_class {
                "Spread" => return Some(true),
                "MasterSpread" => return Some(false),
                _ => k = *at.get(item.parent)?,
            }
        }
        None
    };
    let book: Vec<Page> = pages
        .iter()
        .filter_map(|p| {
            let rect = Rect::new(p.left, p.top, p.right?, p.bottom?);
            Some(Page { id: id(p.id)?, spread: id(p.spread)?, offset: u32::try_from(p.offset).ok()?, rect })
        })
        .collect();
    let mut ids: Vec<&str> = Vec::new();
    let mut blocks: Vec<Block> = Vec::new();
    for (i, item) in items.iter().enumerate() {
        if GRAPHIC_CLASSES.contains(&item.class) || CONTAINERS.contains(&item.class) {
            continue;
        }
        let Some(block_id) = id(item.id) else { continue };
        let document = on_document(i);
        let page = match document {
            Some(true) => pages.iter().find(|p| Some(p.offset) == item.page_offset).and_then(|p| id(p.id)),
            _ => None,
        };
        let rect = item.bounds.map_or(Rect::new(f64::NAN, f64::NAN, f64::NAN, f64::NAN), |[t, l, b, r]| Rect::new(l, t, r, b));
        let graphic = objects.children.get(item.id).is_some_and(|k| k.iter().any(|&c| GRAPHIC_CLASSES.contains(&items[c].class)));
        let content = match item.class {
            "TextFrame" => Content::Text,
            _ if graphic => Content::Image,
            _ => Content::Empty,
        };
        let frame = frames.get(item.id).copied();
        let story_id = frame.map(|f| f.0).or_else(|| id(item.story));
        let story = if content == Content::Text { story_id.and_then(|s| facts.get(s.to_string().as_str())) } else { None };
        let (layer_hidden, _) = objects.layers.get(item.layer).copied().unwrap_or((false, false));
        let painted = !NO_PAINT.contains(&item.fill.trim()) || !NO_PAINT.contains(&item.stroke.trim());
        blocks.push(Block {
            id: block_id,
            page,
            rect,
            rotation: item.rotation,
            content,
            story: if content == Content::Text { story_id } else { None },
            thread: frame.map(|f| f.1),
            direction: frame.map_or(Direction::Horizontal, |f| f.2),
            chars: story.map_or(0, |s| s.chars),
            paragraphs: story.map_or(0, |s| s.paragraphs),
            tables: story.map_or(0, |s| s.tables),
            size: story.map_or(0.0, StoryFacts::size),
            style: story.and_then(|s| s.first).map_or(String::new(), |f| f.1.to_owned()),
            painted,
            // (the index writes the enumeration's word; a script's form ends in it)
            for_a_picture: content == Content::Empty && item.content_type.ends_with("GRAPHIC_TYPE"),
            page_number: story.is_some_and(|s| s.text.contains(PAGE_NUMBER)),
            counted: document == Some(true) && item.visible && !layer_hidden && !NOT_READ.contains(&item.class),
            group: if item.parent_class == "Group" { id(item.parent) } else { None },
            text: story.map_or(String::new(), |s| s.text.clone()),
        });
        ids.push(item.id);
    }
    Ok(ids.into_iter().zip(kid_reading::read(&book, &blocks, &articles)).collect())
}
