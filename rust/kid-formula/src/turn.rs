//! A flat shape turned in space and seen from before it: the arithmetic of pageItem.kesTurn.
//!
//! The shape lies in the page, its middle where the axes cross. It is made `scale` times as large, rolled in its own
//! plane, spun round the upright axis and tipped round the level one - in that order - and then seen:
//!
//! - roll: degrees round the line of sight, counterclockwise as the eye sees it
//! - spin: degrees round the upright axis: at 90 the shape is seen edge-on, at 180 from behind
//! - tip: degrees round the level axis: its top goes away from the eye
//! - depth: how far before its own plane the shape lies before it is turned (in the paths' units)
//! - distance: how far the eye is from the middle, in the paths' units. What is nearer is larger. 0: from endlessly far.
//!
//! Exact where it can be: a straight piece stays straight however it is seen, so a corner goes to a corner and no point
//! is added. A curved piece seen from endlessly far is the same curve with its points moved; seen from near it is cut in
//! two, again and again, until each part is within the tolerance of what the eye would see.
//!
//! The C++ the plug-in had until 2026-11-24 (KIDMCPTurn), moved line for line.

use std::f64::consts::PI;

use crate::curve::{Knot, Path, Pt};

/// A curved piece is cut in two this many times over at most.
const DEEPEST: i32 = 10;

/// How the shape is held. Angles in degrees.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Pose {
    pub spin: f64,
    pub tip: f64,
    pub roll: f64,
    pub scale: f64,
    pub depth: f64,
    pub distance: f64,
}

impl Default for Pose {
    fn default() -> Self {
        Pose { spin: 0.0, tip: 0.0, roll: 0.0, scale: 1.0, depth: 0.0, distance: 0.0 }
    }
}

/// The cosine and sine of an angle in degrees - exact at the quarter turns, so that a shape seen edge-on is a line and
/// one turned right round is itself.
fn turned(degrees: f64) -> (f64, f64) {
    let quarters = degrees / 90.0;
    if quarters == quarters.floor() && quarters.abs() < 1.0e9 {
        const COS: [f64; 4] = [1.0, 0.0, -1.0, 0.0];
        const SIN: [f64; 4] = [0.0, 1.0, 0.0, -1.0];
        let quarter = (((quarters as i64) % 4 + 4) % 4) as usize;
        return (COS[quarter], SIN[quarter]);
    }
    ((degrees * PI / 180.0).cos(), (degrees * PI / 180.0).sin())
}

/// Where the eye sees a place of the flat shape.
struct Seer {
    middle_x: f64,
    middle_y: f64,
    scale: f64,
    depth: f64,
    distance: f64,
    roll: (f64, f64),
    spin: (f64, f64),
    tip: (f64, f64),
}

/// What is known of a place besides where it is seen.
#[derive(Clone, Copy)]
struct Stands {
    /// How many times as large the eye sees what stands there (1 from endlessly far).
    larger: f64,
    /// How far the place stands toward the eye.
    to_eye: f64,
}

impl Seer {
    fn new(pose: &Pose, middle_x: f64, middle_y: f64, depth: f64) -> Self {
        Seer { middle_x, middle_y, scale: pose.scale, depth, distance: pose.distance, roll: turned(pose.roll), spin: turned(pose.spin), tip: turned(pose.tip) }
    }

    /// Where `flat` is seen, written through `seen` - which is left as it was when the place is at the eye or behind it,
    /// and written though it is no place when a number of it is none. None either way.
    fn see(&self, flat: Pt, seen: &mut Pt) -> Option<Stands> {
        self.stands(flat, seen).filter(|_| seen.x.is_finite() && seen.y.is_finite())
    }

    /// The same, with what is known of the place told even when where it is seen is no number.
    fn stands(&self, flat: Pt, seen: &mut Pt) -> Option<Stands> {
        let ((roll_c, roll_s), (spin_c, spin_s), (tip_c, tip_s)) = (self.roll, self.spin, self.tip);
        // larger, and rolled in its own plane (the page's y goes down: counterclockwise as the eye sees it)
        let (x0, y0, z0) = (self.scale * (flat.x - self.middle_x), self.scale * (flat.y - self.middle_y), self.scale * self.depth);
        let (x1, y1) = (x0 * roll_c + y0 * roll_s, y0 * roll_c - x0 * roll_s);
        // spun round the upright axis (z comes toward the eye)
        let (x2, z2) = (x1 * spin_c + z0 * spin_s, z0 * spin_c - x1 * spin_s);
        // tipped round the level axis: the top (the smaller y) goes away
        let (y3, z3) = (y1 * tip_c - z2 * tip_s, z2 * tip_c + y1 * tip_s);
        let mut nearer = 1.0;
        if self.distance > 0.0 {
            if !(self.distance - z3 > self.distance * 1.0e-6) {
                return None;
            }
            nearer = self.distance / (self.distance - z3);
        }
        *seen = Pt::new(self.middle_x + x2 * nearer, self.middle_y + y3 * nearer);
        Some(Stands { larger: nearer, to_eye: z3 })
    }
}

type Piece = [Pt; 4];

fn mid(a: Pt, b: Pt) -> Pt {
    Pt::new((a.x + b.x) / 2.0, (a.y + b.y) / 2.0)
}

fn on(piece: &Piece, t: f64) -> Pt {
    let u = 1.0 - t;
    let (a, b, c, d) = (u * u * u, 3.0 * u * u * t, 3.0 * u * t * t, t * t * t);
    Pt::new(a * piece[0].x + b * piece[1].x + c * piece[2].x + d * piece[3].x, a * piece[0].y + b * piece[1].y + c * piece[2].y + d * piece[3].y)
}

/// One curved piece of the flat shape as the eye sees it: the piece with its four points seen where that is within
/// `tolerance` of what is seen of the piece itself, its two halves otherwise.
///
/// The handles are made longer or shorter by how much nearer their ends are: what the eye sees of a curve is that
/// curve's points seen, each with a weight (how much smaller it is seen), and such a curve leaves its first point at the
/// speed of its handle times the handle's weight over the point's. A handle seen as it stands is the right way and the
/// wrong length, and a circle seen from near took 59 points; with the lengths put right it takes far fewer.
fn see_piece(seer: &Seer, flat: &Piece, tolerance: f64, deeper: i32, most: usize, out: &mut Vec<Piece>) -> bool {
    let mut seen: Piece = [Pt::default(); 4];
    let mut larger = [1.0f64; 4];
    for i in 0..4 {
        match seer.see(flat[i], &mut seen[i]) {
            Some(stands) => larger[i] = stands.larger,
            None => return false,
        }
    }
    if seer.distance > 0.0 {
        let (leaves, arrives) = (larger[0] / larger[1], larger[3] / larger[2]);
        seen[1] = Pt::new(seen[0].x + leaves * (seen[1].x - seen[0].x), seen[0].y + leaves * (seen[1].y - seen[0].y));
        seen[2] = Pt::new(seen[3].x + arrives * (seen[2].x - seen[3].x), seen[3].y + arrives * (seen[2].y - seen[3].y));
    }
    let mut within = true;
    if seer.distance > 0.0 && deeper > 0 {
        for at in [0.125, 0.3, 0.5, 0.7, 0.875] {
            if !within {
                break;
            }
            let mut truly = Pt::default();
            if seer.see(on(flat, at), &mut truly).is_none() {
                return false;
            }
            let drawn = on(&seen, at);
            within = (truly.x - drawn.x).hypot(truly.y - drawn.y) <= tolerance;
        }
    }
    if within {
        if out.len() >= most {
            return false;
        }
        out.push(seen);
        return true;
    }
    // de Casteljau: the two halves
    let (ab, bc, cd) = (mid(flat[0], flat[1]), mid(flat[1], flat[2]), mid(flat[2], flat[3]));
    let (abc, bcd) = (mid(ab, bc), mid(bc, cd));
    let middle = mid(abc, bcd);
    see_piece(seer, &[flat[0], ab, abc, middle], tolerance, deeper - 1, most, out) && see_piece(seer, &[middle, bcd, cd, flat[3]], tolerance, deeper - 1, most, out)
}

fn same(a: Pt, b: Pt) -> bool {
    a.x == b.x && a.y == b.y
}

/// `flat` held as `pose` says round the middle and seen: added to `out`, path for path, the paths' y going down as a
/// page's. A knot of `flat` keeps its kind; one made here has -1. Why not: a number that is none, a scale of 0, a place
/// of the shape at the eye or behind it, more points than `most_knots` - `out` is then as it was.
pub fn turn(flat: &[Path], middle_x: f64, middle_y: f64, pose: &Pose, tolerance: f64, most_knots: usize, out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    if !pose.spin.is_finite() || !pose.tip.is_finite() || !pose.roll.is_finite() || !pose.depth.is_finite() || !middle_x.is_finite() || !middle_y.is_finite() {
        return Err(b"the angles the shape is turned by, its depth and its middle are numbers".to_vec());
    }
    if !(pose.scale.abs() > 0.0) || !pose.scale.is_finite() {
        return Err(b"scale is how many times as large the shape is seen: a number that is not 0".to_vec());
    }
    if !(pose.distance >= 0.0) || !pose.distance.is_finite() {
        return Err(b"distance is how far the eye is from the shape's middle: 0 (from endlessly far) or more".to_vec());
    }
    let tolerance = if tolerance > 0.0 { tolerance } else { 0.01 };
    let seer = Seer::new(pose, middle_x, middle_y, pose.depth);

    // (In the words of kesTurn's own arguments: the door has a zoom and no depth.)
    const AT_THE_EYE: &[u8] = b"a place of the shape comes to the eye or behind it: a larger distance (or 0, to see it from endlessly far) or a smaller zoom";
    let too_many = || format!("the shape seen needs more than {most_knots} points").into_bytes();
    let mut seen: Vec<Path> = Vec::new();
    let mut knots: usize = 0;
    for path in flat {
        let count = path.knots.len();
        if count == 0 {
            continue;
        }
        let mut made = Path { knots: Vec::new(), closed: path.closed };
        // The handle a curved piece arrives by, for the knot that ends it - which is made after the piece (0: the path's
        // first).
        let mut arrivals: Vec<(usize, Pt)> = Vec::new();
        let pieces = if count < 2 { 0 } else if path.closed { count } else { count - 1 };
        for k in 0..count {
            let mut at = Pt::default();
            if seer.see(path.knots[k].at, &mut at).is_none() {
                return Err(AT_THE_EYE.to_vec());
            }
            made.knots.push(Knot { into: at, at, out: at, kind: path.knots[k].kind });
            knots += 1;
            if knots > most_knots {
                return Err(too_many());
            }
            if k >= pieces {
                continue;
            }
            let (from, to) = (&path.knots[k], &path.knots[(k + 1) % count]);
            if same(from.out, from.at) && same(to.into, to.at) {
                continue; // straight: it stays straight
            }
            let piece: Piece = [from.at, from.out, to.into, to.at];
            let mut parts: Vec<Piece> = Vec::new();
            if !see_piece(&seer, &piece, tolerance, DEEPEST, if most_knots > knots { most_knots - knots + 1 } else { 1 }, &mut parts) {
                let mut probe = Pt::default();
                let at_the_eye = piece.iter().any(|&point| seer.see(point, &mut probe).is_none());
                return Err(if at_the_eye { AT_THE_EYE.to_vec() } else { too_many() });
            }
            // The piece's parts: the knot it leaves by its first part's handle, a knot between every two parts, and the
            // handle it arrives by kept for the knot that ends it.
            let last = made.knots.len() - 1;
            made.knots[last].out = parts[0][1];
            for n in 0..parts.len() - 1 {
                made.knots.push(Knot { into: parts[n][2], at: parts[n][3], out: parts[n + 1][1], kind: -1 });
                knots += 1;
                if knots > most_knots {
                    return Err(too_many());
                }
            }
            arrivals.push((if k + 1 == count { 0 } else { made.knots.len() }, parts[parts.len() - 1][2]));
        }
        for (knot, handle) in arrivals {
            made.knots[knot].into = handle;
        }
        seen.push(made);
    }
    out.append(&mut seen);
    Ok(())
}

/// Where the eye sees one place of the flat shape, lying `depth` before the shape's plane (pose.depth is not read): what
/// `turn` does with every point, for a caller that builds more than the shape itself (a solid's walls). `to_eye`: how far
/// the place stands toward the eye once the shape is held. False: the place is at the eye or behind it, or no number -
/// `seen` and `to_eye` are written all the same where the place is before the eye.
// Eight, as the C entry kid_turn_see takes them from the C++ (a struct would carry the same eight numbers one step further).
#[allow(clippy::too_many_arguments)]
pub fn see(pose: &Pose, middle_x: f64, middle_y: f64, x: f64, y: f64, depth: f64, seen: &mut Pt, to_eye: Option<&mut f64>) -> bool {
    if !pose.spin.is_finite() || !pose.tip.is_finite() || !pose.roll.is_finite() || !depth.is_finite() || !pose.scale.is_finite() || !(pose.distance >= 0.0) || !pose.distance.is_finite() {
        return false;
    }
    let Some(stands) = Seer::new(pose, middle_x, middle_y, depth).stands(Pt::new(x, y), seen) else {
        return false;
    };
    if let Some(to_eye) = to_eye {
        *to_eye = stands.to_eye;
    }
    seen.x.is_finite() && seen.y.is_finite()
}

/// Which way a direction of the flat shape's own space (x to the right, y down, z toward the eye) points once the shape
/// is held as `pose` says - a wall's or a face's own way of looking, for whether it faces the eye and the light. A scale
/// below 0 turns the shape through its middle, and the direction with it. Not made of length 1.
pub fn point(pose: &Pose, x: f64, y: f64, z: f64) -> (f64, f64, f64) {
    let ((roll_c, roll_s), (spin_c, spin_s), (tip_c, tip_s)) = (turned(pose.roll), turned(pose.spin), turned(pose.tip));
    let sign = if pose.scale < 0.0 { -1.0 } else { 1.0 };
    let (x0, y0, z0) = (sign * x, sign * y, sign * z);
    let (x1, y1) = (x0 * roll_c + y0 * roll_s, y0 * roll_c - x0 * roll_s);
    let (x2, z2) = (x1 * spin_c + z0 * spin_s, z0 * spin_c - x1 * spin_s);
    (x2, y1 * tip_c - z2 * tip_s, z2 * tip_c + y1 * tip_s)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn square() -> Vec<Path> {
        let corner = |x: f64, y: f64| Knot { into: Pt::new(x, y), at: Pt::new(x, y), out: Pt::new(x, y), kind: 3 };
        vec![Path { knots: vec![corner(-1.0, -1.0), corner(1.0, -1.0), corner(1.0, 1.0), corner(-1.0, 1.0)], closed: true }]
    }

    #[test]
    fn a_square_seen() {
        let mut out = Vec::new();
        turn(&square(), 0.0, 0.0, &Pose::default(), 0.0, 100, &mut out).unwrap();
        assert_eq!(out, square());
        out.clear();
        turn(&square(), 0.0, 0.0, &Pose { spin: 90.0, ..Pose::default() }, 0.0, 100, &mut out).unwrap();
        assert!(out[0].knots.iter().all(|knot| knot.at.x == 0.0 && knot.kind == 3));
        out.clear();
        turn(&square(), 0.0, 0.0, &Pose { spin: 180.0, ..Pose::default() }, 0.0, 100, &mut out).unwrap();
        assert_eq!(out[0].knots[0].at, Pt::new(1.0, -1.0));
        assert_eq!(turn(&square(), 0.0, 0.0, &Pose::default(), 0.0, 3, &mut out).unwrap_err(), b"the shape seen needs more than 3 points");
        assert!(turn(&square(), 0.0, 0.0, &Pose { scale: 0.0, ..Pose::default() }, 0.0, 100, &mut out).unwrap_err().starts_with(b"scale is"));
        assert!(turn(&square(), 0.0, 0.0, &Pose { spin: 90.0, distance: 0.5, ..Pose::default() }, 0.0, 100, &mut out).unwrap_err().starts_with(b"a place of the shape comes to the eye"));
        assert_eq!(out.len(), 1);
    }

    #[test]
    fn one_place_and_one_direction() {
        let mut seen = Pt::default();
        let mut to_eye = 9.0;
        assert!(see(&Pose { tip: 90.0, ..Pose::default() }, 0.0, 0.0, 0.0, -2.0, 0.0, &mut seen, Some(&mut to_eye)));
        assert_eq!((seen, to_eye), (Pt::new(0.0, 0.0), -2.0));
        assert!(!see(&Pose { distance: 1.0, ..Pose::default() }, 0.0, 0.0, 0.0, 0.0, 1.0, &mut seen, None));
        assert_eq!(point(&Pose { spin: 90.0, scale: -2.0, ..Pose::default() }, 1.0, 0.0, 0.0), (-0.0, -0.0, 1.0));
    }
}
