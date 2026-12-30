# ae-gpu Blood port — status

Blood edition of the Rust crate `crates/ae-gpu`, namespace `ae.gpu`.

## Modules

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Complete: backend/format enums, validation, ranges, usage bitsets, binding/pipeline compatibility, byte sizes, typed errors, portable `Device` API routed to native Metal on macOS arm64 |
| `src/software` (Rust clean-room shader execution not in crate) | `software.blood` | Complete pure-Blood execution core over `ae-shader` IR: compute dispatch, rasterization, blending, sRGB, texture formats; used by the Vulkan portability path |
| `src/metal/mod.rs` (portable Metal behavior) | `metal/mod.blood` | Portable `Device` Metal adapter over the native driver, validation, stage-in packing helpers, typed errors |
| `src/metal/ffi.rs` + `src/metal/mod.rs` (native path) | `metal/ffi.blood`, `metal/native.blood`, `metal_bridge.c` | Native macOS arm64 Metal backend behind `MetalFfi`: device/queue, MSL shader library compilation, compute/render pipeline creation (including Metal `vertexAttributes` stage-in reflection/packing), shared buffers/textures, CPU read/write, compute dispatch, single-draw render pass, explicit release |
| `src/metal/mod.rs` tests | `metal_tests.blood`, `native_tests.blood` | Stage-in packing tests, pure native Metal mapping/validation tests, and in-tree live Metal device/compute/render/stage-in/buffer/texture/error tests |
| `src/vulkan/mod.rs` | `vulkan/mod.blood` | Public Vulkan behavior preserved: SPIR-V validation, host-visible buffer state, compute dispatch over the pure-Blood core; incomplete graphics/texture operations return the same typed milestone errors |
| `src/lib.rs` tests | `lib_tests.blood`, `vulkan_tests.blood` | Existing tests retained; live Metal tests run in-tree against native Metal |

## Native Metal backend

- `metal_bridge.c` is the C shim mirroring the Rust `src/metal/ffi.rs` and
  `src/metal/mod.rs` monomorphic arm64 Objective-C calls. It contains no
  Objective-C source (C mode on every target) and compiles to stubs off Apple
  platforms so Linux links do not change.
- `metal/ffi.blood` declares the safe `MetalFfi` extern service over
  `metal_bridge.c`. `package.blood` lists every bridge symbol in `ffi.symbols`,
  builds `metal_bridge.c`, and links `objc`, `Metal`, and `Foundation` on
  macOS.
- `metal/native.blood` exposes the native API:
  `MetalDevice`, `MetalShaderLibrary`, `MetalComputePipeline`,
  `MetalRenderPipeline`, `MetalBuffer`, `MetalTexture`,
  `MetalBufferBinding`, `MetalComputeDispatch`, and `MetalRenderPassDesc`.
  Every construct/create/execute/transfer/release entry point carries
  `needs { MetalFfi }`, validates the same HAL preconditions as `Device`, and
  returns the same typed `GpuError` variants on failure. Off macOS,
  `MetalDevice.new` returns `GpuError.BackendUnavailable`; a null driver device
  or queue returns `GpuError.DeviceCreation` (no silent software fallback).
- On macOS arm64, `ae.gpu.Device.new(BackendKind.Metal)` (and
  `Device.new_preferred()`) creates a native `MetalDevice`; `compile_wgsl`,
  `compile_glsl`, pipeline/buffer/texture creation, host transfers, compute
  dispatch, render-pass execution, and explicit release all route to the
  `MetalFfi` bridge. `Device.new(BackendKind.Metal)` returns
  `GpuError.BackendUnavailable` off macOS, matching Rust.

### Capability wiring

`MetalFfi` is an explicit capability in Blood 0.0.26. The workspace grants
`allow_ffi: true` on every dependency edge needed for root reachability to
`ae-gpu` and to packages whose tests or mains provide the service:

- `ae-raster`, `ae-compositor`, and `ae-webgpu` grant `allow_ffi: true` on
  their `ae-gpu` dependency; `ae-paint` adds a direct `ae-gpu` dependency with
  `allow_ffi: true` for its GPU parity test.
- `ae-shell` grants `allow_ffi: true` on `ae-gpu`, `ae-raster`,
  `ae-compositor`, and `ae-paint`, and its `main`/tests provide
  `ae.gpu.MetalFfi` alongside their existing `ae.appkit.AppKitFfi` and
  `ae.kernel.KernelSandbox` layers.
- Functions that transitively reach the native Metal driver carry
  `needs { ae.gpu.MetalFfi }`; test roots and `main` wrap calls in
  `provide { ae.gpu.MetalFfi } { .. }`.

## Deliberate Blood adaptations / remaining gaps

- **Software core retained for Vulkan portability:** `software.blood` has no
  FFI and remains the execution path for the Vulkan surface and pure helper
  tests. It mirrors Metal fragment `@builtin(position)` semantics for struct
  inputs so the shared shader corpus is consistent across both backends.
- **Native Vulkan not implemented:** `libvulkan.so.1` dlopen/dlsym has no
  bridge, and this macOS host has no Linux Vulkan runtime to validate one. No
  unverified bridge or stubs were added; `vulkan/mod.blood` preserves the
  documented typed-error/software behaviour. Native Vulkan render/texture
  support remains the same gap as the Rust compile-time milestone.
- **Usage bits:** Metal texture usage maps `SHADER_READ`/`SHADER_WRITE`/
  `RENDER_TARGET` to Metal usage bits; `COPY_DST`/`COPY_SRC` rely on shared
  storage transfer exactly like the Rust backend.
- **Error text buffer:** the bridge's thread-local Metal error text is 8 KiB so
  compiler diagnostics and the underlying error are not truncated by warnings.

## Verification

- `blood check crates/ae-gpu` — ok
- `blood test crates/ae-gpu` — 24 picked / 24 passed / 0 failed
  (existing unit tests plus live native Metal tests)
- `blood check` (workspace) — ok
- `blood test` (workspace) — 4082 picked / 4082 passed / 0 failed
  (3 pre-existing manual skips; live native Metal tests included) on macOS arm64
