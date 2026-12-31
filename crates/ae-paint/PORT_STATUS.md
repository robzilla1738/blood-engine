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

## R16 3D transform core (T181)

Ported the feasible R16 3D transform core from Rust `80d9660b`
(`properties.rs`, `builder/effects/transform.rs`, `display.rs`, `lower_3d.rs`):

- **4×4 matrices and transform tree** (`properties.blood`): `Matrix4`
  (`translation`, `scale`, `rotation_x/y/z`, `rotation_3d`, `perspective`,
  `skew`, `multiply`, `flatten_to_2d`, `is_affine_2d`, `is_identity`,
  `to_affine_2d`, `transform_point4`, `project_point`, `is_backface_at`,
  `inverse_planar_homography`, `apply_homography`, `unproject_point`), plus
  `TransformTree` 3D state: `insert_3d`, `set_local_3d`, `set_local`,
  `set_perspective`/`perspective_of`, `set_preserve_3d`/`is_preserve_3d`,
  `set_backface_hidden`/`is_backface_hidden`, `is_all_2d`, `has_3d`,
  `context_matrix`, `is_hidden_backface_at`, `preserve_3d_context_root`,
  `local_3d`, `to_root_3d`, `context_depth_matrix`, `is_ancestor_of`.
- **Computed transform resolution** (`builder/effects.blood`): all CSS transform
  functions including `perspective()`, `translate3d/Z`, `scale3d/Z`,
  `rotateX/Y/Z`, `rotate3d`, `matrix3d`, plus `skew/X/Y`; individual
  `translate`/`rotate`/`scale`; 3D `transform-origin` z; `perspective` and
  `perspective-origin` container projection; `transform-style: preserve-3d`
  with grouping-property flattening (opacity, filters, masks, clip, overflow,
  isolation, blend mode, paint containment, will-change); `backface-visibility`.
  Children of `preserve-3d`/perspective containers get an identity transform
  node so a flat child flattens its own subtree.
- **Compositor retargeting**: `resolve_animated_property_values` and
  `AnimatedLocalTransform` (`Flat`/`ThreeD`), with `TransformTree.set_local_3d`.
- **Hit testing** (`display.blood`): 3D items unproject the point onto their
  plane, skip planes behind the viewer and hidden back faces, and map 3D clip
  transforms through the same homography.
- **Projected lowering** (`lower_3d.blood`, `lower.blood`): near-plane
  (`w >= 1e-3`) clipping, backface culling, projected `FillPath`, projected
  linear-gradient paths (`LinearGradientPath`), projected images
  (`ProjectedImage`), outlined glyphs, projected `BackdropFilter` regions,
  bounded BSP depth sort/splitting (depth 32, 1024 fragments) for
  `preserve-3d` contexts, and context-depth matrices that keep depth inside a
  flat wrapper.
- **Tests**: `r16_transforms_3d_tests.blood` ports 17 of the 20 upstream
  `crates/ae-paint/tests/r16_transforms_3d.rs` tests (perspective rotateX,
  backface culling, depth sorting, BSP splitting, non-affine matrix3d/rotate3d/
  near-plane clipping, flat vs preserve-3d, grouping opacity flatten, context
  inside a flat wrapper, layout-vs-paint containment, plane behind parent,
  grouped plane in a 3D context, plain child flattening, projected image,
  backdrop filter, plane behind the viewer, alpha-masked group, animated 3D
  retargeting). `ae-paint` total: 143 tests (baseline 126, +17), 0 failures.

### R16 remaining gaps (exact)

- **Upstream R16 tests not ported (3 of 20)**:
  `projected_image_above_the_warp_budget_still_draws` (requires
  `background-size`/non-repeat image pipeline and a warp budget; Blood paint
  still rejects non-repeat/background-size images and has no warp buffer),
  `a_filter_under_a_3d_transform_works_in_the_elements_own_plane` and
  `a_translucent_3d_element_still_filters_its_backdrop` (require the bounded
  `surface_3d.rs` group rasterizer described below).
- **`surface_3d.rs` not ported**: groups (opacity/filter/mask/blend) inside a
  3D context are not rasterized into a single element-plane surface and then
  projected. `lower_preserve_3d_run` opens each plane's effect/clip scope per
  plane, so a group spanning split planes composites per plane instead of once
  as an isolated surface; filters (blur/drop-shadow/color matrices) and masks
  under a 3D transform apply to projected screen-space output rather than in the
  element's local plane. The bounded nested surface budget (`pass.rs`) is
  likewise not ported.
- **Style parse wiring (T182)**: `perspective-origin`, `transform-style`,
  `backface-visibility`, and individual `translate`/`rotate`/`scale` are not
  registered in the `ae-style` cascade yet; tests inject computed values
  directly via `paint_test_styles`. `perspective`, `transform`, and
  `transform-origin` are registered.
- **Shell/runtime viewport hit-test integration (T173/T179)**: `paint::hit_test`
  now handles 3D unprojection/backface/depth in display order, but
  `ae-runtime`'s `elementFromPoint`/click path and `ae-shell` viewport code were
  not modified in this task; runtime currently still uses its own hit testing
  until it calls `ae_paint::hit_test`.
- **Clip approximation**: complex/axis-aligned clip rectangles under a 3D
  transform are lowered from the clip node's 2D affine root transform rather
  than projected through the 4×4 homography.
- **No `FillGradient`/`Filtered`/`ClippedTextBackground`/`AlphaMaskedGroup`
  item kinds** in Blood paint; those upstream item kinds are not present to
  lower in 3D. Blood's existing `BackdropFilter`/`LinearGradientRect`/
  `RepeatedImage`/`Image` kinds are lowered.

## R17 SVG software rasterization (T200)

Ported the R17 SVG software draw lowering slice from upstream
`crates/ae-paint/src/builder/box_decoration/{svg.rs, svg_filter.rs, svg_dash.rs}`
and the `SvgDraw.Path/Image/Group` variants:

- `svg_render.blood`: bounded (`SVG_RENDER_MAX_PIXELS = 16 MiB`-pixel aggregate
  budget) premultiplied software renderer for the new layout draws:
  - Path fills (nonzero/evenodd via `ae.raster.Path.flatten` +
    `sample_is_filled`), solid/linear/radial gradients with pad/repeat/reflect
    spread and linearRGB interpolation, opaque/fill opacity.
  - Strokes with width scaling, non-scaling-stroke, `stroke-dasharray` and
    `stroke-dashoffset`, `pathLength` scaling, butt/round/square caps and
    round/approximated miter/bevel joins.
  - Groups: masks (alpha/luminance as produced by layout), filter graphs in
    application order, and group opacity.
  - Images from `ImagePaintStore` with URL resolver and preserveAspectRatio
    fit/alignment, opacity, and nearest-neighbour sampling.
  - Filter evaluation over `ae.raster` surfaces: feImage (URL images), feFlood,
    feGaussianBlur, feOffset, feMerge, feComposite (all operators), feColorMatrix
    (all types), feBlend, feDropShadow, feTile, feComponentTransfer, feMorphology,
    feDiffuseLighting/feSpecularLighting (point/distant/spot), feTurbulence,
    feDisplacementMap and feConvolveMatrix, with per-primitive subregion and
    filter-region clipping.
- `builder/box_decoration.blood`: `box_emit_svg` now handles `Path`, `Image`
  and `Group` draws by rasterizing one clipped display image per draw and
  counting `svg_surface_pixels`/`image_items`/`unsupported_svg_surfaces` within
  the build diagnostics budget. Legacy `Fill`/`Text` paths are unchanged.
- Tests: `svg_r17_tests.blood` (9 tests) covering fill/evenodd, dashed strokes,
  opacity, linear/radial gradients, clip/mask groups, flood/offset/blur/color
  matrix filters, image store resolution and surface budget refusal. `ae-paint`
  total is 153 tests (baseline 144, +9), all passing.

### R17 remaining gaps (exact)

- Software SVG surfaces sample pixel centers without analytic antialiasing;
  upstream's tiled/analytic path rasterizer and fast raster tier are not used
  for SVG surfaces. Stroke joins are approximate (miter/bevel rendered with the
  round-join distance test), and fractional filter offsets/regions are
  approximated by clipping to integer-floor/ceil rectangles.
- `feTile` is a pass-through copy (no tiling over the primitive subregion);
  `feImage` local `#element` references are not instantiated in paint;
  turbulence noise is deterministic value noise rather than the upstream
  Perlin lattice; lighting is simplified to alpha-derived slopes.
- SVG `<text>` glyph outlines are not rasterized by the new surface renderer;
  layout does not yet emit text through this collector.
- GPU-rasterized SVG surfaces and the upstream filter tile cache/work-area
  partitioning (`CachedTiles`, `FilteredContent`, cost budgeting) are not ported;
  every SVG draw allocates a full viewport surface.
- `ae-page` renders through `ae-runtime`'s legacy rect-only SVG collector, so
  the skipped ae-page SVG effect tests remain skipped until runtime integration
  (T192) lands.

## T208 R13/R14 text paint wiring (source target `80d9660b`)

Implemented in `builder/text.blood`, `lower.blood`, and tests:

- **Text shadows** (`CSS Text Decoration 4 §4`): `text-shadow` resolves
  comma-separated layers (2/3 lengths, color, blur validation, currentColor),
  carries `TextShadow` on `GlyphRun`, and lowers in reverse declaration order
  behind glyphs/decorations; blurred shadows wrap in `BeginLayer`/`EndLayer`
  with `LayerFilter.Blur` (`sigma = blur * 0.5 * scale`). Added ported test
  `text_lowering: text_shadow_lowers_reverse_order_with_blur_layer`.
- **Text emphasis** (`CSS Text Decoration 4 §3`): `text-emphasis-style`
  / `text-emphasis` shorthand and color/position resolve into `TextEmphasis`
  with filled/open `dot`, `circle`, `double-circle`, `triangle`, `sesame`, or
  literal string marks; layout `emphasis_marks` centers are preferred with a
  glyph-advance fallback. Lowering emits even-odd vector paths for all five
  shapes and both fills, above or below the content box. Added ported test
  `text_lowering: text_emphasis_lowers_all_shapes_and_fills_to_fill_path`.
- **Font selection fields**: `FontFaceId` now carries `oblique_deg`,
  `variations`, `optical_sizing`, `palette` (`FontPaletteMode`: normal/light/
  dark/named dashed-ident/srgb `palette-mix`), and `synthesis`
  (`FontSynthesisFlags` weight/style/italic-oblique fallback from
  `font-synthesis-*` / `font-synthesis-style: oblique-only`). Builder tests
  cover shadow/emphasis resolution and `font-palette: dark`.
- **Initial-letter paint size**: `Fragment.initial_letter_font_size` overrides
  the emitted face size for `initial-letter` runs.
- **Color glyph consumption hook**: `TextProvider` gained upstream
  `lower_color_glyph(face_key, glyph_id, size_px, origin, transform,
  foreground, clip, commands)`; plain and outline text lowering call it per
  glyph, flush pending glyph placements, and splice provider commands (COLR
  v0/v1, sbix/CBDT, SVG-in-OT). Added test
  `text_lowering: color_glyph_provider_commands_flush_glyph_run_and_emit_paths`.
- `ae-paint` local tests: 158 passed, 0 failed (upstream `crates/ae-paint` has
  209 `#[test]` declarations at `80d9660b`).
- Remaining gaps (exact):
  - Concrete COLR/CPAL/sbix/CBDT/SVG raster decoding stays with the embedder
    provider (upstream `ae-page/src/color_glyph.rs`); `ae-paint` defines and
    invokes the hook but does not own a font set or PNG/XML decoder.
  - Synthetic bold emboldening and oblique slant application are represented by
    `FontFaceId.synthesis` flags; the provider resolves and applies the
    synthetic outline transform (`ae-text.SyntheticStyle`), matching upstream
    `ae-paint`'s separation.
  - Text-shadow lowering is implemented for glyph/mask and outline runs plus
    decoration quads; rotated/blurred shadows go through the raster layer blur
    path, not a paint-time shadow cache.

## T214 nested scrollport paint translation (source target `80d9660b`)

`Recorder.walk` applies the `Fragment.scrollport` offset to a box's descendant
`PropertyContext.transform` as a negative translation clamped to the element's
scrollable overflow on `overflow-x`/`overflow-y` (`auto`/`scroll`/`hidden`);
the box's own background and the overflow clip stay in the unscrolled
padding-box space. This restores pixel shifting for nested scrollports such as
`r03_renderer`'s `Element.scrollTop` test.

T229 follow-up: nested scroll offsets now originate from the host document's
canonical element scroll map with runtime carrier attributes as the cloned-doc
fallback, and persist across re-layouts; scroll API/event support lives in
`ae-js-vm`/`ae-runtime`.
Remaining gaps (exact): no scrollbar painting, no wheel/pointer scroll
interaction (hit testing does not consume scroll offsets), the offset is applied
through the transform property tree rather than a dedicated scroll property
node, and nested scroll offsets are supplied only by the runtime's cloned
document carrier attributes.

## T231 SVG renderer completion pass (source target `80d9660b`)

- Path fill coverage now uses `ae.raster.svg_surface_coverage_rows` (exact
  signed-area analytic coverage over flattened geometry), replacing binary
  pixel-center fill sampling.
- Stroke coverage uses 4x4 subpixel coverage; joins remain approximated.
- Added focused tests for marker-end placement, `feImage` local element
  references, pattern tiling/clipping, analytic fill edge coverage, and
  fractional stroke antialiasing. `ae-paint` SVG tests: 14 local tests.
- Remaining paint gaps: `<text>` glyph outlines are still not rasterized by
  the new surface renderer; `feTile` is pass-through; turbulence/lighting are
  simplified; GPU SVG surfaces and upstream filter tiling caches are absent.

## T239 inline box decorations and vertical text decoration lowering

- Added `box_emit_inline_box` for cloned inline backgrounds/borders with
  padding expansion (`box-decoration-break: clone`), emitted per line
  fragment before glyphs.
- `GlyphRun` carries the run's vertical-writing orientation; `TextDecoration`
  carries the decorating box's metric font size, vertical underline side, and
  propagated line-box baseline. Ancestor decoration lines resolve with their
  decorating box's color/style/thickness and metrics, collapse identical
  opaque duplicates, and lower down the column in vertical writing modes.
- Unitless zero decoration lengths resolve to `0px`; ancestor lines snap to
  device pixels like the Rust target while own inline lines preserve the
  golden fixture raster behavior.


## T247 inline/table 3D boundaries and nested layer budget

- `Recorder.walk` treats `FragmentKind.InlineBoundary` like the split-inline
  effect boundary: it resolves the inline element's style and installs a flat
  transform node whenever the surrounding context is 3D (`preserve-3d` or
  `perspective`), flattening descendants at plain inline parents.
- `TableRowGroup` is handled as a table box in grid snapping/shared grid lines
  and collapsing-table checks, so implied/explicit row groups are full paint
  boxes with their own 3D context state; list markers descend through
  `InlineBoundary`.
- `lower.isolation_layers` now bounds retained full-scene nested layer surfaces
  to `max(4 * scene_pixels, 4,194,304)` pixels, keeping the shallowest effects
  and flattening deeper layers past the budget instead of allocating unbounded
  full-scene buffers.
- Verification: `blood test crates/ae-paint --timeout 180` passes (158 local
  tests); shell `css_transforms_context` 3/3 and `nested_filter_budget` 1/1
  pass (~14 s vs >180 s before).
- Remaining gaps (exact): the budget fallback flattens deeper nested filter
  layers rather than rendering them at reduced resolution (upstream
  `SurfaceBudget` tile surfaces are not ported); `nested_filter_budget` still
  runs full-scene layer surfaces for the first four retained layers.

## T254 typed `ComputedStyle` property storage (`b897d4a96`)

- Paint/text test style helpers now construct `ae.style.PropertyMap`; paint
  builder reads resolve through typed property-id groups with unchanged paint
  output and behavior.
- T254 verification: 165 active tests pass / 0 failed (165 declarations; local Rust tree 109 `#[test]` declarations).
