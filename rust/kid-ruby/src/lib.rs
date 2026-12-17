//! The ruby tool's notation: HTML5 ruby and rt markup, built from what a paragraph holds and parsed back into what to
//! apply to it. Why this notation, and what was measured to arrive at it, is in the plug-in's KIDMCPRubyMarkup.h; this is
//! the mechanics - the C++ the plug-in had until 2026-11-24, moved line for line: the same answers and the same words.
//!
//! Every message built here is ASCII. Document text passes through as bytes and is never inspected as anything else -
//! which is also why nothing here needs it to be valid UTF-8, or to know Japanese.
//!
//! No unsafe code, no other crate.

#![forbid(unsafe_code)]

/// One run of ruby inside one paragraph: the base characters it sits on, and what they read. Positions are counted
/// within the paragraph, in characters, from its first one.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Run {
    /// Base text start, in characters from the start of the paragraph.
    pub at: i32,
    /// How many base characters it covers. 1 for every mono run.
    pub len: i32,
    /// Never empty - an empty reading is no ruby.
    pub reading: Vec<u8>,
    /// Group ruby, against mono. Meaningless when `len` is 1.
    pub group: bool,
}

/// One paragraph with the number the tool prints beside it.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Numbered {
    /// The number printed as [n].
    pub index: i32,
    /// That paragraph in the notation.
    pub markup: Vec<u8>,
}

/// What a parse read: the text and runs as far as it got, and - when it failed - what is wrong and where.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Parsed {
    pub text: Vec<u8>,
    pub runs: Vec<Run>,
    pub error: Option<Vec<u8>>,
}

/// What a split read: the paragraphs as far as it got, and - when it failed - what is wrong.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Split {
    pub lines: Vec<Numbered>,
    pub error: Option<Vec<u8>>,
}

/// A UTF-8 continuation byte: one that does not begin a character. Counting the bytes that are not these is what "how
/// many characters" means everywhere here.
fn is_continuation(c: u8) -> bool {
    c & 0xC0 == 0x80
}

/// Where character number `char_index` begins, in bytes: the text's length when it holds fewer characters than that, so
/// a caller can always subtract two of these safely.
fn byte_at(utf8: &[u8], char_index: i32) -> usize {
    if char_index <= 0 {
        return 0;
    }
    let mut n = 0;
    for (i, &c) in utf8.iter().enumerate() {
        if is_continuation(c) {
            continue;
        }
        if n == char_index {
            return i;
        }
        n += 1;
    }
    utf8.len()
}

/// Characters [from, to) of a UTF-8 string.
fn slice(utf8: &[u8], from: i32, to: i32) -> &[u8] {
    let a = byte_at(utf8, from);
    let b = byte_at(utf8, to);
    if b > a { &utf8[a..b] } else { &[] }
}

/// '<' and '&' cannot travel as themselves. '>' is deliberately left alone: it reads back unambiguously either way, and
/// the text stays easier for a person to check with it in.
fn escape(s: &[u8], out: &mut Vec<u8>) {
    for &c in s {
        match c {
            b'<' => out.extend_from_slice(b"&lt;"),
            b'&' => out.extend_from_slice(b"&amp;"),
            _ => out.push(c),
        }
    }
}

/// Copies one character - an entity, or a whole UTF-8 sequence - from s[*i] into `out`, advancing `*i`. A multi-byte
/// character moves as one: this is the only place that walks the encoding.
fn take_char(s: &[u8], i: &mut usize, out: &mut Vec<u8>) -> Result<(), Vec<u8>> {
    if s[*i] == b'&' {
        for (entity, c) in [(&b"&lt;"[..], b'<'), (b"&gt;", b'>'), (b"&amp;", b'&')] {
            if s[*i..].starts_with(entity) {
                out.push(c);
                *i += entity.len();
                return Ok(());
            }
        }
        return Err(b"unknown entity - only &lt; &gt; &amp; are understood".to_vec());
    }
    out.push(s[*i]);
    *i += 1;
    while *i < s.len() && is_continuation(s[*i]) {
        out.push(s[*i]);
        *i += 1;
    }
    Ok(())
}

fn is_blank(s: &[u8]) -> bool {
    s.iter().all(|&c| c == b' ' || c == b'\t' || c == b'\r')
}

/// How many characters (code points, not bytes) a UTF-8 string holds.
pub fn count_chars(utf8: &[u8]) -> i32 {
    utf8.iter().filter(|&&c| !is_continuation(c)).count() as i32
}

/// Writes one paragraph as notation: its text (without the trailing break character) with ruby wrapped around the runs.
/// The runs may come in any order. Runs that overlap, that run past the end of the text, or that carry an empty reading
/// are dropped rather than written, because a notation that cannot be parsed back is worse than a missing mark. Text
/// outside every run is copied through with '<' and '&' escaped.
pub fn build(text: &[u8], runs: &[Run]) -> Vec<u8> {
    let text_chars = count_chars(text);

    // What cannot be parsed back is not written. A run with no reading is not ruby at all, and one reaching past the
    // text would produce a notation whose plain form no longer equals the paragraph.
    let mut sorted: Vec<&Run> =
        runs.iter().filter(|r| !(r.reading.is_empty() || r.len <= 0 || r.at < 0 || r.at.checked_add(r.len).is_none_or(|end| end > text_chars))).collect();
    sorted.sort_by_key(|r| r.at);

    // Overlaps cannot be nested in the notation; the first one wins.
    let mut keep: Vec<&Run> = Vec::with_capacity(sorted.len());
    for r in sorted {
        if let Some(last) = keep.last()
            && r.at < last.at + last.len {
                continue;
            }
        keep.push(r);
    }

    let mut out = Vec::new();
    let mut at = 0; // characters of text already written
    let mut i = 0;
    while i < keep.len() {
        if keep[i].at > at {
            escape(slice(text, at, keep[i].at), &mut out);
        }

        // Adjacent one-character runs share one ruby element, because that is what makes the notation say "mono". A
        // run of two or more characters stands alone: split parents are exactly what mono means.
        let mut j = i;
        if keep[i].len == 1 {
            while j + 1 < keep.len() && keep[j + 1].len == 1 && keep[j + 1].at == keep[j].at + keep[j].len {
                j += 1;
            }
        }

        out.extend_from_slice(b"<ruby>");
        for r in &keep[i..=j] {
            escape(slice(text, r.at, r.at + r.len), &mut out);
            out.extend_from_slice(b"<rt>");
            escape(&r.reading, &mut out);
            out.extend_from_slice(b"</rt>");
        }
        out.extend_from_slice(b"</ruby>");

        at = keep[j].at + keep[j].len;
        i = j + 1;
    }
    if at < text_chars {
        escape(slice(text, at, text_chars), &mut out);
    }
    out
}

fn words(parts: &[&str]) -> Vec<u8> {
    parts.concat().into_bytes()
}

/// Reads one paragraph of notation back into plain text and the ruby to apply: the base text with every tag removed and
/// entities decoded, and its ruby in reading order, positions counted in that text. The error - ASCII, naming what is
/// wrong and where - on malformed markup, on a mono segment covering more than one character, on an empty reading, or on
/// a ruby element with no base text.
pub fn parse(markup: &[u8]) -> Parsed {
    let mut parsed = Parsed::default();
    if let Err(error) = parse_into(markup, &mut parsed.text, &mut parsed.runs) {
        parsed.error = Some(error);
    }
    parsed
}

fn parse_into(markup: &[u8], text: &mut Vec<u8>, runs: &mut Vec<Run>) -> Result<(), Vec<u8>> {
    let starts = |at: usize, piece: &[u8]| markup.get(at..).is_some_and(|rest| rest.starts_with(piece));
    let mut chars: i32 = 0; // characters written into text so far
    let mut i = 0;

    while i < markup.len() {
        if starts(i, b"<rt>") || starts(i, b"</rt>") {
            return Err(words(&["<rt> outside <ruby> at character ", &chars.to_string()]));
        }
        if starts(i, b"</ruby>") {
            return Err(words(&["</ruby> without <ruby> at character ", &chars.to_string()]));
        }
        if !starts(i, b"<ruby>") {
            if markup[i] == b'<' {
                return Err(words(&[
                    "unexpected tag at character ",
                    &chars.to_string(),
                    " - only <ruby>, <rt> and their closers are understood (write a literal < as &lt;)",
                ]));
            }
            take_char(markup, &mut i, text)?;
            chars += 1;
            continue;
        }

        // --- inside one ruby element ---
        let ruby_at = chars;
        i += 6;

        // Each pass reads one base/reading pair. Positions are recorded as they are consumed, so that the runs come out
        // in reading order with no second walk.
        let mut pairs: Vec<Run> = Vec::new();
        loop {
            if starts(i, b"</ruby>") {
                break;
            }
            if i >= markup.len() {
                return Err(words(&["unclosed <ruby> that starts at character ", &ruby_at.to_string()]));
            }

            // base text, up to its rt
            let base_at = chars;
            while i < markup.len() && !starts(i, b"<rt>") && !starts(i, b"</ruby>") {
                if markup[i] == b'<' {
                    return Err(words(&["unexpected tag inside <ruby> at character ", &chars.to_string()]));
                }
                take_char(markup, &mut i, text)?;
                chars += 1;
            }
            let base_len = chars - base_at;

            if starts(i, b"</ruby>") || i >= markup.len() {
                // Base text after the last rt: the notation would leave those characters with no reading, which is
                // written by ending the ruby element before them.
                return Err(words(&[
                    "base text with no <rt> at the end of the <ruby> that starts at character ",
                    &ruby_at.to_string(),
                    " - close the </ruby> before that text instead",
                ]));
            }
            if base_len == 0 {
                return Err(words(&["<rt> with no base text before it, in the <ruby> that starts at character ", &ruby_at.to_string()]));
            }

            i += 4; // past the rt tag

            let mut reading = Vec::new();
            let mut closed = false;
            while i < markup.len() {
                if starts(i, b"</rt>") {
                    i += 5;
                    closed = true;
                    break;
                }
                if markup[i] == b'<' {
                    return Err(words(&["unexpected tag inside <rt> at character ", &base_at.to_string()]));
                }
                take_char(markup, &mut i, &mut reading)?;
            }
            if !closed {
                return Err(words(&["unclosed <rt> in the <ruby> that starts at character ", &ruby_at.to_string()]));
            }
            if reading.is_empty() {
                return Err(words(&[
                    "empty <rt> at character ",
                    &base_at.to_string(),
                    " - an empty reading is not ruby; remove the <ruby> to take ruby off",
                ]));
            }
            pairs.push(Run { at: base_at, len: base_len, reading, group: false });
        }

        i += 7; // past the closing ruby tag

        if pairs.is_empty() {
            return Err(words(&["<ruby> with nothing in it at character ", &ruby_at.to_string()]));
        }

        // The nesting decides the type, which is the whole reason for this notation. One pair over two or more
        // characters is group ruby; more than one pair is mono. One pair over one character is recorded as mono because
        // that is InDesign's default.
        if pairs.len() == 1 {
            pairs[0].group = pairs[0].len > 1;
            runs.append(&mut pairs);
        } else {
            for (k, mut pair) in pairs.into_iter().enumerate() {
                // Measured, not assumed: InDesign pairs one segment with one parent character. A mono segment covering
                // more than one character has nothing to become in the document.
                if pair.len != 1 {
                    return Err(words(&[
                        "segment ",
                        &(k + 1).to_string(),
                        " of the <ruby> at character ",
                        &ruby_at.to_string(),
                        " covers ",
                        &pair.len.to_string(),
                        " characters; every segment of a split <ruby> must cover exactly one. Use one <rt> for the whole word to make it group ruby, or close the </ruby> and open another one",
                    ]));
                }
                pair.group = false;
                runs.push(pair);
            }
        }
    }
    Ok(())
}

/// C's atoi over digits alone: the number, held at the largest an int holds when the digits say more.
fn atoi(digits: &[u8]) -> i32 {
    let mut value: i64 = 0;
    for &c in digits {
        value = value * 10 + i64::from(c - b'0');
        if value > i64::from(i32::MAX) {
            return i32::MAX;
        }
    }
    value as i32
}

/// Splits an apply payload - "[0] ...\n[2] ..." - into the paragraphs it names, in the order given. One line is one
/// paragraph; blank lines are skipped; the numbers need not be contiguous or in order. The error when a line does not
/// begin with [n], or when a number is repeated - two edits of one paragraph cannot both be right.
pub fn split_numbered(payload: &[u8]) -> Split {
    let mut split = Split::default();
    if let Err(error) = split_into(payload, &mut split.lines) {
        split.error = Some(error);
    }
    split
}

fn split_into(payload: &[u8], out: &mut Vec<Numbered>) -> Result<(), Vec<u8>> {
    let mut i = 0;
    let mut line_no = 0;
    while i <= payload.len() {
        let found = payload[i..].iter().position(|&c| c == b'\n').map(|e| e + i);
        let last = found.is_none();
        let e = found.unwrap_or(payload.len());
        let mut line = &payload[i..e];
        i = e + 1;
        line_no += 1;

        if !is_blank(line) {
            if line.last() == Some(&b'\r') {
                line = &line[..line.len() - 1];
            }
            let no_number = |line: &[u8]| -> Vec<u8> {
                let mut why = words(&["line ", &line_no.to_string(), " does not begin with [n]: "]);
                why.extend_from_slice(line);
                why
            };
            let mut p = 0;
            while p < line.len() && (line[p] == b' ' || line[p] == b'\t') {
                p += 1;
            }
            if p >= line.len() || line[p] != b'[' {
                // "1: ..." - a number without its brackets (2026-12-17, a tryout: it meant the FIRST paragraph, counted from 1).
                //  Refused all the same - whether it counts from 0 or from 1 cannot be told, and a guess edits the paragraph next
                //  to the one meant - but said so, with the form.
                let mut q = p;
                while q < line.len() && line[q].is_ascii_digit() {
                    q += 1;
                }
                if q > p && q < line.len() && matches!(line[q], b':' | b'.' | b')') {
                    let number = std::str::from_utf8(&line[p..q]).unwrap_or("");
                    let mut why = words(&[
                        "line ",
                        &line_no.to_string(),
                        " numbers its paragraph \"",
                        number,
                        &(line[q] as char).to_string(),
                        "\" - write it [n], as ruby's read numbers them, counted from [0] (the first paragraph is [0]): ",
                    ]);
                    why.extend_from_slice(line);
                    return Err(why);
                }
                return Err(no_number(line));
            }
            p += 1;
            // A minus is a number no paragraph has: said as that - the line does begin with [ and a number.
            if p < line.len() && line[p] == b'-' {
                let mut why = words(&["line ", &line_no.to_string(), " numbers a paragraph below 0 - they are counted from [0]: "]);
                why.extend_from_slice(line);
                return Err(why);
            }
            let num_start = p;
            while p < line.len() && line[p].is_ascii_digit() {
                p += 1;
            }
            if p == num_start || p >= line.len() || line[p] != b']' {
                let mut why = words(&["line ", &line_no.to_string(), " begins with [ but not with a number and ] - [0], [1], ...: "]);
                why.extend_from_slice(line);
                return Err(why);
            }
            let index = atoi(&line[num_start..p]);
            p += 1;
            if p < line.len() && line[p] == b' ' {
                p += 1;
            }

            // Two edits of one paragraph cannot both be right, and choosing between them silently is the kind of guess
            // this tool exists to remove. The line number reported is the repeat's own.
            if out.iter().any(|known| known.index == index) {
                return Err(words(&["paragraph ", &index.to_string(), " is given twice; line ", &line_no.to_string(), " repeats it"]));
            }
            out.push(Numbered { index, markup: line[p..].to_vec() });
        }
        if last {
            break;
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_run_whose_end_passes_i32_is_left_out() {
        let run = Run { at: i32::MAX, len: 1, reading: b"x".to_vec(), group: false };
        assert_eq!(build(b"abc", &[run]), b"abc");
    }

    fn run(at: i32, len: i32, reading: &str, group: bool) -> Run {
        Run { at, len, reading: reading.as_bytes().to_vec(), group }
    }

    #[test]
    fn a_paragraph_goes_out_and_comes_back() {
        let text = "琥珀は今日も<元気>&".as_bytes();
        let runs = [run(3, 2, "きょう", true), run(0, 1, "こ", false), run(1, 1, "はく", false)];
        let markup = build(text, &runs);
        assert_eq!(String::from_utf8(markup.clone()).unwrap(), "<ruby>琥<rt>こ</rt>珀<rt>はく</rt></ruby>は<ruby>今日<rt>きょう</rt></ruby>も&lt;元気>&amp;");
        let parsed = parse(&markup);
        assert_eq!(parsed.error, None);
        assert_eq!(parsed.text, text);
        assert_eq!(parsed.runs, vec![run(0, 1, "こ", false), run(1, 1, "はく", false), run(3, 2, "きょう", true)]);
    }

    #[test]
    fn what_cannot_be_parsed_back_is_not_written() {
        let text = "ab".as_bytes();
        assert_eq!(build(text, &[run(0, 1, "", false), run(1, 2, "x", true), run(-1, 1, "x", false), run(0, 0, "x", false)]), b"ab");
        assert_eq!(build(text, &[run(0, 2, "x", true), run(1, 1, "y", false)]), b"<ruby>ab<rt>x</rt></ruby>");
    }

    #[test]
    fn refusals() {
        let why = |markup: &str| String::from_utf8(parse(markup.as_bytes()).error.unwrap()).unwrap();
        assert_eq!(why("a</rt>"), "<rt> outside <ruby> at character 1");
        assert_eq!(why("<b>"), "unexpected tag at character 0 - only <ruby>, <rt> and their closers are understood (write a literal < as &lt;)");
        assert_eq!(why("&nbsp;"), "unknown entity - only &lt; &gt; &amp; are understood");
        assert_eq!(why("x<ruby>ab<rt>c</rt>d<rt>e</rt></ruby>"), "segment 1 of the <ruby> at character 1 covers 2 characters; every segment of a split <ruby> must cover exactly one. Use one <rt> for the whole word to make it group ruby, or close the </ruby> and open another one");
        assert_eq!(why("<ruby>a<rt></rt></ruby>"), "empty <rt> at character 0 - an empty reading is not ruby; remove the <ruby> to take ruby off");
        assert_eq!(why("<ruby></ruby>"), "<ruby> with nothing in it at character 0");
        assert_eq!(why("<ruby>a"), "base text with no <rt> at the end of the <ruby> that starts at character 0 - close the </ruby> before that text instead");
    }

    #[test]
    fn numbered_lines() {
        let split = split_numbered(b"[0] a\r\n\r\n  [12]b\n[3] ");
        assert_eq!(split.error, None);
        assert_eq!(split.lines.iter().map(|n| (n.index, n.markup.as_slice())).collect::<Vec<_>>(), vec![(0, &b"a"[..]), (12, b"b"), (3, b"")]);
        let why = |payload: &str| String::from_utf8(split_numbered(payload.as_bytes()).error.unwrap()).unwrap();
        assert_eq!(why("[1] a\n\n[1] b"), "paragraph 1 is given twice; line 3 repeats it");
        assert_eq!(why("x"), "line 1 does not begin with [n]: x");
        assert_eq!(
            why("1: a"),
            "line 1 numbers its paragraph \"1:\" - write it [n], as ruby's read numbers them, counted from [0] (the first paragraph is [0]): 1: a"
        );
        assert_eq!(why("[-1] x"), "line 1 numbers a paragraph below 0 - they are counted from [0]: [-1] x");
        assert_eq!(why("[x] y"), "line 1 begins with [ but not with a number and ] - [0], [1], ...: [x] y");
        assert_eq!(why("[3 y"), "line 1 begins with [ but not with a number and ] - [0], [1], ...: [3 y");
        assert_eq!(split_numbered(b"[99999999999] a").lines[0].index, i32::MAX);
    }
}
