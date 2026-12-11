//! Where the bytes come from: a slice in memory, or a file read a block at a time.
//!
//! The reader asks for one byte at a place, far more often near the place it asked for last. A file is not read whole
//! and not mapped: a PDF of gigabytes is answered from its cross-reference and its page tree, a few blocks of it, and a
//! read that fails (a network drive gone, a bad sector) is a value here - `failed` - where a mapped file raises it as an
//! exception in whatever code touched the page.

use std::fs::File;
use std::os::windows::fs::{FileExt, OpenOptionsExt};
use std::path::Path;

/// Bytes at places, of a known length.
pub trait Source {
    /// How many bytes there are.
    fn len(&self) -> usize;

    /// The byte at pos. None past the end - and, for a file, when it could not be read (`failed` then says so).
    fn byte(&mut self, pos: usize) -> Option<u8>;

    /// A read failed: what was answered since is not to be trusted, and the caller says the file could not be read.
    fn failed(&self) -> bool {
        false
    }

    /// Whether the bytes at pos are exactly these.
    fn starts_with(&mut self, pos: usize, bytes: &[u8]) -> bool {
        if self.len() < pos || self.len() - pos < bytes.len() {
            return false;
        }
        for (i, want) in bytes.iter().enumerate() {
            if self.byte(pos + i) != Some(*want) {
                return false;
            }
        }
        true
    }
}

/// A file already in memory.
pub struct Memory<'a> {
    data: &'a [u8],
}

impl<'a> Memory<'a> {
    pub fn new(data: &'a [u8]) -> Self {
        Memory { data }
    }
}

impl Source for Memory<'_> {
    fn len(&self) -> usize {
        self.data.len()
    }

    fn byte(&mut self, pos: usize) -> Option<u8> {
        self.data.get(pos).copied()
    }
}

const BLOCK: usize = 64 * 1024;
const MOST_BLOCKS: usize = 1024; // 64 MB held at most: past it everything held is let go and read again when asked for

/// A file on disk, read in blocks as they are asked for.
pub struct Blocks {
    file: File,
    size: usize,
    held: Vec<Option<Box<[u8]>>>, // by block number
    holding: usize,
    failed: bool,
}

impl Blocks {
    /// Opens the file for reading, sharing it with whoever else has it open (InDesign may: the PDF is placed).
    pub fn open(path: &Path) -> Result<Blocks, String> {
        const SHARE_ALL: u32 = 0x1 | 0x2 | 0x4; // FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE
        let file = std::fs::OpenOptions::new()
            .read(true)
            .share_mode(SHARE_ALL)
            .open(path)
            .map_err(|_| "the file could not be opened".to_owned())?;
        let size = file.metadata().map(|m| m.len()).unwrap_or(0);
        if size == 0 {
            return Err("the file is empty".to_owned());
        }
        let size = usize::try_from(size).map_err(|_| "the file could not be opened".to_owned())?;
        let count = size.div_ceil(BLOCK);
        let mut held = Vec::new();
        if held.try_reserve_exact(count).is_err() {
            return Err("the file asks for more memory than there is".to_owned());
        }
        held.resize_with(count, || None);
        Ok(Blocks { file, size, held, holding: 0, failed: false })
    }

    fn load(&mut self, index: usize) -> bool {
        if self.holding >= MOST_BLOCKS {
            for slot in self.held.iter_mut() {
                *slot = None;
            }
            self.holding = 0;
        }
        let start = index * BLOCK;
        let want = BLOCK.min(self.size - start);
        let mut block = Vec::new();
        if block.try_reserve_exact(want).is_err() {
            return false;
        }
        block.resize(want, 0u8);
        let mut got = 0;
        while got < want {
            match self.file.seek_read(&mut block[got..], (start + got) as u64) {
                Ok(0) | Err(_) => return false, // shorter than its size said, or not readable
                Ok(n) => got += n,
            }
        }
        self.held[index] = Some(block.into_boxed_slice());
        self.holding += 1;
        true
    }
}

impl Source for Blocks {
    fn len(&self) -> usize {
        self.size
    }

    fn byte(&mut self, pos: usize) -> Option<u8> {
        if pos >= self.size || self.failed {
            return None;
        }
        let index = pos / BLOCK;
        if self.held[index].is_none() && !self.load(index) {
            self.failed = true;
            return None;
        }
        self.held[index].as_ref().map(|block| block[pos % BLOCK])
    }

    fn failed(&self) -> bool {
        self.failed
    }
}

/// A part of another source: bytes [start, start + len) of it, as a source of its own.
pub struct Part<'a, S: Source + ?Sized> {
    inner: &'a mut S,
    start: usize,
    len: usize,
}

impl<'a, S: Source + ?Sized> Part<'a, S> {
    /// The part must lie inside inner; what does not is cut off.
    pub fn new(inner: &'a mut S, start: usize, len: usize) -> Self {
        let total = inner.len();
        let start = start.min(total);
        let len = len.min(total - start);
        Part { inner, start, len }
    }
}

impl<S: Source + ?Sized> Source for Part<'_, S> {
    fn len(&self) -> usize {
        self.len
    }

    fn byte(&mut self, pos: usize) -> Option<u8> {
        if pos >= self.len {
            return None;
        }
        self.inner.byte(self.start + pos)
    }

    fn failed(&self) -> bool {
        self.inner.failed()
    }
}
