# ae-webgpu Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-webgpu`
(namespace `ae.webgpu`). It matches the Rust reference at commit `80d9660b`.

## Implemented

- W3C WebGPU limit table (`Limits`): all 30 default limits from §3.6.2,
  `Limits.validate` (default floor, buffer-binding size vs `maxBufferSize`,
  power-of-two offset alignments), `check_supported_by`,
  `with_defaults`.
- `Features` bitset (16 feature bits), `union`/`contains`/`bits`/
  `check_supported_by`.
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

## Test comparison

- Rust reference at `80d9660b`: 8 tests.
- Blood: 12 test declarations — all 8 Rust-equivalent behaviors (shader
  entry rejection, workgroup-size limits, dispatch, limits defaults/validate,
  adapter request, error scopes/loss, buffer/copy validation, compute/texture
  validation) plus the retained input-range test and the legacy
  `webgpu_tests.blood` duplicates.
- `blood test crates/ae-webgpu` — passed; `blood lint crates/ae-webgpu` — 0
  findings.

## Remaining gaps

- **Not a complete W3C WebGPU implementation:** no `GPUBuffer`/`GPUTexture`/
  `GPUSampler` allocation, no bind groups or pipeline layouts, no render
  passes or command encoder, no shader module caching, no adapter enumeration
  or feature-specific behavior beyond bitset checks, and no hardware video
  overlay/MotionMark/WPT claims.
- **Compute execution:** `dispatch_increment` remains a single fixed compute
  shader over the `ae-gpu` Metal HAL; other backends validate only.
- **No WebGPU shader semantic validation beyond `ae-shader`'s WGSL parser and
  validator** (e.g. no storage-buffer runtime-size layout checks).
