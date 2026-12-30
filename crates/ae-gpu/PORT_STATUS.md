# ae-gpu Blood port — status

Blood edition of the Rust crate `crates/ae-gpu`, namespace `ae.gpu`.

## Modules

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Complete: backend/format enums, validation, ranges, usage bitsets, binding/pipeline compatibility, byte sizes, typed errors, portable `Device` API routed to native Metal on macOS arm64 and the pure-Blood software core on Vulkan |
| `src/software` (Rust clean-room shader execution not in crate) | `software.blood` | Complete pure-Blood execution core over `ae-shader` IR: compute dispatch, rasterization, blending, sRGB, texture formats; used by the portability path |
| `src/metal/mod.rs` (portable Metal behavior) | `metal/mod.blood` | Portable `Device` Metal adapter over the native driver, validation, stage-in packing helpers, typed errors |
| `src/metal/ffi.rs` + `src/metal/mod.rs` (native path) | `metal/ffi.blood`, `metal/native.blood`, `metal_bridge.c` | Native macOS arm64 Metal backend behind `MetalFfi`: device/queue, MSL shader library compilation, compute/render pipeline creation (including Metal `vertexAttributes` stage-in reflection/packing), shared buffers/textures, CPU read/write, compute dispatch, single-draw render pass, explicit release |
| `src/metal/mod.rs` tests | `metal_tests.blood`, `native_tests.blood` | Stage-in packing tests, pure native Metal mapping/validation tests, and in-tree live Metal device/compute/render/stage-in/buffer/texture/error tests |
| `src/vulkan/mod.rs` (portable behavior and native driver) | `vulkan/mod.blood` | Portable `Device` software fallback preserved: SPIR-V validation, host-visible buffer state, compute dispatch over the pure-Blood core; incomplete graphics/texture operations return the same typed milestone errors as the Rust compile-time backend |
| `src/vulkan/mod.rs` (native path) | `vulkan/ffi.blood`, `vulkan/native.blood`, `vulkan_bridge.c` | Opt-in native Linux Vulkan 1.3 backend behind `VulkanFfi`: `libvulkan.so.1` dlopen/dlsym loader, device/queue creation, SPIR-V shader module, compute pipeline/layout, host-visible buffer create/write/read, compute dispatch, explicit release, and the Rust backend's typed milestone errors for graphics pipeline/texture/render pass |
| `src/lib.rs` + `src/vulkan/mod.rs` tests | `lib_tests.blood`, `vulkan_tests.blood` | Existing tests retained; native Vulkan validation/config tests, typed-error tests, and bridge-stub symbol tests added |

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

## Native Vulkan backend (opt-in on Linux)

- `vulkan_bridge.c` is the C shim mirroring the Rust `src/vulkan/mod.rs`
  backend. It loads `libvulkan.so.1` with `dlopen`/`dlsym` and declares the
  Vulkan 1.3 core ABI structs/functions directly, so no Vulkan SDK headers or
  link-time Vulkan dependency are required. It implements the operations the
  Rust backend actually provides:
  surfaceless instance + combined graphics/compute physical-device selection +
  logical device/queue creation; SPIR-V shader module creation; compute
  pipeline creation with pipeline layout and the 32-slot storage-buffer
  descriptor set layout; host-visible buffer allocation, host-coherent/flush
  map write and invalidate read; compute dispatch with transient descriptor
  pool/command pool/command buffer/queue submit/wait idle; and explicit release
  for every handle. The device is reference-counted by child resources so the
  logical device and loader remain alive until the last released handle,
  matching the Rust `Rc<SharedDevice>` ordering.
- The graphics pipeline, texture, and render-pass bridge entries preserve the
  Rust compile-time backend's typed milestone errors (they are not faked):
  `PipelineCreation` for render pipelines, `ResourceCreation` for texture
  creation, `Validation` for texture upload, `Readback` for texture readback,
  and `Command` for render-pass execution. These match the Rust source, which
  itself intentionally leaves those operations unimplemented.
- `vulkan/ffi.blood` declares the safe `VulkanFfi` extern service over
  `vulkan_bridge.c`. `package.blood` lists every Vulkan bridge symbol in
  `ffi.symbols`, builds both C bridges in `common.c_sources`, keeps macOS
  `objc`/`Metal`/`Foundation` links, and adds `libs: ["dl"]` on Linux.
- `vulkan/native.blood` exposes the native API:
  `VulkanDevice`, `VulkanShaderLibrary`, `VulkanComputePipeline`,
  `VulkanRenderPipeline`, `VulkanBuffer`, `VulkanTexture`,
  `VulkanBufferBinding`, `VulkanComputeDispatch`, and `VulkanRenderPassDesc`.
  Every construct/create/execute/transfer/release entry point carries
  `needs { VulkanFfi }`, validates the same HAL preconditions as `Device`
  (identifier/range/extent/usage/binding rules), and maps bridge failures to
  the same typed `GpuError` variants as the Metal native API. Off Linux,
  `VulkanDevice.new` returns `GpuError.BackendUnavailable`; on Linux a missing
  `libvulkan.so.1` returns `GpuError.BackendUnavailable` with the Rust loader
  message, while other device failures return `GpuError.DeviceCreation`.
  Buffer write/read errors map to `Readback`; create/upload/read pipeline
  errors match the native Metal mapping and preserve the milestone messages.
- `VulkanDevice.create_shader_library` validates the SPIR-V header words
  (`words.len() >= 5 && words[0] == SPIRV_MAGIC`) before calling the bridge,
  mirroring Rust `create_shader_module`.

### Portable `Device` and capability wiring

- `MetalFfi` remains an explicit capability as before. The workspace grants
  `allow_ffi: true` on every dependency edge needed for root reachability to
  `ae-gpu` and to packages whose tests or mains provide the service:
  `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell` all
  already have `allow_ffi: true` on their `ae-gpu` (and transitive) edges, and
  their roots currently provide only `ae.gpu.MetalFfi` (plus
  `AppKitFfi`/`KernelSandbox` where applicable).
- `VulkanFfi` is an explicit capability in Blood 0.0.26 as well. Native Vulkan
  consumers declare `needs { VulkanFfi }` and provide
  `provide { ae.gpu.VulkanFfi } { .. }` at the program/test root. The in-tree
  `vulkan_tests.blood` tests provide it locally.
- **Portable `Device` on Vulkan is intentionally not wired to `VulkanFfi` in
  this change.** Adding `needs { VulkanFfi }` to the portable `Device`
  entry points would force every existing consumer crate root
  (`ae-raster`, `ae-paint`, `ae-compositor`, `ae-webgpu`, `ae-shell`, and
  their tests/mains) to add `VulkanFfi` to its `provide` layer; editing those
  crates is outside the `ae-gpu` change boundary. The portable `Device`
  Vulkan path therefore remains on the pure-Blood software core so all
  existing workspace checks/tests keep working. Native Vulkan is opt-in via
  `VulkanDevice` and the `VulkanFfi` service until the consumer roots are
  updated together.

## Deliberate Blood adaptations / remaining gaps

- **Software core retained for portable Vulkan Device:** `software.blood` has
  no FFI and remains the execution path for portable `Device` on the Vulkan
  surface and pure helper tests. It mirrors Metal fragment
  `@builtin(position)` semantics for struct inputs so the shared shader corpus
  is consistent across both backends.
- **Native Vulkan graphics/texture features remain unimplemented:** matching
  the Rust crate's compile-time milestone, Vulkan render pipelines, textures,
  texture upload/readback, and render-pass execution return the same typed
  errors instead of being implemented. Vulkan compute over real drivers is
  implemented in the bridge/native API but not live-verified on this host.
- **No live Linux Vulkan verification:** development runs on macOS arm64 with
  no Linux Vulkan loader/device. Verified: `vulkan_bridge.c` compiles cleanly
  with `-std=c11 -Wall -Wextra -Werror` for Linux x86-64 and Linux arm64
  (`zig cc`) and for macOS (clang); the macOS stub symbols link through Blood
  and are exercised by tests; pure Vulkan mapping/validation/SPIR-V checks and
  typed-error mapping tests pass. Untested/unverified: actual `dlopen` of
  `libvulkan.so.1`, instance/physical/logical device creation, VkFormat/usage
  acceptance by a driver, SPIR-V module/pipeline creation on a driver,
  buffer mapping/flush/invalidate on coherent and non-coherent memory,
  descriptor updates, command submission, queue wait, and resource teardown
  against a live Vulkan driver. No live Vulkan behavior is claimed.
- **Usage bits:** Metal texture usage maps `SHADER_READ`/`SHADER_WRITE`/
  `RENDER_TARGET` to Metal usage bits; `COPY_DST`/`COPY_SRC` rely on shared
  storage transfer exactly like the Rust backend. Native Vulkan maps all five
  portable texture usages to `VkImageUsageFlags` (`TRANSFER_SRC`,
  `TRANSFER_DST`, `SAMPLED`, `STORAGE`, `COLOR_ATTACHMENT`) and portable buffer
  usages to `VkBufferUsageFlags` exactly like Rust `vulkan_buffer_usage`.
- **Error text buffer:** each bridge's thread-local error text is 8 KiB so
  compiler diagnostics and the underlying error are not truncated by warnings.

## Verification

- `blood check crates/ae-gpu` — ok
- `blood test crates/ae-gpu` — 34 picked / 34 passed / 0 failed
  (24 pre-existing tests including live native Metal tests + 10 new native
  Vulkan pure validation/config, bridge-stub, and typed-error mapping tests)
- `blood check` (workspace) — ok
- `clang -std=c11 -Wall -Wextra -Werror -c vulkan_bridge.c` (macOS stub path) — ok
- `zig cc -target x86_64-linux-gnu -std=c11 -Wall -Wextra -Werror -c vulkan_bridge.c` — ok
- `zig cc -target aarch64-linux-gnu -std=c11 -Wall -Wextra -Werror -c vulkan_bridge.c` — ok
- `blood test` (workspace) — 4128 picked / 4128 passed / 0 failed
  (3 pre-existing manual skips) on macOS arm64; unrelated crates unchanged
