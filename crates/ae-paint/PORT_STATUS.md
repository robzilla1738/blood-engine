# ae-paint Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-paint`
(namespace `ae.paint`).

- Paint property trees, cached display lists, hit testing, box
  decoration/effects/text lowering to `ae.raster` scenes, and paint diagnostics
  for unsupported border/radius/SVG/gradient forms.
- 117 tests (110 ported reference tests plus 7 R15 completeness tests for
  blend modes, clip-path shapes/geometry boxes, drop-shadow, bevel borders,
  and border-image 9-slice).
- GPU paths use the `ae-gpu` portable HAL: the package grants
  `allow_ffi: true` on `ae-gpu`, and tests provide `ae.gpu.MetalFfi` and
  `ae.gpu.VulkanFfi`. The live GPU parity test
  `paint: disjoint_nested_clips_render_zero_pixels_on_cpu_and_gpu` is
  `@target(os: "macos")` (T141), so macOS picks 109 tests and Linux skips that
  one (108 runnable).

## R15 paint-completeness port (T169)

- All 16 CSS `mix-blend-mode` modes parse through `ae.raster.BlendMode.from_css`
  and lower to `DisplayCommand.EndBlendLayer`; unknown values still increment
  `unsupported_blend_modes`.
- `filter: drop-shadow(dx dy [blur] [color])` parses (color before or after
  lengths, default `currentColor`, spread radius rejected) into
  `FilterEffect.DropShadow` and lowers to `LayerFilter.DropShadow`.
- `clip-path` supports `inset()`, `xywh()`, `rect()`, `circle()`, `ellipse()`,
  `polygon()` (nonzero/evenodd), `path()` (SVG path subset M/L/H/V/C/Q/Z with
  absolute and relative forms), and geometry boxes `border-box`/`fill-box`/
  `stroke-box`/`view-box`, `padding-box`, `content-box`, `margin-box`. Path
  clips lower through `BeginClipLayer`/`EndClipLayer`; hit testing evaluates
  the flattened path fill rule.
- Bevel border styles `groove`, `ridge`, `inset`, and `outset` paint shaded
  sides for uniform and split borders and outlines.
- `border-image` 9-slice resolution supports `border-image-source` url images,
  `border-image-slice` (1–4 numbers/percentages and `fill`),
  `border-image-width` (auto/number/percentage/length), stretch repeat, and
  replaces normal border painting when it resolves.

### R15 remaining gaps

- CSS `mask-image`/`mask-mode`/`mask-composite`/`mask-clip`/`mask-origin`
  group masks and `backdrop-filter` are not ported.
- Filter lists (multiple filter functions) remain rejected; only single
  `blur`/`invert`/`grayscale`/`drop-shadow` functions are accepted.
- `clip-path` `round()` radii (inset/xywh/rect) return an unsupported clip;
  `path()` lacks SVG arc and smooth S/T commands; SVG filter primitives
  (`url(#...)`) are not implemented.
- `border-image-repeat` only stretches; repeat/round/space, gradient sources,
  `border-image-outset`, and the `border-image` shorthand are not ported.
- Unsupported paint values still follow the pre-R15 suppression policy
  (suppress own/subtree) rather than R15's "count and never drop" guarantee.
- No full WPT paint conformance suite; tests are ported reference fixtures and
  R15 coverage units.

- Unsupported paint features fail explicitly through `PaintError.Unsupported`
  or builder diagnostic counters (`unsupported_border_styles`,
  `unsupported_radius_borders`, `unsupported_svg_surfaces`, unresolved
  gradients) rather than being silently approximated.
- Live GPU execution depends on the host backend: native Metal on macOS, native
  Vulkan on Linux (lavapipe/T141 evidence), or typed `BackendUnavailable` when
  the driver is absent; there is no software GPU fallback in the portable
  `Device`.
- No full WPT paint conformance suite; tests are ported reference fixtures and
  property/lowering units.

## Verification

- `blood check crates/ae-paint` — ok
- `blood test crates/ae-paint` — 117 picked / 117 passed / 0 failed on macOS
  (108 runnable on non-macOS because the live GPU parity test is macOS-gated)
- T141 x86_64 Ubuntu 24.04 + Mesa lavapipe combined run
  (`ae-shader`/`ae-gpu`/`ae-paint`/`ae-raster`) passed 199/199 picked tests.
