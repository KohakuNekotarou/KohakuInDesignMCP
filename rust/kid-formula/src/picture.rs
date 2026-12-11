//! What a text draws, whichever kind it is: the one door pageItem.kesPlot goes through for
//!
//! ```text
//! a formula      x = cos(3t); y = sin(2t)                      its curves, fitted
//! an equation    x^2 + y^2 = 1                                 the lines where it holds
//! rules          start: F--F--F; F -> F+F--F+F; angle = 60     the picture they grow
//! ```
//!
//! and for what any of them may add: `fold = 6` (the picture six times, each turned a sixth of the way round 0, 0 from
//! the last) and `mirror = 1` (the picture and its image across the x axis, before the fold).
//!
//! A formula's curve in space (it gives z, toward the eye) is drawn as the eye sees it, held about its own middle as
//! pageItem.kesTurn holds a shape by four plain values of the formula: spin, tip, roll, distance. Its back, when a
//! caller asks for it, is drawn apart: the runs behind the curve's own upright axis - the line through its middle along
//! y; a place is behind when its offset from that line across x and z, turned as the curve is, points away from the eye.
//!
//! The C++ the plug-in had until 2026-11-24 (KIDMCPPicture), moved line for line.

use crate::curve::{self, Path, Polyline, Pt, larger, smaller};
use crate::functions::percent_g;
use crate::turn::{self, Pose};
use crate::{Program, WILD, grow};

/// How near a fit keeps to its curve, for a picture `width` by `height` in its own units - asked once what is drawn has
/// been measured, since how large one unit comes out on the page depends on that.
pub type Tolerance<'a> = dyn FnMut(f64, f64) -> f64 + 'a;

/// The most values of its stepped ranges an equation is drawn at (contours). Past it the text is refused in words.
pub const MOST_VALUES: usize = 100;

/// How many places a curve is asked at to be measured.
const SAMPLES: i32 = 2000;

const NO_POINT: &[u8] = b"the formula has no point anywhere in its range: every value worked out is not a number (a square root of a negative, a division by 0) or is past a thousand million";

fn knots(paths: &[Path]) -> usize {
    paths.iter().map(|path| path.knots.len()).sum()
}

fn together(most_knots: usize) -> Vec<u8> {
    format!("the formula's curves need more than {most_knots} points together: fewer curves, or a shorter range").into_bytes()
}

/// A formula's curves: measured first - the size the fit's tolerance is asked for - and then fitted, one after another
/// under one ceiling.
fn curves(program: &mut Program, tolerance: &mut Tolerance, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    let (mut left, mut top, mut right, mut bottom) = (0.0, 0.0, 0.0, 0.0);
    let mut any = false;
    for c in 0..program.curves() {
        let (from, to) = program.begin(c)?;
        for i in 0..=SAMPLES {
            let (mut x, mut y) = (0.0, 0.0);
            if !program.at(from + (to - from) * f64::from(i) / 2000.0, &mut x, &mut y) {
                continue;
            }
            if !any {
                (left, right, top, bottom) = (x, x, y, y);
                any = true;
            }
            left = smaller(left, x);
            right = larger(right, x);
            top = smaller(top, y);
            bottom = larger(bottom, y);
        }
    }
    if !any {
        return Err(NO_POINT.to_vec());
    }
    if !(right - left > 0.0) && !(bottom - top > 0.0) {
        return Err(format!("the formula draws a single point ({}, {}): nothing to make a path of", percent_g(left, 6), percent_g(top, 6)).into_bytes());
    }
    let near = tolerance(right - left, bottom - top);
    for c in 0..program.curves() {
        let (from, to) = program.begin(c)?;
        let made = knots(out);
        if made >= most_knots {
            return Err(together(most_knots));
        }
        let mut curve = |at: f64, point: &mut Pt| program.at(at, &mut point.x, &mut point.y);
        if let Err(no) = curve::fit(&mut curve, from, to, near, most_knots - made, out) {
            // (After the first curve the fit's own words name what was left of the ceiling - "more than 6 points" of 5000
            //  circles.)
            return Err(if no.too_many && made > 0 { together(most_knots) } else { no.why });
        }
    }
    Ok(())
}

const AT_THE_EYE: &[u8] = b"a place of the curve comes to the eye or behind it: a larger distance (or 0, to see it from endlessly far)";

/// The curve's middle in space and how it is held.
struct Seen {
    pose: Pose,
    mx: f64,
    my: f64,
    mz: f64,
}

impl Seen {
    /// Where the eye sees the place (x, y, z) - the formula's space, y up - in that space, written through `out`. False,
    /// and `out` as it was, at the eye or behind it.
    fn see(&self, x: f64, y: f64, z: f64, out: &mut Pt) -> bool {
        let mut page = Pt::default();
        // a turn's y goes down, the formula's up
        if !turn::see(&self.pose, self.mx, -self.my, x, -y, z - self.mz, &mut page, None) {
            return false;
        }
        *out = Pt::new(page.x, -page.y);
        true
    }

    /// How far the place stands before the curve's own upright axis, toward the eye - below 0: behind it. Its offset from
    /// the line through the middle along y, across x and z, turned as the curve is (no perspective: only the side is
    /// asked).
    fn front(&self, x: f64, z: f64) -> f64 {
        turn::point(&self.pose, x - self.mx, 0.0, z - self.mz).2
    }
}

/// How the curve `begin` chose is held: the formula's spin, tip, roll and distance, each a plain number.
fn pose_of(program: &Program, pose: &mut Pose) -> Result<(), Vec<u8>> {
    for name in ["spin", "tip", "roll", "distance"] {
        if !program.gives(name.as_bytes()) {
            continue;
        }
        let value = program.value(name.as_bytes());
        if !value.is_finite() || value.abs() > WILD {
            return Err(format!("{name} says how the curve in space is seen: a plain number, the same all along it ({name} = 30)").into_bytes());
        }
        match name {
            "spin" => pose.spin = value,
            "tip" => pose.tip = value,
            "roll" => pose.roll = value,
            _ => pose.distance = value,
        }
    }
    if pose.distance < 0.0 {
        return Err(b"distance is how far the eye is from the curve's middle: 0 (from endlessly far) or more".to_vec());
    }
    Ok(())
}

/// The level of the place at `at` of the curve `begin` chose; None where the curve has no place.
fn level_at(program: &mut Program, seen: &Seen, level_of: &dyn Fn(f64) -> i32, at: f64) -> Option<i32> {
    let (mut x, mut y, mut z) = (0.0, 0.0, 0.0);
    if !program.at3(at, &mut x, &mut y, &mut z) {
        return None;
    }
    Some(level_of(seen.front(x, z)))
}

/// A curve in space: its middle found, what the eye sees of it measured - the size the fit's tolerance is asked for, and
/// how far its places stand before and behind its own upright axis (the reach) - and fitted run by run into `levels`:
/// the reach parted into as many bands as there are levels, level 0 the nearest; one level, the curve whole. Each change
/// of level is found between two of 2000 samples and halved down to. (Two levels: before the axis and behind it - a
/// place on the axis is before it.)
fn deep_curves(program: &mut Program, tolerance: &mut Tolerance, most_knots: usize, levels: &mut Vec<Vec<Path>>) -> Result<(), Vec<u8>> {
    let steps = levels.len().max(1);
    levels.resize(steps, Vec::new());
    let (mut lo, mut hi) = ([0.0f64; 3], [0.0f64; 3]);
    let mut any = false;
    for c in 0..program.curves() {
        let (from, to) = program.begin(c)?;
        for i in 0..=SAMPLES {
            let mut p = [0.0f64; 3];
            let [x, y, z] = &mut p;
            if !program.at3(from + (to - from) * f64::from(i) / f64::from(SAMPLES), x, y, z) {
                continue;
            }
            for a in 0..3 {
                lo[a] = if any { smaller(lo[a], p[a]) } else { p[a] };
                hi[a] = if any { larger(hi[a], p[a]) } else { p[a] };
            }
            any = true;
        }
    }
    if !any {
        return Err(NO_POINT.to_vec());
    }
    let mut seen = Seen { pose: Pose::default(), mx: (lo[0] + hi[0]) / 2.0, my: (lo[1] + hi[1]) / 2.0, mz: (lo[2] + hi[2]) / 2.0 };

    let (mut left, mut top, mut right, mut bottom, mut reach) = (0.0, 0.0, 0.0, 0.0, 0.0);
    let mut shown = false;
    for c in 0..program.curves() {
        let (from, to) = program.begin(c)?;
        pose_of(program, &mut seen.pose)?;
        for i in 0..=SAMPLES {
            let (mut x, mut y, mut z) = (0.0, 0.0, 0.0);
            if !program.at3(from + (to - from) * f64::from(i) / f64::from(SAMPLES), &mut x, &mut y, &mut z) {
                continue;
            }
            let mut q = Pt::default();
            if !seen.see(x, y, z, &mut q) {
                return Err(AT_THE_EYE.to_vec());
            }
            left = if shown { smaller(left, q.x) } else { q.x };
            right = if shown { larger(right, q.x) } else { q.x };
            top = if shown { smaller(top, q.y) } else { q.y };
            bottom = if shown { larger(bottom, q.y) } else { q.y };
            reach = larger(reach, seen.front(x, z).abs());
            shown = true;
        }
    }
    if !shown || (!(right - left > 0.0) && !(bottom - top > 0.0)) {
        return Err(b"the curve in space is seen as a single point: nothing to make a path of (another spin or tip)".to_vec());
    }
    let near = tolerance(right - left, bottom - top);
    // The level a place stands at: its band of the reach, from the nearest (0) to the farthest - a place exactly on a
    // band's edge in the nearer band (on the axis, before it), and one a hair past it in the farther: two levels are the
    // sign of `front` (no slack at the edge - a billionth of it took a spring's last point, a hair behind its axis, to
    // the front: a run of its own).
    let level_of = move |front: f64| -> i32 {
        if steps <= 1 || !(reach > 0.0) {
            return 0;
        }
        let u = (reach - front) / (2.0 * reach) * steps as f64;
        larger(0.0, smaller((steps - 1) as f64, u.ceil() - 1.0)) as i32
    };

    for c in 0..program.curves() {
        let (from, to) = program.begin(c)?;
        pose_of(program, &mut seen.pose)?;
        // The runs: from, to, and the level.
        let mut runs: Vec<(f64, f64, i32)> = Vec::new();
        if steps <= 1 {
            runs.push((from, to, 0));
        } else {
            let (mut run_from, mut last_at) = (from, from);
            let mut current = -1; // the level of the run being walked, -1 before the first place
            for i in 0..=SAMPLES {
                let at = from + (to - from) * f64::from(i) / f64::from(SAMPLES);
                let Some(level) = level_at(program, &seen, &level_of, at) else {
                    continue; // a break: the fit lifts the pen there
                };
                if current < 0 {
                    current = level;
                }
                // Every change of level between the last sample and this one, halved down to (a curve that crosses two
                // bands between two samples crosses them one after the other).
                let mut guard = 0;
                while level != current && guard <= steps as i32 {
                    let (mut a, mut b) = (last_at, at);
                    for _ in 0..40 {
                        let m = (a + b) / 2.0;
                        let Some(here) = level_at(program, &seen, &level_of, m) else {
                            break;
                        };
                        if here == current {
                            a = m;
                        } else {
                            b = m;
                        }
                    }
                    runs.push((run_from, b, current));
                    run_from = b;
                    last_at = b;
                    current = match level_at(program, &seen, &level_of, b) {
                        Some(next) if next != current => next,
                        _ => level,
                    };
                    guard += 1;
                }
                current = level;
                last_at = at;
            }
            runs.push((run_from, to, current.max(0)));
        }
        let seen = &seen;
        let mut curve = |at: f64, point: &mut Pt| {
            let (mut x, mut y, mut z) = (0.0, 0.0, 0.0);
            program.at3(at, &mut x, &mut y, &mut z) && seen.see(x, y, z, point)
        };
        for (a, b, level) in runs {
            let made: usize = levels.iter().map(|level| knots(level)).sum();
            if made >= most_knots {
                return Err(together(most_knots));
            }
            if let Err(no) = curve::fit(&mut curve, a, b, near, most_knots - made, &mut levels[level as usize]) {
                return Err(if no.too_many && made > 0 { together(most_knots) } else { no.why });
            }
        }
    }
    Ok(())
}

/// An equation's lines: looked for at each value of its stepped ranges, measured, and then fitted under one ceiling.
///
/// At 100 values at most: every value is a search of its own over the whole box (a formula's curve is only walked), and
/// 5000 of them took 108 seconds before the ceiling on points was met. Refused before the first search.
///
/// (2026-12-02) The values are searched - and then fitted - each on a copy of the program of its own, shared among the
/// processor's threads (an equation's value at a place follows from the place and the stepped values alone, read once by
/// begin: no state goes from one place to the next). What each value found is taken in the order of the values, as one
/// thread took it; a fit is kept only when it came out whole and within what is left of the ceiling - any other is made
/// again here as one thread made it, so its words and the ceiling's are the same. `sin(x) + sin(y) = c` at 7 values: 870
/// ms on one thread.
fn lines(program: &mut Program, tolerance: &mut Tolerance, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    if program.curves() > MOST_VALUES {
        return Err(format!("an equation is drawn at {MOST_VALUES} values of its stepped ranges at most (this one has {}): a larger step", program.curves()).into_bytes());
    }
    let count = program.curves();
    // (each value: the reason begin gave, or what the search found and the reason it found nothing)
    let searched = each_value(program, count, |copy, c| match copy.begin(c) {
        Err(why) => Err(why),
        Ok(_) => {
            let [l, r, b, t] = copy.frame();
            let mut found = Vec::new();
            let said = curve::trace_lines(&mut |x, y| copy.residual(x, y), l, b, r, t, &mut found).err();
            Ok((found, said))
        }
    });
    let mut traced: Vec<Vec<Polyline>> = vec![Vec::new(); count];
    let (mut left, mut top, mut right, mut bottom) = (0.0, 0.0, 0.0, 0.0);
    let mut any = false;
    let mut nowhere: Vec<u8> = Vec::new();
    for (c, result) in searched.into_iter().enumerate() {
        let (found, said) = result?;
        // (One value of a stepped range at which the equation holds nowhere is no refusal - a contour above the highest
        //  hill: only when it holds at none of them.)
        if let Some(said) = said {
            if nowhere.is_empty() {
                nowhere = said;
            }
            continue;
        }
        traced[c] = found;
        for line in &traced[c] {
            for at in &line.points {
                if !any {
                    (left, right, top, bottom) = (at.x, at.x, at.y, at.y);
                    any = true;
                }
                left = smaller(left, at.x);
                right = larger(right, at.x);
                top = smaller(top, at.y);
                bottom = larger(bottom, at.y);
            }
        }
    }
    if !any {
        return Err(if nowhere.is_empty() { b"the equation left no line".to_vec() } else { nowhere });
    }
    let near = tolerance(right - left, bottom - top);
    let together = || format!("the equation's lines need more than {most_knots} points together: fewer values, a smaller box, or an equation that turns less often").into_bytes();
    let fitted = each_value(program, count, |copy, c| {
        if traced[c].is_empty() || copy.begin(c).is_err() {
            return None;
        }
        let mut made = Vec::new();
        curve::fit_traced(&mut |x, y| copy.residual(x, y), &traced[c], near, most_knots, &mut made).ok().map(|()| made)
    });
    for (c, made_here) in fitted.into_iter().enumerate() {
        if traced[c].is_empty() {
            continue;
        }
        program.begin(c)?;
        let made = knots(out);
        if made >= most_knots {
            return Err(together());
        }
        match made_here {
            Some(paths) if knots(&paths) <= most_knots - made => out.extend(paths),
            _ => {
                if let Err(why) = curve::fit_traced(&mut |x, y| program.residual(x, y), &traced[c], near, most_knots - made, out) {
                    // (The fit's own words name what was left of the ceiling for this value's lines: said as the whole of it.)
                    return Err(if why.starts_with(b"the equation's lines need more than") { together() } else { why });
                }
            }
        }
    }
    Ok(())
}

/// `work` done for each of `count` values, each on a copy of `program` - the values shared among the processor's threads
/// (one thread: on one copy, in order) - and what it gave, in the order of the values.
fn each_value<T: Send>(program: &Program, count: usize, work: impl Fn(&mut Program, usize) -> T + Sync) -> Vec<T> {
    let threads = std::thread::available_parallelism().map_or(1, |n| n.get()).min(MOST_THREADS).min(count);
    if threads <= 1 {
        let mut copy = program.clone();
        return (0..count).map(|c| work(&mut copy, c)).collect();
    }
    let next = std::sync::atomic::AtomicUsize::new(0);
    let mut done: Vec<(usize, T)> = std::thread::scope(|scope| {
        let parts: Vec<_> = (0..threads)
            .map(|_| {
                let (next, work) = (&next, &work);
                let mut copy = program.clone();
                scope.spawn(move || {
                    let mut mine = Vec::new();
                    loop {
                        let c = next.fetch_add(1, std::sync::atomic::Ordering::Relaxed);
                        if c >= count {
                            return mine;
                        }
                        mine.push((c, work(&mut copy, c)));
                    }
                })
            })
            .collect();
        let mut all = Vec::with_capacity(count);
        for part in parts {
            match part.join() {
                Ok(mine) => all.extend(mine),
                Err(why) => std::panic::resume_unwind(why),
            }
        }
        all
    });
    done.sort_by_key(|(c, _)| *c);
    done.into_iter().map(|(_, t)| t).collect()
}

/// The most threads an equation's values are shared among.
const MOST_THREADS: usize = 8;

/// [lines] on one thread, as it was before 2026-12-02 - kept for the tests to hold the shared-out way against.
#[cfg(test)]
pub(crate) fn lines_one_thread(program: &mut Program, tolerance: &mut Tolerance, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    if program.curves() > MOST_VALUES {
        return Err(format!("an equation is drawn at {MOST_VALUES} values of its stepped ranges at most (this one has {}): a larger step", program.curves()).into_bytes());
    }
    let mut traced: Vec<Vec<Polyline>> = vec![Vec::new(); program.curves()];
    let (mut left, mut top, mut right, mut bottom) = (0.0, 0.0, 0.0, 0.0);
    let mut any = false;
    let mut nowhere: Vec<u8> = Vec::new();
    for c in 0..program.curves() {
        program.begin(c)?;
        let [l, r, b, t] = program.frame();
        // (One value of a stepped range at which the equation holds nowhere is no refusal - a contour above the highest
        //  hill: only when it holds at none of them.)
        if let Err(said) = curve::trace_lines(&mut |x, y| program.residual(x, y), l, b, r, t, &mut traced[c]) {
            if nowhere.is_empty() {
                nowhere = said;
            }
            continue;
        }
        for line in &traced[c] {
            for at in &line.points {
                if !any {
                    (left, right, top, bottom) = (at.x, at.x, at.y, at.y);
                    any = true;
                }
                left = smaller(left, at.x);
                right = larger(right, at.x);
                top = smaller(top, at.y);
                bottom = larger(bottom, at.y);
            }
        }
    }
    if !any {
        return Err(if nowhere.is_empty() { b"the equation left no line".to_vec() } else { nowhere });
    }
    let near = tolerance(right - left, bottom - top);
    let together = || format!("the equation's lines need more than {most_knots} points together: fewer values, a smaller box, or an equation that turns less often").into_bytes();
    for c in 0..program.curves() {
        if traced[c].is_empty() {
            continue;
        }
        program.begin(c)?;
        let made = knots(out);
        if made >= most_knots {
            return Err(together());
        }
        if let Err(why) = curve::fit_traced(&mut |x, y| program.residual(x, y), &traced[c], near, most_knots - made, out) {
            // (The fit's own words name what was left of the ceiling for this value's lines: said as the whole of it.)
            return Err(if why.starts_with(b"the equation's lines need more than") { together() } else { why });
        }
    }
    Ok(())
}

/// What `utf8` draws, its depth in steps - a gradient by depth, since InDesign has none along a stroke: a curve in
/// space's places parted into as many bands as there are `levels` of how far they stand before or behind its own upright
/// axis, level 0 the nearest, each band's runs added to its level, in the text's own units, y up. Every other picture -
/// and a curve in space given one level - is all level 0. No level is taken as one. `most_knots`: the ceiling on the
/// points of the paths added by this call. Why not, in words a person can act on; nothing is added then.
pub fn draw_levels(utf8: &[u8], tolerance: &mut Tolerance, most_knots: usize, levels: &mut Vec<Vec<Path>>) -> Result<(), Vec<u8>> {
    if levels.is_empty() {
        levels.push(Vec::new());
    }
    let mut drawn: Vec<Vec<Path>> = vec![Vec::new(); levels.len()];
    let mut fold = 1;
    let mut mirror = false;
    if grow::is_rules(utf8) {
        let mut grown = Vec::new();
        grow::grow(utf8, most_knots, &mut grown, &mut fold, &mut mirror)?;
        curve::from_polylines(&grown, &mut drawn[0]);
    } else {
        let mut program = Program::new();
        program.compile(utf8)?;
        // fold and mirror: plain lines of the formula, read as its first curve has them.
        program.begin(0)?;
        if program.gives(b"fold") {
            fold = curve::whole_fold(program.value(b"fold"))?;
        }
        if program.gives(b"mirror") {
            let mirrors = program.value(b"mirror");
            mirror = mirrors.is_finite() && mirrors != 0.0;
        }
        if program.equation() {
            lines(&mut program, tolerance, most_knots, &mut drawn[0])?;
        } else if program.deep() {
            deep_curves(&mut program, tolerance, most_knots, &mut drawn)?;
        } else {
            curves(&mut program, tolerance, most_knots, &mut drawn[0])?;
        }
    }
    // Folded and mirrored, every level, before anything is added (nothing is added on a refusal).
    let mut repeated: Vec<Vec<Path>> = vec![Vec::new(); drawn.len()];
    for (level, made) in drawn.iter().zip(&mut repeated) {
        if !level.is_empty() {
            curve::repeat(level, fold, mirror, most_knots, made)?;
        }
    }
    for (level, mut made) in levels.iter_mut().zip(repeated) {
        level.append(&mut made);
    }
    Ok(())
}

/// What `utf8` draws, added to `out` in the text's own units, y up. `back`, when given: a curve in space's runs behind
/// its own upright axis are added there, not to `out` - every other picture adds nothing there. Why not, in words a
/// person can act on; nothing is added then.
pub fn draw(utf8: &[u8], tolerance: &mut Tolerance, most_knots: usize, out: &mut Vec<Path>, back: Option<&mut Vec<Path>>) -> Result<(), Vec<u8>> {
    let mut levels: Vec<Vec<Path>> = vec![Vec::new(); if back.is_some() { 2 } else { 1 }];
    draw_levels(utf8, tolerance, most_knots, &mut levels)?;
    let mut levels = levels.into_iter();
    out.extend(levels.next().unwrap_or_default());
    if let Some(back) = back {
        back.extend(levels.next().unwrap_or_default());
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn drawn(text: &str) -> Result<Vec<Path>, String> {
        let mut out = Vec::new();
        draw(text.as_bytes(), &mut |width, height| 4.0e-5 * larger(width, height), 10_000, &mut out, None).map(|()| out).map_err(|why| String::from_utf8(why).unwrap())
    }

    #[test]
    fn the_three_kinds_and_their_images() {
        let circle = drawn("x = cos(t); y = sin(t)").unwrap();
        assert!(circle.len() == 1 && circle[0].closed);
        assert_eq!(drawn("x = cos(t); y = sin(t); fold = 6; mirror = 1").unwrap().len(), 12);
        let equation = drawn("x^2 + y^2 = 1").unwrap();
        assert!(equation.len() == 1 && equation[0].closed);
        assert_eq!(drawn("start: F+F+F+F; fold = 3").unwrap().len(), 3);
        let (mut front, mut back) = (Vec::new(), Vec::new());
        draw(b"x = cos(t); y = t/6; z = sin(t); t = 0 .. 4pi", &mut |_, _| 0.001, 10_000, &mut front, Some(&mut back)).unwrap();
        assert!(!front.is_empty() && !back.is_empty());
        let mut levels = vec![Vec::new(); 4];
        draw_levels(b"x = cos(t); y = t/6; z = sin(t); t = 0 .. 4pi", &mut |_, _| 0.001, 10_000, &mut levels).unwrap();
        assert!(levels.iter().all(|level| !level.is_empty()));
    }

    #[test]
    fn refusals() {
        assert_eq!(drawn("x = 0t + 1; y = 2").unwrap_err(), "the formula draws a single point (1, 2): nothing to make a path of");
        assert!(drawn("y = sqrt(-1 - x^2)").unwrap_err().starts_with("the formula has no point anywhere in its range"));
        assert_eq!(drawn("x^2 + y^2 = c; c = 1 .. 200 step 1").unwrap_err(), "an equation is drawn at 100 values of its stepped ranges at most (this one has 200): a larger step");
        assert_eq!(drawn("x = cos(t); y = sin(t); fold = 2.5").unwrap_err(), "fold is how many of the picture stand round the middle: a whole number from 1 to 360 (it is 2.5)");
        assert!(drawn("x = cos(t); y = sin(t); z = t; spin = t").unwrap_err().starts_with("spin says how the curve in space is seen"));
        let mut out = Vec::new();
        assert_eq!(
            draw(b"i = 1 .. 50 step 1; r = i", &mut |_, _| 0.01, 100, &mut out, None).unwrap_err(),
            b"the formula's curves need more than 100 points together: fewer curves, or a shorter range"
        );
        assert!(out.is_empty());
    }
}


#[cfg(test)]
mod shared_out {
    use super::*;

    /// The shared-out search and fit against the one-thread way: the same paths, the same words, at ceilings that are
    /// met early, late and not at all - and with paths already in the list the call adds to.
    #[test]
    fn an_equation_s_values_shared_out_answer_as_one_thread() {
        let equations: [&[u8]; 6] = [
            b"sin(x) + sin(y) = c; c = -1.5 .. 1.5 step 0.5; x = -10 .. 10; y = -10 .. 10",
            b"x^2 + y^2 = c; c = 1 .. 4 step 1; x = -3 .. 3",
            b"x^2 + y^2 = c; c = -2 .. 3 step 1; x = -3 .. 3",
            b"(x^2 + y^2)^2 = 2(x^2 - y^2); x = -2 .. 2; y = -1 .. 1",
            b"tan(x) - y = c; c = 0 .. 2 step 1; x = -3 .. 3; y = -3 .. 3",
            b"x^2 + y^2 = r^2; r = 1 .. 3 step 1; c = 0 .. 1 step 1; x = -4 .. 4",
        ];
        let mut asked = 0;
        let mut refused = 0;
        for equation in equations {
            for most in [100_000usize, 2_000, 300, 40, 3] {
                for already in [0usize, 2] {
                    let mut one = Program::new();
                    one.compile(equation).unwrap();
                    assert!(one.equation());
                    let mut shared = one.clone();
                    let start: Vec<Path> = (0..already).map(|_| Path { knots: vec![Default::default(); 5], closed: false }).collect();
                    let (mut out_one, mut out_shared) = (start.clone(), start.clone());
                    let mut tol = |w: f64, h: f64| larger(w, h) * 0.0005;
                    let a = lines_one_thread(&mut one, &mut tol, most, &mut out_one);
                    let mut tol = |w: f64, h: f64| larger(w, h) * 0.0005;
                    let b = lines(&mut shared, &mut tol, most, &mut out_shared);
                    let name = String::from_utf8_lossy(equation);
                    assert_eq!(b, a, "{name} at {most} ({already} already)");
                    if a.is_ok() {
                        assert_eq!(out_shared, out_one, "{name} at {most} ({already} already)");
                    } else {
                        refused += 1;
                    }
                    asked += 1;
                }
            }
        }
        // (armed: some refused at a ceiling, most not)
        assert!(refused > 0 && refused * 2 < asked, "{refused} of {asked} refused");
    }
}
