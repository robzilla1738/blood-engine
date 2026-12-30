# ae-paint Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-paint`
(namespace `ae.paint`).

- Paint property trees, cached display lists, hit testing, box
  decoration/effects/text lowering to `ae.raster` scenes, and paint diagnostics
  for unsupported border/radius/SVG/gradient forms.
- 126 tests (110 ported reference tests plus R15 completeness tests for
  blend modes, clip-path shapes/round radii/SVG arcs, drop-shadow, group
  masks, filter lists, backdrop-filter, bevel borders, and border-image
  9-slice/repeat/outset/shorthand).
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

### R15 paint-completeness port — second slice (T176)

- Group masks: `mask-image`/`-webkit-mask-image` (URL images and two-stop
  `linear-gradient()` layers), multiple layers, `mask-mode: alpha|luminance`,
  `mask-composite` add/subtract/intersect/exclude, `mask-origin`, `mask-clip`
  including `no-clip` opaque fast path, and `mask-size`/`mask-position`/
  `mask-repeat` placement. Masks lower through `EffectTree`'s mask table to
  `BeginAlphaMask`/mask `Image`/`EndAlphaMask` wrapping the effect layer.
- Filter lists parse and lower in declaration order into chained effect nodes:
  `blur`, `invert`, `grayscale`, `sepia`, `hue-rotate`, `brightness`,
  `contrast`, `saturate`, `opacity`, `drop-shadow`; `url(#...)` entries are
  counted in `unsupported_filters` and omitted without dropping paint.
- `backdrop-filter` resolves to an ordered `LayerFilter` chain and emits a
  `DisplayItemKind.BackdropFilter`/`DisplayCommand.BackdropFilter` above the
  box background.
- `clip-path` `inset()`/`xywh()`/`rect()` support `round` radii (including
  elliptical `h / v` forms and overlap reduction) via cubic corner paths;
  `path()` supports SVG `A/a` elliptical arcs and smooth `S/s`, `T/t` curves.
- `border-image` supports `border-image-repeat` iterations for repeat/round/
  space/stretch, `border-image-outset` lengths/numbers, basic `border-image`
  shorthand resolution, and `linear-gradient()` sources.
- Unsupported values now follow the R15 tolerant policy: counted honestly
  (`unsupported_transforms`, `unsupported_filters`, `unsupported_blend_modes`,
  `unsupported_backdrop_filters`, `unsupported_overflow_clips`,
  `unsupported_border_radii`) and never suppress the box or its subtree.
  `overflow` clips now inset to the padding box when borders are present.

### R15 remaining gaps

- SVG filter primitives from `filter: url(#id)` / `backdrop-filter: url(#id)`
  are not evaluated; the reference is counted as unsupported and paint stays
  tolerant. `-webkit-backdrop-filter` alias is not parsed here until the style
  registry exposes it.
- `mask` shorthand layout tokens and radial/conic gradient mask sources are
  not resolved; mask sources are URL images and linear gradients.
- `clip-path` S/T/arc math approximates arcs with cubic Béziers, and complex
  per-side elliptical overflow radii remain counted as unsupported.
- `border-image` supports linear-gradient sources only (not radial/conic),
  and the shorthand parser covers source/slice/width/outset/repeat forms but
  not the full CSS grammar.
- No full WPT paint conformance suite; tests are ported reference fixtures and
  R15/T176 coverage units.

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
- `blood test crates/ae-paint crates/ae-raster` — 211 combined picked / 211 passed / 0 failed
  (T176; `blood lint` reports no warnings/errors)
- T141 x86_64 Ubuntu 24.04 + Mesa lavapipe combined run
  (`ae-shader`/`ae-gpu`/`ae-paint`/`ae-raster`) passed 199/199 picked tests.
