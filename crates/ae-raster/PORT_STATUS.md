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
| `src/cpu.rs` | `cpu.blood` | Complete: deterministic CPU rasterizer with analytic fractional rectangle/clip coverage, 8x8 sampled paths, glyph runs, gradients, images, layers, blur/invert/grayscale filters |
| `src/scene.rs` | `scene.blood` | Complete: display commands, validation, images, linear gradients, layer filters |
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

## Verification

- `blood check crates/ae-raster` — ok
- `blood test crates/ae-raster` — 51 local test declarations (127 picked /
  127 passed / 0 failed in the package graph query)
- `blood lint crates/ae-raster` — 0 findings
- T141 x86_64 Ubuntu 24.04 + Mesa lavapipe verification ran `ae-raster` in the
  combined `ae-shader`/`ae-gpu`/`ae-paint`/`ae-raster` suite (199 picked / 199
  passed / 0 failed) and `spirv-val --target-env vulkan1.2` accepted the Tier
  A/Tier B shaders.
- `blood check` (workspace) — ok
