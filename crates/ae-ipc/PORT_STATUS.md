# ae-ipc Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-ipc` (namespace
`ae.ipc`), matching the framed Unix-socket channel API used by the Blood
kernel/renderer and adapting the SEC-04 transport hardening that fits the
current v1 `ae-ipc-schema`.

## Ported behavior

- Framed length-prefixed Unix socket channels (`KernelChannel`,
  `RendererChannel`), inherited descriptor adoption/validation
  (`AE_IPC_FD` / fd 3), typed schema encode/decode, and bounded frame header
  checks (`MAX_MESSAGE_BYTES`).
- Raw frame APIs (`send_raw`/`recv_raw`) on both endpoints.
- Chunked long-message transport (`send_long`/`recv_long`) with caller limit
  enforcement, u32 wire-length check, first-frame total-length header, chunk
  bounds, empty/oversized continuation rejection, and `FrameTooLarge`
  classification, ported from the Rust SEC-04 bounded long-message path.
- 10 tests: the 6 original tests plus threaded long-message round trip/bounds,
  raw frame round trip/bounds, advertised length above limit, and inconsistent
  continuation frame rejection.

## Verification

`blood check crates/ae-ipc`, `blood test crates/ae-ipc` (10/10),
`blood lint crates/ae-ipc` (0 findings), workspace `blood check`.

## Remaining gaps

- Newer `ae-ipc-schema` versions (v5/v6 control commands, error codes, SHM and
  handle fields) are not ported here; `ae-ipc-schema` remains at protocol v1.
- No POSIX shared-memory ring/transport (`shm.rs`) or SCM_RIGHTS descriptor
  passing (`handles.rs`) yet; `send_with_fd`, `recv_raw_with_fd`,
  `take_fd`, and bulk-command sealing/open are absent.
- No retained partial-frame buffer with deadlines/timeouts, `try_recv`, or
  `recv_within`: Blood's Net service does not yet expose socket read/write
  timeouts on the channel path; existing `recv` still returns the original
  `UnexpectedEof` I/O error on peer close.
- No split `RendererWriter` or non-destructive cancellation pump / pending
  command queue.
- No kernel-end descriptor-dropping policy because descriptors are not passed.
