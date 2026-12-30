# ae-text Blood port status

This package is the Blood 0.0.26 edition of `crates/ae-text`
(namespace `ae.text`).

## Status

- **Tests:** 199 passing tests in `blood test crates/ae-text` (T94 baseline
  had 178; T101 adds fixed-point arithmetic/encoding/caret/FeatureLookups
  coverage, Khmer/Burmese dictionary tests, and a UTF-8 fuzz regression test;
  T121 adds a handcrafted outline fixture for GDEF CaretValue format 2; T136
  adds COLR v0/v1 layer and CPAL palette coverage).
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
- GDEF ligature carets on CFF/CFF2 outlines still skip CaretValue format 2;
  `random` remains deterministic per glyph.
- CoreText live FFI tests require caller `allow_ffi: true` and
  `provide { CoreTextFfi }`; committed suite covers the pure record codec.
- The Rust reference crate has no CFF implementation, so CFF behavior is
  aligned to the OpenType/Adobe specs and FreeType rather than a Rust module.
