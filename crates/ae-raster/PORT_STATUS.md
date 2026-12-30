# ae-raster Blood port — status

Blood edition of the Rust crate `crates/ae-raster`, namespace `ae.raster`.

## Modules

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Complete: error type and module exports |
| `src/color.rs` | `color.blood` | Complete: linear/sRGB color conversion, premultiplied framebuffer colors, P3 matrices, filters, quantization |
| `src/geometry.rs` | `geometry.blood` | Complete: points, sizes, rectangles, affine transforms, conservative pixel bounds; no pixel-grid snapping |
| `src/path.rs` | `path.blood` | Complete: deterministic line/quadratic/cubic flattening, control bounds, builder; binary64 exact midpoint matches Rust `f32::midpoint` |
| `src/glyph.rs` | `glyph.blood` | Complete: glyph atlas, 8x8 outline coverage masks, bilinear fractional placement sampling |
| `src/cpu.rs` | `cpu.blood` | Complete for the ported tier: analytic fractional rectangle/clip coverage, 8x8 sampled paths and clip layers, glyph runs, gradients, images, opacity/filter/blend layers, blur/invert/grayscale/drop-shadow filters |
| `src/scene.rs` | `scene.blood` | Complete for the ported tier: display commands, validation, images, linear gradients, layer filters, all 16 CSS blend modes, analytic clip layers, drop-shadow |
| `src/gpu.rs` | `gpu.blood` | Complete: Tier A instanced rectangles/gradients and Tier B sparse-strip path compute over `ae-gpu`/`ae-shader`; live Metal parity tests |

## Parity notes

- Rectangles use the same analytic fractional-edge coverage as Rust
  (`rect_coverage` / `axis_coverage` overlap at pixel centers), including
  gradient rectangles and fractional clip intersections. The earlier
  whole-pixel snapping adaptation (`Rect::pixel_snap`) was removed; GPU Tier A
  instance payloads also pass unsnapped rectangles to the fragment shader.
- Coverage parity is pinned by tests with exact Rust reference pixel values:
  fractional rectangle edges, sub-pixel strips, abutting fractional boxes,
  0.8 px text decoration rows, fractional clips, fractional gradients,
  fractional rectangle paths, and fractional glyph placement.
- Rendering `crates/ae-shell-headless/testdata/pages/inline.html` at width 240
  against the committed `testdata/golden/inline.png` is byte-exact from both
  the CLI and the in-process renderer; `block.png` and `flex-grid.png` remain
  byte-exact.

## R15 paint-completeness port (T169)

- `color.blend_srgb` evaluates all 16 CSS Compositing and Blending Level 1
  blend modes (separable and non-separable hue/saturation/color/luminosity
  helpers) on sRGB triples; `BlendMode.from_css` parses every keyword.
- `scene.blood` adds `BlendMode`, `DisplayCommand.EndBlendLayer`,
  `DisplayCommand.BeginClipLayer`/`EndClipLayer`, and
  `LayerFilter.DropShadow`, with nesting validation for effect/clip layers.
- CPU `composite_top_layer` implements gamma-encoded sRGB general blend
  compositing (`Cr = (1 - ab) * Cs + ab * B(Cb, Cs)`), `drop-shadow` (offset
  tinted alpha silhouette, Gaussian blur, source-over originals), and
  `composite_clip_layer` masks a layer by an 8x8-sampled path fill rule.
- Hybrid GPU path returns explicit `RasterError.Unsupported` for blend and
  clip layers (no offscreen blend/clip pipeline yet).

### R15 second slice (T176)

- `DisplayCommand.BeginAlphaMask`/`EndAlphaMask` compose an alpha mask layer
  onto the underlying layer with `DestinationIn` scaling and stack validation.
- `DisplayCommand.BackdropFilter { rect, mask, filters, clip }` reads the
  backdrop through every open layer, applies ordered filter chains, and writes
  the filtered backdrop back with analytic rect or path-mask coverage.
- `LayerFilter` adds `Brightness`, `Contrast`, `Saturate`, `Sepia`,
  `HueRotate`, and `Opacity`; `color.blood` implements the matching
  gamma-encoded sRGB color-matrix helpers.

### R15 remaining gaps

- SVG filter primitives, fast tiled rasterizer, rounded clip layers beyond
  analytic paths, R16 3D projected images, and R17 SVG work remain outside
  this pass. Hybrid GPU execution returns explicit `RasterError.Unsupported`
  for backdrop and alpha-mask layers (no offscreen pipeline yet).

## Verification

- `blood check crates/ae-raster` — ok
- `blood test crates/ae-paint crates/ae-raster` — 211 combined picked / 211 passed / 0 failed
  (T176 includes alpha-mask, backdrop-filter, and per-pixel filter raster tests)
- `blood lint crates/ae-raster` — 0 findings
- T141 x86_64 Ubuntu 24.04 + Mesa lavapipe verification ran `ae-raster` in the
  combined `ae-shader`/`ae-gpu`/`ae-paint`/`ae-raster` suite (199 picked / 199
  passed / 0 failed) and `spirv-val --target-env vulkan1.2` accepted the Tier
  A/Tier B shaders.
- `blood check` (workspace) — ok

## R16 projected images (T181)

Ported the R16 projected-image scene/raster core from Rust `80d9660b`
(`scene.rs`, `cpu/projected.rs`):

- `Projection { to_plane, depth, area, tile, repeating }` with `translated()`
  and scene validation of finite homography/depth and positive tile area.
- `DisplayCommand.ProjectedImage { rect, image, projection, opacity, clip }`.
- CPU reference rasterization: per-device-pixel homography lookup into the
  plane, behind-the-viewer (`depth <= 0`) rejection, plane-area containment,
  tile repeat wrapping, premultiplied bilinear sRGB sampling with opacity, and
  clip/device bounds. No extra pixels are allocated for a projected command.
- `DisplayCommand.LinearGradientPath` with CPU analytic path fill over the
  existing two-color linear gradient evaluator (used for 3D-projected gradient
  rectangles).
- GPU hybrid path returns explicit `RasterError.Unsupported` for both
  `ProjectedImage` and `LinearGradientPath` (no textured/gradient path pipeline
  yet).
- Tests: `projected_tests.blood` ports all 4 upstream
  `crates/ae-raster/tests/projected_image.rs` cases adapted to the single CPU
  reference rasterizer (backplane rejection, translated projection, clip/
  opacity, repeating tile wrap). `ae-raster` total: 66 tests (baseline 62, +4),
  0 failures.

### R16 remaining gaps (exact)

- **`FastCpuRasterizer`/tiled occlusion not ported**: Blood raster has only the
  exact CPU reference rasterizer, so upstream's tiled `draw_run`/`Occlusion`
  opaque-plane skip optimization and its unit test
  (`a_covering_opaque_image_closes_every_pixel_below_it`) are not ported. The
  upstream projected-image tests' Fast-vs-CPU picture equality assertions are
  replaced with direct reference-pixel checks.
- **Warp budget/tiling**: there is no bounded strip warp buffer or
  `SurfaceBudget`; a projected image is sampled directly over its clipped screen
  rectangle, so the upstream "above the warp budget" stress case is not
  exercised.
- **GPU projected images**: `HybridRasterizer` returns `Unsupported` for
  `ProjectedImage` and `LinearGradientPath`; no Metal/Vulkan textured warp or
  gradient-path pipeline exists yet.
- **SVG filter primitives / fast tile rasterizer** from the same upstream file
  tree remain outside this R16 pass.

## R17 SVG filter/mask surface primitives (T200)

Added `svg.blood` (namespace `ae.raster`) with bounded premultiplied sRGB
`SvgSurface` helpers used by `ae-paint`'s SVG renderer:

- Surface allocation (`svg_surface_new`, 16M pixel cap), flood, pixel get/set,
  source-over, opacity, RGBA8 conversion both ways, bilinear sampling.
- Operations corresponding to SVG filter primitives: Gaussian blur (separable
  kernel), offset (bilinear), color matrix (sRGB or linearRGB), component
  transfer (identity/table/discrete/linear/gamma), composite (over/in/out/atop/
  xor/arithmetic), blend via all existing `BlendMode`s, merge, alpha/luminance
  mask multiplication, morphology dilate/erode, and tile clone.
- Tests: `svg_tests.blood` (6 tests). `ae-raster` total is 72 tests (baseline
  66, +6), all passing.

### R17 remaining gaps (exact)

- No SIMD or GPU implementation of the SVG filter/mask surface primitives; all
  operations are scalar CPU loops, and no tiled filter cache or work-area
  partitioning exists.
- `svg_surface_tile` is a pass-through clone rather than true subregion tiling;
  lighting convolution has no reusable surface helper (paint evaluates lighting
  and turbulence/convolve locally).
- The fast tiled rasterizer/analytic AA SVG path coverage from upstream
  `cpu/analytic.rs`/`tile.rs` is not wired to SVG surfaces.
