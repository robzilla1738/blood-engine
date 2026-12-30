# ae-pdf Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-pdf`
(namespace `ae.pdf`).

Implemented beyond the Rust reference crate scope:

- Classic cross-reference tables, incremental `/Prev` chains, and PDF 1.5
  cross-reference streams (`/Type /XRef`, `/W`, `/Index`, direct or indirect
  `/Length` for a direct integer length object, bounded by `MAX_OBJECTS` and a
  64-section chain limit).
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
  content dictionaries parsed for marked content; inherited page/resources
  lookup.
- Inline images (`BI`/`ID`/`EI`) are skipped instead of rejected: the inline
  dictionary is parsed with entry/buffer bounds, an explicit `/L` or
  `/Length` is honored when it lands on `EI`, and otherwise the payload is
  scanned for a whitespace-delimited `EI` terminator. Payload bytes are never
  interpreted as content operators. Inline image pixels are not decoded.
- Marked content: direct `/ActualText` strings in `BDC` property dictionaries
  replace the enclosed text runs (including UTF-16BE strings) until the
  matching `EMC`; nested content is suppressed while replacement text is
  active, and unbalanced `EMC` is a typed error.
- Basic font decoding: `ToUnicode` CMap `bfchar`/`bfrange` (1–4 byte source
  codes), `Encoding` as a name or dictionary (direct or indirect), with
  `/BaseEncoding` (`StandardEncoding`, `MacRomanEncoding`, `WinAnsiEncoding`)
  and `/Differences` glyph names (`uniXXXX`/`uXXXX`, ASCII, punctuation, and
  common Latin-1/accented names).
- Form XObjects are accepted with a `/Matrix`; text extraction is content
  stream order only, so the matrix is not applied to any layout.

Honest gaps:

- Inline image pixels are not decoded (DCT/JPX/CCITTFax/JBIG2 images and
  image XObjects are skipped for text extraction); filters outside the list
  above are still `Unsupported("filter")`.
- Marked content `/ActualText` is resolved only from an inline property
  dictionary on `BDC`; named property lists in a page or form `/Properties`
  resource are not resolved yet.
- Simple fonts with no `/Encoding` use a WinAnsi fallback rather than a
  subtype-specific built-in encoding; Type0 fonts without `ToUnicode` decode
  valid 2-byte codes as scalar Unicode values (no CID/CFF map lookup).
- Form `/Matrix` is accepted but ignored (no geometry/layout).
- Indirect `/Length` on an xref stream is resolved only if the referenced
  integer object is a direct `id gen obj INT endobj` written at a line
  boundary; compressed or unusual length objects are rejected.
- Encryption, linearization, and rendering are out of scope.

Tests: 19 passing tests covering the original reference cases (updated where
filter/predictor rejection became supported behavior), generated xref-stream,
object-stream, predictor, filter-chain, incremental/hybrid, indirect xref
length, content/font/Form fixtures, inline image skipping, Standard/MacRoman
encoding and indirect encoding dictionaries, and direct `/ActualText`.
