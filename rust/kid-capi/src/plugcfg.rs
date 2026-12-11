//! The C entry points of PluginConfig.txt's reading (`include/kid/kid_plugcfg.h`, rust/kid-plugcfg).

use crate::answer::{KidAnswer, answered};
use crate::bytes_arg;

/// The caller's UTF-8 (invalid bytes read as U+FFFD - a path the file cannot hold is then not found).
fn utf8(bytes: &[u8]) -> String {
    String::from_utf8_lossy(bytes).into_owned()
}

/// The paths the file leaves out at the next start. The answer: text 0, every excluded path, one a line.
///
/// # Safety
/// text must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_plugcfg_excluded(text: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let text = utf8(unsafe { bytes_arg(text, size) });
    answered(|| {
        let mut answer = KidAnswer::yes();
        answer.text(kid_plugcfg::excluded(&text).join("\n"));
        answer
    })
}

/// The folders under `=Path`. The answer: text 0, one a line.
///
/// # Safety
/// text must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_plugcfg_path_folders(text: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let text = utf8(unsafe { bytes_arg(text, size) });
    answered(|| {
        let mut answer = KidAnswer::yes();
        answer.text(kid_plugcfg::path_folders(&text).join("\n"));
        answer
    })
}
