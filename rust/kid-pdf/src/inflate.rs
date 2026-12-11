//! Inflate (RFC 1951) inside a zlib stream (RFC 1950) - what a PDF calls FlateDecode - one bit at a time. The streams
//! read here are cross-references and object streams, not page contents, so plain beats fast. Strict: the header,
//! every block and the Adler-32 at the end must be right.

use crate::source::Source;

/// Why a stream was refused.
pub enum Refused {
    /// The stream itself is wrong; the words say how.
    Stream(&'static str),
    /// There was not the memory to hold what it inflates to.
    Memory,
}

fn no<T>(text: &'static str) -> Result<T, Refused> {
    Err(Refused::Stream(text))
}

/// One more byte on out, or Memory when out cannot grow.
fn push(out: &mut Vec<u8>, byte: u8) -> Result<(), Refused> {
    if out.len() == out.capacity() {
        let more = out.len().clamp(4096, 16 * 1024 * 1024);
        if out.try_reserve(more).is_err() {
            return Err(Refused::Memory);
        }
    }
    out.push(byte);
    Ok(())
}

struct Bits<'a, S: Source + ?Sized> {
    src: &'a mut S,
    n: usize,
    pos: usize,
    hold: u32,
    held: u32,
}

impl<S: Source + ?Sized> Bits<'_, S> {
    /// The next need bits (0 to 16), low bit first. None at the end of the input.
    fn take(&mut self, need: u32) -> Option<u32> {
        while self.held < need {
            if self.pos >= self.n {
                return None;
            }
            let byte = self.src.byte(self.pos)?;
            self.pos += 1;
            self.hold |= u32::from(byte) << self.held;
            self.held += 8;
        }
        let v = self.hold & ((1u32 << need) - 1);
        self.hold >>= need;
        self.held -= need;
        Some(v)
    }
}

/// A canonical Huffman code: how many codes of each length, and the symbols in code order.
struct Huffman {
    count: [u16; 16],
    symbol: [u16; 288],
}

impl Huffman {
    fn new() -> Huffman {
        Huffman { count: [0; 16], symbol: [0; 288] }
    }

    /// Builds the code for the symbols from their lengths (each 0 to 15).
    /// 0 for a complete code, negative for an over-subscribed one, positive for an incomplete one.
    fn build(&mut self, length: &[u16]) -> i32 {
        let n = length.len();
        self.count = [0; 16];
        for &len in length {
            self.count[usize::from(len)] += 1;
        }
        if usize::from(self.count[0]) == n {
            return 0; // no codes at all: complete, and decode will refuse every bit
        }
        let mut left: i32 = 1;
        for &count in &self.count[1..=15] {
            left <<= 1;
            left -= i32::from(count);
            if left < 0 {
                return left;
            }
        }
        let mut offs = [0u16; 16];
        for len in 1..15 {
            offs[len + 1] = offs[len] + self.count[len];
        }
        for (s, &len) in length.iter().enumerate() {
            if len != 0 {
                let at = usize::from(offs[usize::from(len)]);
                self.symbol[at] = s as u16;
                offs[usize::from(len)] += 1;
            }
        }
        left
    }

    fn decode<S: Source + ?Sized>(&self, b: &mut Bits<S>) -> Option<i32> {
        let (mut code, mut first, mut index) = (0i32, 0i32, 0i32);
        for len in 1..=15 {
            code |= b.take(1)? as i32;
            let count = i32::from(self.count[len]);
            if code - count < first {
                return Some(i32::from(self.symbol[(index + (code - first)) as usize]));
            }
            index += count;
            first += count;
            first <<= 1;
            code <<= 1;
        }
        None // no code of any length reads like this
    }
}

const LEN_BASE: [u16; 29] =
    [3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258];
const LEN_EXTRA: [u32; 29] = [0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0];
const DIST_BASE: [u16; 30] = [
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193,
    12289, 16385, 24577,
];
const DIST_EXTRA: [u32; 30] =
    [0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13];

/// The literals and matches of one compressed block, up to its end-of-block code.
fn codes<S: Source + ?Sized>(
    b: &mut Bits<S>,
    lencode: &Huffman,
    distcode: &Huffman,
    max_out: usize,
    out: &mut Vec<u8>,
) -> Result<(), Refused> {
    loop {
        let Some(mut symbol) = lencode.decode(b) else { return no("a code that is none of the block's") };
        if symbol < 256 {
            if out.len() >= max_out {
                return no("it inflates past the size allowed");
            }
            push(out, symbol as u8)?;
            continue;
        }
        if symbol == 256 {
            return Ok(());
        }
        symbol -= 257;
        if symbol >= 29 {
            return no("a length code that does not exist");
        }
        let Some(extra) = b.take(LEN_EXTRA[symbol as usize]) else { return no("it ends inside a block") };
        let len = usize::from(LEN_BASE[symbol as usize]) + extra as usize;
        let Some(dsym) = distcode.decode(b) else { return no("a distance code that is none of the block's") };
        if dsym >= 30 {
            return no("a distance code that does not exist");
        }
        let Some(extra) = b.take(DIST_EXTRA[dsym as usize]) else { return no("it ends inside a block") };
        let dist = usize::from(DIST_BASE[dsym as usize]) + extra as usize;
        if dist > out.len() {
            return no("a match that reaches back before the start");
        }
        if len > max_out - out.len() {
            return no("it inflates past the size allowed");
        }
        let at = out.len();
        for i in 0..len {
            // byte by byte: a match may run into what it is writing
            let byte = out[at - dist + i];
            push(out, byte)?;
        }
    }
}

fn stored_block<S: Source + ?Sized>(b: &mut Bits<S>, max_out: usize, out: &mut Vec<u8>) -> Result<(), Refused> {
    b.hold = 0; // a stored block starts at the next whole byte
    b.held = 0;
    if b.n - b.pos < 4 {
        return no("it ends inside a block");
    }
    let mut head = [0usize; 4];
    for (i, slot) in head.iter_mut().enumerate() {
        match b.src.byte(b.pos + i) {
            Some(byte) => *slot = usize::from(byte),
            None => return no("it ends inside a block"),
        }
    }
    let len = head[0] | (head[1] << 8);
    let inverse = head[2] | (head[3] << 8);
    b.pos += 4;
    if len != (!inverse & 0xFFFF) {
        return no("a stored block whose two lengths disagree");
    }
    if b.n - b.pos < len {
        return no("it ends inside a block");
    }
    if len > max_out - out.len() {
        return no("it inflates past the size allowed");
    }
    for i in 0..len {
        match b.src.byte(b.pos + i) {
            Some(byte) => push(out, byte)?,
            None => return no("it ends inside a block"),
        }
    }
    b.pos += len;
    Ok(())
}

fn fixed_block<S: Source + ?Sized>(b: &mut Bits<S>, max_out: usize, out: &mut Vec<u8>) -> Result<(), Refused> {
    let mut lengths = [0u16; 288];
    for (s, slot) in lengths.iter_mut().enumerate() {
        *slot = match s {
            0..144 => 8,
            144..256 => 9,
            256..280 => 7,
            _ => 8,
        };
    }
    let mut lencode = Huffman::new();
    let mut distcode = Huffman::new();
    lencode.build(&lengths);
    distcode.build(&[5u16; 30]);
    codes(b, &lencode, &distcode, max_out, out)
}

fn dynamic_block<S: Source + ?Sized>(b: &mut Bits<S>, max_out: usize, out: &mut Vec<u8>) -> Result<(), Refused> {
    const ORDER: [usize; 19] = [16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15];
    let Some(v) = b.take(5) else { return no("it ends inside a block") };
    let nlen = v as usize + 257;
    let Some(v) = b.take(5) else { return no("it ends inside a block") };
    let ndist = v as usize + 1;
    let Some(v) = b.take(4) else { return no("it ends inside a block") };
    let ncode = v as usize + 4;
    if nlen > 286 || ndist > 30 {
        return no("a block with more codes than there are");
    }

    let mut lengths = [0u16; 320];
    for &slot in ORDER.iter().take(ncode) {
        let Some(v) = b.take(3) else { return no("it ends inside a block") };
        lengths[slot] = v as u16;
    }
    for &slot in ORDER.iter().skip(ncode) {
        lengths[slot] = 0;
    }
    let mut lencode = Huffman::new();
    let mut distcode = Huffman::new();
    if lencode.build(&lengths[..19]) != 0 {
        return no("a block whose code lengths are not a whole code");
    }

    let mut index = 0usize;
    while index < nlen + ndist {
        let Some(symbol) = lencode.decode(b) else { return no("a code length that is none of the block's") };
        if symbol < 16 {
            lengths[index] = symbol as u16;
            index += 1;
            continue;
        }
        let mut len = 0u16;
        
        let repeat = if symbol == 16 {
            if index == 0 {
                return no("a repeat with nothing to repeat");
            }
            len = lengths[index - 1];
            let Some(v) = b.take(2) else { return no("it ends inside a block") };
            3 + v as usize
        } else if symbol == 17 {
            let Some(v) = b.take(3) else { return no("it ends inside a block") };
            3 + v as usize
        } else {
            let Some(v) = b.take(7) else { return no("it ends inside a block") };
            11 + v as usize
        };
        if index + repeat > nlen + ndist {
            return no("code lengths that run past their count");
        }
        for _ in 0..repeat {
            lengths[index] = len;
            index += 1;
        }
    }
    if lengths[256] == 0 {
        return no("a block with no end code");
    }

    // An incomplete code is allowed only when it is a single code.
    let err = lencode.build(&lengths[..nlen]);
    if err != 0 && (err < 0 || nlen != usize::from(lencode.count[0]) + usize::from(lencode.count[1])) {
        return no("a block whose literal code is not a whole code");
    }
    let err = distcode.build(&lengths[nlen..nlen + ndist]);
    if err != 0 && (err < 0 || ndist != usize::from(distcode.count[0]) + usize::from(distcode.count[1])) {
        return no("a block whose distance code is not a whole code");
    }
    codes(b, &lencode, &distcode, max_out, out)
}

fn adler32(data: &[u8]) -> u32 {
    let (mut a, mut b) = (1u32, 0u32);
    for chunk in data.chunks(5552) {
        // as many as fit before the sums overflow
        for &byte in chunk {
            a += u32::from(byte);
            b += a;
        }
        a %= 65521;
        b %= 65521;
    }
    (b << 16) | a
}

/// Inflates the zlib stream that is the whole of src - bytes after the stream's own end are not read as part of it.
/// max_out: the most bytes the answer may grow to; a stream that would pass it is refused, not cut.
pub fn inflate<S: Source + ?Sized>(src: &mut S, max_out: usize) -> Result<Vec<u8>, Refused> {
    let n = src.len();
    let (first, second) = match (src.byte(0), src.byte(1)) {
        (Some(first), Some(second)) if n >= 2 => (first, second),
        _ => return no("it does not begin as a zlib stream"),
    };
    if (first & 0x0F) != 8 || (first >> 4) > 7 || ((u32::from(first) << 8) | u32::from(second)) % 31 != 0 {
        return no("it does not begin as a zlib stream");
    }
    if second & 0x20 != 0 {
        return no("it needs a preset dictionary");
    }
    let mut out = Vec::new();
    // (The two header bytes stand before the bits: the bits count their places from the byte after them.)
    let mut b = Bits { src, n, pos: 2, hold: 0, held: 0 };
    loop {
        let (Some(last), Some(kind)) = (b.take(1), b.take(2)) else { return no("it ends before its last block") };
        match kind {
            0 => stored_block(&mut b, max_out, &mut out)?,
            1 => fixed_block(&mut b, max_out, &mut out)?,
            2 => dynamic_block(&mut b, max_out, &mut out)?,
            _ => return no("a block of a kind that does not exist"),
        }
        if last != 0 {
            break;
        }
    }
    // The checksum of what came out stands in the four bytes after the last block, high byte first.
    if b.n - b.pos < 4 {
        return no("it ends before its checksum");
    }
    let mut stated = 0u32;
    for i in 0..4 {
        match b.src.byte(b.pos + i) {
            Some(byte) => stated = (stated << 8) | u32::from(byte),
            None => return no("it ends before its checksum"),
        }
    }
    if stated != adler32(&out) {
        return no("its checksum does not match what came out");
    }
    Ok(out)
}
