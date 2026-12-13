//! The tool's answers over a small document's tables, as KIDMCPIndex hands them over.

use super::*;

fn table(name: &str, columns: &[&str], rows: &[&[&str]]) -> Table {
    Table {
        name: name.to_owned(),
        columns: columns.iter().map(|c| (*c).to_owned()).collect(),
        rows: rows.iter().map(|r| r.iter().map(|v| (*v).to_owned()).collect()).collect(),
    }
}

/// One story of three paragraphs (two headings, then a body with a run of a character style), two pages on two spreads,
/// a text frame, a group holding a frame with a picture, and an oval on the pasteboard.
fn document() -> Vec<Table> {
    vec![
        table("stories", &["id", "length"], &[&["10", "13"]]),
        table(
            "paragraphs",
            &["story", "n", "start", "length", "style", "contents"],
            &[
                &["10", "0", "0", "4", "見出し2", "AAA\r"],
                &["10", "1", "4", "4", "見出し2", "BBB\r"],
                &["10", "2", "8", "5", "[基本段落]", "CCdd\r"],
            ],
        ),
        table(
            "runs",
            &["story", "n", "start", "length", "font", "font_style", "size", "char_style", "para_style", "fill", "contents"],
            &[
                &["10", "0", "0", "8", "小塚明朝 Pr6N", "R", "12", "[なし]", "見出し2", "Black", "AAA\rBBB\r"],
                &["10", "1", "8", "2", "小塚明朝 Pr6N", "R", "12", "[なし]", "[基本段落]", "Black", "CC"],
                &["10", "2", "10", "2", "小塚明朝 Pr6N", "B", "12", "強調", "[基本段落]", "Black", "dd"],
                &["10", "3", "12", "1", "小塚明朝 Pr6N", "R", "12", "[なし]", "[基本段落]", "Black", "\r"],
            ],
        ),
        table(
            "pages",
            &["id", "name", "offset", "spread", "master", "top", "left", "bottom", "right"],
            &[&["100", "1", "0", "90", "A-親ページ", "0", "0", "792", "612"], &["101", "2", "1", "91", "A-親ページ", "0", "0", "792", "612"]],
        ),
        table(
            "items",
            &[
                "id", "class", "name", "label", "page", "page_offset", "layer", "parent", "parent_class", "top", "left", "bottom",
                "right", "visible", "locked", "style", "story", "link", "link_status",
            ],
            &[
                &["200", "TextFrame", "", "t1", "1", "0", "L1", "90", "Spread", "10", "20", "110", "220", "1", "0", "[なし]", "10", "", ""],
                &["201", "Group", "", "g", "2", "1", "L1", "91", "Spread", "0", "0", "50", "50", "1", "1", "", "", "", ""],
                &["202", "Rectangle", "", "r", "2", "1", "L1", "201", "Group", "0", "0", "50", "50", "1", "0", "", "", "", ""],
                &["203", "Image", "", "", "2", "1", "L1", "202", "Rectangle", "0", "0", "50", "50", "1", "0", "", "", "a.png", "NORMAL"],
                &["204", "Oval", "", "paste", "", "", "L1", "91", "Spread", "0", "-90", "40", "-50", "0", "0", "", "", "", ""],
                &["205", "Rectangle", "", "master", "A-親ページ", "0", "L1", "80", "MasterSpread", "0", "0", "9", "9", "1", "0", "", "", "", ""],
            ],
        ),
        table("layers", &["id", "name", "visible", "locked"], &[&["5", "L1", "1", "0"]]),
        table(
            "style_names",
            &["kind", "display", "path"],
            &[
                &["paragraph", "[基本段落]", "[Basic Paragraph]"],
                &["paragraph", "見出し2", "見出し2"],
                &["character", "[なし]", "[None]"],
                &["character", "強調", "強調"],
                &["object", "[なし]", "[None]"],
            ],
        ),
    ]
}

fn ask_ok(expression: &str) -> Asked {
    ask("test.indd", &document(), expression, 50, 20_000).unwrap_or_else(|why| panic!("{expression}: {why}"))
}

#[test]
fn a_heading_followed_by_a_heading() {
    let a = ask_ok("//paragraph[@style='見出し2'][following-sibling::paragraph[1]/@style='見出し2']");
    assert_eq!(a.nodes, 1);
    assert!(a.words.contains("paragraph @style=\"見出し2\""), "{}", a.words);
    assert!(a.words.contains("story 10 [0, 3) \"AAA\""), "{}", a.words);
    assert!(a.words.contains("stories.itemByID(10).characters.itemByRange(0, 2)"), "{}", a.words);
}

#[test]
fn values_and_the_paragraphs_own_text() {
    assert_eq!(ask_ok("count(//paragraph)").values, vec!["3".to_owned()]);
    // (its return is not in it - another plug-in's tree)
    assert_eq!(ask_ok("string(//paragraph[1])").values, vec!["AAA".to_owned()]);
    // (the basic paragraph style by its name in every language)
    assert_eq!(ask_ok("string(//paragraph[3]/@style)").values, vec!["[Basic Paragraph]".to_owned()]);
}

#[test]
fn a_span_is_a_run_of_a_character_style() {
    let a = ask_ok("//span");
    assert_eq!(a.nodes, 1);
    assert!(a.words.contains("span @style=\"強調\" - story 10 [10, 12) \"dd\""), "{}", a.words);
    // (no span where the style is none: the body's own text and the span)
    assert_eq!(ask_ok("count(//paragraph[3]/node())").values, vec!["2".to_owned()]);
}

#[test]
fn runs_only_for_an_expression_that_names_them() {
    // (a run that crosses a paragraph's end is cut there)
    assert_eq!(ask_ok("count(//run)").values, vec!["4".to_owned()]);
    assert_eq!(ask_ok("string-join(//run/@fontstyle, ',')").values, vec!["R,R,R,B".to_owned()]);
    assert_eq!(ask_ok("string(//span/run/@font)").values, vec!["小塚明朝 Pr6N".to_owned()]);
}

#[test]
fn the_pages_and_their_objects() {
    assert_eq!(ask_ok("count(//page)").values, vec!["2".to_owned()]);
    assert_eq!(ask_ok("string(//page[@name='2']/@parent)").values, vec!["A-親ページ".to_owned()]);
    assert_eq!(ask_ok("string-join(//item/@type, ',')").values, vec!["text,group,graphic,shape".to_owned()]);
    assert_eq!(ask_ok("string(//page[@name='2']//image/@link)").values, vec!["a.png".to_owned()]);
    // (Find/Change's words for a link's status)
    assert_eq!(ask_ok("string(//image/@status)").values, vec!["ok".to_owned()]);
    assert_eq!(ask_ok("string(//pasteboard/item/@id)").values, vec!["204".to_owned()]);
    assert_eq!(ask_ok("string(//item[@id='204']/@hidden)").values, vec!["true".to_owned()]);
    assert_eq!(ask_ok("string(//item[@id='201']/@locked)").values, vec!["true".to_owned()]);
    assert_eq!(ask_ok("string-join((//item[@id='200']/(@x, @y, @width, @height)), ',')").values, vec!["20,10,200,100".to_owned()]);
    let a = ask_ok("//item[@type='graphic']");
    assert!(a.words.contains("item @type=\"graphic\" @id=\"202\""), "{}", a.words);
    // (a parent page's objects are not in the tree yet)
    assert_eq!(ask_ok("count(//item[@label='master'])").values, vec!["0".to_owned()]);
}

#[test]
fn what_an_expression_needs_read() {
    let w = wants_of("//paragraph");
    assert!(!w.objects && !w.runs);
    assert!(wants_of("//page").objects);
    assert!(!wants_of("//paragraph/@page").objects);
    // (where a paragraph is set: asked for by its words alone - it composes)
    assert!(wants_of("//paragraph/@page").places);
    assert!(wants_of("//paragraph[@overset]").places && wants_of("//paragraph[@lines > 3]").places);
    assert!(wants_of("//paragraph/@*").places && wants_of("serialize(//story)").places);
    assert!(!wants_of("//page").places && !wants_of("//paragraph").places && !wants_of("//paragraph[contains(., '@page')]").places);
    assert_eq!(tables_for(&wants_of("//paragraph[@page = '2']")), vec!["stories", "paragraphs", "runs", "paragraph_places"]);
    assert!(wants_of("//*").objects);
    assert!(!wants_of("//*").runs);
    assert!(wants_of("//run").runs);
    assert!(!wants_of("//paragraph[contains(., 'run')]").runs);
    assert!(!wants_of("(: run :) //paragraph").runs);
    assert!(!wants_of("//paragraph[$run]").runs);
    assert_eq!(tables_for(&wants_of("//paragraph")), vec!["stories", "paragraphs", "runs"]);
    assert_eq!(tables_for(&wants_of("//item")), vec!["stories", "paragraphs", "runs", "pages", "items", "layers"]);
    // (an attribute the objects alone have asks for them)
    assert!(wants_of("//@layer").objects);
}

#[test]
fn what_the_tree_does_not_hold_yet_is_said() {
    assert_eq!(not_held("//table/row/cell"), vec!["table", "row", "cell"]);
    assert_eq!(not_held("//paragraph[@overridden][@page = '3'][@lines][@overset]"), vec!["@overridden"]);
    assert!(not_held("//paragraph[@style = 'table']").is_empty());
    let a = ask_ok("//footnote");
    assert!(a.words.contains("does not hold these yet") && a.words.contains("footnote"), "{}", a.words);
}

#[test]
fn faults_are_said_with_their_code() {
    let why = ask("test.indd", &document(), "//paragraph[", 50, 20_000).unwrap_err();
    assert!(why.starts_with("XPST0003"), "{why}");
    // (a hostile expression ends at a limit, not in a hang)
    let why = ask("test.indd", &document(), "string-join((1 to 100000000) ! string(.), ',')", 50, 20_000).unwrap_err();
    assert!(why.starts_with("KXLM"), "{why}");
    let why = ask("test.indd", &document(), "let $f := function($f, $n) { $f($f, $n + 1) } return $f($f, 0)", 50, 20_000).unwrap_err();
    assert!(why.starts_with("KXLM"), "{why}");
    // (nothing outside the tree)
    assert!(ask("test.indd", &document(), "unparsed-text('C:/Windows/win.ini')", 50, 20_000).is_err());
}

#[test]
fn tables_missing_a_column_are_refused() {
    let mut tables = document();
    tables[1].columns[4] = "styles".to_owned();
    let why = ask("test.indd", &tables, "//paragraph", 50, 20_000).unwrap_err();
    assert!(why.contains("paragraphs") && why.contains("style"), "{why}");
}

#[test]
fn a_style_in_a_group_is_named_by_its_path_and_two_of_one_name_as_they_read() {
    let mut tables = document();
    let names = tables.iter_mut().find(|t| t.name == "style_names").unwrap();
    names.rows[1][2] = "見出し:見出し2".to_owned();
    names.rows.push(vec!["paragraph".to_owned(), "[基本段落]".to_owned(), "A:[基本段落]".to_owned()]);
    let a = ask("test.indd", &tables, "string-join(//paragraph/@style, '|')", 50, 20_000).unwrap();
    assert_eq!(a.values, vec!["見出し:見出し2|見出し:見出し2|[基本段落]".to_owned()]);
    assert!(a.words.contains("two paragraph styles are named \"[基本段落]\""), "{}", a.words);
}

#[test]
fn text_is_cut_in_characters_as_indesign_counts_them_and_markers_are_no_text() {
    // InDesign counts a character outside the BMP as ONE place - a story's length, a paragraph's start and length, the DOM's
    // characters (measured 2026-12-09: three of them before a paragraph put its start at 14, not 17) - so the tree cuts the
    // text in characters, not in UTF-16 units.
    let tables = vec![
        table("stories", &["id", "length"], &[&["7", "5"]]),
        table("paragraphs", &["story", "n", "start", "length", "style", "contents"], &[&["7", "0", "0", "5", "P", "\u{20BB7}X\u{FFFC}Y\r"]]),
        table(
            "runs",
            &["story", "n", "start", "length", "font", "font_style", "size", "char_style", "para_style", "fill", "contents"],
            &[&["7", "0", "0", "1", "F", "R", "10", "[None]", "P", "Black", "\u{20BB7}"], &["7", "1", "1", "4", "F", "R", "10", "C", "P", "Black", "X\u{FFFC}Y\r"]],
        ),
    ];
    let a = ask("t.indd", &tables, "string(//paragraph)", 50, 20_000).unwrap();
    assert_eq!(a.values, vec!["\u{20BB7}XY".to_owned()]);
    let a = ask("t.indd", &tables, "//paragraph", 50, 20_000).unwrap();
    assert!(a.words.contains("story 7 [0, 4)"), "{}", a.words);
    assert!(a.words.contains("stories.itemByID(7).characters.itemByRange(0, 3)"), "{}", a.words);
    let a = ask("t.indd", &tables, "//span", 50, 20_000).unwrap();
    assert!(a.words.contains("span @style=\"C\" - story 7 [1, 4) \"XY\""), "{}", a.words);
    assert!(a.words.contains("stories.itemByID(7).characters.itemByRange(1, 3)"), "{}", a.words);
}

#[test]
fn many_values_are_counted_and_the_first_kept() {
    let a = ask_ok("for $i in 1 to 20 return $i");
    assert_eq!(a.value_count, 20);
    assert_eq!(a.values.len(), 16);
    assert!(a.words.contains("the first 16 of 20 values"), "{}", a.words);
}

#[test]
fn a_name_the_tree_does_not_have_is_said_with_the_nearest() {
    let a = ask_ok("//paragrah");
    assert!(a.words.contains("no element paragrah (paragraph?)"), "{}", a.words);
    assert!(a.words.contains("its elements: "), "{}", a.words);
    let a = ask_ok("//paragraph[@pstyle = '見出し2']");
    assert!(a.words.contains("no attribute @pstyle (@style?)"), "{}", a.words);
    let a = ask_ok("//para");
    assert!(a.words.contains("no element para (paragraph?)"), "{}", a.words);
}

#[test]
fn a_dom_name_is_told_its_name_in_the_tree() {
    let a = ask_ok("//textFrame");
    assert!(a.words.contains("no element textFrame (item"), "{}", a.words);
    let a = ask_ok("//paragraph[@appliedParagraphStyle = 'x']");
    assert!(a.words.contains("no attribute @appliedParagraphStyle (@style?)"), "{}", a.words);
}

#[test]
fn keywords_functions_types_and_known_names_are_not_said() {
    for e in [
        "for $s in distinct-values(//paragraph/@style) return $s || ': ' || count(//paragraph[@style = $s])",
        "//paragraph[1] instance of element(paragraph)",
        "xs:integer('3') + 1",
        "if (count(//span) gt 0) then 'y' else 'n'",
        "//item[@x div 2 > 1 and @y mod 2 = 0 or @width idiv 3 ne 1]",
        "map { 'a': 1 }?a",
        "every $p in //paragraph satisfies $p/@style",
        "some $p in //paragraph satisfies $p/@style eq 'x'",
        "let $n := 2 return //paragraph[$n] treat as element()",
        "('3' cast as xs:integer) + 1, '4' castable as xs:integer, (1 to 3) ! string()",
        "//paragraph union //span intersect //paragraph except //run",
        "//paragraph/following-sibling::paragraph/ancestor-or-self::story/@id",
        "//item[@label = 'g']/@type | //image/@status | //item/@hidden",
    ] {
        let a = ask_ok(e);
        assert!(!a.words.contains("the tree has no"), "{e}: {}", a.words);
    }
}

#[test]
fn text_looked_for_under_a_page_is_pointed_to_its_story() {
    let a = ask_ok("//page[2]//paragraph");
    assert!(a.words.contains("text does not stand under pages or items"), "{}", a.words);
    assert!(a.words.contains("a page's text: //paragraph[@page = '2']"), "{}", a.words);
    let a = ask_ok("count(//item[@label = 't1']//paragraph)");
    assert!(a.words.contains("text does not stand under pages or items"), "{}", a.words);
    let a = ask_ok("(count(//page), count(//paragraph))");
    assert!(!a.words.contains("text does not stand under"), "{}", a.words);
}

/// The document with where its paragraphs are set, as the tool reads it (story, start, the page it starts on - none on the
/// pasteboard -, whether it is overset, its lines): the first on page 1, the second on the pasteboard, the third starting on
/// page 2 and running past the last frame.
fn placed() -> Vec<Table> {
    let mut tables = document();
    tables.push(table(
        "paragraph_places",
        &["story", "start", "page", "overset", "lines"],
        &[&["10", "0", "1", "0", "1"], &["10", "4", "", "0", "1"], &["10", "8", "2", "1", "2"]],
    ));
    tables
}

#[test]
fn a_paragraph_says_the_page_it_starts_on_whether_it_is_overset_and_its_lines() {
    let at = |expression: &str| ask("test.indd", &placed(), expression, 50, 20_000).unwrap_or_else(|why| panic!("{expression}: {why}"));
    let a = at("//paragraph[@page = '2']");
    assert_eq!(a.nodes, 1, "{}", a.words);
    assert!(a.words.contains("@page=\"2\" @overset=\"true\" @lines=\"2\""), "{}", a.words);
    assert!(!a.words.contains("does not hold these yet") && !a.words.contains("the tree has no"), "{}", a.words);
    // (on the pasteboard: no @page; set in its frame: no @overset)
    assert_eq!(at("(count(//paragraph[@page]), count(//paragraph[@overset]), sum(//paragraph/@lines))").values, vec!["2", "1", "4"]);
    // (headings on a page, as one asks it)
    assert_eq!(at("//paragraph[@page = '1'][@style = '見出し2']").nodes, 1);
    // (a tree read without them has none - and an expression that asks for them is not answered without them)
    assert!(ask("test.indd", &document(), "//paragraph[@page = '2']", 50, 20_000).is_err());
}

#[test]
fn what_an_answer_found_is_handed_as_the_documents_things() {
    let found = |expression: &str, most: usize| {
        start("test.indd", &document(), expression, &Limits { time_limit_ms: 20_000, timezone_minutes: 0 })
            .and_then(|question| question.found(most))
            .unwrap_or_else(|why| panic!("{expression}: {why}"))
    };
    // (a paragraph: its text less its return; a span: its stretch)
    let f = found("//paragraph[@style = '見出し2']", 100);
    assert_eq!(f.targets, vec![Some(Target::Text { story: 10, start: 0, end: 3 }), Some(Target::Text { story: 10, start: 4, end: 7 })]);
    assert_eq!((f.nodes, f.value_count), (2, 0));
    assert_eq!(found("//span", 100).targets, vec![Some(Target::Text { story: 10, start: 10, end: 12 })]);
    // (a text node: its stretch - the paragraph's own text, not its span's)
    assert_eq!(found("//paragraph[3]/text()", 100).targets, vec![Some(Target::Text { story: 10, start: 8, end: 10 })]);
    let a = ask_ok("//paragraph[3]/text()");
    assert!(a.words.contains("text() - story 10 [8, 10) \"CC\" - stories.itemByID(10).characters.itemByRange(8, 9)"), "{}", a.words);
    // (a story, a page, an item, a picture: by its id)
    assert_eq!(found("//story", 100).targets, vec![Some(Target::Object(10))]);
    assert_eq!(found("(//page)[2]", 100).targets, vec![Some(Target::Object(101))]);
    assert_eq!(found("//spread[2]/page/..", 100).targets, vec![Some(Target::Object(91))]);
    assert_eq!(found("//item[@label = 't1']", 100).targets, vec![Some(Target::Object(200))]);
    assert_eq!(found("//image", 100).targets, vec![Some(Target::Object(203))]);
    // (values come as values)
    let f = found("count(//paragraph), //paragraph[1]/@style ! string()", 100);
    assert!(f.targets.is_empty());
    assert_eq!(f.values, vec!["3", "見出し2"]);
    // (no more than asked for are handed - how many there were is said)
    let f = found("//paragraph", 2);
    assert_eq!((f.targets.len(), f.nodes, f.placeless), (2, 3, 0));
    // (a node that is none of the document's things - the document node itself - is counted apart, never handed)
    let f = found("/, //story", 100);
    assert_eq!((f.targets.clone(), f.nodes, f.placeless), (vec![Some(Target::Object(10))], 2, 1));
    // (a fault is the expression's, its code first)
    let why = start("test.indd", &document(), "//paragraph[", &Limits { time_limit_ms: 20_000, timezone_minutes: 0 }).and_then(|q| q.found(10)).unwrap_err();
    assert!(why.starts_with("XPST0003"), "{why}");
}

/// A page with a picture, a short small text just under it and a long body below, with the text frames' table.
fn laid_out(body: &str) -> Vec<Table> {
    let item_columns = [
        "id", "class", "name", "label", "page", "page_offset", "layer", "parent", "parent_class", "top", "left", "bottom", "right",
        "visible", "locked", "style", "story", "link", "link_status",
    ];
    vec![
        table("stories", &["id", "length", "contents"], &[&["20", "30", "A view of the harbour at dawn\r"], &["21", "1500", body]]),
        table(
            "paragraphs",
            &["story", "n", "start", "length", "style", "contents"],
            &[&["20", "0", "0", "30", "P1", "A view of the harbour at dawn\r"], &["21", "0", "0", "1500", "P2", body]],
        ),
        table(
            "runs",
            &["story", "n", "start", "length", "font", "font_style", "size", "char_style", "para_style", "fill", "contents"],
            &[
                &["20", "0", "0", "30", "F", "R", "8", "[なし]", "P1", "Black", "A view of the harbour at dawn\r"],
                &["21", "0", "0", "1500", "F", "R", "10", "[なし]", "P2", "Black", body],
            ],
        ),
        table("pages", &["id", "name", "offset", "spread", "master", "top", "left", "bottom", "right"], &[&["100", "1", "0", "90", "", "0", "0", "800", "600"]]),
        table(
            "items",
            &item_columns,
            &[
                &["300", "Rectangle", "", "", "1", "0", "L1", "90", "Spread", "40", "40", "400", "560", "1", "0", "", "", "", ""],
                &["301", "Image", "", "", "1", "0", "L1", "300", "Rectangle", "40", "40", "400", "560", "1", "0", "", "", "a.png", "NORMAL"],
                &["302", "TextFrame", "", "", "1", "0", "L1", "90", "Spread", "406", "40", "430", "560", "1", "0", "", "20", "", ""],
                &["303", "TextFrame", "", "", "1", "0", "L1", "90", "Spread", "460", "40", "760", "560", "1", "0", "", "21", "", ""],
            ],
        ),
        table(
            "text_frames",
            &["story", "n", "id", "class", "columns", "direction"],
            &[&["20", "0", "302", "TextFrame", "1", "HORIZONTAL"], &["21", "0", "303", "TextFrame", "1", "HORIZONTAL"]],
        ),
        table("layers", &["id", "name", "visible", "locked"], &[&["5", "L1", "1", "0"]]),
    ]
}

#[test]
fn reading_order_is_asked_only_when_named() {
    assert!(!tables_for(&wants_of("//item")).contains(&"text_frames"));
    assert!(!wants_of("//item[@x > 3]").reading);
    assert!(tables_for(&wants_of("//item[@order]")).contains(&"text_frames"));
    assert!(tables_for(&wants_of("//item[@role = 'caption']")).contains(&"article_members"));
    let caption = wants_of("//*[@caption-of]");
    assert!(caption.reading && caption.objects);
    assert!(wants_of("//item/@*").reading);
}

#[test]
fn items_carry_their_order_and_role() {
    let body = format!("{}\r", "w".repeat(1499));
    let tables = laid_out(&body);
    let values = |e: &str| ask("t.indd", &tables, e, 50, 20_000).unwrap_or_else(|why| panic!("{e}: {why}")).values;
    assert_eq!(values("string-join(for $n in 1 to 3 return string(//item[@order = $n]/@id), ',')"), vec!["300,302,303".to_owned()]);
    assert_eq!(values("string(//item[@role = 'caption']/@caption-of)"), vec!["300".to_owned()]);
    assert_eq!(values("string(//item[@id = '300']/@role)"), vec!["figure".to_owned()]);
    assert_eq!(values("string(//item[@id = '303']/@role)"), vec!["body".to_owned()]);
    let why = values("string(//item[@id = '302']/@why)");
    assert!(why[0].starts_with("likely: below figure 300 by 6pt"), "{why:?}");
}

#[test]
fn an_unknown_reading_name_says_the_nearest() {
    assert!(unknown_names("//item[@roll = 'caption']").contains(&"no attribute @roll (@role?)".to_owned()), "{:?}", unknown_names("//item[@roll]"));
    assert!(unknown_names("//item[@readingOrder]").iter().any(|n| n.contains("@order?")), "{:?}", unknown_names("//item[@readingOrder]"));
}

#[test]
fn a_direction_is_read_by_its_word_not_its_type_name() {
    let body = format!("{}\r", "w".repeat(1499));
    let mut tables = laid_out(&body);
    let frames = tables.iter_mut().find(|t| t.name == "text_frames").unwrap();
    for row in &mut frames.rows {
        row[5] = "StoryHorizontalOrVertical.HORIZONTAL".to_owned();
    }
    // the two texts side by side under the picture: left to right if horizontal, right to left if vertical
    let items = tables.iter_mut().find(|t| t.name == "items").unwrap();
    for (id, bounds) in [("302", ["406", "40", "760", "280"]), ("303", ["406", "300", "760", "560"])] {
        let row = items.rows.iter_mut().find(|r| r[0] == id).unwrap();
        for (k, v) in bounds.iter().enumerate() {
            row[9 + k] = (*v).to_owned();
        }
    }
    let values = |e: &str| ask("t.indd", &tables, e, 50, 20_000).unwrap_or_else(|why| panic!("{e}: {why}")).values;
    // read as vertical, the body (most of the characters) would turn the page right to left - and the order with it
    assert_eq!(values("string-join(for $n in 1 to 3 return string(//item[@order = $n]/@id), ',')"), vec!["300,302,303".to_owned()]);
}

#[test]
fn an_empty_frame_made_for_a_picture_is_read_as_one_at_any_size() {
    let body = format!("{}\r", "w".repeat(1499));
    let mut tables = laid_out(&body);
    // the picture taken out of its frame, the frame made a 60pt thumbnail with the caption under it
    let items = tables.iter_mut().find(|t| t.name == "items").unwrap();
    items.rows.retain(|r| r[0] != "301");
    items.columns.extend(["fill", "content_type"].map(str::to_owned));
    for row in &mut items.rows {
        let (fill, kind) = if row[0] == "300" { ("Paper", "GRAPHIC_TYPE") } else { ("None", "TEXT_TYPE") };
        row.extend([fill.to_owned(), kind.to_owned()]);
    }
    for (id, bounds) in [("300", ["40", "40", "100", "100"]), ("302", ["106", "40", "118", "100"])] {
        let row = items.rows.iter_mut().find(|r| r[0] == id).unwrap();
        for (k, v) in bounds.iter().enumerate() {
            row[9 + k] = (*v).to_owned();
        }
    }
    let values = |e: &str| ask("t.indd", &tables, e, 50, 20_000).unwrap_or_else(|why| panic!("{e}: {why}")).values;
    assert_eq!(values("string(//item[@id = '300']/@role)"), vec!["figure".to_owned()], "{:?}", values("string(//item[@id = '300']/@why)"));
    assert_eq!(values("string(//item[@id = '302']/@caption-of)"), vec!["300".to_owned()]);
}

#[test]
fn what_lies_deeper_than_the_tree_goes_is_counted() {
    let mut tables = document();
    let items = tables.iter_mut().find(|t| t.name == "items").unwrap();
    // seventy groups, each inside the one before, and a rectangle in the last: 71 objects on the first page
    for k in 0..71u32 {
        let id = (300 + k).to_string();
        let (parent, parent_class) = if k == 0 { ("90".to_owned(), "Spread") } else { ((299 + k).to_string(), "Group") };
        let class = if k == 70 { "Rectangle" } else { "Group" };
        let row = [id.as_str(), class, "", "", "1", "0", "L1", parent.as_str(), parent_class, "0", "0", "10", "10", "1", "0", "", "", "", ""];
        items.rows.push(row.iter().map(|v| (*v).to_owned()).collect());
    }
    let a = ask("test.indd", &tables, "count(//item)", 50, 20_000).unwrap();
    let held: usize = a.values[0].parse().unwrap();
    assert!(held < 75, "{}", a.words);
    assert!(a.words.contains(&format!("{} object(s) nested more than 64 deep", 75 - held)), "{}", a.words);
    // (a document without such nesting says nothing of it)
    assert!(!ask_ok("count(//item)").words.contains("more than 64 deep"));
    // (what a script's kesXPath is handed carries no words: it is refused, not answered short)
    let limits = Limits { time_limit_ms: 20_000, timezone_minutes: 0 };
    let why = start("test.indd", &tables, "count(//item)", &limits).and_then(|q| q.found(10)).map(|f| f.values).unwrap_err();
    assert!(why.contains("6 object(s) nested more than 64 deep"), "{why}");
    // (an expression that does not read the objects is answered as before)
    assert!(start("test.indd", &tables, "count(//paragraph)", &limits).and_then(|q| q.found(10)).is_ok());
}
