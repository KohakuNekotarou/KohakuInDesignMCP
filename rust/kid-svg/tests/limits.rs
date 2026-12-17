//! What a read refuses because it is too much - where the C++ reader this crate replaced would have overrun its stack or
//! its memory - and how much stack the deepest read it accepts needs.

use kid_svg::{MAX_COORD, MAX_DEPTH, MAX_KNOTS, MAX_RULES, MAX_STEPS, read};

fn why(svg: &[u8]) -> String {
    String::from_utf8(read(svg, 1.0).unwrap_err()).unwrap()
}

/// `depth` elements one inside another, the outermost the svg element, a rectangle in the innermost; each group with a
/// second child, so that none of them is folded away.
fn nested(depth: usize) -> Vec<u8> {
    let mut svg = b"<svg width=\"10\" height=\"10\">".to_vec();
    for _ in 0..depth - 2 {
        svg.extend_from_slice(b"<g transform=\"translate(1 1)\" style=\"fill:red\"><circle r=\"1\"/>");
    }
    svg.extend_from_slice(b"<rect width=\"1\" height=\"1\"/>");
    for _ in 0..depth - 2 {
        svg.extend_from_slice(b"</g>");
    }
    svg.extend_from_slice(b"</svg>");
    svg
}

fn depth_of(node: &kid_svg::Node) -> usize {
    1 + node.children.iter().map(depth_of).max().unwrap_or(0)
}

#[test]
fn the_deepest_nesting_is_read_and_one_more_is_refused() {
    let drawing = read(&nested(MAX_DEPTH), 1.0).unwrap();
    assert_eq!(depth_of(&drawing.root), MAX_DEPTH);
    assert_eq!(drawing.report.paths as usize, MAX_DEPTH - 1);
    assert_eq!(why(&nested(MAX_DEPTH + 1)), format!("the SVG nests its elements more than {MAX_DEPTH} deep"));
}

// (The library as the plug-in links it - `cargo test --release`. Built without optimizing, the same read needs several
//  times the stack and ends the test's process: that build is measured by nothing here.)
#[cfg(not(debug_assertions))]
#[test]
fn the_deepest_read_fits_a_small_stack() {
    // The deepest read there is: MAX_DEPTH walks, every second one through a use element. 512 KB is half of what
    // InDesign's main thread has in all; the plug-in gives the read a thread with far more.
    let mut svg = b"<svg width=\"10\" height=\"10\"><defs>".to_vec();
    let links = MAX_DEPTH;
    for i in 0..links {
        svg.extend_from_slice(format!("<g id=\"g{i}\" transform=\"scale(1)\"><circle r=\"1\"/><use href=\"#g{}\"/></g>", i + 1).as_bytes());
    }
    svg.extend_from_slice(b"</defs><use href=\"#g0\"/></svg>");
    let nested_svg = nested(MAX_DEPTH);
    let run = |stack: usize, svg: Vec<u8>| std::thread::Builder::new().stack_size(stack).spawn(move || read(&svg, 1.0).map(|d| d.report.paths)).unwrap().join().unwrap();
    // The chain of uses ends where the uses do (33 one inside another), not at the depth limit.
    // KID_SVG_STACK_KB tries another size (a stack too small ends the test's process: that is the measurement).
    let stack = std::env::var("KID_SVG_STACK_KB").ok().and_then(|kb| kb.parse::<usize>().ok()).unwrap_or(512) << 10;
    assert_eq!(run(stack, svg), Ok(33));
    assert_eq!(run(stack, nested_svg), Ok(MAX_DEPTH as i32 - 1));
}

#[test]
fn drawing_too_deep_through_use_is_refused() {
    // Each use draws a group nested 20 deep that ends in the next use: 20 levels a use, past the limit at the 13th.
    let mut svg = b"<svg width=\"10\" height=\"10\"><defs>".to_vec();
    for i in 0..20 {
        svg.extend_from_slice(format!("<g id=\"g{i}\">").as_bytes());
        svg.extend_from_slice(&b"<g>".repeat(19));
        svg.extend_from_slice(format!("<use href=\"#g{}\"/>", i + 1).as_bytes());
        svg.extend_from_slice(&b"</g>".repeat(20));
    }
    svg.extend_from_slice(b"</defs><use href=\"#g0\"/></svg>");
    assert_eq!(why(&svg), format!("the SVG draws its elements more than {MAX_DEPTH} deep (its use elements one inside another)"));
}

#[test]
fn uses_that_multiply_one_another_are_refused() {
    // Ten uses of a group of ten uses of a group ...: ten to the tenth texts to count, none of them a point to draw.
    let mut svg = b"<svg width=\"10\" height=\"10\"><defs><text id=\"g0\">x</text>".to_vec();
    for i in 1..=10 {
        svg.extend_from_slice(format!("<g id=\"g{i}\">").as_bytes());
        svg.extend_from_slice(&format!("<use href=\"#g{}\"/>", i - 1).as_bytes().repeat(10));
        svg.extend_from_slice(b"</g>");
    }
    svg.extend_from_slice(b"</defs><use href=\"#g10\"/></svg>");
    assert_eq!(why(&svg), format!("the SVG takes more than {MAX_STEPS} steps to draw (its use elements multiply one another)"));
}

#[test]
fn too_many_points_are_refused() {
    let mut svg = b"<svg width=\"10\" height=\"10\"><polyline points=\"".to_vec();
    svg.extend_from_slice(&b"1 2 ".repeat(MAX_KNOTS + 1));
    svg.extend_from_slice(b"\"/></svg>");
    assert_eq!(why(&svg), format!("the SVG draws more than {MAX_KNOTS} points"));

    let mut svg = b"<svg width=\"10\" height=\"10\"><path d=\"M0 0".to_vec();
    svg.extend_from_slice(&b" 1 2".repeat(MAX_KNOTS));
    svg.extend_from_slice(b"\"/></svg>");
    assert_eq!(why(&svg), format!("the SVG draws more than {MAX_KNOTS} points"));

    // As many as may be drawn are drawn.
    let mut svg = b"<svg width=\"10\" height=\"10\"><polyline points=\"".to_vec();
    svg.extend_from_slice(&b"1 2 ".repeat(MAX_KNOTS));
    svg.extend_from_slice(b"\"/></svg>");
    assert_eq!(read(&svg, 1.0).unwrap().root.children[0].paths[0].knots.len(), MAX_KNOTS);
}

#[test]
fn too_many_rules_are_refused() {
    let mut svg = b"<svg width=\"10\" height=\"10\"><style>".to_vec();
    svg.extend_from_slice(&b"a{b:c}".repeat(MAX_RULES + 1));
    svg.extend_from_slice(b"</style><rect width=\"1\" height=\"1\"/></svg>");
    assert_eq!(why(&svg), format!("the SVG's style sheets hold more than {MAX_RULES} rules"));
}

#[test]
fn a_large_sheet_against_many_elements_is_refused() {
    let mut svg = b"<svg width=\"10\" height=\"10\"><style>".to_vec();
    svg.extend_from_slice(&b"a{b:c}".repeat(MAX_RULES));
    svg.extend_from_slice(b"</style>");
    svg.extend_from_slice(&b"<g/>".repeat(20_000));
    svg.extend_from_slice(b"</svg>");
    assert!(why(&svg).starts_with("the SVG's style sheets are too large for the elements they are held against"));
}

#[test]
fn bytes_that_are_no_text_are_read_as_they_are() {
    let drawing = read(b"<svg width=\"10\" height=\"10\"><rect id=\"\xFF\xFE\" width=\"1\" height=\"1\"/><\xE3\x81/></svg>", 1.0).unwrap();
    assert_eq!(drawing.root.children[0].id, b"\xFF\xFE");
    assert_eq!(read(b"<\xFFsvg/>", 1.0).unwrap_err(), b"the root element is <\xFFsvg>, not <svg>");
}

/// A hundred thousand groups one inside another, read on half the stack InDesign's main thread has in all (the library as
/// the plug-in links it - `cargo test --release`; built without optimizing, the frames are several times larger and the
/// read is given more): refused at the depth limit, no deeper.
#[test]
fn deep_nesting_is_refused() {
    const STACK: usize = if cfg!(debug_assertions) { 16 << 20 } else { 512 << 10 };
    let depth = 100_000;
    let mut svg = b"<svg width=\"10\" height=\"10\">".to_vec();
    svg.extend_from_slice(&b"<g>".repeat(depth));
    svg.extend_from_slice(b"<rect width=\"1\" height=\"1\"/>");
    svg.extend_from_slice(&b"</g>".repeat(depth));
    svg.extend_from_slice(b"</svg>");
    let read_on_stack = std::thread::Builder::new().stack_size(STACK).spawn(move || read(&svg, 1.0).map(|d| d.report.paths));
    let refused = read_on_stack.unwrap().join().unwrap().map_err(|why| String::from_utf8(why).unwrap());
    assert_eq!(refused, Err(format!("the SVG nests its elements more than {MAX_DEPTH} deep")));
}

/// Points InDesign cannot hold: each number of the SVG is a number, but what they make is not one - x + width past the
/// largest number, a matrix that carries a rectangle past it - or lies farther than MAX_COORD points from the SVG's corner.
/// Refused before anything is made: placed, such a shape became an item whose every point was NaN, on no page
/// (2026-12-10), and InDesign's own scripting refuses an item's bounds far nearer than that.
#[test]
fn points_past_any_number_are_refused() {
    let shapes: [&[u8]; 2] = [
        b"<svg width=\"10\" height=\"10\"><rect x=\"1e308\" y=\"-1e308\" width=\"1e308\" height=\"1e308\"/></svg>",
        b"<svg width=\"10\" height=\"10\"><g transform=\"matrix(1e308 0 0 1e308 1e308 0)\"><rect width=\"5\" height=\"5\"/></g></svg>",
    ];
    for svg in shapes {
        assert_eq!(why(svg), format!("the SVG draws a point InDesign cannot hold - past any number, or farther than {MAX_COORD:e} points from its corner: in <rect>"));
    }
}

#[test]
fn points_too_far_are_refused() {
    let svg = b"<svg width=\"10\" height=\"10\"><circle cx=\"1e20\" r=\"5\"/></svg>";
    assert_eq!(why(svg), format!("the SVG draws a point InDesign cannot hold - past any number, or farther than {MAX_COORD:e} points from its corner: in <circle>"));
}

#[test]
fn the_farthest_point_is_read() {
    let far = MAX_COORD - 10.0;
    let svg = format!("<svg width=\"10\" height=\"10\"><rect x=\"{far}\" y=\"-{far}\" width=\"5\" height=\"5\"/></svg>");
    assert_eq!(read(svg.as_bytes(), 1.0).map(|d| d.report.paths), Ok(1));
}

/// A stroke InDesign cannot hold: its width past any number, or wider than MAX_COORD points - written so, or made so by a
/// transform (scale(1e14) of a width of 1e300 is infinity, while the rectangle's points stay near). Placed, InDesign took the
/// width as it came (2026-12-10: an item of stroke weight 1e300, its visible bounds 5e299 out; one of Infinity).
#[test]
fn stroke_widths_past_any_number_are_refused() {
    let shapes: [&[u8]; 2] = [
        b"<svg width=\"10\" height=\"10\"><rect width=\"5\" height=\"5\" stroke=\"black\" stroke-width=\"1e300\"/></svg>",
        b"<svg width=\"10\" height=\"10\"><g transform=\"scale(1e14)\"><rect width=\"5e-14\" height=\"5e-14\" style=\"stroke:black;stroke-width:1e300\"/></g></svg>",
    ];
    for svg in shapes {
        assert_eq!(why(svg), format!("the SVG strokes a shape wider than InDesign can hold - past any number, or wider than {MAX_COORD:e} points: in <rect>"));
    }
}

#[test]
fn the_widest_stroke_is_read() {
    let svg = format!("<svg width=\"10\" height=\"10\"><rect width=\"5\" height=\"5\" stroke=\"black\" stroke-width=\"{MAX_COORD}\"/></svg>");
    assert_eq!(read(svg.as_bytes(), 1.0).map(|d| d.report.paths), Ok(1));
}

/// A width with no stroke to paint is not given to InDesign (the plug-in sets the weight of stroked shapes only), so it is not
/// a reason to refuse the drawing.
#[test]
fn an_unpainted_stroke_width_is_not_refused() {
    let svg = b"<svg width=\"10\" height=\"10\"><rect width=\"5\" height=\"5\" fill=\"red\" stroke=\"none\" stroke-width=\"1e300\"/></svg>";
    assert_eq!(read(svg, 1.0).map(|d| d.report.paths), Ok(1));
}

/// A long id under use elements that multiply one another: each drawing of it copies it (a 17 KB file wanted 6 GB).
#[test]
fn a_long_id_multiplied_by_uses_is_too_much() {
    let big = "B".repeat(16_000);
    let mut s = format!("<svg xmlns='http://www.w3.org/2000/svg'><defs><g id='l0'><g id='{big}'/></g>");
    for l in 1..=5 {
        s.push_str(&format!("<g id='l{l}'>"));
        for _ in 0..13 {
            s.push_str(&format!("<use href='#l{}'/>", l - 1));
        }
        s.push_str("</g>");
    }
    s.push_str("</defs><use href='#l5'/></svg>");
    let why = read(s.as_bytes(), 1.0).expect_err("refused");
    assert!(String::from_utf8_lossy(&why).contains("bytes of ids"), "{}", String::from_utf8_lossy(&why));
}

/// The same through a symbol: its group copies its paint's reference each time it is drawn.
#[test]
fn a_long_reference_on_a_symbol_multiplied_by_uses_is_too_much() {
    let big = "B".repeat(16_000);
    let mut s = format!("<svg xmlns='http://www.w3.org/2000/svg'><defs><symbol id='l0' fill='url(#{big})'/>");
    for l in 1..=5 {
        s.push_str(&format!("<g id='l{l}'>"));
        for _ in 0..13 {
            s.push_str(&format!("<use href='#l{}'/>", l - 1));
        }
        s.push_str("</g>");
    }
    s.push_str("</defs><use href='#l5'/></svg>");
    let why = read(s.as_bytes(), 1.0).expect_err("refused");
    assert!(String::from_utf8_lossy(&why).contains("bytes of ids"), "{}", String::from_utf8_lossy(&why));
}
