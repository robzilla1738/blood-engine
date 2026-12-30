# ae-pdf Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-pdf`
(namespace `ae.pdf`).

Implemented beyond the Rust reference crate scope:

- Classic cross-reference tables, incremental `/Prev` chains, and PDF 1.5
  cross-reference streams (`/Type /XRef`, `/W`, `/Index`, bounded by
  `MAX_OBJECTS` and a 64-section chain limit).
- Object streams (`/Type /ObjStm`, `/N`, `/First`) with compressed-object
  resolution and cycle/limit checks. Hybrid-reference `/XRefStm` supplements
  classic tables.
- Filter chains: `FlateDecode`/`Fl`, `LZWDecode`/`LZW` (with `EarlyChange`),
  `ASCIIHexDecode`/`AHx`, `ASCII85Decode`/`A85`, and `RunLengthDecode`/`RL`.
  All outputs stay under `MAX_DECOMPRESSED_BYTES`; malformed data maps to
  typed `PdfError` values.
- Predictors: TIFF predictor 2 (1/2/4/8/16-bit horizontal differencing) and
  PNG predictors 10–15 (None/Sub/Up/Average/Paeth/optimum per-row tags).
- Content extraction: `Tj`, `TJ`, `'`, `"`, `T*`, `Tf`, and `Do`; Form
  XObject recursion (depth 8, shared content budget), image XObjects skipped;
  content dictionaries skipped; inherited page/resources lookup.
- Basic font decoding: `ToUnicode` CMap `bfchar`/`bfrange` (1–4 byte source
  codes), `Encoding` `/Differences` glyph names (`uniXXXX`/`uXXXX` and common
  names), and WinAnsi fallback.

Honest gaps:

- Inline images (`BI`/`ID`/`EI`) are still rejected as
  `Unsupported("inline image")`; marked-content `/ActualText` is skipped.
- `StandardEncoding`/`MacRomanEncoding` are not mapped precisely; simple fonts
  without `ToUnicode` or `Differences` use WinAnsi (Latin-1 compatible) for
  `0x80..0x9F`. Type0 fonts without `ToUnicode` decode 2-byte codes as scalar
  values rather than consulting CID/CFF maps.
- Form `/Matrix` is ignored (text order only; no layout).
- Filters outside the list above (DCT, JPX, CCITTFax, JBIG2, Crypt) are
  `Unsupported("filter")`; indirect `/Length` on xref streams is rejected.
- Encryption, linearization, and rendering are out of scope.

Tests: 15 passing tests covering the original reference cases (updated where
filter/predictor rejection became supported behavior), generated xref-stream,
object-stream, predictor, filter-chain, incremental/hybrid, and content/font/
Form fixtures.
