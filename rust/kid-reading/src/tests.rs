//! What the reading makes of small pages laid out by hand.

use super::*;
use std::time::Instant;

const PAGE: Rect = Rect { left: 0.0, top: 0.0, right: 600.0, bottom: 800.0 };

fn page(id: u32, spread: u32, offset: u32) -> Page {
    Page { id, spread, offset, rect: PAGE }
}

fn block(id: u32, content: Content, l: f64, t: f64, r: f64, b: f64) -> Block {
    Block {
        id,
        page: Some(1),
        rect: Rect::new(l, t, r, b),
        rotation: 0.0,
        content,
        story: if content == Content::Text { Some(1000 + id) } else { None },
        thread: if content == Content::Text { Some(0) } else { None },
        direction: Direction::Horizontal,
        chars: if content == Content::Text { 120 } else { 0 },
        paragraphs: if content == Content::Text { 1 } else { 0 },
        tables: 0,
        size: 10.0,
        style: String::new(),
        painted: content == Content::Empty,
        for_a_picture: false,
        page_number: false,
        counted: true,
        group: None,
        text: String::new(),
    }
}

fn text(id: u32, l: f64, t: f64, r: f64, b: f64) -> Block {
    block(id, Content::Text, l, t, r, b)
}

/// The ids read, in their order; what has no order left out.
fn order_of(pages: &[Page], blocks: &[Block]) -> Vec<u32> {
    let mut read: Vec<(u32, u32)> = read(pages, blocks, &[]).iter().filter_map(|r| r.order.map(|o| (o, r.id))).collect();
    read.sort();
    read.into_iter().map(|(_, id)| id).collect()
}

#[test]
fn a_headline_over_two_columns_reads_headline_then_left_then_right() {
    let blocks = [text(3, 310.0, 120.0, 560.0, 760.0), text(1, 40.0, 40.0, 560.0, 100.0), text(2, 40.0, 120.0, 290.0, 760.0)];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![1, 2, 3]);
}

#[test]
fn a_two_by_two_grid_reads_row_by_row_when_the_rows_gap_is_wider() {
    // rows 60 apart, columns 40
    let blocks = [
        text(4, 320.0, 440.0, 560.0, 760.0),
        text(1, 40.0, 40.0, 280.0, 380.0),
        text(3, 40.0, 440.0, 280.0, 760.0),
        text(2, 320.0, 40.0, 560.0, 380.0),
    ];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![1, 2, 3, 4]);
    // columns 80 apart, rows 20: column by column
    let blocks = [
        text(4, 360.0, 400.0, 560.0, 760.0),
        text(1, 40.0, 40.0, 280.0, 380.0),
        text(2, 40.0, 400.0, 280.0, 760.0),
        text(3, 360.0, 40.0, 560.0, 380.0),
    ];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![1, 2, 3, 4]);
}

#[test]
fn a_full_page_background_does_not_block_the_cuts() {
    let mut background = block(9, Content::Empty, 0.0, 0.0, 600.0, 800.0);
    background.painted = true;
    let photo = block(8, Content::Image, -10.0, -10.0, 610.0, 810.0);
    let blocks = [background, photo, text(3, 310.0, 120.0, 560.0, 760.0), text(1, 40.0, 40.0, 560.0, 100.0), text(2, 40.0, 120.0, 290.0, 760.0)];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![1, 2, 3]);
}

#[test]
fn text_over_a_picture_is_ordered_by_its_reading_corner() {
    let blocks = [text(2, 60.0, 400.0, 540.0, 480.0), block(1, Content::Image, 40.0, 40.0, 560.0, 500.0), text(3, 40.0, 560.0, 560.0, 760.0)];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![1, 2, 3]);
}

#[test]
fn a_thousand_blocks_are_ordered_within_a_second() {
    let mut blocks = Vec::new();
    for i in 0..1000u32 {
        let (col, row) = (f64::from(i % 25), f64::from(i / 25));
        blocks.push(text(i + 1, col * 24.0, row * 20.0, col * 24.0 + 20.0, row * 20.0 + 16.0));
    }
    let started = Instant::now();
    let order = order_of(&[page(1, 1, 0)], &blocks);
    assert!(started.elapsed().as_secs_f64() < 1.0, "{:?}", started.elapsed());
    assert_eq!(order, (1..=1000).collect::<Vec<u32>>());
}

#[test]
fn each_spread_counts_from_one() {
    let mut second = text(5, 40.0, 40.0, 560.0, 100.0);
    second.page = Some(2);
    let blocks = [text(1, 40.0, 40.0, 560.0, 100.0), second];
    let readings = read(&[page(1, 1, 0), page(2, 2, 1)], &blocks, &[]);
    assert_eq!(readings.iter().map(|r| r.order).collect::<Vec<_>>(), vec![Some(1), Some(1)]);
}

fn vertical(id: u32, l: f64, t: f64, r: f64, b: f64) -> Block {
    let mut b = text(id, l, t, r, b);
    b.direction = Direction::Vertical;
    b
}

#[test]
fn vertical_columns_read_right_to_left() {
    let blocks = [vertical(3, 40.0, 40.0, 200.0, 760.0), vertical(1, 420.0, 40.0, 560.0, 760.0), vertical(2, 230.0, 40.0, 390.0, 760.0)];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![1, 2, 3]);
}

#[test]
fn a_vertical_title_on_the_right_comes_before_the_bands() {
    let blocks = [vertical(3, 40.0, 420.0, 500.0, 760.0), vertical(2, 40.0, 40.0, 500.0, 380.0), vertical(1, 520.0, 40.0, 580.0, 760.0)];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![1, 2, 3]);
}

#[test]
fn a_turned_horizontal_caption_is_not_vertical() {
    // a long horizontal text turned a quarter: still horizontal, so the page still reads left to right
    let mut turned = text(3, 570.0, 40.0, 590.0, 760.0);
    turned.rotation = 90.0;
    turned.chars = 2000;
    let blocks = [text(2, 310.0, 40.0, 550.0, 760.0), turned, text(1, 40.0, 40.0, 290.0, 760.0)];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![1, 2, 3]);
}

#[test]
fn a_spread_reads_its_pages_by_offset() {
    // bound on the right: the first page of the spread stands on the right
    let right = Page { id: 7, spread: 1, offset: 0, rect: Rect::new(600.0, 0.0, 1200.0, 800.0) };
    let left = Page { id: 3, spread: 1, offset: 1, rect: Rect::new(0.0, 0.0, 600.0, 800.0) };
    let mut on_left = vertical(1, 40.0, 40.0, 560.0, 760.0);
    on_left.page = Some(3);
    let mut on_right = vertical(2, 640.0, 40.0, 1160.0, 760.0);
    on_right.page = Some(7);
    let readings = read(&[left, right], &[on_left, on_right], &[]);
    assert_eq!(readings.iter().map(|r| r.order).collect::<Vec<_>>(), vec![Some(2), Some(1)]);
}

#[test]
fn a_later_frame_of_a_story_never_comes_before_an_earlier() {
    let mut second = text(2, 40.0, 120.0, 290.0, 400.0);
    second.story = Some(50);
    second.thread = Some(1);
    let mut first = text(1, 40.0, 420.0, 290.0, 760.0);
    first.story = Some(50);
    first.thread = Some(0);
    let blocks = [text(9, 40.0, 40.0, 560.0, 100.0), second, first, text(4, 310.0, 120.0, 560.0, 760.0)];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![9, 1, 2, 4]);
}

#[test]
fn what_is_not_counted_gets_no_order() {
    let mut hidden = text(2, 40.0, 120.0, 560.0, 200.0);
    hidden.counted = false;
    let mut pasteboard = text(3, -300.0, 40.0, -60.0, 200.0);
    pasteboard.page = None;
    let mut rule = block(4, Content::Empty, 40.0, 300.0, 560.0, 301.0);
    rule.painted = true;
    let empty = text(5, 40.0, 400.0, 560.0, 500.0);
    let empty = Block { chars: 0, ..empty };
    let blocks = [text(1, 40.0, 40.0, 560.0, 100.0), hidden, pasteboard, rule, empty];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(readings.iter().map(|r| r.order).collect::<Vec<_>>(), vec![Some(1), None, None, None, None]);
}

fn sized(mut b: Block, chars: usize, size: f64) -> Block {
    b.chars = chars;
    b.size = size;
    b
}

fn styled(mut b: Block, style: &str) -> Block {
    b.style = style.to_owned();
    b
}

fn reading_of(readings: &[Reading], id: u32) -> &Reading {
    readings.iter().find(|r| r.id == id).expect("a reading for every block")
}

/// A picture, a short small text just under it, and the body below.
fn picture_and_caption(caption_style: &str) -> Vec<Block> {
    vec![
        block(1, Content::Image, 40.0, 40.0, 560.0, 400.0),
        styled(sized(text(2, 40.0, 406.0, 560.0, 430.0), 40, 8.0), caption_style),
        sized(text(3, 40.0, 460.0, 560.0, 760.0), 1500, 10.0),
    ]
}

#[test]
fn a_short_text_under_a_picture_is_its_caption() {
    let readings = read(&[page(1, 1, 0)], &picture_and_caption("P2"), &[]);
    let caption = reading_of(&readings, 2);
    assert_eq!((caption.role, caption.caption_of, caption.certainty), (Role::Caption, Some(1), Certainty::Likely), "{}", caption.why);
    assert!(caption.why.contains("below figure 1 by 6pt"), "{}", caption.why);
    let figure = reading_of(&readings, 1);
    assert_eq!((figure.role, figure.certainty), (Role::Figure, Certainty::Sure));
}

#[test]
fn a_named_caption_beside_the_picture_is_sure() {
    let blocks = [
        block(1, Content::Image, 40.0, 40.0, 400.0, 400.0),
        styled(sized(text(2, 410.0, 300.0, 560.0, 400.0), 60, 8.0), "キャプション"),
        sized(text(3, 40.0, 460.0, 560.0, 760.0), 1500, 10.0),
    ];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    let caption = reading_of(&readings, 2);
    assert_eq!((caption.role, caption.caption_of, caption.certainty), (Role::Caption, Some(1), Certainty::Sure), "{}", caption.why);
}

#[test]
fn a_grouped_text_is_the_caption_of_its_picture() {
    let mut picture = block(1, Content::Image, 40.0, 40.0, 560.0, 400.0);
    picture.group = Some(70);
    let mut caption = sized(text(2, 40.0, 450.0, 560.0, 470.0), 40, 10.0);
    caption.group = Some(70);
    let blocks = [picture, caption, sized(text(3, 40.0, 500.0, 560.0, 760.0), 1500, 10.0)];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    let caption = reading_of(&readings, 2);
    assert_eq!((caption.role, caption.caption_of), (Role::Caption, Some(1)), "{}", caption.why);
    assert!(caption.why.contains("grouped with figure 1"), "{}", caption.why);
}

#[test]
fn a_page_number_at_the_foot_is_a_folio() {
    let mut marker = sized(text(2, 280.0, 770.0, 320.0, 785.0), 1, 8.0);
    marker.page_number = true;
    let mut digits = sized(text(4, 500.0, 770.0, 560.0, 785.0), 2, 8.0);
    digits.text = "12".to_owned();
    let blocks = [sized(text(1, 40.0, 40.0, 560.0, 700.0), 1500, 10.0), marker, digits];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!((reading_of(&readings, 2).role, reading_of(&readings, 2).certainty), (Role::Folio, Certainty::Sure));
    assert_eq!((reading_of(&readings, 4).role, reading_of(&readings, 4).certainty), (Role::Folio, Certainty::Likely));
}

#[test]
fn the_same_short_text_at_the_head_of_two_pages_is_a_running_head() {
    let left = Page { id: 1, spread: 1, offset: 0, rect: Rect::new(0.0, 0.0, 600.0, 800.0) };
    let right = Page { id: 2, spread: 1, offset: 1, rect: Rect::new(600.0, 0.0, 1200.0, 800.0) };
    let head_left = styled(sized(text(1, 40.0, 15.0, 300.0, 30.0), 12, 8.0), "R1");
    let mut head_right = styled(sized(text(2, 900.0, 15.0, 1160.0, 30.0), 12, 8.0), "R1");
    head_right.page = Some(2);
    let mut body_right = sized(text(4, 640.0, 60.0, 1160.0, 760.0), 1500, 10.0);
    body_right.page = Some(2);
    let blocks = [head_left, head_right, sized(text(3, 40.0, 60.0, 560.0, 760.0), 1500, 10.0), body_right];
    let readings = read(&[left, right], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1).role, Role::RunningHead, "{}", reading_of(&readings, 1).why);
    assert_eq!(reading_of(&readings, 2).role, Role::RunningHead);
    assert_eq!(reading_of(&readings, 3).role, Role::Body);
}

#[test]
fn a_large_short_first_frame_is_a_heading() {
    let blocks = [sized(text(1, 40.0, 40.0, 560.0, 100.0), 20, 28.0), sized(text(2, 40.0, 120.0, 560.0, 760.0), 1500, 10.0)];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!((reading_of(&readings, 1).role, reading_of(&readings, 1).certainty), (Role::Heading, Certainty::Likely));
}

#[test]
fn a_huge_letter_is_an_ornament_not_a_heading() {
    let blocks = [sized(text(1, 40.0, 40.0, 200.0, 240.0), 1, 160.0), sized(text(2, 220.0, 40.0, 560.0, 760.0), 1500, 10.0)];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1).role, Role::Decoration, "{}", reading_of(&readings, 1).why);
}

#[test]
fn a_threaded_long_story_is_body() {
    let mut first = sized(text(1, 40.0, 40.0, 290.0, 760.0), 3000, 10.0);
    first.story = Some(77);
    let mut second = sized(text(2, 310.0, 40.0, 560.0, 760.0), 3000, 10.0);
    second.story = Some(77);
    second.thread = Some(1);
    let readings = read(&[page(1, 1, 0)], &[first, second], &[]);
    assert_eq!(reading_of(&readings, 1).role, Role::Body);
    assert_eq!(reading_of(&readings, 2).role, Role::Body);
}

#[test]
fn text_on_a_painted_box_is_a_sidebar() {
    let blocks = [
        block(5, Content::Empty, 300.0, 400.0, 560.0, 760.0),
        sized(text(6, 310.0, 410.0, 550.0, 750.0), 400, 9.0),
        sized(text(7, 40.0, 40.0, 280.0, 760.0), 2000, 10.0),
    ];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 6).role, Role::Sidebar, "{}", reading_of(&readings, 6).why);
    assert_eq!((reading_of(&readings, 5).role, reading_of(&readings, 5).order), (Role::Decoration, None));
    assert_eq!((reading_of(&readings, 7).order, reading_of(&readings, 6).order), (Some(1), Some(2)));
}

#[test]
fn names_hidden_the_layout_still_decides() {
    let named = [
        styled(sized(text(1, 40.0, 40.0, 560.0, 100.0), 20, 28.0), "見出し"),
        block(2, Content::Image, 40.0, 120.0, 560.0, 400.0),
        styled(sized(text(3, 40.0, 406.0, 560.0, 430.0), 40, 8.0), "キャプション"),
        styled(sized(text(4, 40.0, 460.0, 560.0, 760.0), 1500, 10.0), "本文"),
    ];
    let hidden: Vec<Block> = named.iter().enumerate().map(|(i, b)| styled(b.clone(), &format!("P{i}"))).collect();
    let (with, without) = (read(&[page(1, 1, 0)], &named, &[]), read(&[page(1, 1, 0)], &hidden, &[]));
    for id in [1, 3, 4] {
        let (a, b) = (reading_of(&with, id), reading_of(&without, id));
        assert_eq!((a.role, a.caption_of), (b.role, b.caption_of), "{id}: {} / {}", a.why, b.why);
        assert_eq!((a.certainty, b.certainty), (Certainty::Sure, Certainty::Likely), "{id}");
    }
    assert_eq!(reading_of(&with, 1).role, Role::Heading);
    assert_eq!(reading_of(&with, 4).role, Role::Body);
}

#[test]
fn articles_give_the_order_of_their_members() {
    let blocks = [text(1, 40.0, 40.0, 560.0, 100.0), text(2, 40.0, 120.0, 290.0, 760.0), text(3, 310.0, 120.0, 560.0, 760.0)];
    let readings = read(&[page(1, 1, 0)], &blocks, &[vec![3, 1]]);
    assert_eq!(readings.iter().map(|r| r.order).collect::<Vec<_>>(), vec![Some(2), Some(3), Some(1)]);
    assert!(reading_of(&readings, 3).why.contains("the Articles panel"), "{}", reading_of(&readings, 3).why);
    assert!(!reading_of(&readings, 2).why.contains("the Articles panel"), "{}", reading_of(&readings, 2).why);
}

#[test]
fn an_article_member_that_is_a_group_brings_its_items_in_their_order() {
    let mut a = text(2, 40.0, 120.0, 290.0, 760.0);
    a.group = Some(60);
    let mut b = text(3, 310.0, 120.0, 560.0, 760.0);
    b.group = Some(60);
    let blocks = [text(1, 40.0, 40.0, 560.0, 100.0), a, b];
    let readings = read(&[page(1, 1, 0)], &blocks, &[vec![60]]);
    assert_eq!(readings.iter().map(|r| r.order).collect::<Vec<_>>(), vec![Some(3), Some(1), Some(2)]);
}

#[test]
fn a_large_title_at_the_same_place_on_two_pages_is_no_running_head() {
    let left = Page { id: 1, spread: 1, offset: 0, rect: Rect::new(0.0, 0.0, 600.0, 800.0) };
    let right = Page { id: 2, spread: 2, offset: 1, rect: Rect::new(0.0, 0.0, 600.0, 800.0) };
    let one = styled(sized(text(1, 40.0, 40.0, 560.0, 90.0), 16, 30.0), "[Basic Paragraph]");
    let mut two = styled(sized(text(2, 40.0, 40.0, 560.0, 90.0), 3, 30.0), "[Basic Paragraph]");
    two.page = Some(2);
    let mut body_two = sized(text(4, 40.0, 120.0, 560.0, 760.0), 1500, 10.0);
    body_two.page = Some(2);
    let blocks = [one, two, sized(text(3, 40.0, 120.0, 560.0, 760.0), 1500, 10.0), body_two];
    let readings = read(&[left, right], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1).role, Role::Heading, "{}", reading_of(&readings, 1).why);
    assert_eq!(reading_of(&readings, 2).role, Role::Heading, "{}", reading_of(&readings, 2).why);
}

#[test]
fn a_full_page_painted_background_makes_no_sidebar() {
    let blocks = [
        block(9, Content::Empty, 0.0, 0.0, 600.0, 800.0),
        sized(text(1, 40.0, 40.0, 290.0, 760.0), 1500, 10.0),
        sized(text(2, 310.0, 40.0, 560.0, 760.0), 600, 10.0),
    ];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1).role, Role::Body, "{}", reading_of(&readings, 1).why);
    assert_eq!(reading_of(&readings, 2).role, Role::Body, "{}", reading_of(&readings, 2).why);
    assert_eq!((reading_of(&readings, 9).role, reading_of(&readings, 9).order), (Role::Decoration, None));
}

#[test]
fn a_two_character_word_set_large_is_a_heading_not_an_ornament() {
    let mut title = sized(text(1, 40.0, 40.0, 560.0, 100.0), 2, 30.0);
    title.text = "\u{76ee}\u{6b21}".to_owned();
    let blocks = [title, sized(text(2, 40.0, 120.0, 560.0, 760.0), 1500, 10.0)];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1).role, Role::Heading, "{}", reading_of(&readings, 1).why);
}

#[test]
fn a_large_two_digit_number_alone_is_still_an_ornament() {
    let mut number = sized(text(1, 40.0, 300.0, 200.0, 420.0), 2, 120.0);
    number.text = "03".to_owned();
    let blocks = [number, sized(text(2, 220.0, 40.0, 560.0, 760.0), 1500, 10.0)];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1).role, Role::Decoration, "{}", reading_of(&readings, 1).why);
}

#[test]
fn a_frame_holding_a_table_is_body_not_an_ornament_nor_a_caption() {
    // (2026-12-17) a table stands in its story's text as one character: the frame of a 3 x 5 table was an ornament - and, set
    //  smaller than the body above a picture, it would be that picture's caption
    let mut table = sized(text(1, 40.0, 300.0, 560.0, 500.0), 1, 9.0);
    table.tables = 1;
    let blocks = [sized(text(2, 40.0, 40.0, 560.0, 260.0), 1500, 10.0), table, block(3, Content::Image, 40.0, 515.0, 300.0, 700.0)];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1).role, Role::Body, "{}", reading_of(&readings, 1).why);
    assert!(reading_of(&readings, 1).why.contains("holds 1 table"), "{}", reading_of(&readings, 1).why);
    assert_eq!(reading_of(&readings, 1).caption_of, None);
}

#[test]
fn tall_frames_at_the_same_top_on_two_pages_are_no_running_heads() {
    // (2026-12-17) a short vertical line of verse set from the top down on each of two pages: its top is near the page's top,
    //  the rest of it is not - a running head lies wholly in the band at the head or the foot
    let one = styled(sized(vertical(1, 500.0, 40.0, 540.0, 600.0), 17, 10.0), "[Basic Paragraph]");
    let mut two = styled(sized(vertical(2, 500.0, 40.0, 540.0, 600.0), 17, 10.0), "[Basic Paragraph]");
    two.page = Some(2);
    let mut body_two = sized(text(4, 40.0, 120.0, 460.0, 760.0), 1500, 10.0);
    body_two.page = Some(2);
    let blocks = [one, two, sized(text(3, 40.0, 120.0, 460.0, 760.0), 1500, 10.0), body_two];
    let readings = read(&[page(1, 1, 0), page(2, 2, 1)], &blocks, &[]);
    assert_ne!(reading_of(&readings, 1).role, Role::RunningHead, "{}", reading_of(&readings, 1).why);
    assert_ne!(reading_of(&readings, 2).role, Role::RunningHead, "{}", reading_of(&readings, 2).why);
}

#[test]
fn a_book_of_500_pages_and_10000_items_is_read_within_two_seconds() {
    let pages: Vec<Page> = (1..=500).map(|n| Page { id: n, spread: n.div_ceil(2), offset: n - 1, rect: PAGE }).collect();
    let mut blocks = Vec::new();
    for n in 1..=500u32 {
        for k in 0..20u32 {
            let (l, t) = (40.0 + f64::from(k % 4) * 130.0, 40.0 + f64::from(k / 4) * 150.0);
            let mut b = if k % 5 == 4 { block(n * 100 + k, Content::Empty, l, t, l + 120.0, t + 140.0) } else { sized(text(n * 100 + k, l, t, l + 120.0, t + 140.0), 300, 10.0) };
            b.page = Some(n);
            blocks.push(b);
        }
    }
    let start = Instant::now();
    let readings = read(&pages, &blocks, &[]);
    let took = start.elapsed();
    assert_eq!(readings.len(), 10000);
    assert!(took.as_secs_f64() < 2.0, "took {took:?}");
}

#[test]
fn a_style_named_footer_is_a_running_head_and_one_named_header_is_not_a_heading_by_its_name() {
    let blocks = [
        styled(sized(text(1, 40.0, 20.0, 560.0, 34.0), 20, 8.0), "Header"),
        sized(text(2, 40.0, 60.0, 560.0, 740.0), 1500, 10.0),
        styled(sized(text(3, 40.0, 770.0, 560.0, 784.0), 20, 8.0), "Footer"),
    ];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    // (templates name their titles "Header" too: the word decides nothing, the layout does)
    assert_ne!(reading_of(&readings, 1).role, Role::Heading, "{}", reading_of(&readings, 1).why);
    assert_eq!(reading_of(&readings, 3).role, Role::RunningHead, "{}", reading_of(&readings, 3).why);
}

/// A text frame at (x, y, width, height), as the templates measure them.
fn at(id: u32, content: Content, x: f64, y: f64, w: f64, h: f64) -> Block {
    block(id, content, x, y, x + w, y + h)
}

#[test]
fn a_caption_as_near_the_figure_above_it_as_the_one_beside_it_is_paired_with_the_one_above_it() {
    // a template's page: a small picture over a caption in the right column, a larger one beside it on the left
    let blocks = [
        at(593, Content::Empty, 57.0, 590.0, 295.0, 196.0),
        at(594, Content::Empty, 361.0, 513.0, 180.0, 119.0),
        styled(sized(at(705, Content::Text, 363.0, 643.0, 179.0, 142.0), 120, 8.0), "Caption"),
        sized(at(9, Content::Text, 57.0, 40.0, 485.0, 440.0), 1500, 10.0),
    ];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 705).caption_of, Some(594), "{}", reading_of(&readings, 705).why);
}

#[test]
fn captions_keep_to_the_side_the_page_sets_them_on() {
    // a template's right column: each caption stands over its picture - the second 11pt under the first picture
    // and 14pt over its own; a note far over the first caption is paired with nothing
    let blocks = [
        at(837, Content::Empty, 398.0, 332.0, 162.0, 166.0),
        at(835, Content::Empty, 399.0, 530.0, 161.0, 210.0),
        styled(sized(at(857, Content::Text, 438.0, 279.0, 121.0, 35.0), 20, 8.0), "Caption"),
        styled(sized(at(879, Content::Text, 438.0, 509.0, 121.0, 7.0), 20, 8.0), "Caption"),
        styled(sized(at(901, Content::Text, 438.0, 156.0, 121.0, 107.0), 60, 8.0), "Caption"),
        sized(at(9, Content::Text, 74.0, 142.0, 312.0, 598.0), 1500, 10.0),
    ];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 857).caption_of, Some(837), "{}", reading_of(&readings, 857).why);
    assert_eq!(reading_of(&readings, 879).caption_of, Some(835), "{}", reading_of(&readings, 879).why);
    assert_eq!(reading_of(&readings, 901).caption_of, None, "{}", reading_of(&readings, 901).why);
}

#[test]
fn a_title_in_a_style_named_header_is_a_heading() {
    // a brochure's panel title in the style "Header - Left JP": 7 characters at 22pt against the body's 14pt
    let blocks = [
        styled(sized(at(1918, Content::Text, 313.0, 133.0, 212.0, 29.0), 7, 22.0), "\u{30d8}\u{30c3}\u{30c0}\u{30fc} - Left JP"),
        sized(at(1965, Content::Text, 313.0, 265.0, 212.0, 114.0), 400, 14.0),
    ];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1918).role, Role::Heading, "{}", reading_of(&readings, 1918).why);
}

#[test]
fn a_box_behind_a_text_reaches_in_the_order_no_further_than_the_text() {
    // a template's landscape page: two columns 44pt apart, and a painted box over two fifths of the page behind a short
    // text in the left one, reaching over the gutter - read in the cut, it joined the columns and the page read by
    // corners (both pictures first)
    let wide = Page { id: 1, spread: 1, offset: 0, rect: Rect::new(0.0, 0.0, 841.0, 595.0) };
    let blocks = [
        at(900, Content::Empty, 150.0, 30.0, 500.0, 400.0),
        at(462, Content::Empty, 61.0, 38.0, 200.0, 216.0),
        at(463, Content::Empty, 423.0, 38.0, 363.0, 290.0),
        sized(at(571, Content::Text, 283.0, 82.0, 96.0, 55.0), 64, 10.0),
        sized(at(483, Content::Text, 59.0, 296.0, 136.0, 52.0), 8, 26.0),
        sized(at(527, Content::Text, 196.0, 329.0, 176.0, 199.0), 474, 10.0),
        sized(at(505, Content::Text, 525.0, 350.0, 168.0, 29.0), 7, 26.0),
        sized(at(593, Content::Text, 483.0, 411.0, 96.0, 39.0), 55, 10.0),
        sized(at(549, Content::Text, 619.0, 410.0, 144.0, 119.0), 209, 10.0),
    ];
    assert_eq!(order_of(&[wide], &blocks), vec![462, 571, 483, 527, 463, 505, 593, 549]);
}

#[test]
fn a_text_on_a_band_across_the_page_is_no_sidebar() {
    // a cover's dateline on the green band across its head (which holds the title too)
    let blocks = [
        at(900, Content::Empty, 0.0, 0.0, 600.0, 300.0),
        sized(at(466, Content::Text, 51.0, 40.0, 133.0, 10.0), 7, 9.0),
        sized(at(532, Content::Text, 51.0, 103.0, 505.0, 66.0), 8, 70.0),
        sized(at(9, Content::Text, 51.0, 320.0, 505.0, 440.0), 1500, 9.0),
    ];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_ne!(reading_of(&readings, 466).role, Role::Sidebar, "{}", reading_of(&readings, 466).why);
}

#[test]
fn an_uneven_grid_whose_row_gaps_are_near_its_gutters_reads_row_by_row() {
    // a template's page of teasers: two pictures, the texts under them, three pictures, the texts under those - its
    // gaps between rows (22pt to 38pt) a little narrower than its gutters (30pt); cut down the gutter first, it read a
    // text, the two pictures under it, then the text beside it
    let tall = Page { id: 1, spread: 1, offset: 0, rect: Rect::new(0.0, 0.0, 768.0, 1024.0) };
    let blocks = [
        at(930, Content::Empty, 72.0, 72.0, 406.0, 199.0),
        at(931, Content::Empty, 508.0, 72.0, 188.0, 199.0),
        sized(at(1042, Content::Text, 72.0, 309.0, 406.0, 199.0), 184, 10.0),
        sized(at(954, Content::Text, 508.0, 309.0, 188.0, 199.0), 101, 10.0),
        at(932, Content::Empty, 72.0, 530.0, 188.0, 199.0),
        at(933, Content::Empty, 290.0, 530.0, 188.0, 199.0),
        at(934, Content::Empty, 508.0, 530.0, 188.0, 199.0),
        sized(at(976, Content::Text, 72.0, 759.0, 188.0, 199.0), 102, 10.0),
        sized(at(998, Content::Text, 290.0, 759.0, 188.0, 199.0), 106, 10.0),
        sized(at(1020, Content::Text, 509.0, 759.0, 188.0, 199.0), 102, 10.0),
    ];
    assert_eq!(order_of(&[tall], &blocks), vec![930, 931, 1042, 954, 932, 933, 934, 976, 998, 1020]);
}

#[test]
fn two_articles_side_by_side_whose_headings_stand_close_over_them_read_article_by_article() {
    // the left article set in two columns under one heading; its heading 10pt over them, the gutters 20pt
    let blocks = [
        sized(text(1, 40.0, 40.0, 380.0, 90.0), 12, 20.0),
        text(2, 40.0, 100.0, 200.0, 700.0),
        text(3, 220.0, 100.0, 380.0, 700.0),
        sized(text(4, 400.0, 40.0, 560.0, 90.0), 10, 20.0),
        text(5, 400.0, 100.0, 560.0, 700.0),
    ];
    assert_eq!(order_of(&[page(1, 1, 0)], &blocks), vec![1, 2, 3, 4, 5]);
}

#[test]
fn a_small_painted_frame_made_for_a_picture_is_a_figure_with_its_caption() {
    // a catalog's thumbnails: 60pt frames made for pictures, under three quarters of a hundredth of the page each, a
    // name under each - read as decorations they had no order, and their names no picture
    let thumbnail = |id: u32, x: f64| Block { for_a_picture: true, ..at(id, Content::Empty, x, 100.0, 60.0, 60.0) };
    let blocks = [
        thumbnail(1, 40.0),
        thumbnail(2, 140.0),
        sized(at(3, Content::Text, 40.0, 166.0, 60.0, 12.0), 12, 7.0),
        sized(at(4, Content::Text, 140.0, 166.0, 60.0, 12.0), 12, 7.0),
        sized(at(9, Content::Text, 40.0, 220.0, 520.0, 540.0), 1500, 10.0),
    ];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1).role, Role::Figure, "{}", reading_of(&readings, 1).why);
    assert!(reading_of(&readings, 2).order.is_some());
    assert_eq!(reading_of(&readings, 4).caption_of, Some(2), "{}", reading_of(&readings, 4).why);
}

#[test]
fn a_small_painted_frame_not_made_for_a_picture_is_still_a_decoration() {
    let blocks = [at(1, Content::Empty, 40.0, 100.0, 60.0, 60.0), sized(at(9, Content::Text, 40.0, 220.0, 520.0, 540.0), 1500, 10.0)];
    let readings = read(&[page(1, 1, 0)], &blocks, &[]);
    assert_eq!(reading_of(&readings, 1).order, None, "{}", reading_of(&readings, 1).why);
}
