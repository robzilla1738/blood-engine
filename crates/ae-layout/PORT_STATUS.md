# ae-layout Port Status — CSS Shapes / shape-outside / exclusions

Source target: Rust Aux Engine commit `80d9660b`, `crates/ae-layout/src/{shape.rs,
shape_image.rs, exclusion.rs, flow.rs, block.rs, inline.rs}`.

## Implemented

- `shape.blood` geometry for float areas:
  - `RoundedRect`, `Circle`, `Ellipse`, `Polygon`, and gradient `Mask` shapes.
  - Band projection (`right_extent`/`left_extent`), vertical bounds, and
    shape-margin tangent/disk expansion, clipped to the float margin box.
  - `resolve_float_area` for `shape-outside` boxes (margin/border/padding/
    content/half-border-box with border-radius curvature), all basic shapes
    (`inset`, `circle`, `ellipse`, `polygon`, `rect`, `xywh`), and flattened
    `path()`/`shape()` commands (lines, quadratic/cubic curves, elliptical arcs,
    close).
  - `shape-margin` resolution against the containing block inline size.
  - `shape-image-threshold` resolution (clamped `[0,1]`) and linear/repeating
    linear-gradient alpha masks sampled on the physical content-box grid.
- Exclusion integration:
  - `ExclusionSpace` records an optional resolved `FloatArea` per float.
  - `band` shortens line boxes using shaped float contour extents (1/64 px
    snapped), while `band_margin_boxes` / `band_unclamped` keep float and block
    placement on margin boxes (CSS Shapes 1 §2).
  - `flow_float_origin` no longer inserts the exclusion; `block_place_floated`
    resolves the shape area against the placed border box and records it.
  - Inline formatting shifts an unbreakable/too-wide line below shaped floats
    until it fits (`inline_find_line_shift`, CSS 2.2 §9.5).
- Tests: `shape_tests.blood` (11 tests: 5 geometry unit tests ported from
  upstream `shape.rs`, 5 float/layout tests ported from upstream `geometry.rs`
  including half-border-box and path/shape flattening, 1 gradient alpha mask
  test).
- `ae-style` property registry support for `shape-outside`, `shape-margin`,
  `shape-image-threshold` (tests in `crates/ae-style/shape_properties_tests.blood`).

## Remaining gaps (exact)

- **Bitmap `shape-outside: url(...)` alpha masks**: upstream's
  `shape_image.rs` bitmap path and `ShapeImage`/`ShapeImageMap` +
  `layout_with_shape_images` API are not ported. Blood layout has no image-map
  plumbing/fetched-pixel API, so `shape-outside: url(...)` parses successfully
  and resolves as `shape-outside: none` (margin-box float area), matching
  upstream's failed-fetch fallback. Upstream `shape_outside_bitmap_mask_uses_alpha_and_threshold`
  and the 3 bitmap-mask unit tests in `shape_image.rs` are therefore not ported.
- **Vertical writing-mode shape transposition**: `ae.css.transpose_shape_outside`
  is implemented and tested in `ae-css`, but Blood's vertical-writing-mode
  styling transposition does not call it for `shape-outside`, and gradient masks
  are built in physical axes only. Upstream
  `vertical_rtl_float_shape_and_line_alignment_follow_physical_axes` is not
  ported.
- **Image-mask axis mapping (`ShapeAxes`)**: gradient masks assume physical
  (non-transposed) axes; the upstream transposed/reflected `ShapeAxes` mapping
  for vertical writing modes is not implemented.

## Verification

- `blood check` passes (no warnings/errors).
- `blood test crates/ae-css crates/ae-layout crates/ae-style`: 1149 passed,
  0 failed, 1 skipped (pre-existing WPT skip). Baseline before this task: 1133
  passed; +16 new shape tests.

## R16 3D transform value core (T181)

Ported the CSS transform value parser from Rust `crates/ae-layout/src/transform.rs`
(commit `80d9660b`) to `crates/ae-layout/transform.blood`:

- `compose_transform`, `multiply`, `finite`, `length`, `length_percentage_px`,
  `transform_origin_offset`, `IDENTITY_TRANSFORM`, `TransformProperties`.
- 2D functions plus the CSS Transforms 2 2D-planar 3D equivalents:
  `translate3d()`, `translateZ()`, `scale3d()`, `scaleZ()`, `rotateX/Y/Z()`,
  axis-aligned `rotate3d()`, `perspective()` (validates its length and maps to
  identity in the 2D property tree), and orthographic affine `matrix3d()`.
- Individual `translate`, `rotate`, and `scale` properties with unitless-zero
  angle handling, and `transform-origin` axis/keyword parsing with rejection of
  a non-zero third (z) component.
- Tests: `transform_tests.blood` (4 tests) covering planar 3D functions,
  affine/non-affine `matrix3d()`, individual property composition order, and
  z-origin rejection.

### R16 remaining gaps (exact)

- **Blood type adaptation**: `TransformMatrix` is represented directly as
  `[f32; 6]` in API signatures; Blood refined array type aliases are nominal and
  not indexable, so the Rust `type TransformMatrix = [f32; 6]` alias is omitted.
  `TransformProperties` owns computed `PropertyValue`s instead of borrowing.
- **Not on Blood's layout/SVG geometry path**: `ae-layout` still does not apply
  CSS transform matrices to fragment geometry or SVG `transform` attributes
  (Blood paint owns rendering transforms in 4×4 space via `ae-paint`'s
  `lower_3d`); upstream `svg_path/transform.rs` consumers are not present.
- **Non-affine 3D values intentionally rejected here**: perspective
  `matrix3d()` (w terms) and oblique `rotate3d()` axes have no exact 2D matrix
  and return `None`; `ae-paint` parses and renders them as full 4×4 matrices.
- **Style parse wiring**: `transform`/`transform-origin`/`perspective` are
  registered in `ae-style`; `perspective-origin`, `transform-style`,
  `backface-visibility`, and individual `translate`/`rotate`/`scale` are not yet
  registered by the style cascade (T182), so tests inject computed values
  directly. `ae-paint` already consumes those computed properties when present.

## R17 SVG pipeline (T200)

Ported the R17 single SVG geometry and effect-graph slice from upstream
`crates/ae-layout/src/{svg.rs, svg_filter.rs, svg_path.rs, svg_path/transform.rs,
svg_path/walk.rs}` at commit `80d9660b`:

- `svg_path.blood`: one geometry parser for `d` path data (all absolute/relative
  M/L/H/V/C/S/Q/T/A/Z commands, elliptical arcs converted to cubic Béziers),
  `parse_svg_transform`, affine helpers, `rect`/`circle`/`ellipse`/`line`/
  `polyline`/`polygon` path conversion, `SampledSvgPath`, `stroke-dasharray`/
  `stroke-dashoffset` parsing (percentages, `calc()`, odd-list doubling),
  local `url(#id)` fragment extraction with percent decoding and rejection of
  non-fragment URLs, SVG color/currentColor resolution, and gradient stop parsing.
- `svg_path/transform.blood`: SVG `transform` attribute parsing plus CSS
  `transform`/`translate`/`rotate`/`scale`/`transform-origin`/`transform-box`
  properties passed under the `css ` prefix, including transform-origin rotation.
- `svg_filter.blood`: parses `<filter>` elements into `SvgFilterGraph` with
  region/primitiveUnits, ordered primitives, `in`/`in2`/`result` resolution and
  dead-primitive elimination; supports feFlood, feGaussianBlur, feOffset, feMerge,
  feComposite, feColorMatrix (matrix/saturate/hueRotate/luminanceToAlpha),
  feBlend, feDropShadow, feTile, feComponentTransfer, feMorphology,
  feDiffuseLighting, feSpecularLighting, feTurbulence, feDisplacementMap,
  feConvolveMatrix and feImage; `mapped()` scaling, `luminance_mask_graph()` and
  CSS filter shorthand graphs (`filter_function_graph`).
- `svg_path/walk.blood`: iterative stack-based collector (`collect_svg_node_draws`,
  `collect_svg_node_draws_with_stats`) over a flattened node arena. Emits
  `SvgDraw.Path`/`Image`/`Group` with paint inheritance (fill, fill-rule,
  fill-opacity, stroke, stroke-width, linecap/join/miterlimit, stroke-opacity,
  element opacity, visibility, image-orientation, vector-effect, colors,
  font-size), `<g>`/`<a>`/`<svg>`/`<use>`/`<symbol>`/`<switch>`, nested viewport
  clipping and viewBox/preserveAspectRatio transforms, linear/radial gradients
  with `href`/`xlink:href` template inheritance and `currentColor` stop colors,
  `<clipPath>` union with objectBoundingBox units and clip-rule, `<mask>`
  luminance/alpha resolution and region clipping, `<image>` placement with
  natural-size auto dimensions and aspect preservation, and filter application.
  Reference cycles are rejected; expansions (1<<20), instantiated path commands
  (1<<25) and open groups (8192) are bounded.
- Tests: `svg_r17_tests.blood` (23 tests). `ae-layout` total is 563 tests
  (baseline 540, +23), all passing.

### R17 remaining gaps (exact)

- **SMIL timeline/events**: no SVG animation (`<animate>`, `<set>`,
  `<animateTransform>`, `<animateMotion>`) sampling is implemented in ae-layout;
  upstream `ae-shell-headless/tests/svg_smil.rs` (14 tests) has no Blood layout
  equivalent.
- **Text/textPath wiring**: `SampledSvgPath` is ported and tested, but the
  collector does not emit `SvgDraw.Text` for `<text>`/`<tspan>`/`<textPath>`;
  `SvgTextRun.measure_clusters`, `shape_along_path`, `rotation`, and
  `outline_path` are not ported because `ae-text` exposes no glyph-outline sink
  and the collector is not wired to fonts.
- **Markers**: `<marker>`/`marker-start`/`marker-mid`/`marker-end` orientation
  and instantiation are not ported; marker elements are skipped.
- **CSS cascade into SVG presentation attributes**: only attributes and
  `style="..."` are read; the `css `-prefixed caller properties are supported in
  `svg_local_transform`, but routing of computed CSS properties (inheritance,
  `var()`, `!important`, shadow-tree scoping) into `SvgNode.attributes` remains
  the caller's responsibility.
- **`feImage` local element references**: URL images produce an `SvgDraw.Image`;
  `href="#element"` local references currently draw empty content instead of
  instantiating the referenced element (upstream `filter_image` walk).
- **Transform `fill-box`/`paint-box` measurement**: shape bounding boxes are
  used for transform-box; arbitrary group content measurement/caching
  (`measure`, `MAX_OPEN_MEASURES`) and `SVG_NATURAL_SIZE` caller injection are
  approximated/simplified.
- **Pattern paint servers** and `<marker>`/`<pattern>` resources are not
  resolved.
- **Blood runtime integration**: `ae-runtime/dom/svg*.blood` still collects its
  own legacy `SvgDraw.Fill`/`Text` rect-only draws and does not call
  `collect_svg_node_draws`; the ae-page checks
  `inline_svg_paths_shapes_use_and_linear_gradient_paint` and
  `svg_img_decodes_and_paints_vector_pixels` remain skipped until the active
  ae-runtime SVG task (T192) wires the new collector. `ae-page` was not modified
  by T200.
