//! A page tree made to be read without end: nodes that share one /Kids array, and a page named many times whose record
//! is large - each from a small file.

fn build(objs: Vec<(u32, Vec<u8>)>, root: u32) -> Vec<u8> {
    let max = objs.iter().map(|o| o.0).max().unwrap();
    let mut pdf = b"%PDF-1.4\n".to_vec();
    let mut off = vec![0usize; max as usize + 1];
    for (n, body) in &objs {
        off[*n as usize] = pdf.len();
        pdf.extend_from_slice(format!("{n} 0 obj\n").as_bytes());
        pdf.extend_from_slice(body);
        pdf.extend_from_slice(b"\nendobj\n");
    }
    let xref = pdf.len();
    pdf.extend_from_slice(format!("xref\n0 {}\n", max + 1).as_bytes());
    for n in 0..=max as usize {
        if n == 0 || off[n] == 0 { pdf.extend_from_slice(b"0000000000 65535 f\r\n"); }
        else { pdf.extend_from_slice(format!("{:010} 00000 n\r\n", off[n]).as_bytes()); }
    }
    pdf.extend_from_slice(format!("trailer\n<< /Size {} /Root {root} 0 R >>\nstartxref\n{xref}\n%%EOF\n", max + 1).as_bytes());
    pdf
}

fn shared(n: u32, k: u32) -> Vec<u8> {
    let mut objs = vec![];
    let kids: String = (0..n).map(|i| format!("{} 0 R ", 10 + i)).collect();
    objs.push((1, b"<< /Type /Catalog /Pages 2 0 R >>".to_vec()));
    objs.push((2, format!("<< /Type /Pages /Kids [{kids}] /Count {} >>", n as u64 * k as u64).into_bytes()));
    objs.push((3, b"<< /Type /Page /MediaBox [0 0 612 792] >>".to_vec()));
    objs.push((4, format!("[{}]", "3 0 R ".repeat(k as usize)).into_bytes()));
    for i in 0..n { objs.push((10 + i, b"<< /Type /Pages /Kids 4 0 R >>".to_vec())); }
    build(objs, 1)
}

#[test]
fn nodes_that_share_one_kids_array_are_refused() {
    let r = kid_pdf::page_count(&shared(2000, 2000));
    assert!(r.as_ref().is_err_and(|why| why.contains("share one /Kids")), "{r:?}");
}

#[test]
fn a_page_named_twice_is_still_two_pages() {
    let objs = vec![
        (1, b"<< /Type /Catalog /Pages 2 0 R >>".to_vec()),
        (2, b"<< /Type /Pages /Kids [3 0 R 3 0 R] /Count 2 >>".to_vec()),
        (3, b"<< /Type /Page /MediaBox [0 0 612 792] >>".to_vec()),
    ];
    assert_eq!(kid_pdf::page_count(&build(objs, 1)), Ok(2));
}

#[test]
fn records_copied_past_the_limit_are_refused() {
    // one page with a 1 MB DocumentID, named 300 times: 300 MB of records from a 1 MB file
    let k = 300;
    let objs = vec![
        (1, b"<< /Type /Catalog /Pages 2 0 R >>".to_vec()),
        (2, format!("<< /Type /Pages /Kids [{}] /Count {k} >>", "3 0 R ".repeat(k)).into_bytes()),
        (3, format!("<< /Type /Page /MediaBox [0 0 612 792] /PieceInfo << /InDesign << /DocumentID ({}) >> >> >>", "x".repeat(1 << 20)).into_bytes()),
    ];
    let r = kid_pdf::source_pages(&build(objs, 1));
    assert!(r.as_ref().is_err_and(|why| why.contains("records come to more")), "{:?}", r.map(|v| v.len()));
}

#[test]
fn a_large_page_named_many_times_is_read_once() {
    // one page of 1 MB named 20,000 times: 20 GB of reading when each naming read it again
    let k = 20_000;
    let objs = vec![
        (1, b"<< /Type /Catalog /Pages 2 0 R >>".to_vec()),
        (2, format!("<< /Type /Pages /Kids [{}] /Count {k} >>", "3 0 R ".repeat(k)).into_bytes()),
        (3, format!("<< /Type /Page /MediaBox [0 0 612 792] /Junk ({}) >>", "x".repeat(1 << 20)).into_bytes()),
    ];
    let t = std::time::Instant::now();
    assert_eq!(kid_pdf::page_count(&build(objs, 1)), Ok(k as i32));
    assert!(t.elapsed().as_secs() < 5, "{:?}", t.elapsed());
}
