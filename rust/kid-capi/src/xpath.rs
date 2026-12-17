//! The C entry points of the tool xpath (include/kid/kid_xpath.h): a document's index tables made into kid-doctree's
//! tree - another plug-in's Find: XPath tree - and an XPath 3.1 expression asked of it (kid-xpath).
//!
//! A question runs on kx's own thread: the plug-in starts it, waits for it a slice at a time (answering what is sent
//! to its thread between two slices), and reads its answer. Every entry point catches a panic: a "no", never an unwind.

use std::ffi::c_int;
use std::panic::{self, AssertUnwindSafe};
use std::time::Duration;

use kid_xpath::{Limits, Question, Table, Target};

use crate::answer::{KidAnswer, KidSpan, answered, array_arg, of_pool};
use crate::{bytes_arg, quiet_panics};

/// A question under way (kid_xpath_start), or one that could not start, and why; None once answered.
pub struct KidXPath {
    question: Option<Result<Question, String>>,
}

fn text_of(bytes: &[u8]) -> String {
    String::from_utf8_lossy(bytes).into_owned()
}

/// The tables as the caller lays them out: shape is the count of tables, then for each its count of columns and of
/// rows; the spans are, for each table, its name, its columns' names, then its cells row by row.
fn tables_of(shape: &[usize], spans: &[KidSpan], pool: &[u8]) -> Result<Vec<Table>, String> {
    let bad = || "the tables were not laid out as kid_xpath.h says".to_owned();
    let count = *shape.first().ok_or_else(bad)?;
    if count.checked_mul(2).and_then(|n| n.checked_add(1)) != Some(shape.len()) {
        return Err(bad());
    }
    let text = |span: &KidSpan| text_of(of_pool(pool, *span));
    let mut tables = Vec::with_capacity(count);
    let mut at = 0usize;
    for t in 0..count {
        let (columns, rows) = (shape[1 + 2 * t], shape[2 + 2 * t]);
        let cells = columns.checked_mul(rows).ok_or_else(bad)?;
        let end = at.checked_add(1).and_then(|n| n.checked_add(columns)).and_then(|n| n.checked_add(cells)).ok_or_else(bad)?;
        let mine = spans.get(at..end).ok_or_else(bad)?;
        let names: Vec<String> = mine[1..=columns].iter().map(text).collect();
        let body = &mine[1 + columns..];
        let rows = if columns == 0 { Vec::new() } else { body.chunks(columns).map(|row| row.iter().map(text).collect()).collect() };
        tables.push(Table { name: text(&mine[0]), columns: names, rows });
        at = end;
    }
    if at != spans.len() {
        return Err(bad());
    }
    Ok(tables)
}

/// The index's tables an expression needs read. The answer: their names, as texts, in the order to read them.
///
/// # Safety
/// expression must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_xpath_tables(expression: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let expression = unsafe { bytes_arg(expression, size) };
    answered(|| {
        let mut answer = KidAnswer::yes();
        for name in kid_xpath::tables_for(&kid_xpath::wants_of(&text_of(expression))) {
            answer.text(name.as_bytes());
        }
        answer
    })
}

/// How much of the stories the plug-in reads into the table text_nodes for an expression. The answer: one whole number -
/// 1 the runs, 2 where the paragraphs, the tables and the cells are set (it composes), 4 whether text is overridden, 8 a
/// cell's style.
///
/// # Safety
/// expression must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_xpath_reads(expression: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let expression = unsafe { bytes_arg(expression, size) };
    answered(|| {
        let mut answer = KidAnswer::yes();
        answer.int(kid_xpath::reads_of(&kid_xpath::wants_of(&text_of(expression))));
        answer
    })
}

/// Builds the tree from the tables and starts the expression on it. Never null: a question that could not start (a
/// fault of the expression, a table missing a column) holds its reason, which kid_xpath_answer gives.
///
/// # Safety
/// document and expression must each be null or point to as many readable bytes as the size beside it says; shape to
/// shape_count sizes; spans to span_count spans; pool to pool_size bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_xpath_start(
    document: *const u8,
    document_size: usize,
    expression: *const u8,
    expression_size: usize,
    shape: *const usize,
    shape_count: usize,
    spans: *const KidSpan,
    span_count: usize,
    pool: *const u8,
    pool_size: usize,
    time_limit_ms: u32,
    timezone_minutes: i32,
) -> *mut KidXPath {
    // SAFETY: passed on from the caller's contract.
    let (document, expression, shape, spans, pool) = unsafe {
        (
            bytes_arg(document, document_size),
            bytes_arg(expression, expression_size),
            array_arg(shape, shape_count),
            array_arg(spans, span_count),
            bytes_arg(pool, pool_size),
        )
    };
    quiet_panics();
    let started = panic::catch_unwind(AssertUnwindSafe(|| {
        let tables = tables_of(shape, spans, pool)?;
        let limits = Limits { time_limit_ms, timezone_minutes: i16::try_from(timezone_minutes.clamp(-840, 840)).unwrap_or(0) };
        kid_xpath::start(&text_of(document), &tables, &text_of(expression), &limits)
    }))
    .unwrap_or_else(|_| Err("an internal error of the XPath tool stopped the work".to_owned()));
    Box::into_raw(Box::new(KidXPath { question: Some(started) }))
}

/// Whether the question has ended (1) or runs on (0), waiting at most ms for it. One that never started has ended.
///
/// # Safety
/// question must be null or one kid_xpath_start gave and kid_xpath_free has not taken.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_xpath_wait(question: *mut KidXPath, ms: u32) -> c_int {
    // SAFETY: passed on from the caller's contract.
    let Some(held) = (unsafe { question.as_mut() }) else { return 1 };
    let ended = panic::catch_unwind(AssertUnwindSafe(|| match held.question.as_mut() {
        Some(Ok(running)) => running.wait(Duration::from_millis(u64::from(ms))),
        _ => true,
    }))
    .unwrap_or(true);
    c_int::from(ended)
}

/// Asks the question to stop: it ends soon after, its answer a "no" (KXLM0002).
///
/// # Safety
/// question must be null or one kid_xpath_start gave and kid_xpath_free has not taken.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_xpath_cancel(question: *mut KidXPath) {
    // SAFETY: passed on from the caller's contract.
    if let Some(held) = unsafe { question.as_mut() } {
        let _ = panic::catch_unwind(AssertUnwindSafe(|| {
            if let Some(Ok(running)) = held.question.as_ref() {
                running.cancel();
            }
        }));
    }
}

/// The answer, waited for. A "yes": text 0 the answer's words; two whole numbers - how many nodes, how many values. A
/// "no": why (an expression's fault, its code first). Asked once.
///
/// # Safety
/// question must be null or one kid_xpath_start gave and kid_xpath_free has not taken.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_xpath_answer(question: *mut KidXPath, shown: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let held = unsafe { question.as_mut() };
    answered(|| {
        let Some(held) = held else { return KidAnswer::no("no question") };
        match held.question.take() {
            None => KidAnswer::no("the question was answered already"),
            Some(Err(why)) => KidAnswer::no(why),
            Some(Ok(running)) => match running.answer(shown) {
                Ok(asked) => {
                    let mut answer = KidAnswer::yes();
                    answer.text(asked.words).count(asked.nodes).count(asked.value_count);
                    answer
                }
                Err(why) => KidAnswer::no(why),
            },
        }
    })
}

/// The answer as one JSON object, waited for - the tool's as=json. A "yes": text 0 the object (kid_xpath::Question::answer_json
/// says its members). A "no": why (an expression's fault, its code first). Asked once, in place of kid_xpath_answer.
///
/// # Safety
/// question must be null or one kid_xpath_start gave and kid_xpath_free has not taken.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_xpath_answer_json(question: *mut KidXPath, shown: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let held = unsafe { question.as_mut() };
    answered(|| {
        let Some(held) = held else { return KidAnswer::no("no question") };
        match held.question.take() {
            None => KidAnswer::no("the question was answered already"),
            Some(Err(why)) => KidAnswer::no(why),
            Some(Ok(running)) => match running.answer_json(shown) {
                Ok(json) => {
                    let mut answer = KidAnswer::yes();
                    answer.text(json);
                    answer
                }
                Err(why) => KidAnswer::no(why),
            },
        }
    })
}

/// What the answer found, waited for - for a script. A "yes": a text for each of its first nodes (most of them) - "t story
/// start end" for a stretch of a story's text, "o id" for an object (a story, a spread, a page, a page item, an image), "-"
/// for a node no thing stands for -, then a text for each value kept; four whole numbers - how many nodes are handed, how
/// many nodes there were, how many values there were, how many of the nodes are none of the document's (never handed). A "no": why (an expression's fault, its code first). Asked once, in
/// place of kid_xpath_answer.
///
/// # Safety
/// question must be null or one kid_xpath_start gave and kid_xpath_free has not taken.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_xpath_found(question: *mut KidXPath, most: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let held = unsafe { question.as_mut() };
    answered(|| {
        let Some(held) = held else { return KidAnswer::no("no question") };
        match held.question.take() {
            None => KidAnswer::no("the question was answered already"),
            Some(Err(why)) => KidAnswer::no(why),
            Some(Ok(running)) => match running.found(most) {
                Ok(found) => {
                    let mut answer = KidAnswer::yes();
                    for target in &found.targets {
                        answer.text(match target {
                            Some(Target::Text { story, start, end }) => format!("t {story} {start} {end}"),
                            Some(Target::Object(id)) => format!("o {id}"),
                            None => "-".to_owned(),
                        });
                    }
                    for value in &found.values {
                        answer.text(value.as_bytes());
                    }
                    answer.count(found.targets.len()).count(found.nodes).count(found.value_count).count(found.placeless);
                    answer
                }
                Err(why) => KidAnswer::no(why),
            },
        }
    })
}

/// Gives a question back: one still running is stopped, and its thread waited for.
///
/// # Safety
/// question must be null or one kid_xpath_start gave and kid_xpath_free has not taken.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_xpath_free(question: *mut KidXPath) {
    if question.is_null() {
        return;
    }
    // SAFETY: the caller's contract - a box of kid_xpath_start's, given back once.
    let held = unsafe { Box::from_raw(question) };
    let _ = panic::catch_unwind(AssertUnwindSafe(|| {
        if let Some(Ok(running)) = held.question.as_ref() {
            running.cancel();
        }
        drop(held);
    }));
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A table as a test writes one: its name, its columns, its rows.
    type Written<'a> = (&'a str, &'a [&'a str], &'a [&'a [&'a str]]);

    fn laid_out(tables: &[Written]) -> (Vec<usize>, Vec<KidSpan>, Vec<u8>) {
        let mut shape = vec![tables.len()];
        let mut spans = Vec::new();
        let mut pool = Vec::new();
        let mut add = |s: &str, spans: &mut Vec<KidSpan>| {
            spans.push(KidSpan { off: pool.len(), len: s.len() });
            pool.extend_from_slice(s.as_bytes());
        };
        for (name, columns, rows) in tables {
            shape.push(columns.len());
            shape.push(rows.len());
            add(name, &mut spans);
            for c in *columns {
                add(c, &mut spans);
            }
            for row in *rows {
                for v in *row {
                    add(v, &mut spans);
                }
            }
        }
        (shape, spans, pool)
    }

    #[test]
    fn the_layout_is_read_back_and_a_wrong_one_refused() {
        let (shape, spans, pool) = laid_out(&[("stories", &["id", "length"], &[&["1", "3"], &["2", "0"]]), ("runs", &[], &[])]);
        let tables = tables_of(&shape, &spans, &pool).unwrap();
        assert_eq!(tables.len(), 2);
        assert_eq!(tables[0].columns, vec!["id", "length"]);
        assert_eq!(tables[0].rows, vec![vec!["1", "3"], vec!["2", "0"]]);
        assert!(tables[1].rows.is_empty());
        assert!(tables_of(&shape[..3], &spans, &pool).is_err());
        assert!(tables_of(&shape, &spans[..spans.len() - 1], &pool).is_err());
        assert!(tables_of(&[1, usize::MAX, 2], &spans, &pool).is_err());
    }

    #[test]
    fn a_question_through_the_entry_points() {
        let (shape, spans, pool) = laid_out(&[
            ("stories", &["id", "length"], &[&["5", "3"]]),
            // (the story as the plug-in reads it since 0.3.4: an element opened, its attribute, its text, its end)
            (
                "text_nodes",
                &["story", "op", "what", "start", "end", "value"],
                &[&["5", "o", "paragraph", "0", "2", ""], &["5", "a", "style", "0", "0", "P"], &["5", "t", "", "0", "2", "ab"], &["5", "c", "", "0", "0", ""]],
            ),
        ]);
        let (doc, expr) = ("d.indd", "string(//paragraph)");
        // SAFETY: every pointer is to a live buffer of the size given.
        unsafe {
            let q = kid_xpath_start(doc.as_ptr(), doc.len(), expr.as_ptr(), expr.len(), shape.as_ptr(), shape.len(), spans.as_ptr(), spans.len(), pool.as_ptr(), pool.len(), 5000, 540);
            while kid_xpath_wait(q, 50) == 0 {}
            let answer = kid_xpath_answer(q, 10);
            let mut text: *const u8 = std::ptr::null();
            let mut len = 0usize;
            assert_eq!(kid_ffi::answer::kid_ok(answer), 1);
            kid_ffi::answer::kid_text(answer, 0, &mut text, &mut len);
            let words = String::from_utf8_lossy(std::slice::from_raw_parts(text, len)).into_owned();
            assert!(words.contains("= ab"), "{words}");
            kid_ffi::answer::kid_free(answer);
            // (asked twice: a "no")
            let again = kid_xpath_answer(q, 10);
            assert_eq!(kid_ffi::answer::kid_ok(again), 0);
            kid_ffi::answer::kid_free(again);
            kid_xpath_free(q);
            // (a fault: the question starts, and its answer is the fault)
            let bad = "//p[";
            let q = kid_xpath_start(doc.as_ptr(), doc.len(), bad.as_ptr(), bad.len(), shape.as_ptr(), shape.len(), spans.as_ptr(), spans.len(), pool.as_ptr(), pool.len(), 5000, 0);
            assert_eq!(kid_xpath_wait(q, 0), 1);
            let answer = kid_xpath_answer(q, 10);
            assert_eq!(kid_ffi::answer::kid_ok(answer), 0);
            kid_ffi::answer::kid_free(answer);
            kid_xpath_free(q);
        }
    }

    #[test]
    fn what_a_question_found_through_the_entry_points() {
        let (shape, spans, pool) = laid_out(&[
            ("stories", &["id", "length"], &[&["5", "6"]]),
            (
                "text_nodes",
                &["story", "op", "what", "start", "end", "value"],
                &[
                    &["5", "o", "paragraph", "0", "2", ""],
                    &["5", "a", "style", "0", "0", "P"],
                    &["5", "t", "", "0", "2", "ab"],
                    &["5", "c", "", "0", "0", ""],
                    &["5", "o", "paragraph", "3", "5", ""],
                    &["5", "a", "style", "0", "0", "P"],
                    &["5", "t", "", "3", "5", "cd"],
                    &["5", "c", "", "0", "0", ""],
                ],
            ),
        ]);
        let (doc, expr) = ("d.indd", "//paragraph, //story, count(//paragraph)");
        // SAFETY: every pointer is to a live buffer of the size given.
        unsafe {
            let q = kid_xpath_start(doc.as_ptr(), doc.len(), expr.as_ptr(), expr.len(), shape.as_ptr(), shape.len(), spans.as_ptr(), spans.len(), pool.as_ptr(), pool.len(), 5000, 0);
            while kid_xpath_wait(q, 50) == 0 {}
            let found = kid_xpath_found(q, 2);
            assert_eq!(kid_ffi::answer::kid_ok(found), 1);
            let texts: Vec<String> = (0..kid_ffi::answer::kid_texts(found))
                .map(|i| {
                    let mut text: *const u8 = std::ptr::null();
                    let mut len = 0usize;
                    kid_ffi::answer::kid_text(found, i, &mut text, &mut len);
                    String::from_utf8_lossy(std::slice::from_raw_parts(text, len)).into_owned()
                })
                .collect();
            // (the first two nodes - a paragraph's text less its return -, then the values)
            assert_eq!(texts, vec!["t 5 0 2", "t 5 3 5", "2"]);
            let mut numbers: *const i64 = std::ptr::null();
            let mut count = 0usize;
            kid_ffi::answer::kid_ints(found, &mut numbers, &mut count);
            // (nodes handed, nodes in all, values in all, nodes that are none of the document's)
            assert_eq!(std::slice::from_raw_parts(numbers, count), [2, 3, 1, 0]);
            kid_ffi::answer::kid_free(found);
            kid_xpath_free(q);
            // (a story by its id)
            let expr = "//story";
            let q = kid_xpath_start(doc.as_ptr(), doc.len(), expr.as_ptr(), expr.len(), shape.as_ptr(), shape.len(), spans.as_ptr(), spans.len(), pool.as_ptr(), pool.len(), 5000, 0);
            let found = kid_xpath_found(q, 10);
            let mut text: *const u8 = std::ptr::null();
            let mut len = 0usize;
            kid_ffi::answer::kid_text(found, 0, &mut text, &mut len);
            assert_eq!(std::slice::from_raw_parts(text, len), b"o 5");
            kid_ffi::answer::kid_free(found);
            kid_xpath_free(q);
        }
    }
}
