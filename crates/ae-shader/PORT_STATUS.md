# ae-shader Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-shader`
(namespace `ae.shader`).

- WGSL and GLSL ES 3.00 parsers, semantic/type validator, and MSL 3.x and
  SPIR-V 1.5 emitters over the shared shader IR.
- Does not execute shaders: execution runs through `ae-gpu` (native Metal on
  macOS with `MetalFfi`, native Vulkan on Linux with `VulkanFfi`, and the
  standalone `ae.gpu.software` helper module).
- 16 tests: all 14 Rust reference tests plus two T141 SPIR-V regression tests
  (`spirv_entry_point_lists_statically_used_globals`,
  `spirv_loop_merges_and_render_interfaces_validate`).

## T141 SPIR-V emission fixes

- `OpEntryPoint` now lists every module-scope variable statically used by the
  entry point, directly or through transitively called helpers (storage,
  uniform, and private globals); `validate_spirv` rejects missing, duplicate, or
  non-variable interface ids.
- The same pass fixed `OpLoopMerge` placement immediately before the branch
  terminator, WGSL fragment `@builtin(position)` mapping to `FragCoord`,
  column-major/matrix-stride decoration for uniform matrix blocks, and
  scalar-weight `mix` splatting.

## Remaining gaps

- The package emits shader code but has no GPU runtime of its own; MSL is not
  compiled or executed here, and SPIR-V execution is covered only through
  `ae-gpu`'s native backend tests.
- GLSL support is limited to ES 3.00 vertex/fragment inputs (`compute` and
  other versions are rejected with structured diagnostics); unsupported WGSL
  attributes/address spaces also fail with structured errors.
- SPIR-V constant evaluation intentionally rejects non-literal
  aggregate/member/index/call initializers with an explicit diagnostic;
  `validate_spirv` is an in-tree validator, not a full SPIR-V toolchain.
- Linux live evidence is indirect: the T141 `spirv-val --target-env vulkan1.2`
  checks and the `ae-gpu` lavapipe live compute test consume this emitter's
  output; no standalone GPU test runs in `ae-shader`.

## Verification

- `blood check crates/ae-shader` — ok
- `blood test crates/ae-shader` — 16 picked / 16 passed / 0 failed
- T141 x86_64 Ubuntu 24.04 + Mesa lavapipe combined run
  (`ae-shader`/`ae-gpu`/`ae-paint`/`ae-raster`) passed 199/199 picked tests;
  generated WGSL compute/render and GLSL vertex/fragment SPIR-V validated with
  `spirv-val --target-env vulkan1.2`.
