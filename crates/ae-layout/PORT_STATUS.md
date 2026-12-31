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

## T208 R13/R14 font/text/style wiring (source target `80d9660b`)

Implemented in `used.blood`, `inline.blood`, `fragment.blood`, `tree.blood`,
and the layout call sites in `block.blood`, `flex.blood`, `grid.blood`,
`table.blood`, `math.blood`, `multicol.blood`, `marker.blood`,
`svg/text.blood`:

- **`ch` from the used font's `'0'` glyph advance** (upstream `e47fa48e2`):
  `used_resolve_with_fonts` / `used_resolve_fonts` retain the layout `FontSet`
  through inherited state calls and rewrite `ch` in sizing, margins, insets,
  padding, and `text-indent` via `FontSet.ch_advance_px` only when a `ch` unit
  is present. Added ported test `geometry: ch_unit_uses_font_zero_glyph_advance`.
- **Font selection wiring** (upstream `73ce047b5`, `838b1f8d3`):
  `font_variations`, `font_style_slant`, `synthesis_style_oblique_only`, and
  `optical_sizing` are public layout helpers; `FontQuery` now carries parsed
  `font-variation-settings`, `font-style: oblique <angle>` (`oblique_deg`),
  `font-optical-sizing`, and `font-synthesis-style: oblique-only` fallback.
  `font-variation-settings` is no longer rejected as unsupported.
- **R14 used values** (upstream `bd5ed1617`, `15ed0ea8f`): `text-wrap-style`
  (plus `text-wrap` aliases), `hyphens`, `hyphenate-character`,
  `hyphenate-limit-chars`, `hyphenate-limit-lines`, `text-autospace`,
  `initial-letter` (parsed, no longer rejected), `line-clamp` /
  `-webkit-line-clamp` / `max-lines`, `block-ellipsis`, `text-emphasis-skip`,
  and vertical writing-mode detection.
- **Inline layout**:
  - `text-autospace`: 1/8 em spacing inserted between ideographs and
    letters/numbers per CSS Text 4 §4.2 for horizontal text, measured in fitting
    and painting.
  - Soft hyphen (U+00AD): zero-width hidden cluster, suppressed UAX break when
    `hyphens: none`, hyphenated break when `hyphens: manual|auto`, and
    `hyphenate-character` glyph painted at the broken line edge.
  - `text-wrap-style: balance|pretty`: narrowed wrap target chosen by greedy
    line-count simulation (balance up to 6 lines; pretty avoids short last
    lines).
  - `-webkit-line-clamp`/`line-clamp`: limits line count and appends
    `block-ellipsis` (`…` or custom string) to the final line, trimming
    overflowing glyphs to the available width.
  - `initial-letter`: a `::first-letter` text run (`BoxPseudo.FirstLetter`) with
    `initial-letter` is shaped at the size/sink specification, placed as a float
    exclusion so following lines wrap beside it, and carries
    `Fragment.initial_letter_font_size`; `Fragment.translate` and
    `emphasis_marks` translation updated.
  - `text-emphasis-skip`: eligible clusters record center-x positions in
    `Fragment.emphasis_marks`.
- Tests added to `geometry_tests_14.blood` (6 tests): ch advance, autospace,
  manual soft-hyphen break/hyphen glyph, line-clamp/ellipsis,
  text-wrap balance, and initial-letter placement. `ae-layout` local tests:
  569 passed, 0 failed (upstream `crates/ae-layout` has 617 `#[test]`
  declarations at `80d9660b`).
- Remaining gaps (exact):
  - Automatic hyphenation (`hyphens: auto`) requires a BCP-47 language tag in
    `FontQuery`; Blood `used_resolve` still sets `lang: None` (no document
    language source in this crate), so `auto` makes no dictionary/rule breaks;
    manual soft-hyphen breaks are fully wired.
  - `::first-letter` splitting into a `BoxPseudo.FirstLetter` text run is owned
    by the runtime layout-tree task (T202); layout consumes such a run and
    applies initial-letter, but does not itself split plain text.
  - `initial-letter-align`/`initial-letter-wrap` remain unparsed beyond style
    validation; the cap-height ratio is the upstream 0.8em approximation.
  - `line-clamp` ellipsis trims/truncates only direct text children using the
    upstream last-space preference approximation; nested inline/atomic content
    ellipsis truncation is simplified.
  - `@font-face` `font-display` load state and `unicode-range` face matching are
    implemented in `ae-text`/font-loader APIs; layout only carries the matched
    `FontSet` and does not implement webfont network load timers.

## T214 nested scrollport fragment offset (source target `80d9660b`)

`Fragment.scrollport` is now the 8-byte `ScrollPortState` (`(scrollLeft,
scrollTop)` CSS pixels; `x = NaN` marks a non-scrollport) in place of the
boolean marker, carrying the nested element scroll offset. To keep `Fragment`
at its 360-byte main size and preserve the 10k-deep layout stack-safety test,
`initial_letter_font_size` switched from `Option<f64>` to an `f64` `NaN`
sentinel. The scroll offset is not applied by layout itself;
`ae-runtime.LayoutArena.layout`/`layout_tolerant` populate it from the render
document's scope while `ae-paint` consumes it to translate a scrollport's
descendants inside its existing overflow clip.

T229 follow-up: `LayoutArena.build*` now reads the document's canonical
`element_scroll_offsets` scroll map and overlays the runtime's filtered carrier
attributes as a fallback for cloned render documents, so each layout pass
projects persisted offsets onto `Fragment.scrollport`; programmatic scrolling
and `scroll` events stay in `ae-js-vm`/`ae-runtime`.
Remaining gaps (exact): layout does not perform programmatic scrolling on its
own, emit nested `scroll` events, or maintain scroll offsets across layout
re-runs; sticky positioning continues to use only the viewport
`ConstraintSpace.scroll_inline`/`scroll_block`.

## T231 SVG completion pass (source target `80d9660b`)

Closed the feasible R17 SVG layout gaps above:

- **Markers** (`svg_path/walk.blood`): `marker`/`marker-start`/`marker-mid`/
  `marker-end` inheritance, vertex/tangent collection over path ops, `orient`
  (`auto`, `auto-start-reverse`, angles), `markerUnits` (`strokeWidth` default
  and `userSpaceOnUse`), `refX`/`refY` anchoring, viewport clipping, and
  cycle/budget bounds.
- **`feImage` local `#element` references**: filter parsing now stamps each
  `feImage` node index and the walk resolves local references into draws placed
  at the primitive subregion origin; circular self references draw nothing.
- **Pattern paint servers**: `<pattern>` fills resolve `patternUnits`,
  `patternContentUnits`, `patternTransform`, `viewBox`/`preserveAspectRatio`,
  tile repetition (bounded to 4096 tiles), and clip the tiled content to the
  shape.
- **TextPath shaping APIs** (`svg/text.blood`): `rotation`,
  `measure_clusters`, `shape_along_path` (per-cluster tangent placement and
  perpendicular offset), and `outline_path` (glyph outlines through
  `ae.text.Face.write_glyph_outline`) are ported. Tests cover measurement,
  tangent rotation, perpendicular offset, path-end omission, and outline data.
- Tests: `ae-layout` SVG suite now has 57 local tests (`svg_tests` 32 +
  `svg_r17_tests` 25).
- Still not on the layout collector path: runtime `<text>`/`<textPath>`
  outlining into `SvgDraw` and full pattern edge anti-aliasing beyond the
  tile-clipped software surface.

## T239 cloned inline edges

- `RelEdge` now tracks physical start/end edge widths, edge-span ownership,
  RTL sides, and `box-decoration-break: clone`. Inline layout tracks edges for
  relative inlines, box edges, and cloned boxes; line fitting reserves cloned
  edges on continuation lines and line ends; intrinsic min/max-content counts
  cloned edges around every unbreakable piece and across forced breaks
  (`br`).
- Text fragments carry their line-box ascent for propagated decoration
  baselines.


## T247 3D rendering-context flattening fragments

- Added `FragmentKind.InlineBoundary`: `block_push_mixed_inline` wraps block
  fragments placed for split inline elements with the inline element's node
  and union rect, so paint installs the inline's flat transform context between
  a 3D container and the inline's block descendants.
- Added `FragmentKind.TableRowGroup`: `table_place_rows` wraps contiguous rows
  of a row group (including the HTML-implied `tbody` element node) in a
  `TableRowGroup` fragment carrying the group node, so the row group's
  `transform-style: flat` is a rendering-context boundary.
- `FragmentKind` exhaustive consumers in `ae-paint` and `ae-runtime` hit tests
  were updated for both new variants.
- Verification: `blood test crates/ae-layout --timeout 180` passes (569 local
  tests); `ae-paint` 158, `ae-raster` 88, `ae-runtime` 266; shell
  `css_transforms_context` all 3 pass.
- Remaining gaps (exact): only plain block-level children split inlines;
  table-internal boxes inside an inline still report the previous unsupported
  layout value. Inline boundary wrappers cover split block children, not
  arbitrary inline-only 3D transforms on non-replaced inline boxes.

## T254 typed `ComputedStyle` property storage (`b897d4a96`)

- Layout test/style helpers (`geometry_test_support`, `used`, `identity_tests`,
  `depth_safety_tests`, `multicol`, `anchor_tests`, `ruby_tests`) and
  `block_copy_property` now use `ae.style.PropertyMap` backed by dense
  `PropertyId` groups instead of string-keyed maps. Reads/mutations route
  through the typed storage compatibility API; property classification and
  inherited/layout behavior are unchanged.
- T254 verification: 572 active tests pass / 0 failed (572 declarations; local Rust tree 522 `#[test]` declarations). Deep 1k/10k layout returns structured errors without stack overflow.
