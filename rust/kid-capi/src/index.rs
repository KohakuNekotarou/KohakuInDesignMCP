//! The C entry points of the document index's tables (`include/kid/kid_index.h`).
//!
//! A column in an answer: two texts (its name, its path), two whole numbers (position, how many steps), and for each
//! step one text (its name) and two whole numbers (has an index, the index).
//! A table in an answer: two texts (its name, its objects as written), four whole numbers (custom, how many object
//! steps, key columns, columns), the object steps and the key columns as texts, and then its columns.

use kid_index::{Column, Table};

use crate::answer::{KidAnswer, KidSpan, answered, array_arg, of_pool};
use crate::bytes_arg;

fn put_column(answer: &mut KidAnswer, c: &Column) {
    answer.text(c.name.as_slice()).text(c.path.as_slice()).flag(c.position).count(c.steps.len());
    for step in &c.steps {
        answer.text(step.name.as_slice()).flag(step.has_index).int(step.index);
    }
}

fn put_table(answer: &mut KidAnswer, t: &Table) {
    answer.text(t.name.as_slice()).text(t.objects.as_slice()).flag(t.custom).count(t.object_steps.len()).count(t.key.len()).count(t.columns.len());
    for step in &t.object_steps {
        answer.text(step.as_slice());
    }
    for key in &t.key {
        answer.text(key.as_slice());
    }
    for column in &t.columns {
        put_column(answer, column);
    }
}

/// A "yes" of what `put` adds, or a "no" with the reason.
fn result_of<T>(result: Result<T, Vec<u8>>, put: impl FnOnce(&mut KidAnswer, &T)) -> KidAnswer {
    match result {
        Ok(value) => {
            let mut answer = KidAnswer::yes();
            put(&mut answer, &value);
            answer
        }
        Err(why) => KidAnswer::no(why),
    }
}

/// A column as a caller writes it. The answer: the column - or why not.
///
/// # Safety
/// text must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_index_column(text: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let text = unsafe { bytes_arg(text, size) };
    answered(|| result_of(kid_index::parse_column(text), put_column))
}

/// A table's objects as a caller writes them. The answer: the steps, as texts - or why not.
///
/// # Safety
/// text must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_index_objects(text: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let text = unsafe { bytes_arg(text, size) };
    answered(|| {
        result_of(kid_index::parse_objects(text), |answer, steps| {
            for step in steps {
                answer.text(step.as_slice());
            }
        })
    })
}

/// Whether a name may be a table's. The answer: yes - or why not.
///
/// # Safety
/// name must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_index_table_name(name: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let name = unsafe { bytes_arg(name, size) };
    answered(|| result_of(kid_index::is_table_name(name), |_, _| {}))
}

/// A table a caller defines; its columns are spans of `pool`. The answer: the table - or why not.
///
/// # Safety
/// name and objects must each be null or point to as many readable bytes as the size beside it says; columns to
/// column_count spans; pool to pool_size bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_index_make_table(
    name: *const u8,
    name_size: usize,
    objects: *const u8,
    objects_size: usize,
    columns: *const KidSpan,
    column_count: usize,
    pool: *const u8,
    pool_size: usize,
) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (name, objects, columns, pool) =
        unsafe { (bytes_arg(name, name_size), bytes_arg(objects, objects_size), array_arg(columns, column_count), bytes_arg(pool, pool_size)) };
    answered(|| {
        let columns: Vec<&[u8]> = columns.iter().map(|span| of_pool(pool, *span)).collect();
        result_of(kid_index::make_table(name, objects, &columns), put_table)
    })
}

/// The default tables. The answer: one whole number (how many), then the tables.
#[unsafe(no_mangle)]
pub extern "C" fn kid_index_defaults() -> *mut KidAnswer {
    answered(|| {
        let tables = kid_index::defaults();
        let mut answer = KidAnswer::yes();
        answer.count(tables.len());
        for table in &tables {
            put_table(&mut answer, table);
        }
        answer
    })
}

/// The statements that put a table's differences into meta.changes. `names` are spans of `pool`: the table's name, then
/// key_count names of its key columns, then the names of all its columns. The answer: the statements, as texts.
///
/// # Safety
/// names must be null or point to name_count spans; pool to pool_size bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_index_changes_sql(names: *const KidSpan, name_count: usize, key_count: usize, pool: *const u8, pool_size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let (names, pool) = unsafe { (array_arg(names, name_count), bytes_arg(pool, pool_size)) };
    answered(|| {
        let names: Vec<&[u8]> = names.iter().map(|span| of_pool(pool, *span)).collect();
        let Some((name, rest)) = names.split_first() else {
            return KidAnswer::no(&b"no table was named"[..]);
        };
        let (key, columns) = rest.split_at(key_count.min(rest.len()));
        let mut answer = KidAnswer::yes();
        for statement in kid_index::changes_sql(name, key, columns) {
            answer.text(statement);
        }
        answer
    })
}

/// The statement that keeps a table as it is now as before.<table>. The answer: text 0.
///
/// # Safety
/// name must be null or point to size readable bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn kid_index_keep_sql(name: *const u8, size: usize) -> *mut KidAnswer {
    // SAFETY: passed on from the caller's contract.
    let name = unsafe { bytes_arg(name, size) };
    answered(|| {
        let mut answer = KidAnswer::yes();
        answer.text(kid_index::keep_as_before_sql(name));
        answer
    })
}
