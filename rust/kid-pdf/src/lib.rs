//! A PDF's page count, page boxes and InDesign's own page records, read from the file's own structure.
//!
//! WHAT IT READS, AND NOTHING MORE. The cross-reference table or stream (with /Prev, and a hybrid file's /XRefStm),
//! object streams, FlateDecode with its predictors, and the page tree. No content streams, no fonts, no images, no
//! drawing. It is not a PDF library and is not meant to grow into one.
//!
//! IT ANSWERS ONLY WHEN TWO COUNTS AGREE: the root's /Count, and the leaves found by walking /Kids. Everything else is
//! a "no" with the reason - an encrypted file, a cross-reference that does not lead where it says, a filter not decoded
//! here, a tree that loops - and the caller asks InDesign's importer as before.
//!
//! This is the plug-in's KIDMCPPdfRead, moved from C++ (2026-11-23): the same answers and the same words, held against
//! the C++ over the fixtures, the corpus and damaged files before the C++ went. No unsafe code and no other crate.
//! A file on disk is read in blocks as they are asked for - not whole, and not mapped.

#![forbid(unsafe_code)]

mod inflate;
mod reader;
mod source;
mod syntax;

use std::path::Path;

pub use reader::{BOX_COUNT, PageBoxes, SourcePage};
use reader::{Answer, Ask, Reader};
use source::{Blocks, Memory, Part, Source};

const NOT_READ: &str = "the file could not be read to its end";

fn ask_source<S: Source + ?Sized>(src: &mut S, ask: Ask) -> Result<Answer, String> {
    let answer = Reader::new(src, ask).answer();
    if src.failed() {
        return Err(NOT_READ.to_owned());
    }
    answer
}

fn ask_memory(data: &[u8], ask: Ask) -> Result<Answer, String> {
    if data.is_empty() {
        return Err("the file is empty".to_owned());
    }
    ask_source(&mut Memory::new(data), ask)
}

fn ask_file(path: &Path, ask: Ask) -> Result<Answer, String> {
    ask_source(&mut Blocks::open(path)?, ask)
}

/// How many pages the PDF in memory has: Ok when /Count and the walked page tree agree.
pub fn page_count(data: &[u8]) -> Result<i32, String> {
    ask_memory(data, Ask::Count).map(|a| a.count)
}

/// How many pages the PDF at path has.
pub fn page_count_file(path: &Path) -> Result<i32, String> {
    ask_file(path, Ask::Count).map(|a| a.count)
}

/// The boxes of one page (from 1). The media box, the crop box and the rotation are inherited down the page tree; the
/// trim, bleed and art boxes are the page's own or absent.
pub fn page_boxes(data: &[u8], page: i32) -> Result<PageBoxes, String> {
    ask_memory(data, Ask::Boxes(page)).map(|a| a.boxes)
}

pub fn page_boxes_file(path: &Path, page: i32) -> Result<PageBoxes, String> {
    ask_file(path, Ask::Boxes(page)).map(|a| a.boxes)
}

/// One entry for every page of the PDF, in page order: what InDesign wrote into it about where the page came from.
/// A page that carries nothing of InDesign's gets an empty entry - that is an answer, not a refusal.
pub fn source_pages(data: &[u8]) -> Result<Vec<SourcePage>, String> {
    ask_memory(data, Ask::Sources).map(|a| a.sources)
}

pub fn source_pages_file(path: &Path) -> Result<Vec<SourcePage>, String> {
    ask_file(path, Ask::Sources).map(|a| a.sources)
}

fn inflated(result: Result<Vec<u8>, inflate::Refused>) -> Result<Vec<u8>, String> {
    match result {
        Ok(out) => Ok(out),
        Err(inflate::Refused::Stream(text)) => Err(text.to_owned()),
        Err(inflate::Refused::Memory) => Err("there is not the memory to hold what it inflates to".to_owned()),
    }
}

/// Inflates a zlib stream (RFC 1950 around RFC 1951) - what a PDF calls FlateDecode. Strict: the header, every block
/// and the Adler-32 at the end must be right. max_out: the most bytes the answer may grow to; a stream that would pass
/// it is refused, not cut.
pub fn inflate(data: &[u8], max_out: usize) -> Result<Vec<u8>, String> {
    inflated(inflate::inflate(&mut Memory::new(data), max_out))
}

/// Inflates the zlib stream that begins at byte offset of the file at path. length: how many bytes of the file may
/// belong to the stream; 0 - all that follow offset.
pub fn inflate_file(path: &Path, offset: u64, length: u64, max_out: usize) -> Result<Vec<u8>, String> {
    let mut file = Blocks::open(path)?;
    let size = file.len() as u64;
    if offset >= size {
        return Err("the file ends before the byte the stream is said to begin at".to_owned());
    }
    let rest = size - offset;
    if length > rest {
        return Err("the file ends before the stream's stated length does".to_owned());
    }
    let take = if length != 0 { length } else { rest };
    let result = inflate::inflate(&mut Part::new(&mut file, offset as usize, take as usize), max_out);
    if file.failed() {
        return Err(NOT_READ.to_owned());
    }
    inflated(result)
}
