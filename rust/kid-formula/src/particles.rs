//! Things that fall: where each of a set of things is, and how far it has turned, a number of seconds after they were
//! let go - what app.kesFall places page items by.
//!
//! Worked out from 0 seconds every time, in steps of a 120th of a second: nothing is kept between two calls, the same
//! time gives the same places to the last bit, and a script may go to any time.
//!
//! Each thing is a ball as wide as the shorter side of its box. It falls (gravity), is pushed sideways (wind), turns
//! (spin); it stops at the floor and the two walls, bouncing by its `rebound`, and rolls where it runs along the floor;
//! and - with `pile` - the things push each other apart, so they heap up.
//!
//! The rules are lines of `name = formula`, worked out for each thing from i (its number, from 1), n (how many), u (0 at
//! the first, 1 at the last), x, y, w, h (where it stood and how large it is): start, vx, vy, spin, gravity, wind,
//! rebound, friction - and, read for the first thing and the same for all: ground, left, right, walls, pile.
//! y is up here, as in a formula: a caller with a page's coordinates turns them.
//!
//! The C++ the plug-in had until 2026-11-24 (KIDMCPParticles), moved line for line - the things of a step put in order
//! as that C++'s sort put them (`order`), since which of two things at one place sideways comes first decides where
//! they fall.

use std::f64::consts::PI;

use crate::Program;
use crate::curve::{larger, smaller};
use crate::functions::percent_g;
use crate::order::sort_as_cpp;

/// The most things one call works out, and the latest time. Past either it is refused in words.
pub const MOST_BODIES: usize = 2000;
pub const LONGEST: f64 = 60.0;

/// Seconds.
const STEP: f64 = 1.0 / 120.0;
/// How many times a step's touchings are put right.
const PASSES: i32 = 6;

/// A thing as it stood: its middle, and its size.
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Body {
    pub x: f64,
    pub y: f64,
    pub w: f64,
    pub h: f64,
    /// It has a floor of its own - the bottom of the frame its line stands in -
    pub has_ground: bool,
    /// ... at this height, whatever the room's and the rules' is.
    pub ground: f64,
}

/// A thing at a time: its middle, and how far it has turned - degrees to the left (counterclockwise where y is up).
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Pose {
    pub x: f64,
    pub y: f64,
    pub angle: f64,
}

/// The room when the rules do not say: the floor's height, and the two walls.
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Room {
    pub floor: f64,
    pub left: f64,
    pub right: f64,
    /// The things are kept to their place sideways: they go up and down only - the letters of a text. vx, wind and the
    /// walls are then nothing; two things that overlap are parted upward and downward, so one comes to rest in the
    /// hollow beside another; and a thing that lies still stops turning.
    pub keep_x: bool,
}

#[derive(Clone, Copy)]
struct Thing {
    x: f64,
    y: f64,
    vx: f64,
    vy: f64,
    angle: f64,
    spin: f64,
    radius: f64,
    start: f64,
    gravity: f64,
    wind: f64,
    bounce: f64,
    friction: f64,
    /// The floor under it: the room's, or its own.
    floor: f64,
    /// Let go by the end of the step being worked out.
    moving: bool,
    on_floor: bool,
    /// Another thing pushed it apart in the step being worked out.
    touching: bool,
}

impl Default for Thing {
    fn default() -> Self {
        Thing {
            x: 0.0,
            y: 0.0,
            vx: 0.0,
            vy: 0.0,
            angle: 0.0,
            spin: 0.0,
            radius: 0.0,
            start: 0.0,
            gravity: 980.0,
            wind: 0.0,
            bounce: 0.3,
            friction: 0.5,
            floor: 0.0,
            moving: false,
            on_floor: false,
            touching: false,
        }
    }
}

fn number(v: f64) -> String {
    percent_g(v, 10)
}

fn blank(rules: &[u8]) -> bool {
    rules.iter().all(|&byte| matches!(byte, b' ' | b'\t' | b'\r' | b'\n' | b';'))
}

/// A rule's value when the rules give it: why not, when it is no number.
fn rule(program: &Program, name: &str, what: &str, value: &mut f64) -> Result<(), Vec<u8>> {
    if !program.gives(name.as_bytes()) {
        return Ok(());
    }
    let given = program.value(name.as_bytes());
    if !given.is_finite() {
        return Err(format!("{name} is {what}: a number (it is {})", number(given)).into_bytes());
    }
    *value = given;
    Ok(())
}

/// Two things that overlap, pushed apart along the line between their middles - half the way each - and what speed they
/// had toward each other shared out; where one slides past the other, both are set turning.
fn part(a: &mut Thing, b: &mut Thing, rest: f64) {
    let (dx, dy, reach) = (b.x - a.x, b.y - a.y, a.radius + b.radius);
    let apart = dx.hypot(dy);
    if apart >= reach {
        return;
    }
    let (nx, ny) = (if apart > 1.0e-12 { dx / apart } else { 0.0 }, if apart > 1.0e-12 { dy / apart } else { 1.0 });
    let over = (reach - apart) * 0.5;
    a.x -= nx * over;
    a.y -= ny * over;
    b.x += nx * over;
    b.y += ny * over;
    let closing = (b.vx - a.vx) * nx + (b.vy - a.vy) * ny;
    if closing < 0.0 {
        let keeps = if -closing > rest { smaller(a.bounce, b.bounce) } else { 0.0 };
        let push = -(1.0 + keeps) * closing * 0.5;
        a.vx -= push * nx;
        a.vy -= push * ny;
        b.vx += push * nx;
        b.vy += push * ny;
    }
    a.touching = true;
    b.touching = true;
    let sliding = (b.vx - a.vx) * -ny + (b.vy - a.vy) * nx;
    let grip = smaller(a.friction, b.friction) * 0.05 / f64::from(PASSES) * 180.0 / PI;
    a.spin += sliding / a.radius * grip;
    b.spin += sliding / b.radius * grip;
}

/// The same for things kept to their place sideways: parted upward and downward, as far as lets the two balls touch at
/// the distance sideways they have - one rests in the hollow beside another.
fn part_upright(a: &mut Thing, b: &mut Thing, rest: f64) {
    let (dx, dy, reach) = (b.x - a.x, b.y - a.y, a.radius + b.radius);
    if dx.abs() >= reach {
        return;
    }
    let room = (reach * reach - dx * dx).sqrt();
    if dy.abs() >= room {
        return;
    }
    let up = if dy >= 0.0 { 1.0 } else { -1.0 }; // which way b is from a
    let over = (room - dy.abs()) * 0.5;
    a.y -= up * over;
    b.y += up * over;
    let closing = (b.vy - a.vy) * up;
    if closing < 0.0 {
        let keeps = if -closing > rest { smaller(a.bounce, b.bounce) } else { 0.0 };
        let push = -(1.0 + keeps) * closing * 0.5;
        a.vy -= push * up;
        b.vy += push * up;
    }
    a.touching = true;
    b.touching = true;
}

/// Two different things of a list, both to be changed.
fn two_of(things: &mut [Thing], first: usize, second: usize) -> (&mut Thing, &mut Thing) {
    if first < second {
        let (low, high) = things.split_at_mut(second);
        (&mut low[first], &mut high[0])
    } else {
        let (low, high) = things.split_at_mut(first);
        (&mut high[0], &mut low[second])
    }
}

/// Where every one of `bodies` is `time` seconds after 0 (as many, in the same order) - or why not, in words a person
/// can act on.
pub fn at(bodies: &[Body], rules: &[u8], room: &Room, time: f64) -> Result<Vec<Pose>, Vec<u8>> {
    if !(time >= 0.0) {
        return Err(format!("time is how many seconds after the things were let go: a number from 0 (it is {})", number(time)).into_bytes());
    }
    if time > LONGEST {
        return Err(format!("time goes to {} seconds and no further (it is {})", number(LONGEST), number(time)).into_bytes());
    }
    if bodies.len() > MOST_BODIES {
        return Err(format!("there are {} things to let fall, and {MOST_BODIES} is the most", bodies.len()).into_bytes());
    }
    let count = bodies.len();
    if count == 0 {
        return Ok(Vec::new());
    }

    // The rules, worked out for each thing.
    let mut program = Program::new();
    let ruled = !blank(rules);
    if ruled {
        const GIVEN: [&[u8]; 7] = [b"i", b"n", b"u", b"x", b"y", b"w", b"h"];
        if let Err(mut why) = program.compile_values(rules, &GIVEN) {
            const NAME: &[u8] = b"is a function's name";
            if why.windows(NAME.len()).any(|found| found == NAME) {
                why.extend_from_slice(b"  (Of these rules, rebound is how much of its speed a bounce keeps, and ground the height of the floor.)");
            }
            return Err(why);
        }
    }
    let (mut floor, mut left, mut right, mut walls, mut pile) = (room.floor, room.left, room.right, 1.0, 1.0);
    let mut things = vec![Thing::default(); count];
    let mut widest = 0.0;
    for k in 0..count {
        let thing = &mut things[k];
        thing.x = bodies[k].x;
        thing.y = bodies[k].y;
        thing.radius = larger(1.0e-6, smaller(bodies[k].w.abs(), bodies[k].h.abs()) * 0.5);
        if !thing.x.is_finite() || !thing.y.is_finite() || !thing.radius.is_finite() {
            return Err(format!("thing {} has no place or no size that is a number", k + 1).into_bytes());
        }
        widest = larger(widest, thing.radius);
        if !ruled {
            continue;
        }
        program.give(0, (k + 1) as f64);
        program.give(1, count as f64);
        program.give(2, if count > 1 { k as f64 / (count - 1) as f64 } else { 0.0 });
        program.give(3, bodies[k].x);
        program.give(4, bodies[k].y);
        program.give(5, bodies[k].w);
        program.give(6, bodies[k].h);
        program.work();
        rule(&program, "start", "the second a thing is let go", &mut thing.start)?;
        rule(&program, "vx", "the speed a thing sets off with, sideways", &mut thing.vx)?;
        rule(&program, "vy", "the speed a thing sets off with, upward", &mut thing.vy)?;
        rule(&program, "spin", "how many degrees a second a thing turns", &mut thing.spin)?;
        rule(&program, "gravity", "how fast a thing gains speed downward", &mut thing.gravity)?;
        rule(&program, "wind", "how fast a thing gains speed sideways", &mut thing.wind)?;
        rule(&program, "rebound", "how much of its speed a bounce keeps", &mut thing.bounce)?;
        rule(&program, "friction", "how soon a thing stops running along the floor", &mut thing.friction)?;
        if thing.bounce < 0.0 || thing.bounce > 1.0 {
            return Err(format!("rebound is how much of its speed a bounce keeps: from 0 (none) to 1 (all of it) - it is {}", number(thing.bounce)).into_bytes());
        }
        if thing.friction < 0.0 {
            return Err(format!("friction is how soon a thing stops running along the floor: 0 or more (it is {})", number(thing.friction)).into_bytes());
        }
        if k == 0 {
            rule(&program, "ground", "the height of the floor", &mut floor)?;
            rule(&program, "left", "where the left wall stands", &mut left)?;
            rule(&program, "right", "where the right wall stands", &mut right)?;
            rule(&program, "walls", "1 for walls, 0 for none", &mut walls)?;
            rule(&program, "pile", "1 for things that heap up, 0 for things that pass through each other", &mut pile)?;
        }
    }
    if !floor.is_finite() || !left.is_finite() || !right.is_finite() {
        return Err(format!("the floor and the walls stand at numbers (ground {}, left {}, right {})", number(floor), number(left), number(right)).into_bytes());
    }
    if left > right {
        std::mem::swap(&mut left, &mut right);
    }
    let keep_x = room.keep_x;
    for k in 0..count {
        things[k].floor = if bodies[k].has_ground { bodies[k].ground } else { floor };
        if !things[k].floor.is_finite() {
            return Err(format!("thing {} has a floor of its own that is no number", k + 1).into_bytes());
        }
        if keep_x {
            things[k].vx = 0.0;
            things[k].wind = 0.0;
        }
    }

    // The steps. A thing let go in the middle of a step moves for what is left of it: when it starts makes no jump.
    let mut order: Vec<usize> = Vec::with_capacity(count);
    let mut touchable: Vec<(usize, usize)> = Vec::new(); // the step's pairs that may touch, in the order the passes part them
    let mut now = 0.0;
    while now < time {
        let step = smaller(STEP, time - now);
        let end = now + step;
        order.clear();
        for (k, thing) in things.iter_mut().enumerate() {
            thing.on_floor = false;
            thing.touching = false;
            let began = larger(now, thing.start);
            thing.moving = began < end;
            if !thing.moving {
                continue;
            }
            let dt = end - began;
            thing.x += thing.vx * dt + 0.5 * thing.wind * dt * dt;
            thing.y += thing.vy * dt - 0.5 * thing.gravity * dt * dt;
            thing.vx += thing.wind * dt;
            thing.vy -= thing.gravity * dt;
            thing.angle += thing.spin * dt;
            order.push(k);
        }
        if pile != 0.0 && order.len() > 1 {
            sort_as_cpp(&mut order, &mut |a: &usize, b: &usize| things[*a].x < things[*b].x);
        }
        // The pairs that may touch in this step, found once: near sideways by the sorted order, and near up and down. A
        // pass moves a thing less than its width, so two things farther apart than that at the step's start do not touch
        // before its end - the passes part these pairs only.
        touchable.clear();
        if pile != 0.0 {
            for a in 0..order.len() {
                let one = &things[order[a]];
                let reach = one.radius + widest + 2.0 * widest;
                for b in a + 1..order.len() {
                    let other = &things[order[b]];
                    if other.x - one.x > reach {
                        break;
                    }
                    if (other.y - one.y).abs() <= reach {
                        touchable.push((order[a], order[b]));
                    }
                }
            }
        }
        for _ in 0..PASSES {
            for &(first, second) in &touchable {
                // (The two things themselves, not copies of them: this runs for every pair of every pass of every step.)
                let (one, other) = two_of(&mut things, first, second);
                let rest = 3.0 * larger(one.gravity, other.gravity) * STEP;
                if keep_x {
                    part_upright(one, other, rest);
                } else {
                    part(one, other, rest);
                }
            }
            for &k in &order {
                let thing = &mut things[k];
                if thing.y - thing.radius < thing.floor {
                    thing.y = thing.floor + thing.radius;
                    if thing.vy < 0.0 {
                        thing.vy = if -thing.vy > 3.0 * thing.gravity.abs() * STEP { -thing.vy * thing.bounce } else { 0.0 };
                    }
                    thing.on_floor = true;
                }
                if walls != 0.0 && !keep_x {
                    if thing.x - thing.radius < left {
                        thing.x = left + thing.radius;
                        if thing.vx < 0.0 {
                            thing.vx = -thing.vx * thing.bounce;
                        }
                    }
                    if thing.x + thing.radius > right {
                        thing.x = right - thing.radius;
                        if thing.vx > 0.0 {
                            thing.vx = -thing.vx * thing.bounce;
                        }
                    }
                }
            }
        }
        // Along the floor a thing rolls - it turns as fast as it runs - and slows.
        for &k in &order {
            let thing = &mut things[k];
            if keep_x {
                // (Kept sideways it cannot roll: where it lies on the floor or against another it stops turning.)
                if thing.on_floor || thing.touching {
                    thing.spin *= larger(0.0, 1.0 - thing.friction * 6.0 * step);
                }
                continue;
            }
            if !thing.on_floor {
                continue;
            }
            let rolling = -(thing.vx / thing.radius) * 180.0 / PI;
            thing.spin += (rolling - thing.spin) * smaller(1.0, thing.friction * 8.0 * step);
            thing.vx *= larger(0.0, 1.0 - thing.friction * 2.0 * step);
        }
        now = end;
    }

    Ok(things.iter().map(|thing| Pose { x: thing.x, y: thing.y, angle: thing.angle }).collect())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn ball(x: f64, y: f64) -> Body {
        Body { x, y, w: 10.0, h: 10.0, ..Body::default() }
    }

    #[test]
    fn falling() {
        let room = Room { floor: 0.0, left: -100.0, right: 100.0, keep_x: false };
        let still = at(&[ball(0.0, 50.0)], b"", &room, 0.0).unwrap();
        assert_eq!(still, [Pose { x: 0.0, y: 50.0, angle: 0.0 }]);
        let fallen = at(&[ball(0.0, 50.0)], b"", &room, 0.1).unwrap();
        assert!((fallen[0].y - (50.0 - 0.5 * 980.0 * 0.01)).abs() < 1e-9);
        let rested = at(&[ball(0.0, 50.0), ball(0.0, 80.0)], b"", &room, 10.0).unwrap();
        assert!((rested[0].y - 5.0).abs() < 0.5 && rested[1].y > 4.9);
        let late = at(&[ball(0.0, 50.0), ball(30.0, 50.0)], b"start = i - 1; spin = 90", &room, 0.1).unwrap();
        assert!(late[0].y < 50.0 && late[1].y == 50.0 && (late[0].angle - 9.0).abs() < 1e-9);
        assert_eq!(at(&[], b"x = ", &room, 1.0), Ok(Vec::new()));
    }

    #[test]
    fn refusals() {
        let room = Room::default();
        let why = |rules: &str, time: f64| String::from_utf8(at(&[ball(0.0, 50.0)], rules.as_bytes(), &room, time).unwrap_err()).unwrap();
        assert_eq!(why("", -1.0), "time is how many seconds after the things were let go: a number from 0 (it is -1)");
        assert_eq!(why("", 61.0), "time goes to 60 seconds and no further (it is 61)");
        assert_eq!(why("rebound = 2", 1.0), "rebound is how much of its speed a bounce keeps: from 0 (none) to 1 (all of it) - it is 2");
        assert_eq!(why("vx = 1/0", 1.0), "vx is the speed a thing sets off with, sideways: a number (it is inf)");
        assert!(why("floor = 3", 1.0).ends_with("  (Of these rules, rebound is how much of its speed a bounce keeps, and ground the height of the floor.)"));
        assert_eq!(String::from_utf8(at(&[ball(f64::NAN, 0.0)], b"", &room, 1.0).unwrap_err()).unwrap(), "thing 1 has no place or no size that is a number");
        assert_eq!(String::from_utf8(at(&vec![ball(0.0, 0.0); 2001], b"", &room, 1.0).unwrap_err()).unwrap(), "there are 2001 things to let fall, and 2000 is the most");
    }
}
