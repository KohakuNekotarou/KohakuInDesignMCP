//! The tree's names, the places an expression's answer comes back as, and what is no place.

use std::time::{Duration, Instant};

use super::*;

fn at(start: i32, end: i32) -> Place {
    Place::text(201, start, end)
}

/// One story (201):
///   paragraph Heading 2 [0,5) "Title"
///   paragraph Heading 2 [6,9) "Two"
///   paragraph Body [10,27): "see " span Bold "bold" " and " ruby "\u{6f22}\u{5b57}" footnote(paragraph Footnote [50,54) "note") "."
///   paragraph Body [28,29): table T 1 x 2 at [28,29): cell 1 [60,62) paragraph "A1"; cell 2 [63,64) an empty paragraph
fn sample() -> DocTree {
    let mut b = Builder::new("a.indd");
    b.open(Kind::Story, Some(at(0, 30))).unwrap();
    b.attr(Attr::Id, "201").unwrap();
    for (start, end, text) in [(0, 5, "Title"), (6, 9, "Two")] {
        b.open(Kind::Paragraph, Some(at(start, end))).unwrap();
        b.attr(Attr::Style, "Heading 2").unwrap();
        b.text(text, at(start, end)).unwrap();
        b.close().unwrap();
    }
    b.open(Kind::Paragraph, Some(at(10, 27))).unwrap();
    b.attr(Attr::Style, "Body").unwrap();
    b.text("see ", at(10, 14)).unwrap();
    b.open(Kind::Span, Some(at(14, 18))).unwrap();
    b.attr(Attr::Style, "Bold").unwrap();
    b.text("bold", at(14, 18)).unwrap();
    b.close().unwrap();
    b.text(" and ", at(18, 23)).unwrap();
    b.open(Kind::Ruby, Some(at(23, 25))).unwrap();
    b.attr(Attr::Reading, "\u{304b}\u{3093}\u{3058}").unwrap();
    b.text("\u{6f22}\u{5b57}", at(23, 25)).unwrap();
    b.close().unwrap();
    b.open(Kind::Footnote, Some(at(50, 54))).unwrap();
    b.open(Kind::Paragraph, Some(at(50, 54))).unwrap();
    b.attr(Attr::Style, "Footnote").unwrap();
    b.text("note", at(50, 54)).unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.text(".", at(26, 27)).unwrap();
    b.close().unwrap();
    b.open(Kind::Paragraph, Some(at(28, 29))).unwrap();
    b.attr(Attr::Style, "Body").unwrap();
    b.open(Kind::Table, Some(at(28, 29))).unwrap();
    b.attr(Attr::Style, "T").unwrap();
    b.attr(Attr::Rows, "1").unwrap();
    b.attr(Attr::Columns, "2").unwrap();
    b.open(Kind::Row, None).unwrap();
    b.attr(Attr::N, "1").unwrap();
    b.attr(Attr::Type, "body").unwrap();
    b.open(Kind::Cell, Some(at(60, 62))).unwrap();
    b.attr(Attr::Row, "1").unwrap();
    b.attr(Attr::Column, "1").unwrap();
    b.open(Kind::Paragraph, Some(at(60, 62))).unwrap();
    b.attr(Attr::Style, "Cell").unwrap();
    b.text("A1", at(60, 62)).unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.open(Kind::Cell, Some(at(63, 64))).unwrap();
    b.attr(Attr::Row, "1").unwrap();
    b.attr(Attr::Column, "2").unwrap();
    b.open(Kind::Paragraph, Some(at(63, 64))).unwrap();
    b.attr(Attr::Style, "Cell").unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.finish().unwrap()
}

/// A story (201) whose one paragraph holds a table of one cell - the table the caller's 77: its anchor at [0,1), its
/// column, its row and its cell all standing on the cell's text [10,12) "A1".
fn one_cell() -> DocTree {
    let of_table = |start, end| Some(Place { tag: 77, ..at(start, end) });
    let mut b = Builder::new("t.indd");
    b.open(Kind::Story, Some(at(0, 2))).unwrap();
    b.open(Kind::Paragraph, Some(at(0, 1))).unwrap();
    b.open(Kind::Table, of_table(0, 1)).unwrap();
    b.open(Kind::Column, of_table(10, 12)).unwrap();
    b.attr(Attr::N, "1").unwrap();
    b.close().unwrap();
    b.open(Kind::Row, of_table(10, 12)).unwrap();
    b.attr(Attr::N, "1").unwrap();
    b.open(Kind::Cell, of_table(10, 12)).unwrap();
    b.attr(Attr::Column, "1").unwrap();
    b.open(Kind::Paragraph, Some(at(10, 12))).unwrap();
    b.text("A1", Place { tag: 5, thing: Thing::Cell, ..at(10, 12) }).unwrap();
    for _ in 0..6 {
        b.close().unwrap();
    }
    b.finish().unwrap()
}

#[test]
fn an_object_and_a_page_come_back_by_their_numbers() {
    // No text stands for them: the place is the caller's number and what it is of.
    let numbered = |tag| Some(Place { tag, ..Place::text(0, 0, 0) });
    let mut b = Builder::new("o.indd");
    b.open(Kind::Spread, None).unwrap();
    b.attr(Attr::N, "1").unwrap();
    b.open(Kind::Page, numbered(300)).unwrap();
    b.attr(Attr::Name, "1").unwrap();
    b.open(Kind::Item, numbered(301)).unwrap();
    b.attr(Attr::Type, "group").unwrap();
    b.open(Kind::Item, numbered(302)).unwrap();
    b.attr(Attr::Type, "graphic").unwrap();
    b.attr(Attr::Width, "100.5").unwrap();
    b.open(Kind::Image, numbered(303)).unwrap();
    b.attr(Attr::Ppi, "72").unwrap();
    for _ in 0..5 {
        b.close().unwrap();
    }
    let tree = b.finish().unwrap();
    let got = |text: &str| {
        let answer = ask(&tree, text);
        (answer.places.iter().map(|p| (p.thing, p.tag)).collect::<Vec<_>>(), answer.placeless)
    };
    assert_eq!(got("//page[@name = '1']"), (vec![(Thing::Page, 300)], 0));
    assert_eq!(got("//item[@type = 'graphic'][@width > 100]"), (vec![(Thing::Item, 302)], 0));
    assert_eq!(got("//image[@ppi < 150]"), (vec![(Thing::Item, 303)], 0));
    assert_eq!(got("//item[image/@ppi < 150]"), (vec![(Thing::Item, 302)], 0));
    assert_eq!(got("//page/item"), (vec![(Thing::Item, 301)], 0));
    assert_eq!(got("(//item, //item)").0.len(), 2);
    assert_eq!(got("//spread"), (vec![], 1));
}

#[test]
fn a_table_and_its_parts_come_back_as_themselves() {
    let tree = one_cell();
    let got = |text: &str| ask(&tree, text).places.iter().map(|p| (p.thing, p.tag, p.start, p.end)).collect::<Vec<_>>();
    assert_eq!(got("//table"), [(Thing::Table, 77, 0, 1)]);
    assert_eq!(got("//table/column[@n = 1]"), [(Thing::Column, 77, 10, 12)]);
    assert_eq!(got("//row"), [(Thing::Row, 77, 10, 12)]);
    assert_eq!(got("//cell"), [(Thing::Cell, 77, 10, 12)]);
    assert_eq!(got("//cell/@column"), [(Thing::Cell, 77, 10, 12)]);
    // an element that is its text, and text itself, are text whatever the caller wrote on the place
    assert_eq!(got("//cell/paragraph"), [(Thing::Text, 0, 10, 12)]);
    assert_eq!(got("//cell//text()"), [(Thing::Text, 0, 10, 12)]);
    // the same text: four things and the text - a place each; the same thing again is the same place
    assert_eq!(
        got("(//cell, //row, //column, //cell/paragraph, //cell//text(), //cell, //row)").iter().map(|p| p.0).collect::<Vec<_>>(),
        [Thing::Cell, Thing::Row, Thing::Column, Thing::Text]
    );
}

fn ask(tree: &DocTree, text: &str) -> Answer {
    let expression = Expression::compile(text).unwrap_or_else(|e| panic!("{text}: {}", e.words()));
    expression.evaluate(tree, &RunOptions::default()).unwrap_or_else(|e| panic!("{text}: {}", e.words()))
}

fn places(tree: &DocTree, text: &str) -> Vec<(i32, i32)> {
    let answer = ask(tree, text);
    assert_eq!((answer.placeless, answer.value_count), (0, 0), "{text}");
    answer.places.iter().map(|p| (p.start, p.end)).collect()
}

#[test]
fn every_kind_and_attribute_has_its_number_and_a_name_of_its_own() {
    let mut names = HashSet::new();
    for number in 1..=17 {
        let kind = Kind::of(number).unwrap();
        assert_eq!(kind as i32, number);
        assert!(names.insert(kind.name()));
    }
    assert!(Kind::of(0).is_none() && Kind::of(18).is_none());
    let mut names = HashSet::new();
    for number in 1..=43 {
        let attr = Attr::of(number).unwrap();
        assert_eq!(attr as i32, number);
        assert!(names.insert(attr.name()));
    }
    assert!(Attr::of(0).is_none() && Attr::of(44).is_none());
    // the reading order and roles (KIDMCP's xpath)
    let reading: Vec<&str> = (40..=43).map(|n| Attr::of(n).unwrap().name()).collect();
    assert_eq!(reading, ["order", "role", "caption-of", "why"]);
}

#[test]
fn an_item_is_asked_by_its_reading_order_and_role() {
    let numbered = |tag| Some(Place { tag, ..Place::text(0, 0, 0) });
    let mut b = Builder::new("r.indd");
    b.open(Kind::Spread, None).unwrap();
    b.open(Kind::Page, numbered(300)).unwrap();
    b.open(Kind::Item, numbered(301)).unwrap();
    b.attr(Attr::Order, "1").unwrap();
    b.attr(Attr::Role, "figure").unwrap();
    b.close().unwrap();
    b.open(Kind::Item, numbered(302)).unwrap();
    b.attr(Attr::Order, "2").unwrap();
    b.attr(Attr::Role, "caption").unwrap();
    b.attr(Attr::CaptionOf, "301").unwrap();
    b.attr(Attr::Why, "likely: below figure 301 by 6pt").unwrap();
    for _ in 0..3 {
        b.close().unwrap();
    }
    let tree = b.finish().unwrap();
    let tags = |text: &str| ask(&tree, text).places.iter().map(|p| p.tag).collect::<Vec<_>>();
    assert_eq!(tags("//item[@role = 'caption'][@caption-of = '301']"), [302]);
    assert_eq!(tags("//item[@order = 2]"), [302]);
    assert_eq!(tags("//item[starts-with(@why, 'likely')]"), [302]);
}

#[test]
fn an_element_selected_is_its_place() {
    let tree = sample();
    // a heading right after a heading: the first of the two
    assert_eq!(places(&tree, "//paragraph[@style='Heading 2'][following-sibling::paragraph[1]/@style='Heading 2']"), [(0, 5)]);
    assert_eq!(places(&tree, "//span[@style='Bold']"), [(14, 18)]);
    assert_eq!(places(&tree, "//ruby[@reading='\u{304b}\u{3093}\u{3058}']"), [(23, 25)]);
    assert_eq!(places(&tree, "//footnote"), [(50, 54)]);
    assert_eq!(places(&tree, "//footnote/paragraph"), [(50, 54)]);
    assert_eq!(places(&tree, "//table"), [(28, 29)]);
    assert_eq!(places(&tree, "//cell[@column=2]"), [(63, 64)]);
    assert_eq!(places(&tree, "//cell/paragraph[not(text())]"), [(63, 64)]);
    assert_eq!(places(&tree, "/document/story"), [(0, 30)]);
    assert_eq!(places(&tree, "/document[@name='a.indd']/story[@id='201']/paragraph[1]"), [(0, 5)]);
}

#[test]
fn text_is_its_own_place_and_an_attribute_its_elements() {
    let tree = sample();
    assert_eq!(places(&tree, "//story/paragraph[3]/text()"), [(10, 14), (18, 23), (26, 27)]);
    assert_eq!(places(&tree, "//story/paragraph/@style[. = 'Body']"), [(10, 27), (28, 29)]);
    assert_eq!(places(&tree, "//table/@rows"), [(28, 29)]);
}

#[test]
fn a_paragraphs_string_holds_what_stands_in_it() {
    let tree = sample();
    let answer = ask(&tree, "string(//story/paragraph[3])");
    assert_eq!(answer.values, ["see bold and \u{6f22}\u{5b57}note."]);
    assert_eq!(places(&tree, "//story/paragraph[matches(., 'A[0-9]')]"), [(28, 29)]);
}

#[test]
fn a_place_comes_once_in_the_order_given() {
    let tree = sample();
    assert_eq!(places(&tree, "(//span, //ruby, //span)"), [(14, 18), (23, 25)]);
    // the footnote and its one paragraph stand at the same place
    assert_eq!(places(&tree, "(//footnote, //footnote/paragraph)"), [(50, 54)]);
    assert_eq!(places(&tree, "reverse(//story/paragraph)").len(), 4);
    assert_eq!(places(&tree, "reverse(//story/paragraph)")[0], (28, 29));
}

#[test]
fn what_is_no_node_is_a_value_and_what_stands_nowhere_is_counted() {
    let tree = sample();
    let answer = ask(&tree, "count(//paragraph)");
    assert_eq!((answer.places.len(), answer.placeless, answer.value_count), (0, 0, 1));
    assert_eq!(answer.values, ["7"]);
    let answer = ask(&tree, "(/, /document, //row, //span)");
    assert_eq!((answer.places.len(), answer.placeless, answer.value_count), (1, 3, 0));
    let answer = ask(&tree, "1 to 40");
    assert_eq!((answer.values.len(), answer.value_count), (VALUES_KEPT, 40));
    assert_eq!(ask(&tree, "()"), Answer::default());
}

#[test]
fn text_handed_over_in_parts_is_one_node_from_first_to_last() {
    let mut b = Builder::new("b.indd");
    b.open(Kind::Story, None).unwrap();
    b.open(Kind::Paragraph, Some(at(0, 9))).unwrap();
    b.text("abc", at(0, 3)).unwrap();
    b.text("", at(3, 3)).unwrap();
    b.text("def", at(3, 6)).unwrap();
    b.open(Kind::Span, Some(at(6, 7))).unwrap();
    b.text("g", at(6, 7)).unwrap();
    b.close().unwrap();
    b.text("hi", at(7, 9)).unwrap();
    b.close().unwrap();
    b.close().unwrap();
    let tree = b.finish().unwrap();
    assert_eq!(places(&tree, "//paragraph/text()"), [(0, 6), (7, 9)]);
    assert_eq!(ask(&tree, "string-length(//paragraph)").values, ["9"]);
}

#[test]
fn an_anchored_object_stands_on_its_anchor_between_the_text() {
    // "aa" <an inline frame, its anchor at 2> "bb": the anchor's character is the item's, not text
    let mut b = Builder::new("e.indd");
    b.open(Kind::Story, Some(at(0, 6))).unwrap();
    b.open(Kind::Paragraph, Some(at(0, 5))).unwrap();
    b.text("aa", at(0, 2)).unwrap();
    b.open(Kind::Item, Some(Place { tag: 401, ..at(2, 3) })).unwrap();
    b.attr(Attr::Type, "graphic").unwrap();
    b.attr(Attr::Anchored, "inline").unwrap();
    b.open(Kind::Image, Some(Place { tag: 402, ..Place::text(0, 0, 0) })).unwrap();
    b.attr(Attr::Ppi, "72").unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.text("bb", at(3, 5)).unwrap();
    b.close().unwrap();
    b.close().unwrap();
    let tree = b.finish().unwrap();
    let answer = ask(&tree, "//paragraph/item[@anchored = 'inline']");
    assert_eq!(answer.places.iter().map(|p| (p.thing, p.tag, p.start, p.end)).collect::<Vec<_>>(), [(Thing::Item, 401, 2, 3)]);
    let answer = ask(&tree, "//paragraph/item/image[@ppi < 150]");
    assert_eq!(answer.places.iter().map(|p| (p.thing, p.tag)).collect::<Vec<_>>(), [(Thing::Item, 402)]);
    assert_eq!(places(&tree, "//paragraph[item]/text()"), [(0, 2), (3, 5)]);
    assert_eq!(places(&tree, "//paragraph[item]"), [(0, 5)]);
    assert_eq!(ask(&tree, "string(//paragraph)").values, ["aabb"]);
}

#[test]
fn a_run_is_a_stretch_set_alike_under_a_paragraph_or_a_span() {
    // "aa" plain, "BB" bold by hand, "cc" inside a character style's span: the text is the runs', a run's place its stretch
    let mut b = Builder::new("r.indd");
    b.open(Kind::Story, Some(at(0, 7))).unwrap();
    b.open(Kind::Paragraph, Some(at(0, 6))).unwrap();
    b.open(Kind::Run, Some(at(0, 2))).unwrap();
    b.attr(Attr::Font, "Minion Pro").unwrap();
    b.attr(Attr::FontStyle, "Regular").unwrap();
    b.attr(Attr::Size, "12").unwrap();
    b.text("aa", at(0, 2)).unwrap();
    b.close().unwrap();
    b.open(Kind::Run, Some(at(2, 4))).unwrap();
    b.attr(Attr::Font, "Minion Pro").unwrap();
    b.attr(Attr::FontStyle, "Bold").unwrap();
    b.attr(Attr::Size, "5.5").unwrap();
    b.attr(Attr::Overridden, "true").unwrap();
    b.attr(Attr::Underline, "true").unwrap();
    b.text("BB", at(2, 4)).unwrap();
    b.close().unwrap();
    b.open(Kind::Span, Some(at(4, 6))).unwrap();
    b.attr(Attr::Style, "Bold").unwrap();
    b.open(Kind::Run, Some(at(4, 6))).unwrap();
    b.attr(Attr::FontStyle, "Bold").unwrap();
    b.attr(Attr::Size, "12").unwrap();
    b.text("cc", at(4, 6)).unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.close().unwrap();
    let tree = b.finish().unwrap();
    assert_eq!(places(&tree, "//run[@overridden = 'true']"), [(2, 4)]);
    assert_eq!(places(&tree, "//run[@fontstyle = 'Bold'][not(parent::span)]"), [(2, 4)]);
    assert_eq!(places(&tree, "//run[@size < 6]"), [(2, 4)]);
    assert_eq!(places(&tree, "//run[@underline = 'true' or @strike = 'true']"), [(2, 4)]);
    assert_eq!(places(&tree, "//span/run"), [(4, 6)]);
    assert_eq!(ask(&tree, "string(//paragraph)").values, ["aaBBcc"]);
    assert_eq!(ask(&tree, "distinct-values(//run/@font)").values, ["Minion Pro"]);
}

#[test]
fn a_parent_page_and_a_pasteboard_are_elements_of_their_own() {
    // spread > page > item and spread > pasteboard > item; master > page > item: an object comes back by its number wherever it stands
    let numbered = |tag| Some(Place { tag, ..Place::text(0, 0, 0) });
    let mut b = Builder::new("m.indd");
    b.open(Kind::Spread, None).unwrap();
    b.open(Kind::Page, numbered(500)).unwrap();
    b.open(Kind::Item, numbered(501)).unwrap();
    b.attr(Attr::Style, "Frames:Photo").unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.open(Kind::Pasteboard, None).unwrap();
    b.open(Kind::Item, numbered(502)).unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.open(Kind::Master, None).unwrap();
    b.attr(Attr::Name, "A-Parent").unwrap();
    b.open(Kind::Page, numbered(503)).unwrap();
    b.open(Kind::Item, numbered(504)).unwrap();
    b.close().unwrap();
    b.close().unwrap();
    b.close().unwrap();
    let tree = b.finish().unwrap();
    let tags = |text: &str| ask(&tree, text).places.iter().map(|p| (p.thing, p.tag)).collect::<Vec<_>>();
    assert_eq!(tags("//item[@style = 'Frames:Photo']"), [(Thing::Item, 501)]);
    assert_eq!(tags("//spread/pasteboard/item"), [(Thing::Item, 502)]);
    assert_eq!(tags("//master[@name = 'A-Parent']/page/item"), [(Thing::Item, 504)]);
    assert_eq!(tags("//spread/page | //master/page"), [(Thing::Page, 500), (Thing::Page, 503)]);
    assert_eq!(ask(&tree, "count(//item)").values, ["3"]);
}

#[test]
fn characters_are_taken_as_they_stand() {
    // a control character InDesign uses, a character past the BMP, a marker
    let mut b = Builder::new("c.indd");
    b.open(Kind::Story, None).unwrap();
    b.open(Kind::Paragraph, Some(at(0, 4))).unwrap();
    b.text("a\u{3}\u{20bb7}\u{feff}", at(0, 4)).unwrap();
    b.close().unwrap();
    b.close().unwrap();
    let tree = b.finish().unwrap();
    assert_eq!(ask(&tree, "string-length(//paragraph)").values, ["4"]);
    assert_eq!(ask(&tree, "string-to-codepoints(//paragraph)").values, ["97", "3", "134071", "65279"]);
}

#[test]
fn a_tree_handed_over_wrong_is_refused() {
    let mut b = Builder::new("d.indd");
    assert!(b.close().is_err());
    assert!(b.attr(Attr::Style, "x").is_err());
    assert!(b.text("x", at(0, 1)).is_err());
    b.open(Kind::Story, None).unwrap();
    b.attr(Attr::Id, "1").unwrap();
    assert!(b.attr(Attr::Id, "2").is_err());
    b.text("x", at(0, 1)).unwrap();
    assert!(b.attr(Attr::Style, "late").is_err());
    assert_eq!(b.depth(), 1);
    assert!(b.finish().is_err());
    // nothing but the document
    let empty = Builder::new("").finish().unwrap();
    assert_eq!(empty.node_count(), 1);
    assert_eq!(ask(&empty, "count(//*)").values, ["1"]);
}

#[test]
fn an_expression_that_cannot_be_read_says_where() {
    let Err(fault) = Expression::compile("//paragraph[") else { panic!("compiled") };
    assert_eq!(fault.code, "XPST0003");
    assert!(fault.line == 1 && fault.column > 0, "{fault:?}");
    assert!(fault.words().starts_with("XPST0003 (line 1, column "), "{}", fault.words());
    let Err(fault) = Expression::compile("no:such()") else { panic!("compiled") };
    assert!(fault.code.starts_with("XP"), "{fault:?}");
}

#[test]
fn an_error_while_evaluating_is_the_answer() {
    let tree = sample();
    let expression = Expression::compile("1 idiv 0").unwrap();
    let fault = expression.evaluate(&tree, &RunOptions::default()).unwrap_err();
    assert_eq!(fault.code, "FOAR0001");
    // nothing outside the tree is read
    for text in ["doc('file:///C:/Windows/win.ini')", "unparsed-text('file:///C:/Windows/win.ini')"] {
        let expression = Expression::compile(text).unwrap();
        assert!(expression.evaluate(&tree, &RunOptions::default()).is_err(), "{text}");
    }
    let expression = Expression::compile("environment-variable('PATH')").unwrap();
    assert_eq!(expression.evaluate(&tree, &RunOptions::default()).unwrap(), Answer::default());
}

#[test]
fn an_evaluation_is_waited_for_and_cancelled() {
    let tree = sample();
    let expression = Expression::compile("some $i in 1 to 1000000, $j in 1 to 1000000 satisfies $i * $j = 0").unwrap();
    let mut evaluation = expression.start(&tree, &RunOptions::default());
    assert!(evaluation.wait(Duration::from_millis(50)).is_none());
    evaluation.cancel();
    let began = Instant::now();
    let outcome = loop {
        if let Some(outcome) = evaluation.wait(Duration::from_millis(50)) {
            break outcome.clone();
        }
        assert!(began.elapsed() < Duration::from_secs(10), "the cancel was not heard");
    };
    assert_eq!(outcome.unwrap_err().code, "KXLM0002");
    // ...and the same answer when asked again
    assert_eq!(evaluation.wait(Duration::ZERO).unwrap().clone().unwrap_err().code, "KXLM0002");
    // a time limit ends one too
    let limited = RunOptions { time_limit_ms: 100, ..RunOptions::default() };
    assert_eq!(expression.evaluate(&tree, &limited).unwrap_err().code, "KXLM0002");
}

/// Two documents read as one tree: the same story number and the same stretch in each are two places, a document apart.
#[test]
fn a_set_of_documents_is_one_tree_and_a_place_says_which_document() {
    let mut b = Builder::new_set();
    for (n, name) in [(1, "one.indd"), (2, "two.indd")] {
        b.open(Kind::Document, None).unwrap();
        b.attr(Attr::Name, name).unwrap();
        b.attr(Attr::N, &n.to_string()).unwrap();
        b.open(Kind::Story, Some(at(0, 6))).unwrap();
        b.open(Kind::Paragraph, Some(at(0, 5))).unwrap();
        b.attr(Attr::Style, "Head").unwrap();
        b.text("Intro", at(0, 5)).unwrap();
        b.close().unwrap();
        b.close().unwrap();
        b.close().unwrap();
    }
    let tree = b.finish().unwrap();
    assert_eq!(ask(&tree, "count(/documents/document)").values, ["2"]);
    assert_eq!(ask(&tree, "//paragraph").places.iter().map(|p| p.doc).collect::<Vec<_>>(), [1, 2]);
    // the heading a document before it has too: the second document's alone
    let again = ask(&tree, "/documents/document//paragraph[. = ../../preceding-sibling::document//paragraph]");
    assert_eq!(again.places, [Place { doc: 2, ..at(0, 5) }]);
    // a document stands nowhere in the text
    assert_eq!(ask(&tree, "/documents/document[@name = 'one.indd'][@n = 1]").placeless, 1);
    // A document's element stands in a set alone, under its root alone; and nothing else stands under that root.
    assert!(Builder::new("a.indd").open(Kind::Document, None).is_err());
    let mut nested = Builder::new_set();
    assert!(nested.open(Kind::Story, None).is_err());
    let mut nested = Builder::new_set();
    nested.open(Kind::Document, None).unwrap();
    assert!(nested.open(Kind::Document, None).is_err());
}

fn ask_pair(tree: &DocTree, find: &str, change: &str) -> Answer {
    Expression::compile_pair(find, change).expect("the pair compiles").evaluate(tree, &RunOptions::default()).expect("the pair evaluates")
}

fn written(skip: i32, take: i32, text: &str) -> Option<Change> {
    Some(Change::Write { skip, take, text: text.to_string() })
}

#[test]
fn a_pair_gives_each_place_what_its_text_changes_to() {
    // The change expression is asked of each node the find expression gave, that node its context item; what comes
    // back is the part of the node's text that differs: how far into the place, how much of it goes, what stands there.
    let tree = sample();
    let answer = ask_pair(&tree, "//paragraph[@style = 'Heading 2']", "concat(count(preceding::paragraph[@style = 'Heading 2']) + 1, '. ', .)");
    assert_eq!(answer.places, [at(0, 5), at(6, 9)]);
    assert_eq!(answer.changes, [written(0, 0, "1. "), written(0, 0, "2. ")]);
    // several items are their strings, joined; none is the empty string - the text goes
    assert_eq!(ask_pair(&tree, "//span", "(upper-case(.), 1 + 1)").changes, [written(0, 4, "BOLD2")]);
    assert_eq!(ask_pair(&tree, "//span", "()").changes, [written(0, 4, "")]);
    // the text as it is: nothing to write
    assert_eq!(ask_pair(&tree, "//span", "string(.)").changes, [Some(Change::Same)]);
    // only the middle that differs
    assert_eq!(ask_pair(&tree, "(//paragraph)[1]", "replace(., 'itl', 'ITL')").changes, [written(1, 3, "ITL")]);
}

#[test]
fn an_expression_alone_changes_nothing() {
    let answer = ask(&sample(), "//paragraph[@style = 'Heading 2']");
    assert_eq!(answer.changes, [None, None]);
}

#[test]
fn a_change_is_written_in_the_nodes_own_text_alone() {
    // The third paragraph [10,27): "see " span "bold" " and " ruby (two characters) footnote "note" "." - its string
    // value holds the footnote's text, which stands elsewhere in the story.
    let tree = sample();
    let body = "//paragraph[@style = 'Body'][1]";
    // put in at its head, and inside text of its own: written, whatever else the paragraph holds
    assert_eq!(ask_pair(&tree, body, "concat('* ', .)").changes, [written(0, 0, "* ")]);
    assert_eq!(ask_pair(&tree, body, "replace(., 'see', 'SEE')").changes, [written(0, 3, "SEE")]);
    // over a span's edge: one stretch of the story all the same
    assert_eq!(ask_pair(&tree, body, "replace(., 'bold and', 'x')").changes, [written(4, 8, "x")]);
    // put in at its end: after its last text
    assert_eq!(ask_pair(&tree, body, "concat(., '!')").changes, [written(17, 0, "!")]);
    // the part that differs is the footnote's text, or runs over where the footnote stands: not one stretch of its own
    assert_eq!(ask_pair(&tree, body, "replace(., 'note', 'NOTE')").changes, [Some(Change::Split)]);
    assert_eq!(ask_pair(&tree, body, "upper-case(.)").changes, [Some(Change::Split)]);
    // the footnote itself is a place of its own text
    assert_eq!(ask_pair(&tree, "//footnote", "upper-case(.)").changes, [written(0, 4, "NOTE")]);
    // a paragraph with no text: what it becomes is put in where it stands
    assert_eq!(ask_pair(&tree, "//cell[@column = 2]/paragraph", "'new'").changes, [written(0, 0, "new")]);
    // a table's thing is no text to write, and an attribute is its element's place - not its element's text
    assert_eq!(ask_pair(&tree, "//cell[@column = 1]", "'x'").changes, [None]);
    assert_eq!(ask_pair(&tree, "//span/@style", "upper-case(.)").changes, [None]);
}

#[test]
fn a_pair_keeps_a_place_once_with_its_first_change() {
    let tree = sample();
    let answer = ask_pair(&tree, "(//span, //span/text(), //span)", "position()");
    // (the span and its text are one place - the same text; the change is the first node's)
    assert_eq!(answer.places, [at(14, 18)]);
    assert_eq!(answer.changes, [written(0, 4, "1")]);
    // what stands nowhere and what is no node are counted as before, and are asked for no change
    let mixed = ask_pair(&tree, "(7, /document, //span)", "'x'");
    assert_eq!((mixed.places.len(), mixed.placeless, mixed.values.clone(), mixed.value_count), (1, 1, vec!["7".to_string()], 1));
    assert_eq!(mixed.changes, [written(0, 4, "x")]);
}

#[test]
fn a_pair_says_which_expression_is_at_fault_and_where_in_it() {
    let find = Expression::compile_pair("//paragraph[", ".").err().expect("the find expression does not compile");
    assert_eq!((find.side, find.line), (Some(Side::Find), 1));
    let change = Expression::compile_pair("//paragraph", "\nupper-case(").err().expect("the change expression does not compile");
    assert_eq!((change.side, change.line), (Some(Side::Change), 2));
    // while evaluating: the place is the expression's own, not the pair's
    let tree = sample();
    let failing = Expression::compile_pair("//paragraph\n[@style = 'Body']", "\n\nxs:integer(.)").expect("both compile");
    let fault = failing.evaluate(&tree, &RunOptions::default()).expect_err("a paragraph is no integer");
    assert_eq!((fault.side, fault.line), (Some(Side::Change), 3));
    // an expression alone names no side
    assert_eq!(Expression::compile("//paragraph[").err().expect("no expression").side, None);
}

#[test]
fn a_character_handed_over_as_nothing_is_no_text_to_write_over() {
    // "abc" [0,3), a character at 3 handed over as nothing (a footnote's reference, the footnotes not read), "def" [4,7):
    // one text node, of two parts of the story.
    let mut b = Builder::new("a.indd");
    b.open(Kind::Story, Some(at(0, 7))).unwrap();
    b.open(Kind::Paragraph, Some(at(0, 7))).unwrap();
    b.text("abc", at(0, 3)).unwrap();
    b.text("def", at(4, 7)).unwrap();
    b.close().unwrap();
    b.close().unwrap();
    let tree = b.finish().unwrap();
    let paragraph = "//paragraph";
    // beside it, on either side: written where that part stands
    assert_eq!(ask_pair(&tree, paragraph, "replace(., 'bc', 'X')").changes, [written(1, 2, "X")]);
    assert_eq!(ask_pair(&tree, paragraph, "replace(., 'de', 'X')").changes, [written(4, 2, "X")]);
    assert_eq!(ask_pair(&tree, paragraph, "concat(., '!')").changes, [written(7, 0, "!")]);
    // put in between the two parts: after the text before it
    assert_eq!(ask_pair(&tree, paragraph, "replace(., 'abc', 'abc-')").changes, [written(3, 0, "-")]);
    // over it: not one stretch of the story
    assert_eq!(ask_pair(&tree, paragraph, "replace(., 'cd', 'X')").changes, [Some(Change::Split)]);
}

/// A tree ten thousand elements deep - items in items, as groups in groups - built, asked and given back on half the
/// stack InDesign's main thread has in all (the expression itself runs on the query's own thread). Built without
/// optimizing, the frames are several times larger and the work is given more.
#[test]
fn deep_tree_is_walked() {
    const STACK: usize = if cfg!(debug_assertions) { 16 << 20 } else { 512 << 10 };
    const DEPTH: usize = 10_000;
    let walked = std::thread::Builder::new().stack_size(STACK).spawn(|| {
        let mut b = Builder::new("deep.indd");
        b.open(Kind::Spread, None).unwrap();
        for _ in 0..DEPTH {
            b.open(Kind::Item, None).unwrap();
        }
        for _ in 0..DEPTH {
            b.close().unwrap();
        }
        b.close().unwrap();
        let tree = b.finish().unwrap();
        Expression::compile("//*").unwrap().evaluate(&tree, &RunOptions::default()).map(|answer| (answer.places.len(), answer.placeless))
    });
    // every element: the document's, the spread and the items, none of them standing in the text
    assert_eq!(walked.unwrap().join().unwrap(), Ok((0, DEPTH + 2)));
}
