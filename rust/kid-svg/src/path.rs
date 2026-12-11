//! SVG path data as cubic Beziers.

use std::f64::consts::PI;

use crate::MAX_KNOTS;
use crate::lex::{is_space, larger, number};

#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Pt {
    pub x: f64,
    pub y: f64,
}

impl Pt {
    pub const fn new(x: f64, y: f64) -> Self {
        Pt { x, y }
    }
}

/// One point of a path with its two handles: `into` the handle of the curve that arrives, `out` of the one that leaves
/// (both on the point itself where the path is straight).
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Knot {
    pub into: Pt,
    pub at: Pt,
    pub out: Pt,
}

#[derive(Clone, Debug, Default, PartialEq)]
pub struct Path {
    pub knots: Vec<Knot>,
    pub closed: bool,
}

/// Why reading path data stopped.
pub(crate) enum PathStop {
    /// A fault of the data, in words: what was read before it stands.
    Fault(Vec<u8>),
    /// More points than the read may draw.
    TooMany,
}

/// A circle's quarter as a cubic: its handles this many radii long.
pub(crate) const QUARTER: f64 = 0.5522847498307936;

pub(crate) fn knot_at(x: f64, y: f64) -> Knot {
    Knot { into: Pt::new(x, y), at: Pt::new(x, y), out: Pt::new(x, y) }
}

/// An arc flag: one '0' or '1', spaces and a comma before it skipped - flags are written without separators ("011 1").
fn flag(s: &[u8], p: &mut usize) -> Option<bool> {
    while *p < s.len() && (is_space(s[*p]) || s[*p] == b',') {
        *p += 1;
    }
    if *p < s.len() && (s[*p] == b'0' || s[*p] == b'1') {
        let set = s[*p] == b'1';
        *p += 1;
        return Some(set);
    }
    None
}

/// The angle from (ux, uy) to (vx, vy), -pi..pi.
fn angle(ux: f64, uy: f64, vx: f64, vy: f64) -> f64 {
    (ux * vy - uy * vx).atan2(ux * vx + uy * vy)
}

fn same(a: f64, b: f64) -> bool {
    (a - b).abs() <= 1e-9 * larger(1.0, larger(a.abs(), b.abs()))
}

/// The subpath being drawn, and where the pen is.
struct Pen<'a> {
    out: &'a mut Vec<Path>,
    /// How many more points may be drawn.
    left: &'a mut usize,
    cur: Path,
    /// A subpath is being drawn.
    open: bool,
    /// The current point.
    cx: f64,
    cy: f64,
    /// The subpath's start.
    sx: f64,
    sy: f64,
}

impl Pen<'_> {
    fn push(&mut self, knot: Knot) -> Result<(), PathStop> {
        if *self.left == 0 {
            return Err(PathStop::TooMany);
        }
        *self.left -= 1;
        self.cur.knots.push(knot);
        Ok(())
    }

    fn finish(&mut self) {
        let done = std::mem::take(&mut self.cur);
        if self.open && done.knots.len() >= 2 {
            self.out.push(done);
        }
        self.open = false;
    }

    /// After Z, a segment without M starts from the subpath's start.
    fn ensure(&mut self) -> Result<(), PathStop> {
        if !self.open {
            self.push(knot_at(self.cx, self.cy))?;
            self.open = true;
            self.sx = self.cx;
            self.sy = self.cy;
        }
        Ok(())
    }

    fn line_to(&mut self, x: f64, y: f64) -> Result<(), PathStop> {
        self.ensure()?;
        self.cx = x;
        self.cy = y;
        self.push(knot_at(x, y))
    }

    fn cubic_to(&mut self, x1: f64, y1: f64, x2: f64, y2: f64, x: f64, y: f64) -> Result<(), PathStop> {
        self.ensure()?;
        if let Some(last) = self.cur.knots.last_mut() {
            last.out = Pt::new(x1, y1);
        }
        let mut k = knot_at(x, y);
        k.into = Pt::new(x2, y2);
        self.push(k)?;
        self.cx = x;
        self.cy = y;
        Ok(())
    }

    /// SVG's elliptical arc from the current point (x1, y1) - the subpath's last knot - to (x2, y2) as cubics: SVG 1.1
    /// F.6.5, the endpoint form to the centre form - radii too small made large enough - then pieces of at most 90
    /// degrees, each with handles 4/3 tan(piece/4) long, the last ending exactly at (x2, y2). A zero radius is a straight
    /// line; the same end as start, nothing.
    #[allow(clippy::too_many_arguments)]
    fn arc_to(&mut self, x1: f64, y1: f64, rx: f64, ry: f64, rotation: f64, large: bool, sweep: bool, x2: f64, y2: f64) -> Result<(), PathStop> {
        if x1 == x2 && y1 == y2 {
            return Ok(());
        }
        let mut rx = rx.abs();
        let mut ry = ry.abs();
        if rx == 0.0 || ry == 0.0 {
            return self.push(knot_at(x2, y2));
        }
        let phi = rotation * PI / 180.0;
        let (cos_phi, sin_phi) = (phi.cos(), phi.sin());
        let (dx, dy) = ((x1 - x2) / 2.0, (y1 - y2) / 2.0);
        let xp = cos_phi * dx + sin_phi * dy;
        let yp = -sin_phi * dx + cos_phi * dy;
        let lambda = (xp * xp) / (rx * rx) + (yp * yp) / (ry * ry);
        if lambda > 1.0 {
            rx *= lambda.sqrt();
            ry *= lambda.sqrt();
        }
        let num = rx * rx * ry * ry - rx * rx * yp * yp - ry * ry * xp * xp;
        let den = rx * rx * yp * yp + ry * ry * xp * xp;
        let mut coef = if den > 0.0 && num > 0.0 { (num / den).sqrt() } else { 0.0 };
        if large == sweep {
            coef = -coef;
        }
        let cxp = coef * rx * yp / ry;
        let cyp = -coef * ry * xp / rx;
        let cx = cos_phi * cxp - sin_phi * cyp + (x1 + x2) / 2.0;
        let cy = sin_phi * cxp + cos_phi * cyp + (y1 + y2) / 2.0;
        let theta1 = angle(1.0, 0.0, (xp - cxp) / rx, (yp - cyp) / ry);
        let mut delta = angle((xp - cxp) / rx, (yp - cyp) / ry, (-xp - cxp) / rx, (-yp - cyp) / ry);
        if !sweep && delta > 0.0 {
            delta -= 2.0 * PI;
        } else if sweep && delta < 0.0 {
            delta += 2.0 * PI;
        }
        let pieces = ((delta.abs() / (PI / 2.0) - 1e-9).ceil() as i32).max(1);
        let step = delta / f64::from(pieces);
        let k = 4.0 / 3.0 * (step / 4.0).tan();
        // A point of the unit circle, taken to the ellipse.
        let on_ellipse = |u: f64, v: f64| -> Pt { Pt::new(cx + rx * cos_phi * u - ry * sin_phi * v, cy + rx * sin_phi * u + ry * cos_phi * v) };
        let mut t = theta1;
        for i in 0..pieces {
            let t2 = t + step;
            let c1 = on_ellipse(t.cos() - k * t.sin(), t.sin() + k * t.cos());
            let c2 = on_ellipse(t2.cos() + k * t2.sin(), t2.sin() - k * t2.cos());
            let mut end = on_ellipse(t2.cos(), t2.sin());
            if i == pieces - 1 {
                end = Pt::new(x2, y2); // exactly where the arc ends - no drift from the sums
            }
            if let Some(last) = self.cur.knots.last_mut() {
                last.out = c1;
            }
            let mut knot = knot_at(end.x, end.y);
            knot.into = c2;
            self.push(knot)?;
            t = t2;
        }
        Ok(())
    }
}

/// `count` numbers of the command `cmd`, into `n`.
fn numbers(d: &[u8], p: &mut usize, n: &mut [f64; 7], count: usize, names: &str, cmd: u8) -> Result<(), Vec<u8>> {
    for slot in n.iter_mut().take(count) {
        match number(d, p) {
            Some(x) => *slot = x,
            None => {
                let mut why = b"the command ".to_vec();
                why.push(cmd);
                why.extend_from_slice(format!(" needs {count} number(s) ({names})").as_bytes());
                return Err(why);
            }
        }
    }
    Ok(())
}

/// SVG path data as cubic Beziers, in its own coordinates: M L H V C S Q T A Z, absolute and relative, repeated without
/// the letter. Exact: a quadratic is raised to a cubic exactly, an arc split into pieces of at most 90 degrees (4/3
/// tan(a/4) handles) that end exactly where the arc ends. A subpath closed by Z whose last point is its first keeps one
/// knot there; a lone M draws nothing; after Z a segment without M starts from the subpath's start. The reason, naming the
/// command, on a fault - `out` then holds what was read before the fault (a browser draws that much too).
pub fn path_data(d: &[u8], out: &mut Vec<Path>) -> Result<(), Vec<u8>> {
    let mut left = MAX_KNOTS;
    match path_data_within(d, out, &mut left) {
        Ok(()) => Ok(()),
        Err(PathStop::Fault(why)) => Err(why),
        Err(PathStop::TooMany) => Err(format!("the path data draws more than {MAX_KNOTS} points").into_bytes()),
    }
}

/// path_data, drawing at most `*left` points (which it counts down).
pub(crate) fn path_data_within(d: &[u8], out: &mut Vec<Path>, left: &mut usize) -> Result<(), PathStop> {
    out.clear();
    let end = d.len();
    let mut p = 0;
    let mut pen = Pen { out, left, cur: Path::default(), open: false, cx: 0.0, cy: 0.0, sx: 0.0, sy: 0.0 };
    // The last cubic's second handle, or the last quadratic's control point.
    let (mut ctrl_x, mut ctrl_y) = (0.0, 0.0);
    let mut prev = 0u8; // the last segment's command, upper case
    let mut cmd = 0u8;
    loop {
        while p < end && (is_space(d[p]) || d[p] == b',') {
            p += 1;
        }
        if p >= end {
            break;
        }
        let c = d[p];
        if c.is_ascii_alphabetic() {
            cmd = c;
            p += 1;
        } else if cmd == 0 {
            return Err(PathStop::Fault(b"the path data does not begin with a command (M)".to_vec()));
        }
        let rel = cmd.is_ascii_lowercase();
        let upper = cmd.to_ascii_uppercase();
        let (ox, oy) = if rel { (pen.cx, pen.cy) } else { (0.0, 0.0) };
        let mut n = [0.0f64; 7];
        // The numbers a command needs; a fault ends the subpath as it stands.
        let need = move |pen: &mut Pen, p: &mut usize, n: &mut [f64; 7], count: usize, names: &str| -> Result<(), PathStop> {
            numbers(d, p, n, count, names, cmd).map_err(|why| {
                pen.finish();
                PathStop::Fault(why)
            })
        };
        match upper {
            b'M' => {
                need(&mut pen, &mut p, &mut n, 2, "x y")?;
                pen.finish();
                pen.cx = ox + n[0];
                pen.cy = oy + n[1];
                pen.push(knot_at(pen.cx, pen.cy))?;
                pen.open = true;
                pen.sx = pen.cx;
                pen.sy = pen.cy;
                cmd = if rel { b'l' } else { b'L' }; // further pairs are lines
            }
            b'L' => {
                need(&mut pen, &mut p, &mut n, 2, "x y")?;
                pen.line_to(ox + n[0], oy + n[1])?;
            }
            b'H' => {
                need(&mut pen, &mut p, &mut n, 1, "x")?;
                let y = pen.cy;
                pen.line_to(ox + n[0], y)?;
            }
            b'V' => {
                need(&mut pen, &mut p, &mut n, 1, "y")?;
                let x = pen.cx;
                pen.line_to(x, oy + n[0])?;
            }
            b'C' => {
                need(&mut pen, &mut p, &mut n, 6, "x1 y1 x2 y2 x y")?;
                ctrl_x = ox + n[2];
                ctrl_y = oy + n[3];
                pen.cubic_to(ox + n[0], oy + n[1], ctrl_x, ctrl_y, ox + n[4], oy + n[5])?;
            }
            b'S' => {
                need(&mut pen, &mut p, &mut n, 4, "x2 y2 x y")?;
                let smooth = prev == b'C' || prev == b'S';
                let x1 = if smooth { 2.0 * pen.cx - ctrl_x } else { pen.cx };
                let y1 = if smooth { 2.0 * pen.cy - ctrl_y } else { pen.cy };
                ctrl_x = ox + n[0];
                ctrl_y = oy + n[1];
                pen.cubic_to(x1, y1, ctrl_x, ctrl_y, ox + n[2], oy + n[3])?;
            }
            b'Q' => {
                need(&mut pen, &mut p, &mut n, 4, "x1 y1 x y")?;
                let (qx, qy, x, y) = (ox + n[0], oy + n[1], ox + n[2], oy + n[3]);
                let (x0, y0) = (pen.cx, pen.cy);
                ctrl_x = qx;
                ctrl_y = qy;
                pen.cubic_to(x0 + 2.0 / 3.0 * (qx - x0), y0 + 2.0 / 3.0 * (qy - y0), x + 2.0 / 3.0 * (qx - x), y + 2.0 / 3.0 * (qy - y), x, y)?;
            }
            b'T' => {
                need(&mut pen, &mut p, &mut n, 2, "x y")?;
                let smooth = prev == b'Q' || prev == b'T';
                let qx = if smooth { 2.0 * pen.cx - ctrl_x } else { pen.cx };
                let qy = if smooth { 2.0 * pen.cy - ctrl_y } else { pen.cy };
                let (x, y) = (ox + n[0], oy + n[1]);
                let (x0, y0) = (pen.cx, pen.cy);
                ctrl_x = qx;
                ctrl_y = qy;
                pen.cubic_to(x0 + 2.0 / 3.0 * (qx - x0), y0 + 2.0 / 3.0 * (qy - y0), x + 2.0 / 3.0 * (qx - x), y + 2.0 / 3.0 * (qy - y), x, y)?;
            }
            b'A' => {
                let mut read = || -> Option<(bool, bool)> {
                    n[0] = number(d, &mut p)?;
                    n[1] = number(d, &mut p)?;
                    n[2] = number(d, &mut p)?;
                    let large = flag(d, &mut p)?;
                    let sweep = flag(d, &mut p)?;
                    n[3] = number(d, &mut p)?;
                    n[4] = number(d, &mut p)?;
                    Some((large, sweep))
                };
                let Some((large, sweep)) = read() else {
                    let mut why = b"the command ".to_vec();
                    why.push(cmd);
                    why.extend_from_slice(b" needs rx ry rotation large-arc-flag sweep-flag x y (the flags 0 or 1)");
                    pen.finish();
                    return Err(PathStop::Fault(why));
                };
                pen.ensure()?;
                let (x, y) = (ox + n[3], oy + n[4]);
                let (x1, y1) = (pen.cx, pen.cy);
                pen.arc_to(x1, y1, n[0], n[1], n[2], large, sweep, x, y)?;
                pen.cx = x;
                pen.cy = y;
            }
            b'Z' => {
                if pen.open {
                    let knots = &mut pen.cur.knots;
                    if knots.len() >= 2 {
                        let (first, last) = (knots[0], knots[knots.len() - 1]);
                        if same(last.at.x, first.at.x) && same(last.at.y, first.at.y) {
                            knots[0].into = last.into;
                            knots.pop();
                        }
                    }
                    pen.cur.closed = true;
                    pen.finish();
                }
                pen.cx = pen.sx;
                pen.cy = pen.sy;
                cmd = 0; // numbers after Z without a command are a fault
            }
            _ => {
                let mut why = b"the path data has '".to_vec();
                why.push(cmd);
                why.extend_from_slice(b"' where a command (M L H V C S Q T A Z) was expected");
                pen.finish();
                return Err(PathStop::Fault(why));
            }
        }
        prev = upper;
    }
    pen.finish();
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn read(d: &[u8]) -> (Vec<Path>, Option<String>) {
        let mut out = Vec::new();
        let why = path_data(d, &mut out).err().map(|w| String::from_utf8(w).unwrap());
        (out, why)
    }

    fn near(a: f64, b: f64, tol: f64) -> bool {
        (a - b).abs() <= tol
    }

    fn at(k: &Knot, x: f64, y: f64) -> bool {
        near(k.at.x, x, 1e-9) && near(k.at.y, y, 1e-9)
    }

    #[test]
    fn commands() {
        let (ps, why) = read(b"M0 0 H10 V10 h-10 z");
        assert!(why.is_none() && ps.len() == 1 && ps[0].closed && ps[0].knots.len() == 4);
        assert!(at(&ps[0].knots[1], 10.0, 0.0) && at(&ps[0].knots[2], 10.0, 10.0) && at(&ps[0].knots[3], 0.0, 10.0));
        let (ps, _) = read(b"M0 0 L10 0 L10 10 L0 0 Z");
        assert!(ps.len() == 1 && ps[0].closed && ps[0].knots.len() == 3);
        let (ps, _) = read(b"m1 1 l1 0 0 1 z m5 5 l1 0");
        assert!(ps.len() == 2 && ps[0].closed && !ps[1].closed && at(&ps[1].knots[0], 6.0, 6.0) && at(&ps[1].knots[1], 7.0, 6.0));
        let (ps, _) = read(b"M0 0 C 0 10 10 10 10 0 S 20 -10 20 0");
        assert!(ps[0].knots.len() == 3 && ps[0].knots[1].out == Pt::new(10.0, -10.0) && ps[0].knots[1].into.y == 10.0);
        let (ps, _) = read(b"M0 0 Q 10 10 20 0 T 40 0");
        assert!(near(ps[0].knots[2].into.x, 40.0 - 20.0 / 3.0, 1e-9) && near(ps[0].knots[2].into.y, -20.0 / 3.0, 1e-9));
        assert!(read(b"M5 5").0.is_empty());
        let (ps, _) = read(b"M10-5L.5.5l1e-1,2");
        assert!(at(&ps[0].knots[0], 10.0, -5.0) && at(&ps[0].knots[1], 0.5, 0.5) && at(&ps[0].knots[2], 0.6, 2.5));
    }

    #[test]
    fn faults_keep_what_was_read() {
        let (ps, why) = read(b"M0 0 L5 5 X 5");
        assert_eq!(why.unwrap(), "the path data has 'X' where a command (M L H V C S Q T A Z) was expected");
        assert_eq!(ps.len(), 1);
        assert_eq!(read(b"M0 0 C 1 2 3").1.unwrap(), "the command C needs 6 number(s) (x1 y1 x2 y2 x y)");
        assert_eq!(read(b"5 5").1.unwrap(), "the path data does not begin with a command (M)");
        assert_eq!(read(b"M0 0 Z 5").1.unwrap(), "the path data does not begin with a command (M)");
        assert_eq!(read(b"M0 0 a1 1 0 2 1 5 5").1.unwrap(), "the command a needs rx ry rotation large-arc-flag sweep-flag x y (the flags 0 or 1)");
    }

    #[test]
    fn arcs() {
        let (ps, why) = read(b"M0 0 A10 10 0 0 1 20 0");
        assert!(why.is_none() && ps.len() == 1 && ps[0].knots.len() == 3);
        assert!(ps[0].knots[2].at == Pt::new(20.0, 0.0));
        assert!(near(ps[0].knots[1].at.x, 10.0, 1e-6) && near(ps[0].knots[1].at.y, -10.0, 1e-6));
        let (ps, _) = read(b"M0 0 a1 1 0 011 1");
        assert!(at(ps[0].knots.last().unwrap(), 1.0, 1.0));
        let (ps, _) = read(b"M0 0 A0 5 0 0 1 10 0");
        assert_eq!(ps[0].knots.len(), 2);
        let (ps, _) = read(b"M0 0 A1 1 0 0 1 10 0");
        assert!(ps[0].knots.len() == 3 && near(ps[0].knots[1].at.y, -5.0, 1e-6));
    }

    #[test]
    fn points_are_held_to_the_limit() {
        let mut out = Vec::new();
        let mut left = 3;
        assert!(matches!(path_data_within(b"M0 0 L1 1 L2 2", &mut out, &mut left), Ok(())));
        assert_eq!(left, 0);
        let mut left = 2;
        assert!(matches!(path_data_within(b"M0 0 L1 1 L2 2", &mut out, &mut left), Err(PathStop::TooMany)));
    }
}
