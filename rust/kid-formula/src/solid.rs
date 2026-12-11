//! A flat shape pushed back to a solid, and seen: outlined letters as blocks. The arithmetic of pageItem.kesSolid.
//!
//! What comes out is what to draw, in order - each an ordinary path with how much light it takes:
//!
//! - the walls: one for every stretch of the outline that faces the eye - a closed path of straight pieces, the
//!   outline's stretch on the front and the same stretch on the back. A stretch ends at a corner, and where a curve has
//!   turned by 12 degrees: a round wall is a row of them. Far ones first.
//! - the face, last: the shape itself as the eye sees it - its front, or its back when that faces the eye. Every wall
//!   lies behind the plane of the face that shows, so nothing can stand before it.
//!
//! Which side of an outline is the shape is told by how the outlines lie in one another, not by which way round they
//! were drawn: an outline inside an odd number of others is a hole. An open path has no inside: it is a ribbon standing
//! on the page - its one wall seen from either side, and no face.
//!
//! The C++ the plug-in had until 2026-11-24 (KIDMCPSolid), moved line for line.

use std::f64::consts::PI;

use crate::curve::{Knot, Path, Pt, larger, smaller};
use crate::order::in_order;
use crate::turn::{self, Pose};

/// A wall's stretch of the outline turns by this much at most.
const STRETCH: f64 = 12.0 * PI / 180.0;
/// The shade of what takes no light.
const NO_LIGHT: f64 = 0.25;
/// The refusal when a place of the solid reaches the eye - in the words of kesSolid's own arguments.
const AT_THE_EYE: &[u8] = b"a place of the shape comes to the eye or behind it: a larger distance (or 0, to see it from endlessly far), a smaller zoom or thickness";

/// One thing to draw.
#[derive(Clone, Debug, PartialEq)]
pub struct Part {
    /// A wall: one closed path; the face: the shape's paths.
    pub paths: Vec<Path>,
    /// 0.25 (no light) to 1 (facing the light).
    pub shade: f64,
    /// The shape's own face; else a wall.
    pub face: bool,
    /// How far it stands toward the eye, on average (walls are in this order).
    pub to_eye: f64,
}

/// Where the light comes from: x to the right, y up, z toward the eye. Any length but 0.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Light {
    pub x: f64,
    pub y: f64,
    pub z: f64,
}

impl Default for Light {
    fn default() -> Self {
        Light { x: -0.45, y: 0.55, z: 0.70 }
    }
}

/// One piece of a path cut into straight pieces, the last point of each pushed: halved until its two handles stand
/// within `tolerance` of the straight way from its beginning to its end.
fn straighten(a: Pt, b: Pt, c: Pt, d: Pt, tolerance: f64, deeper: i32, out: &mut Vec<Pt>) {
    let (dx, dy) = (d.x - a.x, d.y - a.y);
    let length = dx.hypot(dy);
    let off = if length > 0.0 {
        larger(((b.x - a.x) * dy - (b.y - a.y) * dx).abs(), ((c.x - a.x) * dy - (c.y - a.y) * dx).abs()) / length
    } else {
        larger((b.x - a.x).hypot(b.y - a.y), (c.x - a.x).hypot(c.y - a.y))
    };
    if deeper <= 0 || off <= tolerance {
        out.push(d);
        return;
    }
    let half = |p: Pt, q: Pt| Pt::new((p.x + q.x) / 2.0, (p.y + q.y) / 2.0);
    let (ab, bc, cd) = (half(a, b), half(b, c), half(c, d));
    let (abc, bcd) = (half(ab, bc), half(bc, cd));
    let middle = half(abc, bcd);
    straighten(a, ab, abc, middle, tolerance, deeper - 1, out);
    straighten(middle, bcd, cd, d, tolerance, deeper - 1, out);
}

/// A path as its points, curves cut into straight pieces. A closed one does not repeat its first point.
fn outline(path: &Path, tolerance: f64) -> Vec<Pt> {
    let count = path.knots.len();
    if count == 0 {
        return Vec::new();
    }
    let mut out = vec![path.knots[0].at];
    let pieces = if count < 2 { 0 } else if path.closed { count } else { count - 1 };
    for k in 0..pieces {
        let (from, to) = (&path.knots[k], &path.knots[(k + 1) % count]);
        straighten(from.at, from.out, to.into, to.at, tolerance, 10, &mut out);
    }
    // Points that stand on one another are one.
    let mut kept: Vec<Pt> = Vec::new();
    for point in out {
        if kept.last().is_none_or(|last| last.x != point.x || last.y != point.y) {
            kept.push(point);
        }
    }
    if path.closed && kept.len() > 1 && kept[0].x == kept[kept.len() - 1].x && kept[0].y == kept[kept.len() - 1].y {
        kept.pop();
    }
    kept
}

/// Whether a place lies inside an outline (a line from it to the right crosses the outline an odd number of times).
fn inside(outline: &[Pt], place: Pt) -> bool {
    let mut inside = false;
    let mut j = outline.len().wrapping_sub(1);
    for (i, a) in outline.iter().enumerate() {
        let b = outline[j];
        if (a.y > place.y) != (b.y > place.y) && place.x < (b.x - a.x) * (place.y - a.y) / (b.y - a.y) + a.x {
            inside = !inside;
        }
        j = i;
    }
    inside
}

/// Twice the area an outline goes round, with its sign: above 0 when what it goes round lies to its left hand - the side
/// (-dy, dx) of a piece going (dx, dy).
fn round(outline: &[Pt]) -> f64 {
    let mut twice = 0.0;
    let mut j = outline.len().wrapping_sub(1);
    for (i, at) in outline.iter().enumerate() {
        twice += outline[j].x * at.y - at.x * outline[j].y;
        j = i;
    }
    twice
}

/// The angle between two ways of looking, each of length 1.
fn between(ax: f64, ay: f64, bx: f64, by: f64) -> f64 {
    larger(-1.0, smaller(1.0, ax * bx + ay * by)).acos()
}

/// `flat` (its y going down, as a page's) pushed back `thick` - half before its plane, half behind - held as `pose`
/// says round the middle and seen: added to `out`, in the order to draw. Why not: a thickness below 0 or no number, what
/// a turn refuses (a place at the eye), more parts than `most_parts` - `out` is then as it was.
#[allow(clippy::too_many_arguments)]
pub fn solid(flat: &[Path], middle_x: f64, middle_y: f64, pose: &Pose, thick: f64, light: &Light, tolerance: f64, most_parts: usize, out: &mut Vec<Part>) -> Result<(), Vec<u8>> {
    if !(thick >= 0.0) || !thick.is_finite() {
        return Err(b"the thickness is how far the shape is pushed back: 0 or more".to_vec());
    }
    let lit = (light.x * light.x + light.y * light.y + light.z * light.z).sqrt();
    if !(lit > 0.0) || !lit.is_finite() {
        return Err(b"the light comes from a direction: three numbers that are not all 0".to_vec());
    }
    let tolerance = if tolerance > 0.0 { tolerance } else { 0.01 };
    // (the light's y goes up, the paths' down)
    let (lx, ly, lz) = (light.x / lit, -light.y / lit, light.z / lit);
    let too_many = || format!("the solid needs more than {most_parts} parts: a simpler shape").into_bytes();

    // How a side that looks the way (nx, ny, nz) stands to the eye and to the light, at a place seen `to_eye` toward the
    // eye: its shade. None: it faces away.
    let facing = |nx: f64, ny: f64, nz: f64, seen_at: Pt, to_eye: f64| -> Option<f64> {
        let (mut tx, mut ty, mut tz) = turn::point(pose, nx, ny, nz);
        let length = (tx * tx + ty * ty + tz * tz).sqrt();
        if !(length > 0.0) {
            return None;
        }
        tx /= length;
        ty /= length;
        tz /= length;
        // The way from the place to the eye: straight toward it from endlessly far; from near, from where the place is.
        let mut toward = tz;
        if pose.distance > 0.0 {
            let back = (pose.distance - to_eye) / pose.distance; // (what the place was made larger by, undone)
            toward = tx * -(seen_at.x - middle_x) * back + ty * -(seen_at.y - middle_y) * back + tz * (pose.distance - to_eye);
        }
        if !(toward > 1.0e-9) {
            return None;
        }
        Some(NO_LIGHT + (1.0 - NO_LIGHT) * larger(0.0, tx * lx + ty * ly + tz * lz))
    };

    // The outlines, and which of them are holes.
    let outlines: Vec<Vec<Pt>> = flat.iter().map(|path| outline(path, tolerance)).collect();
    let mut walls: Vec<Part> = Vec::new();
    let (front, back) = (pose.depth + thick / 2.0, pose.depth - thick / 2.0);
    for p in 0..flat.len() {
        if !(thick > 0.0) {
            break;
        }
        let outline = &outlines[p];
        let count = outline.len();
        if count < 2 {
            continue;
        }
        let closed = flat[p].closed && count >= 3;
        // Which way a piece's wall looks: away from the shape. The shape is what the outline goes round - unless the
        // outline is a hole, inside an odd number of the others.
        let mut away = 1.0;
        if closed {
            let within = (0..flat.len()).filter(|&q| q != p && flat[q].closed && outlines[q].len() >= 3 && inside(&outlines[q], outline[0])).count();
            away = if (round(outline) > 0.0) != (within % 2 == 1) { 1.0 } else { -1.0 }; // 1: the right hand of a piece, (dy, -dx)
        }
        let pieces = if closed { count } else { count - 1 };
        let mut nx = vec![0.0f64; pieces];
        let mut ny = vec![0.0f64; pieces];
        for i in 0..pieces {
            let (a, b) = (outline[i], outline[(i + 1) % count]);
            let length = (b.x - a.x).hypot(b.y - a.y);
            nx[i] = away * (b.y - a.y) / length;
            ny[i] = away * -(b.x - a.x) / length;
        }
        // The stretches: begun where the outline turns most (so that none goes round its beginning), ended at a turn
        // past STRETCH from the stretch's first piece.
        let mut first = 0;
        if closed {
            let mut most = -1.0;
            for i in 0..pieces {
                let before = (i + pieces - 1) % pieces;
                let turned = between(nx[i], ny[i], nx[before], ny[before]);
                if turned > most {
                    most = turned;
                    first = i;
                }
            }
        }
        let mut done = 0;
        while done < pieces {
            let from = (first + done) % pieces;
            let mut length = 1;
            let (mut sum_x, mut sum_y) = (nx[from], ny[from]);
            while done + length < pieces {
                let next = (first + done + length) % pieces;
                if between(nx[next], ny[next], nx[from], ny[from]) > STRETCH {
                    break;
                }
                sum_x += nx[next];
                sum_y += ny[next];
                length += 1;
            }
            done += length;
            // The wall: the stretch on the front, and back along it on the back.
            let mut path = Path { knots: Vec::new(), closed: true };
            let mut to_eye = 0.0;
            let mut middle = Pt::default();
            for (side, depth) in [front, back].into_iter().enumerate() {
                for n in 0..=length {
                    let at = if side == 0 { n } else { length - n };
                    let place = outline[(from + at) % count];
                    let mut seen = Pt::default();
                    let mut z = 0.0;
                    if !turn::see(pose, middle_x, middle_y, place.x, place.y, depth, &mut seen, Some(&mut z)) {
                        return Err(AT_THE_EYE.to_vec());
                    }
                    path.knots.push(Knot { into: seen, at: seen, out: seen, kind: -1 });
                    to_eye += z;
                    middle.x += seen.x;
                    middle.y += seen.y;
                }
            }
            let points = path.knots.len() as f64;
            to_eye /= points;
            middle.x /= points;
            middle.y /= points;
            let mut shade = facing(sum_x, sum_y, 0.0, middle, to_eye);
            if shade.is_none() && !closed {
                shade = facing(-sum_x, -sum_y, 0.0, middle, to_eye); // a ribbon is seen from either side
            }
            let Some(shade) = shade else {
                continue;
            };
            walls.push(Part { paths: vec![path], shade, face: false, to_eye });
            if walls.len() + 1 > most_parts {
                return Err(too_many());
            }
        }
    }
    walls.sort_by(|a, b| in_order(a.to_eye, b.to_eye));

    // The face that shows: the front when it faces the eye, the back when that does.
    let closed_ones: Vec<Path> = (0..flat.len()).filter(|&p| flat[p].closed && outlines[p].len() >= 3).map(|p| flat[p].clone()).collect();
    let mut face: Option<Part> = None;
    if !closed_ones.is_empty() {
        for (side, depth) in [front, back].into_iter().enumerate() {
            let mut at = Pt::default();
            let mut z = 0.0;
            if !turn::see(pose, middle_x, middle_y, middle_x, middle_y, depth, &mut at, Some(&mut z)) {
                return Err(AT_THE_EYE.to_vec());
            }
            let Some(shade) = facing(0.0, 0.0, if side == 0 { 1.0 } else { -1.0 }, at, z) else {
                continue;
            };
            let mut paths = Vec::new();
            turn::turn(&closed_ones, middle_x, middle_y, &Pose { depth, ..*pose }, tolerance, 200_000, &mut paths)?;
            face = Some(Part { paths, shade, face: true, to_eye: z });
            break;
        }
    }
    if walls.len() + usize::from(face.is_some()) > most_parts {
        return Err(too_many());
    }
    out.append(&mut walls);
    out.extend(face);
    Ok(())
}

/// A wall's tint in percent from its shade (a shade outside 0.25 to 1 is taken as the nearer end): `dark` where it takes
/// no light, `lit` where it faces it, in steps about 5 apart with both ends exact - so a round wall's rows share a few
/// tints. Either end may be the larger; both the same is one tint.
pub fn tint(shade: f64, dark: f64, lit: f64) -> f64 {
    if dark == lit {
        return dark;
    }
    // How far toward the light, 0 to 1; then the steps between the two ends - as many as make them about 5 apart, one at
    // the least, so that both ends are reached exactly.
    let toward = (larger(NO_LIGHT, smaller(1.0, shade)) - NO_LIGHT) / (1.0 - NO_LIGHT);
    let steps = larger(1.0, ((lit - dark).abs() / 5.0 + 0.5).floor());
    let step = (toward * steps + 0.5).floor();
    dark + (lit - dark) * step / steps
}

#[cfg(test)]
mod tests {
    use super::*;

    fn square() -> Vec<Path> {
        let corner = |x: f64, y: f64| Knot { into: Pt::new(x, y), at: Pt::new(x, y), out: Pt::new(x, y), kind: 0 };
        vec![Path { knots: vec![corner(-1.0, -1.0), corner(1.0, -1.0), corner(1.0, 1.0), corner(-1.0, 1.0)], closed: true }]
    }

    #[test]
    fn a_block() {
        let mut out = Vec::new();
        // Seen from straight before it, a block is its face and nothing else.
        solid(&square(), 0.0, 0.0, &Pose::default(), 1.0, &Light::default(), 0.0, 100, &mut out).unwrap();
        assert!(out.len() == 1 && out[0].face);
        out.clear();
        solid(&square(), 0.0, 0.0, &Pose { spin: 30.0, tip: 20.0, ..Pose::default() }, 1.0, &Light::default(), 0.0, 100, &mut out).unwrap();
        assert_eq!(out.iter().map(|part| part.face).collect::<Vec<_>>(), [false, false, true]);
        assert!(out[0].to_eye <= out[1].to_eye && out.iter().all(|part| part.shade >= 0.25 && part.shade <= 1.0));
        assert_eq!(solid(&square(), 0.0, 0.0, &Pose { spin: 30.0, tip: 20.0, ..Pose::default() }, 1.0, &Light::default(), 0.0, 2, &mut out).unwrap_err(), b"the solid needs more than 2 parts: a simpler shape");
        assert!(solid(&square(), 0.0, 0.0, &Pose::default(), -1.0, &Light::default(), 0.0, 100, &mut out).unwrap_err().starts_with(b"the thickness"));
        assert!(solid(&square(), 0.0, 0.0, &Pose::default(), 1.0, &Light { x: 0.0, y: 0.0, z: 0.0 }, 0.0, 100, &mut out).unwrap_err().starts_with(b"the light"));
        assert_eq!(out.len(), 3);
    }

    #[test]
    fn tints() {
        assert_eq!((tint(1.0, 100.0, 30.0), tint(0.25, 100.0, 30.0), tint(-5.0, 100.0, 30.0), tint(0.625, 100.0, 30.0), tint(0.7, 40.0, 40.0)), (30.0, 100.0, 100.0, 65.0, 40.0));
    }
}
