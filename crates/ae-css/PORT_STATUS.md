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
