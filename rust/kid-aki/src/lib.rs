//! The aki of a composed character (text.kesAki): how much space InDesign set before and after a character's body in a
//! composed line, as a percentage of the em along the line - with what tracking, kerning and tsume account for taken off.
//!
//! Nothing here talks to InDesign: the plug-in's KIDMCPAki.cpp reads a line's glyphs from the wax and the font, and the
//! attributes in force, into `Glyph`s, and this works out each one's two sides. The arithmetic was measured on InDesign 21
//! (2026-12-10 and 11):
//!   before = the wax's offset from the selection's start to where the glyph is drawn + the empty part of the advance
//!            before the body + what tsume took off before it
//!   after  = the selection width - that offset - the glyph's advance + the empty part after the body + what tsume took
//!            off after it - tracking - kerning
//! Tsume takes its ratio of the gap between the body and the ink on each side. A side Metrics kerning moved a Japanese
//! character on is the space as set, the move in it (`metrics_moved`): no interface gives the move apart.
//!
//! No unsafe code, no other crate.

#![forbid(unsafe_code)]

/// One composed glyph, the one glyph of one character, with what stands round it. Lengths are points along the line.
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Glyph {
    /// The wax's selection width of the character.
    pub selection: f64,
    /// From the selection's start to where the glyph is drawn (negative: drawn before the selection starts).
    pub offset: f64,
    /// The glyph's own advance along the line, in the run's font at its size and scale.
    pub advance: f64,
    /// The em along the line: the point size times the horizontal scale (a vertical line: the vertical scale).
    pub em: f64,
    /// The part of the advance before and after the body that is empty, as fractions of the em (a corner bracket's 0.5).
    pub empty_before: f64,
    pub empty_after: f64,
    /// Where the ink starts and ends along the line, from the glyph's origin.
    pub ink_from: f64,
    pub ink_to: f64,
    /// The tsume ratio, 0 to 1.
    pub tsume: f64,
    /// Tracking after the glyph, in points.
    pub track: f64,
    /// Kerning after the glyph - set by hand or by the kerning method - in points.
    pub kern: f64,
    /// False where the character's aki cannot be told at all: laid out nowhere, not one glyph for one character,
    /// proportional metrics, ruby's base, warichu, tatechuyoko.
    pub told: bool,
    /// The character's kerning method is Metrics.
    pub metrics: bool,
    /// The character's mojikumi class is a Roman one (`is_roman_class`).
    pub roman: bool,
}

/// A character's two sides, as percentages of its em rounded to two places; None where it cannot be told.
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Aki {
    pub before: Option<f64>,
    pub after: Option<f64>,
}

/// The mojikumi classes (IMojikumiTable.h's kJIS_...) of Roman characters: a space, letters, figures, a Roman comma,
/// period and parentheses.
pub fn is_roman_class(class: i32) -> bool {
    matches!(class, 17 | 18 | 25 | 30 | 31 | 34 | 35)
}

/// The empty part of a full-width glyph's advance before and after its body, as fractions of the em, by its mojikumi
/// class - for a font that holds no CID tsume data for the glyph: opening brackets the half before, closing brackets,
/// the period and the comma the half after, middle dots and the colon a quarter each side, any other class none.
pub fn body_by_class(class: i32) -> (f64, f64) {
    match class {
        1 | 19 | 26 | 27 => (0.5, 0.0),
        2 | 6 | 20 | 21 | 28 | 29 => (0.0, 0.5),
        5 | 32 => (0.25, 0.25),
        _ => (0.0, 0.0),
    }
}

/// Whether Metrics kerning moved the characters on the gap after `first` by amounts no interface gives back - a gap a
/// Japanese character takes part in (measured: IPairKernDict, the font's kern lookups and the DOM's kerningValue answer 0
/// there, or 0.2 pt where the wax shows 3.4). Kozuka Mincho Pr6N by Metrics (2026-12-17): an opening bracket's empty half
/// nearly gone, kanji and kana 0.2 to 3.4 pt closer - the move is in the wax's widths and offsets, so the side is the space
/// as set with no kern taken off. Before 2026-12-17 such a side was NOTHING: every Japanese side of a document under the
/// English edition's default (Metrics) told nothing. `second` None: the line's end.
pub fn metrics_moved(first: &Glyph, second: Option<&Glyph>) -> bool {
    first.metrics && (!first.roman || second.is_some_and(|b| !b.roman))
}

/// Two places, and no negative zero.
fn rounded(percent: f64) -> f64 {
    let r = (percent * 100.0).round() / 100.0;
    if r == 0.0 { 0.0 } else { r }
}

/// One glyph's two sides by its own measures alone (the neighbours are `line`'s business); None for both where it
/// cannot be told.
pub fn aki_of(g: &Glyph) -> Aki {
    let finite = [g.selection, g.offset, g.advance, g.em, g.empty_before, g.empty_after, g.ink_from, g.ink_to, g.tsume, g.track, g.kern]
        .iter()
        .all(|v| v.is_finite());
    // Tsume on a glyph with no ink (a full-width space) was never measured.
    if !g.told || !finite || g.em <= 0.0 || (g.tsume > 0.0 && g.ink_from >= g.ink_to) {
        return Aki::default();
    }
    let body_from = g.empty_before * g.em;
    let body_to = g.advance - g.empty_after * g.em;
    let tsume_before = g.tsume * (g.ink_from - body_from).max(0.0);
    let tsume_after = g.tsume * (body_to - g.ink_to).max(0.0);
    let before = g.offset + body_from + tsume_before;
    let after = g.selection - g.offset - g.advance + g.empty_after * g.em + tsume_after - g.track - g.kern;
    Aki { before: Some(rounded(before / g.em * 100.0)), after: Some(rounded(after / g.em * 100.0)) }
}

/// The glyphs of one composed line, in order: each one's two sides - a gap Metrics kerning moved Japanese characters on
/// as set, the kern no reader gives not taken off.
pub fn line(glyphs: &[Glyph]) -> Vec<Aki> {
    (0..glyphs.len())
        .map(|i| {
            let g = &glyphs[i];
            if metrics_moved(g, glyphs.get(i + 1)) {
                aki_of(&Glyph { kern: 0.0, ..*g })
            } else {
                aki_of(g)
            }
        })
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A glyph of 20 pt Kozuka Mincho as measured, full-width, no tsume, tracking or kerning.
    fn g(selection: f64, offset: f64) -> Glyph {
        Glyph { selection, offset, advance: 20.0, em: 20.0, ink_from: 1.0, ink_to: 19.0, told: true, roman: false, ..Glyph::default() }
    }

    fn both(a: Aki) -> (Option<f64>, Option<f64>) {
        (a.before, a.after)
    }

    #[test]
    fn plain_line_of_2026_12_10() {
        // A Japanese line at 20 pt (kana in corner brackets, a comma, kana, a full stop, kana in parentheses, "ABC", kanji): an opening bracket at the line's start, a closing one before a
        // comma, the comma's half em after, a quarter before a kanji after Roman letters.
        let open = Glyph { empty_before: 0.5, ..g(10.0, -10.0) };
        assert_eq!(both(aki_of(&open)), (Some(0.0), Some(0.0)));
        let close = Glyph { empty_after: 0.5, ..g(10.0, 0.0) };
        assert_eq!(both(aki_of(&close)), (Some(0.0), Some(0.0)));
        let comma = Glyph { empty_after: 0.5, ..g(20.0, 0.0) };
        assert_eq!(both(aki_of(&comma)), (Some(0.0), Some(50.0)));
        let kanji = g(25.0, 5.0);
        assert_eq!(both(aki_of(&kanji)), (Some(25.0), Some(0.0)));
    }

    #[test]
    fn tracking_is_taken_off() {
        // tracking 100 at 20 pt: 2 pt after every glyph.
        let a = Glyph { track: 2.0, ..g(22.0, 0.0) };
        assert_eq!(both(aki_of(&a)), (Some(0.0), Some(0.0)));
    }

    #[test]
    fn horizontal_scale_tracking_and_kerning() {
        // horizontal scale 50%, tracking 100, kern 200 after the second: the em is 10.
        let half = |selection: f64| Glyph { advance: 10.0, em: 10.0, track: 1.0, ..g(selection, 0.0) };
        assert_eq!(both(aki_of(&half(11.0))), (Some(0.0), Some(0.0)));
        assert_eq!(both(aki_of(&Glyph { kern: 2.0, ..half(13.0) })), (Some(0.0), Some(0.0)));
        // a quarter of the em before the Roman letters
        assert_eq!(both(aki_of(&half(13.5))), (Some(0.0), Some(25.0)));
    }

    #[test]
    fn tsume_is_taken_off_both_sides() {
        // tsume 0.5: a kana (U+3042) inked 1.84..18.14 drawn 0.92 early and 0.93 short.
        let a = Glyph { tsume: 0.5, ink_from: 1.84, ink_to: 18.14, ..g(18.15, -0.92) };
        assert_eq!(both(aki_of(&a)), (Some(0.0), Some(0.0)));
        // an opening bracket at the line's start: the empty half gone, and tsume's share of the gap to its ink.
        let open = Glyph { tsume: 0.5, empty_before: 0.5, ink_from: 12.66, ink_to: 19.26, ..g(8.30, -11.33) };
        assert_eq!(both(aki_of(&open)), (Some(0.0), Some(0.0)));
    }

    #[test]
    fn vertical_tsume_brackets() {
        // vertical, tsume 0.5, ink along the line from the vertical font: half an em before the opening bracket, half
        // after the closing one.
        let open = Glyph { tsume: 0.5, empty_before: 0.5, ink_from: 12.66, ink_to: 19.26, ..g(18.30, -1.33) };
        assert_eq!(both(aki_of(&open)), (Some(50.0), Some(0.0)));
        let close = Glyph { tsume: 0.5, empty_after: 0.5, ink_from: 0.74, ink_to: 7.34, ..g(18.30, -0.37) };
        assert_eq!(both(aki_of(&close)), (Some(0.0), Some(50.0)));
    }

    #[test]
    fn kerning_by_metrics_between_roman_letters() {
        // Kozuka's "AV" by Metrics: -1 pt, as IPairKernDict gives it.
        let a = Glyph { advance: 12.92, kern: -1.0, metrics: true, roman: true, ..g(11.92, 0.0) };
        let v = Glyph { advance: 13.36, kern: -0.4, metrics: true, roman: true, ..g(12.96, 0.0) };
        let out = line(&[a, v]);
        assert_eq!(both(out[0]), (Some(0.0), Some(0.0)));
        assert_eq!(both(out[1]), (Some(0.0), Some(0.0)));
    }

    #[test]
    fn metrics_beside_japanese_is_the_space_as_set() {
        // Kozuka Mincho Pr6N at 20 pt by Metrics (2026-12-17, each also set by None): InDesign moves Japanese characters - an
        // opening bracket's empty half nearly gone, a kanji 0.6 pt closer - and no pair-kern reader says how much
        // (IPairKernDict gave 0, and 0.2 pt after a katakana that moved 3.4). The side is the space as set, the move in it.
        let open = Glyph { metrics: true, empty_before: 0.5, ..g(9.4, -9.6) };
        let hi = Glyph { metrics: true, ..g(19.4, 0.0) };
        let su = Glyph { metrics: true, kern: 0.2, ..g(16.6, 0.0) };
        let out = line(&[open, hi, su]);
        assert_eq!(both(out[0]), (Some(2.0), Some(-5.0)));
        assert_eq!(both(out[1]), (Some(0.0), Some(-3.0)));
        assert_eq!(both(out[2]), (Some(0.0), Some(-17.0)));
        // the same bracket by None
        let open = Glyph { empty_before: 0.5, ..g(20.0, 0.0) };
        assert_eq!(both(line(&[open, g(20.0, 0.0)])[0]), (Some(50.0), Some(0.0)));
        // a Roman letter by Metrics before a kana: the space as set, whatever IPairKernDict says of the pair
        let a = Glyph { advance: 12.92, kern: -0.5, metrics: true, roman: true, ..g(12.92, 0.0) };
        let ka = g(20.0, 0.0);
        let out = line(&[a, ka, ka]);
        assert_eq!(both(out[0]), (Some(0.0), Some(0.0)));
        assert_eq!(both(out[1]), (Some(0.0), Some(0.0)));
        assert_eq!(both(out[2]), (Some(0.0), Some(0.0)));
        // a kana set otherwise before a Roman letter by Metrics
        let out = line(&[ka, a]);
        assert_eq!(both(out[0]), (Some(0.0), Some(0.0)));
    }

    #[test]
    fn what_cannot_be_told() {
        assert_eq!(aki_of(&Glyph { told: false, ..g(20.0, 0.0) }), Aki::default());
        // tsume on a glyph with no ink
        assert_eq!(aki_of(&Glyph { tsume: 0.5, ink_from: 0.0, ink_to: 0.0, ..g(20.0, 0.0) }), Aki::default());
        assert_eq!(aki_of(&Glyph { em: 0.0, ..g(20.0, 0.0) }), Aki::default());
        assert_eq!(aki_of(&Glyph { selection: f64::NAN, ..g(20.0, 0.0) }), Aki::default());
    }

    #[test]
    fn no_negative_zero_and_two_places() {
        let a = aki_of(&g(20.0 - 1e-9, 0.0));
        assert_eq!(a.after, Some(0.0));
        assert!(a.after.unwrap().is_sign_positive());
        assert_eq!(aki_of(&g(22.3456, 0.0)).after, Some(11.73));
    }

    #[test]
    fn bodies_by_class() {
        assert_eq!(body_by_class(26), (0.5, 0.0));
        assert_eq!(body_by_class(21), (0.0, 0.5));
        assert_eq!(body_by_class(5), (0.25, 0.25));
        assert_eq!(body_by_class(32), (0.25, 0.25));
        assert_eq!(body_by_class(11), (0.0, 0.0));
        assert!(is_roman_class(18) && is_roman_class(17) && !is_roman_class(11) && !is_roman_class(12));
    }
}
