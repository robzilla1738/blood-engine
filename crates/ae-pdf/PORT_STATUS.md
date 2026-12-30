# ae-pdf Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-pdf`
(namespace `ae.pdf`).

- Classic-xref PDF parser, page-tree walking, content-stream text extraction,
  bounded `FlateDecode`/`Fl` decompression, predictor rejection, and
  `PdfError` mapping match the Rust reference. Cross-reference streams remain
  outside the reference crate scope and are still rejected.
- 5 tests: all 3 Rust reference tests plus multi-page/content-array traversal,
  unknown-filter/predictor rejection, header/startxref errors, and Flate
  checksum/cap mappings.
