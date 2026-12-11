//! PDF syntax: one value, read from bytes.

use crate::source::Source;

pub const MAX_NESTING: usize = 100; // arrays and dictionaries inside one another

#[derive(Clone, Copy, PartialEq, Eq, Default, Debug)]
pub enum Kind {
    #[default]
    Null,
    Bool,
    Int,
    Real,
    Name,
    String,
    Array,
    Dict,
    Ref,
    Word,
}

#[derive(Clone, Default)]
pub struct Value {
    pub kind: Kind,
    /// Int: the value. Ref: the object's number. Bool: 0 or 1.
    pub num: i64,
    /// Int and Real: the value.
    pub real: f64,
    /// Name: the name, #xx undone. String: its bytes, escapes undone. Word: the keyword.
    pub text: Vec<u8>,
    /// Dict: the keys, in file order.
    pub keys: Vec<Vec<u8>>,
    /// Array: the elements. Dict: the values, beside keys.
    pub items: Vec<Value>,
}

impl Value {
    /// The value under key in a dictionary (the first of that name).
    pub fn find(&self, key: &str) -> Option<&Value> {
        self.keys.iter().position(|k| k.as_slice() == key.as_bytes()).map(|i| &self.items[i])
    }

    pub fn is_name(&self, name: &str) -> bool {
        self.kind == Kind::Name && self.text.as_slice() == name.as_bytes()
    }
}

/// Why a value was not read.
pub enum Unread {
    /// What stands there is no value (or not a whole one).
    Syntax,
    /// There was not the memory to hold it.
    Memory,
}

fn grow<T>(list: &mut Vec<T>, item: T) -> Result<(), Unread> {
    if list.len() == list.capacity() && list.try_reserve(list.len().max(8)).is_err() {
        return Err(Unread::Memory);
    }
    list.push(item);
    Ok(())
}

pub fn is_space(c: u8) -> bool {
    matches!(c, 0 | 9 | 10 | 12 | 13 | 32)
}

pub fn is_delimiter(c: u8) -> bool {
    matches!(c, b'(' | b')' | b'<' | b'>' | b'[' | b']' | b'{' | b'}' | b'/' | b'%')
}

fn hex(c: u8) -> Option<u8> {
    match c {
        b'0'..=b'9' => Some(c - b'0'),
        b'a'..=b'f' => Some(c - b'a' + 10),
        b'A'..=b'F' => Some(c - b'A' + 10),
        _ => None,
    }
}

pub struct Lexer<'a, S: Source + ?Sized> {
    d: &'a mut S,
    n: usize,
    pos: usize,
}

impl<'a, S: Source + ?Sized> Lexer<'a, S> {
    /// A lexer over the first size bytes of data, standing at at.
    pub fn new(data: &'a mut S, size: usize, at: usize) -> Self {
        let n = size.min(data.len());
        Lexer { d: data, n, pos: at.min(n) }
    }

    pub fn pos(&self) -> usize {
        self.pos
    }

    /// The byte at p, when p is before the end (and could be read).
    fn at(&mut self, p: usize) -> Option<u8> {
        if p < self.n { self.d.byte(p) } else { None }
    }

    /// Past white space and comments.
    pub fn skip_space(&mut self) {
        while let Some(c) = self.at(self.pos) {
            if is_space(c) {
                self.pos += 1;
            } else if c == b'%' {
                while let Some(c) = self.at(self.pos) {
                    if c == b'\r' || c == b'\n' {
                        break;
                    }
                    self.pos += 1;
                }
            } else {
                break;
            }
        }
    }

    /// A run of digits, as a number. None when the next thing is not one (or is too long to be an offset).
    pub fn unsigned(&mut self) -> Option<u64> {
        self.skip_space();
        let start = self.pos;
        let mut v = 0u64;
        while let Some(c) = self.at(self.pos) {
            if !c.is_ascii_digit() {
                break;
            }
            if self.pos - start >= 19 {
                return None;
            }
            v = v * 10 + u64::from(c - b'0');
            self.pos += 1;
        }
        if self.pos > start { Some(v) } else { None }
    }

    /// The keyword w, whole. false - and nothing consumed but white space - when something else stands here.
    pub fn word(&mut self, w: &str) -> bool {
        self.skip_space();
        let w = w.as_bytes();
        if self.n - self.pos < w.len() {
            return false;
        }
        for (i, want) in w.iter().enumerate() {
            if self.at(self.pos + i) != Some(*want) {
                return false;
            }
        }
        if let Some(next) = self.at(self.pos + w.len())
            && !is_space(next)
            && !is_delimiter(next)
        {
            return false;
        }
        self.pos += w.len();
        true
    }

    /// One byte, as it stands.
    pub fn raw(&mut self) -> Option<u8> {
        let c = self.at(self.pos)?;
        self.pos += 1;
        Some(c)
    }

    /// The value that stands here.
    pub fn parse(&mut self) -> Result<Value, Unread> {
        self.parse_at(0)
    }

    fn parse_at(&mut self, depth: usize) -> Result<Value, Unread> {
        let mut v = Value::default();
        if depth > MAX_NESTING {
            return Err(Unread::Syntax);
        }
        self.skip_space();
        let Some(c) = self.at(self.pos) else { return Err(Unread::Syntax) };

        if c == b'/' {
            self.pos += 1;
            v.kind = Kind::Name;
            while let Some(c) = self.at(self.pos) {
                if is_space(c) || is_delimiter(c) {
                    break;
                }
                // "#xx": a byte in hexadecimal - when two more bytes stand before the end and both are digits of it
                let pair = if c == b'#' && self.pos + 2 < self.n {
                    match (self.at(self.pos + 1).and_then(hex), self.at(self.pos + 2).and_then(hex)) {
                        (Some(high), Some(low)) => Some(high * 16 + low),
                        _ => None,
                    }
                } else {
                    None
                };
                match pair {
                    Some(byte) => {
                        grow(&mut v.text, byte)?;
                        self.pos += 3;
                    }
                    None => {
                        grow(&mut v.text, c)?;
                        self.pos += 1;
                    }
                }
            }
            return Ok(v);
        }

        if c == b'(' {
            self.pos += 1;
            let mut open = 1;
            v.kind = Kind::String;
            while let Some(mut ch) = self.at(self.pos) {
                self.pos += 1;
                if ch == b'\\' {
                    let Some(next) = self.at(self.pos) else { return Err(Unread::Syntax) };
                    self.pos += 1;
                    ch = next;
                    match ch {
                        b'n' => grow(&mut v.text, b'\n')?,
                        b'r' => grow(&mut v.text, b'\r')?,
                        b't' => grow(&mut v.text, b'\t')?,
                        b'b' => grow(&mut v.text, 8)?,
                        b'f' => grow(&mut v.text, 12)?,
                        b'0'..=b'7' => {
                            // a byte in octal, one to three digits
                            let mut code = u32::from(ch - b'0');
                            for _ in 0..2 {
                                match self.at(self.pos) {
                                    Some(digit @ b'0'..=b'7') => {
                                        code = code * 8 + u32::from(digit - b'0');
                                        self.pos += 1;
                                    }
                                    _ => break,
                                }
                            }
                            grow(&mut v.text, (code & 0xFF) as u8)?;
                        }
                        b'\r' => {
                            // a backslash at a line's end joins the two lines
                            if self.at(self.pos) == Some(b'\n') {
                                self.pos += 1;
                            }
                        }
                        b'\n' => {}
                        _ => grow(&mut v.text, ch)?, // \( \) \\ - and anything else stands for itself
                    }
                } else if ch == b'(' {
                    open += 1;
                    grow(&mut v.text, b'(')?;
                } else if ch == b')' {
                    open -= 1;
                    if open == 0 {
                        return Ok(v);
                    }
                    grow(&mut v.text, b')')?;
                } else {
                    grow(&mut v.text, ch)?;
                }
            }
            return Err(Unread::Syntax);
        }

        if c == b'<' && self.pos + 1 < self.n && self.at(self.pos + 1) == Some(b'<') {
            self.pos += 2;
            v.kind = Kind::Dict;
            loop {
                self.skip_space();
                if self.pos + 1 < self.n && self.at(self.pos) == Some(b'>') && self.at(self.pos + 1) == Some(b'>') {
                    self.pos += 2;
                    return Ok(v);
                }
                let key = self.parse_at(depth + 1)?;
                if key.kind != Kind::Name {
                    return Err(Unread::Syntax);
                }
                let value = self.parse_at(depth + 1)?;
                grow(&mut v.keys, key.text)?;
                grow(&mut v.items, value)?;
            }
        }

        if c == b'<' {
            self.pos += 1;
            v.kind = Kind::String;
            let mut high: Option<u8> = None;
            loop {
                match self.at(self.pos) {
                    None | Some(b'>') => break,
                    Some(ch) => {
                        self.pos += 1;
                        // white space between the digits - and anything else - is passed over
                        if let Some(digit) = hex(ch) {
                            match high.take() {
                                None => high = Some(digit),
                                Some(first) => grow(&mut v.text, first * 16 + digit)?,
                            }
                        }
                    }
                }
            }
            if self.pos >= self.n || self.at(self.pos).is_none() {
                return Err(Unread::Syntax);
            }
            self.pos += 1;
            if let Some(first) = high {
                grow(&mut v.text, first * 16)?; // an odd count of digits: the last one has a 0 after it
            }
            return Ok(v);
        }

        if c == b'[' {
            self.pos += 1;
            v.kind = Kind::Array;
            loop {
                self.skip_space();
                match self.at(self.pos) {
                    None => return Err(Unread::Syntax),
                    Some(b']') => {
                        self.pos += 1;
                        return Ok(v);
                    }
                    Some(_) => {
                        let item = self.parse_at(depth + 1)?;
                        grow(&mut v.items, item)?;
                    }
                }
            }
        }

        if c.is_ascii_digit() || c == b'+' || c == b'-' || c == b'.' {
            let negative = c == b'-';
            let sign = c == b'+' || c == b'-';
            if sign {
                self.pos += 1;
            }
            let digits = self.pos;
            let mut real = false;
            let mut whole: i64 = 0; // the digits before the point (the first 18 of them)
            let mut whole_as_real: f64 = 0.0;
            let mut fraction: u64 = 0; // the digits after it (the first 15), over scale
            let mut scale: f64 = 1.0;
            let mut fraction_digits = 0;
            while let Some(ch) = self.at(self.pos) {
                if ch == b'.' {
                    if real {
                        return Err(Unread::Syntax); // a second point
                    }
                    real = true;
                } else if ch.is_ascii_digit() {
                    let digit = ch - b'0';
                    if !real {
                        whole_as_real = whole_as_real * 10.0 + f64::from(digit);
                        if self.pos - digits < 18 {
                            whole = whole * 10 + i64::from(digit);
                        }
                    } else if fraction_digits < 15 {
                        fraction = fraction * 10 + u64::from(digit);
                        scale *= 10.0;
                        fraction_digits += 1;
                    }
                } else {
                    break;
                }
                self.pos += 1;
            }
            let run_on = matches!(self.at(self.pos), Some(next) if !is_space(next) && !is_delimiter(next));
            if self.pos == digits || (real && self.pos - digits == 1) || run_on {
                return Err(Unread::Syntax); // a sign or a point with no digit, or something run onto the number
            }
            let value = whole_as_real + fraction as f64 / scale;
            v.real = if negative { -value } else { value };
            if real || self.pos - digits > 18 {
                v.kind = Kind::Real;
                return Ok(v);
            }
            v.kind = Kind::Int;
            v.num = if negative { -whole } else { whole };
            if !sign && whole <= 0xFFFF_FFFF {
                // "12 0 R": two numbers and R make a reference
                let keep = self.pos;
                match self.unsigned() {
                    Some(generation) if generation <= 65535 && self.word("R") => v.kind = Kind::Ref,
                    _ => self.pos = keep,
                }
            }
            return Ok(v);
        }

        let start = self.pos;
        while let Some(ch) = self.at(self.pos) {
            if is_space(ch) || is_delimiter(ch) {
                break;
            }
            grow(&mut v.text, ch)?;
            self.pos += 1;
        }
        if self.pos == start {
            return Err(Unread::Syntax); // a delimiter with nothing to close
        }
        match v.text.as_slice() {
            b"true" => {
                v.kind = Kind::Bool;
                v.num = 1;
            }
            b"false" => {
                v.kind = Kind::Bool;
                v.num = 0;
            }
            b"null" => v.kind = Kind::Null,
            _ => v.kind = Kind::Word,
        }
        Ok(v)
    }
}
