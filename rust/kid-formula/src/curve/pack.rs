//! Paths as a number that changes when any knot does, and as text that reads back to the last bit.

use super::{Knot, Path, Pt};

const BASE64: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

fn fnv(h: &mut u64, bytes: &[u8]) {
    for &byte in bytes {
        *h ^= u64::from(byte);
        *h = h.wrapping_mul(1_099_511_628_211);
    }
}

fn six(knot: &Knot) -> [f64; 6] {
    [knot.into.x, knot.into.y, knot.at.x, knot.at.y, knot.out.x, knot.out.y]
}

/// A number that changes when any knot does (FNV-1a over every number, each path's closed mark and the counts).
pub fn hash(paths: &[Path]) -> u64 {
    let mut h: u64 = 14_695_981_039_346_656_037;
    fnv(&mut h, &(paths.len() as u64).to_le_bytes());
    for path in paths {
        fnv(&mut h, &[u8::from(path.closed)]);
        fnv(&mut h, &(path.knots.len() as u64).to_le_bytes());
        for knot in &path.knots {
            for value in six(knot) {
                fnv(&mut h, &value.to_le_bytes());
            }
        }
    }
    h
}

/// `paths` as text that unpack reads back to the last bit - for a label.
pub fn pack(paths: &[Path]) -> Vec<u8> {
    let mut bytes: Vec<u8> = Vec::new();
    bytes.extend_from_slice(b"KP1");
    bytes.extend_from_slice(&(paths.len() as u32).to_le_bytes());
    for path in paths {
        bytes.push(u8::from(path.closed));
        bytes.extend_from_slice(&(path.knots.len() as u32).to_le_bytes());
        for knot in &path.knots {
            bytes.extend_from_slice(&knot.kind.to_le_bytes());
            for value in six(knot) {
                bytes.extend_from_slice(&value.to_le_bytes());
            }
        }
    }
    let mut text = Vec::with_capacity(bytes.len().div_ceil(3) * 4);
    for chunk in bytes.chunks(3) {
        let left = chunk.len();
        let v = (u32::from(chunk[0]) << 16) | (u32::from(chunk.get(1).copied().unwrap_or(0)) << 8) | u32::from(chunk.get(2).copied().unwrap_or(0));
        text.push(BASE64[(v >> 18) as usize & 63]);
        text.push(BASE64[(v >> 12) as usize & 63]);
        text.push(if left > 1 { BASE64[(v >> 6) as usize & 63] } else { b'=' });
        text.push(if left > 2 { BASE64[v as usize & 63] } else { b'=' });
    }
    text
}

/// What pack wrote, read back. None when the text is none of pack's: not base64, cut short, a number that is none, or
/// something left over.
pub fn unpack(text: &[u8]) -> Option<Vec<Path>> {
    if !text.len().is_multiple_of(4) {
        return None;
    }
    let mut bytes: Vec<u8> = Vec::with_capacity(text.len() / 4 * 3);
    for (i, quad) in text.chunks(4).enumerate() {
        let last = (i + 1) * 4 == text.len();
        let mut v: u32 = 0;
        let mut pad = 0;
        for (k, &c) in quad.iter().enumerate() {
            if c == b'=' {
                if !last || k < 2 {
                    return None;
                }
                pad += 1;
                v <<= 6;
                continue;
            }
            if pad != 0 {
                return None;
            }
            v = (v << 6) | BASE64.iter().position(|&letter| letter == c)? as u32;
        }
        bytes.push((v >> 16) as u8);
        if pad < 2 {
            bytes.push((v >> 8) as u8);
        }
        if pad < 1 {
            bytes.push(v as u8);
        }
    }
    let mut at: usize = 0;
    let mut take = |n: usize| -> Option<&[u8]> {
        let taken = bytes.get(at..at.checked_add(n)?)?;
        at += n;
        Some(taken)
    };
    if take(3)? != b"KP1" {
        return None;
    }
    let count = u32::from_le_bytes(take(4)?.try_into().ok()?);
    if count > 100_000 {
        return None;
    }
    let mut paths = Vec::new();
    for _ in 0..count {
        let closed = take(1)?[0];
        if closed > 1 {
            return None;
        }
        let knots = u32::from_le_bytes(take(4)?.try_into().ok()?) as usize;
        let mut path = Path { knots: Vec::new(), closed: closed != 0 };
        // (Fifty-two bytes a knot: what is not there to be read is not made room for.)
        let rest = take(knots.checked_mul(52)?)?;
        for record in rest.as_chunks::<52>().0 {
            let kind = i32::from_le_bytes(record[..4].try_into().ok()?);
            let mut values = [0.0f64; 6];
            for (value, eight) in values.iter_mut().zip(record[4..].as_chunks::<8>().0) {
                *value = f64::from_le_bytes(*eight);
                if !value.is_finite() {
                    return None;
                }
            }
            path.knots.push(Knot { into: Pt::new(values[0], values[1]), at: Pt::new(values[2], values[3]), out: Pt::new(values[4], values[5]), kind });
        }
        paths.push(path);
    }
    if at != bytes.len() {
        return None;
    }
    Some(paths)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn packed_and_read_back() {
        let knot = |x: f64, kind: i32| Knot { into: Pt::new(x - 1.0, 0.5), at: Pt::new(x, 1.0 / 3.0), out: Pt::new(x + 1.0, -0.0), kind };
        let paths = vec![Path { knots: vec![knot(0.0, -1), knot(2.5, 7), knot(1e300, 0)], closed: true }, Path { knots: vec![knot(9.0, 3)], closed: false }, Path::default()];
        let text = pack(&paths);
        assert_eq!(unpack(&text), Some(paths.clone()));
        assert_ne!(hash(&paths), hash(&paths[..2]));
        assert_eq!(hash(&[]), {
            let mut h = 14_695_981_039_346_656_037u64;
            fnv(&mut h, &[0; 8]);
            h
        });
        assert_eq!(pack(&[]), b"S1AxAAAAAA==");
        assert_eq!(unpack(b"S1AxAAAAAA=="), Some(Vec::new()));
        for bad in [&b"S1AxAAAAAA="[..], b"S1AxAAAAAA=A", b"S1AyAAAAAA==", b"S1Ax AAAAA==", b"=1AxAAAAAA==", b"S1AxAAAAAAAA", b"S1AxAQAAAA=="] {
            assert_eq!(unpack(bad), None);
        }
        let mut cut = text.clone();
        cut.truncate(cut.len() - 4);
        assert_eq!(unpack(&cut), None);
    }
}
