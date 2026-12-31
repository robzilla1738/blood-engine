# ae-css Port Status — CSS Shapes Level 1

Source target: Rust Aux Engine commit `80d9660b`, `crates/ae-css/src/shape.rs`.

## Implemented

- `shape.blood`: full CSS Shapes Level 1 value parser and serializer ported from
  upstream:
  - `<shape-box>` (`margin-box`, `border-box`, `padding-box`, `content-box`,
    tentative `half-border-box`).
  - `<basic-shape>`: `inset()`, `circle()`, `ellipse()`, `polygon()`, `rect()`,
    `xywh()` including `round <border-radius>` and `at <position>` grammar.
  - `path()` SVG path-data scanner (M/L/H/V/C/S/Q/T/A/Z, relative and absolute,
    implicit command repetition, arc flags, comma/whitespace separators) and
    `shape()` CSS Shapes 2 command grammar (`from`, `move`/`line`,
    `hline`/`vline`, `curve`, `close`).
  - `shape-outside` grammar (`none | [ <basic-shape> || <shape-box> ] | <image>`),
    structural acceptance of `url()` and linear/repeating-linear gradients.
  - `shape-margin` non-negative `<length-percentage>`.
  - `transpose_shape_outside` and `transpose_corner_radius_tokens` with canonical
    serialization for vertical writing-mode transposition.
- Tests: `shape_tests.blood` (3 ported tests).
- `ae-style` property registry (in `crates/ae-style`): `shape-outside`,
  `shape-margin`, and `shape-image-threshold` are known longhands with grammar
  validation; `shape-image-threshold` clamps at computed-value time.

## Gaps / differences

- None in the `ae-css` parsing module itself relative to upstream `shape.rs`.
- Layout consumption of `transpose_shape_outside` for vertical writing modes is
  documented in `crates/ae-layout/PORT_STATUS.md` (not yet wired in Blood layout).

## Verification

- `blood check` passes.
- `blood test crates/ae-css crates/ae-layout crates/ae-style`: 1149 passed,
  0 failed, 1 skipped (pre-existing WPT skip).

## T182 additions (source target `80d9660b`)

Ported from upstream `crates/ae-css`:

- `filter.blood` (+ `filter_tests.blood`): full `<filter-value-list>` parser and
  resolver (`blur`, `brightness`, `contrast`, `grayscale`, `hue-rotate`, `invert`,
  `opacity`, `saturate`, `sepia`, `drop-shadow`, `url`), including math-function
  arguments, font-relative resolution, and round-tripping `ResolvedFilter` display.
  Wired into `ae-style` declaration validation for `filter`, `-webkit-filter`,
  `backdrop-filter`, and `-webkit-backdrop-filter`.
- `media.blood`: CSS Values 4 math functions in media feature values
  (`(width >= calc(...))`, `min-width: max(...)`, `clamp(...)`) resolving relative
  units against initial values; ported upstream test.
- `selector.blood`: rightmost indexing key skips namespace-qualified attribute
  selectors so they never false-negative in the attribute bucket.
- `stylesheet.blood`: `@font-palette-values` rule model (`FontPaletteValuesRule`,
  `CssRule.FontPaletteValues`, `Stylesheet.font_palette_values`) with dashed-ident
  prelude validation and diagnostics; ported unit test.
- `font_face.blood`: `font-variation-settings` descriptor parsing with last-axis-wins
  and printable-four-character tag validation; legacy `*-variations` format
  normalization (`format("woff2-variations")` → `woff2` + `tech(variations)`);
  `FontPaletteValues` / `PaletteBase` descriptor parser (`font-family`,
  `base-palette`, `override-colors`). Ported tests for all three.

Gaps / cross-crate wiring:

- `ae-paint` still consumes the old raw token filter path; the typed
  `FilterFunction`/`ResolvedFilter` list is not yet wired there (T181 owns paint).
- `ae-css` `values.rs` viewport/`ch` absolutization helpers:
  `contains_ch`/`absolutize_ch` were ported in T208; `is_viewport_relative` and
  `absolutize_viewport` (for `LengthPercentage` and `CalcExpr`) were ported in
  T219. Consumers in layout/text remain cross-crate.
- `@font-palette-values` / `font-variation-settings` descriptors are parsed but not
  yet consumed by runtime font matching/paint.
- CSS anchor `WritingMode::SidewaysRl/SidewaysLr` is not ported in `ae-style` yet
  because `ae-layout` exhaustive matches need the matching arms (cross-crate T181).

## T208 additions (source target `80d9660b`, R13/R14 CSS/style/layout/paint wiring)

- `values.blood`: ported upstream `e47fa48e2` `LengthPercentage.contains_ch` /
  `absolutize_ch` and `CalcExpr.contains_ch` / `absolutize_ch`, rewriting `ch`
  leaves inside nested `calc()`/`min()`/`max()`/`clamp()` expressions into CSS
  `px` without relying on `ValueContext`. Added
  `values absolutizes_ch_leaves_inside_calc_expressions`.
- `ae-css` local tests: 335 passed, 0 failed (upstream `crates/ae-css` has 331
  `#[test]` declarations at `80d9660b`).
- Remaining `ae-css` gaps: the extended font-display/unicode-range helpers are
  consumed by `ae-text`/runtime font loading (outside this wave's crate set);
  `is_viewport_relative` / `absolutize_viewport` were ported in T219.


## T219 additions (source target `80d9660b`)

- `values.blood`: ported `LengthUnit.is_viewport_relative`,
  `LengthPercentage.absolutize_viewport`, and `CalcExpr.absolutize_viewport`
  (rewrites nested viewport-percentage leaves inside `calc()`/`min()`/`max()` to
  CSS `px`). Added `values absolutizes_viewport_leaves_inside_calc_expressions`.
- `shape.blood`: confirmed the upstream vertical/sideways writing-mode
  `transpose_shape_outside` / corner-radius fixes and
  `transposes_shape_geometry_and_corner_radii_between_axes` test were already in
  place from earlier porting; no further `shape.blood` changes were needed.
- `ae-css` local tests: 336 passed, 0 failed (upstream `crates/ae-css` has 331
  `#[test]` declarations at `80d9660b`; the extra tests are Blood-side shape/
  grammar coverage). Remaining `ae-css` gaps are unchanged: font-display/
  unicode-range consumers and layout/runtime consumption of values helpers.
