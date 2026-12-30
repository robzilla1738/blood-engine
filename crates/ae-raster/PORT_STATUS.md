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
