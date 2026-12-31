# ae-gpu Blood port — status

Blood edition of the Rust crate `crates/ae-gpu`, namespace `ae.gpu`.

## Modules

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Complete: backend/format enums, validation, ranges, usage bitsets, binding/pipeline compatibility, byte sizes, typed errors, portable `Device` API routed to native Metal on macOS arm64 and native Vulkan on Linux, with typed `BackendUnavailable`/`DeviceCreation` instead of a silent software fallback |
| `src/software` (Rust clean-room shader execution not in crate) | `software.blood` | Complete pure-Blood execution core over `ae-shader` IR: compute dispatch, rasterization, blending, sRGB, texture formats; retained as a standalone no-FFI helper module (not consulted by portable `Device`) |
| `src/metal/mod.rs` (portable Metal behavior) | `metal/mod.blood` | Portable `Device` Metal adapter over the native driver, validation, stage-in packing helpers, typed errors |
| `src/metal/ffi.rs` + `src/metal/mod.rs` (native path) | `metal/ffi.blood`, `metal/native.blood`, `metal_bridge.c` | Native macOS arm64 Metal backend behind `MetalFfi`: device/queue, MSL shader library compilation, compute/render pipeline creation (including Metal `vertexAttributes` stage-in reflection/packing), shared buffers/textures, CPU read/write, compute dispatch, single-draw render pass, `IOSurface`-backed `MetalSharedSurface` create/import/read/write, `MTLSharedEvent` timeline fences with GPU clear/wait/signal, explicit release |
| `src/metal/mod.rs` tests + `src/metal/surface.rs` (HOST-09a native delta) | `metal_tests.blood`, `native_tests.blood`, `surface_tests.blood` | Stage-in packing tests, pure native Metal mapping/validation tests, in-tree live Metal device/compute/render/stage-in/buffer/texture/error tests, and live shared-surface/timeline-fence create/import/clear/CPU roundtrip/typed-error tests |
| `src/vulkan/mod.rs` (portable behavior) | `vulkan/mod.blood` | Portable `Device` Vulkan adapter over the native driver: SPIR-V validation via `VulkanDevice.compile_*`, host-visible buffers, compute dispatch and render-pass binding mapping through `VulkanFfi`, typed error mapping, and the Rust compile-time milestone errors for graphics pipeline/texture/render pass |
| `src/vulkan/mod.rs` (native path) | `vulkan/ffi.blood`, `vulkan/native.blood`, `vulkan_bridge.c` | Native Linux Vulkan 1.3 backend behind `VulkanFfi`: `libvulkan.so.1` dlopen/dlsym loader, device/queue creation, SPIR-V shader module, compute pipeline/layout, host-visible buffer create/write/read, compute dispatch, explicit release, and the Rust backend's typed milestone errors for graphics pipeline/texture/render pass |
| `src/lib.rs` + `src/vulkan/mod.rs` tests | `lib_tests.blood`, `vulkan_tests.blood` | Existing tests retained; native Vulkan validation/config tests, typed-error tests, bridge-stub symbol tests, and portable `Device` Vulkan unavailable/adapter error-mapping tests added |

## Native Metal backend

- `metal_bridge.c` is the C shim mirroring the Rust `src/metal/ffi.rs` and
  `src/metal/mod.rs` monomorphic arm64 Objective-C calls. It contains no
  Objective-C source (C mode on every target) and compiles to stubs off Apple
  platforms so Linux links do not change.
- `metal/ffi.blood` declares the safe `MetalFfi` extern service over
  `metal_bridge.c`. `package.blood` lists every bridge symbol in `ffi.symbols`,
  builds `metal_bridge.c`, and links `objc`, `Metal`, `Foundation`,
  `CoreFoundation`, and `IOSurface` on macOS.
- `metal/native.blood` exposes the native API:
  `MetalDevice`, `MetalShaderLibrary`, `MetalComputePipeline`,
  `MetalRenderPipeline`, `MetalBuffer`, `MetalTexture`, `MetalSharedSurface`,
  `MetalSharedEvent`, `MetalBufferBinding`, `MetalComputeDispatch`, and
  `MetalRenderPassDesc`. Every construct/create/execute/transfer/release entry
  point carries `needs { MetalFfi }`, validates the same HAL preconditions as
  `Device`, and returns the same typed `GpuError` variants on failure. Off
  macOS, `MetalDevice.new` and the native shared-surface/timeline-fence entry
  points return `GpuError.BackendUnavailable`; a null driver device or queue
  returns `GpuError.DeviceCreation` (no silent software fallback).
- On macOS arm64, `ae.gpu.Device.new(BackendKind.Metal)` (and
  `Device.new_preferred()`) creates a native `MetalDevice`; `compile_wgsl`,
  `compile_glsl`, pipeline/buffer/texture creation, host transfers, compute
  dispatch, render-pass execution, and explicit release all route to the
  `MetalFfi` bridge. `Device.new(BackendKind.Metal)` returns
  `GpuError.BackendUnavailable` off macOS, matching Rust.

## Native Vulkan backend (portable Device on Linux)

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
- **Contained loader probes (T141):** `VulkanFfi.loader_probe_path` /
  `vulkan_native_loader_probe_path` probe an explicit loader path and map load
  failure to typed `BackendUnavailable` without aborting the process; the
  `vulkan loader failure is contained` test accepts a working real loader and
  also probes a nonexistent path so failure containment is exercised on hosts
  with `libvulkan.so.1` installed.
- The portable `Device` routes `Device.new(BackendKind.Vulkan)` to
  `VulkanDevice.new()`, with no silent software fallback. On Linux it creates
  the native device (missing `libvulkan.so.1` maps to
  `GpuError.BackendUnavailable` with the Rust loader message; other creation
  failures map to `GpuError.DeviceCreation`). Off Linux, including this macOS
  arm64 host, `Device.new(BackendKind.Vulkan)` returns
  `GpuError.BackendUnavailable`. On macOS `BackendKind.Metal` and
  `Device.new_preferred()` remain on the native Metal path unchanged.

### Portable `Device` and capability wiring

- `MetalFfi` and `VulkanFfi` are both explicit capabilities in Blood 0.0.26,
  declared in the same `ae-gpu` `.Ffi` block. The portable `Device` methods and
  the resource `release` functions carry `needs { MetalFfi, VulkanFfi }`
  because their Metal/Vulkan branches are statically matched; the native
  adapters in `metal/mod.blood` and `vulkan/mod.blood` declare their own
  `needs { MetalFfi }` / `needs { VulkanFfi }` rows.
- The workspace grants `allow_ffi: true` on every dependency edge needed for
  root reachability to `ae-gpu`: `ae-raster`, `ae-compositor`, `ae-webgpu`,
  `ae-paint`, and `ae-shell` (including transitive `ae-raster`,
  `ae-compositor`, and `ae-paint` edges) already carry it from the Metal
  wiring.
- All callers that transitively reach the portable `Device` (`ae-raster`,
  `ae-compositor`, `ae-webgpu`, `ae-paint`, `ae-shell` interactive/window
  paths, and their tests/mains) now carry `ae.gpu.VulkanFfi` alongside
  `ae.gpu.MetalFfi` in their `needs`/`provide` rows, and every root provides
  both services (plus `AppKitFfi`/`KernelSandbox` where applicable). In-tree
  `lib_tests.blood` and `vulkan_tests.blood` tests provide both services.

## Deliberate Blood adaptations / remaining gaps

- **Software core is an explicit helper, not a Device fallback:**
  `software.blood` has no FFI and remains a standalone pure helper core; the
  portable `Device` no longer consults it. It mirrors Metal fragment
  `@builtin(position)` semantics for struct inputs so the shared shader corpus
  remains consistent across both backends if a caller exercises the helpers
  directly.
- **Portable Vulkan on non-Linux hosts stays typed-unavailable:**
  `Device.new(BackendKind.Vulkan)` routes to `VulkanDevice` on every host, so
  macOS/non-Linux returns `GpuError.BackendUnavailable` (no software fallback).
  On macOS `BackendKind.Metal` and `Device.new_preferred()` remain Metal.
- **Native Vulkan graphics/texture features remain unimplemented:** matching
  the Rust crate's compile-time milestone, Vulkan render pipelines, textures,
  texture upload/readback, and render-pass execution return the same typed
  errors instead of being implemented. The milestone errors were live-checked
  on a real device at runtime (see Verification).
- **Live Linux Vulkan verification (aarch64 Linux + lavapipe):** in a Docker
  Desktop arm64 container (LinuxKit kernel 6.12.76, Debian trixie) with
  `libvulkan1` and `mesa-vulkan-drivers` (lavapipe), a cross-built Blood probe
  running with `VulkanFfi` created a native `VulkanDevice` through the real
  `libvulkan.so.1`, created a shader module from glslang-validated SPIR-V,
  built a compute pipeline, allocated/wrote/read a host-visible storage
  buffer, dispatched a compute shader, and read back the written value `42`.
  The same probe confirmed `create_render_pipeline` returns typed
  `PipelineCreation` and `create_texture` returns typed `ResourceCreation`
  from the live device. Resource release ran on the success path. The
  portable `Device.new(BackendKind.Vulkan)` also created a live lavapipe device
  and compiled a WGSL shader module through `ae-shader`.
- **Resolved ae-shader SPIR-V interface/loop emission:** driving a portable
  `Device.compile_wgsl` shader to `vkCreateComputePipelines` on lavapipe
  previously returned `VkResult -13` because `ae-shader` omitted
  statically-used storage/uniform/private globals from `OpEntryPoint`. The
  emitter now lists all statically-used module-scope variables per entry point
  (including through helper-call closure), `validate_spirv` rejects missing
  interface variables, and the same pass fixed `OpLoopMerge` placement
  (immediately before the branch terminator), fragment `@builtin(position)`
  mapping to `FragCoord`, uniform matrix block decoration, and scalar-weight
  `mix` splatting. Generated WGSL compute/render and GLSL vertex/fragment
  SPIR-V validates with `spirv-val --target-env vulkan1.2`; the in-tree
  `live linux vulkan portable device computes via wgsl spirv` test executes
  `Device.new(BackendKind.Vulkan)` + `compile_wgsl` + compute pipeline +
  dispatch + readback on x86_64 Ubuntu 24.04 lavapipe.
- **Remaining live-unverified Vulkan edges:** physical Vulkan GPU hardware was
  not run (live compute evidence is lavapipe on x86_64 Linux), non-coherent
  memory flush/invalidate paths were not forced on lavapipe, and GPU render
  graphics/texture/render-pass behavior remains the intentional compile-time
  milestone rather than an implementation.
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
- `blood lint crates/ae-gpu` — 0 findings (`blood lint crates/ae-pdf crates/ae-gpu crates/ae-sandbox` reports only 2 pre-existing `ae-sandbox` advice rows, none in `ae-gpu`)
- `blood test crates/ae-gpu` — 44 source test declarations: 43 macOS-runnable
  picked / 43 passed / 0 failed, with 1 `@target(os: "linux")` live Vulkan test
  skipped on macOS (on Linux the 24 `@target(os: "macos")` tests are skipped
  and the Linux live test runs, for 20 runnable; Linux runtime not re-run in
  T188)
- `blood test crates/ae-pdf crates/ae-gpu crates/ae-sandbox` —
  picked=75 passed=75 failed=0 skipped=0 refused=0 (includes cached results)
- **x86_64 Ubuntu 24.04 + Mesa lavapipe verification:** `blood test
  crates/ae-shader crates/ae-gpu crates/ae-paint crates/ae-raster` —
  picked=199 executed=199 passed=199 failed=0 skipped=31 refused=0; the
  `live linux vulkan portable device computes via wgsl spirv` test was
  re-run uncached and passed. `spirv-val --target-env vulkan1.2` returned 0
  for the WGSL compute/render samples, GLSL vertex/fragment samples, and
  `ae-raster` Tier A/Tier B shaders.
- `blood check` (workspace) — ok
- `clang -std=c11 -Wall -Wextra -Werror -c vulkan_bridge.c` (macOS stub path) — ok
- `zig cc -target x86_64-linux-gnu -std=c11 -Wall -Wextra -Werror -c vulkan_bridge.c` — ok
- `zig cc -target aarch64-linux-gnu -std=c11 -Wall -Wextra -Werror -c vulkan_bridge.c` — ok
- **Cross-target Blood builds (macOS arm64 host → Linux ELF):**
  plain `blood build cli --target x86_64-unknown-linux-gnu` compiles all
  Blood objects but fails at link because the host has no Linux glibc sysroot
  (`ld.lld: cannot open Scrt1.o/crti.o/... -lc`) and Blood emits clang flags
  that zig's driver must translate. With a `BLOOD_CC` wrapper named
  `x86_64-unknown-linux-gnu-clang` (and `aarch64-unknown-linux-gnu-clang`)
  that invokes `zig cc --target=x86_64-linux-gnu` (or
  `aarch64-linux-gnu`), maps `-march=x86-64-v3` to `-mcpu=x86_64_v3` (drops
  `-march` on aarch64), and filters `--`, `-Wl,--no-dependent-libraries`,
  `-Wl,--push-state`, `-Wl,--pop-state`, `-Wl,--icf=safe`, and
  `-Wl,-z,nopack-relative-relocs`:
  - `blood build cli --target x86_64-unknown-linux-gnu -o cli` — ok,
    ELF 64-bit x86-64 dynamic executable; runs under Docker qemu emulation and
    prints the headless CLI usage.
  - `blood build crates/ae-shell --target x86_64-unknown-linux-gnu -o shell` —
    ok, ELF x86-64; Blood itself preprocessed/compiled `metal_bridge.c` and
    `vulkan_bridge.c` for the Linux target and linked them.
  - `blood build cli --target aarch64-unknown-linux-gnu -o cli-arm` — ok,
    ELF ARM aarch64.
  - `blood build crates/ae-shell --target aarch64-unknown-linux-gnu -o shell-arm` —
    ok, ELF ARM aarch64 with both C bridges compiled for the target.
- **Live aarch64 Linux runtime (Docker Desktop arm64, LinuxKit 6.12.76,
  Debian trixie + `libvulkan1` + `mesa-vulkan-drivers` lavapipe):**
  the cross-built native Vulkan probe printed
  `native device ok` / `vulkan live compute ok result=42 milestone-errors-ok`
  (exit 0); the portable `Device.new(BackendKind.Vulkan)` probe printed
  `device ok` on the same live lavapipe loader/device.
- Verified limits: live Vulkan compute/milestone evidence is lavapipe only
  (aarch64 Docker probe and x86_64 Ubuntu 24.04 in-tree test); no physical
  Vulkan GPU hardware was run, non-coherent memory flush/invalidate paths were
  not forced on lavapipe, and GPU render graphics/texture/render-pass behavior
  remains the intentional compile-time milestone rather than an implementation.

## T177: 80d9660b shared-surface / swapchain delta

- Added `surface.blood` porting `crates/ae-gpu/src/surface.rs`:
  `MIN_SWAPCHAIN_BUFFERS`/`MAX_SWAPCHAIN_BUFFERS` (3..=4), `SharedSurfaceKind`,
  `ExportedSurfaceHandle` (`IoSurfaceId`/`DmaBufFd`/`D3d12Shared`) with `kind`,
  `SharedSurfaceDesc` (`render_target` usage bits, stride/overflow/size
  validation), `SwapchainConfig` (`new`/`validate`), and `FencePoint`.
  Ported Rust tests `swapchain_config_enforces_three_to_four_buffers_and_valid_dims`
  and `shared_surface_desc_rejects_short_stride_and_overflow`.
- Test comparison: Rust reference at `80d9660b` has 17 tests; Blood has 40
  test declarations (39 runnable on macOS with 1 `@target(os: "linux")` live
  Vulkan test skipped, including the 2 new surface tests and the existing
  Metal/Vulkan/native/software tests). `blood test crates/ae-gpu` passed;
  `blood lint crates/ae-gpu` 0 findings.
- Remaining gaps for this delta: the native macOS `IOSurface`/`MTLSharedEvent`
  shared-surface/timeline-fence API (`Device.create_shared_surface`,
  `import_shared_surface`, `create_timeline_fence`,
  `clear_shared_surface_and_signal`, `read_shared_surface`, `SharedSurface`,
  `TimelineFence`) is not yet wired through `metal_bridge.c`/`metal/ffi.blood`;
  only the portable descriptors, handle kinds, swapchain validation, and
  `FencePoint` are implemented. Linux dmabuf and Windows D3D12 remain typed
  `BackendUnavailable` as in Rust. (The macOS Metal wiring was completed in
  T188 below.)

## T188: native macOS shared-surface / timeline-fence bridge

- `metal_bridge.c` now implements the Rust `src/metal/surface.rs` operations
  on Apple platforms using the real `CoreFoundation`, `IOSurface`, and Metal
  APIs: `ae_gpu_metal_shared_surface_create` (builds the
  `IOSurfaceWidth`/`Height`/`BytesPerElement`/`PixelFormat`/`IsGlobal`
  `CFDictionary` exactly like Rust and wraps the surface with
  `MTLDevice newTextureWithDescriptor:iosurface:plane:`),
  `ae_gpu_metal_shared_surface_import` (`IOSurfaceLookup` + dimension check),
  `_release`, `_info` (ID, dimensions, hardware row stride),
  `_read` (`MTLTexture getBytes:bytesPerRow:fromRegion:mipmapLevel:`),
  `_write` (CPU `IOSurfaceLock` + `IOSurfaceGetBaseAddress` row copy +
  `IOSurfaceUnlock`), `_clear_signal` (optional
  `MTLCommandBuffer encodeWaitForEvent:value:`, clear render pass,
  `encodeSignalEvent:value:`, optional `waitUntilCompleted` + status check),
  plus `ae_gpu_metal_shared_event_create`/`_release`/`_signaled_value`/
  `_set_signaled_value` over `MTLSharedEvent`. Non-Apple builds compile the
  same symbol set as clean stubs. `package.blood` adds the 11 new symbols and
  links `CoreFoundation` and `IOSurface` on macOS.
- `metal/ffi.blood` declares the new safe `MetalFfi` operations and
  `metal/native.blood` exposes `MetalSharedSurface` / `MetalSharedEvent` with
  `MetalDevice.create_shared_surface`, `import_shared_surface`,
  `create_timeline_fence`, `clear_shared_surface_and_signal`,
  `MetalSharedSurface.id`/`width`/`height`/`bytes_per_row`/`format`/
  `read_pixels`/`write_pixels`/`release`, and
  `MetalSharedEvent.signaled_value`/`set_signaled_value`/`release`. Pre-bridge
  validation mirrors Rust (`SharedSurfaceDesc.validate`, width/height
  `i32::MAX`, `RGBA32Float` has no IOSurface fourcc, zero IOSurface ID);
  bridge return codes distinguish validation (`2` → `GpuError.Validation`)
  from lookup/driver failures (`1` → `GpuError.ResourceCreation`), clear
  status failures map to `GpuError.Command`, and off macOS every native
  entry point returns `GpuError.BackendUnavailable`.
- `surface.blood` exposes the portable `SharedSurface` / `TimelineFence`
  types and the Rust `Device` API (`create_shared_surface`,
  `import_shared_surface`, `create_timeline_fence`,
  `clear_shared_surface_and_signal`, `read_shared_surface`) plus
  `SharedSurface.export_handle`/`width`/`height`/`bytes_per_row`/`format`/
  `release` and `TimelineFence.signaled_value`/`set_signaled_value`/`release`.
  Non-macOS/Vulkan dmabuf/D3D12 handles return the same typed
  `BackendUnavailable` messages as Rust.
- **Live macOS tests (`surface_tests.blood`, 4 new tests):**
  - `live metal shared surface create import clear signal and cpu roundtrip`:
    creates a 16x16 `Bgra8Unorm` IOSurface-backed surface, asserts non-zero
    exported `IoSurfaceId`, imports it through `IOSurfaceLookup` with matching
    stride, creates an `MTLSharedEvent`, sets/reads `signaled_value` (1),
    clears the surface red on the GPU with `wait_value: Some(1)`,
    `signal_value: 2`, `wait_completed: true`, asserts fence became `2` and
    every pixel read through the imported view is BGRA `[0, 0, 255, 255]`,
    CPU-writes a `[11, 22, 33, 44]` pattern through the IOSurface mapping and
    reads the identical bytes back through the imported view, then clears
    green (`Some(5)`, signal `6`) and verifies every pixel is `[0, 255, 0, 255]`.
    Releases surface, imported view, fence, and device.
  - `live native metal shared surface and timeline fence api`: drives the
    native `MetalDevice` API directly for a 8x8 `Rgba8Unorm` surface, import,
    timeline fence signal/wait (`7` → `8`), GPU clear readback
    `[0, 255, 0, 255]`, CPU write/readback, and explicit release.
  - `live metal shared surface error paths stay typed`: short stride,
    `Rgba32Float`, zero dimensions, zero IOSurface ID, nonexistent lookup
    (`ResourceCreation`), import dimension mismatch (`Validation`), and
    D3D12/dmabuf handles (`BackendUnavailable`).
  - `shared surface iosurface validation mirrors rust before bridge`
    (host-independent): desc/format/width validation.
- **Verification:** `blood check crates/ae-gpu` ok; `blood test crates/ae-gpu`
  uncached (`BLOOD_NO_VERDICT_CACHE=1`) — listed=43 picked=43 executed=43
  passed=43 failed=0 skipped=1 (Linux-only Vulkan test); `blood lint
  crates/ae-gpu` 0 findings; `blood check` (workspace) ok; `clang -std=c11
  -Wall -Wextra -Werror -c metal_bridge.c` (Apple path) ok; `zig cc
  --target=x86_64-linux-gnu -std=c11 -Wall -Wextra -Werror -c metal_bridge.c`
  (stub path) ok.
- **Deliberate adaptations / remaining gaps:**
  - `SharedSurface.write_pixels` / `MetalSharedSurface.write_pixels` and
    `MetalFfi.shared_surface_write` are Blood-only additions (the Rust
    `ae-gpu` API has only GPU clear/readback); they exist to verify CPU-write
    and readback coherence on the shared IOSurface mapping, and are documented
    as such in `surface.blood`/`metal/native.blood`.
  - The live timeline-fence wait test uses an already-signaled wait value with
    `wait_completed: true` (exercising `encodeWaitForEvent:value:` +
    `waitUntilCompleted`); an unsignaled cross-process blocking wait and
    `wait_completed: false` asynchronous completion path are not
    stress-tested. Cross-process (separate OS process) IOSurface handoff is
    verified only as same-process `IOSurfaceLookup` import here; the Rust
    `ae-kernel` `ae-gpu-proc` harness is outside this crate.
  - Linux dmabuf and Windows D3D12 shared surfaces/timeline fences remain
    typed `BackendUnavailable`, matching Rust. The non-Apple C stub path was
    cross-compiled with `zig cc` but not run on a Linux host in T188.

## T220 upstream 80d9660b audit

The complete `47e5ce48..80d9660b` Rust delta for `crates/ae-gpu` is the
`SharedSurface`/`SharedSurfaceDesc`/`SwapchainConfig`/`FencePoint` portable
surface API plus the Metal `IOSurface`/`MTLSharedEvent` FFI bridge; both were
already ported and live-verified in T177/T188 above (40 test declarations, 39
runnable on macOS with 1 Linux-only live Vulkan test skipped). No additional
upstream `ae-gpu` code changes remained for T220; no `ae-gpu` files were
modified.

## T235: R20a GPU raster core (`crates/ae-gpu`)

- Added `raster_shaders.blood`: the 12 closed-list R20a WGSL raster shader
  sources from Rust `crates/ae-raster/src/gpu.rs` (`TIER_A_WGSL`,
  `STRIP_RENDER_WGSL`, `WGSL_SRGB_HELPERS`, the ten `CS_*_BODY` compute bodies,
  and `with_helpers`), exposed from `ae.gpu` so the GPU HAL can compile the AOT
  pipeline set without depending on `ae-raster`.
- Added `raster_core.blood`: the feasible R20a GPU raster core over the owned
  HAL:
  - `GpuTarget` retained framebuffer with `width`/`height`/`buffer` and explicit
    `release`, plus `surface_byte_len`, `premul_srgb_from_linear`,
    `premul_srgb_to_rgba8`, and `readback_target`/`readback_target_premul`.
  - `GpuRasterCore.new()`/`with_device(device)`: creates the 10 compute
    pipelines on every backend (Metal + Vulkan) and, on Metal, both render
    pipelines (`TIER_A_WGSL` quad and `STRIP_RENDER_WGSL` strip), for 12 AOT
    pipelines on Metal / 10 compute on Vulkan; includes pipeline/device
    accessors and full `release`.
  - Exact shader command encoders and live compute dispatch methods:
    `clear_buffer`, `dispatch_rects`, `dispatch_strips`,
    `dispatch_gradient_path`, `dispatch_glyph_run`, `dispatch_image`,
    `dispatch_layer_composite`, `dispatch_alpha_mask`,
    `dispatch_copy_region`, `dispatch_filter_inplace`, `run_gpu_blur`,
    `apply_backdrop_filters` (typed unsupported error for drop-shadow).
  - `GpuGlyphAtlas`: persistent coverage atlas with FNV-1a deduplication,
    little-endian byte packing into u32 words, growth, dirty tracking, and GPU
    storage-buffer upload; `GpuGlyphMask`/`GlyphPlacement` models.
  - Strip/quad render-pass command encoding and execution:
    `StripSpan`, `encode_strips`, `QuadInstanceData` solid/gradient encoders,
    `encode_quad_instances`, `encode_viewport_params`,
    `encode_strip_render_params`, `rasterize_strips_render_pass`, and
    `rasterize_quads_render_pass`.
  - `RasterRect`/`PixelBounds`/`RasterImage` geometry/image models,
    `RasterLayerFilter` + `encode_layer_filter`, `RasterGradientKind`/
    `RasterGradientSpace`/`RasterGradientStop`, `blur_box_radius`,
    `BlurOptions`.
- Added `raster_tests.blood` (10 tests): all 12 WGSL sources parse and compile
  to MSL + SPIR-V and validate through `ae.shader`; pure validation/encoding
  tests; and 5 `@target(os: "macos")` live Metal tests covering AOT pipeline
  creation (12 pipelines), clear/readback, rect + fractional clip + empty clip,
  instanced strip and quad render passes, gradient path, GPU glyph atlas run,
  image blit, layer filter composite + alpha mask, filter-inplace, three-pass
  box blur, GPU-to-GPU copy region, backdrop filter chain, and typed
  drop-shadow rejection.
- Test comparison: Rust reference at `80d9660b` has 17 tests in `crates/ae-gpu`
  (and 4 in `crates/ae-raster/src/gpu.rs`, 15 in `crates/ae-shader`). Blood
  `ae-gpu` now has 54 test declarations (53 runnable on macOS + 1 Linux-only
  live Vulkan test skipped; up from 44/43 before T235) and `ae-shader` remains
  19 tests. `blood test crates/ae-gpu crates/ae-shader --timeout 180` passes
  (72 picked, 0 failed, 1 skipped); `blood lint crates/ae-gpu crates/ae-shader`
  reports 0 findings; workspace `blood check` passes.
- Exact remaining gaps:
  - Full `DisplayScene` traversal (`rasterize_to_target(scene)`/`rasterize`)
    and path flattening still live in `ae-raster`; T235 was scoped to
    `ae-gpu`/`ae-shader` only, so Blood's `ae-raster.HybridRasterizer` remains
    the older Tier A/B path. The `ae-gpu` core now owns every R20a GPU pass
    primitive needed for a follow-up `ae-raster` wiring task.
  - `readback_target` returns RGBA8 bytes rather than `ae-raster.Image` (crate
    boundary); quantize/un-premultiply behavior matches `premul_srgb_to_rgba8`.
  - Live Metal parity is exercised per pass and with representative scenes
    (solid, fractional/edit clip, strip/quad render pass, gradient, glyph, image,
    layer filter, blur, backdrop), not the full upstream
    `live_metal_all_display_commands_match_cpu_within_one_lsb` display-list
    corpus, which requires the `ae-raster` scene model.
  - `raster_shaders.blood` duplicates the shader constants already present in
    `ae-raster/gpu_shaders.blood`; consolidation belongs to an `ae-raster`
    follow-up.
  - Linux Vulkan portability is preserved by construction (render pipelines
    are Metal-only and the ten compute pipelines use the existing Vulkan
    compute path), but T235 did not re-run a live Linux host; live evidence is
    macOS arm64 Metal plus prior T141 lavapipe compute evidence.
  - `DropShadow` backdrop filters remain typed unsupported, matching upstream.


## T238 GPU raster core integration deltas (`crates/ae-gpu`)

- Added `QuadInstanceData.solid_unsnapped` and
  `QuadInstanceData.gradient_unsnapped`: the existing `solid`/`gradient`
  constructors keep upstream pixel-snapped payloads (and their tests), while
  `ae-raster` now uses the unsnapped variants to match the Blood canonical CPU
  fractional-edge analytic coverage oracle.
- Removed the unused `dummy_buf` field from `GpuRasterCore` and the persistent
  `gpu_buffer` field from `GpuGlyphAtlas`; `dispatch_glyph_run` now uploads the
  packed atlas words into a transient storage-read buffer per glyph pass.
  This keeps `GpuRasterCore` and `HybridRasterizer` non-linear so existing
  callers that do not explicitly release them continue to type-check; glyph
  atlas CPU words/dedup/entries remain persistent.
- Test counts at T238: Rust `80d9660b` has 17 tests in `ae-gpu` (and 4 in
  `ae-raster/src/gpu.rs`, which T238's new ae-raster parity tests cover); Blood
  `ae-gpu` has 53 listed test declarations (52 runnable on macOS + 1 Linux-only
  live Vulkan test skipped), all passing; workspace `blood check` passes and
  `blood lint crates/ae-raster crates/ae-gpu` reports no findings in edited
  `ae-gpu` files.
- Remaining gap (closed in T255 below): the persistent GPU glyph atlas storage
  buffer is cached across runs again behind an explicit `std.hot` handle, so
  `GpuRasterCore`/`HybridRasterizer` stay non-linear while repeated glyph passes
  reuse the uploaded atlas until new coverage is interned.

## T255: persistent GPU glyph-atlas cache and bounded-dispatch tests

- `GpuGlyphAtlas` now caches its storage-read GPU buffer across glyph passes
  again. To preserve the non-linear `GpuGlyphAtlas` / `GpuRasterCore` /
  `HybridRasterizer` API contract from T238, the linear `Buffer` lives behind an
  explicit `std.hot` box handle (`gpu_buffer_handle: Option<u64>`) instead of a
  direct struct field. `GpuGlyphAtlas.sync_buffer` allocates and uploads the
  packed backing words only when the atlas is dirty or has no cache, releases
  the previous cached buffer when replacing it, and records the new handle.
  `GpuRasterCore.dispatch_glyph_run` takes the cached buffer out of the hot
  handle for the compute binding and restores it before returning (including on
  execute errors), releasing it and dirtying the atlas if restoration ever
  fails. `GpuGlyphAtlas.release` consumes the handle and releases the buffer.
  Callers that never call `release` still type-check (matching the surrounding
  non-linear API) and leak the cached handle/buffer at process exit; long-lived
  embedders should release the owning `HybridRasterizer`/`GpuRasterCore`.
- Added `GpuGlyphAtlas.has_gpu_buffer` so tests can observe cache presence.
- Added `live metal r20a bounded subregion dispatch writes local target
  coordinates`: a 4x4 target representing scene region `(10,20)..(14,24)`
  receives a rect at scene `(11,21)..(13,23)` through `dispatch_rects` and
  verifies local-coordinate placement `(1,1)`/`(2,2)` with transparent edges.
- Added `live metal r20a glyph atlas caches gpu buffer across passes`: runs
  three glyph passes through one `GpuRasterCore`; the first uploads the cached
  buffer, the second reuses it cleanly (same mask), and the third interns a new
  mask (dirty), re-uploads a buffer containing both masks, and verifies both
  glyphs render.
- Test counts after T255: Blood `ae-gpu` has 56 test declarations (55 runnable
  on macOS plus the 1 `@target(os: "linux")` live Vulkan test skipped). Combined
  `blood test crates/ae-gpu crates/ae-raster --timeout 180` with
  `BLOOD_NO_VERDICT_CACHE=1` reports `picked=146 executed=146 passed=146
  failed=0 skipped=1 refused=0`; `blood check` (workspace) passes; `blood lint
  crates/ae-gpu crates/ae-raster` has no findings in edited files.
- Remaining gaps unchanged: Linux Vulkan scene/target execution was not re-run
  in T255 (macOS arm64 Metal live tests are the live evidence; a cross-target
  `x86_64-unknown-linux-gnu` `ae-shell` build with the zig `BLOOD_CC` wrapper
  succeeded, confirming Linux lowering/linking of the modified sources); native
  Vulkan graphics/texture/render-pass behavior remains the intentional
  compile-time milestone; `TextLines`/multi-stop `FillGradient` remain absent
  from `ae-raster`'s scene model; software core remains an explicit helper.
