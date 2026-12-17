//! Japanese words for what a person asks the scripting DOM about, and the English a search of it needs (2026-12-17, a
//! tryout: dom find="U+30CEU+30F3U+30D6U+30EB" found nothing - every name and every help of the DOM is English). The plug-in reads such a
//! find as the English and says it did. Each English is a find of KIDMCP's dom tool: its words must all match one member;
//! alternatives are written a|b.

/// (the Japanese, the English searched for instead).
const WORDS: &[(&str, &str)] = &[
    ("ノンブル", "page number"),
    ("ページ番号", "page number"),
    ("柱", "running header|match paragraph style"),
    ("見出し", "heading"),
    ("縦中横", "tatechuyoko"),
    ("縦組み", "vertical"),
    ("縦組", "vertical"),
    ("縦書き", "vertical"),
    ("横組み", "horizontal"),
    ("ルビ", "ruby"),
    ("圏点", "kenten"),
    ("割注", "warichu"),
    ("禁則", "kinsoku"),
    ("文字組み", "mojikumi"),
    ("文字組みアキ量", "mojikumi"),
    ("合成フォント", "composite font"),
    ("親ページ", "master"),
    ("マスターページ", "master"),
    ("マスター", "master"),
    ("段落スタイル", "paragraph style"),
    ("文字スタイル", "character style"),
    ("オブジェクトスタイル", "object style"),
    ("表スタイル", "table style"),
    ("セルスタイル", "cell style"),
    ("脚注", "footnote"),
    ("後注", "endnote"),
    ("文末脚注", "endnote"),
    ("索引", "topic"),
    ("目次", "toc"),
    ("表", "table"),
    ("セル", "cell"),
    ("行送り", "leading"),
    ("字送り", "tracking"),
    ("トラッキング", "tracking"),
    ("カーニング", "kerning"),
    ("字下げ", "indent"),
    ("インデント", "indent"),
    ("箇条書き", "bullet"),
    ("段落番号", "numbering"),
    ("自動番号", "numbering"),
    ("ドロップキャップ", "drop cap"),
    ("先頭文字スタイル", "nested style"),
    ("正規表現スタイル", "grep style"),
    ("テキスト変数", "text variable"),
    ("相互参照", "cross reference"),
    ("ハイパーリンク", "hyperlink"),
    ("条件テキスト", "condition"),
    ("レイヤー", "layer"),
    ("スウォッチ", "swatch"),
    ("塗り", "fill"),
    ("線", "stroke"),
    ("回り込み", "text wrap"),
    ("テキストの回り込み", "text wrap"),
    ("マージン", "margin"),
    ("版面", "margin"),
    ("裁ち落とし", "bleed"),
    ("塗り足し", "bleed"),
    ("見開き", "spread"),
    ("あふれ", "overflows"),
    ("オーバーセット", "overflows"),
    ("段組み", "text column"),
    ("段数", "text column"),
    ("行揃え", "justification"),
    ("ベースライングリッド", "baseline grid"),
    ("フレームグリッド", "frame grid"),
    ("字形", "glyph"),
    ("グリフ", "glyph"),
    ("欠落グリフ", "missing glyph"),
    ("画像", "graphic"),
    ("リンク", "link"),
    ("書き出し", "export"),
    ("配置", "place"),
    ("プリフライト", "preflight"),
    ("スペル", "spelling"),
    ("スペルチェック", "spelling"),
    ("アンカー", "anchored"),
    ("アンカー付きオブジェクト", "anchored"),
    ("グループ", "group"),
    ("重なり", "overlap"),
    ("取り消し", "undo"),
    ("セクション", "section"),
    ("単位", "measurement unit"),
];

/// The find with each alternative (between |) that is one of the Japanese words read as its English, and what was read
/// ("U+30CEU+30F3U+30D6U+30EB = page number"); None when no alternative is one of them.
pub fn english_for(find: &[u8]) -> Option<(Vec<u8>, Vec<u8>)> {
    let text = std::str::from_utf8(find).ok()?;
    let mut out = Vec::with_capacity(text.len());
    let mut read = Vec::new();
    for (i, alternative) in text.split('|').enumerate() {
        if i > 0 {
            out.push(b'|');
        }
        let word = alternative.trim();
        match WORDS.iter().find(|(japanese, _)| *japanese == word) {
            Some((japanese, english)) => {
                out.extend_from_slice(english.as_bytes());
                if !read.is_empty() {
                    read.extend_from_slice(b"; ");
                }
                read.extend_from_slice(japanese.as_bytes());
                read.extend_from_slice(b" = ");
                read.extend_from_slice(english.as_bytes());
            }
            None => out.extend_from_slice(alternative.as_bytes()),
        }
    }
    (!read.is_empty()).then_some((out, read))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn read(find: &str) -> Option<(String, String)> {
        english_for(find.as_bytes()).map(|(a, b)| (String::from_utf8(a).unwrap(), String::from_utf8(b).unwrap()))
    }

    #[test]
    fn a_word_alone_and_among_alternatives() {
        assert_eq!(read("ノンブル"), Some(("page number".into(), "ノンブル = page number".into())));
        assert_eq!(read("　柱 "), Some(("running header|match paragraph style".into(), "柱 = running header|match paragraph style".into())));
        assert_eq!(read("ルビ|fit"), Some(("ruby|fit".into(), "ルビ = ruby".into())));
        assert_eq!(read("縦中横|圏点"), Some(("tatechuyoko|kenten".into(), "縦中横 = tatechuyoko; 圏点 = kenten".into())));
    }

    #[test]
    fn nothing_read_is_none() {
        assert_eq!(read("page number"), None);
        assert_eq!(read("ノンブルの位置"), None);
        assert_eq!(read(""), None);
        assert_eq!(english_for(&[0xff, 0xfe]), None);
    }

    #[test]
    fn every_word_is_listed_once() {
        for (i, (a, _)) in WORDS.iter().enumerate() {
            assert!(WORDS[i + 1..].iter().all(|(b, _)| a != b), "{a} twice");
        }
    }
}
