//! The index against the plain way: every question asked of the index and of a walk over all the things, on made-up
//! rectangles - many sizes of list, lines and points among them, things that share edges, things that stand in the same
//! place - and a few cases written out by hand.

use super::*;

/// Numbers that look random and are the same every run.
struct Dice(u64);

impl Dice {
    fn next(&mut self) -> u64 {
        self.0 = self
            .0
            .wrapping_mul(6364136223846793005)
            .wrapping_add(1442695040888963407);
        self.0 >> 33
    }

    /// A whole number of 0..below.
    fn below(&mut self, below: u64) -> u64 {
        self.next() % below
    }

    /// A rectangle on a grid of whole numbers - so that edges meet exactly - and now and then a line, a point, or a
    /// copy of one made before.
    fn rect(&mut self, made: &[Rect], span: u64) -> Rect {
        if !made.is_empty() && self.below(12) == 0 {
            return made[self.below(made.len() as u64) as usize];
        }
        let x = self.below(span) as f64;
        let y = self.below(span) as f64;
        let w = match self.below(8) {
            0 => 0.0,
            _ => (1 + self.below(span / 6 + 1)) as f64,
        };
        let h = match self.below(8) {
            0 => 0.0,
            _ => (1 + self.below(span / 6 + 1)) as f64,
        };
        Rect::new(x, y, x + w, y + h)
    }
}

fn made(count: usize, seed: u64, span: u64) -> Vec<Rect> {
    let mut dice = Dice(seed);
    let mut rects = Vec::with_capacity(count);
    for _ in 0..count {
        let r = dice.rect(&rects, span);
        rects.push(r);
    }
    rects
}

fn plain<F: Fn(&Rect) -> bool>(rects: &[Rect], want: F) -> Vec<u32> {
    (0..rects.len() as u32)
        .filter(|&i| want(&rects[i as usize]))
        .collect()
}

#[test]
fn a_rect_is_put_in_order() {
    assert_eq!(
        Rect::new(5.0, 9.0, 1.0, 2.0),
        Rect {
            left: 1.0,
            top: 2.0,
            right: 5.0,
            bottom: 9.0
        }
    );
    assert!(Rect::new(0.0, 0.0, 0.0, 0.0).is_sound());
    assert!(
        !Rect {
            left: 2.0,
            top: 0.0,
            right: 1.0,
            bottom: 1.0
        }
        .is_sound()
    );
    assert!(!Rect::new(f64::NAN, 0.0, 1.0, 1.0).is_sound());
    assert!(!Rect::new(0.0, 0.0, f64::INFINITY, 1.0).is_sound());
}

#[test]
fn an_edge_in_common_counts_or_not() {
    let a = Rect::new(0.0, 0.0, 10.0, 10.0);
    let beside = Rect::new(10.0, 0.0, 20.0, 10.0);
    let corner = Rect::new(10.0, 10.0, 20.0, 20.0);
    let over = Rect::new(9.0, 9.0, 20.0, 20.0);
    let line = Rect::new(5.0, -5.0, 5.0, 15.0);
    assert!(a.touches(&beside, Touch::Counts) && !a.touches(&beside, Touch::Apart));
    assert!(a.touches(&corner, Touch::Counts) && !a.touches(&corner, Touch::Apart));
    assert!(a.touches(&over, Touch::Counts) && a.touches(&over, Touch::Apart));
    // (a line through a box is more than an edge in common)
    assert!(a.touches(&line, Touch::Apart) && line.touches(&a, Touch::Apart));
    assert_eq!(a.gap(&beside), 0.0);
    assert_eq!(a.gap(&Rect::new(13.0, 14.0, 20.0, 20.0)), 5.0);
}

#[test]
fn where_a_thing_stands_against_a_boundary() {
    let page = Rect::new(0.0, 0.0, 100.0, 200.0);
    assert_eq!(
        Rect::new(10.0, 10.0, 20.0, 20.0).place_in(&page),
        Place::Inside
    );
    assert_eq!(
        Rect::new(0.0, 0.0, 100.0, 200.0).place_in(&page),
        Place::Inside
    );
    assert_eq!(
        Rect::new(90.0, 10.0, 110.0, 20.0).place_in(&page),
        Place::Crossing
    );
    assert_eq!(
        Rect::new(100.0, 10.0, 110.0, 20.0).place_in(&page),
        Place::Outside
    );
    assert_eq!(
        Rect::new(150.0, 10.0, 160.0, 20.0).place_in(&page),
        Place::Outside
    );
    // (a guide-like line along the page's edge is on it, not out of it)
    assert_eq!(
        Rect::new(0.0, 0.0, 0.0, 200.0).place_in(&page),
        Place::Inside
    );
    // (a line along the page's edge that runs out past it crosses it: its part on the edge is inside)
    assert_eq!(
        Rect::new(-5.0, 0.0, 5.0, 0.0).place_in(&page),
        Place::Crossing
    );
    assert_eq!(
        Rect::new(100.0, 190.0, 100.0, 210.0).place_in(&page),
        Place::Crossing
    );
    // (...a line that meets the page at one point does not, nor one along the edge's line beyond the corner)
    assert_eq!(
        Rect::new(-5.0, 0.0, 0.0, 0.0).place_in(&page),
        Place::Outside
    );
    assert_eq!(
        Rect::new(110.0, 0.0, 120.0, 0.0).place_in(&page),
        Place::Outside
    );
    // (...nor a box that only meets the edge from outside, nor a point on the edge's line beyond the page)
    assert_eq!(
        Rect::new(-10.0, 0.0, 0.0, 50.0).place_in(&page),
        Place::Outside
    );
    assert_eq!(
        Rect::new(-10.0, -10.0, 0.0, 0.0).place_in(&page),
        Place::Outside
    );
    assert_eq!(
        Rect::new(-1.0, 0.0, -1.0, 0.0).place_in(&page),
        Place::Outside
    );
}

#[test]
fn an_unsound_rect_is_named() {
    let rects = vec![
        Rect::new(0.0, 0.0, 1.0, 1.0),
        Rect {
            left: 3.0,
            top: 0.0,
            right: 2.0,
            bottom: 1.0,
        },
    ];
    assert_eq!(Index::build(rects).err(), Some(BuildError::Unsound(1)));
    let rects = vec![Rect::new(0.0, 0.0, 1.0, f64::NAN)];
    assert_eq!(Index::build(rects).err(), Some(BuildError::Unsound(0)));
}

#[test]
fn nothing_is_found_in_an_empty_index() {
    let index = Index::build(Vec::new()).unwrap();
    let place = Rect::new(0.0, 0.0, 10.0, 10.0);
    assert!(index.is_empty());
    assert!(index.touching(&place, Touch::Counts).is_empty());
    assert!(index.within(&place).is_empty());
    assert!(index.covering(&place).is_empty());
    assert!(index.nearest(&place, 3, f64::INFINITY).is_empty());
    assert!(index.pairs(Touch::Counts).is_empty());
    assert!(index.duplicates(0.0).is_empty());
    assert!(index.leaving(&place, true).is_empty());
}

#[test]
fn a_few_things_by_hand() {
    // 0 a frame, 1 a frame over its corner, 2 a frame beside 0 (an edge in common), 3 a copy of 0, 4 far away,
    // 5 a small one inside 0
    let rects = vec![
        Rect::new(0.0, 0.0, 10.0, 10.0),
        Rect::new(8.0, 8.0, 14.0, 14.0),
        Rect::new(10.0, 0.0, 20.0, 6.0),
        Rect::new(0.0, 0.0, 10.0, 10.0),
        Rect::new(100.0, 100.0, 110.0, 110.0),
        Rect::new(2.0, 2.0, 4.0, 4.0),
    ];
    let index = Index::build(rects).unwrap();
    assert_eq!(index.len(), 6);
    assert_eq!(
        index.touching(&Rect::new(9.0, 9.0, 9.5, 9.5), Touch::Apart),
        vec![0, 1, 3]
    );
    assert_eq!(
        index.within(&Rect::new(0.0, 0.0, 10.0, 10.0)),
        vec![0, 3, 5]
    );
    assert_eq!(
        index.covering(&Rect::new(3.0, 3.0, 3.5, 3.5)),
        vec![0, 3, 5]
    );
    assert_eq!(
        index.pairs(Touch::Apart),
        vec![(0, 1), (0, 3), (0, 5), (1, 3), (3, 5)]
    );
    // (2 shares an edge with 0 and with its copy 3; 1 stands below 2, clear of it)
    assert_eq!(
        index.pairs(Touch::Counts),
        vec![(0, 1), (0, 2), (0, 3), (0, 5), (1, 3), (2, 3), (3, 5)]
    );
    assert_eq!(index.duplicates(0.0), vec![vec![0, 3]]);
    assert_eq!(
        index.leaving(&Rect::new(0.0, 0.0, 12.0, 12.0), false),
        vec![1, 2]
    );
    assert_eq!(
        index.leaving(&Rect::new(0.0, 0.0, 12.0, 12.0), true),
        vec![1, 2, 4]
    );
    let near = index.nearest(&Rect::new(30.0, 0.0, 31.0, 1.0), 2, f64::INFINITY);
    assert_eq!(near.iter().map(|n| n.id).collect::<Vec<_>>(), vec![2, 1]);
    assert_eq!(near[0].distance, 10.0);
    // (none farther than the reach)
    assert_eq!(
        index
            .nearest(&Rect::new(30.0, 0.0, 31.0, 1.0), 9, 10.0)
            .len(),
        1
    );
    assert!(
        index
            .nearest(&Rect::new(30.0, 0.0, 31.0, 1.0), 0, f64::INFINITY)
            .is_empty()
    );
}

#[test]
fn sides_that_agree_within_a_tolerance_are_one_place() {
    let rects = vec![
        Rect::new(0.0, 0.0, 10.0, 10.0),
        Rect::new(0.4, 0.0, 10.4, 10.0),
        Rect::new(0.8, 0.0, 10.8, 10.0),
        Rect::new(5.0, 0.0, 15.0, 10.0),
    ];
    let index = Index::build(rects).unwrap();
    assert!(index.duplicates(0.0).is_empty());
    // (0 with 1, 1 with 2: passed along into one group, though 0 and 2 are 0.8 apart)
    assert_eq!(index.duplicates(0.5), vec![vec![0, 1, 2]]);
    // (a tolerance that is no number is none)
    assert!(index.duplicates(f64::NAN).is_empty());
}

#[test]
fn every_answer_is_the_plain_walks() {
    for (count, seed, span) in [
        (1usize, 1u64, 40u64),
        (2, 2, 40),
        (15, 3, 40),
        (16, 4, 40),
        (17, 5, 60),
        (257, 6, 120),
        (1500, 7, 400),
        (4097, 8, 300),
    ] {
        let rects = made(count, seed, span);
        let index = Index::build(rects.clone()).unwrap();
        let mut dice = Dice(seed ^ 0x5eed);
        for _ in 0..60 {
            let place = dice.rect(&rects, span + 20);
            for touch in [Touch::Counts, Touch::Apart] {
                assert_eq!(
                    index.touching(&place, touch),
                    plain(&rects, |r| r.touches(&place, touch)),
                    "touching {count} {place:?}"
                );
            }
            assert_eq!(
                index.within(&place),
                plain(&rects, |r| place.holds(r)),
                "within {count} {place:?}"
            );
            assert_eq!(
                index.covering(&place),
                plain(&rects, |r| r.holds(&place)),
                "covering {count} {place:?}"
            );
            for outside_too in [false, true] {
                let want = plain(&rects, |r| match r.place_in(&place) {
                    Place::Inside => false,
                    Place::Crossing => true,
                    Place::Outside => outside_too,
                });
                assert_eq!(
                    index.leaving(&place, outside_too),
                    want,
                    "leaving {count} {place:?}"
                );
            }
            // nearest: the plain way sorts every thing by its gap, then by its name
            let mut all: Vec<Near> = (0..rects.len() as u32)
                .map(|i| Near {
                    id: i,
                    distance: rects[i as usize].gap(&place),
                })
                .collect();
            all.sort_by(|a, b| a.distance.total_cmp(&b.distance).then(a.id.cmp(&b.id)));
            let most = 1 + dice.below(12) as usize;
            let reach = if dice.below(3) == 0 {
                dice.below(span) as f64
            } else {
                f64::INFINITY
            };
            let want: Vec<Near> = all
                .into_iter()
                .filter(|n| n.distance <= reach)
                .take(most)
                .collect();
            assert_eq!(
                index.nearest(&place, most, reach),
                want,
                "nearest {count} {place:?} most {most} reach {reach}"
            );
        }
        if count <= 1500 {
            for touch in [Touch::Counts, Touch::Apart] {
                let mut want = Vec::new();
                for i in 0..rects.len() {
                    for j in i + 1..rects.len() {
                        if rects[i].touches(&rects[j], touch) {
                            want.push((i as u32, j as u32));
                        }
                    }
                }
                assert_eq!(index.pairs(touch), want, "pairs {count}");
            }
            // duplicates with no tolerance: the things with the very same four sides
            let mut want: Vec<Vec<u32>> = Vec::new();
            let mut taken = vec![false; rects.len()];
            for i in 0..rects.len() {
                if taken[i] {
                    continue;
                }
                let same: Vec<u32> = (i..rects.len())
                    .filter(|&j| rects[j] == rects[i])
                    .map(|j| j as u32)
                    .collect();
                for &j in &same {
                    taken[j as usize] = true;
                }
                if same.len() > 1 {
                    want.push(same);
                }
            }
            assert_eq!(index.duplicates(0.0), want, "duplicates {count}");
        }
    }
}

#[test]
fn every_thing_is_under_the_root() {
    let rects = made(3000, 11, 500);
    let index = Index::build(rects.clone()).unwrap();
    let everything = Rect::new(-1.0, -1.0, 2000.0, 2000.0);
    assert_eq!(
        index.touching(&everything, Touch::Apart).len()
            + plain(&rects, |r| !r.touches(&everything, Touch::Apart)).len(),
        3000
    );
    assert_eq!(index.within(&everything), (0..3000).collect::<Vec<u32>>());
    for id in [0u32, 1, 1499, 2999] {
        assert_eq!(index.rect(id), Some(rects[id as usize]));
    }
    assert_eq!(index.rect(3000), None);
}
