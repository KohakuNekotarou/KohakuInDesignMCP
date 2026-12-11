//! The named shapes, and a shape's formula with the values a caller gives it.

use crate::shapes_table::SHAPES;
use crate::text::{plain, said};

/// A named shape: its values (what a caller may change) and the lines that draw it.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Shape {
    pub name: &'static str,
    /// "k = 4; d = 1" - each a name and what it is when left alone.
    pub values: &'static str,
    /// The rest of the formula.
    pub body: &'static str,
    /// One sentence for a person: what it looks like and what each value does.
    pub what: &'static str,
}

/// Every named shape, in the order a list shows them.
pub fn shapes() -> impl ExactSizeIterator<Item = Shape> {
    SHAPES.iter().map(|&(name, values, body, what)| Shape { name, values, body, what })
}

/// A name as it is looked up: lower case, its spaces, hyphens and underlines left out.
fn folded(s: &[u8]) -> Vec<u8> {
    s.iter().filter(|&&c| c != b' ' && c != b'-' && c != b'_').map(u8::to_ascii_lowercase).collect()
}

fn trimmed(s: &[u8]) -> &[u8] {
    let blank = |c: &u8| *c == b' ' || *c == b'\n';
    let a = s.iter().position(|c| !blank(c)).unwrap_or(s.len());
    let b = s.iter().rposition(|c| !blank(c)).map_or(a, |last| last + 1);
    &s[a..b]
}

/// "k = 4; d = 1" as its names and what each is. The piece that is not `name = something`, when one is not.
/// Names and what each is, in the order written.
type Pairs = Vec<(Vec<u8>, Vec<u8>)>;

fn pairs(text: &[u8]) -> Result<Pairs, Vec<u8>> {
    let mut out = Vec::new();
    let mut at = 0;
    while at <= text.len() {
        // (to the next ; or line's end - or comma outside brackets: "n = 5, d = 2")
        let mut end = at;
        let mut depth = 0;
        while end < text.len() {
            let c = text[end];
            if c == b'(' {
                depth += 1;
            } else if c == b')' {
                depth -= 1;
            } else if c == b';' || c == b'\n' || (c == b',' && depth <= 0) {
                break;
            }
            end += 1;
        }
        let piece = trimmed(&text[at..end]);
        at = end + 1;
        if piece.is_empty() {
            continue;
        }
        let eq = piece.iter().position(|&c| c == b'=');
        let name = eq.map_or(&[][..], |eq| trimmed(&piece[..eq]));
        let value = eq.map_or(&[][..], |eq| trimmed(&piece[eq + 1..]));
        if name.is_empty() || value.is_empty() {
            return Err(piece.to_vec());
        }
        out.push((name.to_vec(), value.to_vec()));
    }
    Ok(out)
}

/// At most the first forty bytes: what a refusal quotes of a caller's text.
fn forty(s: &[u8]) -> &[u8] {
    &s[..s.len().min(40)]
}

/// How many letters put in, left out or changed make `other` of `wanted` (the first forty of it).
fn letters_apart(wanted: &[u8], other: &[u8]) -> usize {
    let mut row: Vec<usize> = (0..=other.len()).collect();
    let mut next = vec![0; other.len() + 1];
    for (a, &w) in wanted.iter().take(40).enumerate() {
        next[0] = a + 1;
        for (k, &o) in other.iter().enumerate() {
            next[k + 1] = (row[k + 1] + 1).min(next[k] + 1).min(row[k] + usize::from(w != o));
        }
        std::mem::swap(&mut row, &mut next);
    }
    row[other.len()]
}

/// The formula of the shape called `name` (case does not matter), its values replaced by those `values` gives
/// ("k = 7; d = 2" - any of them, in any order). The reason when there is no such shape (the names are listed), or a
/// value the shape does not have.
pub fn shape_formula(name: &[u8], values: &[u8]) -> Result<Vec<u8>, Vec<u8>> {
    let wanted = folded(name);
    let Some(shape) = shapes().filter(|shape| wanted == shape.name.as_bytes()).last() else {
        let mut why = said(&[b"there is no shape called '", forty(name), b"'"]);
        // The nearest name, when it is near: letters put in, left out or changed, two at the most (hart - heart).
        let (mut best, mut least) = ("", 99);
        for shape in shapes() {
            let apart = letters_apart(&wanted, shape.name.as_bytes());
            if apart < least {
                least = apart;
                best = shape.name;
            }
        }
        if !wanted.is_empty() && wanted.len() <= 40 && least <= 2 {
            why.extend_from_slice(&said(&[b" - ", best.as_bytes(), b", perhaps"]));
        }
        why.extend_from_slice(b": the shapes are");
        for (i, shape) in shapes().enumerate() {
            why.extend_from_slice(if i == 0 { b" " } else { b", " });
            why.extend_from_slice(shape.name.as_bytes());
        }
        return Err(why);
    };
    let given = plain(values)?;
    // (A shape's own values are written here, and read.)
    let mut own = pairs(shape.values.as_bytes()).unwrap_or_default();
    let given = pairs(&given).map_err(|bad| said(&[b"a value is written as its name, = and what it is (n = 7; d = 2): '", forty(&bad), b"' is not"]))?;
    for (given_name, given_value) in given {
        let mut found = false;
        for (own_name, own_value) in &mut own {
            if *own_name == given_name {
                own_value.clone_from(&given_value);
                found = true;
            }
        }
        if !found {
            let mut why = said(&[shape.name.as_bytes(), b" has no value called ", forty(&given_name), b": ", if own.is_empty() { b"it has none" } else { b"it has" }]);
            for (o, (own_name, _)) in own.iter().enumerate() {
                why.extend_from_slice(if o == 0 { b" " } else { b", " });
                why.extend_from_slice(own_name);
            }
            return Err(why);
        }
    }
    let mut formula = Vec::new();
    for (own_name, own_value) in &own {
        formula.extend_from_slice(&said(&[own_name, b" = ", own_value, b"; "]));
    }
    formula.extend_from_slice(shape.body.as_bytes());
    Ok(formula)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_shape_with_its_values() {
        assert_eq!(shape_formula(b"Rose", b"n = 7").unwrap(), b"n = 7; d = 1; t = 0 .. 2*pi*d; r = cos(n/d*t)");
        assert_eq!(shape_formula(b"gol-den_Spi ral", b"").unwrap(), b"turns = 2; t = 0 .. 2*pi*turns; r = phi^(2*t/pi)");
        assert_eq!(shape_formula(b"circle", b"").unwrap(), b"x = cos(t); y = sin(t)");
        assert_eq!(shape_formula(b"star", b"q = min(1, 2), n = 7").unwrap()[..23], b"n = 7; q = min(1, 2); t"[..]);
    }

    #[test]
    fn refusals() {
        let why = |name: &str, values: &str| String::from_utf8(shape_formula(name.as_bytes(), values.as_bytes()).unwrap_err()).unwrap();
        assert!(why("hart", "").starts_with("there is no shape called 'hart' - heart, perhaps: the shapes are circle, polygon, star,"));
        assert!(why("zzzzzzzz", "").starts_with("there is no shape called 'zzzzzzzz': the shapes are circle,"));
        assert_eq!(why("rose", "k = 1"), "rose has no value called k: it has n, d");
        assert_eq!(why("circle", "k = 1"), "circle has no value called k: it has none");
        assert_eq!(why("rose", "n 7"), "a value is written as its name, = and what it is (n = 7; d = 2): 'n 7' is not");
        assert_eq!(shapes().len(), 43);
    }
}
