//! The C entry points of the SVG reader (`include/kid/kid_svg.h`).
//!
//! The plug-in asks one thing, kid_svg_read: an SVG's text read into the tree it makes page items from. The other
//! questions (the XML alone, a colour, a transform, path data, one element's style) are what the offline tests ask - the
//! reader's parts, each held against the C++ reader this one replaced.
//!
//! An answer is flat: the tree's nodes in the order they are met going down (each says how many children it has), the
//! paths and knots they point into, and one pool of bytes every string is a span of. Nothing in it is a pointer.

use std::ffi::c_int;
use std::panic::{self, AssertUnwindSafe};

use kid_svg::{Element, Knot, Matrix, Node, Paint, Path, Rgb, Sheet, Style};

use crate::{bytes_arg, put, quiet_panics};

/// The stack a read gets, on a thread of its own: InDesign's main thread has a megabyte in all, and the deepest read there
/// is needs a quarter of one (kid-svg's tests/limits.rs measures it).
const READ_STACK: usize = 4 << 20;

/// `KidSvgSpan` of kid_svg.h: bytes of a pool.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct KidSvgSpan {
    off: usize,
    len: usize,
}

/// `KidSvgPaint` of kid_svg.h.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct KidSvgPaint {
    none: u8,
    gradient: u8,
    current: u8,
    fallback: u8,
    r: i32,
    g: i32,
    b: i32,
    reference: KidSvgSpan,
}

/// `KidSvgStyle` of kid_svg.h.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct KidSvgStyle {
    fill: KidSvgPaint,
    stroke: KidSvgPaint,
    stroke_width: f64,
    miter_limit: f64,
    opacity: f64,
    fill_opacity: f64,
    stroke_opacity: f64,
    cap: i32,
    join: i32,
    even_odd: u8,
    hidden: u8,
    display_none: u8,
    invisible: u8,
    r: i32,
    g: i32,
    b: i32,
}

/// `KidSvgNode` of kid_svg.h.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct KidSvgNode {
    group: u8,
    id: KidSvgSpan,
    style: KidSvgStyle,
    first_path: usize,
    path_count: usize,
    child_count: usize,
}

/// `KidSvgPath` of kid_svg.h.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct KidSvgPath {
    closed: u8,
    first_knot: usize,
    knot_count: usize,
}

/// `KidSvgReport` of kid_svg.h.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct KidSvgReport {
    paths: i32,
    groups: i32,
    text: i32,
    images: i32,
    other: i32,
    gradients: i32,
    effects: i32,
}

/// `KidSvgElement` of kid_svg.h.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct KidSvgElement {
    name: KidSvgSpan,
    text: KidSvgSpan,
    first_attr: usize,
    attr_count: usize,
    child_count: usize,
}

/// `KidSvgAttr` of kid_svg.h.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct KidSvgAttr {
    name: KidSvgSpan,
    value: KidSvgSpan,
}

/// What a question came to. `why` says why not on a "no"; path data answers a "no" with the paths read before the fault.
#[derive(Default)]
pub struct KidSvgAnswer {
    ok: bool,
    why: Vec<u8>,
    pool: Vec<u8>,
    nodes: Vec<KidSvgNode>,
    paths: Vec<KidSvgPath>,
    /// Six numbers a knot: the handle in (x, y), the point, the handle out.
    knots: Vec<f64>,
    elements: Vec<KidSvgElement>,
    attrs: Vec<KidSvgAttr>,
    width: f64,
    height: f64,
    report: KidSvgReport,
    paint: KidSvgPaint,
    style: KidSvgStyle,
    matrix: [f64; 6],
}

impl KidSvgAnswer {
    fn no(why: Vec<u8>) -> Self {
        KidSvgAnswer { why, ..KidSvgAnswer::default() }
    }

    fn span(&mut self, bytes: &[u8]) -> KidSvgSpan {
        let span = KidSvgSpan { off: self.pool.len(), len: bytes.len() };
        self.pool.extend_from_slice(bytes);
        span
    }

    fn paint(&mut self, p: &Paint) -> KidSvgPaint {
        KidSvgPaint {
            none: u8::from(p.none),
            gradient: u8::from(p.gradient),
            current: u8::from(p.current),
            fallback: u8::from(p.fallback),
            r: p.rgb.r,
            g: p.rgb.g,
            b: p.rgb.b,
            reference: self.span(&p.reference),
        }
    }

    fn style(&mut self, s: &Style) -> KidSvgStyle {
        KidSvgStyle {
            fill: self.paint(&s.fill),
            stroke: self.paint(&s.stroke),
            stroke_width: s.stroke_width,
            miter_limit: s.miter_limit,
            opacity: s.opacity,
            fill_opacity: s.fill_opacity,
            stroke_opacity: s.stroke_opacity,
            cap: s.cap,
            join: s.join,
            even_odd: u8::from(s.even_odd),
            hidden: u8::from(s.hidden),
            display_none: u8::from(s.display_none),
            invisible: u8::from(s.invisible),
            r: s.colour.r,
            g: s.colour.g,
            b: s.colour.b,
        }
    }

    fn add_paths(&mut self, paths: &[Path]) {
        for path in paths {
            self.paths.push(KidSvgPath { closed: u8::from(path.closed), first_knot: self.knots.len() / 6, knot_count: path.knots.len() });
            for Knot { into, at, out } in &path.knots {
                self.knots.extend_from_slice(&[into.x, into.y, at.x, at.y, out.x, out.y]);
            }
        }
    }

    /// A node, then what is in it - no deeper than the reader's own limit lets a tree be.
    fn add_node(&mut self, node: &Node) {
        let flat = KidSvgNode {
            group: u8::from(node.group),
            id: self.span(&node.id),
            style: self.style(&node.style),
            first_path: self.paths.len(),
            path_count: node.paths.len(),
            child_count: node.children.len(),
        };
        self.nodes.push(flat);
        self.add_paths(&node.paths);
        for child in &node.children {
            self.add_node(child);
        }
    }

    fn add_element(&mut self, e: &Element) {
        let flat = KidSvgElement {
            name: self.span(&e.name),
            text: self.span(&e.text),
            first_attr: self.attrs.len(),
            attr_count: e.attrs.len(),
            child_count: e.children.len(),
        };
        self.elements.push(flat);
        for (name, value) in &e.attrs {
            let attr = KidSvgAttr { name: self.span(name), value: self.span(value) };
            self.attrs.push(attr);
        }
        for child in &e.children {
            self.add_element(child);
        }
    }
}

/// Runs a question and boxes its answer for the caller; a panic in it is a "no".
fn answered(work: impl FnOnce() -> KidSvgAnswer) -> *mut KidSvgAnswer {
    quiet_panics();
    let answer = panic::catch_unwind(AssertUnwindSafe(work))
        .unwrap_or_else(|_| KidSvgAnswer::no(b"an internal error of the SVG reader stopped the work".to_vec()));
    Box::into_raw(Box::new(answer))
}

/// The answer behind a caller's pointer.
///
/// # Safety
/// answer must be null or an answer this module returned and not yet given back.
unsafe fn answer_arg<'a>(answer: *const KidSvgAnswer) -> Option<&'a KidSvgAnswer> {
    // SAFETY: by the contract above, answer is null or points to a live KidSvgAnswer.
    unsafe { answer.as_ref() }
}

/// The caller's array.
///
/// # Safety
/// items must be null or point to count readable T that stay valid and unchanged during the call.
unsafe fn array_arg<'a, T>(items: *const T, count: usize) -> &'a [T] {
    if items.is_null() || count == 0 {
        return &[];
    }
    // SAFETY: items is not null and, by the contract above, count items long.
    unsafe { std::slice::from_raw_parts(items, count) }
}

/// Hands out an array of the answer: where it begins and how many it holds.
///
/// # Safety
/// items and count must each be null or writable.
unsafe fn put_array<T>(array: &[T], items: *mut *const T, count: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        put(items, array.as_ptr());
        put(count, array.len());
    }
}

/// A span of the caller's pool; nothing, when the span does not lie in it.
fn of_pool(pool: &[u8], span: KidSvgSpan) -> &[u8] {
    span.off.checked_add(span.len).and_then(|end| pool.get(span.off..end)).unwrap_or(&[])
}

fn paint_of(pool: &[u8], p: &KidSvgPaint) -> Paint {
    Paint {
        none: p.none != 0,
        rgb: Rgb { r: p.r, g: p.g, b: p.b },
        gradient: p.gradient != 0,
        reference: of_pool(pool, p.reference).to_vec(),
        current: p.current != 0,
        fallback: p.fallback != 0,
    }
}

fn style_of(pool: &[u8], s: &KidSvgStyle) -> Style {
    Style {
        fill: paint_of(pool, &s.fill),
        stroke: paint_of(pool, &s.stroke),
        stroke_width: s.stroke_width,
        miter_limit: s.miter_limit,
        opacity: s.opacity,
        fill_opacity: s.fill_opacity,
        stroke_opacity: s.stroke_opacity,
        cap: s.cap,
        join: s.join,
        even_odd: s.even_odd != 0,
        hidden: s.hidden != 0,
        display_none: s.display_none != 0,
        invisible: s.invisible != 0,
        colour: Rgb { r: s.r, g: s.g, b: s.b },
    }
}

/// The whole of an SVG's text read into a tree, in points (`px_to_pt` points to one user unit): the nodes, the paths and
/// knots, the viewport's size and the report - or why not. The read runs on a thread of its own, for the stack.
///
/// # Safety
/// svg must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_read(svg: *const u8, size: usize, px_to_pt: f64) -> *mut KidSvgAnswer {
    // SAFETY: passed on from the caller's contract.
    let svg = unsafe { bytes_arg(svg, size) };
    answered(|| {
        let read = std::thread::scope(|scope| {
            match std::thread::Builder::new().stack_size(READ_STACK).spawn_scoped(scope, || kid_svg::read(svg, px_to_pt)) {
                Ok(thread) => thread.join().unwrap_or_else(|_| Err(b"an internal error of the SVG reader stopped the work".to_vec())),
                Err(_) => Err(b"the SVG reader could not start the thread it reads on".to_vec()),
            }
        });
        match read {
            Ok(drawing) => {
                let mut answer = KidSvgAnswer { ok: true, width: drawing.width, height: drawing.height, ..KidSvgAnswer::default() };
                let r = drawing.report;
                answer.report =
                    KidSvgReport { paths: r.paths, groups: r.groups, text: r.text, images: r.images, other: r.other, gradients: r.gradients, effects: r.effects };
                answer.add_node(&drawing.root);
                answer
            }
            Err(why) => KidSvgAnswer::no(why),
        }
    })
}

/// XML read into a tree: the elements and their attributes, or why not.
///
/// # Safety
/// text must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_xml(text: *const u8, size: usize) -> *mut KidSvgAnswer {
    // SAFETY: passed on from the caller's contract.
    let text = unsafe { bytes_arg(text, size) };
    answered(|| match kid_svg::parse_xml(text) {
        Ok(root) => {
            let mut answer = KidSvgAnswer { ok: true, ..KidSvgAnswer::default() };
            answer.add_element(&root);
            answer
        }
        Err(why) => KidSvgAnswer::no(why),
    })
}

/// A colour as CSS writes it: the paint, or a "no" without a reason.
///
/// # Safety
/// value must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_colour(value: *const u8, size: usize) -> *mut KidSvgAnswer {
    // SAFETY: passed on from the caller's contract.
    let value = unsafe { bytes_arg(value, size) };
    answered(|| match kid_svg::parse_colour(value) {
        Some(paint) => {
            let mut answer = KidSvgAnswer { ok: true, ..KidSvgAnswer::default() };
            answer.paint = answer.paint(&paint);
            answer
        }
        None => KidSvgAnswer::default(),
    })
}

/// An SVG transform list: the matrix, or why not.
///
/// # Safety
/// value must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_transform(value: *const u8, size: usize) -> *mut KidSvgAnswer {
    // SAFETY: passed on from the caller's contract.
    let value = unsafe { bytes_arg(value, size) };
    answered(|| match kid_svg::parse_transform(value) {
        Ok(Matrix { a, b, c, d, e, f }) => KidSvgAnswer { ok: true, matrix: [a, b, c, d, e, f], ..KidSvgAnswer::default() },
        Err(why) => KidSvgAnswer::no(why),
    })
}

/// SVG path data as cubic Beziers: the paths and knots - on a "no" too, what was read before the fault.
///
/// # Safety
/// d must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_path_data(d: *const u8, size: usize) -> *mut KidSvgAnswer {
    // SAFETY: passed on from the caller's contract.
    let d = unsafe { bytes_arg(d, size) };
    answered(|| {
        let mut paths = Vec::new();
        let mut answer = match kid_svg::path_data(d, &mut paths) {
            Ok(()) => KidSvgAnswer { ok: true, ..KidSvgAnswer::default() },
            Err(why) => KidSvgAnswer::no(why),
        };
        answer.add_paths(&paths);
        answer
    })
}

/// The style an element is drawn with: its name and attributes, its parent's style and the style sheets' texts - every
/// string of them a span of `pool` - worked out into a style.
///
/// # Safety
/// pool must be null or point to pool_size readable bytes; attrs to attr_count KidSvgAttr; parent to one KidSvgStyle, or
/// be null (SVG's initial values); css to css_count KidSvgSpan.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_resolve(
    pool: *const u8,
    pool_size: usize,
    name_off: usize,
    name_len: usize,
    attrs: *const KidSvgAttr,
    attr_count: usize,
    parent: *const KidSvgStyle,
    css: *const KidSvgSpan,
    css_count: usize,
) -> *mut KidSvgAnswer {
    // SAFETY: passed on from the caller's contract.
    let (pool, attrs, parent, css) = unsafe { (bytes_arg(pool, pool_size), array_arg(attrs, attr_count), parent.as_ref(), array_arg(css, css_count)) };
    answered(|| {
        let mut element = Element { name: of_pool(pool, KidSvgSpan { off: name_off, len: name_len }).to_vec(), ..Element::default() };
        for attr in attrs {
            element.attrs.insert(of_pool(pool, attr.name).to_vec(), of_pool(pool, attr.value).to_vec());
        }
        let parent = parent.map_or_else(Style::default, |style| style_of(pool, style));
        let mut sheet = Sheet::new();
        for text in css {
            sheet.add(of_pool(pool, *text));
        }
        let mut answer = KidSvgAnswer { ok: true, ..KidSvgAnswer::default() };
        answer.style = answer.style(&kid_svg::resolve(&element, &parent, &sheet));
        answer
    })
}

/// Whether the answer is a "yes".
///
/// # Safety
/// answer must be null or an answer this module returned and not yet given back.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_ok(answer: *const KidSvgAnswer) -> c_int {
    // SAFETY: passed on from the caller's contract.
    c_int::from(unsafe { answer_arg(answer) }.is_some_and(|a| a.ok))
}

/// The reason of a "no": len bytes, not terminated, and not text that must be UTF-8 (a name is given as it stood).
///
/// # Safety
/// answer as for kid_svg_ok; text and len must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_why(answer: *const KidSvgAnswer, text: *mut *const u8, len: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put_array(answer_arg(answer).map_or(&[], |a| a.why.as_slice()), text, len) };
}

/// The pool every span of the answer lies in.
///
/// # Safety
/// answer as for kid_svg_ok; bytes and len must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_pool(answer: *const KidSvgAnswer, bytes: *mut *const u8, len: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put_array(answer_arg(answer).map_or(&[], |a| a.pool.as_slice()), bytes, len) };
}

/// The tree's nodes, each before what is in it.
///
/// # Safety
/// answer as for kid_svg_ok; nodes and count must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_nodes(answer: *const KidSvgAnswer, nodes: *mut *const KidSvgNode, count: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put_array(answer_arg(answer).map_or(&[], |a| a.nodes.as_slice()), nodes, count) };
}

/// The paths the nodes (or path data) point into.
///
/// # Safety
/// answer as for kid_svg_ok; paths and count must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_paths(answer: *const KidSvgAnswer, paths: *mut *const KidSvgPath, count: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put_array(answer_arg(answer).map_or(&[], |a| a.paths.as_slice()), paths, count) };
}

/// The knots the paths point into: six numbers each - the handle in (x, y), the point, the handle out. `count` is in
/// knots.
///
/// # Safety
/// answer as for kid_svg_ok; numbers and count must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_knots(answer: *const KidSvgAnswer, numbers: *mut *const f64, count: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        let knots: &[f64] = answer_arg(answer).map_or(&[], |a| a.knots.as_slice());
        put(numbers, knots.as_ptr());
        put(count, knots.len() / 6);
    }
}

/// The XML's elements, each before what is in it.
///
/// # Safety
/// answer as for kid_svg_ok; elements and count must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_elements(answer: *const KidSvgAnswer, elements: *mut *const KidSvgElement, count: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put_array(answer_arg(answer).map_or(&[], |a| a.elements.as_slice()), elements, count) };
}

/// The attributes the elements point into.
///
/// # Safety
/// answer as for kid_svg_ok; attrs and count must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_attrs(answer: *const KidSvgAnswer, attrs: *mut *const KidSvgAttr, count: *mut usize) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put_array(answer_arg(answer).map_or(&[], |a| a.attrs.as_slice()), attrs, count) };
}

/// The viewport of a read, in points.
///
/// # Safety
/// answer as for kid_svg_ok; width and height must each be null or writable.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_size(answer: *const KidSvgAnswer, width: *mut f64, height: *mut f64) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        let answer = answer_arg(answer);
        put(width, answer.map_or(0.0, |a| a.width));
        put(height, answer.map_or(0.0, |a| a.height));
    }
}

/// What a read drew and what it did not.
///
/// # Safety
/// answer as for kid_svg_ok; out must be null or point to a writable KidSvgReport.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_report(answer: *const KidSvgAnswer, out: *mut KidSvgReport) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put(out, answer_arg(answer).map(|a| a.report).unwrap_or_default()) };
}

/// The paint a colour came to.
///
/// # Safety
/// answer as for kid_svg_ok; out must be null or point to a writable KidSvgPaint.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_paint(answer: *const KidSvgAnswer, out: *mut KidSvgPaint) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put(out, answer_arg(answer).map(|a| a.paint).unwrap_or_default()) };
}

/// The style an element came to.
///
/// # Safety
/// answer as for kid_svg_ok; out must be null or point to a writable KidSvgStyle.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_style(answer: *const KidSvgAnswer, out: *mut KidSvgStyle) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put(out, answer_arg(answer).map(|a| a.style).unwrap_or_default()) };
}

/// The matrix a transform list came to: a b c d e f.
///
/// # Safety
/// answer as for kid_svg_ok; out must be null or point to six writable numbers.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_matrix(answer: *const KidSvgAnswer, out: *mut [f64; 6]) {
    // SAFETY: passed on from the caller's contract.
    unsafe { put(out, answer_arg(answer).map_or([1.0, 0.0, 0.0, 1.0, 0.0, 0.0], |a| a.matrix)) };
}

/// Gives an answer back (null is fine).
///
/// # Safety
/// answer must be null or an answer this module returned and not yet given back.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_svg_free(answer: *mut KidSvgAnswer) {
    if !answer.is_null() {
        // SAFETY: by the contract above, answer came from Box::into_raw in `answered` and is given back once.
        drop(unsafe { Box::from_raw(answer) });
    }
}
