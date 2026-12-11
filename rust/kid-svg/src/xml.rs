//! A small XML reader: elements, attributes, text, entities, CDATA - the declaration, DOCTYPE, comments and processing
//! instructions skipped.

use std::collections::BTreeMap;

use crate::lex::{decode, find, find_seq, is_space, join, name_char, starts_at};
use crate::{MAX_DEPTH, MAX_ELEMENTS};

/// One element of the SVG's XML.
#[derive(Clone, Debug, Default, PartialEq)]
pub struct Element {
    pub name: Vec<u8>,
    pub attrs: BTreeMap<Vec<u8>, Vec<u8>>,
    /// The character data and CDATA directly inside it (a style's rules).
    pub text: Vec<u8>,
    pub children: Vec<Element>,
}

/// Reads XML into a tree. The root is the first element; a byte-order mark, the declaration, DOCTYPE (with an internal
/// subset), comments and processing instructions are skipped; &lt; &gt; &amp; &quot; &apos; and &#n; &#xh; are decoded (an
/// entity it does not know is kept as written). The reason, naming the element, when the XML is not well formed - and when
/// it nests deeper than MAX_DEPTH or holds more than MAX_ELEMENTS elements.
pub fn parse_xml(text: &[u8]) -> Result<Element, Vec<u8>> {
    let n = text.len();
    let mut i = 0;
    if text.starts_with(&[0xEF, 0xBB, 0xBF]) {
        i = 3;
    }
    let mut open: Vec<Element> = Vec::new(); // the elements not yet closed, the innermost last
    let mut root: Option<Element> = None; // the root, once it is closed
    let mut have_root = false;
    let mut elements = 0usize;
    while i < n {
        if text[i] != b'<' {
            let stop = find(text, b'<', i).unwrap_or(n);
            if let Some(innermost) = open.last_mut() {
                decode(&text[i..stop], &mut innermost.text);
            }
            i = stop;
            continue;
        }
        if starts_at(text, i, b"<!--") {
            let Some(close) = find_seq(text, b"-->", i + 4) else {
                return Err(b"a comment (<!--) is never closed".to_vec());
            };
            i = close + 3;
            continue;
        }
        if starts_at(text, i, b"<![CDATA[") {
            let Some(close) = find_seq(text, b"]]>", i + 9) else {
                return Err(b"a CDATA section is never closed".to_vec());
            };
            if let Some(innermost) = open.last_mut() {
                innermost.text.extend_from_slice(&text[i + 9..close]);
            }
            i = close + 3;
            continue;
        }
        if starts_at(text, i, b"<?") {
            let Some(close) = find_seq(text, b"?>", i + 2) else {
                return Err(b"a processing instruction (<?) is never closed".to_vec());
            };
            i = close + 2;
            continue;
        }
        if starts_at(text, i, b"<!") {
            // <!DOCTYPE ...> - perhaps with an internal subset in [...], whose declarations hold '>' of their own.
            let mut depth = 0i64;
            let mut j = i + 2;
            while j < n {
                if text[j] == b'[' {
                    depth += 1;
                } else if text[j] == b']' {
                    depth -= 1;
                } else if text[j] == b'>' && depth <= 0 {
                    break;
                }
                j += 1;
            }
            if j >= n {
                return Err(b"a declaration (<!) is never closed".to_vec());
            }
            i = j + 1;
            continue;
        }
        if starts_at(text, i, b"</") {
            let mut j = i + 2;
            while j < n && name_char(text[j]) {
                j += 1;
            }
            let name = &text[i + 2..j];
            let Some(gt) = find(text, b'>', j) else {
                return Err(join(&[b"the end tag </", name, b"> is never finished"]));
            };
            let Some(innermost) = open.pop() else {
                return Err(join(&[b"</", name, b"> closes nothing that is open"]));
            };
            if innermost.name != name {
                return Err(join(&[b"the element <", &innermost.name, b"> is not closed (found </", name, b">)"]));
            }
            match open.last_mut() {
                Some(parent) => parent.children.push(innermost),
                None => root = Some(innermost),
            }
            i = gt + 1;
            continue;
        }

        // A start tag.
        let mut j = i + 1;
        while j < n && name_char(text[j]) {
            j += 1;
        }
        if j == i + 1 {
            return Err(join(&[b"a '<' that begins no tag, at byte ", i.to_string().as_bytes()]));
        }
        let mut element = Element { name: text[i + 1..j].to_vec(), ..Element::default() };
        let mut empty = false;
        loop {
            while j < n && is_space(text[j]) {
                j += 1;
            }
            if j >= n {
                return Err(join(&[b"the tag <", &element.name, b"> is never finished"]));
            }
            if text[j] == b'>' {
                j += 1;
                break;
            }
            if text[j] == b'/' && j + 1 < n && text[j + 1] == b'>' {
                empty = true;
                j += 2;
                break;
            }
            let mut k = j;
            while k < n && name_char(text[k]) {
                k += 1;
            }
            if k == j {
                return Err(join(&[b"an attribute of <", &element.name, b"> has no name, at byte ", j.to_string().as_bytes()]));
            }
            let name = &text[j..k];
            while k < n && is_space(text[k]) {
                k += 1;
            }
            if k >= n || text[k] != b'=' {
                return Err(join(&[b"the attribute ", name, b" of <", &element.name, b"> has no value"]));
            }
            k += 1;
            while k < n && is_space(text[k]) {
                k += 1;
            }
            if k >= n || (text[k] != b'"' && text[k] != b'\'') {
                return Err(join(&[b"the value of ", name, b" in <", &element.name, b"> is not in quotes"]));
            }
            let quote = text[k];
            let Some(close) = find(text, quote, k + 1) else {
                return Err(join(&[b"the value of ", name, b" in <", &element.name, b"> is never closed"]));
            };
            let mut value = Vec::new();
            decode(&text[k + 1..close], &mut value);
            element.attrs.insert(name.to_vec(), value);
            j = close + 1;
        }

        elements += 1;
        if elements > MAX_ELEMENTS {
            return Err(format!("the SVG holds more than {MAX_ELEMENTS} elements").into_bytes());
        }
        if !have_root {
            have_root = true;
            if empty {
                root = Some(element);
            } else {
                open.push(element);
            }
        } else if open.is_empty() {
            return Err(join(&[b"a second element <", &element.name, b"> after the root's end"]));
        } else {
            // An element with `open.len()` elements around it stands that deep, and one more.
            if open.len() >= MAX_DEPTH {
                return Err(format!("the SVG nests its elements more than {MAX_DEPTH} deep").into_bytes());
            }
            if empty {
                if let Some(innermost) = open.last_mut() {
                    innermost.children.push(element);
                }
            } else {
                open.push(element);
            }
        }
        i = j;
    }
    if !have_root {
        return Err(b"the text holds no element - it is not SVG".to_vec());
    }
    if let Some(innermost) = open.last() {
        return Err(join(&[b"the element <", &innermost.name, b"> is not closed"]));
    }
    root.ok_or_else(|| b"the text holds no element - it is not SVG".to_vec())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn why(text: &[u8]) -> String {
        String::from_utf8_lossy(&parse_xml(text).unwrap_err()).into_owned()
    }

    #[test]
    fn basics() {
        let root = parse_xml(
            b"<?xml version=\"1.0\"?>\n<!DOCTYPE svg PUBLIC \"-//W3C//DTD SVG 1.1//EN\" \"x\">\n<!-- a comment -->\
              <svg a='1' b=\"two\"><g><rect width=\"&lt;&amp;&#65;&#x42;\"/></g><style><![CDATA[.c{fill:red}]]></style></svg>",
        )
        .unwrap();
        assert_eq!(root.name, b"svg");
        assert_eq!(root.attrs[b"a".as_slice()], b"1");
        assert_eq!(root.attrs[b"b".as_slice()], b"two");
        assert_eq!(root.children.len(), 2);
        assert_eq!(root.children[0].children[0].attrs[b"width".as_slice()], b"<&AB");
        assert_eq!(root.children[1].text, b".c{fill:red}");
    }

    #[test]
    fn refusals_name_the_element() {
        assert!(why(b"<svg><g><rect/></svg>").contains("<g>"));
        assert_eq!(why(b""), "the text holds no element - it is not SVG");
        assert_eq!(why(b"<svg/><g/>"), "a second element <g> after the root's end");
        assert_eq!(why(b"</svg>"), "</svg> closes nothing that is open");
        assert_eq!(why(b"<svg a=1/>"), "the value of a in <svg> is not in quotes");
        assert_eq!(why(b"<svg><"), "a '<' that begins no tag, at byte 5");
    }

    #[test]
    fn nesting_is_held_to_the_limit() {
        let nested = |depth: usize| {
            let mut text = Vec::new();
            for _ in 0..depth {
                text.extend_from_slice(b"<g>");
            }
            for _ in 0..depth {
                text.extend_from_slice(b"</g>");
            }
            text
        };
        assert!(parse_xml(&nested(MAX_DEPTH)).is_ok());
        assert_eq!(why(&nested(MAX_DEPTH + 1)), format!("the SVG nests its elements more than {MAX_DEPTH} deep"));
        // An empty element counts as one level too.
        let mut text = nested(MAX_DEPTH);
        text.splice(MAX_DEPTH * 3..MAX_DEPTH * 3, b"<a/>".iter().copied());
        assert_eq!(why(&text), format!("the SVG nests its elements more than {MAX_DEPTH} deep"));
    }
}
