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
  mapping). Added the pure in-memory ring model matching Rust `Ring`:
  `ShmRing.create`/`create_readonly`, `write_header`/`read_header`,
  `check_magic`/`check_writable`, `publish` (bounded damage-row copy and
  header publication), `slot_copy`/`slot_byte`, `lend`/`LentRing.release_pages`,
  and `decode_document_slot` for `LoadDocumentShm` URL+HTML payload splitting
  and UTF-8 validation. Added `ShmDescriptorTable` one-shot
  lend/adopt/release state with grant tokens, access modes, capacity checks,
  and fail-closed replay/mismatch handling.
- `handles.blood`: `SurfaceHandleKind`, `SurfaceHandleMeta` 24-byte
  little-endian encode/decode and padding/domain validation,
  `validate_surface_handle_meta`, `TimelinePoint`, and metadata constructors
  for IO surface, dmabuf, shared-memory surface, and D3D12 handles.
- 28 tests: the 10 original framed/long/raw tests, 8 added deadline, partial
  frame, try_recv, split-writer, v6 handshake, bulk-payload and long-deadline
  tests, 3 shm/handles metadata tests, and 7 ring-model/descriptor/lent/
  document-slot tests (including the ported Rust `publishes_only_the_damaged_rows`,
  `rejects_a_damage_rect_outside_the_frame`, `read_header_rejects_corrupted_fields`
  and readonly-slot-mutation behaviours).

## Verification

`blood check crates/ae-ipc`, `blood test crates/ae-ipc` (21/21),
`blood lint crates/ae-ipc` (0 errors/warnings), workspace `blood check`.

## Remaining gaps

- No POSIX shared-memory mapping (`mmap`/`memfd_create`/seals/macOS `shm_open`):
  `shm.blood` ports the header contract and a pure in-memory ring model with
  identical validation; real OS mapping remains unported because `ae-ipc`
  cannot add FFI grants without propagating `allow_ffi` into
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

## T252 SHM object policy model delta

- `shm.blood`: added `ShmSeal` (`Seal`/`Shrink`/`Grow`/`Write`) and
  `ShmObject` modelling named `0600` POSIX/`memfd_create` shared-memory policy:
  name generation from a seed, `slot_bytes`, seal add/query with duplicate and
  `F_SEAL_SEAL` rejection, grow/shrink-seal enforcement on `resize`, write-seal
  denial of `publish`/writable mappings, immediate `unlink`, and readonly
  snapshot rings. Real OS mapping and descriptor passing remain unported
  because `ae-ipc` has no Tier 1 FFI grant.
- Test count: Rust `ae-ipc` at `80d9660b` = **20** test attributes; Blood
  `ae-ipc` = **29** active tests (28 prior + 1 `ShmObject` seal/resize/unlink
  lifecycle test). Verification: `blood test crates/ae-ipc` 29/29,
  `blood lint crates/ae-ipc` 0 warnings (existing advice only).

## T259 loopback channel pair for background workers

- `lib.blood`: added `channel_pair_net_fds` and `channel_pair_net` creating a
  connected socket pair over loopback TCP using only the shareable
  `std.sys.Net` service. This lets async kernel spare workers spawn in-process
  renderer workers where `std.sys.Unix` cannot cross a thread boundary, and
  lets sandboxed child spawning use the same FDs without leaking Unix service
  authority into shareable layers. Protocol framing, deadline reads, and all
  existing Unix-pair APIs are unchanged.
- Test count unchanged: Blood `ae-ipc` = **29** active tests vs Rust **20**.

## T262 real POSIX shared memory, SCM_RIGHTS, and OS process primitives

- Added `posix_bridge.c` + `posix_shm.blood` with the shareable `PosixIpcFfi`
  C ABI boundary (all `mmap`/`shm_open`/`memfd_create`/`fcntl`/`sendmsg`/
  `recvmsg`/`fork`/`kill`/`waitpid` unsafe stays in C, bounded by a fixed
  128-handle table and size checks):
  - `OsShmObject.create`/`create_memfd`/`open`/`adopt_fd`, `raw_fd`, `write`,
    `read`, `resize`, `add_seal`/`has_seal`/`seals`, `unlink`, `close` exercise
    real named POSIX shm (`0600`) and Linux `memfd_create` with `F_ADD_SEALS`;
    macOS uses `shm_open`+`mmap` with table-enforced seals and
    `mprotect(PROT_READ)` for write seals.
  - `os_socket_pair`, `os_send_fd`/`os_recv_fd`, `os_send_frame`/`os_recv_frame`
    move real descriptors over AF_UNIX `SCM_RIGHTS` and validate/close extra
    descriptors; `KernelChannel.send_v6_with_fd`/`send_raw_with_fd` and
    `RendererChannel.recv_v6_with_fd`/`recv_raw_with_fd` transport framed
    messages with attached descriptors.
  - `PosixIpcFfi` real process supervision: `fork_process`, `exit_process`,
    `spawn_process` (argv/env NUL blobs + optional inherited fd 3),
    `kill_process`, `wait_process`, status decoding and `process_alive`.
- `ShmRing.buffer_copy` exposes the validated header+slot layout for
  descriptor-backed publishing while the existing pure `ShmObject`/`ShmRing`
  models remain the deterministic fallback on non-POSIX hosts.
- Tests: Blood `ae-ipc` = **35** active tests (29 prior + 6 live POSIX tests
  for shm object/seals/resize/unlink, memfd fallback, SCM_RIGHTS, framed fd
  transport, SIGKILL/waitpid process supervision, and fork/exit) vs Rust
  `80d9660b` **20**. `blood test crates/ae-ipc` 35/35, `blood check` ok,
  `blood lint crates/ae-ipc` exit 0; C bridge compiles clean with
  `clang -std=c11 -Wall -Wextra -Werror` and `zig cc` x86_64 Linux.

Remaining ae-ipc gaps after T262:
- On macOS POSIX shm `ftruncate` cannot change an existing object size
  (`EINVAL`); resize is enforced within the already-mapped page range and
  growth beyond it fails closed. Cross-process logical size is still carried
  by protocol metadata (e.g. `LoadDocumentShm`/`AttachRing` byte counts).
- `ShmRing`/`ShmObject` pure models remain the default for non-descriptor
  callers; no `SharedSurfaceHandle`/`GpuFenceHandle` OS descriptor ownership,
  bulk payload sealing, or `SO_RCVTIMEO`/`SO_SNDTIMEO` socket options.

## T277 sealed bulk payloads, socket timeouts, and descriptor-owning handles

- `posix_bridge.c`/`posix_shm.blood`: added `ae_ipc_fd_set_timeouts` applying
  real `SO_RCVTIMEO`/`SO_SNDTIMEO` through `setsockopt`; `KernelChannel.set_deadline`
  and `RendererChannel.set_deadline` now call it (still validating zero/negative
  deadlines) after `fd_set_timeouts` on the live socket.
- Added `OsShmObject.create_readonly(name_seed, payload)` (Linux anonymous
  `memfd` with `Shrink`/`Grow`/`Write`/`Seal`; macOS `shm_open`+unlink+seal),
  `seal_bulk_command(payload)` returning a `BulkCommand` announcement plus the
  sealed object, and `open_bulk_command(fd, bytes)` adopting a received
  descriptor, checking the announced length, closing the mapping, and decoding
  one ordinary (non-nested) kernel command.
- `handles.blood`: added descriptor-owning `SharedSurfaceHandle`
  (`IoSurfaceId`/`DmaBuf`/`ShmSurface`/`D3d12Shared` metadata, raw fd, close) and
  `GpuFenceHandle` (`SharedEvent`/`SyncFile`/`ShmTimeline`/`D3d12Fence`) models
  whose fd variants own a real received/created descriptor and close it through
  the POSIX bridge; invalid metadata closes a supplied fd fail-closed.
- Tests: Blood `ae-ipc` = **37** active tests (35 prior + sealed bulk/SCM_RIGHTS
  test + surface/fence descriptor ownership test) vs Rust `80d9660b` **20**.
  `blood test crates/ae-ipc` 37/37, `blood check` ok, `blood lint crates/ae-ipc`
  no warnings/errors (existing advice only); `posix_bridge.c` compiles clean with
  `clang -std=c11 -Wall -Wextra -Werror`.

Remaining ae-ipc gaps after T277:
- macOS POSIX shm still cannot grow past its initial mapping on resize.
- `SharedSurfaceHandle`/`GpuFenceHandle` expose owned raw descriptors and close,
  but there is no dedicated send/receive helper pairing them with their metadata
  frame in one call (callers combine metadata codec with `send_raw_with_fd`).
## Track A Port 3/7: pure-Blood POSIX IPC (zero C)

- Deleted `crates/ae-ipc/posix_bridge.c` (1,300 lines) and removed all
  `ae_ipc_*` symbols and `c_sources` from `crates/ae-ipc/package.blood`.
- Replaced `PosixIpcFfi` with `pub shareable service PosixIpcFfi default
  PosixIpcFfi.Live` backed by `PosixLibc` (`crates/ae-ipc/posix_libc.blood`),
  calling libc directly with explicit macOS and Linux constants and struct
  layouts (`msghdr`, `cmsghdr`, `iovec`, `timeval`, `stat.st_size`, errno,
  `F_DUPFD_CLOEXEC`, `SO_RCVTIMEO`/`SO_SNDTIMEO`, `MSG_CTRUNC`, `MEMFD`).
- Shared-memory handles use thread-safe `std.hot.try_box_new_shared<ShmSlot>`
  opaque `u64` tokens (`Result<u64, i32>` on `shm_create`/`shm_open`/
  `shm_adopt`) with zero C globals and zero fixed 128-slot cap.
- `spawn_process` now uses `posix_spawn` directly (no `fork`).
  `fork_process()` stays on direct libc `fork` temporarily until its 3
  cross-crate callers (`ae-kernel/storage_proc.blood`,
  `ae-embed/storage_process.blood`, `ae-sandbox/sandbox_tests.blood`) migrate
  to re-exec helpers.
- `PosixIpcFfi.Live` requires `std.Unsafe` at `provide` roots (`ae-ipc`,
  `ae-embed`, `ae-kernel`, `ae-renderer`, `ae-sandbox`); all intermediate
  `needs { PosixIpcFfi }` signatures stay unchanged.
- Tests: Blood `ae-ipc` = **38** active tests (37 prior + `posix_spawn` custom
  env & fd 3 inheritance test).

- Socket timeout setters are exercised for validation/application; blocking
  `std.sys.Net` channel reads still rely primarily on per-call `*_within`.
