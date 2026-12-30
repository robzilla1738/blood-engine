# ae-gpu Blood port — status

Blood edition of the Rust crate `crates/ae-gpu`, namespace `ae.gpu`.

## Modules

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Complete: backend/format enums, validation, ranges, usage bitsets, binding/pipeline compatibility, byte sizes, typed errors, portable `Device` API |
| `src/software` (Rust clean-room shader execution not in crate) | `software.blood` | Complete pure-Blood execution core over `ae-shader` IR: compute dispatch, rasterization, blending, sRGB, texture formats |
| `src/metal/mod.rs` (software HAL path) | `metal/mod.blood` | Portable `Device` Metal behavior, validation, Metal stage-in packing rules |
| `src/metal/ffi.rs` + `src/metal/mod.rs` (native path) | `metal/ffi.blood`, `metal/native.blood`, `metal_bridge.c` | Native macOS arm64 Metal backend behind `MetalFfi`: device/queue, MSL shader library compilation, compute/render pipeline creation (including Metal `vertexAttributes` stage-in reflection/packing), shared buffers/textures, CPU read/write, compute dispatch, single-draw render pass, explicit release |
| `src/metal/mod.rs` tests | `metal_tests.blood`, `native_tests.blood` | Stage-in packing tests plus pure native Metal mapping/validation tests |
| `src/vulkan/mod.rs` | `vulkan/mod.blood` | Public Vulkan behavior preserved: SPIR-V validation, host-visible buffer state, compute dispatch over the pure-Blood core; incomplete graphics/texture operations return the same typed milestone errors |
| `src/lib.rs` tests | `lib_tests.blood`, `vulkan_tests.blood` | 15 existing tests retained and passing |

## Native Metal backend

- `metal_bridge.c` is the C shim mirroring the Rust `src/metal/ffi.rs` and
  `src/metal/mod.rs` monomorphic arm64 Objective-C calls. It contains no
  Objective-C source (C mode on every target) and compiles to stubs off Apple
  platforms so Linux links do not change.
- `metal/ffi.blood` declares the safe `MetalFfi` extern service over
  `metal_bridge.c`. `package.blood` lists every bridge symbol in `ffi.symbols`,
  builds `metal_bridge.c`, and links `objc`, `Metal`, and `Foundation` on
  macOS.
- `metal/native.blood` exposes the opt-in native API:
  `MetalDevice`, `MetalShaderLibrary`, `MetalComputePipeline`,
  `MetalRenderPipeline`, `MetalBuffer`, `MetalTexture`,
  `MetalBufferBinding`, `MetalComputeDispatch`, and `MetalRenderPassDesc`.
  Every construct/create/execute/transfer/release entry point carries
  `needs { MetalFfi }`, validates the same HAL preconditions as `Device`, and
  returns the same typed `GpuError` variants on failure. Off macOS,
  `MetalDevice.new` returns `GpuError.BackendUnavailable`; a null driver device
  or queue returns `GpuError.DeviceCreation` (no silent software fallback).

### Capability-authority constraint (why `Device.new` stays software)

Blood 0.0.26 computes a package's `.Ffi` capability from workspace-root
reachability along `allow_ffi: true` dependency edges. In this workspace
`ae-gpu` is depended on by `ae-raster`, `ae-compositor`, and `ae-webgpu`
without `allow_ffi: true`, so:
- `ae-gpu`'s own tests cannot `provide { MetalFfi }` (`package does not
  declare capability .Ffi`);
- adding `needs { MetalFfi }` to `Device.new` / `compile_*` / `create_*` /
  `execute_*` / `read_*` would break those out-of-scope callers with
  `service_wiring`.

Within the allowed `crates/ae-gpu/**` scope there is no way to grant
`allow_ffi` on those downstream edges. The portable `Device` therefore remains
the no-capability pure-Blood core, and the native driver is reachable through
the opt-in `MetalDevice` API from any program root that adds
`Dep { name: "ae-gpu", allow_ffi: true }` and
`provide { ae.gpu.MetalFfi } { .. }`.

## Deliberate Blood adaptations / remaining gaps

- **Native Metal opt-in only:** `ae.gpu.Device.new(BackendKind.Metal)` still
  executes the pure-Blood core; it is not wired to `MetalDevice` because that
  would require capability rows on `Device` methods and `allow_ffi: true` on
  out-of-scope dependent manifests. Live native tests in this package are
  likewise impossible without such a root; they were verified on this macOS
  arm64 host in a standalone workspace copy that grants `allow_ffi: true`
  (device creation, compute COPY, triangle render, stage-in vertex draw,
  buffer/texture transfer, error paths, and the existing 15 tests).
- **Native Vulkan not implemented:** `libvulkan.so.1` dlopen/dlsym FFI faces
  the same `allow_ffi` authority constraint, and this macOS host has no Linux
  Vulkan runtime to validate a bridge. No unverified bridge or stubs were
  added; `vulkan/mod.blood` preserves the documented typed-error/software
  behaviour. Native Vulkan render/texture support remains the same gap as the
  Rust compile-time milestone.
- **Usage bits:** Metal texture usage maps `SHADER_READ`/`SHADER_WRITE`/
  `RENDER_TARGET` to Metal usage bits; `COPY_DST`/`COPY_SRC` rely on shared
  storage transfer exactly like the Rust backend.

## Verification

- `blood check crates/ae-gpu` — ok
- `blood test crates/ae-gpu` — 19 picked / 19 passed / 0 failed
  (15 existing + 4 pure native helper tests)
- `blood check` (workspace) — ok
- Native live Metal probe in a standalone workspace copy with
  `Dep { name: "ae-gpu", allow_ffi: true }` — 5 native Metal tests plus the
  package's existing tests passed on macOS arm64 (Metal 4, Apple M1 Pro)
