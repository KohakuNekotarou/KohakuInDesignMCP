//! The whole of an SVG read into a tree of groups and shapes, in points.

use std::collections::BTreeMap;

use crate::colour::{Paint, Rgb, parse_colour};
use crate::css::{Sheet, declarations};
use crate::lex::{find, find_seq, join, larger, lower, number, smaller, trim};
use crate::matrix::{Matrix, parse_transform};
use crate::path::{Knot, Path, PathStop, Pt, QUARTER, knot_at, path_data_within};
use crate::style::{Style, resolve, user_units};
use crate::xml::{Element, parse_xml};
use crate::{MAX_BYTES, MAX_COORD, MAX_DEPTH, MAX_KNOTS, MAX_RULE_CHECKS, MAX_RULES, MAX_STEPS};

/// One thing to draw: a group (children) or a shape (paths and the style it is drawn with).
#[derive(Clone, Debug, Default, PartialEq)]
pub struct Node {
    pub group: bool,
    pub id: Vec<u8>,
    /// A shape's: fill and stroke resolved (a gradient as its first stop's colour), stroke_width in points (the
    /// transforms' scale in it); a group's: its opacity.
    pub style: Style,
    /// A shape's, in points, y down, from the viewport's top-left.
    pub paths: Vec<Path>,
    /// A group's, back to front.
    pub children: Vec<Node>,
}

/// What a read drew and what it did not.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Report {
    /// Shapes drawn.
    pub paths: i32,
    /// Groups of two or more (the outermost counted when it is one).
    pub groups: i32,
    /// Not drawn: text elements.
    pub text: i32,
    /// Not drawn: image elements.
    pub images: i32,
    /// Not drawn: foreignObject, and elements whose transform would not read.
    pub other: i32,
    /// Fills and strokes of a gradient, drawn flat in the gradient's first colour.
    pub gradients: i32,
    /// Shapes with clip-path, mask, filter or a marker - drawn without it.
    pub effects: i32,
}

/// An SVG read: the tree, the viewport in points, and what was and was not drawn.
#[derive(Clone, Debug, Default, PartialEq)]
pub struct Drawing {
    pub root: Node,
    pub width: f64,
    pub height: f64,
    pub report: Report,
}

fn local_name(name: &[u8]) -> &[u8] {
    match find(name, b':', 0) {
        Some(colon) => &name[colon + 1..],
        None => name,
    }
}

fn attr_of<'e>(e: &'e Element, name: &[u8]) -> &'e [u8] {
    e.attrs.get(name).map_or(&[], Vec::as_slice)
}

/// A length attribute in user units; `fallback` when it is missing or not a length (a percent).
fn length_of(e: &Element, name: &[u8], fallback: f64) -> f64 {
    let s = attr_of(e, name);
    if s.is_empty() { fallback } else { user_units(s).unwrap_or(fallback) }
}

/// The numbers of a list ("0,0 10,0" or "0 0 10 0"), as far as numbers stand there - at most `most`: None when more do.
fn numbers_of(s: &[u8], most: usize) -> Option<Vec<f64>> {
    let mut out = Vec::new();
    let mut p = 0;
    while let Some(v) = number(s, &mut p) {
        if out.len() == most {
            return None;
        }
        out.push(v);
    }
    Some(out)
}

/// The four numbers of an svg element's viewBox, when it has four and a size.
fn view_box(svg: &Element) -> Option<[f64; 4]> {
    let numbers = numbers_of(attr_of(svg, b"viewBox"), 4)?;
    let b: [f64; 4] = numbers.try_into().ok()?;
    (b[2] > 0.0 && b[3] > 0.0).then_some(b)
}

/// Whether InDesign can hold a point's coordinate (in points): a number, no farther than MAX_COORD from the corner.
fn holdable(v: f64) -> bool {
    v.is_finite() && v.abs() <= MAX_COORD
}

fn transformed(paths: &mut [Path], m: &Matrix) {
    let through = |p: &mut Pt| (p.x, p.y) = m.apply(p.x, p.y);
    for path in paths {
        for knot in &mut path.knots {
            through(&mut knot.into);
            through(&mut knot.at);
            through(&mut knot.out);
        }
    }
}

/// A path of straight sides through `xy` (pairs).
fn polygon(xy: &[f64], closed: bool) -> Path {
    Path { knots: xy.as_chunks::<2>().0.iter().map(|pair| knot_at(pair[0], pair[1])).collect(), closed }
}

/// An ellipse as SVG's own path draws it: from (cx + rx, cy), downward first (y down), four quarters.
fn ellipse(cx: f64, cy: f64, rx: f64, ry: f64) -> Path {
    let knot = |at: (f64, f64), into: (f64, f64), out: (f64, f64)| Knot { into: Pt::new(into.0, into.1), at: Pt::new(at.0, at.1), out: Pt::new(out.0, out.1) };
    Path {
        closed: true,
        knots: vec![
            knot((cx + rx, cy), (cx + rx, cy - QUARTER * ry), (cx + rx, cy + QUARTER * ry)),
            knot((cx, cy + ry), (cx + QUARTER * rx, cy + ry), (cx - QUARTER * rx, cy + ry)),
            knot((cx - rx, cy), (cx - rx, cy + QUARTER * ry), (cx - rx, cy - QUARTER * ry)),
            knot((cx, cy - ry), (cx - QUARTER * rx, cy - ry), (cx + QUARTER * rx, cy - ry)),
        ],
    }
}

/// A rectangle, its corners rounded by rx and ry (each at most half a side): four knots, or eight - from (x + rx, y),
/// clockwise.
fn rect(x: f64, y: f64, w: f64, h: f64, rx: f64, ry: f64) -> Path {
    if rx <= 0.0 || ry <= 0.0 {
        return polygon(&[x, y, x + w, y, x + w, y + h, x, y + h], true);
    }
    let rx = smaller(rx, w / 2.0);
    let ry = smaller(ry, h / 2.0);
    let knot = |ax: f64, ay: f64, inx: f64, iny: f64, outx: f64, outy: f64| Knot { into: Pt::new(inx, iny), at: Pt::new(ax, ay), out: Pt::new(outx, outy) };
    let (kx, ky) = (QUARTER * rx, QUARTER * ry);
    Path {
        closed: true,
        knots: vec![
            knot(x + rx, y, x + rx - kx, y, x + rx, y),
            knot(x + w - rx, y, x + w - rx, y, x + w - rx + kx, y),
            knot(x + w, y + ry, x + w, y + ry - ky, x + w, y + ry),
            knot(x + w, y + h - ry, x + w, y + h - ry, x + w, y + h - ry + ky),
            knot(x + w - rx, y + h, x + w - rx + kx, y + h, x + w - rx, y + h),
            knot(x + rx, y + h, x + rx, y + h, x + rx - kx, y + h),
            knot(x, y + h - ry, x, y + h - ry + ky, x, y + h - ry),
            knot(x, y + ry, x, y + ry, x, y + ry - ky),
        ],
    }
}

/// The map an svg element's viewBox and preserveAspectRatio make from its user units into its viewport of w x h px.
fn view_box_map(svg: &Element, w: f64, h: f64) -> Matrix {
    let Some(b) = view_box(svg) else {
        return Matrix::default();
    };
    if w <= 0.0 || h <= 0.0 {
        return Matrix::default();
    }
    let par = lower(trim(attr_of(svg, b"preserveAspectRatio")));
    if par.starts_with(b"none") {
        return Matrix::new(w / b[2], 0.0, 0.0, h / b[3], -b[0] * w / b[2], -b[1] * h / b[3]);
    }
    let says = |word: &[u8]| find_seq(&par, word, 0).is_some();
    let slice = says(b"slice");
    let (sx, sy) = (w / b[2], h / b[3]);
    let s = if slice { larger(sx, sy) } else { smaller(sx, sy) };
    let (mut ax, mut ay) = (0.5, 0.5); // xMidYMid, the default
    if says(b"xmin") {
        ax = 0.0;
    } else if says(b"xmax") {
        ax = 1.0;
    }
    if says(b"ymin") {
        ay = 0.0;
    } else if says(b"ymax") {
        ay = 1.0;
    }
    Matrix::new(s, 0.0, 0.0, s, -b[0] * s + ax * (w - b[2] * s), -b[1] * s + ay * (h - b[3] * s))
}

/// An svg element's viewport in px: width and height, the missing one from the viewBox's proportions, both from the
/// viewBox when neither is given; 0 when nothing says.
fn viewport_size(svg: &Element) -> (f64, f64) {
    let b = view_box(svg);
    let mut w = length_of(svg, b"width", -1.0);
    let mut h = length_of(svg, b"height", -1.0);
    if w < 0.0 && h < 0.0 {
        w = b.map_or(0.0, |b| b[2]);
        h = b.map_or(0.0, |b| b[3]);
    } else if w < 0.0 {
        w = b.map_or(0.0, |b| h * b[2] / b[3]);
    } else if h < 0.0 {
        h = b.map_or(0.0, |b| w * b[3] / b[2]);
    }
    (w, h)
}

/// A read that goes past what a read may take, in words.
fn too_much(what: String) -> Vec<u8> {
    what.into_bytes()
}

struct Reader<'a> {
    ids: BTreeMap<&'a [u8], &'a Element>,
    sheet: Sheet,
    report: Report,
    /// The elements being drawn through use, to end a loop.
    uses: Vec<&'a Element>,
    /// How many elements were walked - an element drawn through use once for each use.
    steps: u64,
    /// How many times a rule of the sheet was held against an element.
    rule_checks: u64,
    /// How many more points may be drawn.
    knots_left: usize,
    /// How many more bytes of ids and paint references the drawing may copy into its nodes (MAX_COPIED).
    copied_left: usize,
}

/// The bytes of ids and paint references the nodes may hold in all: each element drawn through use copies its own, and a
/// long id under use elements that multiply one another would otherwise copy it hundreds of thousands of times (a 17 KB
/// file wanted 6 GB) - empty groups draw no points, so MAX_KNOTS does not hold them.
const MAX_COPIED: usize = 4 * MAX_BYTES;

impl<'a> Reader<'a> {
    fn index(&mut self, e: &'a Element) {
        let id = attr_of(e, b"id");
        if !id.is_empty() {
            self.ids.entry(id).or_insert(e);
        }
        if local_name(&e.name) == b"style" {
            self.sheet.add(&e.text);
        }
        for child in &e.children {
            self.index(child);
        }
    }

    /// The style of an element that is walked, the work of it counted.
    fn style_of(&mut self, e: &Element, parent: &Style) -> Result<Style, Vec<u8>> {
        self.rule_checks += 2 * self.sheet.len() as u64;
        if self.rule_checks > MAX_RULE_CHECKS {
            return Err(too_much(format!(
                "the SVG's style sheets are too large for the elements they are held against (more than {MAX_RULE_CHECKS} comparisons)"
            )));
        }
        Ok(resolve(e, parent, &self.sheet))
    }

    /// A gradient's first stop's colour (following its href to another gradient for its stops); None when `reference`
    /// names none.
    fn first_stop(&self, reference: &[u8], colour: Rgb, depth: i32) -> Option<Rgb> {
        let g = *self.ids.get(reference)?;
        if depth > 8 {
            return None;
        }
        let kind = local_name(&g.name);
        if kind != b"linearGradient" && kind != b"radialGradient" {
            return None;
        }
        // The first stop says, whatever it says.
        if let Some(stop) = g.children.iter().find(|child| local_name(&child.name) == b"stop") {
            let mut value = attr_of(stop, b"stop-color").to_vec();
            for d in declarations(attr_of(stop, b"style")) {
                if d.name == b"stop-color" {
                    value = d.value;
                }
            }
            if value.is_empty() {
                value = b"black".to_vec(); // stop-color's initial value
            }
            let p = parse_colour(&value).filter(|p| !p.gradient)?;
            return Some(if p.current {
                colour
            } else if p.none {
                Rgb::default()
            } else {
                p.rgb
            });
        }
        let mut href = attr_of(g, b"href");
        if href.is_empty() {
            href = attr_of(g, b"xlink:href");
        }
        if href.len() > 1 && href[0] == b'#' { self.first_stop(&href[1..], colour, depth + 1) } else { None }
    }

    /// A paint naming a paint server, worked out: a gradient its first stop's colour (counted), else the fallback, else
    /// none.
    fn flat(&mut self, paint: &mut Paint, colour: Rgb) {
        if !paint.gradient {
            return;
        }
        if let Some(rgb) = self.first_stop(&paint.reference, colour, 0) {
            paint.rgb = rgb;
            paint.none = false;
            self.report.gradients += 1;
        } else if paint.fallback {
            paint.gradient = false;
        } else {
            *paint = Paint::default();
        }
    }

    fn has_effect(e: &Element) -> bool {
        const EFFECTS: [&[u8]; 7] = [b"clip-path", b"mask", b"filter", b"marker-start", b"marker-mid", b"marker-end", b"marker"];
        for name in EFFECTS {
            let v = lower(trim(attr_of(e, name)));
            if !v.is_empty() && v != b"none" {
                return true;
            }
        }
        declarations(attr_of(e, b"style")).iter().any(|d| EFFECTS.contains(&d.name.as_slice()) && lower(&d.value) != b"none")
    }

    /// The paths of a shape element; None for an element of another vocabulary (an editor's own data): nothing to draw.
    #[inline(never)]
    fn shape_paths(&mut self, e: &Element, kind: &[u8]) -> Result<Option<Vec<Path>>, Vec<u8>> {
        let too_many = || too_much(format!("the SVG draws more than {MAX_KNOTS} points"));
        let mut paths = Vec::new();
        match kind {
            b"path" => {
                // What was read before a fault is drawn, as a browser draws it.
                if let Err(PathStop::TooMany) = path_data_within(attr_of(e, b"d"), &mut paths, &mut self.knots_left) {
                    return Err(too_many());
                }
            }
            b"rect" => {
                let (w, h) = (length_of(e, b"width", 0.0), length_of(e, b"height", 0.0));
                let (mut rx, mut ry) = (length_of(e, b"rx", -1.0), length_of(e, b"ry", -1.0));
                if rx < 0.0 {
                    rx = ry;
                }
                if ry < 0.0 {
                    ry = rx;
                }
                if w > 0.0 && h > 0.0 {
                    paths.push(rect(length_of(e, b"x", 0.0), length_of(e, b"y", 0.0), w, h, larger(0.0, rx), larger(0.0, ry)));
                }
            }
            b"circle" => {
                let r = length_of(e, b"r", 0.0);
                if r > 0.0 {
                    paths.push(ellipse(length_of(e, b"cx", 0.0), length_of(e, b"cy", 0.0), r, r));
                }
            }
            b"ellipse" => {
                let (rx, ry) = (length_of(e, b"rx", 0.0), length_of(e, b"ry", 0.0));
                if rx > 0.0 && ry > 0.0 {
                    paths.push(ellipse(length_of(e, b"cx", 0.0), length_of(e, b"cy", 0.0), rx, ry));
                }
            }
            b"line" => {
                paths.push(polygon(&[length_of(e, b"x1", 0.0), length_of(e, b"y1", 0.0), length_of(e, b"x2", 0.0), length_of(e, b"y2", 0.0)], false));
            }
            b"polyline" | b"polygon" => {
                // Two numbers a point: more numbers than the points left to draw are not gathered.
                let most = self.knots_left.saturating_mul(2).saturating_add(1);
                let xy = numbers_of(attr_of(e, b"points"), most).ok_or_else(too_many)?;
                let path = polygon(&xy, kind == b"polygon");
                if path.knots.len() >= 2 {
                    paths.push(path);
                }
            }
            _ => return Ok(None),
        }
        // The shapes made here (a path's points are counted as they are read).
        if kind != b"path" {
            let made: usize = paths.iter().map(|path| path.knots.len()).sum();
            self.knots_left = self.knots_left.checked_sub(made).ok_or_else(too_many)?;
        }
        Ok(Some(paths))
    }

    /// Charges a node's id and paint references against what the drawing may copy.
    fn copying(&mut self, id: &[u8], style: &Style) -> Result<(), Vec<u8>> {
        let bytes = id.len() + style.fill.reference.len() + style.stroke.reference.len();
        self.copied_left = self
            .copied_left
            .checked_sub(bytes)
            .ok_or_else(|| too_much(format!("the SVG copies more than {MAX_COPIED} bytes of ids and references (its use elements multiply them)")))?;
        Ok(())
    }

    /// `e` and what is in it, drawn through `parent_matrix` (its own transform not yet in it), into `out`. `depth` - how
    /// many walks this one stands inside, the walks through use counted.
    fn walk(&mut self, e: &'a Element, parent_matrix: &Matrix, parent_style: &Style, out: &mut Vec<Node>, depth: usize) -> Result<(), Vec<u8>> {
        if depth > MAX_DEPTH {
            return Err(too_much(format!("the SVG draws its elements more than {MAX_DEPTH} deep (its use elements one inside another)")));
        }
        self.steps += 1;
        if self.steps > MAX_STEPS {
            return Err(too_much(format!("the SVG takes more than {MAX_STEPS} steps to draw (its use elements multiply one another)")));
        }
        let kind = local_name(&e.name);
        if matches!(
            kind,
            b"defs"
                | b"title"
                | b"desc"
                | b"metadata"
                | b"style"
                | b"script"
                | b"linearGradient"
                | b"radialGradient"
                | b"stop"
                | b"clipPath"
                | b"mask"
                | b"filter"
                | b"marker"
                | b"pattern"
                | b"symbol"
        ) {
            return Ok(()); // not drawn where they stand (a symbol only through use - use_of)
        }
        let style = self.style_of(e, parent_style)?;
        if style.display_none {
            return Ok(());
        }
        let mut m = *parent_matrix;
        let transform = attr_of(e, b"transform");
        if !transform.is_empty() {
            match parse_transform(transform) {
                Ok(own) => m = own.then(parent_matrix),
                Err(_) => {
                    self.report.other += 1; // a transform that does not read: the element is not drawn (as a browser does)
                    return Ok(());
                }
            }
        }
        match kind {
            b"text" => {
                self.report.text += 1;
                return Ok(());
            }
            b"image" => {
                self.report.images += 1;
                return Ok(());
            }
            b"foreignObject" => {
                self.report.other += 1;
                return Ok(());
            }
            b"g" | b"a" | b"switch" | b"svg" => {
                let mut inner = m;
                if kind == b"svg" {
                    // A viewport of its own: x, y, and its viewBox into width x height.
                    let (w, h) = viewport_size(e);
                    inner = view_box_map(e, w, h).then(&Matrix::new(1.0, 0.0, 0.0, 1.0, length_of(e, b"x", 0.0), length_of(e, b"y", 0.0))).then(&m);
                }
                let mut children = Vec::new();
                for child in &e.children {
                    self.walk(child, &inner, &style, &mut children, depth + 1)?;
                }
                self.copying(attr_of(e, b"id"), &style)?;
                out.push(Node { group: true, id: attr_of(e, b"id").to_vec(), style, paths: Vec::new(), children });
                return Ok(());
            }
            b"use" => return self.use_of(e, &m, &style, out, depth),
            _ => {}
        }

        let Some(mut paths) = self.shape_paths(e, kind)? else {
            return Ok(());
        };
        if paths.is_empty() || style.hidden {
            return Ok(());
        }
        let colour = style.colour;
        let stroke_width = style.stroke_width * m.scale();
        let mut shape_style = style;
        self.flat(&mut shape_style.fill, colour);
        self.flat(&mut shape_style.stroke, colour);
        shape_style.stroke_width = stroke_width;
        transformed(&mut paths, &m);
        if !paths.iter().flat_map(|path| &path.knots).all(|k| [k.into, k.at, k.out].iter().all(|p| holdable(p.x) && holdable(p.y))) {
            return Err(join(&[
                b"the SVG draws a point InDesign cannot hold - past any number, or farther than ",
                format!("{MAX_COORD:e}").as_bytes(),
                b" points from its corner: in <",
                kind,
                b">",
            ]));
        }
        // The width is given to InDesign as the stroke weight of a stroked shape, as it comes (measured 2026-12-10: 1e300 and
        // Infinity both became the item's weight): held to what a point may be.
        if !shape_style.stroke.none && !holdable(shape_style.stroke_width) {
            return Err(join(&[
                b"the SVG strokes a shape wider than InDesign can hold - past any number, or wider than ",
                format!("{MAX_COORD:e}").as_bytes(),
                b" points: in <",
                kind,
                b">",
            ]));
        }
        if Self::has_effect(e) {
            self.report.effects += 1;
        }
        self.copying(attr_of(e, b"id"), &shape_style)?;
        out.push(Node { group: false, id: attr_of(e, b"id").to_vec(), style: shape_style, paths, children: Vec::new() });
        Ok(())
    }

    /// A use element: the element it names, drawn after the use's own transform (in `m`) and its x, y - an element already
    /// being drawn through use (a loop) is not drawn again.
    fn use_of(&mut self, usage: &'a Element, m: &Matrix, style: &Style, out: &mut Vec<Node>, depth: usize) -> Result<(), Vec<u8>> {
        let mut href = attr_of(usage, b"href");
        if href.is_empty() {
            href = attr_of(usage, b"xlink:href");
        }
        if href.len() < 2 || href[0] != b'#' {
            return Ok(());
        }
        let Some(&target) = self.ids.get(&href[1..]) else {
            return Ok(());
        };
        if self.uses.len() > 32 || self.uses.iter().any(|&used| std::ptr::eq(used, target)) {
            return Ok(());
        }
        let placed = Matrix::new(1.0, 0.0, 0.0, 1.0, length_of(usage, b"x", 0.0), length_of(usage, b"y", 0.0)).then(m);
        self.uses.push(target);
        let drawn = if local_name(&target.name) == b"symbol" {
            self.symbol_of(target, &placed, style, out, depth)
        } else {
            self.walk(target, &placed, style, out, depth + 1)
        };
        self.uses.pop();
        drawn
    }

    /// A symbol drawn through use: a group of what it holds.
    fn symbol_of(&mut self, target: &'a Element, placed: &Matrix, style: &Style, out: &mut Vec<Node>, depth: usize) -> Result<(), Vec<u8>> {
        let group_style = self.style_of(target, style)?;
        let mut children = Vec::new();
        for child in &target.children {
            self.walk(child, placed, &group_style, &mut children, depth + 1)?;
        }
        self.copying(&[], &group_style)?;
        out.push(Node { group: true, id: Vec::new(), style: group_style, paths: Vec::new(), children });
        Ok(())
    }
}

/// Empty groups left out; a group of one (not the outermost) replaced by its child, the two opacities multiplied.
fn collapse(node: &mut Node, outermost: bool) {
    if !node.group {
        return;
    }
    let mut kept = Vec::new();
    for mut child in std::mem::take(&mut node.children) {
        collapse(&mut child, false);
        if child.group && child.children.is_empty() {
            continue;
        }
        kept.push(child);
    }
    node.children = kept;
    if !outermost && node.children.len() == 1
        && let Some(mut only) = node.children.pop() {
            only.style.opacity *= node.style.opacity;
            *node = only;
        }
}

fn count(node: &Node, report: &mut Report) {
    if !node.group {
        report.paths += 1;
        return;
    }
    if node.children.len() >= 2 {
        report.groups += 1;
    }
    for child in &node.children {
        count(child, report);
    }
}

fn extent(node: &Node, right: &mut f64, bottom: &mut f64) {
    for path in &node.paths {
        for knot in &path.knots {
            *right = larger(*right, larger(knot.at.x, larger(knot.into.x, knot.out.x)));
            *bottom = larger(*bottom, larger(knot.at.y, larger(knot.into.y, knot.out.y)));
        }
    }
    for child in &node.children {
        extent(child, right, bottom);
    }
}

/// The whole of an SVG's text read into a tree, in points: `px_to_pt` points to one user unit (InDesign places one as a
/// point; a length with a unit is its real size - user_units).
///
/// The root is a group - its children what the svg element holds, a group of one replaced by its child (their opacities
/// multiplied), empty groups left out. The width and height are the viewport in points (from width, height and viewBox;
/// without them, the drawing's own extent).
///
/// The reason when the text is no SVG (not XML, or its root not an svg element), and when it is more than a read takes:
/// larger than MAX_BYTES, nested deeper than MAX_DEPTH, or drawing - its use elements multiplied out - more than MAX_STEPS
/// elements or MAX_KNOTS points.
///
/// It calls itself once for each level of nesting: with MAX_DEPTH levels it needs about a third of a megabyte of stack
/// (tests/limits.rs measures it), and the plug-in gives it a thread of its own.
pub fn read(svg: &[u8], px_to_pt: f64) -> Result<Drawing, Vec<u8>> {
    if svg.len() > MAX_BYTES {
        return Err(too_much(format!("the SVG is larger than {} MB", MAX_BYTES >> 20)));
    }
    let doc = parse_xml(svg)?;
    if local_name(&doc.name) != b"svg" {
        return Err(join(&[b"the root element is <", &doc.name, b">, not <svg>"]));
    }
    let px_to_pt = if px_to_pt > 0.0 { px_to_pt } else { 1.0 };
    let mut reader =
        Reader { ids: BTreeMap::new(), sheet: Sheet::new(), report: Report::default(), uses: Vec::new(), steps: 0, rule_checks: 0, knots_left: MAX_KNOTS, copied_left: MAX_COPIED };
    reader.index(&doc);
    if reader.sheet.is_full() {
        return Err(too_much(format!("the SVG's style sheets hold more than {MAX_RULES} rules")));
    }
    let (w, h) = viewport_size(&doc);
    let to_points = view_box_map(&doc, w, h).then(&Matrix::new(px_to_pt, 0.0, 0.0, px_to_pt, 0.0, 0.0));
    let style = reader.style_of(&doc, &Style::default())?;
    let mut children = Vec::new();
    if !style.display_none {
        for child in &doc.children {
            reader.walk(child, &to_points, &style, &mut children, 2)?;
        }
    }
    let mut root = Node { group: true, id: attr_of(&doc, b"id").to_vec(), style, paths: Vec::new(), children };
    collapse(&mut root, true);
    let mut report = reader.report;
    count(&root, &mut report);
    let (mut width, mut height) = (0.0, 0.0);
    if w > 0.0 && h > 0.0 {
        width = w * px_to_pt;
        height = h * px_to_pt;
    } else {
        extent(&root, &mut width, &mut height);
    }
    Ok(Drawing { root, width, height, report })
}
