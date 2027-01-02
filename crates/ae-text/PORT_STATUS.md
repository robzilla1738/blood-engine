# ae-text Blood port status

This package is the Blood 0.0.26 edition of `crates/ae-text`
(namespace `ae.text`).

## Status

- **Tests:** 258 passing tests in `blood test crates/ae-text` (T276 adds 5
  tests: composite CBDT format 9 PNG component decode + malformed rejection,
  compact `ClusterGlyphs` round-trip and `Cluster.glyph_list` parity, and TTC
  collection name inspection / owned-buffer parse; T234 adds 1 callback-free
  compressed WOFF1 test; T228 adds 3 real WOFF2+Brotli fixture tests; T94 baseline
  had 178; T101 added fixed-point arithmetic/encoding/caret/FeatureLookups
  coverage, Khmer/Burmese dictionary tests, and a UTF-8 fuzz regression test;
  T121 added a handcrafted outline fixture for GDEF CaretValue format 2; T136
  added COLR v0/v1 layer and CPAL palette coverage; T166 adds 35 tests = all
  28 upstream `ae-text` tests from Rust `80d9660b` plus 7 focused synthetic
  fixtures for COLR v1 paint, sbix/CBDT bitmaps, typed CPAL palettes,
  `parse_font_style`, slant-axis/descriptor resolution, and `ch`/glyph
  advances; T209 adds 13 focused parity tests for COLR v1 variation deltas
  (PaintVarSolid/LinearGradient/Translate/Transform, VarColorStop, ClipBox
  format 2), COLR v1 paint cycle rejection and PaintGlyph2, EBDT/EBLC formats
  1/5/9, CBDT formats 6/19 and IndexSubtable 5, and TTC collection indexing;
  T212 maps U+00A0 NO-BREAK SPACE to the ASCII space glyph in the builtin
  cmap so `&nbsp;` shapes with the face's space advance instead of the
  missing-glyph em).
  Rust `crates/ae-text` has 158 `#[test]` functions at `80d9660b` (up from
  130 at `47e5ce48`); Blood has 252 because it also carries Blood-only
  CFF/CFF2/outline/caret fixtures not present in the Rust reference crate,
  plus T228's real WOFF2/Brotli integration fixtures and T234's callback-free
  WOFF1 zlib fixture.
- **CFF / CFF2 outlines:** path construction, hints, local/global subroutines,
  FDSelect formats 0/3/4, CID fonts, CFF2 `blend`/`vsindex` variation, legacy
  `seac` composition (rejected in CID-keyed fonts per spec), charsets 0-2 and
  predefined Standard/Expert/ExpertSubset charsets, and glyph names via
  `Face.glyph_name`. CFF2 has no charset or string INDEX by format, so CFF2
  glyph names remain `None`.
- **CFF Type 2 arithmetic:** stack arithmetic uses 16.16 fixed-point semantics
  matching FreeType (`FT_MulFix`, `FT_DivFix`, `FT_SqrtFixed` rounding,
  saturation of overflow/underflow and division by zero; `add`, `sub`, `mul`,
  `div`, `neg`, `abs`, `sqrt`, comparison/boolean operators, `drop`, `exch`,
  `index`, `roll`, `dup`, `put`, `get`, `ifelse`). `random` uses FreeType's
  xorshift32 stream seeded from Private DICT `initialRandomSeed` and glyph id;
  because outline extraction is pure, the stream is deterministic per glyph
  instead of persisting mutably across separate glyph loads.
- **CFF encoding API:** `Face.cff_encoding_glyph(code)`,
  `Face.cff_encoding_map()`, `Face.cff_charset_sid(glyph_id)`, and
  `Face.glyph_name(glyph_id)` expose predefined Standard/Expert encodings,
  custom formats 0/1, supplements, and the charset.
- **OpenType layout:** GSUB/GPOS lookups including feature variations v1.0 and
  v1.1 `LookupVariationRecord`/`FeatureLookups` (`ADD_DEFAULT_LOOKUPS`,
  condition records, true/false lookup lists, universal zero condition sets);
  ppem-aware GPOS Device formats 1-3 and VariationIndex tables; GDEF classes,
  mark sets, ItemVariationStore, and ligature carets
  (`Font.ligature_carets` / `Face.ligature_carets`) with CaretValue formats
  1-3 including ppem Device and VariationIndex adjustments and `glyf`
  outline-point format 2 carets.
- **Color fonts:** `Face`/`Font` expose `colr_version`, `color_layers`
  (`ColorLayer { glyph_id, palette_index }`), `is_color_glyph`, and CPAL
  `cpal_palette_count`/`cpal_palette_entries`/`cpal_palette` converting CPAL
  BGRA records to RGBA. COLR v0 base glyph and layer records are parsed for
  version 0 and version 1 tables (v1 retains the v0 record fields); malformed
  tables fail closed to empty/None results. COLR v1 paint traversal resolves
  BaseGlyphList/LayerList/paint-internal offsets relative to their containing
  tables, applies ItemVariationStore deltas via DeltaSetIndexMap formats 0/1
  or implicit outer/inner indexing for variable paints/color stops/transforms
  and ClipBox format 2, normalizes gradient stops and sweep angles, supports
  PaintGlyph2 (format 33), and rejects paint cycles by tracking the active
  paint-offset path.
- **Embedded bitmaps:** `Face.bitmap_glyph` selects strikes by ppem_y across
  `sbix`, `CBDT`/`CBLC`, and `EBDT`/`EBLC`. It decodes PNG formats 17/18/19,
  byte-aligned and bit-aligned 1/2/4/8-bit alpha masks, 32-bit pre-multiplied
  BGRA, inline small/big metrics, EBLC/CBLC metrics from IndexSubtable formats
  2/5, IndexSubtable formats 1-5 (including sparse format 5 glyph arrays), and
  composite formats 8/9 including PNG-encoded components decoded through
  `ae.codec.decode_png` (straight RGBA converted to premultiplied BGRA;
  malformed PNG components fail closed).
- **Compact cluster glyphs:** `ClusterGlyphs` (`Empty`/`One`/`Many`) with
  `from_glyphs`, `to_glyphs`, `len`, `is_empty`, `get`, `push`, `clear`,
  `heap_bytes`, and `Cluster.glyph_list`; `Cluster.glyphs` keeps its
  `Vec<ShapedGlyph>` field for cross-crate layout/paint callers.
- **UAX #14 / UAX #29:** line breaking with CSS tailoring, grapheme clusters,
  and SA dictionary segmentation for Thai (185 words), Lao (161 words), Khmer
  (62 words), and Burmese (67 words). SA runs are restricted to raw-SA
  codepoints so reserved/unassigned slots never bridge dictionary words.
- **CoreText:** pure record codec tests and the opt-in macOS CoreFoundation /
  CoreText / `dlsym` `CoreTextFfi` boundary (pure Blood, zero C shim;
  requires `allow_ffi: true` + `provide { CoreTextFfi, std.Unsafe }`).
- **Variation settings:** `parse_variation_settings` validates CSS
  `font-variation-settings`; trailing multibyte scalars are handled without
  decoding or slicing at non-UTF-8 boundaries (T99 fuzz regression fixed in
  `trim_css_end_at`).

## Remaining gaps

- CFF `seac` in CID-keyed fonts is intentionally rejected (matches spec);
  CFF2 has no glyph names by format.
- CFF `random` is deterministic per glyph rather than a mutable per-face PRNG
  that advances across sequential glyph loads.
- GDEF CaretValue format 2 (outline point index) resolves `glyf` glyph points
  (including variations and composite flattened points); CFF/CFF2 outlines have
  no point numbering in this model, so format 2 carets on CFF outlines are
  skipped.
- Feature variations v1.1 condition evaluation inherits the existing condition
  formats 1-5 implementation; newer/unknown condition formats fail closed.
- UAX #14 SA dictionaries remain small curated lexicons, not full ICU/CLDR
  dictionaries; unknown words stay conservatively unbroken. Khmer/Burmese
  dictionary coverage is limited to the embedded common-word lists.
- `shape_text*` entry points still default to `ppem = 0`; callers must use the
  `*_at_ppem` variants to activate GPOS Device tables. GDEF ligature carets
  accept an explicit `ppem`.
- Device/VariationIndex handling covers GPOS value records/anchors and GDEF
  ligature carets, not every possible legacy table (e.g. BASE/JSTF/MATH).
- CPAL palette/entry labels are not exposed; palettes come from the CPAL color
  array. COLR v1 paint graphs, variation deltas, clips, bitmaps, and remaining
  T209 gaps are detailed in the sections below.
- CoreText live FFI tests require at least one workspace dependent edge with
  `allow_ffi: true` and `provide { CoreTextFfi, std.Unsafe }`; in Blood 0.0.30,
  packages whose dependents all omit `allow_ffi: true` cannot hold `.Ffi` or
  `.Unsafe` in workspace checks.
- The Rust reference crate has no CFF implementation, so CFF behavior is
  aligned to the OpenType/Adobe specs and FreeType rather than a Rust module.

## T166 parity delta (`47e5ce48..80d9660b`)

Implemented in Blood `ae-text` (clean-room, dependency-free, no unsafe/stubs):

- **Font matching and variation axes:** `parse_font_style` (CSS Fonts 4 §2.4,
  keywords plus `deg`/`grad`/`rad`/`turn` angles), `FontQuery` fields
  `oblique_deg`/`optical_sizing`/`italic_oblique_fallback` with
  backwards-compatible field defaults, `-apple-system` and
  `BlinkMacSystemFont` generic aliases, improved generic family classification
  and ranking, weight-range-aware/italic-capable matching, CSS §5.2
  `weight_rank` ordering, default-family fallback, `Face.weight_range`,
  `Face.resolve_variations` (wght/wdth/opsz plus `ital`/`slnt` pinning,
  `@font-face` style range clamping and descriptor/property precedence),
  `Face.supports_slant`/`has_weight_axis`/`italic_capable`/`supports_upright`,
  `FaceStyleDescriptor`, `with_style_descriptor`, `with_variation_descriptor`,
  `Face.glyph_advance_px`, and `FontSet.ch_advance_px` (CSS Values 4 §6.1.1).
  Shaping now resolves variations through `Face.resolve_variations`.
- **Builtin faces:** weight-700 Aux Sans/Aux Mono builtin faces with emboldened
  stroke rectangles, bold OS/2 weight, `head.macStyle` bit 0, and `Bold`
  names; `FontSet.builtin` exposes regular/bold sans and mono. `builtin_bold_font`
  is public to Blood callers.
- **Unicode ranges / font-display:** `Face.with_unicode_ranges` /
  `unicode_ranges`, coverage filtering in `Face.covers` and fallback
  selection; `FontDisplay` parsing/period tables/state machine and
  `Face.with_font_display`/`font_display`.
- **Builtin faces:** Aux Sans/Aux Mono (regular and weight-700 bold) map
  printable ASCII, U+00A0 NO-BREAK SPACE to the space glyph, and U+2022
  BULLET; malformed or unsupported codepoints fall back to missing glyph.
- **Synthetic styles:** `SyntheticStyle.compute`/`compute_oblique`/
  `is_none`, `Face.synthetic_style_for`/`synthetic_style_for_oblique` (bold
  dilation ratio and oblique tangent with synthesis flags).
- **Color fonts:** `Face.color_palettes` (CPAL v0/v1 incl. v1 palette-type
  flags), `PaletteInfo`, `BasePalette`, `FontPaletteSelection` and
  `resolve_palette_colors`, `Face.has_color_glyph`, `ColorExtend`,
  `ColorCompositeMode`, `ResolvedColorStop`, `ColorGlyphCommand`, and
  `Face.paint_color_glyph` for COLR v0 layers and COLR v1 paint graphs
  (PaintColrLayers/Solid/VarSolid/Linear/Radial/Sweep gradients/Glyph/
  ColrGlyph/Transform/Translate/Scale/Rotate/Skew and Composite, including
  clip boxes from ClipList format 1).
- **Embedded bitmaps and SVG:** `BitmapGlyphData`, `BitmapGlyphImage`,
  `Face.bitmap_glyph` for `sbix` (PNG, `dupe`, nearest/largest strike
  selection, outline bearings) and `CBDT`/`CBLC` PNG image formats 17/18/19
  with IndexSubTable formats 1-5. `SvgGlyphDocument`, `Face.svg_glyph`, and
  `Face.resolve_svg_glyph_with` (caller-supplied gzip inflation, UTF-8
  validation, size cap, malformed tables fail closed).
- **Container codecs:** `decode_woff1_with` (WOFF 1.0 header/directory/zlib
  callback/SFNT assembly), `decode_woff2_with` (WOFF 2.0 header/table
  directory/UIntBase128/255UInt16, caller-supplied Brotli callback, transformed
  `glyf`/`loca` reconstruction incl. triplets/composites/overlap/bbox/instr,
  transformed `hmtx`, checksum-correct SFNT assembly, 64 MiB caps; TTC flavor
  rejected as in the reference), and T228's `decode_woff2` which wires WOFF 2.0
  table-data decompression to `ae.codec.decompress_brotli` under the same
  64 MiB SFNT bound. T228 adds offline fontTools-generated real WOFF2 fixtures
  (transformed simple glyphs + composite glyphs, checksum-validated, parsed by
  `Face`) and typed malformed/truncated Brotli coverage. T234 adds the
  callback-free `decode_woff1` helper wiring WOFF 1.0 table decompression to
  `ae.codec.inflate_zlib` with the upstream `ae-page` 32 MiB per-table cap
  under the same 64 MiB total-SFNT bound, plus a compressed real-container
  zlib fixture and malformed-input coverage.
- **System fonts and brokered bundles:** `FONT_BUNDLE_MAGIC`/`VERSION`/
  `MAX_FONT_BUNDLE_BYTES`, `pack_font_bundle`, `unpack_font_bundle`,
  `load_standard_system_faces`, `load_cjk_fallback_faces`,
  `char_needs_cjk_fallback`, `needs_cjk_fallback`, Apple hidden system-UI
  descriptor enumeration in the filesystem discovery path, and 64-face TTC
  scan in `SystemFont.load`.
- **R14 text helpers:** `AutospaceOptions` (+ `none`/`any`),
  `autospace_between_em`, `is_soft_hyphen`, `EmphasisSkip`,
  `should_skip_emphasis`, and `auto_hyphenate_points` (clean-room rule-based
  hyphenation candidates respecting `hyphenate-limit-chars`).
- **Packed shaping cache:** `PackedShape.pack`/`unpack`/`text`/`heap_bytes`
  with deduplicated heads/glyph table and whole-cluster escape for clusters
  the compact columns cannot represent, round-tripping `ShapedText`.

## Remaining gaps after T209

- **COLR v1:** paint traversal expands shared paint subgraphs inline and
  rejects cycles and depth > 64; there is no caller-supplied paint-command
  cache callback (Rust's `paint_cached` adapter returns `Unimplemented`, so
  inline expansion matches the reference behavior). `ClipList` accepts format
  1 as required by the spec; both ClipBox formats 1 and 2 (with format 2
  variation deltas) are handled.
- **Bitmap formats:** `EBDT`/`EBLC` and non-PNG `CBDT`/`CBLC` formats 1, 2, 5,
  6, 7, 8, 9 and PNG formats 17, 18, 19 are decoded. Format 4 (obsolete
  compressed EBDT data) is not specified by OpenType/fontations and is not
  supported. Composite formats 8/9 composite raw alpha-mask or BGRA component
  bitmaps recursively, and 32-bit composite components that use PNG formats
  17/18/19 are decoded through `ae.codec.decode_png` and composited as
  premultiplied BGRA; a malformed PNG component rejects the glyph.
- **TTC blob storage:** Collection scans (`Face.collection_names`,
  `Face.collection_index_for_postscript`, `SystemFont.load`, and discovery
  bundle/scan loading) inspect family/PostScript names from the borrowed blob
  without constructing Faces or copying per candidate index, and
  `SystemFont.load` hands its owned buffer to `Face.from_vec_named` without a
  slice copy (`Face.from_vec`/`from_vec_named` are public). Simultaneously live
  `Face` values still each own a `Vec<u8>`: Blood has no hidden refcounts,
  copy-on-write, or destructors, and `Face`'s methods read an owned `Vec`, so
  Rust's refcounted `Blob` shared across faces in one `.ttc` is not reproduced
  across separately returned `Face` values; direct `Face.from_bytes*` calls
  copy the input slice once.
- **Apple hidden UI fonts:** appended in both `discover_system_fonts` and
  `discover_system_fonts_coretext`; the Core Text entry point now also needs
  `std.sys.Fs` to probe `/System/Library/Fonts` for hidden UI faces.
- **Cluster glyph container:** `ClusterGlyphs` is now exposed alongside the
  existing `Cluster.glyphs: Vec<ShapedGlyph>` field with conversion helpers and
  `Cluster.glyph_list`; the public field itself remains a `Vec` because
  `ae-layout`/`ae-paint` index, iterate, push, and clear it directly, so moving
  the field to the enum requires a coordinated cross-crate migration.
  `PackedShape` remains the packed cache API. Ligature cluster
  construction/distribution is otherwise unchanged.
- **Cross-crate wiring (separate waves; not edited here):**
  - `ae-css`/`ae-style`: parse and cascade `font-display`, `font-style`
    oblique angles/descriptors, `font-synthesis-*`,
    `font-variation-settings` descriptors, `unicode-range`, `font-palette`,
    R14 `text-autospace`/`text-emphasis-skip`/`hyphens`/`wrap-style`/
    `initial-letter`/`line-clamp`/`text-shadow`, and resolve `ch` via
    `FontSet.ch_advance_px`. `ae-layout/used.blood` still constructs
    `FontQuery` without the new optional fields (field defaults preserve
    behavior) and does not set `oblique_deg`/optical sizing.
  - `ae-layout`: consume `FontSet.ch_advance_px`, `AutospaceOptions`/
    `autospace_between_em`, `auto_hyphenate_points`, `is_soft_hyphen`,
    `EmphasisSkip`/`should_skip_emphasis`, `initial-letter`/line-clamp
    clamping, and font-display loading state; apply synthetic bold/oblique or
    select the new builtin bold faces via `FontSet.builtin`.
  - `ae-paint`: consume `ColorGlyphCommand` (COLR v0/v1 transforms, clips,
    gradients, layers/composite), `BitmapGlyphImage`/`BitmapGlyphData`
    (embedded PNG decode and placement), `SvgGlyphDocument` (SVG-in-OT
    rendering), and `SyntheticStyle` outline transforms; font-display
    fallback/invisible/loaded state requires the loader lifecycle outside
    `ae-text`.
  - Font loading/IPC: callers can use `ae.text.decode_woff1` /
    `ae.text.decode_woff2` (ae-codec zlib/Brotli) or supply callbacks to
    `decode_woff1_with`/`decode_woff2_with`, and gzip callbacks to
    `Face.resolve_svg_glyph_with`. T234 wires `ae-page`'s `@font-face` loader
    through `decode_woff1`/`decode_woff2` for both WOFF formats; brokered font
    bundle transport and `@font-face` CSSOM integration belong to later waves.
- Existing CFF/CFF2/GDEF/UAX-dictionary limitations listed above still apply
  (CFF format 2 carets skipped, deterministic CFF random, curated SA
  dictionaries, CFF2 no glyph names, etc.).
