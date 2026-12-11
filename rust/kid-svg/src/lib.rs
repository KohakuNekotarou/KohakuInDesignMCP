//! An SVG's text read into shapes InDesign can hold: the arithmetic behind page.kesPlaceSVG and svg.kesConvertToPaths.
//! InDesign places an SVG as a picture and has no way to make it paths.
//!
//! What is here: a small XML reader, a small CSS reader (element, .class, #id and their compounds, lists; specificity,
//! order and !important), colours, transforms, the style a shape takes, path data as cubic Beziers, and the whole read -
//! use, symbols, nested viewports, the report of what was not drawn. What it does not draw is counted, never dropped
//! quietly.
//!
//! It is the C++ reader the plug-in had until 2026-11-24, moved line for line: the same answers and the same words for
//! the same SVG. Four things differ, each where the C++ would have overrun its stack or its memory:
//!   - elements nested deeper than MAX_DEPTH are refused (and so is a drawing that goes that deep through use elements);
//!   - an SVG that is too much is refused, in words - MAX_BYTES, MAX_ELEMENTS, MAX_RULES, MAX_KNOTS, MAX_STEPS,
//!     MAX_RULE_CHECKS;
//!   - url(...) url(...) ... is read without one call inside another, and a list of selectors shares its declarations;
//!   - an '&' looks for its ';' twelve bytes on and no further (it never took one beyond).
//!
//! An SVG is read as bytes, whatever they are: nothing here needs them to be UTF-8, and a reason comes back as bytes too.
//! No unsafe code, no other crate.

#![forbid(unsafe_code)]

mod colour;
mod css;
mod lex;
mod matrix;
mod named;
mod path;
mod read;
mod style;
mod xml;

pub use colour::{Paint, Rgb, parse_colour};
pub use css::Sheet;
pub use matrix::{Matrix, parse_transform};
pub use path::{Knot, Path, Pt, path_data};
pub use read::{Drawing, Node, Report, read};
pub use style::{Style, resolve};
pub use xml::{Element, parse_xml};

/// The largest SVG that is read, in bytes.
pub const MAX_BYTES: usize = 64 << 20;
/// How deep elements may stand one inside another - libxml2's own limit - and how deep a drawing may go through use.
pub const MAX_DEPTH: usize = 256;
/// How many elements an SVG may hold.
pub const MAX_ELEMENTS: usize = 1_000_000;
/// How many rules the style sheets of an SVG may hold.
pub const MAX_RULES: usize = 100_000;
/// How many points a read may draw (and one path's data alone).
pub const MAX_KNOTS: usize = 2_000_000;
/// How far from the SVG's corner a point it draws may stand, in points - farther is nothing a person can see, and past 2^57
/// points (about 1.44e17) InDesign's own scripting refuses an item's bounds (measured 2026-12-10). At 1e15 a point is still
/// held to an eighth of a point.
pub const MAX_COORD: f64 = 1e15;
/// How many elements a read may walk - an element drawn through use is walked once for each use.
pub const MAX_STEPS: u64 = 2_000_000;
/// How many times a read may hold a rule of the style sheets against an element.
pub const MAX_RULE_CHECKS: u64 = 500_000_000;
