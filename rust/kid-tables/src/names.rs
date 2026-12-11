//! A boss's name by its ClassID, and back.

use std::collections::BTreeMap;
use std::ffi::CStr;
use std::sync::OnceLock;

use crate::class_names::CLASS_NAMES;
use crate::cmd_names::CMD_NAMES;
use crate::service_names::{SERVICE_IDS, SERVICE_NAMES};
use crate::service_words::SERVICE_WORDS;

/// The name in a table that stands in ClassID order (the generator stops when it does not).
fn named(table: &'static [(u32, &'static CStr)], class_id: u32) -> Option<&'static CStr> {
    table.binary_search_by_key(&class_id, |&(id, _)| id).ok().map(|at| table[at].1)
}

/// A persistent boss's name - what a document's database holds: "kSplineItemBoss" for 0x6201. None for one the table
/// does not have.
pub fn class_name(class_id: u32) -> Option<&'static CStr> {
    named(CLASS_NAMES, class_id)
}

/// The ClassID of the persistent boss of exactly that name; 0 when there is none.
pub fn class_by_name(name: &[u8]) -> u32 {
    // The names in their own order, made the first time one is asked for: a lookup, where the table was walked from its
    // beginning each time. (Were a name ever in the table twice, the lower ClassID is kept - what the walk found.)
    static BY_NAME: OnceLock<BTreeMap<&'static [u8], u32>> = OnceLock::new();
    let by_name = BY_NAME.get_or_init(|| {
        let mut by_name = BTreeMap::new();
        for &(id, known) in CLASS_NAMES {
            by_name.entry(known.to_bytes()).or_insert(id);
        }
        by_name
    });
    by_name.get(name).copied().unwrap_or(0)
}

/// A command boss's name by its ClassID. None for one the table does not have.
pub fn cmd_name(class_id: u32) -> Option<&'static CStr> {
    named(CMD_NAMES, class_id)
}

/// A service's name by its ServiceID: "kConversionService" for 0x10c (2026-11-25, app.kesPlugInDetails). None for one the table
/// does not have.
pub fn service_name(service_id: u32) -> Option<&'static CStr> {
    named(SERVICE_NAMES, service_id)
}

/// Every ServiceID InDesign 20.5 registered, named or not, in order (2026-12-02): what the plug-in manager asks the service
/// registry about one by one - the registry's own list of them is for internal use only.
pub fn service_ids() -> &'static [u32] {
    SERVICE_IDS
}

/// What providing that service means, in plain English ("converts documents made by older versions"); None for a service
/// the words table does not speak of.
pub fn service_words(service_id: u32) -> Option<&'static CStr> {
    // The words as C strings, made the first time one is asked for: the table holds &str, a caller in C keeps the pointer.
    static WORDS: OnceLock<BTreeMap<&'static [u8], std::ffi::CString>> = OnceLock::new();
    let words = WORDS.get_or_init(|| {
        SERVICE_WORDS
            .iter()
            .filter_map(|&(name, words)| std::ffi::CString::new(words).ok().map(|w| (name.as_bytes(), w)))
            .collect()
    });
    let name = service_name(service_id)?;
    words.get(name.to_bytes()).map(|w| w.as_c_str())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn the_tables_stand_in_order_and_answer() {
        for table in [CLASS_NAMES, CMD_NAMES] {
            assert!(table.windows(2).all(|pair| pair[0].0 < pair[1].0));
        }
        assert_eq!(class_name(0x101), Some(c"kSessionBoss"));
        assert_eq!(class_by_name(b"kSessionBoss"), 0x101);
        assert_eq!(class_by_name(b"kSessionBos"), 0);
        assert_eq!(class_name(0), None);
        assert_eq!(cmd_name(0x50f5b), Some(c"kInvertItemCmdBoss"));
        assert_eq!(cmd_name(u32::MAX), None);
        assert_eq!((CLASS_NAMES.len(), CMD_NAMES.len()), (3991, 1963));
    }

    #[test]
    fn services_are_named_and_said() {
        assert!(SERVICE_NAMES.windows(2).all(|pair| pair[0].0 < pair[1].0));
        assert_eq!(service_name(0x10c), Some(c"kConversionService"));
        assert_eq!(service_name(u32::MAX), None);
        assert_eq!(service_words(0x10c), Some(c"converts documents made by older versions"));
        assert_eq!(service_words(u32::MAX), None);
        // every service the words table speaks of is one the names table holds - a misspelt name would never be said
        for &(name, _) in crate::service_words::SERVICE_WORDS {
            assert!(SERVICE_NAMES.iter().any(|&(_, known)| known.to_bytes() == name.as_bytes()), "{name} is not a service name");
        }
    }
}
