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

## T220 upstream 80d9660b emission fixes

- `msl.blood`: helper parameter names that shadow module globals are now
  excluded from the global-reference scan (`visible_globals`), so the MSL
  emitter no longer appends duplicate shadowed global parameters. Test:
  `helper_param_shadowing_global_is_not_duplicated`.
- `spirv.blood`: immutable struct `let` bindings are stored as SSA values
  (`LocalSlot.ssa_value`) instead of creating `OpVariable Function` entries
  that violate VUID-StandaloneSpirv-None-10684; `For`/`While` conditions are
  evaluated in a dedicated check block after `OpLoopMerge` so the merge
  instruction immediately precedes the branch even for short-circuit
  conditions; GLSL extended-instruction scalar operands are coerced/splatted
  to vector result shapes. Tests:
  `spirv_struct_let_avoids_function_variable_and_loop_merges_precede_branch`,
  `spirv_scalar_ext_operands_splat_to_vector_result`.
- Test status: `ae-shader` now 19 tests (14 Rust reference tests + 2 T141
  regressions + 3 T220 regressions), all passing; `blood lint crates/ae-shader`
  has no findings in edited files.
- Remaining gaps unchanged: MSL is not compiled/executed inside `ae-shader`,
  SPIR-V execution is only exercised through `ae-gpu`, GLSL remains ES 3.00
  vertex/fragment only, and `validate_spirv` is an in-tree structural validator
  rather than full `spirv-val`.

## T235 R20a shader corpus

- No `ae-shader` source changes were required: the existing WGSL parser,
  MSL emitter, SPIR-V emitter, and validator compile all 12 R20a GPU raster
  shaders (`TIER_A_WGSL`, `STRIP_RENDER_WGSL`, and the ten `CS_*` bodies with
  shared helpers) to MSL and valid SPIR-V. The corpus check is exercised from
  the new `ae-gpu` `raster_tests.blood` suite, and the live macOS Metal path
  creates all 12 pipelines (2 render + 10 compute) from this output.
- Test count unchanged at 19; `blood test crates/ae-gpu crates/ae-shader
  --timeout 180` passes with 0 failures and `blood lint crates/ae-gpu
  crates/ae-shader` reports 0 findings.
