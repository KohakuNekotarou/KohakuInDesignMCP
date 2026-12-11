//! What the PDF reader refuses because it nests too deep. The reader runs on InDesign's main thread, so each file is
//! read on half the stack that thread has in all - the library as the plug-in links it (`cargo test --release`); built
//! without optimizing, the frames are several times larger and the read is given more.

const STACK: usize = if cfg!(debug_assertions) { 16 << 20 } else { 512 << 10 };

/// A one-page PDF whose catalog holds `extra` under the key /Extra, its cross-reference table pointing right.
fn pdf_with(extra: &[u8]) -> Vec<u8> {
    let objects: [Vec<u8>; 3] = [
        [b"<< /Type /Catalog /Pages 2 0 R /Extra ".as_slice(), extra, b" >>"].concat(),
        b"<< /Type /Pages /Kids [3 0 R] /Count 1 >>".to_vec(),
        b"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] >>".to_vec(),
    ];
    let mut pdf = b"%PDF-1.4\n".to_vec();
    let mut offsets = Vec::new();
    for (i, body) in objects.iter().enumerate() {
        offsets.push(pdf.len());
        pdf.extend_from_slice(format!("{} 0 obj\n", i + 1).as_bytes());
        pdf.extend_from_slice(body);
        pdf.extend_from_slice(b"\nendobj\n");
    }
    let xref = pdf.len();
    pdf.extend_from_slice(b"xref\n0 4\n0000000000 65535 f\r\n");
    for offset in offsets {
        pdf.extend_from_slice(format!("{offset:010} 00000 n\r\n").as_bytes());
    }
    pdf.extend_from_slice(format!("trailer\n<< /Size 4 /Root 1 0 R >>\nstartxref\n{xref}\n%%EOF\n").as_bytes());
    pdf
}

/// The page count of the PDF, read on the small stack.
fn page_count(pdf: Vec<u8>) -> Result<i32, String> {
    std::thread::Builder::new().stack_size(STACK).spawn(move || kid_pdf::page_count(&pdf)).unwrap().join().unwrap()
}

#[test]
fn a_shallow_catalog_is_read() {
    assert_eq!(page_count(pdf_with(b"[[1] << /A [2] >>]")), Ok(1));
}

#[test]
fn deep_arrays_are_refused() {
    let depth = 100_000;
    assert!(page_count(pdf_with(&[b"[".repeat(depth), b"]".repeat(depth)].concat())).is_err());
}

#[test]
fn deep_dictionaries_are_refused() {
    let depth = 100_000;
    assert!(page_count(pdf_with(&[b"<< /A ".repeat(depth), b" >>".repeat(depth)].concat())).is_err());
}
