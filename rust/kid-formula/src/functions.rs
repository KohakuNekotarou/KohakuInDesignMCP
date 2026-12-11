//! The functions a formula may call, and a number as words say it.

use std::f64::consts::PI;

pub(crate) const NAN: f64 = f64::NAN;

/// The functions, by their place in FUNCTIONS.
#[allow(clippy::enum_variant_names)]
#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(i32)]
pub(crate) enum F {
    Sin,
    Cos,
    Tan,
    Asin,
    Acos,
    Atan,
    Atan2,
    Sinh,
    Cosh,
    Tanh,
    Exp,
    Ln,
    Log,
    Log10,
    Log2,
    Sqrt,
    Cbrt,
    Abs,
    Sign,
    Floor,
    Ceil,
    Round,
    Trunc,
    Frac,
    Mod,
    Min,
    Max,
    Pow,
    Hypot,
    Clamp,
    Lerp,
    Smoothstep,
    If,
    And,
    Or,
    Not,
    Gcd,
    Lcm,
    Deg,
    Rad,
    Noise,
    Rand,
    Tri,
    Square,
    Saw,
    Sec,
    Csc,
    Cot,
    Ease,
    EaseIn,
    EaseOut,
    Bounce,
    Elastic,
    Gamma,
    Zeta,
    ZetaRe,
    ZetaIm,
    HardyZ,
}

pub(crate) struct Function {
    pub(crate) name: &'static str,
    /// How many arguments.
    pub(crate) least: i32,
    pub(crate) most: i32,
    which: F,
}

const fn f(name: &'static str, least: i32, most: i32, which: F) -> Function {
    Function { name, least, most, which }
}

pub(crate) const FUNCTIONS: [Function; 58] = [
    f("sin", 1, 1, F::Sin),
    f("cos", 1, 1, F::Cos),
    f("tan", 1, 1, F::Tan),
    f("asin", 1, 1, F::Asin),
    f("acos", 1, 1, F::Acos),
    f("atan", 1, 2, F::Atan),
    f("atan2", 2, 2, F::Atan2),
    f("sinh", 1, 1, F::Sinh),
    f("cosh", 1, 1, F::Cosh),
    f("tanh", 1, 1, F::Tanh),
    f("exp", 1, 1, F::Exp),
    f("ln", 1, 1, F::Ln),
    f("log", 1, 1, F::Log),
    f("log10", 1, 1, F::Log10),
    f("log2", 1, 1, F::Log2),
    f("sqrt", 1, 1, F::Sqrt),
    f("cbrt", 1, 1, F::Cbrt),
    f("abs", 1, 1, F::Abs),
    f("sign", 1, 1, F::Sign),
    f("floor", 1, 1, F::Floor),
    f("ceil", 1, 1, F::Ceil),
    f("round", 1, 1, F::Round),
    f("trunc", 1, 1, F::Trunc),
    f("frac", 1, 1, F::Frac),
    f("mod", 2, 2, F::Mod),
    f("min", 2, 8, F::Min),
    f("max", 2, 8, F::Max),
    f("pow", 2, 2, F::Pow),
    f("hypot", 2, 2, F::Hypot),
    f("clamp", 3, 3, F::Clamp),
    f("lerp", 3, 3, F::Lerp),
    f("smoothstep", 3, 3, F::Smoothstep),
    f("if", 3, 3, F::If),
    f("and", 2, 2, F::And),
    f("or", 2, 2, F::Or),
    f("not", 1, 1, F::Not),
    f("gcd", 2, 2, F::Gcd),
    f("lcm", 2, 2, F::Lcm),
    f("deg", 1, 1, F::Deg),
    f("rad", 1, 1, F::Rad),
    f("noise", 1, 2, F::Noise),
    f("rand", 1, 1, F::Rand),
    f("tri", 1, 1, F::Tri),
    f("square", 1, 1, F::Square),
    f("saw", 1, 1, F::Saw),
    f("sec", 1, 1, F::Sec),
    f("csc", 1, 1, F::Csc),
    f("cot", 1, 1, F::Cot),
    // How a movement gets from 0 to 1 as its time does (an animation's): held to 0 before the time is 0 and to 1 after it
    // is 1.
    f("ease", 1, 1, F::Ease),
    f("easein", 1, 1, F::EaseIn),
    f("easeout", 1, 1, F::EaseOut),
    f("bounce", 1, 1, F::Bounce),
    f("elastic", 1, 1, F::Elastic),
    // (2026-12-02) The gamma function, and the Riemann zeta function - zeta(x) on the real line; zetare(s, t) and zetaim(s, t)
    // its real and imaginary parts at s + it (x = zetare(0.5, t), y = zetaim(0.5, t) is its critical line's spiral); hardyz(t)
    // Hardy's Z, real on that line, crossing 0 at the zeros (special.rs).
    f("gamma", 1, 1, F::Gamma),
    f("zeta", 1, 1, F::Zeta),
    f("zetare", 2, 2, F::ZetaRe),
    f("zetaim", 2, 2, F::ZetaIm),
    f("hardyz", 1, 1, F::HardyZ),
];

/// The function of that name: its place in FUNCTIONS.
pub(crate) fn function_called(name: &[u8]) -> Option<usize> {
    FUNCTIONS.iter().position(|function| function.name.as_bytes() == name)
}

/// The names that have a value before the formula gives any.
pub(crate) const CONSTANTS: [(&str, f64); 4] = [("pi", PI), ("e", std::f64::consts::E), ("tau", 2.0 * PI), ("phi", PHI)];

/// The golden ratio, to the digits the formula has always had it by.
#[allow(clippy::excessive_precision, clippy::approx_constant)]
const PHI: f64 = 1.61803398874989484820;

/// A number as C's printf writes it with %g: six figures, the shorter of the plain and the exponent's way, the zeros at
/// its end left out.
pub(crate) fn number(v: f64) -> String {
    percent_g(v, 6)
}

/// The same with `figures` of them (%.10g has ten).
pub(crate) fn percent_g(v: f64, figures: usize) -> String {
    if v.is_nan() {
        return if v.is_sign_negative() { "-nan(ind)" } else { "nan" }.to_owned();
    }
    let sign = if v.is_sign_negative() { "-" } else { "" };
    let a = v.abs();
    if a.is_infinite() {
        return format!("{sign}inf");
    }
    if a == 0.0 {
        return format!("{sign}0");
    }
    // The figures, as an exponent's way has them: where the first stands decides which way is written.
    let rounded = format!("{a:.*e}", figures - 1);
    let (mantissa, exponent) = rounded.split_once('e').unwrap_or((&rounded, "0"));
    let exponent: i32 = exponent.parse().unwrap_or(0);
    let trimmed = |digits: &str| -> String {
        if digits.contains('.') { digits.trim_end_matches('0').trim_end_matches('.').to_owned() } else { digits.to_owned() }
    };
    if exponent < -4 || exponent >= figures as i32 {
        return format!("{sign}{}e{}{:02}", trimmed(mantissa), if exponent < 0 { '-' } else { '+' }, exponent.abs());
    }
    let places = usize::try_from(figures as i32 - 1 - exponent).unwrap_or(0);
    format!("{sign}{}", trimmed(&format!("{a:.places$}")))
}

//----------------------------------------------------------------------------------------
// The functions that are not the C library's
//----------------------------------------------------------------------------------------

pub(crate) fn floored_mod(a: f64, b: f64) -> f64 {
    if b == 0.0 {
        return NAN;
    }
    a - b * (a / b).floor()
}

/// The larger of two as C++'s std::max gives it: the first, unless it is less than the second.
fn larger(a: f64, b: f64) -> f64 {
    if a < b { b } else { a }
}

/// Whole numbers only (a value within a billionth of one is that one).
fn whole(v: f64) -> Option<i64> {
    if !(v.abs() < 9.0e15) {
        return None;
    }
    let r = (v + 0.5).floor();
    if (v - r).abs() > 1.0e-9 * larger(1.0, v.abs()) {
        return None;
    }
    Some(r as i64)
}

fn gcd(a: f64, b: f64) -> f64 {
    let (Some(x), Some(y)) = (whole(a), whole(b)) else {
        return NAN;
    };
    let (mut x, mut y) = (x.abs(), y.abs());
    while y != 0 {
        let r = x % y;
        x = y;
        y = r;
    }
    x as f64
}

fn mix(mut h: u32) -> u32 {
    h ^= h >> 16;
    h = h.wrapping_mul(0x7feb_352d);
    h ^= h >> 15;
    h = h.wrapping_mul(0x846c_a68b);
    h ^= h >> 16;
    h
}

/// 0 to 1 (never 1), the same for the same n every time.
fn rand(n: f64) -> f64 {
    if !n.is_finite() {
        return NAN;
    }
    let bits = n.to_bits();
    let h = mix(bits as u32 ^ mix((bits >> 32) as u32));
    f64::from(h) / 4_294_967_296.0
}

/// The slope at a whole number of the line (i), for one-dimensional noise: -1 to 1.
fn slope(i: i64) -> f64 {
    let h = mix((i as u32).wrapping_mul(0x9e37_79b9).wrapping_add(0x85eb_ca6b));
    f64::from(h) / 2_147_483_648.0 - 1.0
}

fn fade(t: f64) -> f64 {
    t * t * t * (t * (t * 6.0 - 15.0) + 10.0)
}

/// Smooth noise along a line: 0 at every whole number, about -0.5 to 0.5 between, its slope and its curvature unbroken.
fn noise1(x: f64) -> f64 {
    if !(x.abs() < 1.0e12) {
        return NAN;
    }
    let f = x.floor();
    let i = f as i64;
    let t = x - f;
    let a = slope(i) * t;
    let b = slope(i + 1) * (t - 1.0);
    2.0 * (a + (b - a) * fade(t))
}

/// The direction at a corner of the grid, for two-dimensional noise.
fn corner(ix: i64, iy: i64) -> (f64, f64) {
    let h = mix((ix as u32).wrapping_mul(0x9e37_79b9) ^ mix((iy as u32).wrapping_mul(0x85eb_ca6b).wrapping_add(0x27d4_eb2f)));
    let angle = f64::from(h) / 4_294_967_296.0 * 2.0 * PI;
    (angle.cos(), angle.sin())
}

/// Smooth noise over a plane (Perlin's): 0 at every corner of the grid, about -1 to 1 between.
fn noise2(x: f64, y: f64) -> f64 {
    if !(x.abs() < 1.0e12) || !(y.abs() < 1.0e12) {
        return NAN;
    }
    let (fx, fy) = (x.floor(), y.floor());
    let (ix, iy) = (fx as i64, fy as i64);
    let (tx, ty) = (x - fx, y - fy);
    let mut v = [0.0f64; 4];
    for (c, slot) in v.iter_mut().enumerate() {
        let (cx, cy) = ((c & 1) as i64, (c >> 1) as i64);
        let (gx, gy) = corner(ix + cx, iy + cy);
        *slot = gx * (tx - cx as f64) + gy * (ty - cy as f64);
    }
    let (u, w) = (fade(tx), fade(ty));
    let low = v[0] + (v[1] - v[0]) * u;
    let high = v[2] + (v[3] - v[2]) * u;
    std::f64::consts::SQRT_2 * (low + (high - low) * w)
}

/// `a` to the power `b` - for ^ and pow() alike. A square is `a` times `a` (2026-12-02): one product, rounded once as
/// every product is. Windows' pow left the last digit off that at about one value in 600 (200 million measured - and the
/// product is the one rounded to the nearest), and took 41 ns to the product's 2: an equation of squares (x^2 + y^2 = 1)
/// is drawn in a third of the time it took. Every other power is pow's - a cube as two products is rounded twice, and
/// left pow's answer at one value in five.
pub(crate) fn power(a: f64, b: f64) -> f64 {
    if b == 2.0 { a * a } else { a.powf(b) }
}

/// The function at `which` of FUNCTIONS, of the values `a`.
pub(crate) fn call(which: usize, a: &[f64]) -> f64 {
    let Some(function) = FUNCTIONS.get(which) else {
        return NAN;
    };
    let count = a.len();
    // What a function reads past the values it was given is no number: the reader gives each at least its least.
    let a = |i: usize| a.get(i).copied().unwrap_or(NAN);
    match function.which {
        F::Sin => a(0).sin(),
        F::Cos => a(0).cos(),
        F::Tan => a(0).tan(),
        F::Asin => a(0).asin(),
        F::Acos => a(0).acos(),
        F::Atan => {
            if count == 2 {
                a(0).atan2(a(1))
            } else {
                a(0).atan()
            }
        }
        F::Atan2 => a(0).atan2(a(1)),
        F::Sinh => a(0).sinh(),
        F::Cosh => a(0).cosh(),
        F::Tanh => a(0).tanh(),
        F::Exp => a(0).exp(),
        F::Ln | F::Log => a(0).ln(),
        F::Log10 => a(0).log10(),
        F::Log2 => a(0).log2(),
        F::Sqrt => a(0).sqrt(),
        F::Cbrt => a(0).cbrt(),
        F::Abs => a(0).abs(),
        // 0 stays 0, NaN stays NaN
        F::Sign => {
            if a(0) > 0.0 {
                1.0
            } else if a(0) < 0.0 {
                -1.0
            } else {
                a(0)
            }
        }
        F::Floor => a(0).floor(),
        F::Ceil => a(0).ceil(),
        F::Round => (a(0) + 0.5).floor(),
        F::Trunc => a(0).trunc(),
        F::Frac => a(0) - a(0).floor(),
        F::Mod => floored_mod(a(0), a(1)),
        F::Min => {
            let mut m = a(0);
            for i in 1..count {
                m = if a(i) < m || a(i).is_nan() { a(i) } else { m };
            }
            m
        }
        F::Max => {
            let mut m = a(0);
            for i in 1..count {
                m = if a(i) > m || a(i).is_nan() { a(i) } else { m };
            }
            m
        }
        F::Pow => power(a(0), a(1)),
        F::Hypot => a(0).hypot(a(1)),
        F::Clamp => {
            if a(0) < a(1) {
                a(1)
            } else if a(0) > a(2) {
                a(2)
            } else {
                a(0)
            }
        }
        F::Lerp => a(0) + (a(1) - a(0)) * a(2),
        F::Smoothstep => {
            if a(0) == a(1) {
                return if a(2) < a(0) { 0.0 } else { 1.0 };
            }
            let t = (a(2) - a(0)) / (a(1) - a(0));
            let t = t.clamp(0.0, 1.0);
            t * t * (3.0 - 2.0 * t)
        }
        F::If => {
            if a(0).is_nan() {
                NAN
            } else if a(0) != 0.0 {
                a(1)
            } else {
                a(2)
            }
        }
        F::And => f64::from(a(0) != 0.0 && a(1) != 0.0),
        F::Or => f64::from(a(0) != 0.0 || a(1) != 0.0),
        F::Not => f64::from(a(0) == 0.0),
        F::Gcd => gcd(a(0), a(1)),
        F::Lcm => {
            let g = gcd(a(0), a(1));
            if g.is_nan() || g == 0.0 { g } else { (a(0) * a(1)).abs() / g }
        }
        F::Deg => a(0) * 180.0 / PI,
        F::Rad => a(0) * PI / 180.0,
        F::Noise => {
            if count == 2 {
                noise2(a(0), a(1))
            } else {
                noise1(a(0))
            }
        }
        F::Rand => rand(a(0)),
        F::Tri => 2.0 / PI * a(0).sin().asin(),
        F::Square => {
            let s = a(0).sin();
            if s > 0.0 {
                1.0
            } else if s < 0.0 {
                -1.0
            } else {
                s
            }
        }
        F::Saw => 2.0 * (a(0) / (2.0 * PI) - (a(0) / (2.0 * PI)).floor()) - 1.0,
        F::Sec => 1.0 / a(0).cos(),
        F::Csc => 1.0 / a(0).sin(),
        F::Cot => a(0).cos() / a(0).sin(),
        F::Gamma => crate::special::gamma(a(0)),
        F::Zeta => crate::special::zeta(a(0)),
        F::ZetaRe | F::ZetaIm => {
            let z = crate::special::zeta_c(crate::special::C { re: a(0), im: a(1) });
            if function.which == F::ZetaRe { z.re } else { z.im }
        }
        F::HardyZ => crate::special::hardy_z(a(0)),
        F::Ease | F::EaseIn | F::EaseOut | F::Bounce | F::Elastic => {
            if a(0).is_nan() {
                return NAN;
            }
            let mut t = if a(0) < 0.0 {
                0.0
            } else if a(0) > 1.0 {
                1.0
            } else {
                a(0)
            };
            match function.which {
                F::Ease => t * t * (3.0 - 2.0 * t),                       // slow at both ends
                F::EaseIn => t * t * t,                                   // slow to start
                F::EaseOut => 1.0 - (1.0 - t) * (1.0 - t) * (1.0 - t),    // slow to stop
                F::Bounce => {
                    // Arrives and bounces three times, each lower (Penner's ease-out bounce).
                    let (n, d) = (7.5625, 2.75);
                    if t < 1.0 / d {
                        return n * t * t;
                    }
                    if t < 2.0 / d {
                        t -= 1.5 / d;
                        return n * t * t + 0.75;
                    }
                    if t < 2.5 / d {
                        t -= 2.25 / d;
                        return n * t * t + 0.9375;
                    }
                    t -= 2.625 / d;
                    n * t * t + 0.984375
                }
                _ => {
                    // Overshoots and settles as a spring does (Penner's ease-out elastic).
                    if t == 0.0 || t == 1.0 {
                        return t;
                    }
                    // (The 2 is hidden from the compiler: it would make a power of a known 2 another function, and the
                    //  last bit of the answer with it.)
                    std::hint::black_box(2.0f64).powf(-10.0 * t) * ((t * 10.0 - 0.75) * (2.0 * PI / 3.0)).sin() + 1.0
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn numbers_as_percent_g() {
        assert_eq!(number(0.0), "0");
        assert_eq!(number(-0.0), "-0");
        assert_eq!(number(1.0), "1");
        assert_eq!(number(-2.5), "-2.5");
        assert_eq!(number(100000.0), "100000");
        assert_eq!(number(1000000.0), "1e+06");
        assert_eq!(number(999999.5), "1e+06");
        assert_eq!(number(123456.7), "123457");
        assert_eq!(number(0.0001), "0.0001");
        assert_eq!(number(0.00001234567), "1.23457e-05");
        assert_eq!(number(1.0 / 3.0), "0.333333");
        assert_eq!(number(1.5e300), "1.5e+300");
        assert_eq!(number(f64::INFINITY), "inf");
        assert_eq!(number(f64::NAN), "nan");
    }

    #[test]
    fn the_functions() {
        let of = |name: &str, a: &[f64]| call(function_called(name.as_bytes()).unwrap(), a);
        assert_eq!(of("mod", &[-1.0, 3.0]), 2.0);
        assert!(of("mod", &[1.0, 0.0]).is_nan());
        assert_eq!(of("gcd", &[12.0, 18.0]), 6.0);
        assert_eq!(of("lcm", &[4.0, 6.0]), 12.0);
        assert!(of("gcd", &[1.5, 2.0]).is_nan());
        assert_eq!(of("min", &[3.0, 1.0, 2.0]), 1.0);
        assert!(of("max", &[3.0, f64::NAN, 2.0]).is_nan());
        // (one that is not a number among them, wherever it stands, is the answer)
        assert!(of("max", &[f64::NAN, 3.0, 2.0]).is_nan());
        assert_eq!(of("round", &[2.5]), 3.0);
        assert_eq!(of("round", &[-2.5]), -2.0);
        assert_eq!(of("sign", &[-0.5]), -1.0);
        assert_eq!(of("if", &[1.0, 5.0, 6.0]), 5.0);
        assert_eq!(of("bounce", &[1.0]), 1.0);
        assert_eq!(of("elastic", &[0.0]), 0.0);
        assert_eq!(of("rand", &[1.0]), of("rand", &[1.0]));
        assert!((0.0..1.0).contains(&of("rand", &[7.0])));
        assert_eq!(of("noise", &[3.0]), 0.0);
        assert!((of("zeta", &[2.0]) - std::f64::consts::PI * std::f64::consts::PI / 6.0).abs() < 1e-14);
        assert!(of("zetare", &[0.5, 14.134725141734695]).abs() < 1e-10 && of("zetaim", &[0.5, 14.134725141734695]).abs() < 1e-10);
        assert!((of("gamma", &[5.0]) - 24.0).abs() < 1e-12);
        assert!(of("hardyz", &[14.0]) * of("hardyz", &[14.3]) < 0.0);
        assert_eq!(FUNCTIONS.len(), 58);
        assert!(FUNCTIONS.iter().enumerate().all(|(i, function)| function.which as usize == i));
    }
}
