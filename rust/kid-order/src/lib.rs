//! Putting things in order as the C++ these crates replaced did.
//!
//! Where that C++ sorted with a comparison that leaves some things equal, which of the equal ones came first was the
//! doing of the sort itself - and what was drawn, or where a thing fell, followed from it. So the order is kept:
//!
//! - `in_order` is the comparison of numbers for a sort that keeps equal things as they stood (C++'s stable_sort, Rust's
//!   sort_by): less, greater, or equal - and a "not a number" after every number, so that the comparison is one a sort
//!   can work with whatever it is given.
//! - `sort_as_cpp` is the sort that does not keep them (C++'s std::sort as the plug-in's compiler has it, Microsoft's
//!   `_Sort_unchecked` of VC 14.42, moved line for line): an insertion sort up to 32 things, a quicksort round a guessed
//!   median past that, a heap sort when the quicksort divides badly.

#![forbid(unsafe_code)]

use std::cmp::Ordering;

/// Which of two numbers comes first: by `<`, a "not a number" after every number and beside another.
pub fn in_order(a: f64, b: f64) -> Ordering {
    if a < b {
        Ordering::Less
    } else if b < a {
        Ordering::Greater
    } else {
        a.is_nan().cmp(&b.is_nan())
    }
}

/// The most things an insertion sort is given.
const SMALL: usize = 32;

/// Sorts `v` by `less` as C++'s std::sort does. A `less` that is no ordering at all (it says a thing is before another
/// and the other before it) may leave the things in any order, or stop with a panic - never more.
pub fn sort_as_cpp<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], less: &mut F) {
    let ideal = v.len() as isize;
    sort_range(v, 0, v.len(), ideal, less);
}

fn sort_range<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], mut first: usize, mut last: usize, mut ideal: isize, less: &mut F) {
    loop {
        if last - first <= SMALL {
            insertion_sort(v, first, last, less);
            return;
        }
        if ideal <= 0 {
            // heap sort if too many divisions
            make_heap(v, first, last, less);
            sort_heap(v, first, last, less);
            return;
        }
        // divide and conquer by quicksort
        let (low, high) = partition_by_median_guess(v, first, last, less);
        ideal = (ideal >> 1) + (ideal >> 2); // allow 1.5 log2(N) divisions
        if low - first < last - high {
            // loop on second half
            sort_range(v, first, low, ideal, less);
            first = high;
        } else {
            // loop on first half
            sort_range(v, high, last, ideal, less);
            last = low;
        }
    }
}

fn insertion_sort<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], first: usize, last: usize, less: &mut F) {
    if first == last {
        return;
    }
    for mid in first + 1..last {
        // order next element
        let value = v[mid];
        if less(&value, &v[first]) {
            // found new earliest element, move to front
            v.copy_within(first..mid, first + 1);
            v[first] = value;
        } else {
            // look for insertion point after first
            let mut hole = mid;
            while less(&value, &v[hole - 1]) {
                v[hole] = v[hole - 1]; // move hole down
                hole -= 1;
            }
            v[hole] = value; // insert element in hole
        }
    }
}

/// Sorts the median of three elements to the middle.
fn med3<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], first: usize, mid: usize, last: usize, less: &mut F) {
    if less(&v[mid], &v[first]) {
        v.swap(mid, first);
    }
    if less(&v[last], &v[mid]) {
        // swap middle and last, then test first again
        v.swap(last, mid);
        if less(&v[mid], &v[first]) {
            v.swap(mid, first);
        }
    }
}

/// Sorts a median element to the middle; `last` is the last element itself.
fn guess_median<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], first: usize, mid: usize, last: usize, less: &mut F) {
    let count = last - first;
    if 40 < count {
        // Tukey's ninther
        let step = (count + 1) >> 3;
        let two_step = step << 1;
        med3(v, first, first + step, first + two_step, less);
        med3(v, mid - step, mid, mid + step, less);
        med3(v, last - two_step, last - step, last, less);
        med3(v, first + step, mid, last - step, less);
    } else {
        med3(v, first, mid, last, less);
    }
}

/// Partitions [first, last): what is before the median, the things equal to it (the range returned), what is after.
fn partition_by_median_guess<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], first: usize, last: usize, less: &mut F) -> (usize, usize) {
    let mid = first + ((last - first) >> 1);
    guess_median(v, first, mid, last - 1, less);
    let mut pfirst = mid;
    let mut plast = pfirst + 1;

    while first < pfirst && !less(&v[pfirst - 1], &v[pfirst]) && !less(&v[pfirst], &v[pfirst - 1]) {
        pfirst -= 1;
    }
    while plast < last && !less(&v[plast], &v[pfirst]) && !less(&v[pfirst], &v[plast]) {
        plast += 1;
    }

    let mut gfirst = plast;
    let mut glast = pfirst;
    loop {
        // partition
        while gfirst < last {
            if less(&v[pfirst], &v[gfirst]) {
            } else if less(&v[gfirst], &v[pfirst]) {
                break;
            } else if plast != gfirst {
                v.swap(plast, gfirst);
                plast += 1;
            } else {
                plast += 1;
            }
            gfirst += 1;
        }
        while first < glast {
            let glast_prev = glast - 1;
            if less(&v[glast_prev], &v[pfirst]) {
            } else if less(&v[pfirst], &v[glast_prev]) {
                break;
            } else {
                pfirst -= 1;
                if pfirst != glast_prev {
                    v.swap(pfirst, glast_prev);
                }
            }
            glast -= 1;
        }
        if glast == first && gfirst == last {
            return (pfirst, plast);
        }
        if glast == first {
            // no room at bottom, rotate pivot upward
            if plast != gfirst {
                v.swap(pfirst, plast);
            }
            plast += 1;
            v.swap(pfirst, gfirst);
            pfirst += 1;
            gfirst += 1;
        } else if gfirst == last {
            // no room at top, rotate pivot downward
            glast -= 1;
            pfirst -= 1;
            if glast != pfirst {
                v.swap(glast, pfirst);
            }
            plast -= 1;
            v.swap(pfirst, plast);
        } else {
            glast -= 1;
            v.swap(gfirst, glast);
            gfirst += 1;
        }
    }
}

/// Percolates the hole up to `top` or to where `value` belongs. Places are counted from `first`.
fn push_heap_by_index<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], first: usize, hole: usize, top: usize, value: T, less: &mut F) {
    let mut hole = hole;
    while top < hole {
        let parent = (hole - 1) >> 1;
        if !less(&v[first + parent], &value) {
            break;
        }
        v[first + hole] = v[first + parent]; // move hole up to parent
        hole = parent;
    }
    v[first + hole] = value; // drop the value into the final hole
}

/// Percolates the hole down to `bottom`, then pushes `value`.
fn pop_heap_hole_by_index<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], first: usize, hole: usize, bottom: usize, value: T, less: &mut F) {
    let top = hole;
    let mut hole = hole;
    let mut index = hole;
    let max_sequence_non_leaf = (bottom - 1) >> 1;
    while index < max_sequence_non_leaf {
        // move hole down to larger child
        index = 2 * index + 2;
        if less(&v[first + index], &v[first + index - 1]) {
            index -= 1;
        }
        v[first + hole] = v[first + index];
        hole = index;
    }
    if index == max_sequence_non_leaf && bottom.is_multiple_of(2) {
        // only child at bottom, move hole down to it
        v[first + hole] = v[first + bottom - 1];
        hole = bottom - 1;
    }
    push_heap_by_index(v, first, hole, top, value, less);
}

fn make_heap<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], first: usize, last: usize, less: &mut F) {
    let bottom = last - first;
    let mut hole = bottom >> 1;
    while hole > 0 {
        // reheap top half, bottom to top
        hole -= 1;
        let value = v[first + hole];
        pop_heap_hole_by_index(v, first, hole, bottom, value, less);
    }
}

/// Orders a heap by repeatedly popping.
fn sort_heap<T: Copy, F: FnMut(&T, &T) -> bool>(v: &mut [T], first: usize, mut last: usize, less: &mut F) {
    while last - first >= 2 {
        last -= 1;
        let value = v[last];
        v[last] = v[first];
        pop_heap_hole_by_index(v, first, 0, last - first, value, less);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// What a test program wrote with the plug-in's compiler: lines of "<ideal> | <keys> | <the
    /// order std::sort left their numbers in>" (ideal -1: as std::sort is called; 0: its heap sort alone).
    const FIXTURE: &str = include_str!("../fixtures/order_fixture.txt");

    #[test]
    fn the_order_cpp_s_sort_leaves() {
        let mut lines = 0;
        for line in FIXTURE.lines().filter(|line| !line.is_empty() && !line.starts_with('#')) {
            let mut fields = line.split('|');
            let ideal: isize = fields.next().unwrap().trim().parse().unwrap();
            let keys: Vec<i32> = fields.next().unwrap().split_whitespace().map(|key| key.parse().unwrap()).collect();
            let expected: Vec<usize> = fields.next().unwrap().split_whitespace().map(|index| index.parse().unwrap()).collect();
            let mut order: Vec<usize> = (0..keys.len()).collect();
            let mut less = |a: &usize, b: &usize| keys[*a] < keys[*b];
            let count = order.len();
            sort_range(&mut order, 0, count, if ideal < 0 { count as isize } else { ideal }, &mut less);
            assert_eq!(order, expected, "ideal {ideal}, {} keys", keys.len());
            lines += 1;
        }
        assert!(lines >= 100, "{lines} lines");
    }

    #[test]
    fn numbers_in_order() {
        let mut numbers = [3.0, f64::NAN, -0.0, 0.0, f64::NEG_INFINITY, 1.0, f64::NAN, 0.0];
        numbers.sort_by(|a, b| in_order(*a, *b));
        assert_eq!(numbers[..6].iter().map(|n| n.to_bits()).collect::<Vec<_>>(), [f64::NEG_INFINITY, -0.0, 0.0, 0.0, 1.0, 3.0].map(f64::to_bits));
        assert!(numbers[6].is_nan() && numbers[7].is_nan());
    }
}
