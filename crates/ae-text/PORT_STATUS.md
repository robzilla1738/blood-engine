# ae-text Blood port status

This package is the Blood 0.0.26 edition of `crates/ae-text`
(namespace `ae.text`).

## Status

- **Tests:** 234 passing tests in `blood test crates/ae-text` (T94 baseline
  had 178; T101 added fixed-point arithmetic/encoding/caret/FeatureLookups
  coverage, Khmer/Burmese dictionary tests, and a UTF-8 fuzz regression test;
  T121 added a handcrafted outline fixture for GDEF CaretValue format 2; T136
  added COLR v0/v1 layer and CPAL palette coverage; T166 adds 35 tests = all
  28 upstream `ae-text` tests from Rust `80d9660b` plus 7 focused synthetic
  fixtures for COLR v1 paint, sbix/CBDT bitmaps, typed CPAL palettes,
  `parse_font_style`, slant-axis/descriptor resolution, and `ch`/glyph
  advances). Rust `crates/ae-text` has 158 `#[test]` functions at `80d9660b`
  (up from 130 at `47e5ce48`); Blood has 234 because it also carries Blood-only
  CFF/CFF2/outline/caret fixtures not present in the Rust reference crate.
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
  tables fail closed to empty/None results.
- **UAX #14 / UAX #29:** line breaking with CSS tailoring, grapheme clusters,
  and SA dictionary segmentation for Thai (185 words), Lao (161 words), Khmer
  (62 words), and Burmese (67 words). SA runs are restricted to raw-SA
  codepoints so reserved/unassigned slots never bridge dictionary words.
- **CoreText:** pure record codec tests and the opt-in macOS FFI bridge
  (`allow_ffi: true` + `provide { CoreTextFfi }`).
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
- COLR v1 paint graphs (PaintSolid/Layers/gradients/transforms/clips) and CPAL
  palette/entry labels are not interpreted; color glyph layers are exposed from
  the v0 base glyph and layer records, and palettes from the CPAL color array.
- CoreText live FFI tests require caller `allow_ffi: true` and
  `provide { CoreTextFfi }`; committed suite covers the pure record codec.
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
  callback/SFNT assembly) and `decode_woff2_with` (WOFF 2.0 header/table
  directory/UIntBase128/255UInt16, Brotli callback, transformed `glyf`/`loca`
  reconstruction incl. triplets/composites/overlap/bbox/instr, transformed
  `hmtx`, checksum-correct SFNT assembly, 64 MiB caps; TTC flavor rejected as
  in the reference).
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

## Remaining gaps after T166

- **COLR v1 variation deltas:** variable paint formats parse base values and
  skip `varIndexBase`; `ItemVariationStore` deltas for COLR paint coordinates,
  colors, transforms and clip boxes are not applied yet. `paint_cached` reuse
  and cycle caching are not modeled; ClipList only accepts format 1.
- **Bitmap formats:** `EBDT`/`EBLC` and non-PNG `CBDT` data formats
  (byte-aligned/BGRA, bit-aligned/byte-aligned 1/2/4/8-bit coverage masks,
  composite bitmap formats) are not decoded; `Face.bitmap_glyph` handles
  `sbix` PNG/dupe and `CBDT`/`CBLC` PNG formats 17-19.
- **TTC blob sharing:** Blood `Face.from_bytes_named` copies owned bytes per
  face; Rust's `Blob`-backed zero-copy sharing across faces in one TTC is not
  reproduced (bundle unpacking reloads per face). `SystemFont.load` prefers a
  matching PostScript name within 64 indices as in Rust.
- **Apple hidden UI fonts:** added only to the filesystem
  `discover_system_fonts` path; `discover_system_fonts_coretext` returns the
  Core Text enumerator result unchanged.
- **Cluster glyph container:** Blood keeps `Cluster.glyphs: Vec<ShapedGlyph>`
  (existing public callers index/iterate it directly) instead of Rust's new
  `ClusterGlyphs` enum; `PackedShape` is the packed cache API. Ligature
  cluster construction/distribution is otherwise unchanged.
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
  - Font loading/IPC: callers must supply zlib/Brotli callbacks to
    `decode_woff1_with`/`decode_woff2_with` and gzip callbacks to
    `Face.resolve_svg_glyph_with`; brokered font bundle transport and
    `@font-face` CSSOM integration belong to later waves.
