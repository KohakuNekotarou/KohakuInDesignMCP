//! Kohaku InDesign MCP's tool xpath (2026-12-09): XPath 3.1 asked of a document.
//!
//! The tree is kid-doctree's - Kohaku Find/Change's Find: XPath tree, by the same names, so an expression written for
//! one is read the same by the other - built from what the plug-in hands over: the document index's tables
//! (KIDMCPIndex: read through the DOM and checked against it, the tables the tool sql reads) and the styles' names as
//! Find/Change writes them (style_names: the plug-in reads them through the SDK). Nothing here touches InDesign.
//!
//! WHAT THE TREE HOLDS (its first stage): the spreads, their pages, the objects on them - groups and frames nested as
//! they are, a frame's picture its image element - and what stands on no page (pasteboard); the stories, their
//! paragraphs (the text less the return that ends one), the spans (a stretch of one character style other than
//! [None]) and, for an expression that names run, the runs. NOT YET: tables (row, column, cell), footnotes, ruby,
//! anchored objects, parent pages (master), and what InDesign composes to know (@page, @lines, @overset) - an
//! expression that names one is told so beside its answer, so that none of them reads as "the document has none".
//!
//! A position is the story's own index (the DOM's) - a character outside the BMP is one place there, as InDesign counts it;
//! a stretch's text is its paragraph's contents, cut in characters so.

use std::collections::HashMap;
use std::fmt::Write as _;
use std::time::Duration;

use kid_doctree::{Answer, Attr, Builder, DocTree, Evaluation, Expression, Fault, Kind, Place, RunOptions, Thing};

mod reading;
#[cfg(test)]
mod tests;

/// One table as the plug-in hands it over: its name, its columns' names, its rows (a value each column, as text).
#[derive(Clone, Debug, Default)]
pub struct Table {
    pub name: String,
    pub columns: Vec<String>,
    pub rows: Vec<Vec<String>>,
}

/// What an expression needs read beyond the stories, paragraphs and spans every tree holds.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Wants {
    /// The spreads, the pages and the objects on them.
    pub objects: bool,
    /// The runs, under the paragraphs and the spans.
    pub runs: bool,
    /// Where each paragraph is set - the page it starts on, whether it is overset, its lines (read composed: asked for by
    /// those words alone, and by what reaches every attribute).
    pub places: bool,
    /// How a person reads the objects - their order, their roles, a caption's figure (kid-reading: asked for by those
    /// words alone, and by what reaches every attribute of the objects).
    pub reading: bool,
}

/// What a question came to: the words of the answer, and its counts.
#[derive(Debug)]
pub struct Asked {
    pub words: String,
    pub nodes: usize,
    pub values: Vec<String>,
    pub value_count: usize,
}

/// What a node of an answer is in the document: a stretch of a story's text, or an object by its id (a story, a spread, a
/// page, a page item, an image).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Target {
    Text { story: u32, start: i32, end: i32 },
    Object(u32),
}

/// What an answer found, for a script: its first nodes as the document's things (None: a node no thing stands for), how
/// many nodes there were - of them, how many are none of the document's (the document node itself: never handed) -, its
/// values, how many values there were.
#[derive(Debug)]
pub struct Found {
    pub targets: Vec<Option<Target>>,
    pub nodes: usize,
    pub placeless: usize,
    pub values: Vec<String>,
    pub value_count: usize,
}

/// An evaluation's limits and its clock.
#[derive(Clone, Copy, Debug)]
pub struct Limits {
    /// Milliseconds the evaluation may run (0: no limit of its own).
    pub time_limit_ms: u32,
    /// The implicit timezone, in minutes east of UTC.
    pub timezone_minutes: i16,
}

/// The bytes an evaluation may hold.
const MOST_BYTES: u64 = 512 << 20;
/// A value's characters shown.
const VALUE_CUT: usize = 2000;
/// A node's text shown on its line.
const TEXT_CUT: usize = 60;
/// How deep objects stand in one another, at most (a group's group's ...).
const MOST_DEPTH: usize = 64;

/// The elements that stand for the pages and the objects.
const OBJECT_ELEMENTS: [&str; 6] = ["spread", "page", "item", "image", "master", "pasteboard"];
/// The attributes the pages and the objects alone have.
const OBJECT_ATTRIBUTES: [&str; 20] = [
    "n", "type", "name", "label", "layer", "locked", "hidden", "x", "y", "width", "height", "link", "status", "ppi", "parent", "anchored", "order",
    "role", "caption-of", "why",
];
/// The attributes how a person reads the objects says (kid-reading, from the tables text_frames and article_members).
const READING_ATTRIBUTES: [&str; 4] = ["order", "role", "caption-of", "why"];
/// The attributes a run alone has, of those the tree holds.
const RUN_ATTRIBUTES: [&str; 4] = ["font", "fontstyle", "size", "fill"];
/// Find/Change's elements this tree does not hold yet.
const NOT_HELD_ELEMENTS: [&str; 7] = ["ruby", "footnote", "table", "row", "column", "cell", "master"];
/// Find/Change's attributes this tree does not hold yet.
const NOT_HELD_ATTRIBUTES: [&str; 15] = [
    "reading", "rows", "columns", "row", "column", "rowspan", "colspan", "overridden", "ppi", "anchored", "underline", "strike",
    "position", "case", "missing",
];
/// The attributes where a paragraph is set says (the table paragraph_places).
const PLACE_ATTRIBUTES: [&str; 3] = ["page", "overset", "lines"];
/// The elements text stands in - under story elements, never under the pages and their objects.
const TEXT_ELEMENTS: [&str; 4] = ["story", "paragraph", "span", "run"];
/// The words of XPath that name nothing: its operators, the words of for, let, if, some and every, and of the types.
const KEYWORDS: [&str; 34] = [
    "and", "or", "div", "idiv", "mod", "for", "in", "return", "let", "some", "every", "satisfies", "if", "then", "else", "to", "eq", "ne",
    "lt", "le", "gt", "ge", "is", "instance", "of", "cast", "castable", "as", "treat", "union", "intersect", "except", "map", "array",
];
/// Elements a caller brings from the DOM's names, and what the tree calls the same thing (compared in lower case).
const ELEMENT_WORDS: [(&str, &str); 16] = [
    ("textframe", "item[@type = 'text']"), ("frame", "item"), ("pageitem", "item"), ("rectangle", "item"), ("oval", "item"),
    ("polygon", "item"), ("graphicline", "item"), ("group", "item[@type = 'group']"), ("graphic", "image"), ("link", "image/@link"),
    ("layer", "item/@layer"), ("para", "paragraph"), ("text", "paragraph"), ("textstylerange", "run"), ("character", "run"), ("stories", "story"),
];
/// Attributes a caller brings from the DOM's names, and what the tree calls the same thing (compared in lower case).
const ATTRIBUTE_WORDS: [(&str, &str); 21] = [
    ("readingorder", "order"), ("caption", "caption-of"), ("captionof", "caption-of"),
    ("pstyle", "style"), ("cstyle", "style"), ("appliedparagraphstyle", "style"), ("appliedcharacterstyle", "style"),
    ("appliedobjectstyle", "style"), ("paragraphstyle", "style"), ("characterstyle", "style"), ("objectstyle", "style"),
    ("pointsize", "size"), ("appliedfont", "font"), ("fontfamily", "font"), ("fillcolor", "fill"), ("itemlayer", "layer"),
    ("parentpage", "page"), ("filepath", "link"), ("geometricbounds", "x"), ("contents", "the text is the element's own string: contains(., 'x')"),
    ("index", "where a node stands is on its line of the answer"),
];

/// The DOM's classes of what a frame holds as its picture.
const GRAPHIC_CLASSES: [&str; 8] = ["Image", "PDF", "EPS", "ImportedPage", "WMF", "PICT", "SVG", "Graphic"];
/// What stands in a story's text for something that is no text of its own: a footnote, a table, an anchored object.
const MARKERS: [char; 3] = ['\u{4}', '\u{16}', '\u{FFFC}'];

// ---------------------------------------------------------------------------------------------------------------
// What an expression asks for

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Use {
    Element,
    Attribute,
}

/// The expression's ASCII with its comments and its string literals blanked: a word in either asks for nothing.
fn code_of(expression: &str) -> Vec<u8> {
    let mut code: Vec<u8> = expression.chars().map(|c| if c.is_ascii() { c as u8 } else { b' ' }).collect();
    let mut k = 0;
    let mut depth = 0usize;
    while k < code.len() {
        if code[k] == b'(' && code.get(k + 1) == Some(&b':') {
            depth += 1;
            code[k] = b' ';
            code[k + 1] = b' ';
            k += 2;
        } else if depth > 0 && code[k] == b':' && code.get(k + 1) == Some(&b')') {
            depth -= 1;
            code[k] = b' ';
            code[k + 1] = b' ';
            k += 2;
        } else if depth > 0 {
            code[k] = b' ';
            k += 1;
        } else if code[k] == b'\'' || code[k] == b'"' {
            // (a literal runs to its quote again; the quote doubled is one of its characters)
            let quote = code[k];
            code[k] = b' ';
            k += 1;
            while k < code.len() {
                let c = code[k];
                code[k] = b' ';
                k += 1;
                if c == quote {
                    if code.get(k) == Some(&quote) {
                        code[k] = b' ';
                        k += 1;
                        continue;
                    }
                    break;
                }
            }
        } else {
            k += 1;
        }
    }
    code
}

/// The names the code gives to elements and to attributes, in order: not a variable's ($run), a function's (run(...))
/// or an axis's (child::).
fn names_of(code: &[u8]) -> Vec<(Use, String)> {
    let part = |c: u8| c.is_ascii_alphanumeric() || c == b'_' || c == b'-' || c == b'.';
    let mut out = Vec::new();
    let mut k = 0;
    while k < code.len() {
        let c = code[k];
        if !(c.is_ascii_alphabetic() || c == b'_') || (k > 0 && part(code[k - 1])) {
            k += 1;
            continue;
        }
        let start = k;
        while k < code.len() && part(code[k]) {
            k += 1;
        }
        let before = if start > 0 { code[start - 1] } else { b' ' };
        let mut after = k;
        while after < code.len() && code[after].is_ascii_whitespace() {
            after += 1;
        }
        if before == b'$' || code.get(after) == Some(&b'(') || code[after..].starts_with(b"::") {
            continue;
        }
        // (a prefix - xs:integer, map:get - and what stands after one, and a lookup's key - ?a - name nothing of the tree's)
        let prefix = code.get(after) == Some(&b':') && code.get(after + 1) != Some(&b':');
        let local = before == b':' && (start < 2 || code[start - 2] != b':');
        if prefix || local || before == b'?' {
            continue;
        }
        let attribute = before == b'@' || code[..start].ends_with(b"attribute::");
        out.push((if attribute { Use::Attribute } else { Use::Element }, String::from_utf8_lossy(&code[start..k]).into_owned()));
    }
    out
}

/// What an expression needs read. The pages and the objects: for a name of theirs (page - not @page - spread, item,
/// image, pasteboard, or an attribute they alone have), and for what reaches any element (*, node(), element(),
/// serialize). The runs: for the name run alone - with them the text stands under run elements, so what a tree
/// without them answers is another answer (Find/Change's rule).
pub fn wants_of(expression: &str) -> Wants {
    let code = code_of(expression);
    let holds = |word: &str| code.windows(word.len()).any(|w| w == word.as_bytes());
    let any_element = holds("serialize") || holds("*") || holds("node()") || holds("element(");
    let names = names_of(&code);
    let objects = any_element
        || names.iter().any(|(how, name)| match how {
            Use::Element => OBJECT_ELEMENTS.contains(&name.as_str()),
            Use::Attribute => OBJECT_ATTRIBUTES.contains(&name.as_str()),
        });
    let runs = names.iter().any(|(how, name)| *how == Use::Element && name == "run");
    // (what reaches an attribute without its name: a wildcard, a kind test, and serialize - which writes out all it is given)
    let any_attribute = holds("serialize") || holds("@*") || holds("attribute::*") || holds("attribute::node") || holds("attribute(");
    let places = any_attribute || names.iter().any(|(how, name)| *how == Use::Attribute && PLACE_ATTRIBUTES.contains(&name.as_str()));
    let reading = (any_attribute && objects) || names.iter().any(|(how, name)| *how == Use::Attribute && READING_ATTRIBUTES.contains(&name.as_str()));
    Wants { objects, runs, places, reading }
}

/// The index's tables a tree for that much is read from, in the order they are read.
pub fn tables_for(wants: &Wants) -> Vec<&'static str> {
    let mut names = vec!["stories", "paragraphs", "runs"];
    if wants.objects {
        names.extend(["pages", "items", "layers"]);
    }
    if wants.places {
        names.push("paragraph_places");
    }
    if wants.reading {
        names.extend(["text_frames", "article_members"]);
    }
    names
}

/// The names an expression gives that Find/Change's tree has and this one does not hold yet, in order, once each
/// (an attribute's with its @).
pub fn not_held(expression: &str) -> Vec<String> {
    let mut out: Vec<String> = Vec::new();
    for (how, name) in names_of(&code_of(expression)) {
        let said = match how {
            Use::Element if NOT_HELD_ELEMENTS.contains(&name.as_str()) => name,
            Use::Attribute if NOT_HELD_ATTRIBUTES.contains(&name.as_str()) => format!("@{name}"),
            _ => continue,
        };
        if !out.contains(&said) {
            out.push(said);
        }
    }
    out
}

/// The names of Find/Change's tree: its elements and its attributes, held or not yet.
fn vocabulary() -> (Vec<&'static str>, Vec<&'static str>) {
    ((0..256).filter_map(Kind::of).map(Kind::name).collect(), (0..256).filter_map(Attr::of).map(Attr::name).collect())
}

/// How many characters one word is from another (insertions, deletions, changes), in lower case.
fn distance(a: &str, b: &str) -> usize {
    let a: Vec<char> = a.to_lowercase().chars().collect();
    let b: Vec<char> = b.to_lowercase().chars().collect();
    let mut row: Vec<usize> = (0..=b.len()).collect();
    for (i, ca) in a.iter().enumerate() {
        let mut diagonal = row[0];
        row[0] = i + 1;
        for (j, cb) in b.iter().enumerate() {
            let above = row[j + 1];
            row[j + 1] = (above + 1).min(row[j] + 1).min(diagonal + usize::from(ca != cb));
            diagonal = above;
        }
    }
    row[b.len()]
}

/// A use's table of DOM words, its names, the other use's names, and the marks each is written with.
type Sides<'a> = (&'a [(&'a str, &'a str)], &'a [&'a str], &'a [&'a str], &'a str, &'a str);

/// What a name the tree does not have was most likely meant as: the tree's word for a DOM name, a held name a letter
/// or two away (or that the name begins), or the same name of the other use.
fn meant(how: Use, name: &str, elements: &[&str], attributes: &[&str]) -> Option<String> {
    let lower = name.to_lowercase();
    let (words, own, other, own_mark, other_mark): Sides = match how {
        Use::Element => (&ELEMENT_WORDS, elements, attributes, "", "@"),
        Use::Attribute => (&ATTRIBUTE_WORDS, attributes, elements, "@", ""),
    };
    if let Some((_, word)) = words.iter().find(|(dom, _)| *dom == lower) {
        return Some(if word.contains(' ') { (*word).to_owned() } else { format!("{own_mark}{word}?") });
    }
    let held = |n: &&&str| !NOT_HELD_ELEMENTS.contains(*n) && !NOT_HELD_ATTRIBUTES.contains(*n);
    let near = own.iter().filter(held).map(|n| (distance(name, n), *n)).min();
    if let Some((_, n)) = near.filter(|(d, _)| *d <= (lower.chars().count() / 3).max(1)) {
        return Some(format!("{own_mark}{n}?"));
    }
    if let Some(n) = own.iter().filter(held).find(|n| lower.chars().count() >= 3 && n.starts_with(lower.as_str())) {
        return Some(format!("{own_mark}{n}?"));
    }
    other.iter().find(|n| **n == lower).map(|n| format!("{other_mark}{n}?"))
}

/// The names an expression gives that Find/Change's tree does not have at all - a misspelling, a DOM name - each once,
/// with what it was most likely meant as.
pub fn unknown_names(expression: &str) -> Vec<String> {
    let (elements, attributes) = vocabulary();
    let mut out: Vec<String> = Vec::new();
    for (how, name) in names_of(&code_of(expression)) {
        let known = match how {
            Use::Element => elements.contains(&name.as_str()) || KEYWORDS.contains(&name.as_str()),
            Use::Attribute => attributes.contains(&name.as_str()),
        };
        if known {
            continue;
        }
        let said = match (how, meant(how, &name, &elements, &attributes)) {
            (Use::Element, Some(m)) => format!("no element {name} ({m})"),
            (Use::Element, None) => format!("no element {name}"),
            (Use::Attribute, Some(m)) => format!("no attribute @{name} ({m})"),
            (Use::Attribute, None) => format!("no attribute @{name}"),
        };
        if !out.contains(&said) {
            out.push(said);
        }
    }
    out
}

/// Whether an expression walks from the pages or their objects to text - which stands under story elements alone.
fn text_under_objects(expression: &str) -> bool {
    let names = names_of(&code_of(expression));
    let element = |list: &[&str]| names.iter().any(|(how, n)| *how == Use::Element && list.contains(&n.as_str()));
    let joined = names.iter().any(|(how, n)| *how == Use::Attribute && (n == "story" || n == "page"));
    element(&OBJECT_ELEMENTS) && element(&TEXT_ELEMENTS) && !joined
}

/// What the answer says of the expression itself.
fn notes_of(expression: &str, wants: &Wants) -> Vec<String> {
    let mut notes = Vec::new();
    let unknown = unknown_names(expression);
    if !unknown.is_empty() {
        let (elements, attributes) = vocabulary();
        let held = |list: Vec<&str>, not: &[&str]| list.into_iter().filter(|n| !not.contains(n)).collect::<Vec<_>>().join(", ");
        notes.push(format!(
            "the tree has {} - a name it does not have finds nothing; its elements: {}; its attributes: {}",
            unknown.join(", "),
            held(elements, &NOT_HELD_ELEMENTS),
            held(attributes, &NOT_HELD_ATTRIBUTES)
        ));
    }
    let missing = not_held(expression);
    if !missing.is_empty() {
        notes.push(format!(
            "KIDMCP's tree does not hold these yet: {} - what is asked of them finds nothing, whatever the document holds (Kohaku Find/Change's Find: XPath has them)",
            missing.join(", ")
        ));
    }
    let mut run_words: Vec<String> = Vec::new();
    for (how, name) in names_of(&code_of(expression)) {
        let word = format!("@{name}");
        if how == Use::Attribute && RUN_ATTRIBUTES.contains(&name.as_str()) && !run_words.contains(&word) {
            run_words.push(word);
        }
    }
    if !wants.runs && !run_words.is_empty() {
        notes.push(format!(
            "{} stand on run elements, which the tree holds only for an expression that names run: //run[@size = '12']",
            run_words.join(", ")
        ));
    }
    notes
}

// ---------------------------------------------------------------------------------------------------------------
// The tables

/// A table's rows and where its columns stand in them: the needed ones first, in their order, then the optional ones.
struct View<'a> {
    rows: &'a [Vec<String>],
    at: Vec<Option<usize>>,
}

impl<'a> View<'a> {
    fn cell(&self, row: &'a [String], column: usize) -> &'a str {
        self.at.get(column).copied().flatten().and_then(|i| row.get(i)).map_or("", |s| s.as_str())
    }
}

/// The table of that name (None when it was not handed over); a needed column it does not have is a "no".
fn view<'a>(tables: &'a [Table], name: &str, needed: &[&str], optional: &[&str]) -> Result<Option<View<'a>>, String> {
    let Some(table) = tables.iter().find(|t| t.name == name) else {
        return Ok(None);
    };
    let mut at = Vec::new();
    for column in needed {
        match table.columns.iter().position(|c| c == column) {
            Some(i) => at.push(Some(i)),
            None => {
                return Err(format!("the table {name} has no column {column} (its columns: {})", table.columns.join(", ")));
            }
        }
    }
    at.extend(optional.iter().map(|column| table.columns.iter().position(|c| c == column)));
    Ok(Some(View { rows: &table.rows, at }))
}

fn needed<'a>(tables: &'a [Table], name: &str, columns: &[&str], optional: &[&str]) -> Result<View<'a>, String> {
    view(tables, name, columns, optional)?.ok_or_else(|| format!("the table {name} was not handed over"))
}

fn whole(text: &str) -> Option<i64> {
    let t = text.trim();
    t.parse::<i64>().ok().or_else(|| t.parse::<f64>().ok().filter(|v| v.fract() == 0.0 && v.abs() < 9.0e15).map(|v| v as i64))
}

fn real(text: &str) -> Option<f64> {
    text.trim().parse::<f64>().ok().filter(|v| v.is_finite())
}

fn truth(text: &str) -> bool {
    matches!(text.trim().to_ascii_lowercase().as_str(), "1" | "true" | "-1" | "yes")
}

/// A length as Find/Change writes one: three decimals at most, no zeros after them ("72", "12.5").
fn length_words(value: f64) -> String {
    let mut words = format!("{value:.3}");
    if words.contains('.') {
        while words.ends_with('0') {
            words.pop();
        }
        if words.ends_with('.') {
            words.pop();
        }
    }
    if words == "-0" { "0".to_owned() } else { words }
}

/// A link's status as Find/Change words it (ok, missing, modified, embedded), from the DOM's LinkStatus.
fn status_words(raw: &str) -> String {
    let name = raw.trim().rsplit('.').next().unwrap_or("").to_ascii_uppercase();
    match name.as_str() {
        "NORMAL" => "ok",
        "LINK_OUT_OF_DATE" => "modified",
        "LINK_MISSING" | "LINK_INACCESSIBLE" => "missing",
        "LINK_EMBEDDED" => "embedded",
        _ => return raw.trim().to_ascii_lowercase(),
    }
    .to_owned()
}

/// The styles' names as Find/Change writes them (style_names: kind, display - the DOM's name - and path): its
/// untranslated full path, the group's name and the style's joined by ":", [Basic Paragraph] in every language. A
/// name the DOM gives two styles of a kind (one in each of two groups) is kept as it reads.
struct Styles {
    paths: HashMap<(String, String), Option<String>>,
}

impl Styles {
    fn of(tables: &[Table]) -> Result<Self, String> {
        let mut paths: HashMap<(String, String), Option<String>> = HashMap::new();
        if let Some(v) = view(tables, "style_names", &["kind", "display", "path"], &[])? {
            for row in v.rows {
                let key = (v.cell(row, 0).to_owned(), v.cell(row, 1).to_owned());
                let path = v.cell(row, 2).to_owned();
                match paths.get(&key) {
                    Some(Some(known)) if *known != path => {
                        paths.insert(key, None);
                    }
                    Some(_) => {}
                    None => {
                        paths.insert(key, Some(path));
                    }
                }
            }
        }
        Ok(Self { paths })
    }

    fn path(&self, kind: &str, display: &str, notes: &mut Vec<String>) -> String {
        match self.paths.get(&(kind.to_owned(), display.to_owned())) {
            Some(Some(path)) => path.clone(),
            Some(None) => {
                let note = format!("two {kind} styles are named \"{display}\" (in two style groups): @style holds the name alone for both");
                if !notes.contains(&note) {
                    notes.push(note);
                }
                display.to_owned()
            }
            None => display.to_owned(),
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------
// The tree

/// What the answer says of a node: its element and attributes, where it stands, and the DOM's way to it.
struct Shown {
    head: String,
    at: String,
    path: String,
    /// The document's thing it stands for.
    target: Option<Target>,
}

/// An object's target, by its id as a table writes it.
fn object_of(id: &str) -> Option<Target> {
    whole(id).and_then(|v| u32::try_from(v).ok()).map(Target::Object)
}

impl Shown {
    fn line(&self) -> String {
        let mut line = self.head.clone();
        for part in [&self.at, &self.path] {
            if !part.is_empty() {
                line.push_str(" - ");
                line.push_str(part);
            }
        }
        line
    }
}

/// A text as a line shows it: returns and tabs written out, a quote escaped, cut at that many characters.
fn shown_text(text: &str, cut: usize) -> String {
    let mut out = String::new();
    for (n, c) in text.chars().enumerate() {
        if n == cut {
            out.push_str("...");
            break;
        }
        match c {
            '\r' => out.push_str("\\r"),
            '\n' => out.push_str("\\n"),
            '\t' => out.push_str("\\t"),
            '"' => out.push_str("\\\""),
            _ => out.push(c),
        }
    }
    out
}

fn text_at(story: u32, start: i32, end: i32, text: &str) -> String {
    format!("story {story} [{start}, {end}) \"{}\"", shown_text(text, TEXT_CUT))
}

fn text_path(story: u32, start: i32, end: i32) -> String {
    if end > start {
        format!("stories.itemByID({story}).characters.itemByRange({start}, {})", end - 1)
    } else {
        format!("stories.itemByID({story}).insertionPoints[{start}]")
    }
}

/// The tree as it grows, and what each of its nodes is (a node's place carries its number there: Place::tag).
struct Grow {
    builder: Builder,
    shown: Vec<Shown>,
    /// A text node's entry in shown, by its story and its start (the tree gives a text node back by where it stands alone).
    texts: HashMap<(u32, i32), usize>,
    counts: HashMap<&'static str, usize>,
    notes: Vec<String>,
    /// The objects left out for standing more than MOST_DEPTH deep: said in a note, not dropped without a word.
    too_deep: usize,
}

impl Grow {
    fn place(&self, story: u32, start: i32, end: i32) -> Result<Place, String> {
        let tag = u32::try_from(self.shown.len() + 1).map_err(|_| "the tree has too many nodes".to_owned())?;
        Ok(Place { story, start, end, thing: Thing::Text, tag, doc: 0 })
    }

    #[allow(clippy::too_many_arguments)]
    fn open(&mut self, kind: Kind, story: u32, start: i32, end: i32, attrs: &[(Attr, String)], at: String, path: String, target: Option<Target>) -> Result<(), String> {
        let place = self.place(story, start, end)?;
        self.builder.open(kind, Some(place)).map_err(|e| e.message)?;
        let mut head = kind.name().to_owned();
        for (attr, value) in attrs {
            self.builder.attr(*attr, value).map_err(|e| e.message)?;
            let _ = write!(head, " @{}=\"{}\"", attr.name(), shown_text(value, 200));
        }
        self.shown.push(Shown { head, at, path, target });
        *self.counts.entry(kind.name()).or_default() += 1;
        Ok(())
    }

    fn close(&mut self) -> Result<(), String> {
        self.builder.close().map_err(|e| e.message)
    }

    fn text(&mut self, story: u32, start: i32, end: i32, text: &str) -> Result<(), String> {
        if text.is_empty() {
            return Ok(());
        }
        let place = self.place(story, start, end)?;
        self.builder.text(text, place).map_err(|e| e.message)?;
        self.texts.insert((story, start), self.shown.len());
        self.shown.push(Shown {
            head: "text()".to_owned(),
            at: text_at(story, start, end, text),
            path: text_path(story, start, end),
            target: Some(Target::Text { story, start, end }),
        });
        Ok(())
    }
}

/// A tree built, and what its nodes are.
struct Made {
    tree: DocTree,
    shown: Vec<Shown>,
    texts: HashMap<(u32, i32), usize>,
    counts: String,
    notes: Vec<String>,
    /// The objects left out for standing more than MOST_DEPTH deep.
    too_deep: usize,
}

fn build(document: &str, tables: &[Table], wants: &Wants) -> Result<Made, String> {
    let styles = Styles::of(tables)?;
    let mut grow = Grow { builder: Builder::new(document), shown: Vec::new(), texts: HashMap::new(), counts: HashMap::new(), notes: Vec::new(), too_deep: 0 };
    if wants.objects {
        spreads(&mut grow, tables, &styles, wants.reading)?;
    }
    if grow.too_deep > 0 {
        grow.notes.push(format!(
            "{} object(s) nested more than {MOST_DEPTH} deep are not in the tree - what is asked of them finds nothing",
            grow.too_deep
        ));
    }
    stories(&mut grow, tables, &styles, wants)?;
    let counts = ["spread", "page", "pasteboard", "item", "image", "story", "paragraph", "span", "run"]
        .iter()
        .filter_map(|kind| grow.counts.get(kind).map(|n| format!("{kind} {n}")))
        .collect::<Vec<_>>()
        .join(", ");
    let tree = grow.builder.finish().map_err(|e| e.message)?;
    Ok(Made { tree, shown: grow.shown, texts: grow.texts, counts, notes: grow.notes, too_deep: grow.too_deep })
}

// The pages and the objects

struct PageRow<'a> {
    id: &'a str,
    name: &'a str,
    offset: i64,
    spread: &'a str,
    master: &'a str,
    top: f64,
    left: f64,
    bottom: Option<f64>,
    right: Option<f64>,
}

struct ItemRow<'a> {
    id: &'a str,
    class: &'a str,
    name: &'a str,
    label: &'a str,
    page_offset: Option<i64>,
    layer: &'a str,
    parent: &'a str,
    parent_class: &'a str,
    bounds: Option<[f64; 4]>,
    visible: bool,
    locked: bool,
    style: &'a str,
    story: &'a str,
    link: &'a str,
    link_status: &'a str,
    rotation: f64,
    fill: &'a str,
    stroke: &'a str,
    /// What the frame is made for: TEXT_TYPE, GRAPHIC_TYPE, UNASSIGNED (or the script's ContentType.GRAPHIC_TYPE).
    content_type: &'a str,
}

/// What the objects of one read stand on and in.
struct Objects<'a> {
    items: Vec<ItemRow<'a>>,
    children: HashMap<&'a str, Vec<usize>>,
    /// A layer's: hidden, locked.
    layers: HashMap<&'a str, (bool, bool)>,
    /// How a person reads each item, by its id (for an expression that asks it).
    readings: HashMap<&'a str, kid_reading::Reading>,
}

const ITEM_COLUMNS: [&str; 18] = [
    "id", "class", "name", "label", "page_offset", "layer", "parent", "parent_class", "top", "left", "bottom", "right", "visible", "locked", "style",
    "story", "link", "link_status",
];

fn spreads(grow: &mut Grow, tables: &[Table], styles: &Styles, reading: bool) -> Result<(), String> {
    let pv = needed(tables, "pages", &["id", "name", "offset", "spread", "master", "top", "left"], &["bottom", "right"])?;
    let iv = needed(tables, "items", &ITEM_COLUMNS, &["rotation", "fill", "stroke", "content_type"])?;
    let mut pages: Vec<PageRow> = pv
        .rows
        .iter()
        .filter_map(|r| {
            Some(PageRow {
                id: pv.cell(r, 0),
                name: pv.cell(r, 1),
                offset: whole(pv.cell(r, 2))?,
                spread: pv.cell(r, 3),
                master: pv.cell(r, 4),
                top: real(pv.cell(r, 5)).unwrap_or(0.0),
                left: real(pv.cell(r, 6)).unwrap_or(0.0),
                bottom: real(pv.cell(r, 7)),
                right: real(pv.cell(r, 8)),
            })
        })
        .collect();
    pages.sort_by_key(|p| p.offset);
    let items: Vec<ItemRow> = iv
        .rows
        .iter()
        .map(|r| {
            let b = [real(iv.cell(r, 8)), real(iv.cell(r, 9)), real(iv.cell(r, 10)), real(iv.cell(r, 11))];
            ItemRow {
                id: iv.cell(r, 0),
                class: iv.cell(r, 1),
                name: iv.cell(r, 2),
                label: iv.cell(r, 3),
                page_offset: whole(iv.cell(r, 4)),
                layer: iv.cell(r, 5),
                parent: iv.cell(r, 6),
                parent_class: iv.cell(r, 7),
                bounds: match b {
                    [Some(t), Some(l), Some(bo), Some(ri)] => Some([t, l, bo, ri]),
                    _ => None,
                },
                visible: truth(iv.cell(r, 12)),
                locked: truth(iv.cell(r, 13)),
                style: iv.cell(r, 14),
                story: iv.cell(r, 15),
                link: iv.cell(r, 16),
                link_status: iv.cell(r, 17),
                rotation: real(iv.cell(r, 18)).unwrap_or(0.0),
                fill: iv.cell(r, 19),
                stroke: iv.cell(r, 20),
                content_type: iv.cell(r, 21),
            }
        })
        .collect();
    let mut children: HashMap<&str, Vec<usize>> = HashMap::new();
    for (i, item) in items.iter().enumerate() {
        if item.parent_class != "Spread" && item.parent_class != "MasterSpread" && item.parent != item.id {
            children.entry(item.parent).or_default().push(i);
        }
    }
    let mut layers = HashMap::new();
    if let Some(lv) = view(tables, "layers", &["name", "visible", "locked"], &[])? {
        for r in lv.rows {
            layers.insert(lv.cell(r, 0), (!truth(lv.cell(r, 1)), truth(lv.cell(r, 2))));
        }
    }
    let mut objects = Objects { items, children, layers, readings: HashMap::new() };
    if reading {
        objects.readings = reading::readings(tables, &pages, &objects)?;
    }
    let mut spread_n = 0;
    let mut k = 0;
    while k < pages.len() {
        let spread = pages[k].spread;
        let mut end = k;
        while end < pages.len() && pages[end].spread == spread {
            end += 1;
        }
        spread_n += 1;
        grow.open(Kind::Spread, 0, 0, 0, &[(Attr::N, spread_n.to_string())], String::new(), format!("spreads.itemByID({spread})"), object_of(spread))?;
        let on_spread = |item: &ItemRow| item.parent_class == "Spread" && item.parent == spread;
        for page in &pages[k..end] {
            let mut attrs = vec![(Attr::Name, page.name.to_owned()), (Attr::N, (page.offset + 1).to_string())];
            if !page.master.is_empty() {
                attrs.push((Attr::Parent, page.master.to_owned()));
            }
            grow.open(Kind::Page, 0, 0, 0, &attrs, String::new(), format!("pages.itemByID({})", page.id), object_of(page.id))?;
            let at = format!("page \"{}\"", page.name);
            for (i, item) in objects.items.iter().enumerate() {
                if on_spread(item) && item.page_offset == Some(page.offset) {
                    object(grow, &objects, i, Some(page), styles, &at, 0)?;
                }
            }
            grow.close()?;
        }
        let pasted: Vec<usize> = objects
            .items
            .iter()
            .enumerate()
            .filter(|(_, item)| on_spread(item) && !pages[k..end].iter().any(|p| item.page_offset == Some(p.offset)))
            .map(|(i, _)| i)
            .collect();
        if !pasted.is_empty() {
            let at = format!("the pasteboard of spread {spread_n}");
            grow.open(Kind::Pasteboard, 0, 0, 0, &[], at.clone(), format!("spreads.itemByID({spread})"), object_of(spread))?;
            for i in pasted {
                object(grow, &objects, i, None, styles, &at, 0)?;
            }
            grow.close()?;
        }
        grow.close()?;
        k = end;
    }
    Ok(())
}

/// How many objects stand at i and under it - counted with a list of its own, not by recursion (the nesting it is asked of
/// is the one too deep to walk), and no more than there are objects.
fn held_below(objects: &Objects, i: usize) -> usize {
    let mut left = vec![i];
    let mut n = 0;
    while let Some(at) = left.pop() {
        n += 1;
        if n >= objects.items.len() {
            break;
        }
        if let Some(kids) = objects.children.get(objects.items[at].id) {
            left.extend(kids.iter().copied());
        }
    }
    n
}

/// An object and what it holds: an item element - or an image element for a frame's picture. On a page: its @x and @y
/// from the page's top-left (the pasteboard's have none - Find/Change's).
fn object(grow: &mut Grow, objects: &Objects, i: usize, page: Option<&PageRow>, styles: &Styles, at: &str, depth: usize) -> Result<(), String> {
    if depth > MOST_DEPTH {
        grow.too_deep += held_below(objects, i);
        return Ok(());
    }
    let item = &objects.items[i];
    if GRAPHIC_CLASSES.contains(&item.class) {
        let mut attrs = vec![(Attr::Id, item.id.to_owned())];
        if !item.link.is_empty() {
            attrs.push((Attr::Link, item.link.to_owned()));
            attrs.push((Attr::Status, status_words(item.link_status)));
        }
        grow.open(Kind::Image, 0, 0, 0, &attrs, at.to_owned(), format!("pageItems.itemByID({}).allGraphics[0]", item.parent), object_of(item.id))?;
        return grow.close();
    }
    let kids = objects.children.get(item.id);
    let graphic = kids.is_some_and(|k| k.iter().any(|&c| GRAPHIC_CLASSES.contains(&objects.items[c].class)));
    let kind = match item.class {
        "Group" => "group",
        "TextFrame" => "text",
        _ if graphic => "graphic",
        _ => "shape",
    };
    let mut attrs = vec![(Attr::Type, kind.to_owned()), (Attr::Id, item.id.to_owned())];
    if !item.style.is_empty() {
        let style = styles.path("object", item.style, &mut grow.notes);
        attrs.push((Attr::Style, style));
    }
    for (attr, value) in [(Attr::Name, item.name), (Attr::Label, item.label), (Attr::Layer, item.layer)] {
        if !value.is_empty() {
            attrs.push((attr, value.to_owned()));
        }
    }
    let (layer_hidden, layer_locked) = objects.layers.get(item.layer).copied().unwrap_or((false, false));
    if item.locked || layer_locked {
        attrs.push((Attr::Locked, "true".to_owned()));
    }
    if !item.visible || layer_hidden {
        attrs.push((Attr::Hidden, "true".to_owned()));
    }
    if let Some([top, left, bottom, right]) = item.bounds {
        if let Some(page) = page {
            attrs.push((Attr::X, length_words(left - page.left)));
            attrs.push((Attr::Y, length_words(top - page.top)));
        }
        attrs.push((Attr::Width, length_words(right - left)));
        attrs.push((Attr::Height, length_words(bottom - top)));
    }
    if kind == "text" && !item.story.is_empty() {
        attrs.push((Attr::Story, item.story.to_owned()));
    }
    if let Some(r) = objects.readings.get(item.id) {
        if let Some(n) = r.order {
            attrs.push((Attr::Order, n.to_string()));
        }
        attrs.push((Attr::Role, r.role.name().to_owned()));
        if let Some(figure) = r.caption_of {
            attrs.push((Attr::CaptionOf, figure.to_string()));
        }
        attrs.push((Attr::Why, r.why.clone()));
    }
    grow.open(Kind::Item, 0, 0, 0, &attrs, at.to_owned(), format!("pageItems.itemByID({})", item.id), object_of(item.id))?;
    if let Some(kids) = kids {
        for &c in kids {
            object(grow, objects, c, page, styles, at, depth + 1)?;
        }
    }
    grow.close()
}

// The stories

struct ParaRow<'a> {
    start: i32,
    style: &'a str,
    contents: &'a str,
}

struct RunRow<'a> {
    start: i32,
    end: i32,
    char_style: &'a str,
    font: &'a str,
    font_style: &'a str,
    size: &'a str,
    fill: &'a str,
}

/// A stretch of a paragraph set alike: its span's style (None: no span), and its run's look (font, its style, size,
/// fill).
#[derive(Clone, PartialEq)]
struct Piece {
    start: i32,
    end: i32,
    span: Option<String>,
    look: [String; 4],
}

fn stories(grow: &mut Grow, tables: &[Table], styles: &Styles, wants: &Wants) -> Result<(), String> {
    let sv = needed(tables, "stories", &["id"], &["length"])?;
    let pv = needed(tables, "paragraphs", &["story", "start", "style", "contents"], &[])?;
    let rv = needed(tables, "runs", &["story", "start", "length", "char_style"], &["font", "font_style", "size", "fill"])?;
    // Where each paragraph is set, for an expression that asks it (Wants::places) - by its story and its start.
    let mut places: HashMap<(&str, i32), SetAt> = HashMap::new();
    if wants.places {
        let qv = needed(tables, "paragraph_places", &["story", "start", "page", "overset", "lines"], &[])?;
        for r in qv.rows {
            let Some(start) = whole(qv.cell(r, 1)).and_then(|s| i32::try_from(s).ok()) else { continue };
            let place = SetAt { page: qv.cell(r, 2).trim(), overset: truth(qv.cell(r, 3)), lines: whole(qv.cell(r, 4)).unwrap_or(0) };
            places.insert((qv.cell(r, 0).trim(), start), place);
        }
    }
    let mut paragraphs: HashMap<&str, Vec<ParaRow>> = HashMap::new();
    for r in pv.rows {
        let Some(start) = whole(pv.cell(r, 1)).and_then(|s| i32::try_from(s).ok()) else { continue };
        paragraphs.entry(pv.cell(r, 0).trim()).or_default().push(ParaRow { start, style: pv.cell(r, 2), contents: pv.cell(r, 3) });
    }
    let mut runs: HashMap<&str, Vec<RunRow>> = HashMap::new();
    for r in rv.rows {
        let (Some(start), Some(length)) = (whole(rv.cell(r, 1)), whole(rv.cell(r, 2))) else { continue };
        let (Ok(start), Ok(end)) = (i32::try_from(start), i32::try_from(start + length)) else { continue };
        runs.entry(rv.cell(r, 0).trim()).or_default().push(RunRow {
            start,
            end,
            char_style: rv.cell(r, 3),
            font: rv.cell(r, 4),
            font_style: rv.cell(r, 5),
            size: rv.cell(r, 6),
            fill: rv.cell(r, 7),
        });
    }
    for list in paragraphs.values_mut() {
        list.sort_by_key(|p| p.start);
    }
    for list in runs.values_mut() {
        list.sort_by_key(|r| r.start);
    }
    for r in sv.rows {
        let id = sv.cell(r, 0).trim();
        let Ok(story) = id.parse::<u32>() else { continue };
        let paras: &[ParaRow] = paragraphs.get(id).map_or(&[], |v| v.as_slice());
        let story_runs: &[RunRow] = runs.get(id).map_or(&[], |v| v.as_slice());
        let read_end = paras.last().map_or(0, |p| p.start.saturating_add(i32::try_from(units_of(p.contents).len()).unwrap_or(0)));
        let length = whole(sv.cell(r, 1)).and_then(|l| i32::try_from(l).ok()).unwrap_or(read_end);
        let first = paras.first().map(|p| own_text(p.contents, 0, usize::MAX)).unwrap_or_default();
        grow.open(Kind::Story, story, 0, length, &[(Attr::Id, story.to_string())], text_at(story, 0, length, &first), format!("stories.itemByID({story})"), Some(Target::Object(story)))?;
        for p in paras {
            paragraph(grow, story, p, story_runs, styles, wants, places.get(&(id, p.start)))?;
        }
        grow.close()?;
    }
    Ok(())
}

/// A text's places as InDesign counts them: one for each character - one for a character outside the BMP too, which is
/// two units in UTF-16 (a story's length, a paragraph's start and the DOM's characters all count it so; measured 2026-12-09).
fn units_of(text: &str) -> Vec<char> {
    text.chars().collect()
}

/// The text of places [from, to) of a paragraph's contents, less its ending return and what stands for no text of its
/// own (a footnote's, a table's or an anchored object's character).
fn own_text(text: &str, from: usize, to: usize) -> String {
    let units = units_of(text);
    let to = to.min(units.len());
    let from = from.min(to);
    let less_return = if to > from && to == units.len() && units[to - 1] == '\r' { to - 1 } else { to };
    units[from..less_return].iter().filter(|c| !MARKERS.contains(c)).collect()
}

/// Where a paragraph is set (paragraph_places): the page it starts on ("" for none), whether it is overset, its lines.
struct SetAt<'a> {
    page: &'a str,
    overset: bool,
    lines: i64,
}

fn paragraph(grow: &mut Grow, story: u32, p: &ParaRow, runs: &[RunRow], styles: &Styles, wants: &Wants, place: Option<&SetAt>) -> Result<(), String> {
    let units = units_of(p.contents);
    let len = i32::try_from(units.len()).map_err(|_| "a paragraph too long".to_owned())?;
    let ps = p.start;
    // (its return is not its text: Find/Change's tree)
    let pe = ps + if units.last() == Some(&'\r') { len - 1 } else { len };
    let text = |a: i32, b: i32| own_text(p.contents, usize::try_from(a - ps).unwrap_or(0), usize::try_from(b - ps).unwrap_or(0));
    let mut attrs = Vec::new();
    if !p.style.is_empty() {
        let style = styles.path("paragraph", p.style, &mut grow.notes);
        attrs.push((Attr::Style, style));
    }
    // Where it is set, as Find/Change's tree says it: the page it starts on - none on the pasteboard -, overset when its start or
    // its last character is in no frame (it keeps the page it starts on), the lines it is set in.
    if let Some(place) = place {
        if !place.page.is_empty() {
            attrs.push((Attr::Page, place.page.to_owned()));
        }
        if place.overset {
            attrs.push((Attr::Overset, "true".to_owned()));
        }
        if place.lines > 0 {
            attrs.push((Attr::Lines, place.lines.to_string()));
        }
    }
    grow.open(Kind::Paragraph, story, ps, pe, &attrs, text_at(story, ps, pe, &text(ps, pe)), text_path(story, ps, pe), Some(Target::Text { story, start: ps, end: pe }))?;
    // The stretches: the runs cut at the paragraph's ends, a gap between two of them a stretch of no style.
    let mut pieces: Vec<Piece> = Vec::new();
    let mut at = ps;
    for run in runs.iter().filter(|r| r.end > ps && r.start < pe) {
        let (s, e) = (run.start.max(at), run.end.min(pe));
        if s >= e {
            continue;
        }
        if s > at {
            pieces.push(Piece { start: at, end: s, span: None, look: Default::default() });
        }
        let style = styles.path("character", run.char_style, &mut grow.notes);
        let span = (!style.is_empty() && style != "[None]").then_some(style);
        let size = real(run.size).filter(|v| *v > 0.0).map(length_words).unwrap_or_default();
        let piece = Piece { start: s, end: e, span, look: [run.font.to_owned(), run.font_style.to_owned(), size, run.fill.to_owned()] };
        match pieces.last_mut() {
            Some(last) if last.end == s && last.span == piece.span && last.look == piece.look => last.end = e,
            _ => pieces.push(piece),
        }
        at = e;
    }
    if at < pe {
        pieces.push(Piece { start: at, end: pe, span: None, look: Default::default() });
    }
    let mut k = 0;
    while k < pieces.len() {
        let mut end = k + 1;
        while end < pieces.len() && pieces[end].span == pieces[k].span {
            end += 1;
        }
        let group = &pieces[k..end];
        let (gs, ge) = (group[0].start, group[group.len() - 1].end);
        let words = text(gs, ge);
        if !words.is_empty() {
            if let Some(style) = &group[0].span {
                grow.open(Kind::Span, story, gs, ge, &[(Attr::Style, style.clone())], text_at(story, gs, ge, &words), text_path(story, gs, ge), Some(Target::Text { story, start: gs, end: ge }))?;
            }
            if wants.runs {
                for piece in group {
                    let words = text(piece.start, piece.end);
                    if words.is_empty() {
                        continue;
                    }
                    let attrs: Vec<(Attr, String)> = [Attr::Font, Attr::FontStyle, Attr::Size, Attr::Fill]
                        .into_iter()
                        .zip(piece.look.iter())
                        .filter(|(_, v)| !v.is_empty())
                        .map(|(a, v)| (a, v.clone()))
                        .collect();
                    let (s, e) = (piece.start, piece.end);
                    grow.open(Kind::Run, story, s, e, &attrs, text_at(story, s, e, &words), text_path(story, s, e), Some(Target::Text { story, start: s, end: e }))?;
                    grow.text(story, s, e, &words)?;
                    grow.close()?;
                }
            } else {
                grow.text(story, gs, ge, &words)?;
            }
            if group[0].span.is_some() {
                grow.close()?;
            }
        }
        k = end;
    }
    grow.close()
}

// ---------------------------------------------------------------------------------------------------------------
// The question

fn fault_words(fault: &Fault) -> String {
    if fault.line > 0 {
        format!("{} at line {}, column {}: {}", fault.code, fault.line, fault.column, fault.message)
    } else {
        format!("{}: {}", fault.code, fault.message)
    }
}

/// An expression asked of a document's tree: its evaluation under way on kx's own thread, or ended.
pub struct Question {
    document: String,
    made: Made,
    evaluation: Evaluation,
    /// The expression walks from the pages or their objects to text (said when it finds nothing).
    text_under_objects: bool,
}

/// Builds the tree from the tables and starts the evaluation. A "no": the expression's fault (its code first), or
/// what the tables lack.
pub fn start(document: &str, tables: &[Table], expression: &str, limits: &Limits) -> Result<Question, String> {
    let compiled = Expression::compile(expression).map_err(|f| fault_words(&f))?;
    let wants = wants_of(expression);
    let mut made = build(document, tables, &wants)?;
    made.notes.extend(notes_of(expression, &wants));
    let options = RunOptions {
        time_limit_ms: limits.time_limit_ms,
        implicit_timezone_minutes: limits.timezone_minutes,
        max_bytes: MOST_BYTES,
        ..RunOptions::default()
    };
    let evaluation = compiled.start(&made.tree, &options);
    Ok(Question { document: document.to_owned(), made, evaluation, text_under_objects: text_under_objects(expression) })
}

impl Question {
    /// Whether the evaluation has ended, waiting at most timeout for it.
    pub fn wait(&mut self, timeout: Duration) -> bool {
        self.evaluation.wait(timeout).is_some()
    }

    /// Asks the evaluation to stop (it ends with KXLM0002 soon after).
    pub fn cancel(&self) {
        self.evaluation.cancel();
    }

    /// The answer, waited for: a line of counts, a line for each of the first nodes (that many at most), the values,
    /// the notes. A "no": the evaluation's fault, its code first.
    pub fn answer(mut self, shown: usize) -> Result<Asked, String> {
        let answer = self.outcome()?;
        Ok(self.words_of(&answer, shown))
    }

    /// What the answer found, waited for: its first nodes (most of them) as the document's things, and its values. A "no":
    /// the evaluation's fault, its code first.
    pub fn found(mut self, most: usize) -> Result<Found, String> {
        // (what is handed carries no words - a note cannot ride with it, so an answer that would leave objects out is refused)
        if self.made.too_deep > 0 {
            return Err(format!(
                "{} object(s) nested more than {MOST_DEPTH} deep are not in the tree - an answer would leave them out, so none is given",
                self.made.too_deep
            ));
        }
        let answer = self.outcome()?;
        let targets = answer
            .places
            .iter()
            .take(most)
            .map(|place| {
                // (a text node comes back with where it stands - all of it, its parts gathered)
                if place.tag == 0 && place.thing == Thing::Text {
                    Some(Target::Text { story: place.story, start: place.start, end: place.end })
                } else {
                    self.shown_of(place).and_then(|s| s.target)
                }
            })
            .collect();
        Ok(Found {
            targets,
            nodes: answer.places.len() + answer.placeless,
            placeless: answer.placeless,
            values: answer.values.clone(),
            value_count: answer.value_count,
        })
    }

    /// What the answer says of a node: the entry of its number - or, for a text node (which the tree gives back by where it
    /// stands, not by the number it was given), the entry of the text that starts where it does.
    fn shown_of(&self, place: &Place) -> Option<&Shown> {
        match usize::try_from(place.tag).ok().and_then(|t| t.checked_sub(1)) {
            Some(t) => self.made.shown.get(t),
            None if place.thing == Thing::Text => self.made.texts.get(&(place.story, place.start)).and_then(|&i| self.made.shown.get(i)),
            None => None,
        }
    }

    /// The evaluation's outcome, waited for.
    fn outcome(&mut self) -> Result<Answer, String> {
        let outcome = loop {
            if let Some(outcome) = self.evaluation.wait(Duration::from_millis(250)) {
                break outcome.clone();
            }
        };
        outcome.map_err(|f| fault_words(&f))
    }

    fn words_of(&self, answer: &Answer, shown: usize) -> Asked {
        let nodes = answer.places.len() + answer.placeless;
        let mut w = format!("{nodes} node(s), {} value(s) - \"{}\"; the tree: {}", answer.value_count, self.document, self.made.counts);
        for (n, place) in answer.places.iter().take(shown).enumerate() {
            let line = self.shown_of(place).map_or_else(|| "(a node the tree did not number)".to_owned(), Shown::line);
            let _ = write!(w, "\n{}. {line}", n + 1);
        }
        if answer.places.len() > shown {
            let _ = write!(w, "\n... and {} more node(s) - max_nodes shows more", answer.places.len() - shown);
        }
        if answer.placeless > 0 {
            let _ = write!(w, "\n{} node(s) that stand nowhere: the document", answer.placeless);
        }
        if answer.value_count > answer.values.len() {
            let _ = write!(w, "\nthe first {} of {} values - string-join(..., ', ') gives them all as one:", answer.values.len(), answer.value_count);
        }
        for value in &answer.values {
            let _ = write!(w, "\n= {}", shown_text(value, VALUE_CUT));
        }
        for note in &self.made.notes {
            let _ = write!(w, "\nnote: {note}");
        }
        if self.text_under_objects && nodes == 0 && answer.values.iter().all(|v| v == "0" || v == "false") {
            let _ = write!(
                w,
                "\nnote: text does not stand under pages or items in this tree - paragraphs are children of story elements; a frame's text: \
                 //story[@id = //item[@label = 'x']/@story]/paragraph; a page's text: //paragraph[@page = '2']"
            );
        }
        Asked { words: w, nodes, values: answer.values.clone(), value_count: answer.value_count }
    }
}

/// start, then the answer waited for (the tests', and a caller's that may block).
pub fn ask(document: &str, tables: &[Table], expression: &str, shown: usize, time_limit_ms: u32) -> Result<Asked, String> {
    start(document, tables, expression, &Limits { time_limit_ms, timezone_minutes: 0 })?.answer(shown)
}
