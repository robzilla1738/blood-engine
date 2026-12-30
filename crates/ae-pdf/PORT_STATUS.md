# ae-pdf Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-pdf`
(namespace `ae.pdf`).

Rendering and display lists (parity with upstream `render.rs` at `80d9660b`,
extended with image, clipping, shading, and pattern rasterization):

- `page_count`, `page_display_list`, and `render_page` expose `DisplayList`,
  `DrawOp`, `Path`, `PathCommand`, `Point`, `RasterPage`, `TextRun`, and the
  `MAX_RASTER_EDGE` / `MAX_RASTER_PIXELS` / `MAX_DISPLAY_ITEMS` constants in
  namespace `ae.pdf`. `DisplayList.operations` keeps the vector path
  `FillPath`/`StrokePath` operations in content order for compatibility, while
  `DisplayList.layers` (`RenderOp.Path` / `RenderOp.Image` / `RenderOp.Shading`)
  carries the complete ordered display list used by the rasterizer.
- Content interpretation: graphics-state stack (`q`/`Q`), CTM (`cm`), line
  width (`w`), paths (`m`, `l`, `c`, `v`, `y`, `re`, `h`), painting
  (`f`/`F`/`f*`/`S`/`s`/`B`/`B*`/`b`/`b*`/`n` with nonzero/even-odd fills),
  color (`g`/`G`/`rg`/`RG`/`k`/`K`/`sc`/`scn`/`SC`/`SCN`, CMYK to RGB),
  text objects (`BT`, `Tf`, `Tc`, `Tw`, `Tz`, `TL`, `Td`, `TD`, `Tm`, `T*`,
  `Tj`, `'`, `"`, `TJ`) with positioned runs and approximate advances,
  text rendering mode (`Tr`; modes 4–7 add an approximate glyph-box clip),
  clipping paths (`W`/`W*` capture the current path with its winding rule and
  enforce it on subsequent fills, strokes, images, shadings, and patterns,
  restored by `Q`; `clips_ignored` counts applied clipping operators),
  shadings (`sh`), ExtGState alpha (`gs` with `/ca`/`/CA`), patterns
  (`/Pattern cs` + `scn`), and Form/Image `XObject` dispatch (`Do`; Form
  recursion depth 8 with `/Matrix` and path restore; Form `/Matrix` applied by
  the renderer). Inline images (`BI`/`ID`/`EI`) are parsed and rasterized;
  content dictionaries as operands remain `Unsupported("content dictionary")`,
  matching upstream.
- Page geometry: page-tree `/MediaBox` inheritance, `/CropBox` intersection,
  normalized `/Rotate` (`0`/`90`/`180`/`270`), visible dimensions after
  rotation, cycle/depth/pages bounds, and typed `PdfError` failures.
- Rasterizer: straight RGBA8 white background, deterministic scanline fills
  (nonzero and even-odd), cubic Bezier flattening, round pixel-coverage
  stroke approximation, clipping-path intersection in screen space, image
  sampling with unit-square CTM inverse mapping and alpha compositing,
  per-pixel axial/radial shading evaluation, pattern-expanded layers, page
  rotation mapping, and edge/area limits.
- Document value support: PDF real numbers (`Value.Real(f64)`) now parse for
  object dictionaries/arrays and page boxes alongside integers, without
  changing existing text extraction behavior.
- Tests: 47 passing (39 prior tests preserved; the existing render test that
  asserted images/clips were skipped and inline images rejected was updated to
  the new decoded/enforced behavior, plus 8 new Blood tests covering image
  color spaces/masks/filters/SMask/inline images, DCT/Flate/ASCIIHex/CCITT
  images, clipping/`Q` restore, axial/radial shadings, ExtGState alpha,
  tiling patterns, and text clipping). The Rust reference at `80d9660b`
  carries 12 tests total (`content` 1, `document` 6, `render` 5); all 12 are
  represented in this Blood package.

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
  `DCTDecode`/`DCT`. Image XObject streams retain their raw filter bytes until
  image decoding so image-specific parameters (`/Width`/`/Height` as CCITT
  `/Columns`/`/Rows`, color space, decode arrays) are applied correctly. DCT
  streams are JPEG-validated and decoded through `ae-codec` into canonical
  straight RGBA8 pixels. All outputs stay under bounded limits; malformed data
  maps to typed `PdfError` values.
- `CCITTFaxDecode`/`CCF` Group 3 1-D, Group 3 2-D mixed (T.4 line tags), and
  Group 4 2-D (T.6 pass/horizontal/vertical modes, EOFB) fax decoding into
  packed MSB-first 1-bit rows, honoring `/K`, `/Columns`, `/Rows`,
  `/EndOfLine`, `/EncodedByteAlign`, `/EndOfBlock`, `/BlackIs1`, and
  `/DamagedRowsBeforeError` (negative `/K` treated as Group 4). Image decoding
  defaults `/Columns`/`/Rows` to `/Width`/`/Height` when absent, then converts
  the 1-bit samples through the image color space, decode handling, and
  ImageMask stencil path.
- Predictors: TIFF predictor 2 (1/2/4/8/16-bit horizontal differencing) and
  PNG predictors 10–15 (None/Sub/Up/Average/Paeth/optimum per-row tags).
- Content extraction: `Tj`, `TJ`, `'`, `"`, `T*`, `Tf`, and `Do`; Form
  XObject recursion (depth 8, shared content budget), image XObjects skipped
  for text extraction; content dictionaries parsed for marked content;
  inherited page/resources lookup.
- Inline images (`BI`/`ID`/`EI`) are skipped by text extraction and parsed
  into dictionary entries plus payload by the display-list builder: an
  explicit `/L` or `/Length` is honored when it lands on `EI`, otherwise the
  payload is scanned for a whitespace-delimited `EI` terminator. Payload bytes
  are never interpreted as content operators. Inline image pixels are decoded
  and rasterized with the same color-space, filter, mask, and alpha path as
  image XObjects.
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
- Image decoding and rasterization: image XObjects and inline images are
  decoded into straight RGBA8 and composited over the page with the CTM,
  `/Decode` arrays, and clipping. Supported color spaces are DeviceGray,
  DeviceRGB, DeviceCMYK, Indexed (with palette lookup), CalGray, CalRGB, and
  ICCBased profiles whose `/N` selects 1/3/4 components. Supported sample
  depths are 1/2/4/8/16 bits; unusual crop/Interpolate flags are ignored.
  ImageMask stencils paint the current fill color (with `/Decode [1 0]`
  inversion), and gray soft-mask images (`/SMask`) multiply alpha.
- Clipping: `W`/`W*` build page-space clip paths that intersect in the
  rasterizer for fills, strokes, images, shadings, and pattern tiles; `q`/`Q`
  save and restore the clip stack with the rest of the graphics state.
  `Tr` modes 4–7 add an approximate text glyph-box clip using the current
  text and CTM matrices.
- Shadings: `sh` supports ShadingType 2 (axial) and ShadingType 3 (radial)
  with `/Extend` clamping, DeviceGray/RGB/CMYK/Indexed shadings, and function
  types 2 (exponential) and 3 (stitching), sampled into a 256-entry RGB LUT.
- Patterns: tiling PatternType 1 cells are interpreted once and repeated
  across the fill path bounding box (bounded by 4096 tiles), with cell
  `/Matrix`, `/BBox` clipping, and the fill path clip attached to each tile;
  shading PatternType 2 wraps the shading with the fill clip. Uncolored
  patterns seed the cell graphics state with the current fill color.
- Transparency: ExtGState `gs` honors `/ca` and `/CA` alpha values; image
  `/SMask` gray masks multiply alpha.

Honest gaps:

- `JPXDecode`, `JBIG2Decode`, `Crypt`, and other filters outside the list
  above are still `Unsupported("filter")`. `CCITTFaxDecode` T.6 2-D extension
  codes are `Unsupported("ccitt extension")`; `/DamagedRowsBeforeError`
  recovery only resynchronizes Group 3 streams with `/EndOfLine` and
  `/EndOfBlock`; Group 3 mixed streams require the T.4 line tag bit after
  each EOL; `/EncodedByteAlign` aligns after each row.
- DCTDecode consumes `ae-codec`'s canonical straight RGBA8 pixels (with its
  Exif-orientation handling), verifies decoded dimensions against the image
  dictionary, and ignores image `/Decode` arrays/color-space conversion for
  DCT data (ae-codec already converts CMYK/YCCK JPEGs). Pixel dimensions come
  from the JPEG frame and must match `/Width`/`/Height`.
- Image color spaces: Separation, DeviceN, Lab, and arbitrary ICC profile
  color transforms are unsupported; ICCBased uses `/N` to choose the
  component count without applying the profile's color transform. Form
  `/SMask` soft masks in ExtGState are not implemented (only `/ca`/`/CA` and
  image `/SMask`), and non-normal `/BM` blend modes are not implemented.
- Shading function types 0 (sampled) and 4 (PostScript calculator) are
  `Unsupported("function")`; shading patterns only support types 2/3 through
  the same path; no anti-aliasing is applied to shading or image samples.
- PatternType 1 tiling is expanded into display-list layers at build time and
  bounded to 4096 tiles; patterns apply only to fills (not strokes), pattern
  cell operations that would themselves emit patterns recursively are bounded
  by the same depth limit, and uncolored pattern semantics are approximated by
  seeding the cell state's fill/stroke colors.
- Clipping is enforced with point-in-polygon tests on flattened clip paths
  (no anti-aliased edges). Text clipping for `Tr` modes 4–7 uses an
  approximate glyph box rather than glyph outlines, and text rendering mode
  3 (invisible text) still records text runs. Embedded font widths and glyph
  outlines are still not interpreted; `TextRun` carries positioned text only.
- `images_skipped` remains in `DisplayList` for API compatibility but is 0
  when all encountered images are decoded and rasterized; offsets outside
  path operations are in `DisplayList.layers` rather than `operations`.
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
- Encryption and linearization are out of scope.

Tests: 47 passing tests covering the original reference cases (updated where
filter/predictor rejection became supported behavior), generated xref-stream,
object-stream, predictor, filter-chain, incremental/hybrid, indirect xref
length (line-boundary direct plus irregular direct and compressed ObjStm
cases), content/font/Form fixtures, inline image skipping, Standard/MacRoman
encoding and indirect encoding dictionaries, direct and named/Form
`/ActualText` properties, DCT JPEG filter decode plus DCT Image XObject
skipping, generated CCITT Group 3/4 fax fixtures plus libtiff-compatible
G3/G4 strips, CMap code space/variable-length and CID/Identity/predefined
Unicode/CIDToGIDMap cases, built-in Standard/WinAnsi/Symbol/ZapfDingbats and
PDFDocEncoding defaults, renderer display-list/rasterization cases
(paths/colors/text, raster transforms, rotation, Form XObject with even-odd
fill and Form `/Matrix`, strokes/defaults, CMYK/CropBox/multi-page), and new
Image XObject / inline image decoding (Gray/RGB/CMYK/Indexed/ImageMask/SMask,
Flate/ASCIIHex/RunLength/CCITT/DCT), clipping with `W`/`W*` and `Q` restore,
axial/radial shadings, ExtGState alpha, tiling patterns, and text-mode
clipping cases.
