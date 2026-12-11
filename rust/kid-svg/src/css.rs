//! A small CSS reader: element, .class, #id and their compounds, comma lists; specificity, order and !important.

use std::collections::BTreeMap;
use std::rc::Rc;

use crate::MAX_RULES;
use crate::lex::{find, find_seq, is_space, lower, rfind_seq, starts_at, trim};
use crate::xml::Element;

/// One "name: value" of a declaration list (the name in lower case; `important` - it ended in !important).
#[derive(Clone, Debug, PartialEq, Eq)]
pub(crate) struct Declaration {
    pub(crate) name: Vec<u8>,
    pub(crate) value: Vec<u8>,
    pub(crate) important: bool,
}

/// "a:b; c:d" into its declarations.
pub(crate) fn declarations(text: &[u8]) -> Vec<Declaration> {
    let mut out = Vec::new();
    let mut start = 0;
    while start <= text.len() {
        let semi = find(text, b';', start).unwrap_or(text.len());
        let piece = &text[start..semi];
        if let Some(colon) = find(piece, b':', 0) {
            let name = lower(trim(&piece[..colon]));
            let mut value = trim(&piece[colon + 1..]);
            let mut important = false;
            let low = lower(value);
            if let Some(bang) = rfind_seq(&low, b"!important")
                && trim(&low[bang + 10..]).is_empty() {
                    important = true;
                    value = trim(&value[..bang]);
                }
            if !name.is_empty() {
                out.push(Declaration { name, value: value.to_vec(), important });
            }
        }
        start = semi + 1;
    }
    out
}

/// The words of an element's class attribute.
fn classes(e: &Element) -> Vec<&[u8]> {
    match e.attrs.get(b"class".as_slice()) {
        Some(value) => value.split(|&c| is_space(c)).filter(|word| !word.is_empty()).collect(),
        None => Vec::new(),
    }
}

type Pairs = Rc<Vec<(Vec<u8>, Vec<u8>)>>;

struct Rule {
    element: Vec<u8>,
    id: Vec<u8>,
    classes: Vec<Vec<u8>>,
    specificity: i32,
    order: usize,
    important: bool,
    /// The block's declarations of this importance - one list, shared by every selector of the block's list.
    decls: Pairs,
}

/// A style sheet's rules (the text of style elements). Selectors: *, element, .class, #id and their compounds
/// (rect.a.b#c), comma lists; a selector with a combinator, an attribute or a pseudo-class is skipped, and so is an
/// @-rule's block.
#[derive(Default)]
pub struct Sheet {
    rules: Vec<Rule>,
    full: bool,
}

impl Sheet {
    pub fn new() -> Self {
        Sheet::default()
    }

    /// How many rules it holds (a selector of a list is one; its !important declarations are one more).
    pub fn len(&self) -> usize {
        self.rules.len()
    }

    pub fn is_empty(&self) -> bool {
        self.rules.is_empty()
    }

    /// Whether a rule was left out because MAX_RULES were there already.
    pub fn is_full(&self) -> bool {
        self.full
    }

    pub fn add(&mut self, css_in: &[u8]) {
        // Comments out first.
        let mut css = Vec::with_capacity(css_in.len());
        let mut i = 0;
        while i < css_in.len() {
            if starts_at(css_in, i, b"/*") {
                match find_seq(css_in, b"*/", i + 2) {
                    Some(close) => {
                        i = close + 2;
                        continue;
                    }
                    None => break,
                }
            }
            css.push(css_in[i]);
            i += 1;
        }
        let css = css.as_slice();
        let mut i = 0;
        while i < css.len() {
            let Some(open) = find(css, b'{', i) else {
                break;
            };
            let selectors = trim(&css[i..open]);
            // The block: to its own closing brace, nested ones counted (an @-rule's).
            let mut depth = 0i64;
            let mut close = open;
            while close < css.len() {
                if css[close] == b'{' {
                    depth += 1;
                } else if css[close] == b'}' {
                    depth -= 1;
                    if depth == 0 {
                        break;
                    }
                }
                close += 1;
            }
            if close >= css.len() {
                break;
            }
            let body = &css[open + 1..close];
            i = close + 1;
            if selectors.is_empty() || selectors[0] == b'@' {
                continue;
            }
            let decls = declarations(body);
            let of_importance = |important: bool| -> Pairs {
                Rc::new(decls.iter().filter(|d| d.important == important).map(|d| (d.name.clone(), d.value.clone())).collect())
            };
            let by_importance = [of_importance(false), of_importance(true)];
            let mut s = 0;
            while s <= selectors.len() {
                let comma = find(selectors, b',', s).unwrap_or(selectors.len());
                let one = trim(&selectors[s..comma]);
                s = comma + 1;
                if one.is_empty() || one.iter().any(|&c| is_space(c) || matches!(c, b'>' | b'+' | b'~' | b'[' | b':')) {
                    continue;
                }
                let mut element = Vec::new();
                let mut id = Vec::new();
                let mut class_names = Vec::new();
                let mut specificity = 0;
                let mut k = 0;
                if one[0] == b'*' {
                    k = 1;
                } else if one[0] != b'.' && one[0] != b'#' {
                    while k < one.len() && one[k] != b'.' && one[k] != b'#' {
                        k += 1;
                    }
                    element = one[..k].to_vec();
                    specificity += 1;
                }
                while k < one.len() {
                    let kind = one[k];
                    k += 1;
                    let mut m = k;
                    while m < one.len() && one[m] != b'.' && one[m] != b'#' {
                        m += 1;
                    }
                    let name = one[k..m].to_vec();
                    if kind == b'#' {
                        id = name;
                        specificity += 100;
                    } else {
                        class_names.push(name);
                        specificity += 10;
                    }
                    k = m;
                }
                for (important, decls) in [false, true].into_iter().zip(&by_importance) {
                    if decls.is_empty() {
                        continue;
                    }
                    if self.rules.len() >= MAX_RULES {
                        self.full = true;
                        return;
                    }
                    self.rules.push(Rule {
                        element: element.clone(),
                        id: id.clone(),
                        classes: class_names.clone(),
                        specificity,
                        order: self.rules.len(),
                        important,
                        decls: Rc::clone(decls),
                    });
                }
            }
        }
    }

    /// The declarations of one importance that apply to `e`, weakest first (specificity, then order), written over
    /// `props`. The !important ones win over an element's style attribute, the others do not.
    pub(crate) fn apply(&self, e: &Element, props: &mut BTreeMap<Vec<u8>, Vec<u8>>, important: bool) {
        if self.rules.is_empty() {
            return;
        }
        let classes = classes(e);
        let id: &[u8] = e.attrs.get(b"id".as_slice()).map_or(&[], |v| v.as_slice());
        let mut matching: Vec<&Rule> = Vec::new();
        for r in &self.rules {
            if r.important != important {
                continue;
            }
            if !r.element.is_empty() && r.element != e.name {
                continue;
            }
            if !r.id.is_empty() && r.id != id {
                continue;
            }
            if r.classes.iter().all(|class| classes.contains(&class.as_slice())) {
                matching.push(r);
            }
        }
        matching.sort_by_key(|r| (r.specificity, r.order));
        for r in matching {
            for (name, value) in r.decls.iter() {
                props.insert(name.clone(), value.clone());
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn declarations_and_important() {
        let d = declarations(b" Fill : red ; stroke:blue !IMPORTANT;;x; :y; a:b:c");
        assert_eq!(d.len(), 3);
        assert_eq!((d[0].name.as_slice(), d[0].value.as_slice(), d[0].important), (b"fill".as_slice(), b"red".as_slice(), false));
        assert_eq!((d[1].name.as_slice(), d[1].value.as_slice(), d[1].important), (b"stroke".as_slice(), b"blue".as_slice(), true));
        assert_eq!((d[2].name.as_slice(), d[2].value.as_slice()), (b"a".as_slice(), b"b:c".as_slice()));
    }

    #[test]
    fn rules_are_counted_and_held_to_the_limit() {
        let mut sheet = Sheet::new();
        sheet.add(b"/* c */ a, .b, #c.d, a > b { fill: red; stroke: blue !important } @media print { a { b: c } } q { }");
        assert_eq!(sheet.len(), 6);
        assert!(!sheet.is_full());
        let mut many = Vec::new();
        for _ in 0..MAX_RULES + 5 {
            many.extend_from_slice(b"a{b:c}");
        }
        sheet.add(&many);
        assert_eq!(sheet.len(), MAX_RULES);
        assert!(sheet.is_full());
    }

    #[test]
    fn a_list_of_selectors_shares_its_block() {
        // A million selectors over ten thousand declarations is ten thousand declarations, not ten thousand million.
        let mut css = b"a,".repeat(MAX_RULES - 1);
        css.extend_from_slice(b"a{");
        css.extend_from_slice(&b"p:v;".repeat(10_000));
        css.extend_from_slice(b"}");
        let mut sheet = Sheet::new();
        sheet.add(&css);
        assert_eq!(sheet.len(), MAX_RULES);
        assert!(!sheet.is_full());
    }
}
