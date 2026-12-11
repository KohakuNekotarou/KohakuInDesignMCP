//! The C boundary the Kohaku plug-ins share: the answer every small part gives (`include/kid/kid.h`, held from C++ by
//! `include/kid/kid.hpp`).
//!
//! WHY A CRATE OF ITS OWN (2026-11-25). KIDMCP's C entry points live in kid-capi, which links every part of KIDMCP.
//! Another Kohaku plug-in, whose source is not published, hands its Rust parts' answers to its C++ the same way, so the
//! answer is here, once, and both C libraries take it from here. Each plug-in's DLL gets its own copy; none is exported
//! from the DLL.
//!
//! A panic inside the library is caught at the entry point and reported as a "no": nothing unwinds into the caller, and
//! the default panic message (written to a console the plug-in does not have) is switched off. The unsafe code is the
//! boundary itself: reading the caller's pointers and handing pointers into an answer back.

use std::panic;
use std::sync::Once;

pub mod answer;

/// Switches the default panic message off, once: a plug-in has no console, and every entry point catches its panics.
pub fn quiet_panics() {
    static QUIET: Once = Once::new();
    QUIET.call_once(|| panic::set_hook(Box::new(|_| {})));
}

/// The caller's bytes.
///
/// # Safety
/// data must be null or point to size readable bytes that stay valid and unchanged during the call.
pub unsafe fn bytes_arg<'a>(data: *const u8, size: usize) -> &'a [u8] {
    if data.is_null() || size == 0 {
        return &[];
    }
    // SAFETY: data is not null and, by the contract above, size bytes long.
    unsafe { std::slice::from_raw_parts(data, size) }
}

/// Stores `value` in `*target` when target is not null.
///
/// # Safety
/// target must be null or point to a writable T.
pub unsafe fn put<T>(target: *mut T, value: T) {
    if !target.is_null() {
        // SAFETY: the caller passes a valid pointer or null (checked above).
        unsafe { target.write(value) };
    }
}
