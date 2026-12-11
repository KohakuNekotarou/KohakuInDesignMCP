//! Bytes, read as the SVG reader reads them. An SVG is taken as the bytes it is, from the first to the last - never as
//! text that must be valid UTF-8: a name with a broken byte in it is a name, and comes back in a refusal as it stood.

pub(crate) fn is_space(c: u8) -> bool {
    matches!(c, b' ' | b'\t' | b'\r' | b'\n' | 0x0C)
}

pub(crate) fn trim(s: &[u8]) -> &[u8] {
    let mut b = 0;
    let mut e = s.len();
    while b < e && is_space(s[b]) {
        b += 1;
    }
    while e > b && is_space(s[e - 1]) {
        e -= 1;
    }
    &s[b..e]
}

/// A to Z made a to z; every other byte as it is.
pub(crate) fn lower(s: &[u8]) -> Vec<u8> {
    s.to_ascii_lowercase()
}

/// Where `c` first stands at or after `from`.
pub(crate) fn find(s: &[u8], c: u8, from: usize) -> Option<usize> {
    s.get(from..)?.iter().position(|&x| x == c).map(|i| i + from)
}

/// Where `piece` first begins at or after `from`.
pub(crate) fn find_seq(s: &[u8], piece: &[u8], from: usize) -> Option<usize> {
    s.get(from..)?.windows(piece.len()).position(|w| w == piece).map(|i| i + from)
}

/// Where `piece` last begins.
pub(crate) fn rfind_seq(s: &[u8], piece: &[u8]) -> Option<usize> {
    s.windows(piece.len()).rposition(|w| w == piece)
}

/// Whether `piece` stands at `at`, whole.
pub(crate) fn starts_at(s: &[u8], at: usize, piece: &[u8]) -> bool {
    s.get(at..).is_some_and(|rest| rest.starts_with(piece))
}

/// The pieces, one after another.
pub(crate) fn join(parts: &[&[u8]]) -> Vec<u8> {
    parts.concat()
}

/// The larger of two as C++'s std::max gives it: the first, unless it is less than the second (so with a NaN, the first).
pub(crate) fn larger(a: f64, b: f64) -> f64 {
    if a < b { b } else { a }
}

/// The smaller of two as C++'s std::min gives it: the first, unless the second is less than it.
pub(crate) fn smaller(a: f64, b: f64) -> f64 {
    if b < a { b } else { a }
}

/// One number as SVG and CSS write it, at `*p` (spaces and commas before it skipped): a sign, digits, a point, digits, an
/// exponent - "1e" not followed by a digit is the number 1 and the letter e. None when no number stands there (`*p` is
/// then past the spaces and commas), and when the number is too large to be one (`*p` is then past it).
pub(crate) fn number(s: &[u8], p: &mut usize) -> Option<f64> {
    let end = s.len();
    while *p < end && (is_space(s[*p]) || s[*p] == b',') {
        *p += 1;
    }
    let mut q = *p;
    if q < end && (s[q] == b'+' || s[q] == b'-') {
        q += 1;
    }
    let mut digits = false;
    while q < end && s[q].is_ascii_digit() {
        q += 1;
        digits = true;
    }
    if q < end && s[q] == b'.' {
        q += 1;
        while q < end && s[q].is_ascii_digit() {
            q += 1;
            digits = true;
        }
    }
    if !digits {
        return None;
    }
    if q < end && (s[q] == b'e' || s[q] == b'E') {
        let mut r = q + 1;
        if r < end && (s[r] == b'+' || s[r] == b'-') {
            r += 1;
        }
        if r < end && s[r].is_ascii_digit() {
            while r < end && s[r].is_ascii_digit() {
                r += 1;
            }
            q = r;
        }
    }
    // What stands in s[*p..q] is a sign, digits, a point and an exponent: ASCII, and a number Rust reads as C does.
    let value = std::str::from_utf8(&s[*p..q]).ok().and_then(|text| text.parse::<f64>().ok());
    *p = q;
    value.filter(|v| v.is_finite())
}

/// A code point as UTF-8 (a surrogate's number too - three bytes that are no character, as they were written).
fn append_utf8(out: &mut Vec<u8>, cp: u32) {
    if cp < 0x80 {
        out.push(cp as u8);
    } else if cp < 0x800 {
        out.push((0xC0 | (cp >> 6)) as u8);
        out.push((0x80 | (cp & 0x3F)) as u8);
    } else if cp < 0x10000 {
        out.push((0xE0 | (cp >> 12)) as u8);
        out.push((0x80 | ((cp >> 6) & 0x3F)) as u8);
        out.push((0x80 | (cp & 0x3F)) as u8);
    } else {
        out.push((0xF0 | (cp >> 18)) as u8);
        out.push((0x80 | ((cp >> 12) & 0x3F)) as u8);
        out.push((0x80 | ((cp >> 6) & 0x3F)) as u8);
        out.push((0x80 | (cp & 0x3F)) as u8);
    }
}

/// The number of a character reference (&#n; or &#xh;), read as C's strtoul reads `digits` in `base` - the reader this was
/// first written with used it, and what it took for a number is taken for one here: spaces before it, a sign (a minus
/// turns the number round the 32 bits), "0x" before hexadecimal digits, the text ending at a zero byte. None when it is
/// no number, when something stands after it, and when it is no code point (past U+10FFFF).
fn char_ref(digits: &[u8], base: u32) -> Option<u32> {
    if digits.is_empty() {
        return None;
    }
    let c = match digits.iter().position(|&b| b == 0) {
        Some(zero) => &digits[..zero],
        None => digits,
    };
    let mut i = 0;
    while i < c.len() && (c[i] == b' ' || (0x09..=0x0D).contains(&c[i])) {
        i += 1;
    }
    let mut negative = false;
    if i < c.len() && (c[i] == b'+' || c[i] == b'-') {
        negative = c[i] == b'-';
        i += 1;
    }
    if base == 16 && i + 2 < c.len() && c[i] == b'0' && (c[i + 1] == b'x' || c[i + 1] == b'X') && c[i + 2].is_ascii_hexdigit() {
        i += 2;
    }
    let mut value: u64 = 0;
    let mut overflow = false;
    let mut read = false;
    while i < c.len() {
        let Some(digit) = char::from(c[i]).to_digit(base) else {
            break;
        };
        value = value * u64::from(base) + u64::from(digit);
        if value > u64::from(u32::MAX) {
            overflow = true;
            value = u64::from(u32::MAX);
        }
        read = true;
        i += 1;
    }
    if !read {
        // Nothing was converted: C leaves its end at the text's beginning, and only a text that ends there (the reference
        // began with a zero byte) passes for the number 0.
        return if c.is_empty() { Some(0) } else { None };
    }
    if i != c.len() {
        return None;
    }
    let number = if overflow {
        u32::MAX
    } else if negative {
        (value as u32).wrapping_neg()
    } else {
        value as u32
    };
    (number <= 0x10FFFF).then_some(number)
}

/// Character data with its entities decoded, appended to `out`: &lt; &gt; &amp; &quot; &apos; and &#n; &#xh;. An '&' with no
/// ';' within twelve bytes is itself; an entity it does not know (one a DOCTYPE would declare) is kept as written.
pub(crate) fn decode(raw: &[u8], out: &mut Vec<u8>) {
    let mut i = 0;
    while i < raw.len() {
        if raw[i] != b'&' {
            out.push(raw[i]);
            i += 1;
            continue;
        }
        // Only a ';' at most twelve bytes on makes an entity: looking no further keeps a text of many '&' linear.
        let window = &raw[i..raw.len().min(i + 13)];
        let Some(offset) = window.iter().position(|&c| c == b';') else {
            out.push(b'&');
            i += 1;
            continue;
        };
        let semi = i + offset;
        let name = &raw[i + 1..semi];
        match name {
            b"lt" => out.push(b'<'),
            b"gt" => out.push(b'>'),
            b"amp" => out.push(b'&'),
            b"quot" => out.push(b'"'),
            b"apos" => out.push(b'\''),
            _ => {
                let cp = if name.len() > 1 && name[0] == b'#' {
                    let hex = name[1] == b'x' || name[1] == b'X';
                    char_ref(&name[if hex { 2 } else { 1 }..], if hex { 16 } else { 10 })
                } else {
                    None
                };
                match cp {
                    Some(cp) => append_utf8(out, cp),
                    None => out.extend_from_slice(&raw[i..=semi]),
                }
            }
        }
        i = semi + 1;
    }
}

pub(crate) fn name_char(c: u8) -> bool {
    c.is_ascii_alphanumeric() || c == b'-' || c == b'_' || c == b':' || c == b'.' || c >= 0x80
}

#[cfg(test)]
mod tests {
    use super::*;

    fn decoded(raw: &[u8]) -> Vec<u8> {
        let mut out = Vec::new();
        decode(raw, &mut out);
        out
    }

    #[test]
    fn numbers_as_svg_writes_them() {
        let mut p = 0;
        assert_eq!(number(b" ,-.5e-1x", &mut p), Some(-0.05));
        assert_eq!(p, 8);
        p = 0;
        assert_eq!(number(b"1e", &mut p), Some(1.0));
        assert_eq!(p, 1);
        p = 0;
        assert_eq!(number(b"  x", &mut p), None);
        assert_eq!(p, 2);
        p = 0;
        assert_eq!(number(b"1e999 2", &mut p), None);
        assert_eq!(p, 5);
        p = 0;
        assert_eq!(number(b"5.", &mut p), Some(5.0));
        assert_eq!(number(b".", &mut 0), None);
    }

    #[test]
    fn entities() {
        assert_eq!(decoded(b"&lt;&amp;&#65;&#x42;&quot;&apos;&gt;"), b"<&AB\"'>");
        assert_eq!(decoded(b"a & b &nbsp; &#x110000; &#; &#x;"), b"a & b &nbsp; &#x110000; &#; &#x;");
        assert_eq!(decoded(b"&#128512;"), "\u{1F600}".as_bytes());
        assert_eq!(decoded(b"&&&&&&&&&&&&&&&&&&&&"), b"&&&&&&&&&&&&&&&&&&&&");
        assert_eq!(decoded(b"&aaaaaaaaaaa;"), b"&aaaaaaaaaaa;");
        assert_eq!(decoded(b"&aaaaaaaaaaaa;"), b"&aaaaaaaaaaaa;");
    }

    #[test]
    fn character_references_as_strtoul_took_them() {
        assert_eq!(decoded(b"&# 65;&#+66;&#x0x43;"), b"ABC");
        assert_eq!(decoded(b"&#-1;&#65x;&#x0x;&#99999999999;"), b"&#-1;&#65x;&#x0x;&#99999999999;");
        assert_eq!(decoded(b"&#-0;"), b"\0");
        assert_eq!(decoded(b"&#x-0;&#\x0065;"), b"\0\0");
        // Twelve bytes are too few for a negative number to come round to a code point.
        assert_eq!(decoded(b"&#-99999999;"), b"&#-99999999;");
    }
}
