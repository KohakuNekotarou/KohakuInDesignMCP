//! A picture grown by rules: letters rewritten again and again, and the last row of them walked by a turtle that draws.
//! What pageItem.kesPlot draws when its text has a line `start:`, and some of the named shapes of pageItem.kesShape.
//!
//! The rules are lines parted by ; or a new line:
//!
//! ```text
//! start: F--F--F                the letters it begins with
//! F -> F+F--F+F                 a rule: every F becomes this, `depth` times over (Koch's snowflake)
//! F -> F[+F]F | F[-F]F | FF     ... or one of several, taken by the seed: the same seed, the same picture
//! angle = 60; depth = 4         values - any line that is neither: a name and = and a formula (angle = 360 / 7)
//! ```
//!
//! What the turtle does with the last row, from x, y (0, 0) and facing along x (y is up, as in a formula): F G a step
//! forward, drawn; f g a step forward, not drawn; + - a turn of `angle` degrees to the left, to the right; ! a turn
//! round; +(n) -(n) a turn of n degrees; [ ] remember where it stands and which way it faces, go back there (a branch);
//! < > the step shorter by `ratio`, longer by it. Every other letter does nothing: it is there to be rewritten.
//!
//! The C++ the plug-in had until 2026-11-24 (KIDMCPGrow), moved line for line: the same pictures to the last bit, the
//! same words.

use std::collections::BTreeMap;
use std::f64::consts::PI;

use crate::Program;
use crate::curve::{self, Polyline, Pt, larger};
use crate::functions::percent_g;

/// The most letters a row grows to: rules that go past it are refused in words.
pub const MOST_LETTERS: usize = 2_000_000;

/// What stands in a row beside letters.
const TURTLE: &[u8] = b"+-![]<>";

const LEAVES: &[u8] = b"the rules' picture leaves the numbers: a place of it is not a number, or lies past a thousand million steps from where the turtle set off - a ratio nearer 1, a smaller depth, or a lean nearer 0";

/// Bytes put together into one text.
macro_rules! text {
    ($($piece:expr),+ $(,)?) => {{
        let mut out: Vec<u8> = Vec::new();
        $(out.extend_from_slice(AsRef::<[u8]>::as_ref(&$piece));)+
        out
    }};
}

/// The text with its full-width characters, its arrows and a real minus sign as their plain forms. A character that has
/// no plain form stays as it is: a value's line may hold one the formula reader knows (a Greek pi).
fn plain(utf8: &[u8]) -> Result<Vec<u8>, Vec<u8>> {
    let mut out = Vec::with_capacity(utf8.len());
    let mut i = 0;
    while i < utf8.len() {
        let lead = utf8[i];
        let count = if lead < 0x80 {
            1
        } else if lead & 0xE0 == 0xC0 {
            2
        } else if lead & 0xF0 == 0xE0 {
            3
        } else if lead & 0xF8 == 0xF0 {
            4
        } else {
            0
        };
        if count == 0 || i + count > utf8.len() {
            return Err(b"the rules hold bytes that are no character (they are read as UTF-8)".to_vec());
        }
        let mut code: u32 = if count == 1 { u32::from(lead) } else { u32::from(lead) & (0xFF >> (count + 1)) };
        for k in 1..count {
            code = (code << 6) | (u32::from(utf8[i + k]) & 0x3F);
        }
        if (0xFF01..=0xFF5E).contains(&code) {
            code -= 0xFEE0;
        } else if code == 0x3000 || code == 0x00A0 {
            code = u32::from(b' ');
        } else if code == 0x2212 {
            code = u32::from(b'-');
        }
        if code == 0x2192 || code == 0x21D2 {
            out.extend_from_slice(b"->");
        } else if code < 0x80 {
            out.push(code as u8);
        } else {
            out.extend_from_slice(&utf8[i..i + count]);
        }
        i += count;
    }
    Ok(out)
}

fn trimmed(s: &[u8]) -> &[u8] {
    let blank = |byte: &u8| *byte == b' ' || *byte == b'\t';
    let from = s.iter().position(|byte| !blank(byte)).unwrap_or(s.len());
    let to = s.iter().rposition(|byte| !blank(byte)).map_or(from, |last| last + 1);
    &s[from..to]
}

/// The plain text's lines (parted by ; or a new line), none empty.
fn lines_of(plain: &[u8]) -> Vec<&[u8]> {
    plain.split(|&byte| byte == b';' || byte == b'\n' || byte == b'\r').map(trimmed).filter(|line| !line.is_empty()).collect()
}

/// Whether a line is `start: ...` - and then what follows the colon.
fn start_of(line: &[u8]) -> Option<&[u8]> {
    const WORD: &[u8] = b"start";
    if line.len() <= WORD.len() || !line[..WORD.len()].eq_ignore_ascii_case(WORD) {
        return None;
    }
    let mut at = WORD.len();
    while at < line.len() && (line[at] == b' ' || line[at] == b'\t') {
        at += 1;
    }
    if at >= line.len() || line[at] != b':' {
        return None;
    }
    Some(&line[at + 1..])
}

/// The degrees a turn's ( ) holds, as `row` wrote them: digits with one point at most, a sign before them. None when it
/// is no such number, or past every number.
fn degrees(s: &[u8]) -> Option<f64> {
    let signed = matches!(s.first(), Some(b'+' | b'-'));
    let negative = signed && s[0] == b'-';
    let (mut digits, mut divide) = (0.0f64, 1.0f64);
    let (mut any, mut point) = (false, false);
    for &byte in &s[usize::from(signed)..] {
        if byte.is_ascii_digit() {
            digits = digits * 10.0 + f64::from(byte - b'0');
            if point {
                divide *= 10.0;
            }
            any = true;
        } else if byte == b'.' && !point {
            point = true;
        } else {
            return None; // a letter among them: e (1e3) is a letter the rules rewrite
        }
    }
    let out = if negative { -digits } else { digits } / divide;
    (any && out.is_finite()).then_some(out)
}

/// A row of letters as written, its spaces gone. Why not, when it holds what is neither a letter nor the turtle's.
///
/// A turn of a number of degrees: + or - followed by ( ) with a number in it is one piece, +(30) - its digits are no
/// letters, so no rule rewrites them, and the turtle reads them.
fn row(written: &[u8]) -> Result<Vec<u8>, Vec<u8>> {
    let mut out: Vec<u8> = Vec::new();
    let mut i = 0;
    while i < written.len() {
        let c = written[i];
        i += 1;
        if c == b' ' || c == b'\t' {
            continue;
        }
        if c == b'(' {
            if !matches!(out.last(), Some(b'+' | b'-')) {
                return Err(b"'(' stands after no turn: a turn of a number of degrees is +(n) or -(n) - +(30) turns 30 to the left".to_vec());
            }
            let Some(close) = written[i..].iter().position(|&byte| byte == b')').map(|found| i + found) else {
                return Err(b"a turn's ( has no ): +(30) turns 30 degrees to the left, -(30) to the right".to_vec());
            };
            let number: Vec<u8> = written[i..close].iter().copied().filter(|&byte| byte != b' ' && byte != b'\t').collect();
            if degrees(&number).is_none() {
                let shown: &[u8] = if number.is_ascii() { &number } else { b"what stands there" };
                return Err(text!(b"'", shown, b"' in a turn's ( ) is no number of degrees: digits and a point, a sign before them to turn the other way (+(22.5), -(90), +(-45))"));
            }
            out.push(b'(');
            out.extend_from_slice(&number);
            out.push(b')');
            i = close + 1;
            continue;
        }
        if c == b')' {
            return Err(b"')' closes no turn's (: a turn of a number of degrees is +(n) or -(n)".to_vec());
        }
        // (A byte of 0 passes, as it did in the C++ - which looked the byte up in a C string, where the 0 that ends it is
        //  found too. It is no letter and nothing of the turtle's: it is carried and does nothing.)
        if !c.is_ascii_alphabetic() && !TURTLE.contains(&c) && c != 0 {
            let shown: &[u8] = if c < 0x80 { std::slice::from_ref(&c) } else { b"a character outside the alphabet" };
            return Err(text!(
                b"'",
                shown,
                b"' is no letter of the rules: they are made of letters, + and - (a turn; +(n) and -(n) one of n degrees), ! (a turn round), [ and ] (a branch), < and > (a shorter or longer step)"
            ));
        }
        out.push(c);
    }
    Ok(out)
}

fn number(v: f64) -> String {
    percent_g(v, 10)
}

/// Numbers that follow from a seed, the same every time.
struct Dice {
    state: u64,
}

impl Dice {
    fn new(seed: f64) -> Self {
        let mut state = seed.to_bits().wrapping_mul(0x9E37_79B9_7F4A_7C15).wrapping_add(0x632B_E59B_D9B4_E019);
        if state == 0 {
            state = 0x2545_F491_4F6C_DD1D;
        }
        let mut dice = Dice { state };
        for _ in 0..8 {
            dice.next();
        }
        dice
    }

    fn next(&mut self) -> u32 {
        self.state ^= self.state >> 12;
        self.state ^= self.state << 25;
        self.state ^= self.state >> 27;
        (self.state.wrapping_mul(0x2545_F491_4F6C_DD1D) >> 32) as u32
    }
}

/// Whether a place is one a path can have: a number, within a thousand million of where the turtle set off.
fn within(place: Pt, from: Pt) -> bool {
    place.x.is_finite() && place.y.is_finite() && (place.x - from.x).abs() <= 1.0e9 && (place.y - from.y).abs() <= 1.0e9
}

#[derive(Clone, Copy)]
struct Turtle {
    at: Pt,
    /// Radians, counterclockwise from x.
    heading: f64,
    step: f64,
    /// The line it is drawing; None when the next step begins one.
    line: Option<usize>,
}

/// Whether `utf8` is rules and no formula: one of its lines is `start: ...`.
pub fn is_rules(utf8: &[u8]) -> bool {
    plain(utf8).is_ok_and(|plain| lines_of(&plain).into_iter().any(|line| start_of(line).is_some()))
}

/// The picture `utf8` grows, added to `out` in steps of 1 (y up), and - through `fold` and `mirror` - the fold and
/// mirror its values give (1 and false when they give none, or when it fails before it has read them). `most_points`:
/// the ceiling on the points of the lines added by this call. Why not, in words a person can act on; nothing is added
/// then.
pub fn grow(utf8: &[u8], most_points: usize, out: &mut Vec<Polyline>, fold: &mut i32, mirror: &mut bool) -> Result<(), Vec<u8>> {
    *fold = 1;
    *mirror = false;
    let plain = plain(utf8)?;

    // The lines: the start, the rules, and the values (everything else).
    let mut letters: Option<Vec<u8>> = None;
    let mut values: Vec<u8> = Vec::new();
    let mut rules: BTreeMap<u8, Vec<Vec<u8>>> = BTreeMap::new();
    for line in lines_of(&plain) {
        let start = start_of(line);
        // (A start's row may hold - and > side by side - a turn, then a longer step: that is no rule's arrow.)
        let arrow = if start.is_some() { None } else { line.windows(2).position(|pair| pair == b"->") };
        if let Some(arrow) = arrow {
            let letter = trimmed(&line[..arrow]);
            if letter.len() != 1 || !letter[0].is_ascii_alphabetic() {
                return Err(text!(b"a rule rewrites one letter (F -> F+F--F+F): this one rewrites '", letter, b"'"));
            }
            if rules.contains_key(&letter[0]) {
                return Err(text!(letter, b" is rewritten twice: one line to a letter, its rewritings parted by | (", letter, b" -> F+F | F-F)"));
            }
            let mut ways = Vec::new();
            for way in line[arrow + 2..].split(|&byte| byte == b'|') {
                ways.push(row(way)?);
            }
            rules.insert(letter[0], ways);
        } else if let Some(rest) = start {
            if letters.is_some() {
                return Err(b"the rules have two lines of start: - one row of letters to begin with".to_vec());
            }
            letters = Some(row(rest)?);
        } else {
            values.extend_from_slice(line);
            values.push(b'\n');
        }
    }
    let Some(mut letters) = letters else {
        return Err(b"rules begin from a line start: and the letters to begin with (start: F--F--F) - this text has none".to_vec());
    };

    // The values.
    let (mut angle, mut depth, mut ratio, mut seed, mut heading, mut lean, mut folds, mut mirrors) = (90.0, 3.0, 2.0, 1.0, 0.0, 0.0, 1.0, 0.0);
    let (mut start_x, mut start_y) = (0.0, 0.0); // x and y: where the turtle sets off
    if !values.is_empty() {
        let mut program = Program::new();
        if let Err(mut why) = program.compile_values(&values, &[]) {
            why.extend_from_slice(b"  (In rules a letter is rewritten with ->, as in F -> F+F--F+F; every other line gives a value, as in angle = 60.)");
            return Err(why);
        }
        program.work();
        let take = |name: &[u8], value: &mut f64| {
            if program.gives(name) {
                *value = program.value(name);
            }
        };
        take(b"angle", &mut angle);
        take(b"depth", &mut depth);
        take(b"ratio", &mut ratio);
        take(b"seed", &mut seed);
        take(b"heading", &mut heading);
        take(b"lean", &mut lean);
        take(b"fold", &mut folds);
        take(b"mirror", &mut mirrors);
        take(b"x", &mut start_x);
        take(b"y", &mut start_y);
        // A value of another name is the rules' own, for another line to work with; one that nothing reads is a slip.
        const READ: [&[u8]; 10] = [b"angle", b"depth", b"ratio", b"seed", b"heading", b"lean", b"x", b"y", b"fold", b"mirror"];
        for name in program.names() {
            if !program.uses(name) && !READ.contains(&name) {
                return Err(text!(
                    b"the rules give a value called ",
                    name,
                    b" that nothing reads: the turtle reads angle, depth, ratio, seed, heading, lean, x, y, fold and mirror, and a value of another name is one that another line works with (n = 5; angle = 360/n)"
                ));
            }
        }
    }
    if !start_x.is_finite() || !start_y.is_finite() {
        let (name, value) = if start_x.is_finite() { ("y", start_y) } else { ("x", start_x) };
        return Err(format!(
            "{name} is where the turtle sets off, in steps from the picture's 0, 0 (which a scale puts on the middle of the item's box): a number (it is {})",
            number(value)
        )
        .into_bytes());
    }
    if start_x.abs() > 1.0e9 || start_y.abs() > 1.0e9 {
        return Err(format!("where the turtle sets off (x {}, y {}) lies past a thousand million steps from the picture's 0, 0 - nearer", number(start_x), number(start_y)).into_bytes());
    }
    let start = Pt::new(start_x, start_y);
    if !angle.is_finite() {
        return Err(format!("angle is how many degrees + and - turn: a number (it is {})", number(angle)).into_bytes());
    }
    if !(0.0..=100.0).contains(&depth) || depth != depth.floor() {
        return Err(format!("depth is how many times the letters are rewritten: a whole number from 0 to 100 (it is {})", number(depth)).into_bytes());
    }
    if !(ratio > 0.0) || !ratio.is_finite() {
        return Err(format!("ratio is how many times shorter < makes a step, and > longer: a number above 0 (it is {})", number(ratio)).into_bytes());
    }
    if !heading.is_finite() {
        return Err(format!("heading is the way the turtle faces to begin with, in degrees from x round to the left (90 is up): a number (it is {})", number(heading)).into_bytes());
    }
    if !lean.is_finite() {
        return Err(format!(
            "lean is how far to the side the picture's highest place bends, in heights of the picture (0.2 a fifth of its height to the right): a number (it is {})",
            number(lean)
        )
        .into_bytes());
    }
    if !seed.is_finite() {
        return Err(format!("seed is a number (it is {})", number(seed)).into_bytes());
    }
    *fold = curve::whole_fold(folds)?;
    *mirror = mirrors.is_finite() && mirrors != 0.0;

    // The letters, rewritten `depth` times.
    let mut dice = Dice::new(seed);
    for turn in 1..=(depth as i32) {
        let mut next: Vec<u8> = Vec::with_capacity(letters.len().saturating_mul(2).min(MOST_LETTERS + 64));
        for &letter in &letters {
            match rules.get(&letter) {
                None => next.push(letter),
                Some(ways) => next.extend_from_slice(&ways[if ways.len() > 1 { dice.next() as usize % ways.len() } else { 0 }]),
            }
            if next.len() > MOST_LETTERS {
                return Err(format!("the rules grow past {MOST_LETTERS} letters at depth {turn}: a smaller depth, or rules that grow less").into_bytes());
            }
        }
        letters = next;
    }

    // The turtle. A branch is a line of its own; the line the turtle left to draw it goes on when it comes back.
    let mut drawn: Vec<Polyline> = Vec::new();
    let mut remembered: Vec<Turtle> = Vec::new();
    let mut turtle = Turtle { at: start, heading: heading * PI / 180.0, step: 1.0, line: None };
    let mut points: usize = 0;
    let turn = angle * PI / 180.0;
    let mut i = 0;
    while i < letters.len() {
        let c = letters[i];
        match c {
            b'F' | b'G' | b'f' | b'g' => {
                let to = Pt::new(turtle.at.x + turtle.step * turtle.heading.cos(), turtle.at.y + turtle.step * turtle.heading.sin());
                if !within(to, start) {
                    return Err(LEAVES.to_vec());
                }
                if c == b'f' || c == b'g' {
                    turtle.at = to;
                    turtle.line = None;
                } else {
                    let index = match turtle.line {
                        Some(index) => index,
                        None => {
                            drawn.push(Polyline { points: vec![turtle.at], closed: false });
                            turtle.line = Some(drawn.len() - 1);
                            points += 1;
                            drawn.len() - 1
                        }
                    };
                    let line = &mut drawn[index].points;
                    let mut straight_on = false;
                    if line.len() >= 2 && lean == 0.0 {
                        // (a picture that leans keeps every step: a straight stem bends)
                        // A step straight on from the last is the same piece, longer.
                        let (a, b) = (line[line.len() - 2], line[line.len() - 1]);
                        let (ux, uy, vx, vy) = (b.x - a.x, b.y - a.y, to.x - b.x, to.y - b.y);
                        let lengths = ux.hypot(uy) * vx.hypot(vy);
                        straight_on = (ux * vy - uy * vx).abs() <= 1.0e-12 * lengths && (ux * vx + uy * vy) > 0.0;
                    }
                    if straight_on {
                        let last = line.len() - 1;
                        line[last] = to;
                    } else {
                        line.push(to);
                        points += 1;
                        if points > most_points {
                            return Err(format!("the picture needs more than {most_points} points: a smaller depth, or rules that grow less").into_bytes());
                        }
                    }
                    turtle.at = to;
                }
            }
            b'+' | b'-' => {
                // +(n) and -(n): n degrees - `row` checked that a number of degrees and its ) stand there.
                let mut by = turn;
                if letters.get(i + 1) == Some(&b'(') {
                    let close = letters[i + 2..].iter().position(|&byte| byte == b')').map(|found| i + 2 + found);
                    let Some((close, turned)) = close.and_then(|close| degrees(&letters[i + 2..close]).map(|turned| (close, turned))) else {
                        return Err(b"a turn's ( ) holds no number of degrees".to_vec()); // (not met: `row` refuses it first)
                    };
                    by = turned * PI / 180.0;
                    i = close;
                }
                turtle.heading += if c == b'+' { by } else { -by };
            }
            b'!' => turtle.heading += PI,
            b'<' => turtle.step /= ratio,
            b'>' => turtle.step *= ratio,
            b'[' => {
                remembered.push(turtle);
                turtle.line = None;
            }
            b']' => {
                let Some(back) = remembered.pop() else {
                    return Err(b"a ] stands in the letters with no [ before it: [ remembers a place, ] goes back to it".to_vec());
                };
                turtle = back;
            }
            _ => {}
        }
        i += 1;
    }

    // The lean: every place above where the turtle set off goes sideways by the square of its height - the highest by
    // `lean` heights.
    if lean != 0.0 {
        let mut height = 0.0; // above where the turtle set off - its foot - not above the picture's 0, 0
        for line in &drawn {
            for place in &line.points {
                height = larger(height, place.y - start.y);
            }
        }
        if height > 0.0 {
            for line in &mut drawn {
                for place in &mut line.points {
                    let above = place.y - start.y;
                    if above > 0.0 {
                        place.x += lean * above * above / height;
                    }
                    if !within(*place, start) {
                        return Err(LEAVES.to_vec());
                    }
                }
            }
        }
    }

    // A line that ends where it began is closed.
    let mut reach = 1.0;
    for line in &drawn {
        for place in &line.points {
            reach = larger(reach, larger(place.x.abs(), place.y.abs()));
        }
    }
    let mut added = 0;
    for line in &mut drawn {
        let count = line.points.len();
        if count >= 4 && (line.points[0].x - line.points[count - 1].x).hypot(line.points[0].y - line.points[count - 1].y) <= 1.0e-9 * reach {
            line.points.pop();
            line.closed = true;
        }
        if line.points.len() >= 2 {
            added += 1;
        }
    }
    if added == 0 {
        return Err(b"the rules draw nothing: F and G draw a step forward (start: F+F+F+F draws a square)".to_vec());
    }
    out.extend(drawn.into_iter().filter(|line| line.points.len() >= 2));
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn grown(rules: &str) -> Result<(Vec<Polyline>, i32, bool), String> {
        let (mut out, mut fold, mut mirror) = (Vec::new(), 0, true);
        match grow(rules.as_bytes(), 100_000, &mut out, &mut fold, &mut mirror) {
            Ok(()) => Ok((out, fold, mirror)),
            Err(why) => Err(String::from_utf8(why).unwrap()),
        }
    }

    #[test]
    fn a_square_a_snowflake_and_a_branch() {
        let (lines, fold, mirror) = grown("start: F+F+F+F").unwrap();
        assert_eq!((lines.len(), lines[0].closed, lines[0].points.len(), fold, mirror), (1, true, 4, 1, false));
        let (lines, fold, mirror) = grown("start: F--F--F; F -> F+F--F+F; angle = 60; depth = 2; fold = 3; mirror = 1").unwrap();
        assert_eq!((lines.len(), lines[0].closed, lines[0].points.len(), fold, mirror), (1, true, 48, 3, true));
        let (lines, ..) = grown("start： Ｆ[+F]F；depth ＝ 0").unwrap();
        assert_eq!((lines.len(), lines[0].points.len(), lines[1].points.len()), (2, 2, 2));
        let (lines, ..) = grown("start: F+(45)F-(22.5)F; depth = 0").unwrap();
        assert_eq!(lines[0].points.len(), 4);
        assert!(is_rules(b"x = 1; START : F") && !is_rules(b"x = cos(t); y = sin(t)") && !is_rules(b"start"));
    }

    #[test]
    fn refusals() {
        assert_eq!(grown("F -> FF").unwrap_err(), "rules begin from a line start: and the letters to begin with (start: F--F--F) - this text has none");
        assert_eq!(grown("start: F; FF -> F").unwrap_err(), "a rule rewrites one letter (F -> F+F--F+F): this one rewrites 'FF'");
        assert_eq!(grown("start: F; F -> F; F -> G").unwrap_err(), "F is rewritten twice: one line to a letter, its rewritings parted by | (F -> F+F | F-F)");
        assert!(grown("start: F1").unwrap_err().starts_with("'1' is no letter of the rules"));
        assert!(grown("start: F+(1e3)").unwrap_err().starts_with("'1e3' in a turn's ( ) is no number of degrees"));
        assert_eq!(grown("start: F; depth = 2.5").unwrap_err(), "depth is how many times the letters are rewritten: a whole number from 0 to 100 (it is 2.5)");
        assert!(grown("start: F; angel = 60").unwrap_err().starts_with("the rules give a value called angel that nothing reads"));
        assert_eq!(grown("start: F; F -> FF; depth = 30").unwrap_err(), "the rules grow past 2000000 letters at depth 21: a smaller depth, or rules that grow less");
        assert_eq!(grown("start: A").unwrap_err(), "the rules draw nothing: F and G draw a step forward (start: F+F+F+F draws a square)");
        assert_eq!(grown("start: F]").unwrap_err(), "a ] stands in the letters with no [ before it: [ remembers a place, ] goes back to it");
        assert!(grown("start: F; angle = ").unwrap_err().ends_with("(In rules a letter is rewritten with ->, as in F -> F+F--F+F; every other line gives a value, as in angle = 60.)"));
        let (mut out, mut fold, mut mirror) = (Vec::new(), 0, true);
        assert_eq!(grow(b"start: F\xff", 10, &mut out, &mut fold, &mut mirror).unwrap_err(), b"the rules hold bytes that are no character (they are read as UTF-8)");
        assert_eq!((fold, mirror), (1, false));
    }
}
