# ae-webgpu Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-webgpu`
(namespace `ae.webgpu`). It matches the Rust reference at commit `80d9660b`
and adds the deterministic CPU WebGPU resource/pipeline/command surface
described below.

## Implemented

### Rust-reference surface (preserved)

- W3C WebGPU limit table (`Limits`): all 30 default limits from §3.6.2,
  `Limits.validate` (default floor, buffer-binding size vs `maxBufferSize`,
  power-of-two offset alignments), `check_supported_by`,
  `with_defaults`.
- `Features` bitset (16 feature bits), `union`/`contains`/`bits`/
  `check_supported_by`, plus `Features.names`.
- `Adapter.new` validation and `Adapter.request_device` returning
  `DeviceState` with granted limits/features, device loss
  (`lose`/`is_lost`/`lost_reason`), nested error scopes
  (`push_error_scope`/`pop_error_scope` stack-order and filter checks) and
  `report_error` capturing into the topmost matching scope or recording
  uncaptured errors.
- Validators: `validate_buffer_descriptor` (usage bits and max buffer size),
  `validate_queue_write_buffer` (4-byte alignment/bounds),
  `validate_copy_buffer_to_buffer` (alignment/bounds/same-buffer overlap),
  `validate_compute_dispatch` (workgroup size, invocation and per-dimension
  limits), `validate_texture_extent` (1D/2D/3D extent and dimension limits).
- `validate_compute_entry` parses/validates WGSL through `ae-shader`, checks
  the named compute entry point and its `@workgroup_size` against limits;
  `validate_compute_wgsl` delegates with `cs_main` and default limits.
- `dispatch_increment`: validates the built-in increment shader and runs one
  compute dispatch when the safe `ae-gpu` Metal HAL is available, otherwise
  returns `ValidatedOnly` (preserved).
- `WebGpuError` extension variants/display text (`Limit`, `Validation`,
  `State`, `UnsupportedFeature`).

### Blood CPU WebGPU device (`resources.blood`, `pipelines.blood`, `commands.blood`)

- **Adapter/device enumeration:** `enumerate_adapters`, `request_adapter`,
  `AdapterInfo.create_device`, `Adapter.request_gpu_device`; the CPU adapter
  advertises default limits plus `float32-filterable`; `GpuDevice` queries
  limits/features/backend/submission counters/shader cache hits.
- **Buffers:** W3C `BufferUsage` bitset, `BufferDescriptor` validation
  (`maxBufferSize`, usage bits, `mappedAtCreation` requires `MAP_WRITE` and
  4-byte size), allocation, `destroy_buffer`, `map_async` (READ/WRITE usage,
  8-byte offset and 4-byte size alignment, bounds, single-mapping state),
  `get_mapped_range`, `write_mapped_range`, `unmap`, `queue_write_buffer`
  and lifecycle/usage checks.
- **Textures/views:** `TextureDescriptor` format table with bytes-per-pixel
  and capability queries, usage bitset, feature gates
  (`depth32float-stencil8`, `bgra8unorm-storage`, float32 filtering),
  create/destroy, `TextureViewDescriptor` validation (`create_texture_view`,
  layer/format checks), `queue_write_texture` and `queue_write_texture_at`
  (data layout, origin, extent, bounds), `read_texture`,
  `read_texture_view`.
- **Sampling:** `SamplerDescriptor` validation (lod clamps, anisotropy,
  compare), nearest and bilinear sampling with clamp/repeat/mirror address
  modes, format decoding for unorm/snorm/uint/sint/float16/float32/depth/
  sRGB/BGRA, and `sample_texture_compare`.
- **Shader modules:** creation parses/validates WGSL through `ae-shader`,
  lowers to MSL via `compile_wgsl_to_msl`, caches identical source modules,
  and exposes validated entry points and compiled MSL.
- **Bind groups/pipeline layouts:** `BindGroupLayoutDescriptor` visibility/
  uniqueness/limit checks, `BindGroupDescriptor` resource type/usage/
  alignment/size/format/sampler validation, `PipelineLayoutDescriptor`
  creation and `maxBindGroups` limit.
- **Pipelines:** render pipeline validation (vertex/fragment stages in the
  same module, vertex layout stride/attributes/locations/32-bit formats,
  triangle list/strip topologies, renderable color format, write mask,
  source-over or no blend) and compute pipeline validation (entry point
  stage/workgroup size against device limits).
- **Commands/queue:** `GpuCommandEncoder` with
  `copy_buffer_to_buffer`, `copy_buffer_to_texture`, `copy_texture_to_buffer`
  (alignment/bounds/usage/overlap checks), `begin_render_pass`/
  `end_render_pass` (clear/load/store, one color attachment),
  `set_render_pipeline`, `set_bind_group`, `set_vertex_buffer`,
  `set_index_buffer`, `draw`, `draw_indexed`, `begin_compute_pass`/
  `end_compute_pass`, `set_compute_pipeline`, `dispatch_workgroups`,
  `finish`; `queue_submit` executes recorded copies, CPU rasterized draws
  (vertex/index buffers, clear/load/store, source-over blend option), and
  CPU compute dispatches (writes back storage bindings);
  `on_submitted_work_done`.
- **CPU execution dependency:** added `crates/ae-gpu/software_bridge.blood`
  exposing `software_execute_compute` and `software_execute_render` over the
  existing private `ae-gpu` software WGSL evaluator/rasterizer, with small
  internal parameter adjustments (explicit index list, first instance,
  blend toggle, reserved packed-vertex slot). Portable `ae-gpu` `Device`
  behavior and native Metal/Vulkan HAL paths are unchanged.

## Test comparison

- Rust reference at `80d9660b`: 8 tests.
- Blood: 20 test declarations — all 8 Rust-equivalent behaviors (shader
  entry rejection, workgroup-size limits, dispatch, limits defaults/validate,
  adapter request, error scopes/loss, buffer/copy validation, compute/texture
  validation), the retained input-range test and the legacy
  `webgpu_tests.blood` duplicates, plus 8 new tests covering adapter/device
  enumeration, buffer map/lifecycle, texture sampling/write/copy, depth
  compare/feature gating, shader module caching, compute dispatch through
  software execution, indexed/non-indexed render draws with load/clear, and
  bind group validation.
- `blood test crates/ae-webgpu --timeout 180` — 20 passed.
- `blood lint crates/ae-webgpu` — 0 findings.
- `ae-gpu` after the software bridge: 55 passed, 1 linux-target test skipped;
  `blood lint crates/ae-gpu` — 0 findings.

## Remaining gaps

- **Not a complete W3C WebGPU implementation:** no WebIDL/JS bindings, no
  GPU device queue asynchrony/device-loss API on `GpuDevice`, no WPT,
  `MotionMark`, or hardware video overlay claims.
- **Backends:** the new resource/pipeline/command surface executes on the
  deterministic CPU backend only; `dispatch_increment` still uses the single
  fixed Metal HAL shader and returns `ValidatedOnly` elsewhere.
- **Texture/render restrictions:** CPU textures are single-mip,
  single-sample, uncompressed; depth/stencil attachments and resolve targets
  are rejected; render passes execute one color attachment; depth/stencil
  tests, viewport/scissor, MSAA, non-triangle topologies, per-instance vertex
  step mode, non-32-bit vertex formats, and custom blend factors are not
  executed (explicit validation errors where rejected).
- **Shader execution restrictions:** the CPU software evaluator executes
  storage-buffer reads/writes and vertex/fragment location/builtin logic;
  shader-side uniform-buffer indexing and opaque texture/sampler globals are
  validated/bound but not evaluated by the software WGSL interpreter
  (`sample_texture` provides host sampling). Storage-texture writes, dynamic
  offsets, indirect dispatch, timestamp queries and GPU timing are not
  implemented.
- **Shader semantic validation** beyond `ae-shader`'s WGSL parser/validator
  (e.g. storage-buffer runtime-size layout checks) remains absent.
