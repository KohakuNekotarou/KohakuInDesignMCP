//! Colours as CSS writes them.

use crate::lex::{find, is_space, lower, number, trim};
use crate::named::NAMED;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Rgb {
    pub r: i32,
    pub g: i32,
    pub b: i32,
}

/// A fill or a stroke: none, or a colour. `gradient` - it named a paint server (url(#id) - `reference`): a gradient is
/// drawn flat in its first stop's colour.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Paint {
    pub none: bool,
    pub rgb: Rgb,
    pub gradient: bool,
    pub reference: Vec<u8>,
    /// currentColor - the color property's value, worked out by resolve.
    pub current: bool,
    /// url(#id) came with a colour after it (rgb): drawn when the reference finds no gradient.
    pub fallback: bool,
}

impl Default for Paint {
    fn default() -> Self {
        Paint { none: true, rgb: Rgb::default(), gradient: false, reference: Vec::new(), current: false, fallback: false }
    }
}

fn hex_digit(c: u8) -> Option<i32> {
    char::from(c).to_digit(16).map(|d| d as i32)
}

fn channel(v: f64) -> i32 {
    let rounded = (v + 0.5).floor();
    rounded.clamp(0.0, 255.0) as i32
}

/// A colour as CSS writes it: #rgb, #rgba, #rrggbb, #rrggbbaa (the alpha ignored), rgb()/rgba() in numbers or percent, the
/// 148 CSS names in any case, none, transparent (none), currentColor (Paint::current), url(#id) with or without a fallback
/// colour. None when it is none of those.
pub fn parse_colour(value: &[u8]) -> Option<Paint> {
    let v = trim(value);
    let low = lower(v);
    if !low.starts_with(b"url(") {
        return plain_colour(v, &low);
    }
    let close = find(v, b')', 0)?;
    let mut reference = trim(&v[4..close]);
    if !reference.is_empty() && (reference[0] == b'"' || reference[0] == b'\'') {
        // The quote before it and the byte at its end.
        reference = if reference.len() >= 2 { &reference[1..reference.len() - 1] } else { &[] };
    }
    if !reference.is_empty() && reference[0] == b'#' {
        reference = &reference[1..];
    }
    let mut p = Paint { none: false, gradient: true, reference: reference.to_vec(), ..Paint::default() };
    // A fallback colour after it is what is drawn when the reference finds nothing (read). A second url() there is no
    // colour to fall back on: it is not looked into.
    let rest = trim(&v[close + 1..]);
    let rest_low = lower(rest);
    if !rest.is_empty() && !rest_low.starts_with(b"url(")
        && let Some(fallback) = plain_colour(rest, &rest_low)
            && !fallback.none {
                p.rgb = fallback.rgb;
                p.fallback = true;
            }
    Some(p)
}

/// Every colour but url(): `v` trimmed, `low` the same in lower case.
fn plain_colour(v: &[u8], low: &[u8]) -> Option<Paint> {
    let mut p = Paint::default();
    if low == b"none" || low == b"transparent" {
        return Some(p);
    }
    if low == b"currentcolor" {
        p.none = false;
        p.current = true;
        return Some(p);
    }
    if !v.is_empty() && v[0] == b'#' {
        let hex = &v[1..];
        let mut digits = Vec::with_capacity(8);
        for &c in hex {
            if digits.len() == 8 {
                return None; // nine digits and more are no colour, however many follow
            }
            digits.push(hex_digit(c)?);
        }
        p.rgb = match digits.len() {
            3 | 4 => Rgb { r: digits[0] * 17, g: digits[1] * 17, b: digits[2] * 17 },
            6 | 8 => Rgb { r: digits[0] * 16 + digits[1], g: digits[2] * 16 + digits[3], b: digits[4] * 16 + digits[5] },
            _ => return None,
        };
        p.none = false;
        return Some(p);
    }
    if low.starts_with(b"rgb(") || low.starts_with(b"rgba(") {
        let open = find(v, b'(', 0)?;
        let close = find(v, b')', open)?;
        let inside = &v[open + 1..close];
        let mut q = 0;
        let mut channels = [0i32; 3];
        for slot in &mut channels {
            let mut x = number(inside, &mut q)?;
            while q < inside.len() && is_space(inside[q]) {
                q += 1;
            }
            if q < inside.len() && inside[q] == b'%' {
                x = x * 255.0 / 100.0;
                q += 1;
            }
            *slot = channel(x);
        }
        p.rgb = Rgb { r: channels[0], g: channels[1], b: channels[2] };
        p.none = false;
        return Some(p);
    }
    for &(name, r, g, b) in &NAMED {
        if low == name {
            p.rgb = Rgb { r, g, b };
            p.none = false;
            return Some(p);
        }
    }
    None
}

#[cfg(test)]
mod tests {
    use super::*;

    fn rgb(value: &[u8]) -> Option<(i32, i32, i32)> {
        parse_colour(value).filter(|p| !p.none).map(|p| (p.rgb.r, p.rgb.g, p.rgb.b))
    }

    #[test]
    fn colours() {
        assert_eq!(rgb(b"#f00"), Some((255, 0, 0)));
        assert_eq!(rgb(b"#1E5BFF"), Some((30, 91, 255)));
        assert_eq!(rgb(b"#1E5BFF80"), Some((30, 91, 255)));
        assert_eq!(rgb(b"rgb(10%, 50%, 100%)"), Some((26, 128, 255)));
        assert_eq!(rgb(b"rgb(1,2,3)"), Some((1, 2, 3)));
        assert_eq!(rgb(b"rgba(300,-5,3.5,0.5)"), Some((255, 0, 4)));
        assert_eq!(rgb(b" CornflowerBlue "), Some((100, 149, 237)));
        assert!(parse_colour(b"none").unwrap().none);
        assert!(parse_colour(b"transparent").unwrap().none);
        assert!(parse_colour(b"currentColor").unwrap().current);
        assert_eq!(parse_colour(b"#12"), None);
        assert_eq!(parse_colour(b"#123456789"), None);
        assert_eq!(parse_colour(b"#"), None);
        assert_eq!(parse_colour(b"nocolour"), None);
    }

    #[test]
    fn paint_servers() {
        let p = parse_colour(b"url(#g)").unwrap();
        assert!(p.gradient && !p.fallback && p.reference == b"g");
        let p = parse_colour(b"url( '#a b' ) Red").unwrap();
        assert!(p.gradient && p.fallback && p.reference == b"a b" && p.rgb == Rgb { r: 255, g: 0, b: 0 });
        let p = parse_colour(b"url(#g) none").unwrap();
        assert!(p.gradient && !p.fallback);
        let p = parse_colour(b"url(#g) url(#h) red").unwrap();
        assert!(p.gradient && !p.fallback && p.reference == b"g");
        assert_eq!(parse_colour(b"url(#g"), None);
        // A million of them, one inside the other's fallback, is read without one call inside another.
        let many = b"url(#g) ".repeat(1_000_000);
        assert!(parse_colour(&many).unwrap().gradient);
    }
}
