//! The style a shape is drawn with: SVG's properties worked out.

use std::collections::BTreeMap;

use crate::colour::{Paint, Rgb, parse_colour};
use crate::css::{Sheet, declarations};
use crate::lex::{lower, number, trim};
use crate::xml::Element;

/// What a shape is drawn with, SVG's properties worked out (resolve).
#[derive(Clone, Debug, PartialEq)]
pub struct Style {
    pub fill: Paint,
    pub stroke: Paint,
    pub stroke_width: f64,
    pub miter_limit: f64,
    /// The element's own (not inherited: a group's stays on the group).
    pub opacity: f64,
    pub fill_opacity: f64,
    pub stroke_opacity: f64,
    /// 0 butt, 1 round, 2 square.
    pub cap: i32,
    /// 0 miter, 1 round, 2 bevel.
    pub join: i32,
    /// fill-rule evenodd.
    pub even_odd: bool,
    /// Not drawn: display none, or visibility hidden.
    pub hidden: bool,
    /// display none - nothing inside it is drawn either (not inherited).
    pub display_none: bool,
    /// visibility hidden or collapse (inherited; a child may say visible).
    pub invisible: bool,
    /// The color property (inherited) - currentColor's value.
    pub colour: Rgb,
}

impl Default for Style {
    /// SVG's initial values: fill black, no stroke, width 1, miter 4, opaque, butt, miter join, nonzero, shown, color black.
    fn default() -> Self {
        Style {
            fill: Paint { none: false, ..Paint::default() },
            stroke: Paint::default(),
            stroke_width: 1.0,
            miter_limit: 4.0,
            opacity: 1.0,
            fill_opacity: 1.0,
            stroke_opacity: 1.0,
            cap: 0,
            join: 0,
            even_odd: false,
            hidden: false,
            display_none: false,
            invisible: false,
            colour: Rgb::default(),
        }
    }
}

/// A length written with a unit, in user units - as InDesign places an SVG, not as CSS reads one (measured 2026-11-16,
/// 21.0.2: width="100" is 100 pt and width="72pt" height="1in" is 72 x 72 pt): one user unit (px, or no unit) a point, and
/// a length with a unit its real size - pt 1, pc 12, mm 72/25.4, cm 720/25.4, in 72 (CSS's 96 to the inch would make that
/// SVG 96 pt wide). None on a percent or a unit it does not know.
pub(crate) fn user_units(value: &[u8]) -> Option<f64> {
    let v = trim(value);
    let mut p = 0;
    let n = number(v, &mut p)?;
    let unit = lower(trim(&v[p..]));
    let k = match unit.as_slice() {
        b"" | b"px" | b"pt" => 1.0,
        b"pc" => 12.0,
        b"mm" => 72.0 / 25.4,
        b"cm" => 720.0 / 25.4,
        b"in" => 72.0,
        _ => return None,
    };
    Some(n * k)
}

/// An opacity: a number or a percent, held to 0..1. None when it is neither.
fn opacity(value: &[u8]) -> Option<f64> {
    let v = trim(value);
    let mut p = 0;
    let mut n = number(v, &mut p)?;
    let rest = trim(&v[p..]);
    if rest == b"%" {
        n /= 100.0;
    } else if !rest.is_empty() {
        return None;
    }
    Some(n.clamp(0.0, 1.0))
}

/// The style `e` is drawn with: `parent`'s inherited properties, then e's presentation attributes, the sheet's rules, its
/// style attribute and the sheet's !important ones, in that order.
pub fn resolve(e: &Element, parent: &Style, sheet: &Sheet) -> Style {
    const PROPERTIES: [&[u8]; 13] = [
        b"fill",
        b"stroke",
        b"stroke-width",
        b"stroke-linecap",
        b"stroke-linejoin",
        b"stroke-miterlimit",
        b"fill-rule",
        b"opacity",
        b"fill-opacity",
        b"stroke-opacity",
        b"display",
        b"visibility",
        b"color",
    ];
    let mut props: BTreeMap<Vec<u8>, Vec<u8>> = BTreeMap::new();
    for name in PROPERTIES {
        if let Some(value) = e.attrs.get(name) {
            props.insert(name.to_vec(), trim(value).to_vec());
        }
    }
    sheet.apply(e, &mut props, false);
    let mut important = Vec::new();
    if let Some(inline) = e.attrs.get(b"style".as_slice()) {
        for d in declarations(inline) {
            if d.important {
                important.push(d);
            } else {
                props.insert(d.name, d.value);
            }
        }
    }
    sheet.apply(e, &mut props, true);
    for d in important {
        props.insert(d.name, d.value);
    }

    // The inherited properties come from the parent; opacity and display do not.
    let mut s = parent.clone();
    s.opacity = 1.0;
    s.display_none = false;
    // A property's value; none when it is not given, and when it says inherit: the parent's, already there.
    let has = |name: &[u8]| -> Option<&[u8]> { props.get(name).map(Vec::as_slice).filter(|value| lower(value) != b"inherit") };
    if let Some(c) = has(b"color").and_then(parse_colour)
        && !c.none && !c.current && !c.gradient {
            s.colour = c.rgb;
        }
    if let Some(p) = has(b"fill").and_then(parse_colour) {
        s.fill = p;
    }
    if let Some(p) = has(b"stroke").and_then(parse_colour) {
        s.stroke = p;
    }
    if s.fill.current {
        s.fill.rgb = s.colour;
    }
    if s.stroke.current {
        s.stroke.rgb = s.colour;
    }
    if let Some(x) = has(b"stroke-width").and_then(user_units)
        && x >= 0.0 {
            s.stroke_width = x;
        }
    if let Some(x) = has(b"stroke-miterlimit").and_then(user_units)
        && x >= 1.0 {
            s.miter_limit = x;
        }
    if let Some(v) = has(b"stroke-linecap") {
        s.cap = match lower(v).as_slice() {
            b"round" => 1,
            b"square" => 2,
            b"butt" => 0,
            _ => s.cap,
        };
    }
    if let Some(v) = has(b"stroke-linejoin") {
        s.join = match lower(v).as_slice() {
            b"round" => 1,
            b"bevel" => 2,
            b"miter" | b"miter-clip" | b"arcs" => 0,
            _ => s.join,
        };
    }
    if let Some(v) = has(b"fill-rule") {
        s.even_odd = lower(v) == b"evenodd";
    }
    if let Some(x) = has(b"opacity").and_then(opacity) {
        s.opacity = x;
    }
    if let Some(x) = has(b"fill-opacity").and_then(opacity) {
        s.fill_opacity = x;
    }
    if let Some(x) = has(b"stroke-opacity").and_then(opacity) {
        s.stroke_opacity = x;
    }
    if let Some(v) = has(b"display") {
        s.display_none = lower(v) == b"none";
    }
    if let Some(v) = has(b"visibility") {
        let l = lower(v);
        s.invisible = l == b"hidden" || l == b"collapse";
    }
    s.hidden = s.display_none || s.invisible;
    s
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::xml::parse_xml;

    fn fill(e: &Element, sheet: &Sheet) -> (i32, i32, i32) {
        let p = resolve(e, &Style::default(), sheet).fill;
        assert!(!p.none);
        (p.rgb.r, p.rgb.g, p.rgb.b)
    }

    #[test]
    fn specificity() {
        let root = parse_xml(
            b"<svg><style>#a{fill:red} .b{fill:blue} rect{fill:green}</style><rect id=\"a\" class=\"b\"/><rect class=\"x b\"/>\
              <rect id=\"a\" class=\"b\" style=\"fill:#00f\"/><rect/></svg>",
        )
        .unwrap();
        let mut sheet = Sheet::new();
        sheet.add(&root.children[0].text);
        assert_eq!(fill(&root.children[1], &sheet), (255, 0, 0));
        assert_eq!(fill(&root.children[2], &sheet), (0, 0, 255));
        assert_eq!(fill(&root.children[3], &sheet), (0, 0, 255));
        assert_eq!(fill(&root.children[4], &sheet), (0, 128, 0));
    }

    #[test]
    fn important_beats_the_style_attribute() {
        let root = parse_xml(b"<svg><style>rect{fill:red !important}</style><rect style=\"fill:blue\"/><rect style=\"fill:blue !important\"/></svg>").unwrap();
        let mut sheet = Sheet::new();
        sheet.add(&root.children[0].text);
        assert_eq!(fill(&root.children[1], &sheet), (255, 0, 0));
        assert_eq!(fill(&root.children[2], &sheet), (0, 0, 255));
    }

    #[test]
    fn inheritance_and_defaults() {
        let root = parse_xml(b"<svg><g fill=\"red\" opacity=\".5\" stroke-width=\"3\" fill-rule=\"evenodd\" color=\"#010203\"><rect stroke=\"currentColor\" opacity=\"150%\"/></g></svg>").unwrap();
        let sheet = Sheet::new();
        let base = Style::default();
        let g = resolve(&root.children[0], &base, &sheet);
        let r = resolve(&root.children[0].children[0], &g, &sheet);
        assert!(!r.fill.none && r.fill.rgb == Rgb { r: 255, g: 0, b: 0 } && r.stroke_width == 3.0 && r.even_odd);
        assert!(g.opacity == 0.5 && r.opacity == 1.0);
        assert!(r.stroke.current && r.stroke.rgb == Rgb { r: 1, g: 2, b: 3 });
        assert!(!base.fill.none && base.stroke.none && base.stroke_width == 1.0 && base.miter_limit == 4.0 && base.opacity == 1.0);
    }

    #[test]
    fn lengths_as_indesign_places_them() {
        assert_eq!(user_units(b" 72pt "), Some(72.0));
        assert_eq!(user_units(b"1in"), Some(72.0));
        assert_eq!(user_units(b"6PC"), Some(72.0));
        assert_eq!(user_units(b"96"), Some(96.0));
        assert_eq!(user_units(b"50%"), None);
        assert_eq!(user_units(b"1em"), None);
    }
}
