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
  `ASCIIHexDecode`/`AHx`, `ASCII85Decode`/`A85`, `RunLengthDecode`/`RL`, and
  `DCTDecode`/`DCT`. DCT streams are JPEG-validated and decoded through
  `ae-codec` into its canonical straight RGBA8 pixels (the text extractor
  consumes only the bounded decoded output; Image XObjects are still skipped).
  All outputs stay under `MAX_DECOMPRESSED_BYTES`; malformed data maps to
  typed `PdfError` values.
- `CCITTFaxDecode`/`CCF` Group 3 1-D, Group 3 2-D mixed (T.4 line tags), and
  Group 4 2-D (T.6 pass/horizontal/vertical modes, EOFB) fax decoding into
  packed MSB-first 1-bit rows, honoring `/K`, `/Columns`, `/Rows`,
  `/EndOfLine`, `/EncodedByteAlign`, `/EndOfBlock`, `/BlackIs1`, and
  `/DamagedRowsBeforeError` (negative `/K` treated as Group 4).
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
  and named `/ActualText` properties resolved through the active page or Form
  `/Resources` `/Properties` dictionary replace the enclosed text runs
  (literal or hex strings, including UTF-16BE) until the matching `EMC`;
  nested content is suppressed while replacement text is active, and
  unbalanced `EMC` is a typed error. Document string values are retained as
  `Value.Bytes(Vec<u8>)` so resource dictionaries keep their literal/hex bytes.
- Basic font decoding: `ToUnicode` CMap `bfchar`/`bfrange` (1–4 byte source
  codes), `Encoding` as a name or dictionary (direct or indirect), with
  `/BaseEncoding` (`StandardEncoding`, `MacRomanEncoding`, `WinAnsiEncoding`)
  and `/Differences` glyph names (`uniXXXX`/`uXXXX`, ASCII, punctuation, and
  common Latin-1/accented names).
- Form XObjects are accepted with a `/Matrix`; text extraction is content
  stream order only, so the matrix is not applied to any layout.

Honest gaps:

- Inline image pixels are not decoded and image XObjects are skipped for text
  extraction; `JPXDecode`, `JBIG2Decode`, `Crypt`, and other filters outside
  the list above are still `Unsupported("filter")`.
- `CCITTFaxDecode` returns packed 1-bit samples (rows padded to bytes, `1`
  white unless `/BlackIs1`), not ColorSpace-converted pixels. T.6 2-D
  extension codes are `Unsupported("ccitt extension")`; `/DamagedRowsBeforeError`
  recovery only resynchronizes Group 3 streams with `/EndOfLine` and
  `/EndOfBlock`; Group 3 mixed streams require the T.4 line tag bit after
  each EOL; `/EncodedByteAlign` aligns after each row.
- `DCTDecode` returns `ae-codec`'s canonical straight RGBA8 pixels (with the
  decoder's Exif-orientation handling), not ColorSpace-specific raw PDF image
  samples; there is no image pixel consumer in this crate yet.
- Named `/Properties` entries that lack `/ActualText` (or resolve to non-bytes)
  are ignored; an unknown property name on `BDC` leaves enclosed text as-is.
- Simple fonts with no `/Encoding` use a WinAnsi fallback rather than a
  subtype-specific built-in encoding; Type0 fonts without `ToUnicode` decode
  valid 2-byte codes as scalar Unicode values (no CID/CFF map lookup).
- Form `/Matrix` is accepted but ignored (no geometry/layout).
- Indirect `/Length` on an xref stream is resolved only if the referenced
  integer object is a direct `id gen obj INT endobj` written at a line
  boundary; compressed or unusual length objects are rejected.
- Encryption, linearization, and rendering are out of scope.

Tests: 26 passing tests covering the original reference cases (updated where
filter/predictor rejection became supported behavior), generated xref-stream,
object-stream, predictor, filter-chain, incremental/hybrid, indirect xref
length, content/font/Form fixtures, inline image skipping, Standard/MacRoman
encoding and indirect encoding dictionaries, direct and named/Form
`/ActualText` properties, DCT JPEG filter decode plus DCT Image XObject skipping, and generated
CCITT Group 3/4 fax fixtures plus libtiff-compatible G3/G4 strips.
