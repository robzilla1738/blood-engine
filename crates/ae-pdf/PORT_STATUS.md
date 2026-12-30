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
  The Rust reference at `80d9660b` carries 12 tests total (`content` 1,
  `document` 6, `render` 5); all 12 are represented in this Blood package.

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
- Font decoding and CMaps: ToUnicode and Type0 encoding CMap streams parse
  `begincodespacerange`/`endcodespacerange` (1–4 byte ranges),
  `beginbfchar`/`endbfchar`, `beginbfrange`/`endbfrange` (hex-sequence and
  array destinations), `begincidchar`/`endcidchar`, and
  `begincidrange`/`endcidrange`; decoding selects the matching code length
  from the code space ranges, so variable-length 1–4 byte codes resolve.
  Type0 `/Encoding` supports `/Identity-H`, `/Identity-V`, predefined
  `Uni*-UCS2-*`/`Uni*-UTF16-*` Unicode CMaps (decoded as UTF-16BE), and
  encoding CMap streams mapping character codes to CIDs. `/CIDToGIDMap`
  accepts `/Identity` or a validated 2-bytes-per-CID stream; when ToUnicode is
  absent, text extraction falls back to the mapped GID (or CID when the map is
  identity). Simple-font `/Encoding` accepts a name or dictionary (direct or
  indirect), with `/BaseEncoding` (`StandardEncoding`, `MacRomanEncoding`,
  `WinAnsiEncoding`, `PDFDocEncoding`, `SymbolEncoding`,
  `ZapfDingbatsEncoding`) and `/Differences` glyph names (`uniXXXX`/`uXXXX`,
  ASCII, punctuation, and common Latin-1/accented names). Without
  `/Encoding`, simple fonts choose a subtype/base-font default:
  `StandardEncoding` for Type1/MMType1, `WinAnsiEncoding` for
  TrueType/other simple fonts, and the built-in Symbol/ZapfDingbats tables
  (including a six-letter subset prefix on `/BaseFont`).
- Form XObjects are accepted with a `/Matrix`; the renderer applies it to Form
  geometry, while text extraction is content stream order only so the matrix
  is not applied to any layout.
- Indirect `/Length` on an xref stream is resolved from a direct integer
  object at any token boundary (including irregular same-line/comment
  formatting), or from an object stream found by scanning `/Type /ObjStm`
  containers with a direct length.

Honest gaps:

- Inline image pixels are not decoded and image XObjects are skipped for text
  extraction and rasterization (`images_skipped`); `JPXDecode`, `JBIG2Decode`,
  `Crypt`, and other filters outside the list above are still
  `Unsupported("filter")`.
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
- Type0 CMaps do not follow `/UseCMap` chains or load external/predefined
  CJK encodings (e.g. `Adobe-GB1` ordering); without `ToUnicode`, CIDs/GIDs
  are exposed as a deterministic scalar fallback rather than registry
  Unicode. Embedded CFF/Type1 font programs, glyph outlines, and embedded
  font `/FontFile` encodings are not interpreted.
- Simple font built-in defaults use the standard encoding tables
  (Standard/WinAnsi/Symbol/ZapfDingbats/PDFDocEncoding); `MacExpertEncoding`,
  full glyph-list names beyond the common `glyph_text` table, and arbitrary
  embedded Type 1/TrueType built-in encodings are not parsed.
- Form `/Matrix` is accepted and applied by the renderer; text extraction has
  no text layout, so the matrix has no effect there.
- Indirect `/Length` on an xref stream resolves direct integer objects at any
  token boundary and compressed integers in object streams whose own
  `/Length` is a direct integer; an object stream with an indirect
  `/Length`, or one that requires encrypted decoding, is not resolved.
- Image `XObjects` are skipped by text extraction and the renderer (counted in
  `images_skipped`), inline images are rejected by the display-list builder
  (matching upstream), and shading/pattern/soft-mask/transparency operators are
  not rasterized. Text runs are emitted as positioned strings only; embedded
  font widths and glyph outlines are not interpreted. Clipping operators are
  counted (`clips_ignored`) but do not restrict rasterization.
- Encryption and linearization are out of scope.

Tests: 39 passing tests covering the original reference cases (updated where
filter/predictor rejection became supported behavior), generated xref-stream,
object-stream, predictor, filter-chain, incremental/hybrid, indirect xref
length (line-boundary direct plus irregular direct and compressed ObjStm
cases), content/font/Form fixtures, inline image skipping, Standard/MacRoman
encoding and indirect encoding dictionaries, direct and named/Form
`/ActualText` properties, DCT JPEG filter decode plus DCT Image XObject
skipping, generated CCITT Group 3/4 fax fixtures plus libtiff-compatible
G3/G4 strips, CMap code space/variable-length and CID/Identity/predefined
Unicode/CIDToGIDMap cases, built-in Standard/WinAnsi/Symbol/ZapfDingbats and
PDFDocEncoding defaults, and the renderer display-list/rasterization cases
(paths/colors/text, raster transforms, rotation, Form XObject with even-odd
fill and Form `/Matrix`, strokes/defaults, image/clip counters and bounds,
CMYK/CropBox/multi-page).
