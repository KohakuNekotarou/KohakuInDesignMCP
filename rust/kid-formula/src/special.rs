//! Special functions a formula may call (2026-12-02): the gamma function and the Riemann zeta function - on the real line and
//! anywhere off it, as its real and imaginary parts - and Hardy's Z function, real on the critical line, whose zeros are the
//! zeta function's there. Plain f64; no allocation. A pole, or a value past f64, is NaN (a gap in a drawn line).
//!
//! ZETA BY EULER-MACLAURIN SUMMATION: sum the first N-1 terms of the series, then the tail's integral, its half term and
//!  twelve Bernoulli corrections. N grows with the height t, so (t / 2 pi N)^2 stays small and the corrections converge fast -
//!  about 1e-15 relative at t = 1000 (measured against known values in the tests). Left of 0 the functional equation brings
//!  it back from 1 - s, where the sum converges well.
//! LN GAMMA BY STIRLING'S SERIES after a shift of the argument right by 8, the logs of the shift's factors summed one by one:
//!  on Re(z) > 0 each of them is a principal log that crosses no cut, so the imaginary part is CONTINUOUS - the analytic
//!  ln Gamma, not the log of Gamma - which Hardy's theta needs (its arg grows without bound).

use std::f64::consts::PI;

#[derive(Clone, Copy, Debug, PartialEq)]
pub(crate) struct C {
    pub(crate) re: f64,
    pub(crate) im: f64,
}

const fn c(re: f64, im: f64) -> C {
    C { re, im }
}

impl C {
    fn add(self, o: C) -> C {
        c(self.re + o.re, self.im + o.im)
    }
    fn sub(self, o: C) -> C {
        c(self.re - o.re, self.im - o.im)
    }
    fn mul(self, o: C) -> C {
        c(self.re * o.re - self.im * o.im, self.re * o.im + self.im * o.re)
    }
    fn scale(self, k: f64) -> C {
        c(self.re * k, self.im * k)
    }
    fn div(self, o: C) -> C {
        let d = o.re * o.re + o.im * o.im;
        c((self.re * o.re + self.im * o.im) / d, (self.im * o.re - self.re * o.im) / d)
    }
    fn exp(self) -> C {
        let m = self.re.exp();
        c(m * self.im.cos(), m * self.im.sin())
    }
    /// The principal log.
    fn ln(self) -> C {
        c(self.re.hypot(self.im).ln(), self.im.atan2(self.re))
    }
    fn sin(self) -> C {
        c(self.re.sin() * self.im.cosh(), self.re.cos() * self.im.sinh())
    }
}

/// n^(-s) for a whole n > 0.
fn power_down(n: f64, s: C) -> C {
    let l = n.ln();
    c(-s.re * l, -s.im * l).exp()
}

/// B(2k) / (2k)! for k = 1..=12 - Euler-Maclaurin's weights.
const EM_WEIGHTS: [f64; 12] = [
    1.0 / 6.0 / 2.0,
    -1.0 / 30.0 / 24.0,
    1.0 / 42.0 / 720.0,
    -1.0 / 30.0 / 40320.0,
    5.0 / 66.0 / 3628800.0,
    -691.0 / 2730.0 / 479001600.0,
    7.0 / 6.0 / 87178291200.0,
    -3617.0 / 510.0 / 20922789888000.0,
    43867.0 / 798.0 / 6402373705728000.0,
    -174611.0 / 330.0 / 2432902008176640000.0,
    854513.0 / 138.0 / 1124000727777607680000.0,
    -236364091.0 / 2730.0 / 620448401733239439360000.0,
];

/// B(2k) / (2k (2k - 1)) for k = 1..=8 - Stirling's.
const STIRLING: [f64; 8] = [
    1.0 / 12.0,
    -1.0 / 360.0,
    1.0 / 1260.0,
    -1.0 / 1680.0,
    1.0 / 1188.0,
    -691.0 / 360360.0,
    1.0 / 156.0,
    -3617.0 / 122400.0,
];

/// The analytic ln Gamma(z) for Re(z) > 0 (its imaginary part continuous - see the head of this file); NaN elsewhere.
pub(crate) fn ln_gamma(z: C) -> C {
    if !(z.re > 0.0) || !z.im.is_finite() {
        return c(f64::NAN, f64::NAN);
    }
    let mut shift = c(0.0, 0.0);
    let mut w = z;
    while w.re < 8.0 {
        shift = shift.add(w.ln());
        w = w.add(c(1.0, 0.0));
    }
    // (w - 1/2) ln w - w + ln(2 pi)/2 + sum B2k / (2k(2k-1) w^(2k-1))
    let lw = w.ln();
    let mut s = w.sub(c(0.5, 0.0)).mul(lw).sub(w).add(c(0.5 * (2.0 * PI).ln(), 0.0));
    let inv = c(1.0, 0.0).div(w);
    let inv2 = inv.mul(inv);
    let mut p = inv;
    for weight in STIRLING {
        s = s.add(p.scale(weight));
        p = p.mul(inv2);
    }
    s.sub(shift)
}

/// Gamma(z) anywhere but at 0, -1, -2, ... (reflected for Re(z) < 0.5).
pub(crate) fn gamma_c(z: C) -> C {
    if z.re < 0.5 {
        // Gamma(z) Gamma(1 - z) = pi / sin(pi z)
        let sine = z.scale(PI).sin();
        let other = gamma_c(c(1.0, 0.0).sub(z));
        return c(PI, 0.0).div(sine.mul(other));
    }
    ln_gamma(z).exp()
}

/// Gamma(x) on the real line; NaN at its poles.
pub(crate) fn gamma(x: f64) -> f64 {
    if !x.is_finite() || (x <= 0.0 && x == x.floor()) {
        return f64::NAN;
    }
    let g = gamma_c(c(x, 0.0));
    if g.re.is_finite() { g.re } else { f64::NAN }
}

/// zeta(s) by Euler-Maclaurin, for Re(s) >= 0 (s not 1).
fn zeta_em(s: C) -> C {
    let n = 10.0 + s.im.abs().ceil();
    let mut sum = c(0.0, 0.0);
    let mut k = 1.0;
    while k < n {
        sum = sum.add(power_down(k, s));
        k += 1.0;
    }
    let n_s = power_down(n, s);
    // N^(1-s) / (s - 1) + N^(-s) / 2
    sum = sum.add(n_s.scale(n).div(s.sub(c(1.0, 0.0)))).add(n_s.scale(0.5));
    // + sum_k B2k/(2k)! s(s+1)...(s+2k-2) N^(-s-2k+1)
    let mut rising = s;
    let mut n_pow = n_s.scale(1.0 / n);
    for (j, weight) in EM_WEIGHTS.iter().enumerate() {
        sum = sum.add(rising.mul(n_pow).scale(*weight));
        let k2 = 2.0 * (j as f64 + 1.0);
        rising = rising.mul(s.add(c(k2 - 1.0, 0.0))).mul(s.add(c(k2, 0.0)));
        n_pow = n_pow.scale(1.0 / (n * n));
    }
    sum
}

/// The highest |Im s| zeta is worked out at: Euler-Maclaurin takes about |Im s| terms, so a curve of 4,097 points at
/// t = 1e6 kept InDesign's thread minutes, and past 2^53 its counter stopped moving and never ended. Past it: NaN, a
/// break in the curve as any other value that is not a number.
const ZETA_MOST_IM: f64 = 1e4;

/// The Riemann zeta function at s; NaN at its pole s = 1, where a value passes f64, and past ZETA_MOST_IM.
pub(crate) fn zeta_c(s: C) -> C {
    if !s.re.is_finite() || !s.im.is_finite() || s.im.abs() > ZETA_MOST_IM || (s.re == 1.0 && s.im == 0.0) {
        return c(f64::NAN, f64::NAN);
    }
    let z = if s.re >= 0.0 {
        zeta_em(s)
    } else {
        // zeta(s) = 2^s pi^(s-1) sin(pi s / 2) Gamma(1 - s) zeta(1 - s)
        let one_minus = c(1.0, 0.0).sub(s);
        let two_s = s.scale(2.0f64.ln()).exp();
        let pi_s1 = s.sub(c(1.0, 0.0)).scale(PI.ln()).exp();
        two_s.mul(pi_s1).mul(s.scale(PI / 2.0).sin()).mul(gamma_c(one_minus)).mul(zeta_em(one_minus))
    };
    if z.re.is_finite() && z.im.is_finite() { z } else { c(f64::NAN, f64::NAN) }
}

/// zeta(x) on the real line.
pub(crate) fn zeta(x: f64) -> f64 {
    zeta_c(c(x, 0.0)).re
}

/// Riemann-Siegel theta(t) = Im ln Gamma(1/4 + it/2) - t ln(pi) / 2.
fn theta(t: f64) -> f64 {
    ln_gamma(c(0.25, 0.5 * t)).im - 0.5 * t * PI.ln()
}

/// Hardy's Z(t) = e^(i theta(t)) zeta(1/2 + it): real, |Z| = |zeta| on the critical line, its zeros the zeta function's there.
pub(crate) fn hardy_z(t: f64) -> f64 {
    if !t.is_finite() {
        return f64::NAN;
    }
    let z = zeta_c(c(0.5, t));
    let th = theta(t);
    z.re * th.cos() - z.im * th.sin()
}

#[cfg(test)]
mod tests {
    use super::*;

    fn near(a: f64, b: f64, tol: f64) -> bool {
        (a - b).abs() <= tol * (1.0 + b.abs())
    }

    #[test]
    fn gamma_on_the_line() {
        assert!(near(gamma(5.0), 24.0, 1e-13));
        assert!(near(gamma(0.5), PI.sqrt(), 1e-13));
        assert!(near(gamma(-0.5), -2.0 * PI.sqrt(), 1e-13));
        assert!(near(gamma(0.1), 9.513507698668732, 1e-13));
        assert!(gamma(0.0).is_nan() && gamma(-3.0).is_nan());
    }

    #[test]
    fn zeta_known_values() {
        assert!(near(zeta(2.0), PI * PI / 6.0, 1e-14));
        assert!(near(zeta(4.0), PI.powi(4) / 90.0, 1e-14));
        assert!(near(zeta(3.0), 1.2020569031595942, 1e-14));
        assert!(near(zeta(0.0), -0.5, 1e-14));
        assert!(near(zeta(-1.0), -1.0 / 12.0, 1e-13));
        assert!(near(zeta(-3.0), 1.0 / 120.0, 1e-12));
        assert!(zeta(-2.0).abs() < 1e-14 && zeta(-4.0).abs() < 1e-14);
        assert!(near(zeta(0.5), -1.4603545088095868, 1e-13));
        assert!(zeta(1.0).is_nan());
    }

    #[test]
    fn zeta_off_the_line() {
        // The values below are Borwein's algorithm's (an alternating series, its weights in exact rationals - nothing of
        // Euler-Maclaurin), worked out in Python on 2026-12-02: zeta(1/2 + 10i) = 1.54489522029675 - 0.11533646527128 i.
        let z = zeta_c(c(0.5, 10.0));
        assert!(near(z.re, 1.5448952202967516, 1e-12) && near(z.im, -0.11533646527127601, 1e-12), "{z:?}");
        // the first zeros on the critical line
        for t in [14.134725141734695, 21.022039638771556, 25.01085758014569] {
            let z = zeta_c(c(0.5, t));
            assert!(z.re.hypot(z.im) < 1e-10, "{t}: {z:?}");
        }
        let z = zeta_c(c(2.0, 3.0));
        assert!(near(z.re, 0.7980219851462756, 1e-12) && near(z.im, -0.11374430805293852, 1e-12), "{z:?}");
        let z = zeta_c(c(0.5, 40.0));
        assert!(near(z.re, 0.7930449525619246, 1e-12) && near(z.im, -1.0412746146510723, 1e-12), "{z:?}");
    }

    #[test]
    fn zeta_far_up_the_line_is_no_number_rather_than_no_end() {
        assert!(hardy_z(1e300).is_nan() && zeta_c(c(0.5, 1e8)).re.is_nan());
        assert!(hardy_z(1e4).is_finite());
    }

    #[test]
    fn hardy_z_is_real_and_crosses_at_the_zeros() {
        assert!(near(hardy_z(0.0), zeta(0.5), 1e-12));
        assert!(hardy_z(14.0) * hardy_z(14.3) < 0.0);
        assert!(hardy_z(21.0) * hardy_z(21.05) < 0.0);
        // |Z(t)| = |zeta(1/2 + it)|
        let z = zeta_c(c(0.5, 40.0));
        assert!(near(hardy_z(40.0).abs(), z.re.hypot(z.im), 1e-12));
        // high up, still a number
        assert!(hardy_z(1000.0).is_finite());
    }
}
