//! A document's text as a tree, and XPath 3.1 asked of it: the stories of an InDesign document, their paragraphs and
//! what stands in those - runs of a character style, ruby, footnotes, tables - as elements, each remembering WHERE IT
//! STANDS (a story, and a range of its text), so what an expression selects comes back as places.
//!
//! The caller reads the document (that needs InDesign's SDK, and is the plug-in's C++) and hands it over in document
//! order: an element opened by its kind and its place, its attributes, the text in it with the place of that text, the
//! element closed. THE NAMES ARE HERE AND NOWHERE ELSE - [Kind::name], [Attr::name] - so every plug-in that reads a
//! document this way shows an expression the same tree:
//!
//! ```text
//! document  @name
//!   spread  @n                             the pages side by side, and what lies on the pasteboard beside them
//!     page  @name @n @parent               a page (parent: its parent page's name)
//!       item  @type @id @name @label @layer @locked @hidden @x @y @width @height @story
//!                                          an object on the page (in a group: under its group's item)
//!             @order @role @caption-of @why   how a person reads it (KIDMCP's xpath, when an expression names
//!                                          them): its place in the spread's reading order, what it is for, the
//!                                          figure it is the caption of, and how sure that is and why
//!         image  @id @link @status @ppi    what a frame holds: a placed picture
//!   story  @id
//!     paragraph  @style @page @lines @overridden @overset
//!       (text)
//!       span  @style                      a run of a character style
//!       ruby  @reading                    the base text of a ruby
//!       footnote                          where its reference stands; holds paragraphs
//!       item  ... @anchored                 an object anchored in the text, where its anchor stands - a page's item's
//!                                          attributes and what is in it (image, a group's items), and how it is
//!                                          anchored: inline | above | custom (x, y: when it is drawn on a page)
//!       table  @style @rows @columns @page      where its anchor stands
//!         column  @n                      empty: a column to select - its cells are cell[@column = N]
//!         row  @n @type                   header | body | footer
//!           cell  @row @column @rowspan @colspan @style @page     holds paragraphs
//! ```
//!
//! Text is taken as it stands, a character a position: the caller leaves out only what an element stands for (a
//! footnote's reference, a table's anchor, an anchored object's) and a paragraph's own end.
//!
//! The XPath itself is Kohaku XSLT's (kx::query): an expression is compiled once ([Expression]) and evaluated over a
//! tree on a thread of its own ([Evaluation]), waited for a little at a time and cancelled; it reads nothing from
//! outside the tree.
//!
//! SHARED: Kohaku MCP for Adobe InDesign holds this crate; another plug-in borrows it (its Rust half links it by path), so
//! a change here changes what another plug-in's Find: XPath lists too.

#![forbid(unsafe_code)]

use std::collections::HashSet;
use std::sync::Arc;
use std::time::Duration;

use kx::query::{Hit, HostTree, HostTreeBuilder, Query, QueryError, QueryOptions, Running};

pub use kx::query::RunOptions;

/// What a place is the place of, when that is more than the text standing there: a table or a part of one. Two nodes
/// at the same text are one place when they are the same thing, two when they are not (a cell, and the paragraph that
/// fills it).
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, Hash)]
pub enum Thing {
    #[default]
    Text = 0,
    Table = 1,
    Row = 2,
    Column = 3,
    Cell = 4,
    /// An object of a page (a frame, a picture in one, a group): no text of its own stands for it - the caller's
    /// number (tag) names it.
    Item = 5,
    /// A page: the same.
    Page = 6,
}

impl Thing {
    /// What an element of that kind is.
    pub fn of(kind: Kind) -> Self {
        match kind {
            Kind::Table => Self::Table,
            Kind::Row => Self::Row,
            Kind::Column => Self::Column,
            Kind::Cell => Self::Cell,
            Kind::Item | Kind::Image => Self::Item,
            Kind::Page => Self::Page,
            _ => Self::Text,
        }
    }
}

/// Where a node stands: [start, end) of a story's text, the story by the caller's number of it; what it is there
/// ([Thing] - the builder's to say, by the element's kind), and a number of the caller's that comes back with it (tag:
/// its table, for a table and what is in one).
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct Place {
    pub story: u32,
    pub start: i32,
    pub end: i32,
    pub thing: Thing,
    pub tag: u32,
    /// Which document of a set it stands in, from 1 ([Builder::new_set] - the builder's to say, whatever the caller
    /// wrote there); 0 in a tree of one document.
    pub doc: u32,
}

impl Place {
    /// The place of text, or of an element that is its text.
    pub fn text(story: u32, start: i32, end: i32) -> Self {
        Self { story, start, end, thing: Thing::Text, tag: 0, doc: 0 }
    }
}

/// The elements under the document's.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Kind {
    Story = 1,
    Paragraph = 2,
    Span = 3,
    Ruby = 4,
    Footnote = 5,
    Table = 6,
    Row = 7,
    Cell = 8,
    Column = 9,
    Spread = 10,
    Page = 11,
    Item = 12,
    Image = 13,
    /// A parent page's spread: its pages under it, as a spread's.
    Master = 14,
    /// Under a spread or a master: its objects that stand on no page.
    Pasteboard = 15,
    /// Under a paragraph or a span: a stretch of text set alike - its font, its size and the rest its attributes.
    Run = 16,
    /// Under the root of a set of documents ([Builder::new_set]) alone: one of them - what a tree of one document
    /// has as its root.
    Document = 17,
}

impl Kind {
    /// The kind of that number (the C boundary's); None for a number that is none.
    pub fn of(number: i32) -> Option<Self> {
        Some(match number {
            1 => Self::Story,
            2 => Self::Paragraph,
            3 => Self::Span,
            4 => Self::Ruby,
            5 => Self::Footnote,
            6 => Self::Table,
            7 => Self::Row,
            8 => Self::Cell,
            9 => Self::Column,
            10 => Self::Spread,
            11 => Self::Page,
            12 => Self::Item,
            13 => Self::Image,
            14 => Self::Master,
            15 => Self::Pasteboard,
            16 => Self::Run,
            17 => Self::Document,
            _ => return None,
        })
    }

    /// The element's name, as an expression writes it.
    pub fn name(self) -> &'static str {
        match self {
            Self::Story => "story",
            Self::Paragraph => "paragraph",
            Self::Span => "span",
            Self::Ruby => "ruby",
            Self::Footnote => "footnote",
            Self::Table => "table",
            Self::Row => "row",
            Self::Cell => "cell",
            Self::Column => "column",
            Self::Spread => "spread",
            Self::Page => "page",
            Self::Item => "item",
            Self::Image => "image",
            Self::Master => "master",
            Self::Pasteboard => "pasteboard",
            Self::Run => "run",
            Self::Document => DOCUMENT,
        }
    }
}

/// The attributes.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Attr {
    Id = 1,
    Style = 2,
    Reading = 3,
    Rows = 4,
    Columns = 5,
    N = 6,
    Type = 7,
    Row = 8,
    Column = 9,
    RowSpan = 10,
    ColSpan = 11,
    Page = 12,
    Lines = 13,
    Overridden = 14,
    Overset = 15,
    Name = 16,
    Label = 17,
    Layer = 18,
    Locked = 19,
    Hidden = 20,
    X = 21,
    Y = 22,
    Width = 23,
    Height = 24,
    Link = 25,
    Status = 26,
    Ppi = 27,
    Parent = 28,
    Story = 29,
    Anchored = 30,
    Font = 31,
    FontStyle = 32,
    Size = 33,
    Fill = 34,
    Underline = 35,
    Strike = 36,
    Position = 37,
    Case = 38,
    Missing = 39,
    Order = 40,
    Role = 41,
    CaptionOf = 42,
    Why = 43,
}

impl Attr {
    /// The attribute of that number (the C boundary's); None for a number that is none.
    pub fn of(number: i32) -> Option<Self> {
        Some(match number {
            1 => Self::Id,
            2 => Self::Style,
            3 => Self::Reading,
            4 => Self::Rows,
            5 => Self::Columns,
            6 => Self::N,
            7 => Self::Type,
            8 => Self::Row,
            9 => Self::Column,
            10 => Self::RowSpan,
            11 => Self::ColSpan,
            12 => Self::Page,
            13 => Self::Lines,
            14 => Self::Overridden,
            15 => Self::Overset,
            16 => Self::Name,
            17 => Self::Label,
            18 => Self::Layer,
            19 => Self::Locked,
            20 => Self::Hidden,
            21 => Self::X,
            22 => Self::Y,
            23 => Self::Width,
            24 => Self::Height,
            25 => Self::Link,
            26 => Self::Status,
            27 => Self::Ppi,
            28 => Self::Parent,
            29 => Self::Story,
            30 => Self::Anchored,
            31 => Self::Font,
            32 => Self::FontStyle,
            33 => Self::Size,
            34 => Self::Fill,
            35 => Self::Underline,
            36 => Self::Strike,
            37 => Self::Position,
            38 => Self::Case,
            39 => Self::Missing,
            40 => Self::Order,
            41 => Self::Role,
            42 => Self::CaptionOf,
            43 => Self::Why,
            _ => return None,
        })
    }

    /// The attribute's name, as an expression writes it.
    pub fn name(self) -> &'static str {
        match self {
            Self::Id => "id",
            Self::Style => "style",
            Self::Reading => "reading",
            Self::Rows => "rows",
            Self::Columns => "columns",
            Self::N => "n",
            Self::Type => "type",
            Self::Row => "row",
            Self::Column => "column",
            Self::RowSpan => "rowspan",
            Self::ColSpan => "colspan",
            Self::Page => "page",
            Self::Lines => "lines",
            Self::Overridden => "overridden",
            Self::Overset => "overset",
            Self::Name => "name",
            Self::Label => "label",
            Self::Layer => "layer",
            Self::Locked => "locked",
            Self::Hidden => "hidden",
            Self::X => "x",
            Self::Y => "y",
            Self::Width => "width",
            Self::Height => "height",
            Self::Link => "link",
            Self::Status => "status",
            Self::Ppi => "ppi",
            Self::Parent => "parent",
            Self::Story => "story",
            Self::Anchored => "anchored",
            Self::Font => "font",
            Self::FontStyle => "fontstyle",
            Self::Size => "size",
            Self::Fill => "fill",
            Self::Underline => "underline",
            Self::Strike => "strike",
            Self::Position => "position",
            Self::Case => "case",
            Self::Missing => "missing",
            Self::Order => "order",
            Self::Role => "role",
            Self::CaptionOf => "caption-of",
            Self::Why => "why",
        }
    }
}

/// The document element's name, and its attribute's: the document's name.
pub const DOCUMENT: &str = "document";
pub const DOCUMENT_NAME: &str = "name";
/// The root of a set of documents read as one tree: its documents under it, a [Kind::Document] each.
pub const DOCUMENTS: &str = "documents";

/// A mistake in handing a tree over (an element closed that was not opened, an attribute after its element's content).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct TreeError {
    pub message: String,
}

impl From<kx::query::HostTreeError> for TreeError {
    fn from(e: kx::query::HostTreeError) -> Self {
        Self { message: e.message }
    }
}

/// Builds a [DocTree] from what the caller reads of a document, in document order.
pub struct Builder {
    tree: HostTreeBuilder,
    /// Where each numbered node stands; a node's number is its index here plus 1 (0 is the document node's). None: a
    /// node that stands nowhere in the text (the document's element, a row no cell starts in).
    places: Vec<Option<Place>>,
    /// The last node inside each numbered node, beside places.
    spans: Vec<Span>,
    /// The text handed over, part by part, in the order of the nodes they are of.
    parts: Vec<Part>,
    /// The numbers of the elements open, the innermost last.
    open: Vec<u64>,
    /// The index in places of the text being gathered: text handed over in parts with nothing between them is one node.
    gathering: Option<usize>,
    /// A set of documents ([Builder::new_set]): its root holds [Kind::Document] elements, and nothing else.
    set: bool,
    /// The document of the set being handed over, from 1; 0 before the first, and in a tree of one document.
    document: u32,
}

impl Builder {
    /// A tree of the document of that name: its element stands open until [Builder::finish].
    pub fn new(document_name: &str) -> Self {
        let mut made = Self { tree: HostTreeBuilder::new(0), places: Vec::new(), spans: Vec::new(), parts: Vec::new(), open: Vec::new(), gathering: None, set: false, document: 0 };
        let id = made.number(None);
        // (The names are NCNames, and the element has had no content: neither call can fail.)
        let _ = made.tree.start_element(DOCUMENT, id);
        let _ = made.tree.attribute(DOCUMENT_NAME, document_name, id);
        made
    }

    /// A tree of several documents read together: its root (documents) stands open until [Builder::finish], and holds
    /// a [Kind::Document] element for each - opened and closed by the caller, its name and its number attributes of
    /// the caller's. A place handed over inside one says which document it is in ([Place::doc]).
    pub fn new_set() -> Self {
        let mut made = Self { tree: HostTreeBuilder::new(0), places: Vec::new(), spans: Vec::new(), parts: Vec::new(), open: Vec::new(), gathering: None, set: true, document: 0 };
        let id = made.number(None);
        // (The name is an NCName: the call cannot fail.)
        let _ = made.tree.start_element(DOCUMENTS, id);
        made
    }

    fn number(&mut self, place: Option<Place>) -> u64 {
        self.places.push(place);
        self.spans.push(Span { last: self.places.len() - 1 });
        self.places.len() as u64
    }

    /// The node of that number ends: everything numbered since it is inside it.
    fn ends(&mut self, id: u64) {
        let last = self.places.len() - 1;
        if let Some(span) = usize::try_from(id).ok().and_then(|n| n.checked_sub(1)).and_then(|n| self.spans.get_mut(n)) {
            span.last = last;
        }
    }

    /// An element of that kind, standing at place (None: nowhere in the text). What the place is of is the kind's to
    /// say ([Thing::of]), whatever the caller wrote there.
    pub fn open(&mut self, kind: Kind, place: Option<Place>) -> Result<(), TreeError> {
        // (A document's element: a set's alone, under its root alone - and what is under the root of a set is one.)
        if (kind == Kind::Document) != (self.set && self.open.is_empty()) {
            return Err(TreeError { message: format!("the element '{}' does not stand there", kind.name()) });
        }
        if kind == Kind::Document {
            self.document += 1;
        }
        self.gathering = None;
        let id = self.number(place.map(|p| Place { thing: Thing::of(kind), doc: self.document, ..p }));
        self.tree.start_element(kind.name(), id)?;
        self.open.push(id);
        Ok(())
    }

    /// An attribute of the element opened last, before anything in it. An expression that selects it is answered with
    /// its element's place.
    pub fn attr(&mut self, attr: Attr, value: &str) -> Result<(), TreeError> {
        let Some(&id) = self.open.last() else {
            return Err(TreeError { message: format!("the attribute '{}' has no element", attr.name()) });
        };
        self.tree.attribute(attr.name(), value, id)?;
        Ok(())
    }

    /// Text in the element open, standing at place. Parts handed over one after another with nothing between them make
    /// one node, which stands from the first part's start to the last part's end.
    pub fn text(&mut self, text: &str, place: Place) -> Result<(), TreeError> {
        if self.open.is_empty() {
            return Err(TreeError { message: "text outside every element".to_owned() });
        }
        if text.is_empty() {
            return Ok(());
        }
        match self.gathering {
            Some(index) => {
                if let Some(Some(first)) = self.places.get_mut(index)
                    && first.story == place.story
                    && place.end > first.end
                {
                    first.end = place.end;
                }
                // (The number given is not looked at: the node keeps its first part's.)
                self.tree.text(text, 0)?;
                self.parts.push(Part::of(index, text, &place));
            }
            None => {
                let id = self.number(Some(Place { doc: self.document, ..Place::text(place.story, place.start, place.end) }));
                self.gathering = Some(self.places.len() - 1);
                self.tree.text(text, id)?;
                self.parts.push(Part::of(self.places.len() - 1, text, &place));
            }
        }
        Ok(())
    }

    /// The element opened last ends.
    pub fn close(&mut self) -> Result<(), TreeError> {
        let Some(id) = self.open.pop() else {
            return Err(TreeError { message: "an element closed that was not opened".to_owned() });
        };
        self.ends(id);
        self.gathering = None;
        self.tree.end_element()?;
        Ok(())
    }

    /// How many elements stand open (the document's own is not counted).
    pub fn depth(&self) -> usize {
        self.open.len()
    }

    /// The tree, every element closed.
    pub fn finish(mut self) -> Result<DocTree, TreeError> {
        if !self.open.is_empty() {
            return Err(TreeError { message: format!("{} element(s) not closed", self.open.len()) });
        }
        self.tree.end_element()?;
        self.ends(1);
        Ok(DocTree { tree: self.tree.finish()?, places: self.places.into(), spans: self.spans.into(), parts: self.parts.into() })
    }
}

/// A document's tree, built; cheap to clone.
#[derive(Clone)]
pub struct DocTree {
    tree: HostTree,
    places: Arc<[Option<Place>]>,
    spans: Arc<[Span]>,
    parts: Arc<[Part]>,
}

/// A numbered node's reach: the index (in the places) of the last node inside it - its own for a text node, and for
/// an element that holds nothing.
#[derive(Clone, Copy)]
struct Span {
    last: usize,
}

/// Text as it was handed over: the node it is of (its index in the places), where in the story it starts and how many
/// characters it is. A text node is one part or more - more where a character between two of them was handed over as
/// nothing, so the node's text is not one stretch of the story.
#[derive(Clone, Copy)]
struct Part {
    node: usize,
    story: u32,
    start: i32,
    characters: usize,
    /// The place it was handed over with is as long as its text: a character of the text a position of the story.
    exact: bool,
}

impl Part {
    fn of(node: usize, text: &str, place: &Place) -> Self {
        let characters = text.chars().count();
        Self { node, story: place.story, start: place.start, characters, exact: usize::try_from(place.end - place.start).ok() == Some(characters) }
    }
}

impl DocTree {
    /// How many numbered nodes it holds: elements and text nodes (an attribute has its element's number).
    pub fn node_count(&self) -> usize {
        self.places.len()
    }
}

/// What compiling or evaluating an expression raised: XPath's own code (XPST0003, FOAR0001 ...) or the processor's
/// (KXLM0001 to KXLM0005 its limits - 0002 the time limit and a cancel; KXIE0001 and KXIE0002 its own failure), and the
/// place in the expression (from 1, the column in characters; 0 for none).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Fault {
    pub code: String,
    pub message: String,
    pub line: u32,
    pub column: u32,
    /// Which expression of a pair it is in, its line that expression's own ([Expression::compile_pair]); None for an
    /// expression alone, and for a fault that is in neither.
    pub side: Option<Side>,
}

/// The two expressions of a pair ([Expression::compile_pair]).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Side {
    /// The one that selects the nodes.
    Find,
    /// The one asked of each node selected: what its text changes to.
    Change,
}

impl Fault {
    /// One line for a person: "XPST0003 (line 1, column 14): ...".
    pub fn words(&self) -> String {
        if self.line > 0 {
            format!("{} (line {}, column {}): {}", self.code, self.line, self.column, self.message)
        } else {
            format!("{}: {}", self.code, self.message)
        }
    }
}

impl From<QueryError> for Fault {
    fn from(e: QueryError) -> Self {
        Self { code: e.code, message: e.message, line: e.line, column: e.column, side: None }
    }
}

/// An XPath 3.1 expression, compiled; evaluated over as many trees as the caller likes.
#[derive(Clone)]
pub struct Expression {
    query: Query,
    pair: Option<Pair>,
}

/// How a pair's two expressions stand in the one text compiled for them: the find expression from the text's second
/// line, the change expression two lines after its last.
#[derive(Clone, Copy)]
struct Pair {
    find_lines: u32,
    change_lines: u32,
}

impl Pair {
    fn of(find: &str, change: &str) -> Self {
        Self { find_lines: lines_of(find), change_lines: lines_of(change) }
    }

    /// How many items the one text gives for each thing the find expression gave: the thing itself, "1" for an element
    /// or a text node (what a change is asked of) and "0" for anything else, its string value, and what the change
    /// expression gave of it as strings, joined (the last two empty after "0").
    const ITEMS: usize = 4;

    /// The one text, each expression on lines of its own.
    fn text(find: &str, change: &str) -> String {
        format!(
            "for $kid-node in (\n{find}\n) return ($kid-node, if ($kid-node instance of element() or $kid-node instance of text()) then ('1', string($kid-node), string-join(($kid-node ! (\n{change}\n)) ! string(.), '')) else ('0', '', ''))"
        )
    }

    /// A fault of the one text, as its own expression's: the side, and the line counted in that expression.
    fn own(self, mut fault: Fault) -> Fault {
        let find_first = 2;
        let change_first = self.find_lines + 3;
        if fault.line >= find_first && fault.line < find_first + self.find_lines {
            fault.side = Some(Side::Find);
            fault.line -= find_first - 1;
        } else if fault.line >= change_first && fault.line < change_first + self.change_lines {
            fault.side = Some(Side::Change);
            fault.line -= change_first - 1;
        }
        fault
    }
}

/// How many lines a text is (a CR LF one break).
fn lines_of(text: &str) -> u32 {
    let breaks = text.replace("\r\n", "\n").chars().filter(|c| matches!(c, '\n' | '\r')).count();
    u32::try_from(breaks).unwrap_or(u32::MAX - 1).saturating_add(1)
}

impl Expression {
    /// Compiles text on the calling thread.
    pub fn compile(text: &str) -> Result<Self, Fault> {
        Ok(Self { query: Query::compile(text, &QueryOptions::default())?, pair: None })
    }

    /// Compiles two expressions as one: find selects the nodes, and change is asked of each of them - that node its
    /// context item - for what its text changes to ([Answer::changes]: what it gave as strings, joined). A fault names
    /// the expression it is in ([Fault::side]) and the line there.
    pub fn compile_pair(find: &str, change: &str) -> Result<Self, Fault> {
        let options = QueryOptions::default();
        // (each alone first: a fault's place is then its own expression's, and neither can close the other's brackets)
        Query::compile(find, &options).map_err(|e| Fault { side: Some(Side::Find), ..e.into() })?;
        Query::compile(change, &options).map_err(|e| Fault { side: Some(Side::Change), ..e.into() })?;
        let pair = Pair::of(find, change);
        let query = Query::compile(&Pair::text(find, change), &options).map_err(|e| pair.own(e.into()))?;
        Ok(Self { query, pair: Some(pair) })
    }

    /// Starts its evaluation over tree on a thread of its own; the caller may let go of the expression and the tree.
    pub fn start(&self, tree: &DocTree, options: &RunOptions) -> Evaluation {
        Evaluation { running: self.query.start(&tree.tree, options), places: tree.places.clone(), spans: tree.spans.clone(), parts: tree.parts.clone(), pair: self.pair, outcome: None }
    }

    /// The answer, the calling thread waiting for it.
    pub fn evaluate(&self, tree: &DocTree, options: &RunOptions) -> Result<Answer, Fault> {
        let mut evaluation = self.start(tree, options);
        loop {
            if let Some(outcome) = evaluation.wait(Duration::from_secs(3600)) {
                return outcome.clone();
            }
        }
    }
}

/// How many of the values an expression gave are kept as they are ([Answer::values]); the rest are counted.
pub const VALUES_KEPT: usize = 16;

/// What an expression gave over a tree.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Answer {
    /// Where the nodes it selected stand, in the order it gave them, a place once (a place: where, and of what).
    /// A table, a row, a column and a cell come back as themselves ([Place::thing]), with the caller's number (tag).
    pub places: Vec<Place>,
    /// How many nodes it selected that stand nowhere in the text (the document, a row no cell starts in).
    pub placeless: usize,
    /// What it gave that is no node of the tree - numbers, strings, booleans ... - as strings: the first VALUES_KEPT.
    pub values: Vec<String>,
    /// ...and how many there were.
    pub value_count: usize,
    /// What each place's text changes to, a place of [Answer::places] each: a pair's change expression asked of the node
    /// ([Expression::compile_pair]). None for an expression alone, and for a place that is no text of the node's own (a
    /// table's thing, an object, an attribute's element).
    pub changes: Vec<Option<Change>>,
}

/// What a pair's change expression makes of a node's text.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Change {
    /// The text it has.
    Same,
    /// The part that differs: skip characters into the place, take characters go and text stands there (the text
    /// before and after it is left as it is). The story's own characters: one stretch of the node's own text.
    Write { skip: i32, take: i32, text: String },
    /// The part that differs is not one stretch of the node's own text: it runs over something the node holds that is
    /// no text of its own - a footnote, a table, an object - or is the text of one.
    Split,
}

/// An evaluation under way, or ended. Dropping it stops the evaluation and waits for its thread to end.
pub struct Evaluation {
    running: Running,
    places: Arc<[Option<Place>]>,
    spans: Arc<[Span]>,
    parts: Arc<[Part]>,
    pair: Option<Pair>,
    outcome: Option<Result<Answer, Fault>>,
}

impl Evaluation {
    /// The outcome, waiting at most timeout for it (Duration::ZERO: only a look); None while it runs on.
    pub fn wait(&mut self, timeout: Duration) -> Option<&Result<Answer, Fault>> {
        if self.outcome.is_none() {
            let hits = self.running.wait(timeout)?;
            self.outcome = Some(match hits {
                Ok(hits) => Ok(answer_of(&hits, &Texts { places: &self.places, spans: &self.spans, parts: &self.parts }, self.pair.is_some())),
                Err(e) => Err(match self.pair {
                    Some(pair) => pair.own(e.into()),
                    None => e.into(),
                }),
            });
        }
        self.outcome.as_ref()
    }

    /// Asks the evaluation to stop: it ends with KXLM0002 soon after.
    pub fn cancel(&self) {
        self.running.cancel();
    }
}

/// paired: the hits are a pair's - each thing the find expression gave followed by what the pair's text says of it
/// ([Pair::ITEMS]).
fn answer_of(hits: &[Hit], tree: &Texts, paired: bool) -> Answer {
    let places = tree.places;
    let mut answer = Answer::default();
    let mut seen = HashSet::new();
    for group in hits.chunks(if paired { Pair::ITEMS } else { 1 }) {
        let asked = match group {
            [Hit::Node(id), Hit::Value(asked), Hit::Value(old), Hit::Value(new)] if asked == "1" => Some((*id, old, new)),
            _ => None,
        };
        match &group[0] {
            Hit::Node(id) => {
                // (Number 0 is the document node; a number past the list would be no node of this tree.)
                let place = usize::try_from(*id).ok().and_then(|n| n.checked_sub(1)).and_then(|n| places.get(n).copied().flatten());
                match place {
                    Some(place) => {
                        if seen.insert(place) {
                            answer.places.push(place);
                            answer.changes.push(match asked {
                                Some((id, old, new)) if place.thing == Thing::Text => Some(change_of(id, &place, old, new, tree)),
                                _ => None,
                            });
                        }
                    }
                    None => answer.placeless += 1,
                }
            }
            Hit::Value(value) => {
                if answer.values.len() < VALUES_KEPT {
                    answer.values.push(value.clone());
                }
                answer.value_count += 1;
            }
        }
    }
    answer
}

/// What an evaluation knows of its tree beside the tree itself.
struct Texts<'a> {
    places: &'a [Option<Place>],
    spans: &'a [Span],
    parts: &'a [Part],
}

/// What a node's text changes to: old its string value, new what the change expression gave. The part that differs
/// (what stands between the longest head and the longest tail the two share) is looked for in the text handed over
/// inside the node, in its order: it is written where it is one stretch of the story within the node's own place.
fn change_of(id: u64, place: &Place, old: &str, new: &str, tree: &Texts) -> Change {
    if old == new {
        return Change::Same;
    }
    let (old, new): (Vec<char>, Vec<char>) = (old.chars().collect(), new.chars().collect());
    let head = old.iter().zip(&new).take_while(|(a, b)| a == b).count();
    let tail = old[head..].iter().rev().zip(new[head..].iter().rev()).take_while(|(a, b)| a == b).count();
    let (from, to) = (head, old.len() - tail);
    let text: String = new[head..new.len() - tail].iter().collect();
    // The parts of the text inside the node, each with where it starts in the string value.
    let Some(first) = usize::try_from(id).ok().and_then(|n| n.checked_sub(1)).filter(|&n| n < tree.spans.len()) else {
        return Change::Split;
    };
    let last = tree.spans[first].last;
    let inside = &tree.parts[tree.parts.partition_point(|part| part.node < first)..tree.parts.partition_point(|part| part.node <= last)];
    let mut texts = Vec::with_capacity(inside.len());
    let mut offset = 0;
    for part in inside {
        if !part.exact || part.story != place.story {
            return Change::Split;
        }
        texts.push((offset, *part));
        offset += part.characters;
    }
    // (The string value is those parts and nothing else - or this is no node to write.)
    if offset != old.len() {
        return Change::Split;
    }
    let within = |start: i32, end: i32| start >= place.start && end <= place.end;
    let index_of = |t: &(usize, Part), at: usize| t.1.start + (at - t.0) as i32;
    if from == to {
        // Put in between two characters: after the text before it - or, with none before it, where the first text
        // starts; a node with no text at all, where the node itself starts.
        let at = match (texts.iter().rev().find(|t| t.0 < from), texts.first()) {
            (Some(before), _) => index_of(before, from),
            (None, Some(first)) => first.1.start,
            (None, None) => place.start,
        };
        return if within(at, at) { Change::Write { skip: at - place.start, take: 0, text } } else { Change::Split };
    }
    // Taken out (and something put in its place): the parts it runs over stand each where the one before it ends.
    let over: Vec<&(usize, Part)> = texts.iter().filter(|t| t.0 < to && t.0 + t.1.characters > from).collect();
    let (Some(start), Some(end)) = (over.first(), over.last()) else {
        return Change::Split;
    };
    if over.windows(2).any(|two| two[0].1.start + two[0].1.characters as i32 != two[1].1.start) {
        return Change::Split;
    }
    let (start, end) = (index_of(start, from), index_of(end, to));
    if within(start, end) { Change::Write { skip: start - place.start, take: end - start, text } } else { Change::Split }
}

#[cfg(test)]
mod tests;
