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
| `src/gpu.rs` | `gpu.blood` | Complete for the Blood display-command model: R20a `ae.gpu.GpuRasterCore` retained-target compute path (`rasterize_to_target`/`rasterize`), path strips, gradients, glyphs/images/projected warp, layers/filters/clip/alpha/backdrop; live Metal parity tests |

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

## R19 fast CPU rasterizer + R20a shader corpus (T220)

Ported the feasible pure/deterministic R19 and R20a deltas from Rust
`80d9660b` without touching the Rust tree or `ae-testing`:

- `format.blood`: `PixelFormat` (`Rgba8` 4 B/px, `RgbaF16` 8 B/px,
  `RgbaF32` 16 B/px) with `bytes_per_pixel`/`name`, `RgbaF16`/`Rgba8Premul`
  pack/unpack, IEEE 754 binary16 conversions (`f32_to_f16`/`f16_to_f32` via
  `std.f32.to_f16`/`std.f16`), and `CompactSurface` backed by real
  compact byte storage with `byte_len`, `write_span`, and `to_rgba8_image`.
- `analytic.blood`: fixed-point 1/1024 signed-area scanline edge integrator
  ported from `cpu/analytic.rs` — `FixedPath` (origin-relative snap + flatten),
  `pixel_bounds`, `AnalyticScratch`, `analytic_rows`,
  `visit_analytic_rows`, and `analytic_coverage_at`, with non-zero and
  even-odd fill rules and fractional clip handling.
- `simd.blood`: `SimdBackend` (`Scalar`/`Neon`/`Sse42`/`Avx2`) with
  `name`/`uses_wide_lanes`, deterministic `detect()` (Blood exposes no CPUID
  service, so `Scalar` is selected), and scalar/4-pixel-chunk-equivalent
  `blend_uniform_srgb_row` / `blend_uniform_srgb_cov_row` loops that are
  bit-identical across profiles.
- `fast.blood`: `FastRasterOptions` (`tile_size` 16..=512 validation,
  `threads`, `format`, `simd`, `analytic_aa`), `FastCpuRasterizer`
  (`new`/`with_options`/`options`), `rasterize`, `rasterize_compact`,
  `rasterize_sprite_surface`, and `SrgbSpriteSurface`
  (`from_premul`/`approx_bytes`/`crop`). Tiles bound the conversion work and
  the deterministic worker model processes at most `threads` tiles per batch
  without spawning OS threads or using unsafe code, so output is byte-identical
  across thread counts, tile cuts, and SIMD profiles.
- `cpu.blood`: factored `rasterize_scene_premul(scene, analytic_aa)` and
  `quantize_premul_to_rgba8`; `analytic_aa = true` routes `FillPath`,
  `LinearGradientPath`, and `EndClipLayer` through exact analytic coverage
  while every other command keeps the canonical 8×8 oracle path.
- `gpu_shaders.blood`: ported all 12 closed-list R20a WGSL shader sources from
  `gpu.rs` (`TIER_A_WGSL`, `STRIP_RENDER_WGSL`, `WGSL_SRGB_HELPERS`, and the ten
  `CS_*_BODY` compute bodies with `with_helpers`). The `ae-shader` Blood
  frontends parse all 12 to MSL and SPIR-V and self-validate the SPIR-V.

Tests added (14 new raster tests; `ae-raster` now 86 tests):
`f16_roundtrip_handles_specials_and_normals`,
`compact surface reports format byte length and quantizes`,
`analytic_aa_is_strictly_closer_to_exact_than_8x8_oracle`,
`analytic_handles_even_odd_fractional_clip_and_invariance`,
`simd_backend_names_and_bulk_blend_match_scalar`,
`fast_matches_oracle_within_1_lsb_across_formats_and_tiles`,
`fast_is_byte_identical_across_threads_and_simd_backends`,
`analytic_handles_even_odd_fractional_clip_and_alpha_mask`,
`cross_tile_blur_and_backdrop_filter_match_oracle_exactly`,
`a_blur_elsewhere_leaves_other_edges_unchanged`,
`coverage_is_invariant_under_whole_pixel_moves_and_tile_cuts`,
`sprite_surface_quantizes_to_the_rasterized_image`,
`fast_rejects_invalid_tile_size`, and
`all_closed_list_wgsl_shaders_compile_to_msl_and_spirv`.
Rust `80d9660b` has 70 `#[test]` attributes in `crates/ae-raster`
(`src/cpu/tests.rs` 28, `src/cpu/tests_fast.rs` 10, `src/cpu/tests_lines.rs` 4,
`src/gpu.rs` 4, `tests/gpu_diff.rs` 4, `tests/projected_image.rs` 4,
`src/glyph.rs` 11, `src/color.rs` 4, `src/geometry.rs` 3, `src/path.rs` 1,
`src/cpu/projected.rs` 1); Blood `ae-raster` now runs 86 test declarations
including its R15/R16/R17/R19 suites.

### R19/R20a remaining gaps (exact)

- **True tile-local execution/culling:** `FastCpuRasterizer` rasterizes the
  scene through the reference/analytic premultiplied pipeline and then runs a
  bounded tile conversion schedule; upstream's `PreparedScene` per-tile command
  bins, opaque `Occlusion` plane skipping, tile-local layer bounds, and
  single-surface effect fallback (`has_cross_tile_effect` + `render_whole`) are
  not ported.
- **OS thread parallelism:** no `std::thread`/`std.tasks` worker pool is used;
  the worker count only bounds deterministic tile batches. `threads = 0`
  resolves to one worker instead of `available_parallelism()`.
- **Hardware SIMD/CPUID:** `SimdBackend.detect()` returns `Scalar`; NEON/SSE/AVX
  intrinsics and runtime feature detection are not exposed in Blood. Wide
  profiles run equivalent 4-pixel Blood loops.
- **Decoration line command tests:** upstream `cpu/tests_lines.rs` exercises
  `Decoration`/`LineSet`/`TextLines`, which the Blood `scene.blood` display
  command model does not have; not ported.
- **R20a GPU raster core:** the shader corpus now parses and emits MSL/SPIR-V,
  but the upstream `HybridRasterizer` retained `GpuTarget`, AOT pipeline
  creation for all 12 pipelines, instanced strip render pass, GPU glyph atlas,
  compute strip/gradient-path/glyph/image/layer/filter/blur passes, retained
  target readback, and `live_metal_all_display_commands_match_cpu_within_one_lsb`
  live Metal parity test are not ported. Blood `HybridRasterizer` remains the
  older Tier A/Tier B path.
- **Bench configurations:** `raster_bench` configuration additions were not
  placed in `ae-testing` (owned by T214); compact-format/SIMD/tile options are
  exposed through `FastRasterOptions` in `ae-raster` for future bench wiring.
- **GPU projected images / SVG fast paths** remain as described above.

## T231 analytic SVG coverage helper

- Added `svg_surface_coverage_rows` in `svg.blood` over the R19 fixed-point
  analytic path coverage, so `ae-paint` SVG surfaces get exact fill-edge
  antialiasing without duplicating the rasterizer. Existing scalar/GPU/tiling
  gaps remain as listed above.

## T238 R20a GPU raster core wiring (`crates/ae-raster`)

- `HybridRasterizer` now owns `ae.gpu.GpuRasterCore` and exposes
  `create_target`, `readback_target`, `rasterize_to_target`, `rasterize`, and
  `release`; `readback_target` converts the core's RGBA8 readback bytes into an
  `ae.raster.Image`. The older in-crate Tier A/Tier B WGSL pipelines and shader
  sources were removed from `gpu.blood`.
- Display-list traversal now runs the real R20a compute/render-pass primitives:
  - `SolidRect`/`LinearGradientRect` batch into `GpuRasterCore.dispatch_rects`
    using unsnapped payloads so fractional edges match the Blood canonical CPU
    analytic-coverage oracle.
  - `FillPath` builds 8x8 CPU-oracle coverage strips in `gpu.blood` and
    dispatches `dispatch_strips`; `LinearGradientPath` maps two-stop gradients
    to `dispatch_gradient_path` (sRGB/linear-sRGB).
  - `GlyphRun` uploads placements through the persistent CPU glyph atlas and
    `dispatch_glyph_run`; `Image`/`RepeatedImage` use `dispatch_image`;
    `ProjectedImage` warps through the same bilinear homography sampling as the
    CPU oracle and then blits through the GPU image pass.
  - `BeginLayer`/`EndLayer` run isolated targets with all per-pixel filters plus
    three-pass GPU blur; `BeginClipLayer`/`EndClipLayer` use strip mode 1;
    `BeginAlphaMask`/`EndAlphaMask` use the alpha-mask composite pass;
    `BackdropFilter` uses GPU copy/filter/blur with rect or path-mask
    compositing.
- Unsupported features stay explicit and typed, matching upstream:
  `EndLayer`/`BackdropFilter` `drop-shadow()` and `EndBlendLayer` blend-mode
  layers return `RasterError.Unsupported`; a live test verifies the CPU
  rasterizer still succeeds for the same scenes.
- Consolidated duplicated WGSL constants: deleted `gpu_shaders.blood`; the
  closed-list R20a shader source has one owner in `ae-gpu/raster_shaders.blood`.
  `gpu_shaders_tests.blood` now verifies those `ae.gpu` sources through
  `ae-shader` MSL/SPIR-V compilation and validation.
- Tests added (live Metal, `@target(os: "macos")`):
  `live_metal_all_display_commands_match_cpu_within_one_lsb` (all Blood display
  command variants, fractional edges/clips, target mismatch validation) and
  `live_metal_unsupported_filters_stay_typed_and_cpu_fallback_works`.
- Test counts: Rust `80d9660b` has 70 `#[test]` attributes in `ae-raster`
  (including 4 in `gpu.rs`); Blood `ae-raster` now has 88 test declarations
  (all runnable on macOS, including existing R15/R16/R17/R19 suites), all
  passing.
  `blood check` (workspace), `blood test crates/ae-raster crates/ae-gpu
  --timeout 180` (141 picked, 0 failed, 1 skipped Linux Vulkan test), and
  `blood lint crates/ae-raster crates/ae-gpu` (only the pre-existing
  `scene.blood` `Projection` `large_copy_struct` advice; 0 findings in edited
  files) pass.

### T238 remaining gaps (exact)

- **Upstream display-command breadth:** Blood `scene.blood` still models
  `LinearGradientPath`, not upstream 80d9660b `TextLines` or multi-stop
  `FillGradient`; those commands are not present to traverse. Blend-mode
  (`EndBlendLayer`) layers remain typed `Unsupported` on GPU exactly like
  upstream, while CPU supports them.
- **Tight per-layer bounds:** Blood allocates each isolated layer target at
  full scene dimensions with root bounds; upstream's `compute_layer_bounds`
  tight per-command bounds/blur-padding allocation is not ported (same pixels,
  higher memory for large nested layers).
- **Glyph atlas GPU upload caching:** `ae.gpu.GpuGlyphAtlas` keeps persistent
  CPU words/dedup/entries but uploads the backing words per glyph run instead
  of retaining a cached GPU storage buffer (done to keep `GpuRasterCore`
  non-linear so existing non-consuming `HybridRasterizer` callers keep their
  API); the CPU atlas stays persistent.
- **Render-pass fast path:** `ae.gpu.GpuRasterCore.rasterize_strips_render_pass`/
  `rasterize_quads_render_pass` are ported and live-tested in `ae-gpu`, but the
  matching `ae-raster.HybridRasterizer.rasterize_strips_render_pass` wrapper is
  not yet exposed; the default scene/target path uses compute passes and works
  on Metal (live-tested) and by construction on Vulkan compute.
- **Live Linux Vulkan:** the new scene/target compute path was not re-run live
  on a Linux Vulkan host in this task; live parity evidence is macOS arm64
  Metal plus prior T141 lavapipe compute evidence.
- **Direct clear** remains a GPU compute pass; `rasterize_to_target` performs
  zero CPU readback internally.


## T247 large projected path fallback and composite memo

- `CpuRasterizer` `FillPath` uses the existing exact signed-area analytic
  coverage path as a bounded fallback when the path control bounds cover at
  least 500,000 pixels; smaller paths keep the canonical 8x8 supersampling path.
- Analytic solid fills and `composite_top_layer` memoize the exact sRGB
  composite result for repeated `(src, dst)` pairs (one-entry cache), avoiding
  redundant gamma conversions over flat large regions while staying
  bit-identical for cached values.
- Verification: `blood test crates/ae-raster --timeout 180` passes (88 local
  tests); `nested_filter_budget` passes in ~14 s.
- Remaining gaps (exact): very large paths above the threshold use analytic
  coverage instead of the 8x8 oracle (minor edge-coverage differences); nested
  filter layers are still allocated at full scene size rather than tight
  per-layer bounds/tiles.
