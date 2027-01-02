# Item 6: CSS layout fallback audit (2027-01-02)

The audit covered page-settable `LayoutError.unsupported` sites in
`crates/ae-layout`:

- Used-value resolvers in `used.blood` (font-size/weight, line-height, spacing,
  tab-size, sizing/inset/margin/padding, border width/style, gaps,
  container-type/name, column-*, orphans/widows) now return the CSS initial or
  inherited fallback instead of failing. `used_unsupported_style_count` counts
  each fallback value.
- Inline `position: sticky`, vertical writing-mode combinations, vertical
  fragmentation, shape-outside/margin, ruby-position/align, vertical-align,
  multicol, table, math, grid, and flex page-settable values fall back and are
  counted. Formatter failures that still throw `LayoutError.Unsupported` are
  caught at the block formatter boundary, converted to block-flow fallback with
  table/grid display normalized so the failing formatter cannot re-enter, and
  counted in `LayoutResult.unsupported_values`.
- Internal recursion-depth guards, text shaping errors, and internal
  missing-float/marker invariants still return errors.

Added `crates/ae-shell-headless/testdata/pages/unusual-values.html`, which sets
unusual values for every grid, flex, and position property (grid templates,
areas, auto tracks/flow, lines/areas, alignment, gaps, order; flex direction,
wrap, flow, grow/shrink/basis, flex shorthand, alignment and order; position,
all four insets, inset longhands/shorthands, float, clear, z-index, and inline
sticky), plus `render unusual grid flex position values fall back and are
counted` in `crates/ae-shell-headless/render_tests.blood`. The page renders
without a layout error, keeps its text content visible, and reports nonzero
`unsupported_layout_values`.

Verification:

- `blood check`: ok
- `blood test --timeout 300`: picked=6555 executed=4825 passed=6555 failed=0
  skipped=8 refused=0 cached=1730
- `blood run xtask -- status`: 0 violations
