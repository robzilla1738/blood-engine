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
  text rendering mode (`Tr`; modes 4–7 add an approximate glyph-box clip and
  mode 3 suppresses display-list text runs while `extract_text` still returns
  the invisible text), clipping paths (`W`/`W*` capture the current path with
  its winding rule and enforce it on subsequent fills, strokes, images,
  shadings, and patterns, restored by `Q`; `clips_ignored` counts applied
  clipping operators), shadings (`sh`), ExtGState alpha (`gs` with
  `/ca`/`/CA`), blend modes (`/BM`), Form soft masks (`/SMask`), patterns
  (`/Pattern cs` + `scn`/`SCN`), and Form/Image `XObject` dispatch (`Do`; Form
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
- Tests: 90 passing (64 prior tests preserved — updated stale `JPXDecode`
  unknown-filter assertions to test genuinely unknown filter names and
  `JPXDecode` signature rejection — plus 26 new tests covering Standard
  Security Handler R2–R6 encryption with OpenSSL vectors and encrypted `ObjStm`
  + `XRef` streams, pure-Blood `JPXDecode` JPEG 2000 against real `ffmpeg`
  fixtures, pure-Blood `JBIG2Decode` segments/MQ/Annex A/B/MMR/refinement/
  halftones, and end-to-end `render_page` tests for both `JPXDecode` and
  `JBIG2Decode` with indirect `/JBIG2Globals`). The
  Rust reference at `80d9660b` carries 12 tests total (`content` 1,
  `document` 6, `render` 5); `git diff 47e5ce48..80d9660b -- crates/ae-pdf`
  only touches `src/document.rs`, `src/lib.rs`, and `src/render.rs` (no
  upstream test files were added in that range), and all 12 reference tests
  are represented in this Blood package. Rust 12 tests vs Blood 64 tests.

Implemented beyond the Rust reference crate scope:

- Classic cross-reference tables, incremental `/Prev` chains, and PDF 1.5
  cross-reference streams (`/Type /XRef`, `/W`, `/Index`, direct or indirect
  `/Length` for a direct integer length object, bounded by `MAX_OBJECTS` and a
  64-section chain limit).
- Object streams (`/Type /ObjStm`, `/N`, `/First`) with compressed-object
  resolution and cycle/limit checks. Hybrid-reference `/XRefStm` supplements
  classic tables.
- Filter chains: `FlateDecode`/`Fl`, `LZWDecode`/`LZW` (with `EarlyChange`),
  `ASCIIHexDecode`/`AHx`, `ASCII85Decode`/`A85`, `RunLengthDecode`/`RL`,
  `DCTDecode`/`DCT`, `JPXDecode`/`JPX`, `JBIG2Decode`/`JBIG2`, and
  `/Crypt /Identity` (stripped before stream filter execution). Image XObject
  streams retain their raw filter bytes until image decoding so image-specific
  parameters (`/Width`/`/Height` as CCITT `/Columns`/`/Rows`, `/JBIG2Globals`,
  color space, decode arrays) are applied correctly. DCT and JPX streams
  decode into canonical straight RGBA8 pixels; image `/Decode` arrays (1/3
  components) and ICCBased RGB matrix profiles are applied to the decoded
  pixels. All outputs stay under bounded limits; malformed data maps to typed
  `PdfError` values.
- `JPXDecode`/`JPX` (pure-Blood ISO/IEC 15444-1 JPEG 2000 decoder in
  `jpx.blood`): bare J2K codestreams and JP2 containers (`ftyp`/`jp2h`/`ihdr`/
  `colr`/`pclr`/`cmap`/`cdef`/`jp2c`), `SOC`/`SIZ`/`COD`/`COC`/`QCD`/`QCC`/
  `POC`/`RGN`/`PPM`/`PPT`/`SOT`/`SOD`/`EOC`, Annex C MQ arithmetic coder, tag
  trees, all 5 progression orders (`LRCP`/`RLCP`/`RPCL`/`PCRL`/`CPRL` + `POC`),
  Tier-1 EBCOT, 5-3 integer and 9-7 float DWT (multi-tile, odd/1x1), RCT/ICT,
  1–16-bit signed/unsigned, `GRAY`/`RGB`/`RGBA`/`CMYK`/`sYCC`, `pclr`+`cmap`
  palette expansion, and `cdef` premultiplied-to-straight alpha.
- `JBIG2Decode`/`JBIG2` (pure-Blood ISO/IEC 14492 decoder in `jbig2.blood`):
  embedded PDF streams + indirect page-0 `/JBIG2Globals`, symbol dictionary
  (`0`), text regions (`4`/`6`/`7`), pattern dictionary (`16`), halftone
  regions (`20`/`22`/`23`), generic regions (`36`/`38`/`39`, MQ + T.6 MMR
  reusing `filters.blood`), refinement regions (`40`/`42`/`43`), page/stripe/
  EOF/profile/custom-Huffman/extension segments (`48`/`49`/`50`/`51`/`52`/`53`/
  `62`), Annex E MQ coder, all 14 Annex A integer decoders + `IAID`, and all
  15 Annex B Huffman tables (B.1–B.15) + Annex B.3 canonical code builder.
  Output inverts JBIG2 polarity to PDF default (`0 = black, 1 = white`) with
  trailing row pad bits cleared to `0`.
- Standard Security Handler encryption (`crypt.blood`, ISO 32000-1 §7.6 &
  ISO 32000-2 §7.6.4): R2 (RC4-40), R3 (RC4-128), R4 (RC4-128 / AES-128-CBC,
  `/EncryptMetadata false`, `/Crypt /Identity`), R5 (AES-256-CBC SHA-256), and
  R6 (AES-256-CBC Algorithm 2.B), user and owner password verification, empty
  user password auto-open, per-object string & stream decryption (including
  encrypted `ObjStm` streams without double-decrypting inner objects), plus
  `is_encrypted`, `extract_text_with_password`, `page_count_with_password`,
  `page_display_list_with_password`, and `render_page_with_password`.
- `CCITTFaxDecode`/`CCF` Group 3 1-D, Group 3 2-D mixed (T.4 line tags), and
  Group 4 2-D (T.6 pass/horizontal/vertical modes, T.6 uncompressed mode
  extension `0000001xxx` with `xxx = 111` decoding literal zero-run pels and
  exit tag, EOFB) fax decoding into packed MSB-first 1-bit rows, honoring
  `/K`, `/Columns`, `/Rows`, `/EndOfLine`, `/EncodedByteAlign` (aligned after
  rows for both Group 3 and Group 4), `/EndOfBlock`, `/BlackIs1`, and
  `/DamagedRowsBeforeError` (negative `/K` treated as Group 4). A declared
  `/Rows` count that is not reached before input ends returns typed
  `Truncated("ccitt")`. Image decoding defaults `/Columns`/`/Rows` to
  `/Width`/`/Height` when absent, then converts the 1-bit samples through the
  image color space, decode handling, and ImageMask stencil path.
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
  encoding CMap streams mapping character codes to CIDs. CMap streams follow
  `/UseCMap` chains (stream references recursively, plus Identity-H/V and
  predefined Unicode CMap names) for both ToUnicode and encoding CMaps, with
  local entries overriding inherited ones. `/CIDToGIDMap`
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
  is not applied to any layout. Simple Type 1 fonts without a PDF `/Encoding`
  (or with only `/Differences`) read the cleartext `/Encoding StandardEncoding`
  / name / name-array / `dup code /name put` entries of an embedded `/FontFile`
  program as their built-in base encoding.
- Indirect `/Length` on an xref stream is resolved from a direct integer
  object at any token boundary (including irregular same-line/comment
  formatting), or from an object stream found by scanning `/Type /ObjStm`
  containers, including containers whose own `/Length` is an indirect
  direct-integer reference (recursion bounded to 8 levels).
- Image decoding and rasterization: image XObjects and inline images are
  decoded into straight RGBA8 and composited over the page with the CTM,
  `/Decode` arrays, and clipping. Supported color spaces are DeviceGray,
  DeviceRGB, DeviceCMYK, Indexed (palette pre-converted through any supported
  base, including Lab, Separation, DeviceN, and ICCBased), CalGray, CalRGB,
  Lab (WhitePoint + Range, Bradford-adapted XYZ to sRGB), Separation and
  DeviceN with type 0/2/3/4 tint transforms to Gray/RGB/CMYK/Lab alternates,
  and ICCBased profiles: `/N` selects 1/3/4 components and RGB matrix display
  profiles are parsed through `ae-codec.parse_icc_profile` and applied to
  image and content color samples. The same color
  resolution runs for image XObjects, inline images, shadings, and content
  `cs`/`CS` + `sc`/`scn`/`SC`/`SCN` operators. Supported sample depths are
  1/2/4/8/16 bits; unusual crop/Interpolate flags are ignored. ImageMask
  stencils paint the current fill color (with `/Decode [1 0]` inversion), and
  gray soft-mask images (`/SMask`) multiply alpha.
- Clipping: `W`/`W*` build page-space clip paths that intersect in the
  rasterizer for fills, strokes, images, shadings, and pattern tiles; stroke
  clips use the current line width to clip pattern strokes to the stroked
  region. `q`/`Q` save and restore the clip stack with the rest of the
  graphics state. `Tr` modes 4–7 add an approximate text glyph-box clip using
  the current text and CTM matrices; simple-font `/FirstChar`/`/Widths`,
  `/FontDescriptor /MissingWidth`, and Type 0 `/DW`/`/W` entries drive text
  advances and clip widths.
- Shadings: `sh` supports ShadingType 1 (function-based, 33x33 grid sampled
  with `/Domain` and `/Matrix`), ShadingType 2 (axial), and ShadingType 3
  (radial) with `/Extend` clamping, DeviceGray/RGB/CMYK/Indexed/Lab/
  Separation/DeviceN shadings, and function types 0 (bounded multi-dimensional
  sampled interpolation with `/Order` validated as 1), 2 (exponential),
  3 (stitching), and 4 (PostScript calculator subset with procedures,
  arithmetic, stack, comparison, control operators, `for`/`repeat` loops, and
  string literals with `length`/`get`/`put`/`getinterval`/`putinterval`),
  sampled into a 256-entry RGB LUT (or the type 1 grid).
- Patterns: tiling PatternType 1 cells are interpreted once and repeated
  across the fill or stroke path bounding box (bounded by 4096 tiles), with
  cell `/Matrix`, `/BBox` clipping, paint fills/strokes via `scn`/`SCN`, and
  the paint clip attached to each tile; shading PatternType 2 wraps the
  shading with the paint clip. Colored patterns (PaintType 1) use cell
  colors; uncolored patterns (PaintType 2) inherit the color selected through
  `[/Pattern base]` color spaces and `scn`/`SCN` and suppress color-setting
  operators inside the cell stream. `/TilingType` is validated to 1..3.
- Transparency: ExtGState `gs` honors `/ca` and `/CA` alpha values, `/BM`
  blend modes (Normal, Multiply, Screen, Overlay, Darken, Lighten, ColorDodge,
  ColorBurn, HardLight, SoftLight, Difference, Exclusion, Hue, Saturation,
  Color, Luminosity), and `/SMask` soft masks with Alpha or Luminosity
  semantics (Form `/G` with `/BBox`, `/Matrix`, `/Resources`, or Image `/G`
  mapped through the current CTM), `/TR` transfer functions sampled into a
  256-entry table, and `/BC` luminosity backdrops. Image `/SMask` gray masks
  multiply alpha and an image SMask `/Matte` array un-premultiplies the
  parent image colors before compositing.

Honest gaps:

- Non-`Identity` `/Crypt` filters outside the document `StmF`/`StrF`,
  non-`Standard` security handlers, and filters outside the list above are
  still `Unsupported`. `CCITTFaxDecode` T.6 2-D
  extension selectors other than `xxx = 111` (uncompressed mode) are
  fail-closed `Unsupported("ccitt extension")`, and 1-D Group 3 uncompressed
  mode (`000000001111`) is not decoded; `/DamagedRowsBeforeError` recovery
  only resynchronizes Group 3 streams with `/EndOfLine` and `/EndOfBlock`;
  Group 3 mixed streams require the T.4 line tag bit after each EOL.
- `JPXDecode`: JP2 `colr` `meth == 2`/`3` (ICC profiles) are skipped safely
  and fall back to component-count/`cdef` mapping without ICC LUT transforms;
  `sYCC` (`enum_cs=18`) uses ISO/IEC 15444-1 full-range equations with
  nearest-neighbor chroma upsampling; `CMYK` (`enum_cs=12`) uses `(1-C)*(1-K)`.
- `JBIG2Decode`: verified via local T.88 MQ/Annex A/B/MMR encoders and Python
  cross-checks (`jbig2dec`/`jbig2enc` are not installed on this Mac); single-page
  PDF decode stops on segment `49`/`51`; halftone MMR consumes optional 24-bit
  EOFB per plane and clamps out-of-range gray indices.
- DCTDecode consumes `ae-codec`'s canonical straight RGBA8 pixels (with its
  Exif-orientation handling), verifies decoded dimensions against the image
  dictionary, applies `/Decode` for 1- and 3-component data and RGB ICCBased
  matrix profiles, but does not remap `/Decode` for 4-component CMYK JPEGs or
  reconstruct non-RGB/Indexed JPEG color spaces (ae-codec already converts
  CMYK/YCCK JPEGs). Pixel dimensions come from the JPEG frame and must match
  `/Width`/`/Height`.
- Image/color spaces: ICCBased applies only RGB matrix `mntr`/`spac` profiles
  through `ae-codec`; N=1/N=4 profiles and LUT/non-matrix profiles fall back
  to component count without a transform. Indexed palettes are pre-converted
  through supported bases (including Lab, Separation, DeviceN, ICCBased), so
  Separation/DeviceN tint alternates remain limited to Gray/RGB/CMYK/Lab (no
  Pattern alternate).
- Shading: ShadingTypes 4–7 (mesh shadings) remain `Unsupported("shading")`;
  function type 4 still lacks a few PostScript operators (e.g. `cvs`, `cvx`,
  `search`, `anchorsearch`, `token`), sampled functions reject `Order != 1`
  as typed `Unsupported("function order")` rather than interpolating higher
  orders, and inputs are limited to 1,000,000 output samples; no
  anti-aliasing is applied to shading or image samples.
- Patterns: tiling is expanded into display-list layers at build time and
  bounded to 4096 tiles; pattern cell recursion is bounded by the form depth
  limit; `/TilingType` 1/2/3 are all rasterized with the same vector tiling
  geometry (device-spacing/no-distortion refinements for types 2/3 are not
  distinguished). Pattern cell soft masks and outer soft masks are combined
  by attaching the outer mask to emitted tiles; a soft-mask dictionary
  `/Matte` is parsed and carried but group masks have no pre-blended matte to
  remove (image SMask `/Matte` is applied).
- Clipping is enforced with point-in-polygon tests on flattened clip paths
  (no anti-aliased edges), and stroke clipping uses the round-cap distance
  test of the stroke rasterizer. Text clipping for `Tr` modes 4–7 uses an
  approximate glyph box rather than glyph outlines; simple-font widths are
  read from `/FirstChar`/`/Widths`/`/MissingWidth`, and Type 0 widths now
  honor `/DW` and `/W` range/array entries (default 1000). `TextRun` carries
  positioned text only; embedded font glyph outlines are not interpreted.
- `images_skipped` remains in `DisplayList` for API compatibility but is 0
  when all encountered images are decoded and rasterized; offsets outside
  path operations are in `DisplayList.layers` rather than `operations`.
- Named `/Properties` entries that lack `/ActualText` (or resolve to non-bytes)
  are ignored; an unknown property name on `BDC` leaves enclosed text as-is.
- Type0 CMaps follow `/UseCMap` chains for stream references plus
  Identity-H/V and predefined Unicode CMap names, but do not load external
  predefined CJK encodings (e.g. `GBK-EUC-H`, `Adobe-GB1` ordering); without
  `ToUnicode`, CIDs/GIDs are exposed as a deterministic scalar fallback
  rather than registry Unicode. Embedded CFF/Type1 font glyph outlines are
  not interpreted; embedded Type 1 cleartext `/Encoding` names/arrays/`dup`
  entries are parsed, but encrypted `eexec` Type 1 sections and TrueType
  `cmap`/`post` tables are not parsed.
- Simple font built-in defaults use the standard encoding tables
  (Standard/WinAnsi/Symbol/ZapfDingbats/PDFDocEncoding); `MacExpertEncoding`
  and full glyph-list names beyond the common `glyph_text` table are not
  parsed.
- Form `/Matrix` is accepted and applied by the renderer; text extraction has
  no text layout, so the matrix has no effect there.
- Indirect `/Length` on an xref stream resolves direct integer objects at any
  token boundary and compressed integers in object streams, including object
  streams whose own `/Length` is an indirect direct-integer reference
  (recursive with an 8-level bound); an object stream that requires
  encrypted decoding is not resolved.
- Linearization is out of scope; indirect `/Length` bootstrap on an xref
  stream itself does not decrypt an encrypted object stream prior to loading
  `/Encrypt`.

Tests: 53 passing tests covering the original reference cases (updated where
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
axial/radial shadings, ExtGState alpha, tiling patterns, text-mode clipping,
blend modes, ExtGState Form `/SMask` alpha/luminosity masks, Separation/
DeviceN/Lab images and content colors, sampled and calculator shading
functions, stroke and uncolored patterns, invisible text mode 3 with font
widths, and CCITT Group 4 byte alignment/truncation cases.
