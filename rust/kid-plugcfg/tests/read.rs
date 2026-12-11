//! What reading PluginConfig.txt answers.

use kid_plugcfg::{excluded, path_folders};

/// A file as InDesign leaves it after a folder of one's own plug-ins was added and one plug-in left out (no line end at
/// its end).
const FILE: &str = "; Load plug-ins from a folder of one's own too.\n=Path\n\"C:\\Plug-Ins of my own\"\n=Include\n=Exclude\n\"C:\\Program Files\\Adobe\\Adobe InDesign 2026\\Plug-Ins\\GenAI\\GenAI.apln\"\n=ExcludeRequired\n=MorePluginConfiguration";
const GENAI: &str = r"C:\Program Files\Adobe\Adobe InDesign 2026\Plug-Ins\GenAI\GenAI.apln";

#[test]
fn reads_a_file() {
    assert_eq!(path_folders(FILE), vec![r"C:\Plug-Ins of my own".to_owned()]);
    assert_eq!(excluded(FILE), vec![GENAI.to_owned()]);
}

#[test]
fn crlf_and_a_bom_read_alike() {
    let crlf = format!("\u{feff}{}", FILE.replace('\n', "\r\n"));
    assert_eq!(excluded(&crlf), vec![GENAI.to_owned()]);
    assert_eq!(path_folders(&crlf), path_folders(FILE));
}

#[test]
fn hand_edited_lines() {
    let text = "=Exclude\n; my own note\n\n  \"C:\\x.apln\"  \n; another\n\"C:\\y.apln\"\n";
    assert_eq!(excluded(text), vec![r"C:\x.apln".to_owned(), r"C:\y.apln".to_owned()]);
}

#[test]
fn an_unquoted_line_is_read_too() {
    assert_eq!(excluded("=Exclude\nc:/program files/x.apln\n"), vec!["c:/program files/x.apln".to_owned()]);
}

#[test]
fn a_commented_out_line_is_not_excluded() {
    assert!(excluded("=Exclude\n;\"C:\\x.apln\"\n").is_empty());
}

#[test]
fn lines_before_any_section_are_not_read() {
    assert!(excluded("\"C:\\x.apln\"\n=Path\n").is_empty());
    assert!(path_folders("\"C:\\x\"\n=Exclude\n").is_empty());
}

#[test]
fn section_names_any_case() {
    assert_eq!(excluded("=EXCLUDE\n\"C:\\x.apln\"\n=exclude\n\"C:\\y.apln\"\n").len(), 2);
}

#[test]
fn an_empty_file() {
    assert!(excluded("").is_empty());
    assert!(path_folders("").is_empty());
}
