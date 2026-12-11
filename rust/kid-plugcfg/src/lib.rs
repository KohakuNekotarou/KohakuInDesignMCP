//! InDesign's `PluginConfig.txt` (the user's preferences folder, `%APPDATA%\Adobe\InDesign\Version 21.0-J\<locale>`),
//! read: what it leaves out at the next start, and the folders it loads plug-ins from as well. Nothing here writes the
//! file: it is a text file, and a script that wants a plug-in left out writes the line itself.
//!
//! The file is a list of sections, each a line `=Name` (`=Path`, `=Include`, `=Exclude`, `=ExcludeRequired`,
//! `=MorePluginConfiguration`) and the lines under it; a line beginning with `;` is a comment. MEASURED on InDesign 21.0.2:
//! a plug-in is left out by its FULL PATH in double quotes under `=Exclude` - its name alone is not enough. A BOM, and lines
//! that end in CRLF or LF, are read alike.
//!
//! No unsafe code, no other crate.

#![forbid(unsafe_code)]

const BOM: char = '\u{feff}';

fn unquoted(line: &str) -> String {
    line.trim().trim_matches('"').trim().to_owned()
}

fn is_header(line: &str) -> bool {
    line.trim_start().starts_with('=')
}

fn is_comment(line: &str) -> bool {
    line.trim_start().starts_with(';')
}

/// The section a header line opens, in lower case ("exclude" for `=Exclude`).
fn section_of(line: &str) -> String {
    line.trim().trim_start_matches('=').trim().to_ascii_lowercase()
}

/// The file's lines, without its BOM and without their line ends.
fn lines_of(text: &str) -> Vec<String> {
    let body = text.strip_prefix(BOM).unwrap_or(text);
    body.split('\n').map(|line| line.strip_suffix('\r').unwrap_or(line).to_owned()).collect()
}

/// Each line's section ("" before the first header) and whether it is an entry (not a header, comment or blank line).
fn walk(lines: &[String]) -> Vec<(String, bool)> {
    let mut section = String::new();
    lines
        .iter()
        .map(|line| {
            if is_header(line) {
                section = section_of(line);
                return (section.clone(), false);
            }
            let entry = !is_comment(line) && !line.trim().is_empty();
            (section.clone(), entry)
        })
        .collect()
}

fn entries(text: &str, wanted: &str) -> Vec<String> {
    let lines = lines_of(text);
    walk(&lines)
        .iter()
        .zip(&lines)
        .filter(|((section, entry), _)| *entry && section == wanted)
        .map(|(_, line)| unquoted(line))
        .collect()
}

/// The paths the file leaves out at the next start: the lines under `=Exclude` (any case), without their quotes.
pub fn excluded(text: &str) -> Vec<String> {
    entries(text, "exclude")
}

/// The folders the file loads plug-ins from as well: the lines under `=Path`, without their quotes.
pub fn path_folders(text: &str) -> Vec<String> {
    entries(text, "path")
}
