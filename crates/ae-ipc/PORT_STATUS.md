# ae-ipc Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-ipc` (namespace
`ae.ipc`), matching the framed Unix-socket channel API used by the Blood
kernel/renderer and adapting the SEC-04 transport hardening and the
`80d9660b` v6 deadline/split/bulk-header surfaces that fit Blood's service
model.

## Ported behavior

- Framed length-prefixed Unix socket channels (`KernelChannel`,
  `RendererChannel`), inherited descriptor adoption/validation
  (`AE_IPC_FD` / fd 3), typed schema encode/decode, and bounded frame header
  checks (`MAX_MESSAGE_BYTES`).
- Retained partial-frame buffer with non-blocking deadline reads:
  `recv_within`, `recv_raw_within`, `recv_long_within`, `try_recv`,
  `try_recv_v6`, `IpcError.Timeout`, and `IpcError.Closed`. Deadline reads use
  `set_nonblocking`/`recv_upto` plus `Clock.sleep` polling and restore blocking
  mode before returning, so a partial frame survives a timeout and resumes.
- Blocking frame/long-message APIs keep their original `needs { std.sys.Net }`
  service shape; deadline methods declare `std.sys.Clock`. Raw frame APIs
  (`send_raw`/`recv_raw`) and chunked long messages (`send_long`/`recv_long`,
  now with `recv_long_within`) enforce caller limits and reject inconsistent
  continuations.
- v6 generated protocol accessors: `send_v6`/`recv_v6`/`recv_v6_within` on
  both endpoints using `ae.ipc.schema.generated.legacy_v5` `LegacyKernel` /
  `LegacyRenderer` codecs (complete v6 message set), and
  `decode_bulk_command_payload` for an encoded `BulkCommand` payload (rejects
  nested `BulkCommand`).
- `RendererWriter` split write handle over the same socket (non-owning raw
  descriptor valid while the producing `RendererChannel` stays open).
- `shm.blood`: pure ring header contract (`SHM_MAGIC`, `SHM_VERSION`,
  `SHM_HEADER_BYTES`, `SHM_MAX_DAMAGE`, `Rect`, `FrameMeta`,
  `encode_shm_header`, `decode_shm_header` with full geometry/damage
  validation, and `publish_damage` damage-row copy/validation without a live
  mapping).
- `handles.blood`: `SurfaceHandleKind`, `SurfaceHandleMeta` 24-byte
  little-endian encode/decode and padding/domain validation,
  `validate_surface_handle_meta`, `TimelinePoint`, and metadata constructors
  for IO surface, dmabuf, shared-memory surface, and D3D12 handles.
- 21 tests: the 10 original framed/long/raw tests, 8 added deadline, partial
  frame, try_recv, split-writer, v6 handshake, bulk-payload and long-deadline
  tests, plus 3 shm/handles metadata tests.

## Verification

`blood check crates/ae-ipc`, `blood test crates/ae-ipc` (21/21),
`blood lint crates/ae-ipc` (0 errors/warnings), workspace `blood check`.

## Remaining gaps

- No POSIX shared-memory mapping (`Ring`/`Lent`/`mmap`/`memfd_create`/seals):
  `shm.blood` ports the wire header contract and damage-copy validation only;
  the real ring mapping and descriptor transport remain unported because
  `ae-ipc` cannot add FFI grants without propagating `allow_ffi` into
  `ae-sandbox`/`ae-testing`.
- No `SCM_RIGHTS` descriptor passing (`send_with_fd`, `send_raw_with_fd`,
  `recv_raw_with_fd`, `take_fd`, `seal_bulk_command`, `open_bulk_command`);
  `SharedSurfaceHandle`/`GpuFenceHandle` own OS descriptors in Rust, while
  this port exposes validated metadata and fd-presence checks only.
- `set_deadline` validates zero/negative deadlines only: Blood's
  `std.sys.Net` has no socket `SO_RCVTIMEO`/`SO_SNDTIMEO` setter, so deadlines
  are supplied per call to the `*_within` methods instead of persisting on the
  socket.
- `RendererWriter` does not duplicate the descriptor (`std.sys.Net` has no
  `dup`); it is a non-owning raw handle and must not outlive its channel.
- No fuzzing target wiring for `decode_bulk_command_payload` in this package.
