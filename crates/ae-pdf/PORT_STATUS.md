# ae-pdf Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-pdf`
(namespace `ae.pdf`).

Rendering and display lists (parity with upstream `render.rs` at `80d9660b`):

- `page_count`, `page_display_list`, and `render_page` expose `DisplayList`,
  `DrawOp`, `Path`, `PathCommand`, `Point`, `RasterPage`, `TextRun`, and the
  `MAX_RASTER_EDGE` / `MAX_RASTER_PIXELS` / `MAX_DISPLAY_ITEMS` constants in
  namespace `ae.pdf`.
- Content interpretation: graphics-state stack (`q`/`Q`), CTM (`cm`), line
  width (`w`), paths (`m`, `l`, `c`, `v`, `y`, `re`, `h`), painting
  (`f`/`F`/`f*`/`S`/`s`/`B`/`B*`/`b`/`b*`/`n` with nonzero/even-odd fills),
  color (`g`/`G`/`rg`/`RG`/`k`/`K`/`sc`/`scn`/`SC`/`SCN`, CMYK to RGB),
  text objects (`BT`, `Tf`, `Tc`, `Tw`, `Tz`, `TL`, `Td`, `TD`, `Tm`, `T*`,
  `Tj`, `'`, `"`, `TJ`) with positioned runs and approximate advances,
  clipping markers (`W`/`W*` counted in `clips_ignored`), and Form/Image
  `XObject` dispatch (`Do`; Form recursion depth 8 with `/Matrix` and path
  restore; Image XObjects counted in `images_skipped`). Inline images
  (`BI`/`ID`/`EI`) are rejected as `Unsupported("inline image")`, and
  content dictionaries as `Unsupported("content dictionary")`, matching
  upstream.
- Page geometry: page-tree `/MediaBox` inheritance, `/CropBox` intersection,
  normalized `/Rotate` (`0`/`90`/`180`/`270`), visible dimensions after
  rotation, cycle/depth/pages bounds, and typed `PdfError` failures.
- Rasterizer: straight RGBA8 white background, deterministic scanline fills
  (nonzero and even-odd), cubic Bezier flattening, round pixel-coverage
  stroke approximation, page rotation mapping, and edge/area limits.
- Document value support: PDF real numbers (`Value.Real(f64)`) now parse for
  object dictionaries/arrays and page boxes alongside integers, without
  changing existing text extraction behavior.
- Tests: 33 passing (26 prior tests preserved + 5 upstream render tests + 2
  additional Blood tests for images/clips/limits, CMYK/CropBox/multi-page).
  The Rust reference at `80d9660b` carries 7 tests total (`content` 1,
  `document` 6, `render` 5).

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
- Form `/Matrix` is accepted but ignored by text extraction (there is no
  text layout); the renderer applies it to Form XObject geometry.
- Indirect `/Length` on an xref stream is resolved only if the referenced
  integer object is a direct `id gen obj INT endobj` written at a line
  boundary; compressed or unusual length objects are rejected.
- Image `XObjects` are skipped by text extraction and the renderer (counted in
  `images_skipped`), inline images are rejected by the display-list builder
  (matching upstream), and shading/pattern/soft-mask/transparency operators are
  not rasterized. Text runs are emitted as positioned strings only; embedded
  font widths and glyph outlines are not interpreted. Clipping operators are
  counted (`clips_ignored`) but do not restrict rasterization.
- Encryption and linearization are out of scope.

Tests: 33 passing tests covering the original reference cases (updated where
filter/predictor rejection became supported behavior), generated xref-stream,
object-stream, predictor, filter-chain, incremental/hybrid, indirect xref
length, content/font/Form fixtures, inline image skipping, Standard/MacRoman
encoding and indirect encoding dictionaries, direct and named/Form
`/ActualText` properties, DCT JPEG filter decode plus DCT Image XObject skipping, generated
CCITT Group 3/4 fax fixtures plus libtiff-compatible G3/G4 strips, and the
renderer display-list/rasterization cases (paths/colors/text, raster
transforms, rotation, Form XObject with even-odd fill, strokes/defaults,
image/clip counters and bounds, CMYK/CropBox/multi-page).
