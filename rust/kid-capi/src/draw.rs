//! The C entry points of what draws with a formula and its paths (`include/kid/kid_draw.h`): a shape turned in space,
//! pushed back to a solid, an item put somewhere, a picture grown by rules, things that fall, and what a text draws.
//!
//! Paths and lines of straight pieces cross as kid_curve.h says. A pose is six numbers (spin, tip, roll, scale, depth,
//! distance), a light three (x, y, z), a matrix six (a, b, c, d, tx, ty).

use std::ffi::c_void;
use std::panic::{self, AssertUnwindSafe};

use kid_formula::curve::Pt;
use kid_formula::{grow, particles, picture, place, solid, turn};

use crate::answer::{KidAnswer, answered, array_arg};
use crate::curve::{KidPaths, UNREADABLE, lists, paths_of, put_lines, put_paths, with_paths};
use crate::{bytes_arg, put, quiet_panics};

/// How near a fit keeps to its curve, for a picture `width` by `height`: the caller's function.
pub type KidDrawTolerance = Option<unsafe extern "C" fn(context: *mut c_void, width: f64, height: f64) -> f64>;

/// What `work` gives; `otherwise` when it faults.
fn guarded<T>(otherwise: T, work: impl FnOnce() -> T) -> T {
    quiet_panics();
    panic::catch_unwind(AssertUnwindSafe(work)).unwrap_or(otherwise)
}

/// The caller's six numbers as a pose; a pose that turns nothing when there are none.
///
/// # Safety
/// six must be null or point to six readable numbers.
unsafe fn pose_arg(six: *const [f64; 6]) -> turn::Pose {
    // SAFETY: by the contract above.
    match unsafe { six.as_ref() } {
        Some(&[spin, tip, roll, scale, depth, distance]) => turn::Pose { spin, tip, roll, scale, depth, distance },
        None => turn::Pose::default(),
    }
}

/// The caller's six numbers as a matrix; one that moves nothing when there are none.
///
/// # Safety
/// six must be null or point to six readable numbers.
unsafe fn matrix_arg(six: *const [f64; 6]) -> place::Matrix {
    // SAFETY: by the contract above.
    match unsafe { six.as_ref() } {
        Some(&[a, b, c, d, tx, ty]) => place::Matrix { a, b, c, d, tx, ty },
        None => place::Matrix::default(),
    }
}

/// A flat shape held as a pose says and seen. The answer: yes or why not, and the paths (none on a "no").
///
/// # Safety
/// flat as kid_curve's paths; pose must be null or point to six readable numbers.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_turn(flat: *const KidPaths, middle_x: f64, middle_y: f64, pose: *const [f64; 6], tolerance: f64, most_knots: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (flat, pose) = unsafe { (lists(flat), pose_arg(pose)) };
    answered(|| {
        let Some(flat) = paths_of(flat) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut made = Vec::new();
        let outcome = turn::turn(&flat, middle_x, middle_y, &pose, tolerance, most_knots, &mut made);
        with_paths(outcome, &made)
    })
}

/// Where the eye sees one place of a flat shape, written through seen_x and seen_y - and, where it is given, how far the
/// place stands toward the eye through to_eye. 1 when the place is seen. What the three hold is left as it was when the
/// place is at the eye or behind it.
///
/// # Safety
/// pose must be null or point to six readable numbers; seen_x and seen_y must each point to a writable number; to_eye
/// must be null or point to one.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_turn_see(pose: *const [f64; 6], middle_x: f64, middle_y: f64, x: f64, y: f64, depth: f64, seen_x: *mut f64, seen_y: *mut f64, to_eye: *mut f64) -> i32 {
    // SAFETY: passed on from the caller's contract.
    let (pose, seen_x, seen_y, to_eye) = unsafe { (pose_arg(pose), seen_x.as_mut(), seen_y.as_mut(), to_eye.as_mut()) };
    let (Some(seen_x), Some(seen_y)) = (seen_x, seen_y) else {
        return 0;
    };
    guarded(0, || {
        let mut seen = Pt::new(*seen_x, *seen_y);
        let is_seen = turn::see(&pose, middle_x, middle_y, x, y, depth, &mut seen, to_eye);
        *seen_x = seen.x;
        *seen_y = seen.y;
        i32::from(is_seen)
    })
}

/// Which way a direction of a flat shape's own space points once the shape is held as a pose says: three numbers.
///
/// # Safety
/// pose must be null or point to six readable numbers; out must be null or point to three writable numbers.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_turn_point(pose: *const [f64; 6], x: f64, y: f64, z: f64, out: *mut [f64; 3]) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        let pose = pose_arg(pose);
        let (to_x, to_y, to_z) = guarded((f64::NAN, f64::NAN, f64::NAN), || turn::point(&pose, x, y, z));
        put(out, [to_x, to_y, to_z]);
    }
}

/// A flat shape pushed back to a solid and seen. The answer: yes or why not; on a yes the whole numbers are how many
/// parts and then, for each part, 1 when it is the face and its paths - the real numbers each part's shade, how far it
/// stands toward the eye, and its paths' numbers.
///
/// # Safety
/// flat as kid_curve's paths; pose must be null or point to six readable numbers, light to three.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_solid(
    flat: *const KidPaths,
    middle_x: f64,
    middle_y: f64,
    pose: *const [f64; 6],
    thick: f64,
    light: *const [f64; 3],
    tolerance: f64,
    most_parts: usize,
) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (flat, pose, light) = unsafe { (lists(flat), pose_arg(pose), light.as_ref()) };
    answered(|| {
        let Some(flat) = paths_of(flat) else {
            return KidAnswer::no(UNREADABLE);
        };
        let light = light.map_or_else(solid::Light::default, |&[x, y, z]| solid::Light { x, y, z });
        let mut parts = Vec::new();
        match solid::solid(&flat, middle_x, middle_y, &pose, thick, &light, tolerance, most_parts, &mut parts) {
            Ok(()) => {
                let mut answer = KidAnswer::yes();
                answer.count(parts.len());
                for part in &parts {
                    answer.flag(part.face).real(part.shade).real(part.to_eye);
                    put_paths(&mut answer, &part.paths);
                }
                answer
            }
            Err(why) => KidAnswer::no(why),
        }
    })
}

/// A wall's tint in percent from its shade.
#[unsafe(no_mangle)]
pub extern "C" fn kid_solid_tint(shade: f64, dark: f64, lit: f64) -> f64 {
    guarded(f64::NAN, || solid::tint(shade, dark, lit))
}

/// A matrix turned about a point of it and that point put somewhere else: six numbers.
///
/// # Safety
/// home must be null or point to six readable numbers; out must be null or point to six writable ones.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_place_placed(home: *const [f64; 6], home_x: f64, home_y: f64, x: f64, y: f64, turn: f64, out: *mut [f64; 6]) {
    // SAFETY: passed on from the caller's contract.
    unsafe {
        let home = matrix_arg(home);
        let m = guarded(home, || place::placed(&home, home_x, home_y, x, y, turn));
        put(out, [m.a, m.b, m.c, m.d, m.tx, m.ty]);
    }
}

/// The turn a matrix shows, in degrees.
///
/// # Safety
/// matrix must be null or point to six readable numbers.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_place_turn_of(matrix: *const [f64; 6]) -> f64 {
    // SAFETY: passed on from the caller's contract.
    let matrix = unsafe { matrix_arg(matrix) };
    guarded(f64::NAN, || place::turn_of(&matrix))
}

/// A matrix as a label keeps it. The answer: text 0.
///
/// # Safety
/// matrix must be null or point to six readable numbers.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_place_pack(matrix: *const [f64; 6]) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let matrix = unsafe { matrix_arg(matrix) };
    answered(|| {
        let mut answer = KidAnswer::yes();
        answer.text(place::pack(&matrix));
        answer
    })
}

/// What kid_place_pack wrote, read back. The answer: yes with the matrix's six numbers - no for any other text.
///
/// # Safety
/// text must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_place_unpack(text: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let text = unsafe { bytes_arg(text, size) };
    answered(|| match place::unpack(text) {
        Some(m) => {
            let mut answer = KidAnswer::yes();
            answer.real(m.a).real(m.b).real(m.c).real(m.d).real(m.tx).real(m.ty);
            answer
        }
        None => KidAnswer::no(&b"the text is none that holds a matrix"[..]),
    })
}

/// Which piece each of an item's paths belongs to. The answer: a whole number a path - the number of the path its piece
/// is named by.
///
/// # Safety
/// paths as kid_curve's paths.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_place_pieces(paths: *const KidPaths) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let paths = unsafe { lists(paths) };
    answered(|| {
        let Some(paths) = paths_of(paths) else {
            return KidAnswer::no(UNREADABLE);
        };
        let mut answer = KidAnswer::yes();
        for piece in place::pieces(&paths) {
            answer.count(piece);
        }
        answer
    })
}

/// The paths of one piece turned about a point and that point put somewhere else. The answer: yes with all the paths as
/// they then are - no, and nothing moved, for a frame squashed flat or a piece_of that is not as long as the paths.
///
/// # Safety
/// paths as kid_curve's paths; piece_of must be null or point to count readable numbers; inner_to_pasteboard must be
/// null or point to six readable numbers.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_place_move_piece(
    paths: *const KidPaths,
    piece_of: *const usize,
    count: usize,
    piece: usize,
    inner_to_pasteboard: *const [f64; 6],
    home_x: f64,
    home_y: f64,
    x: f64,
    y: f64,
    turn: f64,
) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (paths, piece_of, matrix) = unsafe { (lists(paths), array_arg(piece_of, count), matrix_arg(inner_to_pasteboard)) };
    answered(|| {
        let Some(mut paths) = paths_of(paths) else {
            return KidAnswer::no(UNREADABLE);
        };
        if !place::move_piece(&mut paths, piece_of, piece, &matrix, home_x, home_y, x, y, turn) {
            return KidAnswer::no(&b"nothing was moved"[..]);
        }
        with_paths(Ok(()), &paths)
    })
}

/// Whether a text is rules and no formula. 1 when it is.
///
/// # Safety
/// utf8 must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_grow_is_rules(utf8: *const u8, size: usize) -> i32 {
    // SAFETY: passed on from the caller's contract.
    let utf8 = unsafe { bytes_arg(utf8, size) };
    guarded(0, || i32::from(grow::is_rules(utf8)))
}

/// The picture rules grow. The answer: yes or why not; whole numbers 0 and 1 are the fold and (1 or 0) the mirror the
/// rules' values give - either way - and the lines grown follow them (none on a "no").
///
/// # Safety
/// utf8 must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_grow(utf8: *const u8, size: usize, most_points: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let utf8 = unsafe { bytes_arg(utf8, size) };
    answered(|| {
        let mut grown = Vec::new();
        let (mut fold, mut mirror) = (1, false);
        let outcome = grow::grow(utf8, most_points, &mut grown, &mut fold, &mut mirror);
        let mut answer = KidAnswer::of(outcome.err());
        answer.int(fold).flag(mirror);
        put_lines(&mut answer, &grown);
        answer
    })
}

/// Where things are some seconds after they were let go. A thing is six numbers (x, y, w, h, 1 when it has a floor of
/// its own, that floor's height), the room four (the floor, the left wall, the right wall, 1 when the things are kept to
/// their place sideways). The answer: yes with three real numbers a thing (x, y, the angle) - or why not.
///
/// # Safety
/// bodies must be null or point to count times six readable numbers; rules to size readable bytes; room must be null or
/// point to four readable numbers.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_particles_at(bodies: *const [f64; 6], count: usize, rules: *const u8, size: usize, room: *const [f64; 4], time: f64) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (bodies, rules, room) = unsafe { (array_arg(bodies, count), bytes_arg(rules, size), room.as_ref()) };
    answered(|| {
        let bodies: Vec<particles::Body> = bodies.iter().map(|&[x, y, w, h, has_ground, ground]| particles::Body { x, y, w, h, has_ground: has_ground != 0.0, ground }).collect();
        let room = room.map_or_else(particles::Room::default, |&[floor, left, right, keep_x]| particles::Room { floor, left, right, keep_x: keep_x != 0.0 });
        match particles::at(&bodies, rules, &room, time) {
            Ok(poses) => {
                let mut answer = KidAnswer::yes();
                for pose in poses {
                    answer.real(pose.x).real(pose.y).real(pose.angle);
                }
                answer
            }
            Err(why) => KidAnswer::no(why),
        }
    })
}

/// What a text draws, in `levels` steps of depth (0 is taken as 1). The tolerance is the caller's function, called back
/// with its context as kid_curve.h says of such functions. The answer: yes or why not; on a yes the whole numbers are
/// how many levels and each level's paths, one after another.
///
/// # Safety
/// utf8 must be null or point to size readable bytes; tolerance must be a function that may be called with context
/// until this returns.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_picture_draw(utf8: *const u8, size: usize, tolerance: KidDrawTolerance, context: *mut c_void, most_knots: usize, levels: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let utf8 = unsafe { bytes_arg(utf8, size) };
    answered(|| {
        let Some(tolerance) = tolerance else {
            return KidAnswer::no(&b"no function was given to the Rust part"[..]);
        };
        if levels > 10_000 {
            return KidAnswer::no(&b"a picture is drawn in 10000 steps of depth at the most"[..]);
        }
        let mut drawn = vec![Vec::new(); levels.max(1)];
        // SAFETY: the caller's function is called as its declaration says, with its own context.
        let mut near = |width: f64, height: f64| unsafe { tolerance(context, width, height) };
        match picture::draw_levels(utf8, &mut near, most_knots, &mut drawn) {
            Ok(()) => {
                let mut answer = KidAnswer::yes();
                answer.count(drawn.len());
                for level in &drawn {
                    put_paths(&mut answer, level);
                }
                answer
            }
            Err(why) => KidAnswer::no(why),
        }
    })
}
