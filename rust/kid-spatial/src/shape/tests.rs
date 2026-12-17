//! Shapes against what is known of them: cases drawn by hand - round things, turned squares, a ring, strokes, a line -
//! then many made-up ones held against another way of knowing the answer: a rectangle's shape against the rectangle's
//! own arithmetic, and turned rectangles against the separating-axis test.

use super::*;

fn square(l: f64, t: f64, r: f64, b: f64) -> Outline {
    Outline {
        points: vec![(l, t), (r, t), (r, b), (l, b)],
        closed: true,
    }
}

fn solid(l: f64, t: f64, r: f64, b: f64, reach: f64) -> Shape {
    Shape::new(vec![square(l, t, r, b)], reach)
}

/// A circle as a drawing program draws one: four curves.
fn circle(cx: f64, cy: f64, radius: f64) -> Shape {
    let k = 0.552_284_749_830_793_4 * radius;
    let at = |dx: f64, dy: f64, hx: f64, hy: f64| PathPoint {
        left: (cx + dx - hx, cy + dy - hy),
        anchor: (cx + dx, cy + dy),
        right: (cx + dx + hx, cy + dy + hy),
    };
    let points = [
        at(radius, 0.0, 0.0, k),
        at(0.0, radius, -k, 0.0),
        at(-radius, 0.0, 0.0, -k),
        at(0.0, -radius, k, 0.0),
    ];
    Shape::new(vec![outline_of(&points, true, 0.01)], 0.0)
}

fn both(a: &Shape, b: &Shape, touch: Touch) -> bool {
    let (ab, ba) = (a.overlaps(b, touch), b.overlaps(a, touch));
    assert_eq!(ab, ba, "one way and the other disagree");
    ab
}

#[test]
fn a_corner_path_keeps_its_points_and_a_curve_stays_near() {
    let corner = |x: f64, y: f64| PathPoint {
        left: (x, y),
        anchor: (x, y),
        right: (x, y),
    };
    let outline = outline_of(
        &[corner(0.0, 0.0), corner(10.0, 0.0), corner(10.0, 5.0)],
        true,
        0.01,
    );
    assert_eq!(outline.points, vec![(0.0, 0.0), (10.0, 0.0), (10.0, 5.0)]);
    let open = outline_of(&[corner(0.0, 0.0), corner(10.0, 0.0)], false, 0.01);
    assert_eq!((open.points.len(), open.closed), (2, false));
    let round = circle(3.0, -2.0, 10.0);
    assert!(round.outlines[0].points.len() > 16);
    for p in &round.outlines[0].points {
        let far = (p.0 - 3.0).hypot(p.1 + 2.0);
        assert!(
            (far - 10.0).abs() < 0.01,
            "a point of the circle stands {far} from its middle"
        );
    }
    assert_eq!(outline_of(&[], true, 0.01).points.len(), 0);
}

#[test]
fn round_things_whose_rectangles_overlap() {
    let a = circle(0.0, 0.0, 10.0);
    // (the rectangles overlap in both; the circles only in the second)
    assert!(
        a.bounds()
            .unwrap()
            .touches(&circle(15.0, 15.0, 10.0).bounds().unwrap(), Touch::Apart)
    );
    assert!(!both(&a, &circle(15.0, 15.0, 10.0), Touch::Counts));
    assert!(both(&a, &circle(14.0, 14.0, 10.0), Touch::Apart));
}

#[test]
fn a_turned_square_and_a_square_at_its_corner() {
    let diamond = Shape::new(
        vec![Outline {
            points: vec![(10.0, 0.0), (0.0, 10.0), (-10.0, 0.0), (0.0, -10.0)],
            closed: true,
        }],
        0.0,
    );
    assert!(!both(
        &diamond,
        &solid(6.0, 6.0, 12.0, 12.0, 0.0),
        Touch::Counts
    ));
    assert!(both(
        &diamond,
        &solid(4.0, 4.0, 12.0, 12.0, 0.0),
        Touch::Apart
    ));
    // (a corner just on the turned square's side: met, not overlapped)
    assert!(both(
        &diamond,
        &solid(5.0, 5.0, 12.0, 12.0, 0.0),
        Touch::Counts
    ));
    assert!(!both(
        &diamond,
        &solid(5.0, 5.0, 12.0, 12.0, 0.0),
        Touch::Apart
    ));
}

#[test]
fn the_same_place_a_shared_side_and_one_inside_another() {
    let a = solid(0.0, 0.0, 10.0, 10.0, 0.0);
    assert!(both(&a, &solid(0.0, 0.0, 10.0, 10.0, 0.0), Touch::Apart));
    let beside = solid(10.0, 0.0, 20.0, 10.0, 0.0);
    assert!(both(&a, &beside, Touch::Counts));
    assert!(!both(&a, &beside, Touch::Apart));
    assert!(both(&a, &solid(3.0, 3.0, 4.0, 4.0, 0.0), Touch::Apart));
    // (inside, with three sides in common)
    assert!(both(&a, &solid(0.0, 0.0, 10.0, 5.0, 0.0), Touch::Apart));
    assert!(!both(&a, &solid(30.0, 0.0, 40.0, 10.0, 0.0), Touch::Counts));
}

#[test]
fn a_hole_is_no_part_of_a_ring() {
    let outer = square(0.0, 0.0, 10.0, 10.0);
    // the inner path turned the other way cuts a hole; turned the same way it is filled over
    let hole = Outline {
        points: vec![(3.0, 3.0), (3.0, 7.0), (7.0, 7.0), (7.0, 3.0)],
        closed: true,
    };
    let ring = Shape::new(vec![outer.clone(), hole], 0.0);
    let filled = Shape::new(vec![outer, square(3.0, 3.0, 7.0, 7.0)], 0.0);
    let small = solid(4.0, 4.0, 6.0, 6.0, 0.0);
    assert!(!both(&ring, &small, Touch::Counts));
    assert!(both(&filled, &small, Touch::Apart));
    assert!(both(&ring, &solid(4.0, 4.0, 8.0, 6.0, 0.0), Touch::Apart));
    // (the ring against itself)
    assert!(both(&ring, &ring.clone(), Touch::Apart));
}

#[test]
fn a_stroke_reaches_past_the_path() {
    let pair = |reach: f64| {
        (
            solid(0.0, 0.0, 10.0, 10.0, reach),
            solid(12.0, 0.0, 22.0, 10.0, reach),
        )
    };
    let (a, b) = pair(0.5);
    assert!(!both(&a, &b, Touch::Counts));
    let (a, b) = pair(1.0);
    assert!(both(&a, &b, Touch::Counts));
    assert!(!both(&a, &b, Touch::Apart));
    let (a, b) = pair(1.5);
    assert!(both(&a, &b, Touch::Apart));
    // (one stroke alone, reaching all the way)
    assert!(both(
        &solid(0.0, 0.0, 10.0, 10.0, 2.5),
        &solid(12.0, 0.0, 22.0, 10.0, 0.0),
        Touch::Apart
    ));
    assert_eq!(
        solid(0.0, 0.0, 10.0, 10.0, 2.0).bounds(),
        Some(Rect {
            left: -2.0,
            top: -2.0,
            right: 12.0,
            bottom: 12.0
        })
    );
    // (a stroke that is no number is none)
    assert_eq!(
        Shape::new(vec![square(0.0, 0.0, 1.0, 1.0)], f64::NAN).reach,
        0.0
    );
}

#[test]
fn a_line_covers_its_line() {
    let a = solid(0.0, 0.0, 10.0, 10.0, 0.0);
    let line = |x1: f64, y1: f64, x2: f64, y2: f64, reach: f64| {
        Shape::new(
            vec![Outline {
                points: vec![(x1, y1), (x2, y2)],
                closed: false,
            }],
            reach,
        )
    };
    assert!(both(&a, &line(-5.0, 5.0, 15.0, 5.0, 0.0), Touch::Apart));
    // (a line that ends on the square's side)
    assert!(both(&a, &line(-5.0, 5.0, 0.0, 5.0, 0.0), Touch::Counts));
    assert!(!both(&a, &line(-5.0, 5.0, 0.0, 5.0, 0.0), Touch::Apart));
    // (a line wholly inside the square)
    assert!(both(&a, &line(2.0, 2.0, 8.0, 3.0, 0.0), Touch::Apart));
    // (a line one away, and its stroke)
    assert!(!both(&a, &line(11.0, 0.0, 11.0, 10.0, 0.0), Touch::Counts));
    assert!(both(&a, &line(11.0, 0.0, 11.0, 10.0, 1.5), Touch::Apart));
    // (two lines that cross)
    assert!(both(
        &line(0.0, 0.0, 10.0, 10.0, 0.0),
        &line(0.0, 10.0, 10.0, 0.0, 0.0),
        Touch::Apart
    ));
}

#[test]
fn what_is_no_shape_overlaps_nothing() {
    let a = solid(0.0, 0.0, 10.0, 10.0, 0.0);
    let none = Shape::new(Vec::new(), 0.0);
    let broken = Shape::new(
        vec![Outline {
            points: vec![(0.0, 0.0), (f64::NAN, 1.0), (1.0, 1.0)],
            closed: true,
        }],
        0.0,
    );
    assert!(!none.is_sound() && !broken.is_sound());
    assert!(!a.overlaps(&none, Touch::Counts) && !none.overlaps(&a, Touch::Counts));
    assert!(!a.overlaps(&broken, Touch::Counts));
    assert_eq!(none.bounds(), None);
    assert_eq!(
        overlapping_pairs(&[a.clone(), none, broken, a], Touch::Apart),
        vec![(0, 3)]
    );
}

struct Dice(u64);

impl Dice {
    fn below(&mut self, below: u64) -> u64 {
        self.0 = self
            .0
            .wrapping_mul(6364136223846793005)
            .wrapping_add(1442695040888963407);
        (self.0 >> 33) % below
    }

    fn unit(&mut self) -> f64 {
        self.below(1 << 30) as f64 / (1u64 << 30) as f64
    }
}

#[test]
fn a_rectangles_shape_answers_as_the_rectangle() {
    let mut dice = Dice(77);
    let made = |dice: &mut Dice| {
        let (x, y) = (dice.below(30) as f64, dice.below(30) as f64);
        let w = if dice.below(6) == 0 {
            0.0
        } else {
            (1 + dice.below(8)) as f64
        };
        let h = if dice.below(6) == 0 {
            0.0
        } else {
            (1 + dice.below(8)) as f64
        };
        Rect::new(x, y, x + w, y + h)
    };
    for _ in 0..20_000 {
        let (a, b) = (made(&mut dice), made(&mut dice));
        for touch in [Touch::Counts, Touch::Apart] {
            assert_eq!(
                both(&Shape::of_rect(&a, 0.0), &Shape::of_rect(&b, 0.0), touch),
                a.touches(&b, touch),
                "{a:?} {b:?} {touch:?}"
            );
        }
    }
}

/// A rectangle turned about its middle.
fn turned(dice: &mut Dice) -> Shape {
    let (cx, cy) = (dice.unit() * 60.0, dice.unit() * 60.0);
    let (hw, hh) = (1.0 + dice.unit() * 9.0, 1.0 + dice.unit() * 9.0);
    let (s, c) = (dice.unit() * std::f64::consts::TAU).sin_cos();
    let corner = |dx: f64, dy: f64| (cx + dx * c - dy * s, cy + dx * s + dy * c);
    Shape::new(
        vec![Outline {
            points: vec![
                corner(-hw, -hh),
                corner(hw, -hh),
                corner(hw, hh),
                corner(-hw, hh),
            ],
            closed: true,
        }],
        0.0,
    )
}

/// The separating-axis test: two convex things overlap unless some side's direction shows a gap between them.
fn axes_say(a: &Shape, b: &Shape) -> bool {
    let (pa, pb) = (&a.outlines[0].points, &b.outlines[0].points);
    for points in [pa, pb] {
        for i in 0..points.len() {
            let (p, q) = (points[i], points[(i + 1) % points.len()]);
            let axis = (-(q.1 - p.1), q.0 - p.0);
            let span = |of: &Vec<Point>| {
                let on: Vec<f64> = of.iter().map(|v| v.0 * axis.0 + v.1 * axis.1).collect();
                (
                    on.iter().cloned().fold(f64::INFINITY, f64::min),
                    on.iter().cloned().fold(f64::NEG_INFINITY, f64::max),
                )
            };
            let ((a0, a1), (b0, b1)) = (span(pa), span(pb));
            if a1 <= b0 || b1 <= a0 {
                return false;
            }
        }
    }
    true
}

#[test]
fn turned_rectangles_answer_as_the_axes_say() {
    let mut dice = Dice(4242);
    let mut hits = 0;
    for _ in 0..20_000 {
        let (a, b) = (turned(&mut dice), turned(&mut dice));
        let want = axes_say(&a, &b);
        hits += want as i32;
        assert_eq!(both(&a, &b, Touch::Apart), want, "{a:?} {b:?}");
    }
    assert!(
        hits > 500 && hits < 19_500,
        "the made-up shapes should fall on both sides: {hits}"
    );
}

#[test]
fn the_pairs_are_the_pairs_of_a_plain_walk() {
    let mut dice = Dice(9);
    let shapes: Vec<Shape> = (0..400).map(|_| turned(&mut dice)).collect();
    let mut want = Vec::new();
    for i in 0..shapes.len() {
        for j in i + 1..shapes.len() {
            if shapes[i].overlaps(&shapes[j], Touch::Apart) {
                want.push((i as u32, j as u32));
            }
        }
    }
    assert!(want.len() > 50);
    assert_eq!(overlapping_pairs(&shapes, Touch::Apart), want);
    // (one shape's own: the pairs it stands in)
    for of in [0usize, 7, 399] {
        let mine: Vec<u32> = want
            .iter()
            .filter_map(|&(a, b)| {
                if a as usize == of {
                    Some(b)
                } else if b as usize == of {
                    Some(a)
                } else {
                    None
                }
            })
            .collect();
        let mut sorted = mine.clone();
        sorted.sort_unstable();
        assert_eq!(overlapping(&shapes, of, Touch::Apart), sorted);
    }
    assert!(overlapping(&shapes, 400, Touch::Apart).is_empty());
}

/// Corners turned about the origin, scaled and moved - and rounded to a millionth, as the plug-in rounds its points.
fn placed(corners: &[Point], scale: f64, degrees: f64) -> Shape {
    let (s, c) = degrees.to_radians().sin_cos();
    let round = |v: f64| (v * 1_000_000.0).round() / 1_000_000.0;
    let points = corners
        .iter()
        .map(|&(x, y)| {
            let (x, y) = (x * scale, y * scale);
            (
                round(x * c - y * s + 300.123456),
                round(x * s + y * c + 500.654321),
            )
        })
        .collect();
    Shape::new(
        vec![Outline {
            points,
            closed: true,
        }],
        0.0,
    )
}

#[test]
fn turned_things_that_only_touch_do_not_overlap() {
    let left = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)];
    let right = [(1.0, 0.0), (2.0, 0.0), (2.0, 1.0), (1.0, 1.0)];
    // a turned square whose corner stands on the middle of left's side
    let corner_on = [(1.0, 0.5), (2.0, 1.5), (3.0, 0.5), (2.0, -0.5)];
    // right a thousandth of a side into left, and a thousandth away from it
    let into = [(0.999, 0.0), (2.0, 0.0), (2.0, 1.0), (0.999, 1.0)];
    let away = [(1.001, 0.0), (2.0, 0.0), (2.0, 1.0), (1.001, 1.0)];
    for scale in [1.0, 28.346_456_7, 100.37, 141.732_283] {
        for tenth in 0..900 {
            let degrees = tenth as f64 / 10.0;
            let at = |corners: &[Point]| placed(corners, scale, degrees);
            let a = at(&left);
            for touching in [at(&right), at(&corner_on)] {
                assert!(
                    both(&a, &touching, Touch::Counts),
                    "{scale} {degrees}: they touch"
                );
                assert!(
                    !both(&a, &touching, Touch::Apart),
                    "{scale} {degrees}: they only touch"
                );
            }
            assert!(
                both(&a, &at(&into), Touch::Apart),
                "{scale} {degrees}: one stands in the other"
            );
            assert!(
                !both(&a, &at(&away), Touch::Counts),
                "{scale} {degrees}: they stand apart"
            );
        }
    }
}

#[test]
fn nearly_the_same_place_is_an_overlap() {
    let a = solid(0.0, 0.0, 10.0, 10.0, 0.0);
    // a copy moved by less than NEAR, and one turned by a breath
    assert!(both(
        &a,
        &solid(0.000_005, 0.000_005, 10.000_005, 10.000_005, 0.0),
        Touch::Apart
    ));
    let square = [(0.0, 0.0), (10.0, 0.0), (10.0, 10.0), (0.0, 10.0)];
    assert!(both(
        &placed(&square, 1.0, 0.0),
        &placed(&square, 1.0, 0.000_01),
        Touch::Apart
    ));
    // a thin thing across a wide one
    assert!(both(
        &a,
        &solid(-5.0, 4.999_9, 15.0, 5.000_1, 0.0),
        Touch::Apart
    ));
}

#[test]
fn two_points_at_one_place_touch() {
    let dot = |x: f64, reach: f64| {
        Shape::new(
            vec![Outline {
                points: vec![(x, 5.0)],
                closed: false,
            }],
            reach,
        )
    };
    assert!(both(&dot(5.0, 0.0), &dot(5.0, 0.0), Touch::Counts));
    assert!(!both(&dot(5.0, 0.0), &dot(5.0, 0.0), Touch::Apart));
    assert!(!both(&dot(5.0, 0.0), &dot(6.0, 0.0), Touch::Counts));
    // (a point reaches as far as its stroke)
    assert!(both(&dot(5.0, 1.0), &dot(6.5, 1.0), Touch::Apart));
}

/// A circle of four curves, its outline turned the other way round when it is to be a hole; a coarser tolerance than the
/// plug-in's, so that the plain walk the quicker way is held against is not slow.
fn round(cx: f64, cy: f64, radius: f64, hole: bool) -> Outline {
    let k = 0.552_284_749_830_793_4 * radius;
    let at = |dx: f64, dy: f64, hx: f64, hy: f64| PathPoint {
        left: (cx + dx - hx, cy + dy - hy),
        anchor: (cx + dx, cy + dy),
        right: (cx + dx + hx, cy + dy + hy),
    };
    let mut points = vec![
        at(radius, 0.0, 0.0, k),
        at(0.0, radius, -k, 0.0),
        at(-radius, 0.0, 0.0, -k),
        at(0.0, -radius, k, 0.0),
    ];
    if hole {
        points.reverse();
        for p in &mut points {
            std::mem::swap(&mut p.left, &mut p.right);
        }
    }
    outline_of(&points, true, 0.05)
}

/// Things of every kind on a small field, many of them touching: round ones, rings, turned and square rectangles (on
/// whole numbers, so sides are shared), open lines, single points, two outlines in one thing - each with a stroke or not.
fn mixed(dice: &mut Dice) -> Shape {
    let reach = [0.0, 0.0, 0.5, 1.5][dice.below(4) as usize];
    let at = |dice: &mut Dice| ((dice.below(41) as f64) * 0.5, (dice.below(41) as f64) * 0.5);
    match dice.below(7) {
        0 => {
            let (x, y) = at(dice);
            Shape::new(vec![round(x, y, 1.0 + dice.below(8) as f64, false)], reach)
        }
        1 => {
            let (x, y) = at(dice);
            let r = 3.0 + dice.below(6) as f64;
            Shape::new(vec![round(x, y, r, false), round(x, y, r - 1.0 - dice.below(2) as f64, true)], reach)
        }
        2 => {
            let mut shape = turned(dice);
            shape.reach = reach;
            shape
        }
        3 => {
            let (x, y) = (dice.below(20) as f64, dice.below(20) as f64);
            solid(x, y, x + 1.0 + dice.below(8) as f64, y + 1.0 + dice.below(8) as f64, reach)
        }
        4 => {
            let count = 2 + dice.below(3) as usize;
            let points = (0..count).map(|_| at(dice)).collect();
            Shape::new(vec![Outline { points, closed: false }], reach)
        }
        5 => {
            let p = at(dice);
            Shape::new(vec![Outline { points: vec![p], closed: false }], reach)
        }
        _ => {
            let (x, y) = (dice.below(20) as f64, dice.below(20) as f64);
            let p = at(dice);
            Shape::new(
                vec![square(x, y, x + 2.0 + dice.below(6) as f64, y + 2.0 + dice.below(6) as f64), Outline { points: vec![p], closed: false }],
                reach,
            )
        }
    }
}

#[test]
fn the_quick_way_answers_as_the_plain_way() {
    let mut dice = Dice(20261202);
    let shapes: Vec<Shape> = (0..160).map(|_| mixed(&mut dice)).collect();
    let (mut asked, mut yes) = (0, 0);
    for i in 0..shapes.len() {
        // (each against the others, and against itself)
        for j in i..shapes.len() {
            for touch in [Touch::Counts, Touch::Apart] {
                let plain = shapes[i].overlaps_plain(&shapes[j], touch);
                assert_eq!(shapes[i].overlaps(&shapes[j], touch), plain, "{i} {j} {touch:?}");
                assert_eq!(shapes[j].overlaps(&shapes[i], touch), shapes[j].overlaps_plain(&shapes[i], touch), "{j} {i} {touch:?}");
                asked += 1;
                yes += plain as usize;
            }
        }
    }
    // (armed: the field is small enough that a good part of the pairs overlap, and some only touch)
    assert!(yes * 8 > asked && yes * 8 < asked * 7, "{yes} of {asked}");
}

#[test]
fn many_pairs_shared_among_threads_are_the_pairs_of_a_plain_walk() {
    // (enough things on the field that the pairs are shared among threads - PAIRS_A_THREAD - and the plain walk held
    //  against them is the plain way of every pair whose rectangles meet)
    let mut dice = Dice(1202);
    let shapes: Vec<Shape> = (0..600).map(|_| mixed(&mut dice)).collect();
    let mut near = 0;
    let mut want = Vec::new();
    for i in 0..shapes.len() {
        for j in i + 1..shapes.len() {
            let (Some(a), Some(b)) = (shapes[i].bounds(), shapes[j].bounds()) else {
                continue;
            };
            if a.touches(&b, Touch::Counts) {
                near += 1;
                if shapes[i].overlaps_plain(&shapes[j], Touch::Apart) {
                    want.push((i as u32, j as u32));
                }
            }
        }
    }
    assert!(near >= super::PAIRS_A_THREAD * 2, "{near} pairs near each other: too few to be shared out");
    assert_eq!(overlapping_pairs(&shapes, Touch::Apart), want);
}

#[test]
fn shapes_a_millionth_apart_are_a_pair_when_meeting_counts() {
    let a = solid(0.0, 0.0, 10.0, 10.0, 0.0);
    let b = solid(10.000_001, 0.0, 20.0, 10.0, 0.0);
    assert!(a.overlaps(&b, Touch::Counts));
    assert_eq!(overlapping_pairs(&[a.clone(), b.clone()], Touch::Counts), vec![(0, 1)]);
    assert_eq!(overlapping(&[a, b], 0, Touch::Counts), vec![1]);
}

#[test]
fn a_shape_reaching_past_the_numbers_leaves_the_others_their_pairs() {
    let shapes = [solid(0.0, 0.0, 10.0, 10.0, 0.0), solid(5.0, 5.0, 15.0, 15.0, 0.0), solid(1e308, 1e308, 1.5e308, 1.5e308, 1e308)];
    assert!(shapes[2].bounds().is_none());
    assert_eq!(overlapping_pairs(&shapes, Touch::Counts), vec![(0, 1)]);
}
