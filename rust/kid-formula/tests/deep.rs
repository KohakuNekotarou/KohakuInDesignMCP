//! What the formula reader refuses because it nests too deep. The reader runs on InDesign's main thread, so each
//! formula is read on half the stack that thread has in all - the library as the plug-in links it (`cargo test
//! --release`); built without optimizing, the frames are several times larger and the read is given more.

use kid_formula::Program;

/// The longest formula read is 20,000 bytes: each test nests as deep as that allows, far past the depth limit.
const ROOM: usize = 19_990;

const STACK: usize = if cfg!(debug_assertions) { 16 << 20 } else { 512 << 10 };

/// The reason the formula is not read, read on the small stack.
fn why(formula: String) -> String {
    let read = std::thread::Builder::new().stack_size(STACK).spawn(move || Program::new().compile(formula.as_bytes()).err());
    String::from_utf8(read.unwrap().join().unwrap().expect("the formula was read")).unwrap()
}

#[test]
fn deep_parentheses_are_refused() {
    assert_eq!(why(format!("x = {}1", "(".repeat(ROOM))), "the formula's brackets go too deep");
}

#[test]
fn deep_calls_are_refused() {
    assert_eq!(why(format!("x = {}1", "sin(".repeat(ROOM / 4))), "the formula's brackets go too deep");
}

#[test]
fn deep_signs_are_refused() {
    assert_eq!(why(format!("x = {}1", "-".repeat(ROOM))), "the formula's signs go too deep");
}

#[test]
fn deep_powers_are_refused() {
    assert_eq!(why(format!("x = {}2", "2^".repeat(ROOM / 2))), "the formula's powers of powers go too deep");
}
