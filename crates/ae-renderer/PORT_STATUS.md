# ae-renderer Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-renderer` (namespace
`ae.renderer`).

## Ported behavior and hardening

- Applies the `Renderer` OS sandbox before adopting the inherited IPC channel
  and serving the handshake/site-lock/ping/shutdown loop. macOS fails closed
  before reading any IPC message when the sandbox forbidden-read check is not
  denied (`sandbox_gate_failure`).
- Supports both wire handshakes:
  - Legacy v1 `InitRenderer` -> `RendererReady` (preserved for the original
    tests and older peers), and
  - v6 `Hello { min, max }` -> `negotiate_version` -> `HelloAck` (or `Reject`)
    -> `InitRenderer` at the accepted version -> `RendererReady`, using the
    generated `legacy_v5` codecs. Mismatched init versions and duplicate
    Hello fail closed.
- Serves v6 lifecycle commands `AssignSite` (site-lock/duplicate rejection),
  `Ping`, `Cancel` (immediate `Cancelled { task, request: 0 }`
  acknowledgement), and `Shutdown` -> `ShuttingDown`, using a split
  `RendererWriter` for replies while the channel reads.
- `send_answer` encodes a `LegacyRenderer` message, substitutes
  `Error { code: PayloadTooLarge }` for oversized encodings that answer a
  request, and streams answers above `MAX_INLINE_ANSWER_BYTES` as
  `BulkBegin` + `MAX_CHUNK_BYTES` `BulkChunk` frames.
- `queue.blood` ports the bounded per-view command queue semantics:
  `MAX_PENDING_COMMANDS` cap per view with requested drop markers, `DestroyView`
  always accepted, cancel replacing a queued task with `Cancelled`, and active
  task cancel latching (4 tests). The queue is internal pending threaded reader
  wiring.
- 13 tests (error display, sandbox gate, legacy handshake/duplicate/version
  tests, plus v6 handshake, v6 reject, v6 init mismatch, bulk answer streaming,
  and 4 queue/cancel tests).

## Verification

`blood check crates/ae-renderer`, `blood test crates/ae-renderer` (13/13),
`blood lint crates/ae-renderer` (0 errors/warnings), workspace `blood check`.

## Remaining gaps

- The Rust renderer's page pipeline (`src/page.rs`: load/script/layout/paint/
  raster frames, view registry, mutation epochs, frame rings) and
  `ae-page`/embed v2 integration are not ported; Blood's renderer is a
  lifecycle protocol shell. The kernel's `R03` frame tests therefore use the
  deterministic in-process `ae-page`/`ae-runtime` frame model in
  `ae-kernel/frame_render.blood` rather than page commands over the renderer
  binary.
- No `CreateView`/`DestroyView`/`LoadDocument`/`LoadDocumentShm`/`Eval`/`Tick`/
  `Scroll`/`Resize`/input/DOM/A11y/IME/ring/font/bulk-command handling; v6
  page commands fail closed as `unsupported v6 command`.
- No dedicated IPC reader thread, Condvar command queue wakeup, or JS VM
  `AtomicBool` interrupt flag wiring; `CommandQueue` is not yet on the live
  reader path and `Cancel` acknowledges immediately with `request: 0` because
  no page script can be executing.
- No SHM `DocumentSlot`/frame-ring mapping or descriptor adoption; no
  `PayloadTooLarge` streaming path tested against a live kernel handle.
- No browser database/font broker descriptors passed with `AssignSite`.
