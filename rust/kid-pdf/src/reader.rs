//! The file: cross-reference, objects, the page tree.
//!
//! The file is somebody else's bytes, read inside InDesign. So: every read is checked against the end of what is being
//! read, nesting and chains have a ceiling, sizes a file states are held against the file before anything is allocated
//! for them, and whatever is not understood is a "no" - never a guess.

use std::collections::{HashMap, HashSet};
use std::rc::Rc;

use crate::inflate::{self, Refused};
use crate::source::{Memory, Part, Source};
use crate::syntax::{Kind, Lexer, MAX_NESTING, Unread, Value};

const MAX_STREAM: usize = 256 * 1024 * 1024; // what a cross-reference or object stream may inflate to
const MAX_SECTIONS: usize = 4096; // cross-reference sections chained by /Prev
const MAX_OBJECTS: usize = 4_000_000; // cross-reference entries, and nodes of the page tree
const MAX_INDIRECTION: u32 = 8; // an object needed to read another (/Length n 0 R)
const MAX_SOURCE_BYTES: usize = 256 * 1024 * 1024; // what the pages' records copy out, all together (a page named many times copies its record each time)
const MAX_PACKED: usize = 1024 * 1024 * 1024; // inflated object streams held at once; past it they are let go and read again

pub const MEDIA: usize = 0;
pub const CROP: usize = 1;
pub const BOX_COUNT: usize = 5;

/// One page's boxes, as the file states them.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct PageBoxes {
    /// false: the page states no such box (and, for the media and crop boxes, no node above it does).
    pub stated: [bool; BOX_COUNT],
    /// Media, crop, trim, bleed, art: each box's four numbers in the file's own order - not put in order here.
    pub boxes: [[f64; 4]; BOX_COUNT],
    /// /Rotate, the page's own or inherited, as a viewer takes it: 0, 90, 180 or 270; 0 when none is stated, or what
    /// is stated is no multiple of 90.
    pub rotate: i32,
    /// /UserUnit; 1 when none is stated.
    pub user_unit: f64,
}

impl Default for PageBoxes {
    fn default() -> Self {
        PageBoxes { stated: [false; BOX_COUNT], boxes: [[0.0; 4]; BOX_COUNT], rotate: 0, user_unit: 1.0 }
    }
}

/// What InDesign wrote into a PDF it exported about where one page came from (/PieceInfo /InDesign).
#[derive(Clone, Debug, Default, PartialEq)]
pub struct SourcePage {
    /// PageUIDList: the InDesign pages this PDF page was made from, in the file's own order; empty when it carries none.
    pub page_uids: Vec<u32>,
    /// DocumentID, as UTF-8 (the bytes behind a UTF-8 mark as they stand); empty when not there.
    pub document_id: Vec<u8>,
    /// OriginalDocumentID, likewise.
    pub original_document_id: Vec<u8>,
}

/// What one call wants of the file.
#[derive(Clone, Copy, PartialEq)]
pub enum Ask {
    Count,
    /// Which page, from 1.
    Boxes(i32),
    Sources,
}

/// What a file answered.
#[derive(Default)]
pub struct Answer {
    pub count: i32,
    pub boxes: PageBoxes,
    pub sources: Vec<SourcePage>,
}

/// Where one object is. kind 0: nowhere (free). 1: at offset a. 2: in object stream a, as its b-th object.
#[derive(Clone, Copy)]
struct Entry {
    kind: u8,
    a: u64,
    b: u64,
}

type Table = HashMap<u32, Entry>;

/// An object stream, inflated: its bytes, and where each object it holds starts.
struct Packed {
    data: Vec<u8>,
    index: Vec<(u32, usize)>, // object number, offset from first
    first: usize,
}

/// A value asked for under a key: not there, there as it stands, or the object a reference named.
enum Got<'v> {
    Absent,
    Direct(&'v Value),
    Loaded(Value),
}

impl Got<'_> {
    fn get(&self) -> Option<&Value> {
        match self {
            Got::Absent => None,
            Got::Direct(v) => Some(v),
            Got::Loaded(v) => Some(v),
        }
    }
}

/// What a node of the page tree hands down to the pages under it (Null: nothing stated so far).
#[derive(Clone, Default)]
struct Inherited {
    media_box: Value,
    crop_box: Value,
    rotate: Value,
}

/// A cross-reference table or its trailer could not be taken.
enum Trouble {
    No(&'static str),
    Memory,
}

struct Frame {
    kids: Value,     // the node's /Kids
    next: usize,     // which of them comes next
    down: Inherited, // what the node hands down
}

struct Walk {
    path: Vec<Frame>, // from the root down to the node being read
    seen: HashSet<u32>,
    kids_seen: HashSet<u32>, // the /Kids arrays that stand as objects of their own, by number
    leaves: HashMap<u32, Rc<Value>>, // the pages read, by number: a page named many times is read from the file once
    pages: i64,
    declared: i64,
}

fn append_utf8(out: &mut Vec<u8>, code: u32) {
    let code = if (0xD800..=0xDFFF).contains(&code) { 0xFFFD } else { code }; // half of a pair, alone
    let c = char::from_u32(code).unwrap_or('\u{FFFD}');
    let mut buffer = [0u8; 4];
    out.extend_from_slice(c.encode_utf8(&mut buffer).as_bytes());
}

/// A PDF text string's bytes as UTF-8: UTF-16 behind FE FF, UTF-8 behind EF BB BF, and otherwise one byte a character
/// (PDFDocEncoding - the same as ASCII where an ID is concerned; the upper half is read as Latin-1).
fn text(bytes: &[u8]) -> Vec<u8> {
    let n = bytes.len();
    let mut out = Vec::new();
    if n >= 2 && bytes[0] == 0xFE && bytes[1] == 0xFF {
        let mut i = 2;
        while i + 1 < n {
            let mut code = (u32::from(bytes[i]) << 8) | u32::from(bytes[i + 1]);
            if (0xD800..=0xDBFF).contains(&code) && i + 3 < n {
                let low = (u32::from(bytes[i + 2]) << 8) | u32::from(bytes[i + 3]);
                if (0xDC00..=0xDFFF).contains(&low) {
                    code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                    i += 2;
                }
            }
            append_utf8(&mut out, code);
            i += 2;
        }
        return out;
    }
    if n >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF {
        return bytes[3..].to_vec();
    }
    for &byte in bytes {
        append_utf8(&mut out, u32::from(byte));
    }
    out
}

/// A key of /PageUIDList as a number, the way C's atoll reads one: white space, a sign, digits - and nothing after
/// the first byte that is no digit. A number too large stands at the largest (or smallest) there is.
fn leading_number(key: &[u8]) -> i64 {
    let mut i = 0;
    while i < key.len() && matches!(key[i], b' ' | 9..=13) {
        i += 1;
    }
    let negative = i < key.len() && key[i] == b'-';
    if i < key.len() && (key[i] == b'-' || key[i] == b'+') {
        i += 1;
    }
    let mut value: i64 = 0;
    let mut over = false;
    while i < key.len() && key[i].is_ascii_digit() {
        let digit = i64::from(key[i] - b'0');
        match value.checked_mul(10).and_then(|v| if negative { v.checked_sub(digit) } else { v.checked_add(digit) }) {
            Some(v) => value = v,
            None => over = true,
        }
        i += 1;
    }
    if over {
        return if negative { i64::MIN } else { i64::MAX };
    }
    value
}

/// The predictors a FlateDecode stream may carry (/DecodeParms). Err(false): the predictor does not fit the data.
/// Err(true): there was not the memory.
fn unpredict(data: &mut Vec<u8>, predictor: i64, colors: i64, bpc: i64, columns: i64) -> Result<(), bool> {
    if predictor <= 1 {
        return Ok(());
    }
    if !(1..=32).contains(&colors) || !(1..=(1 << 24)).contains(&columns) || !matches!(bpc, 1 | 2 | 4 | 8 | 16) {
        return Err(false);
    }
    let bpp = ((colors * bpc + 7) / 8) as usize; // whole bytes one sample group takes
    let row = ((colors * bpc * columns + 7) / 8) as usize;
    if predictor == 2 {
        // TIFF: each byte is the difference from the one a group to its left
        if bpc != 8 || !data.len().is_multiple_of(row) {
            return Err(false);
        }
        let mut r = 0;
        while r < data.len() {
            for i in bpp..row {
                data[r + i] = data[r + i].wrapping_add(data[r + i - bpp]);
            }
            r += row;
        }
        return Ok(());
    }
    if !(10..=15).contains(&predictor) {
        return Err(false);
    }
    if !data.len().is_multiple_of(row + 1) {
        return Err(false); // PNG: every row carries a tag byte in front
    }
    let rows = data.len() / (row + 1);
    if rows == 0 {
        return Ok(());
    }
    let mut out: Vec<u8> = Vec::new();
    if out.try_reserve_exact(rows * row).is_err() {
        return Err(true);
    }
    out.resize(rows * row, 0);
    for r in 0..rows {
        let src = r * (row + 1);
        let tag = data[src];
        if tag > 4 {
            return Err(false);
        }
        let dst = r * row;
        for i in 0..row {
            let left = if i >= bpp { i32::from(out[dst + i - bpp]) } else { 0 };
            let above = if r > 0 { i32::from(out[dst - row + i]) } else { 0 };
            let corner = if r > 0 && i >= bpp { i32::from(out[dst - row + i - bpp]) } else { 0 };
            let add = match tag {
                1 => left,
                2 => above,
                3 => (left + above) >> 1,
                4 => {
                    // Paeth: whichever of the three is nearest left + above - corner
                    let p = left + above - corner;
                    let (pa, pb, pc) = ((p - left).abs(), (p - above).abs(), (p - corner).abs());
                    if pa <= pb && pa <= pc {
                        left
                    } else if pb <= pc {
                        above
                    } else {
                        corner
                    }
                }
                _ => 0,
            };
            out[dst + i] = data[src + 1 + i].wrapping_add(add as u8);
        }
    }
    *data = out;
    Ok(())
}

/// A cross-reference table, lex standing just past "xref"; and the trailer after it.
fn table_section<S: Source + ?Sized>(lex: &mut Lexer<S>, section: &mut Table) -> Result<Value, Trouble> {
    const DAMAGED: Trouble = Trouble::No("the cross-reference table is damaged");
    while !lex.word("trailer") {
        let (Some(start), Some(count)) = (lex.unsigned(), lex.unsigned()) else { return Err(DAMAGED) };
        if count > MAX_OBJECTS as u64 || start.saturating_add(count) > 0xFFFF_FFFF {
            return Err(DAMAGED);
        }
        if section.len() as u64 + count > MAX_OBJECTS as u64 {
            return Err(Trouble::No("the cross-reference lists more objects than this reads"));
        }
        for k in 0..count {
            lex.skip_space();
            let (Some(offset), Some(generation)) = (lex.unsigned(), lex.unsigned()) else { return Err(DAMAGED) };
            lex.skip_space();
            let kind = match lex.raw() {
                Some(b'n') => 1,
                Some(b'f') => 0,
                _ => return Err(DAMAGED),
            };
            section.entry((start + k) as u32).or_insert(Entry { kind, a: offset, b: generation });
        }
    }
    match lex.parse() {
        Ok(trailer) if trailer.kind == Kind::Dict => Ok(trailer),
        Err(Unread::Memory) => Err(Trouble::Memory),
        _ => Err(Trouble::No("the trailer could not be read")),
    }
}

pub struct Reader<'a, S: Source + ?Sized> {
    src: &'a mut S,
    size: usize,
    shift: u64, // what every offset the file states is off by: bytes that stand before %PDF- (see answer)
    table: Table,
    packed: HashMap<u32, Packed>,
    packed_bytes: usize,
    root: u32,
    have_root: bool,
    encrypted: bool,
    indirection: u32,
    why: String,
    exhausted: bool, // there was not the memory for something the file asked for: nothing more is read
    ask: Ask,
    out: Answer,
    copied: usize, // the bytes the pages' records have copied into out (MAX_SOURCE_BYTES)
}

impl<'a, S: Source + ?Sized> Reader<'a, S> {
    pub fn new(src: &'a mut S, ask: Ask) -> Self {
        let size = src.len();
        Reader {
            src,
            size,
            shift: 0,
            table: Table::new(),
            packed: HashMap::new(),
            packed_bytes: 0,
            root: 0,
            have_root: false,
            encrypted: false,
            indirection: 0,
            why: String::new(),
            exhausted: false,
            ask,
            out: Answer::default(),
            copied: 0,
        }
    }

    /// The first reason stands: what follows it is its consequence.
    fn no(&mut self, text: &str) -> bool {
        if self.why.is_empty() {
            self.why = text.to_owned();
        }
        false
    }

    fn none<T>(&mut self, text: &str) -> Option<T> {
        self.no(text);
        None
    }

    fn lexer(&mut self, at: usize) -> Lexer<'_, S> {
        Lexer::new(&mut *self.src, self.size, at)
    }

    /// A value read by lex; a value that asked for more memory than there is ends the reading.
    fn value_of(&mut self, read: Result<Value, Unread>) -> Option<Value> {
        match read {
            Ok(v) => Some(v),
            Err(Unread::Memory) => {
                self.exhausted = true;
                None
            }
            Err(Unread::Syntax) => None,
        }
    }

    /// The object at offset, and where it ends.
    fn object_at(&mut self, offset: u64, any_number: bool, number: u32) -> Option<(Value, usize)> {
        if offset >= self.size as u64 || offset + self.shift >= self.size as u64 {
            return self.none("the cross-reference names a place past the end of the file");
        }
        let mut lex = self.lexer((offset + self.shift) as usize);
        let head = match (lex.unsigned(), lex.unsigned()) {
            (Some(n), Some(_generation)) if lex.word("obj") => Some(n),
            _ => None,
        };
        let body = lex.pos();
        let Some(n) = head else { return self.none("the cross-reference does not lead to an object") };
        if !any_number && n != u64::from(number) {
            return self.none("the cross-reference leads to another object than it says");
        }
        let mut lex = self.lexer(body);
        let read = lex.parse();
        let after = lex.pos();
        match self.value_of(read) {
            Some(v) => Some((v, after)),
            None => self.none("an object could not be read"),
        }
    }

    /// v itself, or - when v is a reference - the object it names. None: that object could not be loaded.
    fn resolve<'v>(&mut self, v: Option<&'v Value>) -> Option<Got<'v>> {
        let Some(v) = v else { return Some(Got::Absent) };
        if v.kind != Kind::Ref {
            return Some(Got::Direct(v));
        }
        if self.indirection >= MAX_INDIRECTION {
            return self.none("objects that need one another without end");
        }
        self.indirection += 1;
        let loaded = self.load(v.num as u32);
        self.indirection -= 1;
        loaded.map(Got::Loaded)
    }

    /// The whole number under key in dict (through a reference, when it is one).
    fn int(&mut self, dict: &Value, key: &str) -> Option<i64> {
        let got = self.resolve(dict.find(key))?;
        match got.get() {
            Some(v) if v.kind == Kind::Int => Some(v.num),
            _ => None,
        }
    }

    /// The decoded data of the stream whose dictionary ended at after_dict.
    fn stream_bytes(&mut self, after_dict: usize, dict: &Value) -> Option<Vec<u8>> {
        let mut lex = self.lexer(after_dict);
        let is_stream = lex.word("stream");
        let mut at = lex.pos();
        if !is_stream {
            return self.none("an object that should be a stream has no data");
        }
        if at < self.size && self.src.byte(at) == Some(b'\r') {
            at += 1;
        }
        if at < self.size && self.src.byte(at) == Some(b'\n') {
            at += 1;
        }
        let length = match self.int(dict, "Length") {
            Some(length) if length >= 0 && length as u64 <= (self.size - at) as u64 => length as usize,
            _ => return self.none("a stream's /Length does not fit the file"),
        };
        if !self.lexer(at + length).word("endstream") {
            return self.none("a stream's /Length does not end at endstream");
        }

        let outer_filter = self.resolve(dict.find("Filter"))?;
        let outer_parms = self.resolve(dict.find("DecodeParms"))?;
        let (filter, parms) = match outer_filter.get() {
            Some(list) if list.kind == Kind::Array => {
                if list.items.len() > 1 {
                    return self.none("a stream goes through more than one filter");
                }
                let one_parms = match outer_parms.get() {
                    Some(p) if p.kind == Kind::Array => p.items.first(),
                    other => other,
                };
                (self.resolve(list.items.first())?, self.resolve(one_parms)?)
            }
            other => (
                other.map_or(Got::Absent, Got::Direct),
                outer_parms.get().map_or(Got::Absent, Got::Direct),
            ),
        };
        let filter = match filter.get() {
            Some(f) if f.kind != Kind::Null => f,
            _ => {
                // No filter: the bytes as they stand.
                let mut out = Vec::new();
                if out.try_reserve_exact(length).is_err() {
                    self.exhausted = true;
                    return None;
                }
                for i in 0..length {
                    out.push(self.src.byte(at + i)?);
                }
                return Some(out);
            }
        };
        if !(filter.is_name("FlateDecode") || filter.is_name("Fl")) {
            return self.none("a stream goes through a filter this does not decode");
        }
        let mut out = match inflate::inflate(&mut Part::new(&mut *self.src, at, length), MAX_STREAM) {
            Ok(out) => out,
            Err(Refused::Stream(_)) => return self.none("a compressed stream is damaged"),
            Err(Refused::Memory) => {
                self.exhausted = true;
                return None;
            }
        };
        if let Some(parms) = parms.get()
            && parms.kind == Kind::Dict
        {
            let predictor = self.int(parms, "Predictor").unwrap_or(1);
            let colors = self.int(parms, "Colors").unwrap_or(1);
            let bpc = self.int(parms, "BitsPerComponent").unwrap_or(8);
            let columns = self.int(parms, "Columns").unwrap_or(1);
            match unpredict(&mut out, predictor, colors, bpc, columns) {
                Ok(()) => {}
                Err(false) => return self.none("a stream's predictor does not fit its data"),
                Err(true) => {
                    self.exhausted = true;
                    return None;
                }
            }
        }
        Some(out)
    }

    /// A cross-reference stream: the object at at, whose dictionary is also the trailer.
    fn stream_section(&mut self, at: u64, section: &mut Table) -> Option<Value> {
        let (dict, after) = self.object_at(at, true, 0)?;
        if dict.kind != Kind::Dict {
            return self.none("the cross-reference is neither a table nor a stream");
        }
        let rows = self.stream_bytes(after, &dict)?;

        let widths = match dict.find("W") {
            Some(w) if w.kind == Kind::Array && w.items.len() >= 3 => &w.items[..3],
            _ => return self.none("the cross-reference stream states no field widths"),
        };
        let mut width = [0usize; 3];
        let mut row_length = 0;
        for (i, one) in widths.iter().enumerate() {
            if one.kind != Kind::Int || one.num < 0 || one.num > 8 {
                return self.none("the cross-reference stream's field widths are not ones this reads");
            }
            width[i] = one.num as usize;
            row_length += width[i];
        }
        if row_length == 0 {
            return self.none("the cross-reference stream's field widths are not ones this reads");
        }

        let mut runs: Vec<(u64, u64)> = Vec::new(); // first object number, how many
        match dict.find("Index") {
            Some(index) if index.kind == Kind::Array => {
                if index.items.len() % 2 != 0 {
                    return self.none("the cross-reference stream's /Index is damaged");
                }
                for pair in index.items.chunks(2) {
                    let (first, count) = (&pair[0], &pair[1]);
                    if first.kind != Kind::Int || count.kind != Kind::Int || first.num < 0 || count.num < 0 {
                        return self.none("the cross-reference stream's /Index is damaged");
                    }
                    runs.push((first.num as u64, count.num as u64));
                }
            }
            _ => match self.int(&dict, "Size") {
                Some(size) if size >= 0 => runs.push((0, size as u64)),
                _ => return self.none("the cross-reference stream states no /Size"),
            },
        }

        let total = rows.len() / row_length;
        let mut r = 0usize;
        for (first, count) in runs {
            if count > (total - r) as u64 || first + count > 0xFFFF_FFFF {
                return self.none("the cross-reference stream is shorter than it says");
            }
            if section.len() as u64 + count > MAX_OBJECTS as u64 {
                return self.none("the cross-reference lists more objects than this reads");
            }
            for k in 0..count {
                let mut p = r * row_length;
                r += 1;
                let mut field = [0u64; 3];
                for i in 0..3 {
                    for _ in 0..width[i] {
                        field[i] = (field[i] << 8) | u64::from(rows[p]);
                        p += 1;
                    }
                }
                if width[0] == 0 {
                    field[0] = 1; // no type field: every row is an object at an offset
                }
                if field[0] > 2 {
                    continue; // a type of a later PDF: an object this cannot reach
                }
                section.entry((first + k) as u32).or_insert(Entry { kind: field[0] as u8, a: field[1], b: field[2] });
            }
        }
        Some(dict)
    }

    /// One section of the cross-reference, at at. Some(/Prev) when it names an earlier one.
    fn section(&mut self, at: u64) -> Option<Option<u64>> {
        if at >= self.size as u64 || at + self.shift >= self.size as u64 {
            return self.none("startxref or /Prev names a place past the end of the file");
        }
        let mut section = Table::new();
        let mut lex = self.lexer((at + self.shift) as usize);
        let trailer = if lex.word("xref") {
            let trailer = match table_section(&mut lex, &mut section) {
                Ok(trailer) => trailer,
                Err(Trouble::No(text)) => return self.none(text),
                Err(Trouble::Memory) => {
                    self.exhausted = true;
                    return None;
                }
            };
            // A hybrid file: objects the table calls free are found through the stream /XRefStm names.
            if let Some(more) = trailer.find("XRefStm")
                && more.kind == Kind::Int
                && more.num >= 0
            {
                let mut extra = Table::new();
                self.stream_section(more.num as u64, &mut extra)?;
                for (number, entry) in extra {
                    match section.get_mut(&number) {
                        None => {
                            section.insert(number, entry);
                        }
                        Some(have) if have.kind == 0 => *have = entry,
                        Some(_) => {}
                    }
                }
            }
            trailer
        } else {
            self.stream_section(at, &mut section)?
        };

        if self.table.len() + section.len() > MAX_OBJECTS {
            return self.none("the cross-reference lists more objects than this reads");
        }
        for (number, entry) in section {
            self.table.entry(number).or_insert(entry); // a newer section's entry stands
        }

        if trailer.find("Encrypt").is_some() {
            self.encrypted = true;
        }
        if !self.have_root
            && let Some(root) = trailer.find("Root")
            && root.kind == Kind::Ref
        {
            self.root = root.num as u32;
            self.have_root = true;
        }
        match trailer.find("Prev") {
            Some(previous) if previous.kind == Kind::Int && previous.num >= 0 => Some(Some(previous.num as u64)),
            _ => Some(None),
        }
    }

    fn open(&mut self) -> bool {
        const WORD: &[u8] = b"startxref";
        if self.size < WORD.len() {
            return self.no("the file does not end with startxref");
        }
        let tail = self.size.saturating_sub(2048);
        let mut found = None;
        for i in (tail..=self.size - WORD.len()).rev() {
            // the last startxref of the file
            if self.src.starts_with(i, WORD) {
                found = Some(i);
                break;
            }
        }
        let Some(found) = found else { return self.no("the file does not end with startxref") };
        let mut lex = self.lexer(found + WORD.len());
        let at = lex.unsigned();
        let after = lex.pos();
        let Some(mut at) = at else { return self.no("startxref is not followed by a place in the file") };
        // THE LAST STARTXREF MUST BE THE LAST REVISION'S. A file saved by appending (an incremental update) and then cut
        //  short, or damaged in what was appended, still holds the startxref of the revision before - whole, and stating
        //  that revision's page count. An object that ends after it says something was appended and did not finish: a
        //  "no", not the older count. (Bytes after it that are no object - padding, a cut inside the first one - change
        //  nothing.)
        let mut i = after;
        while i + 6 <= self.size {
            if self.src.starts_with(i, b"endobj") {
                return self.no("the file's last revision is cut short or damaged");
            }
            i += 1;
        }

        let mut seen: HashSet<u64> = HashSet::new();
        loop {
            if !seen.insert(at) {
                break; // a /Prev that leads back to a section already read: what was read stands
            }
            if seen.len() > MAX_SECTIONS {
                return self.no("the cross-reference has more sections than this reads");
            }
            match self.section(at) {
                None => return false,
                Some(None) => break,
                Some(Some(prev)) => at = prev,
            }
        }
        if self.have_root { true } else { self.no("the trailer names no /Root") }
    }

    /// The object stream of this number is inflated and held.
    fn object_stream(&mut self, number: u32) -> bool {
        if self.packed.contains_key(&number) {
            return true;
        }
        if self.encrypted {
            // streams are what encryption covers; dictionaries outside them stay readable (numbers, names, references)
            return self.no("the PDF is encrypted, and its page tree lies in a compressed part that is not decrypted here");
        }
        let place = match self.table.get(&number) {
            Some(entry) if entry.kind == 1 => entry.a,
            _ => return self.no("an object stream is not where the cross-reference says"),
        };
        let Some((dict, after)) = self.object_at(place, false, number) else { return false };
        let data = if dict.kind == Kind::Dict { self.stream_bytes(after, &dict) } else { None };
        let Some(data) = data else { return self.no("an object stream could not be read") };
        let (count, first) = match (self.int(&dict, "N"), self.int(&dict, "First")) {
            (Some(count), Some(first))
                if count >= 0 && first >= 0 && first as u64 <= data.len() as u64 && count as u64 <= MAX_OBJECTS as u64 =>
            {
                (count as usize, first as usize)
            }
            _ => return self.no("an object stream's own index is damaged"),
        };
        let mut index = Vec::new();
        {
            let mut memory = Memory::new(&data);
            let mut head = Lexer::new(&mut memory, first, 0); // the index stands before first, and only there
            for _ in 0..count {
                match (head.unsigned(), head.unsigned()) {
                    (Some(n), Some(offset)) if n <= 0xFFFF_FFFF && offset <= data.len() as u64 => {
                        if index.len() == index.capacity() && index.try_reserve(index.len().max(64)).is_err() {
                            self.exhausted = true;
                            return false;
                        }
                        index.push((n as u32, offset as usize));
                    }
                    _ => return self.no("an object stream's own index is damaged"),
                }
            }
        }
        if self.packed_bytes + data.len() > MAX_PACKED {
            self.packed.clear();
            self.packed_bytes = 0;
        }
        self.packed_bytes += data.len();
        self.packed.insert(number, Packed { data, index, first });
        true
    }

    /// The object of this number.
    fn load(&mut self, number: u32) -> Option<Value> {
        let place = match self.table.get(&number) {
            Some(entry) if entry.kind != 0 => *entry,
            _ => return self.none("an object that is needed is not in the cross-reference"),
        };
        if place.kind == 1 {
            return self.object_at(place.a, false, number).map(|(v, _)| v);
        }
        if place.a > 0xFFFF_FFFF {
            return self.none("an object stream is not where the cross-reference says");
        }
        let stream = place.a as u32;
        if !self.object_stream(stream) {
            return None;
        }
        let read: Result<Result<Value, Unread>, &'static str> = match self.packed.get(&stream) {
            None => Err("an object stream is not where the cross-reference says"),
            Some(packed) => {
                let mut i = place.b as usize;
                if place.b >= packed.index.len() as u64 || packed.index[i].0 != number {
                    // the index the cross-reference gave is off: look the number up
                    i = packed.index.iter().position(|one| one.0 == number).unwrap_or(packed.index.len());
                }
                if i == packed.index.len() {
                    Err("an object is not in the object stream the cross-reference names")
                } else {
                    let at = packed.first + packed.index[i].1;
                    if at >= packed.data.len() {
                        Err("an object stream's own index is damaged")
                    } else {
                        let mut memory = Memory::new(&packed.data);
                        Ok(Lexer::new(&mut memory, packed.data.len(), at).parse())
                    }
                }
            }
        };
        match read {
            Err(text) => self.none(text),
            Ok(read) => match self.value_of(read) {
                Some(v) => Some(v),
                None => self.none("an object in an object stream could not be read"),
            },
        }
    }

    /// What node states of the three things a page inherits, written over what came down to it.
    fn inherit(&mut self, node: &Value, down: &mut Inherited) -> bool {
        for (key, slot) in [("MediaBox", &mut down.media_box), ("CropBox", &mut down.crop_box), ("Rotate", &mut down.rotate)] {
            let Some(got) = self.resolve(node.find(key)) else { return false };
            if let Some(v) = got.get()
                && v.kind != Kind::Null
            {
                *slot = v.clone();
            }
        }
        true
    }

    fn boxes_of(&mut self, page: &Value, from: &Inherited) -> bool {
        const KEYS: [&str; BOX_COUNT] = ["MediaBox", "CropBox", "TrimBox", "BleedBox", "ArtBox"];
        const NOT_FOUR: &str = "a box of the page is not four numbers";
        for (i, key) in KEYS.iter().enumerate() {
            let Some(got) = self.resolve(page.find(key)) else { return false };
            let v = match got.get() {
                Some(v) if v.kind != Kind::Null => Some(v),
                // only the media and crop boxes come down the tree
                _ if i == MEDIA => Some(&from.media_box),
                _ if i == CROP => Some(&from.crop_box),
                _ => None,
            };
            let v = v.filter(|v| v.kind != Kind::Null);
            self.out.boxes.stated[i] = v.is_some();
            let Some(v) = v else { continue };
            if v.kind != Kind::Array || v.items.len() != 4 {
                return self.no(NOT_FOUR);
            }
            for k in 0..4 {
                let number = match self.resolve(Some(&v.items[k])) {
                    Some(one) => match one.get() {
                        Some(one) if one.kind == Kind::Int || one.kind == Kind::Real => Some(one.real),
                        _ => None,
                    },
                    None => None,
                };
                let Some(number) = number else { return self.no(NOT_FOUR) };
                self.out.boxes.boxes[i][k] = number;
            }
        }
        let Some(rotate) = self.resolve(page.find("Rotate")) else { return false };
        let Some(unit) = self.resolve(page.find("UserUnit")) else { return false };
        let rotate = match rotate.get() {
            Some(r) if r.kind != Kind::Null => r,
            _ => &from.rotate,
        };
        // As a viewer takes it: a multiple of 90 brought into 0, 90, 180 or 270; anything else counts for nothing.
        self.out.boxes.rotate =
            if rotate.kind == Kind::Int && rotate.num % 90 == 0 { (((rotate.num % 360) + 360) % 360) as i32 } else { 0 };
        self.out.boxes.user_unit = match unit.get() {
            Some(u) if (u.kind == Kind::Int || u.kind == Kind::Real) && u.real > 0.0 => u.real,
            _ => 1.0,
        };
        true
    }

    /// One entry for this page: what /PieceInfo /InDesign says of it, or an empty one.
    fn source_of(&mut self, page: &Value) -> bool {
        self.out.sources.push(SourcePage::default());
        let Some(piece) = self.resolve(page.find("PieceInfo")) else { return false };
        let Some(piece) = piece.get().filter(|p| p.kind == Kind::Dict) else { return true };
        let Some(in_design) = self.resolve(piece.find("InDesign")) else { return false };
        let Some(in_design) = in_design.get().filter(|d| d.kind == Kind::Dict) else { return true };
        let Some(list) = self.resolve(in_design.find("PageUIDList")) else { return false };
        let mut entry = SourcePage::default();
        if let Some(list) = list.get()
            && list.kind == Kind::Dict
        {
            // << /0 263 /1 264 >>: the keys number the InDesign pages on this one
            let mut found: Vec<(i64, u32)> = Vec::new();
            for (key, item) in list.keys.iter().zip(list.items.iter()) {
                let Some(one) = self.resolve(Some(item)) else { return false };
                if let Some(one) = one.get()
                    && one.kind == Kind::Int
                    && (0..=0xFFFF_FFFF).contains(&one.num)
                {
                    found.push((leading_number(key), one.num as u32));
                }
            }
            found.sort_unstable();
            entry.page_uids = found.into_iter().map(|(_, uid)| uid).collect();
        }
        for (key, which) in [("DocumentID", 0), ("OriginalDocumentID", 1)] {
            let Some(id) = self.resolve(in_design.find(key)) else { return false };
            if let Some(id) = id.get()
                && id.kind == Kind::String
            {
                let id = text(&id.text);
                if which == 0 { entry.document_id = id } else { entry.original_document_id = id }
            }
        }
        self.copied = self
            .copied
            .saturating_add(entry.page_uids.len() * 4 + entry.document_id.len() + entry.original_document_id.len());
        if self.copied > MAX_SOURCE_BYTES {
            return self.no("the pages' records come to more than this reads");
        }
        if let Some(last) = self.out.sources.last_mut() {
            *last = entry;
        }
        true
    }

    /// A page reached, the index-th in page order (from 1).
    fn on_page(&mut self, index: i64, page: &Value, from: &Inherited) -> bool {
        match self.ask {
            Ask::Boxes(wanted) => {
                if index == i64::from(wanted) {
                    self.boxes_of(page, from)
                } else {
                    true
                }
            }
            Ask::Sources => self.source_of(page),
            Ask::Count => true,
        }
    }

    /// One node: a page is counted and handed on; an inner node is opened at the end of the path.
    fn enter(&mut self, walk: &mut Walk, number: u32, node: &Value, from: &Inherited) -> bool {
        if node.kind != Kind::Dict {
            return self.no("a node of the page tree is not a dictionary");
        }
        let Some(kids) = self.resolve(node.find("Kids")) else { return false };
        let kids = kids.get();
        let kind = node.find("Type").filter(|t| t.is_name("Pages") || t.is_name("Page"));
        let inner = match kind {
            Some(kind) => kind.is_name("Pages"),
            None => kids.is_some_and(|k| k.kind == Kind::Array),
        };
        if !inner {
            // a page - and one named twice is two pages, as /Count counts it
            walk.pages += 1;
            if walk.pages > MAX_OBJECTS as i64 {
                return self.no("the page tree holds more pages than this reads");
            }
            if walk.pages > walk.declared {
                return self.no("the page tree holds more pages than /Count says");
            }
            return self.on_page(walk.pages, node, from);
        }
        if !walk.seen.insert(number) {
            return self.no("the page tree comes back to a node it has been through");
        }
        // Two nodes that name one /Kids array would read its pages twice, and N such nodes N times: pages without end
        // from a small file (each read again from the file). A page named twice is still two pages; an array twice is not.
        if let Some(array) = node.find("Kids").filter(|k| k.kind == Kind::Ref)
            && !walk.kids_seen.insert(array.num as u32)
        {
            return self.no("two nodes of the page tree share one /Kids array");
        }
        let Some(kids) = kids.filter(|k| k.kind == Kind::Array) else {
            return self.no("a node of the page tree has no /Kids");
        };
        if walk.seen.len() > MAX_OBJECTS || walk.path.len() >= MAX_NESTING {
            return self.no("the page tree has more nodes than this reads");
        }
        let mut frame = Frame { kids: kids.clone(), next: 0, down: from.clone() };
        let ok = if matches!(self.ask, Ask::Boxes(_)) { self.inherit(node, &mut frame.down) } else { true };
        walk.path.push(frame);
        ok
    }

    /// Walks the page tree in page order: counts its pages against declared, and hands each to on_page.
    fn walk(&mut self, root_number: u32, root: &Value, declared: i64) -> bool {
        let mut walk = Walk { path: Vec::new(), seen: HashSet::new(), kids_seen: HashSet::new(), leaves: HashMap::new(), pages: 0, declared };
        if !self.enter(&mut walk, root_number, root, &Inherited::default()) {
            return false;
        }
        while let Some(top) = walk.path.last_mut() {
            if top.next >= top.kids.items.len() {
                walk.path.pop();
                continue;
            }
            let kid = &top.kids.items[top.next];
            top.next += 1;
            if kid.kind != Kind::Ref {
                return self.no("a kid of the page tree is not a reference");
            }
            let number = kid.num as u32;
            let from = top.down.clone(); // a copy: enter may lengthen the path
            // (a page named K times was read from the file K times: one 1 MB page named 100,000 times - 600 KB of
            // /Kids - parsed 100 GB on InDesign's thread)
            let node = match walk.leaves.get(&number) {
                Some(page) => Rc::clone(page),
                None => match self.load(number) {
                    Some(node) => Rc::new(node),
                    None => return false,
                },
            };
            let pages = walk.pages;
            if !self.enter(&mut walk, number, &node, &from) {
                return false;
            }
            if walk.pages > pages {
                walk.leaves.entry(number).or_insert(node);
            }
        }
        if walk.pages == declared { true } else { self.no("the page tree holds fewer pages than /Count says") }
    }

    fn count_with(&mut self, shift: u64) -> bool {
        self.shift = shift;
        self.table.clear();
        self.packed.clear();
        self.packed_bytes = 0;
        self.have_root = false;
        self.encrypted = false;
        self.indirection = 0;
        self.why.clear();
        self.out = Answer::default();
        self.copied = 0;

        if !self.open() {
            return false;
        }
        let catalog = match self.load(self.root) {
            Some(catalog) if catalog.kind == Kind::Dict => catalog,
            _ => return self.no("the catalog could not be read"),
        };
        let root_number = match catalog.find("Pages") {
            Some(pages) if pages.kind == Kind::Ref => pages.num as u32,
            _ => return self.no("the catalog names no /Pages"),
        };
        let root = match self.load(root_number) {
            Some(root) if root.kind == Kind::Dict => root,
            _ => return self.no("the root of the page tree could not be read"),
        };
        let Some(declared) = self.int(&root, "Count") else { return self.no("the page tree states no /Count") };
        if !(1..=0x7FFF_FFFF).contains(&declared) {
            return self.no("/Count is not a number of pages");
        }
        if let Ask::Boxes(page) = self.ask {
            if page < 1 {
                return self.no("pages are counted from 1");
            }
            if i64::from(page) > declared {
                return self.no(&format!("the PDF has {declared} page(s): there is no page {page}"));
            }
        }
        if self.ask == Ask::Sources && self.encrypted {
            return self.no("the PDF is encrypted, and what InDesign wrote into it is text, which is not decrypted here");
        }
        if !self.walk(root_number, &root, declared) {
            return false;
        }
        self.out.count = declared as i32;
        true
    }

    /// The answer to what was asked, or why there is none.
    pub fn answer(mut self) -> Result<Answer, String> {
        const MEMORY: &str = "the file asks for more memory than there is";
        // %PDF- may stand a little way in (a file with bytes put before it still opens everywhere), and then the offsets
        // in the file count either from the file's first byte or from the header - nothing says which. Both are tried;
        // a wrong one cannot pass, since every offset must land on the very object the cross-reference names.
        let mut header = None;
        let mut i = 0;
        while i + 5 <= self.size && i < 1024 {
            if self.src.starts_with(i, b"%PDF-") {
                header = Some(i);
                break;
            }
            i += 1;
        }
        let Some(header) = header else { return Err("the file does not begin with %PDF-".to_owned()) };
        // (Memory that ran out ends the reading whatever came of it: what was read past that point was read short.)
        let counted = self.count_with(0);
        if self.exhausted {
            return Err(MEMORY.to_owned());
        }
        if counted {
            return Ok(self.out);
        }
        let first = std::mem::take(&mut self.why);
        let counted = header > 0 && self.count_with(header as u64);
        if self.exhausted {
            return Err(MEMORY.to_owned());
        }
        if counted {
            return Ok(self.out);
        }
        Err(if first.is_empty() { "the file's structure could not be followed".to_owned() } else { first })
    }
}
