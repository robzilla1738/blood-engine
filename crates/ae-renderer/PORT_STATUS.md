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
- `page.blood`: v6 page command routing. Each view owns a real
  `ae-runtime.WindowProxy` realm and paints through `ae-page`
  (`render_live_document_view` with captured CSSOM/adopted stylesheets).
  Routed commands:
  - `CreateView` (requires `AssignSite`, creates the blank realm),
  - `LoadDocument` (real script execution + first frame as
    `DocLoaded` + `FrameHeader`/`FrameChunk` or ring `FrameReady`),
  - `Eval` (real realm evaluation, DOM-snapshot mutation detection, repaint),
  - `Tick` (due timers + animation frames, mutation-gated repaint, clock-only
    advance),
  - `Scroll` and `Resize` (real re-layout/repaint),
  - `VisibleText`, `HitTest` (runtime `elementFromPoint` + DOM-handle mapping),
    `Focusables` (sequential focus order/handles), `Accessibility` (semantic
    roles/levels/names/rects),
  - `Pointer`, `Key`, `Ime` (real DOM event dispatch + mutation-gated repaint),
  - `Dom` `ReadText`, `State`, `TakeNavigation` (other Dom ops fail closed
    typed as `UnexpectedMessage`),
  - `DestroyView` (ring retained when `keep_ring`, dropped when closing),
    `AttachRing` (typed `RingFailed` when the SHM descriptor is absent),
    `FrameRelease` (no-op socket-ordered), `BulkCommand` (typed
    `UnexpectedMessage`), `LoadDocumentShm`/`AttachFonts` (typed
    `UnexpectedMessage` missing SHM descriptor), and any remaining command
    fails closed typed.
  - Pure in-memory frame ring publication via `ae.ipc.ShmRing` with bounded
    damage bands/union fallback; frame damage test ported.
- 20 tests (error display, sandbox gate, legacy handshake/duplicate/version
  tests, v6 handshake/reject/init mismatch, bulk answer streaming, 4
  queue/cancel tests, plus real page load/eval/tick/scroll/resize/destroy,
  ring publication/keep-ring, visible text/hit test/focusables/accessibility,
  pointer/key/IME/Dom state, descriptor/unsupported failure typing, damage
  bounding, and a socket-driven v6 page command flow).

## Verification

`blood check crates/ae-renderer`, `blood test crates/ae-renderer` (13/13),
`blood lint crates/ae-renderer` (0 errors/warnings), workspace `blood check`.

## Remaining gaps

- No POSIX shared-memory mapping or `SCM_RIGHTS` descriptor transport in
  Blood 0.0.26: `LoadDocumentShm`, `AttachFonts`, and `AttachRing` over the
  socket fail closed with typed errors (`missing SHM descriptor` /
  `no descriptor`), and brokered database descriptors passed with
  `AssignSite`, plus the browser database/font broker, remain unported. The
  pure ring/descriptor/document-slot validation lives in
  `ae-ipc/shm.blood`; real `ae-ipc` POSIX `Ring` mapping is still missing.
- `Eval` mutation detection uses document HTML snapshot inequality (0/1
  mutation epoch), not the upstream per-mutation counter; `Tick` timer/animation
  errors are not surfaced as script-error counts.
- `Dom` supports `ReadText`, `State`, and `TakeNavigation`; `Focus`, `Geometry`,
  `Selection`, `FindText`, `Activate`, `ControlWrite`, and `Editable` fail
  closed typed. `Focusables` does not yet implement disabled
  fieldset/optgroup/option filtering or shadow-boundary ordering. Screenshot
  / DOM accessibility layout matches the runtime's `getBoundingClientRect`
  rather than a dedicated a11y tree.
- Font bundles are validated/materialized by the kernel `frame_render` model,
  but the renderer does not inject brokered `AEFB` faces into its own live
  window until a descriptor/payload transport exists.
- No dedicated IPC reader thread, Condvar command queue wakeup, or JS VM
  `AtomicBool` interrupt flag wiring; `CommandQueue` is still not on the live
  reader path and `Cancel` acknowledges immediately with `request: 0`.
- `Pointer` hover state and wheel scrolling beyond event dispatch are not
  modelled; `Ime` preedit/cancel do not maintain composition state and
  `CompositionEvent` is unavailable in the current runtime (uses `Event`).
- No live `PayloadTooLarge` streaming path tested against a kernel handle.
