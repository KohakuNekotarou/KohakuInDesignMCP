//! A formula's text made plain, and cut into its words.

/// Bytes: a formula is a few lines.
const LONGEST_FORMULA: usize = 20000;

/// Pieces of words, one after another.
pub(crate) fn said(parts: &[&[u8]]) -> Vec<u8> {
    parts.concat()
}

/// The text made plain: ASCII, whatever it was typed with - full-width forms, the signs a keyboard of another language
/// gives for minus, times and divided by, Greek letters for the names they are, and the ways a range is written.
pub(crate) fn plain(utf8: &[u8]) -> Result<Vec<u8>, Vec<u8>> {
    if utf8.len() > LONGEST_FORMULA {
        return Err(format!("the formula is {} bytes long: {LONGEST_FORMULA} at the most", utf8.len()).into_bytes());
    }
    let mut out = Vec::with_capacity(utf8.len());
    let mut i = 0;
    while i < utf8.len() {
        let c = u32::from(utf8[i]);
        let (mut cp, n) = if c < 0x80 {
            (c, 1)
        } else if c & 0xE0 == 0xC0 {
            (c & 0x1F, 2)
        } else if c & 0xF0 == 0xE0 {
            (c & 0x0F, 3)
        } else if c & 0xF8 == 0xF0 {
            (c & 0x07, 4)
        } else {
            (0, 0)
        };
        if n == 0 || i + n > utf8.len() {
            return Err(b"the formula is not text (UTF-8)".to_vec());
        }
        for k in 1..n {
            let d = u32::from(utf8[i + k]);
            if d & 0xC0 != 0x80 {
                return Err(b"the formula is not text (UTF-8)".to_vec());
            }
            cp = (cp << 6) | (d & 0x3F);
        }
        i += n;

        if (0xFF01..=0xFF5E).contains(&cp) {
            cp -= 0xFEE0; // full-width forms of ASCII
        }
        if cp == u32::from(b'~') {
            out.extend_from_slice(b"..");
            continue;
        }
        if cp == u32::from(b'\t') || cp == u32::from(b'\r') {
            out.push(if cp == u32::from(b'\r') { b'\n' } else { b' ' });
            continue;
        }
        if cp < 0x80 {
            if cp < 0x20 && cp != u32::from(b'\n') {
                return Err(format!("a character the formula cannot read (U+00{cp:02X})").into_bytes());
            }
            out.push(cp as u8);
            continue;
        }
        let put: &[u8] = match cp {
            0x00A0 | 0x3000 | 0x2002 | 0x2003 | 0x2009 | 0x200B | 0xFEFF => b" ",
            0x2028 | 0x2029 => b"\n",
            0x2212 | 0x2010 | 0x2011 | 0x2013 => b"-",
            0x00D7 | 0x00B7 | 0x22C5 | 0x2217 | 0x30FB => b"*",
            0x00F7 | 0x2215 => b"/",
            0x03C0 | 0x03A0 => b" pi ",
            0x03B8 | 0x03D1 | 0x0398 => b" theta ",
            0x03C6 | 0x03D5 => b" phi ",
            0x03C4 => b" tau ",
            0x221A => b" sqrt",
            0x00B2 => b"^2",
            0x00B3 => b"^3",
            0x2264 | 0x2266 => b"<=",
            0x2265 | 0x2267 => b">=",
            0x2260 => b"!=",
            0x3001 => b",",
            0x2026 | 0x301C | 0x2025 => b"..",
            _ => {
                return Err(format!("a character the formula cannot read (U+{cp:04X}): names are plain letters and digits, as k or n1").into_bytes());
            }
        };
        out.extend_from_slice(put);
    }
    Ok(out)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) enum Kind {
    Num,
    Name,
    Op,
    Range,
    Step,
    Sep,
    End,
}

#[derive(Clone, Debug)]
pub(crate) struct Token {
    pub(crate) kind: Kind,
    pub(crate) number: f64,
    pub(crate) text: Vec<u8>,
}

fn is_name_start(c: u8) -> bool {
    c.is_ascii_alphabetic() || c == b'_'
}

/// The words of a formula made plain; the last of them is the end.
pub(crate) fn words(s: &[u8]) -> Result<Vec<Token>, Vec<u8>> {
    let mut out: Vec<Token> = Vec::new();
    let digit = |at: usize| s.get(at).is_some_and(u8::is_ascii_digit);
    let mut i = 0;
    while i < s.len() {
        let c = s[i];
        if c == b' ' {
            i += 1;
            continue;
        }
        let mut t = Token { kind: Kind::End, number: 0.0, text: Vec::new() };
        if c == b'\n' || c == b';' {
            t.kind = Kind::Sep;
            t.text = b";".to_vec();
            i += 1;
        } else if c.is_ascii_digit() || (c == b'.' && digit(i + 1)) {
            let mut j = i;
            while digit(j) {
                j += 1;
            }
            // a point is the number's own only when a digit follows it: "0..5" is a range, "2." is not written
            if s.get(j) == Some(&b'.') && digit(j + 1) {
                j += 1;
                while digit(j) {
                    j += 1;
                }
            }
            // an exponent only when digits follow the e: "2e3" is 2000, "2e" is twice the constant e
            if matches!(s.get(j), Some(b'e' | b'E')) {
                let mut k = j + 1;
                if matches!(s.get(k), Some(b'+' | b'-')) {
                    k += 1;
                }
                if digit(k) {
                    while digit(k) {
                        k += 1;
                    }
                    j = k;
                }
            }
            t.kind = Kind::Num;
            t.text = s[i..j].to_vec();
            // Digits, a point and an exponent: ASCII, and a number Rust reads as C does.
            t.number = std::str::from_utf8(&t.text).ok().and_then(|text| text.parse::<f64>().ok()).unwrap_or(f64::NAN);
            if t.text.len() > 40 {
                // (its text is for the words of a refusal only: not 19000 digits of them)
                t.text.truncate(40);
                t.text.extend_from_slice(b"...");
            }
            if !t.number.is_finite() {
                return Err(said(&[b"the number ", &t.text, b" is too large"]));
            }
            i = j;
        } else if is_name_start(c) {
            let mut j = i;
            while j < s.len() && (s[j].is_ascii_alphanumeric() || s[j] == b'_') {
                j += 1;
            }
            t.text = s[i..j].to_vec();
            t.kind = if t.text == b"step" { Kind::Step } else { Kind::Name };
            if t.text.len() > 40 {
                return Err(said(&[b"the name ", &t.text[..40], b"... is too long: 40 characters at the most"]));
            }
            i = j;
        } else if c == b'.' && s.get(i + 1) == Some(&b'.') {
            let mut j = i;
            while s.get(j) == Some(&b'.') {
                j += 1;
            }
            t.kind = Kind::Range;
            t.text = b"..".to_vec();
            i = j;
        } else {
            t.kind = Kind::Op;
            let next = s.get(i + 1).copied().unwrap_or(0);
            if matches!(c, b'=' | b'!' | b'<' | b'>') && next == b'=' {
                t.text = vec![c, b'='];
                i += 2;
            } else if c == b'*' && next == b'*' {
                // ** is a power too
                t.text = b"^".to_vec();
                i += 2;
            } else if b"+-*/%^(),=<>".contains(&c) {
                t.text = vec![c];
                i += 1;
            } else {
                return Err(said(&[b"the formula cannot be read at '", &[c], b"'"]));
            }
        }
        out.push(t);
        if out.len() > 20000 {
            return Err(b"the formula is too long".to_vec());
        }
    }
    out.push(Token { kind: Kind::End, number: 0.0, text: b"the end".to_vec() });
    Ok(out)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn made_plain() {
        assert_eq!(plain("ｘ＝２×π−１～３".as_bytes()).unwrap(), b"x=2* pi -1..3");
        assert_eq!(plain("r ≤ θ²\r\ty".as_bytes()).unwrap(), b"r <=  theta ^2\n y");
        assert_eq!(plain(b"a\x01").unwrap_err(), b"a character the formula cannot read (U+0001)");
        assert_eq!(plain("猫".as_bytes()).unwrap_err(), b"a character the formula cannot read (U+732B): names are plain letters and digits, as k or n1");
        assert_eq!(plain(b"\xff").unwrap_err(), b"the formula is not text (UTF-8)");
        assert_eq!(plain(b"\xe3\x81").unwrap_err(), b"the formula is not text (UTF-8)");
        assert!(plain(&b"x".repeat(20001)).unwrap_err().starts_with(b"the formula is 20001 bytes long"));
    }

    #[test]
    fn cut_into_words() {
        let texts = |s: &str| words(s.as_bytes()).unwrap().iter().map(|t| String::from_utf8(t.text.clone()).unwrap()).collect::<Vec<_>>();
        assert_eq!(texts("x = 2e3t ** .5; t = 0..5 step 1"), ["x", "=", "2e3", "t", "^", ".5", ";", "t", "=", "0", "..", "5", "step", "1", "the end"]);
        assert_eq!(texts("a<=b!=c 2e"), ["a", "<=", "b", "!=", "c", "2", "e", "the end"]);
        // "2." is the number 2 and then a point that begins nothing.
        assert_eq!(words(b"2.").unwrap_err(), b"the formula cannot be read at '.'");
        assert_eq!(words(b"x = 1e999").unwrap_err(), b"the number 1e999 is too large");
        assert_eq!(words(b"x = 3 ! 4").unwrap_err(), b"the formula cannot be read at '!'");
        assert!(words(&b"a".repeat(41)).unwrap_err().ends_with(b"... is too long: 40 characters at the most"));
    }
}
