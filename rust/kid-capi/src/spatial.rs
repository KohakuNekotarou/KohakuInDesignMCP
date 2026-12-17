//! The C entry points of the spatial index and the shapes (include/kid/kid_spatial.h, kid-spatial).
//!
//! THE THINGS A QUESTION IS ASKED OF come as one record, KidThings: for each thing its rectangle, and - when shapes are
//! asked - its outlines (how many, each one's points and whether it is closed) and how far its stroke reaches. A thing
//! with no outline is its rectangle.
//! Every answer is whole numbers - the things by their places in the list - in the order the question states.

use kid_spatial::shape::{self, Outline, PathPoint, Shape};
use kid_spatial::{Index, Rect, Touch};

use crate::answer::{KidAnswer, answered, array_arg};

/// The KidThings of kid_spatial.h.
#[repr(C)]
pub struct KidThings {
    count: usize,
    rects: *const f64,
    outline_counts: *const u32,
    point_counts: *const u32,
    closed: *const u8,
    points: *const f64,
    reach: *const f64,
    tolerance: f64,
}

struct Things {
    rects: Vec<Rect>,
    shapes: Vec<Shape>,
}

/// The caller's things, read whole; why not, when the record does not hold together.
///
/// # Safety
/// things must be null or point to a KidThings whose arrays are as long as the header says.
unsafe fn things_arg(things: *const KidThings) -> Result<Things, Vec<u8>> {
    // SAFETY: null or a KidThings, by the contract above.
    let Some(t) = (unsafe { things.as_ref() }) else {
        return Err(b"no things were given".to_vec());
    };
    let four = t
        .count
        .checked_mul(4)
        .ok_or_else(|| b"too many things".to_vec())?;
    // SAFETY: each array is as long as kid_spatial.h says for the counts given (the caller's contract).
    let numbers = unsafe { array_arg(t.rects, four) };
    if numbers.len() != four {
        return Err(b"the rectangles are missing".to_vec());
    }
    let rects: Vec<Rect> = numbers
        .as_chunks::<4>()
        .0
        .iter()
        .map(|n| Rect::new(n[0], n[1], n[2], n[3]))
        .collect();
    if let Some(bad) = rects.iter().position(|r| !r.is_sound()) {
        return Err(
            format!("the rectangle of thing {bad} is not made of finite numbers").into_bytes(),
        );
    }
    // SAFETY: as above.
    let (outline_counts, reach) = unsafe {
        (
            array_arg(t.outline_counts, t.count),
            array_arg(t.reach, t.count),
        )
    };
    // (counted with a check: a sum that wrapped would leave the arrays read shorter than the counts walked below)
    let outlines = outline_counts
        .iter()
        .try_fold(0usize, |sum, &n| sum.checked_add(n as usize))
        .ok_or_else(|| b"too many outlines".to_vec())?;
    // SAFETY: as above.
    let (point_counts, closed) = unsafe {
        (
            array_arg(t.point_counts, outlines),
            array_arg(t.closed, outlines),
        )
    };
    if point_counts.len() != outlines || closed.len() != outlines {
        return Err(b"the outlines are missing".to_vec());
    }
    let all = point_counts
        .iter()
        .try_fold(0usize, |sum, &n| sum.checked_add(n as usize))
        .ok_or_else(|| b"too many points".to_vec())?;
    let six = all
        .checked_mul(6)
        .ok_or_else(|| b"too many points".to_vec())?;
    // SAFETY: as above.
    let coordinates = unsafe { array_arg(t.points, six) };
    if coordinates.len() != six {
        return Err(b"the points are missing".to_vec());
    }
    let mut next_outline = 0;
    let mut next_point = 0;
    let mut shapes = Vec::with_capacity(t.count);
    for (i, rect) in rects.iter().enumerate() {
        let stroke = reach.get(i).copied().unwrap_or(0.0);
        let mut made: Vec<Outline> = Vec::new();
        for _ in 0..outline_counts.get(i).copied().unwrap_or(0) {
            let count = point_counts[next_outline] as usize;
            let path: Vec<PathPoint> = coordinates[next_point * 6..(next_point + count) * 6]
                .as_chunks::<6>()
                .0
                .iter()
                .map(|p| PathPoint {
                    left: (p[0], p[1]),
                    anchor: (p[2], p[3]),
                    right: (p[4], p[5]),
                })
                .collect();
            made.push(shape::outline_of(
                &path,
                closed[next_outline] != 0,
                t.tolerance,
            ));
            next_outline += 1;
            next_point += count;
        }
        // (a thing with no outline is its rectangle; so is one whose outline holds a number that is none)
        let drawn = Shape::new(made, stroke);
        shapes.push(if drawn.is_sound() {
            drawn
        } else {
            Shape::of_rect(rect, stroke)
        });
    }
    Ok(Things { rects, shapes })
}

fn touch_of(edges_count: i32) -> Touch {
    if edges_count != 0 {
        Touch::Counts
    } else {
        Touch::Apart
    }
}

fn index_of(rects: Vec<Rect>) -> Result<Index, Vec<u8>> {
    Index::build(rects).map_err(|_| b"the things could not be put in an index".to_vec())
}

/// What a question comes to before it is handed back: its answer, or why there is none.
type Asked = Result<KidAnswer, Vec<u8>>;

/// The answer handed to the caller: the question's own, or the "no" with its reason.
fn said(asked: Asked) -> KidAnswer {
    asked.unwrap_or_else(KidAnswer::no)
}

/// A "yes" of these whole numbers.
fn of_ids(ids: impl IntoIterator<Item = u32>) -> KidAnswer {
    let mut answer = KidAnswer::yes();
    for id in ids {
        answer.int(id);
    }
    answer
}

/// The rectangle of the thing a question is asked of.
fn rect_at(rects: &[Rect], of: usize) -> Result<Rect, Vec<u8>> {
    rects
        .get(of)
        .copied()
        .ok_or_else(|| b"no such thing".to_vec())
}

/// Every two things that overlap. by_shape 0: their rectangles; else their shapes, strokes with them. The answer: the
/// pairs, two whole numbers each, the smaller first, in order.
///
/// # Safety
/// things as things_arg's.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_spatial_pairs(
    things: *const KidThings,
    by_shape: i32,
    edges_count: i32,
) -> *mut KidAnswer {
    answered(|| {
        // (read inside the catch: a panic while reading the caller's things is a "no" too, never an unwind into C)
        // SAFETY: passed on from the caller's contract.
        let read = unsafe { things_arg(things) };
        said(read.and_then(|t| {
            let pairs = if by_shape != 0 {
                shape::overlapping_pairs(&t.shapes, touch_of(edges_count))
            } else {
                index_of(t.rects)?.pairs(touch_of(edges_count))
            };
            Ok(of_ids(pairs.into_iter().flat_map(|(a, b)| [a, b])))
        }))
    })
}

/// The things one of them (the one at of) overlaps - never itself. The answer: their places, smallest first.
///
/// # Safety
/// things as things_arg's.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_spatial_touching(
    things: *const KidThings,
    of: usize,
    by_shape: i32,
    edges_count: i32,
) -> *mut KidAnswer {
    answered(|| {
        // (read inside the catch: a panic while reading the caller's things is a "no" too, never an unwind into C)
        // SAFETY: passed on from the caller's contract.
        let read = unsafe { things_arg(things) };
        said(read.and_then(|t| {
            let place = rect_at(&t.rects, of)?;
            if by_shape != 0 {
                let overlapped = shape::overlapping(&t.shapes, of, touch_of(edges_count));
                return Ok(of_ids(overlapped));
            }
            let touching = index_of(t.rects)?.touching(&place, touch_of(edges_count));
            Ok(of_ids(touching.into_iter().filter(|&i| i as usize != of)))
        }))
    })
}

/// The things nearest to one of them, by the room between their rectangles - at most most, none farther than reach (a
/// negative reach: no limit), never itself. The answer: their places, nearest first; the real numbers their distances.
///
/// # Safety
/// things as things_arg's.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_spatial_nearest(
    things: *const KidThings,
    of: usize,
    most: usize,
    reach: f64,
) -> *mut KidAnswer {
    answered(|| {
        // (read inside the catch: a panic while reading the caller's things is a "no" too, never an unwind into C)
        // SAFETY: passed on from the caller's contract.
        let read = unsafe { things_arg(things) };
        said(read.and_then(|t| {
            let place = rect_at(&t.rects, of)?;
            let index = index_of(t.rects)?;
            let reach = if reach < 0.0 { f64::INFINITY } else { reach };
            let mut answer = KidAnswer::yes();
            // (one more is asked for: the thing itself stands at no distance from itself)
            for near in index
                .nearest(&place, most.saturating_add(1), reach)
                .into_iter()
                .filter(|n| n.id as usize != of)
                .take(most)
            {
                answer.int(near.id).real(near.distance);
            }
            Ok(answer)
        }))
    })
}

/// The things that stand in the same place - the four sides of their rectangles agree within tolerance - in groups of
/// two or more. The answer: for each group how many it holds, then their places.
///
/// # Safety
/// things as things_arg's.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_spatial_duplicates(
    things: *const KidThings,
    tolerance: f64,
) -> *mut KidAnswer {
    answered(|| {
        // (read inside the catch: a panic while reading the caller's things is a "no" too, never an unwind into C)
        // SAFETY: passed on from the caller's contract.
        let read = unsafe { things_arg(things) };
        said(read.and_then(|t| {
            let groups = index_of(t.rects)?.duplicates(tolerance);
            let counted = groups
                .into_iter()
                .flat_map(|g| std::iter::once(g.len() as u32).chain(g));
            Ok(of_ids(counted))
        }))
    })
}

/// The things whose rectangles are not wholly inside boundary (four doubles): the ones that cross its edge and, with
/// outside_too not 0, the ones wholly outside it. The answer: their places, smallest first.
///
/// # Safety
/// things as things_arg's; boundary null or four readable doubles.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_spatial_leaving(
    things: *const KidThings,
    boundary: *const f64,
    outside_too: i32,
) -> *mut KidAnswer {
    answered(|| {
        // (read inside the catch: a panic while reading the caller's things is a "no" too, never an unwind into C)
        // SAFETY: passed on from the caller's contract.
        let (read, four) = unsafe { (things_arg(things), array_arg(boundary, 4)) };
        let edge = (four.len() == 4)
            .then(|| Rect::new(four[0], four[1], four[2], four[3]))
            .filter(|r| r.is_sound());
        said(read.and_then(|t| {
            let Some(edge) = edge else {
                return Err(b"the boundary is not made of four finite numbers".to_vec());
            };
            Ok(of_ids(index_of(t.rects)?.leaving(&edge, outside_too != 0)))
        }))
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::answer::{kid_free, kid_ints, kid_ok, kid_reals};

    fn ints(answer: *mut KidAnswer) -> Option<Vec<i64>> {
        // SAFETY: a live answer of this library's, given back here once.
        unsafe {
            let ok = kid_ok(answer) != 0;
            let (mut list, mut count) = (std::ptr::null(), 0usize);
            kid_ints(answer, &mut list, &mut count);
            let got = if count == 0 {
                Vec::new()
            } else {
                std::slice::from_raw_parts(list, count).to_vec()
            };
            kid_free(answer);
            ok.then_some(got)
        }
    }

    #[test]
    fn the_questions_by_rectangle_and_by_shape() {
        // 0 a square; 1 a turned square (a diamond) whose rectangle overlaps 0's corner and whose shape does not;
        // 2 a square two away from 0, with a stroke; 3 a copy of 0's rectangle with no outline of its own
        let rects: [f64; 16] = [
            0.0, 0.0, 10.0, 10.0, 8.0, 8.0, 28.0, 28.0, 12.0, 0.0, 22.0, 6.0, 0.0, 0.0, 10.0, 10.0,
        ];
        let corner = |x: f64, y: f64| [x, y, x, y, x, y];
        let mut points: Vec<f64> = Vec::new();
        for p in [(0.0, 0.0), (10.0, 0.0), (10.0, 10.0), (0.0, 10.0)] {
            points.extend(corner(p.0, p.1));
        }
        for p in [(18.0, 8.0), (28.0, 18.0), (18.0, 28.0), (8.0, 18.0)] {
            points.extend(corner(p.0, p.1));
        }
        for p in [(12.0, 0.0), (22.0, 0.0), (22.0, 6.0), (12.0, 6.0)] {
            points.extend(corner(p.0, p.1));
        }
        let outline_counts: [u32; 4] = [1, 1, 1, 0];
        let point_counts: [u32; 3] = [4, 4, 4];
        let closed: [u8; 3] = [1, 1, 1];
        let reach: [f64; 4] = [0.0, 0.0, 2.5, 0.0];
        let things = KidThings {
            count: 4,
            rects: rects.as_ptr(),
            outline_counts: outline_counts.as_ptr(),
            point_counts: point_counts.as_ptr(),
            closed: closed.as_ptr(),
            points: points.as_ptr(),
            reach: reach.as_ptr(),
            tolerance: 0.01,
        };
        // SAFETY: the record's arrays are this test's own, as long as it says.
        unsafe {
            // by rectangle: 0 and 1 overlap, 0 and its copy 3, 1 and 3; 2 stands clear of them all
            assert_eq!(
                ints(kid_spatial_pairs(&things, 0, 0)),
                Some(vec![0, 1, 0, 3, 1, 3])
            );
            // by shape: the diamond is clear of the square; the stroked square reaches it
            assert_eq!(
                ints(kid_spatial_pairs(&things, 1, 0)),
                // (...and the diamond's top corner, two under the stroked square)
                Some(vec![0, 2, 0, 3, 1, 2, 2, 3])
            );
            assert_eq!(
                ints(kid_spatial_touching(&things, 0, 0, 0)),
                Some(vec![1, 3])
            );
            assert_eq!(
                ints(kid_spatial_touching(&things, 0, 1, 0)),
                Some(vec![2, 3])
            );
            assert_eq!(
                ints(kid_spatial_duplicates(&things, 0.0)),
                Some(vec![2, 0, 3])
            );
            let page = [0.0, 0.0, 20.0, 20.0];
            assert_eq!(
                ints(kid_spatial_leaving(&things, page.as_ptr(), 0)),
                Some(vec![1, 2])
            );
            let near = kid_spatial_nearest(&things, 2, 2, -1.0);
            let (mut reals, mut count) = (std::ptr::null(), 0usize);
            kid_reals(near, &mut reals, &mut count);
            assert_eq!(std::slice::from_raw_parts(reals, count), &[2.0, 2.0]);
            // (three stand two away - 0, the diamond's rectangle and 3: the two smaller places)
            assert_eq!(ints(near), Some(vec![0, 1]));
            // what is no question
            assert_eq!(ints(kid_spatial_pairs(std::ptr::null(), 0, 0)), None);
            assert_eq!(ints(kid_spatial_touching(&things, 9, 0, 0)), None);
            assert_eq!(
                ints(kid_spatial_leaving(&things, std::ptr::null(), 0)),
                None
            );
            let bad: [f64; 4] = [0.0, f64::NAN, 1.0, 1.0];
            let broken = KidThings {
                count: 1,
                rects: bad.as_ptr(),
                outline_counts: std::ptr::null(),
                point_counts: std::ptr::null(),
                closed: std::ptr::null(),
                points: std::ptr::null(),
                reach: std::ptr::null(),
                tolerance: 0.0,
            };
            assert_eq!(ints(kid_spatial_pairs(&broken, 0, 0)), None);
        }
    }
}
