//! Tables the plug-in looks things up in, and the lookups:
//!
//! - `dtp_words` - Japanese words for what a person asks the DOM about, read as the English a search of it needs
//!   (2026-12-17);
//! - `script_api` - the language side of what a script can reach (what ExtendScript in InDesign has, lacks and spells
//!   differently), searched by a word;
//! - `names` - the names of InDesign's persistent bosses and of its command bosses by ClassID, which a Release build of
//!   InDesign cannot give at run time. The two tables are GENERATED (by two tools
//!   from the Debug build's object model dump) - never edited by hand.
//!   Its services' names too (2026-11-25, app.kesPlugInDetails, from the Debug build's
//!   service registry dump), and a short table in plain English of what providing the common ones means (service_words.rs).
//!
//! A name is handed to C as it stands here, NUL-terminated and for as long as the program runs: the plug-in keeps the
//! pointer.
//!
//! No unsafe code, no other crate.

#![forbid(unsafe_code)]

mod class_names;
mod cmd_names;
mod service_names;
mod service_words;
pub mod dtp_words;
pub mod names;
pub mod script_api;
