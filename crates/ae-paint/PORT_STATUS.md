# ae-paint Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-paint`
(namespace `ae.paint`).

- Paint property trees, cached display lists, hit testing, box
  decoration/effects/text lowering to `ae.raster` scenes, and paint diagnostics
  for unsupported border/radius/SVG/gradient forms.
- 109 tests, matching the 109 Rust reference tests (no added Blood tests).
- GPU paths use the `ae-gpu` portable HAL: the package grants
  `allow_ffi: true` on `ae-gpu`, and tests provide `ae.gpu.MetalFfi` and
  `ae.gpu.VulkanFfi`. The live GPU parity test
  `paint: disjoint_nested_clips_render_zero_pixels_on_cpu_and_gpu` is
  `@target(os: "macos")` (T141), so macOS picks 109 tests and Linux skips that
  one (108 runnable).

## Remaining gaps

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
- `blood test crates/ae-paint` — 109 picked / 109 passed / 0 failed on macOS
  (108 runnable on non-macOS because the live GPU parity test is macOS-gated)
- T141 x86_64 Ubuntu 24.04 + Mesa lavapipe combined run
  (`ae-shader`/`ae-gpu`/`ae-paint`/`ae-raster`) passed 199/199 picked tests.
