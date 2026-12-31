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

## T252 DOM, AEFB fonts, and interrupt latch deltas

- `page.blood` `Dom` ops now route through the real runtime DOM: `Focus`
  (`None`/`Handle`/`ElementId`/`SetVisible`), `Geometry`
  (`Handle`/`ElementId`/`FragmentTarget` via `getBoundingClientRect`),
  `Selection` (`Clear`/`SelectAllText`/`SelectTextById`/`SetRange`/`DragRange`/
  `SelectElementText`/`Extract`), `FindText` (Unicode-insensitive
  `Document.find_text` matches with handles/UTF-16 offsets), `Activate`
  (trusted click dispatch, link target, checkbox/radio toggle, form submission
  via `form_submission`/`implicit_submission`), `ControlWrite`
  (`set_control_value_from_user` plus optional attribute reflect), and
  `Editable` (`insert_text`/`delete_data` on editing hosts and control-value
  append/backspace for input/textarea). `ReadText` now distinguishes
  `Document`, `Selection`, and `FocusedValue`. The prior unsupported-`FindText`
  expectation was updated to the new match result.
- `page.blood` brokered `AEFB` font materialization: `RendererState.
  attach_font_bundle` validates the frozen `AEFB` wire format, writes
  referenced blobs into a private temp directory, builds `@font-face` CSS, and
  injects it into subsequent `LoadDocument` documents; malformed bundles fail
  closed without replacing installed fonts. `attach_font_bundle` is an
  in-process bundle entry point (socket `AttachFonts` still has no descriptor/
  payload transport and fails closed typed).
- `queue.blood`: `InterruptFlag` (`Atomic<u64>`) is raised on active-task
  cancellation and cleared by `begin_active`/`finish_active`; it is not yet
  wired to a JS VM `AtomicBool` eval loop.
- Test count: Rust `ae-renderer` at `80d9660b` = **11** test attributes; Blood
  `ae-renderer` = **23** active tests (20 prior + DOM focus/geometry/selection/
  activation/control/edit test + AEFB materialization test + interrupt flag
  test). Verification: `blood test crates/ae-renderer` 23/23; `blood lint
  crates/ae-renderer` has 0 warnings in edited files (existing advice only).

### Remaining gaps after T252

- No POSIX SHM mapping or `SCM_RIGHTS` descriptor transport: socket
  `LoadDocumentShm`, `AttachFonts`, and `AttachRing` still fail closed with
  typed missing-descriptor errors; brokered database descriptors passed with
  `AssignSite` and a live kernel `PeerLink` reader thread are not wired into
  `run_protocol_v6`. `Cancel` still acknowledges immediately with `request: 0`.
- No dedicated IPC reader thread/Condvar wakeup; `CommandQueue` remains off
  the live reader path, and the interrupt flag is not consumed by a VM eval
  loop.
- `Activate` fires a trusted click event and models checkbox/radio/link/form
  results, but runtime single-activation-target default actions (summary
  toggle, submit event dispatch, navigation drain) are partial; `TakeNavigation`
  still returns `None`. `Pointer` hover/wheel and `Ime` composition state gaps
  remain; `Eval` mutation detection remains 0/1 HTML snapshot inequality.
- `Focusables` disabled fieldset/optgroup/option filtering and shadow-boundary
  ordering remain absent; DOM accessibility uses runtime layout rects rather
  than a dedicated a11y tree.

## T259 pending navigation delta

- `page.blood`: installs a per-document `Location`/`History` shim
  (WHATWG HTML §7.2.4) before running page scripts, tracking
  `location.href`/`location = ...`, `assign`, `replace`, and `reload` in a
  pending queue while ignoring fragment-only and `pushState`/`replaceState`
  changes. `DomOp::TakeNavigation` drains the oldest queued navigation into
  `LegacyDomResult.Navigation(Some(LegacyPendingNavigation { url, replace,
  reload }))`, omits URLs above `MAX_URL_BYTES`, and returns `None` when no
  navigation is pending.
- Test count: Rust `ae-renderer` at `80d9660b` = **11** test attributes;
  Blood `ae-renderer` = **24** active tests (23 preserved + 1 pending
  navigation test covering assign/replace/reload/hash/pushState and drain
  consumption). Verification: `blood test crates/ae-renderer` 24/24.

### Remaining gaps after T259

- Pending navigation URLs are returned to the kernel but not yet followed by a
  kernel-side navigation state machine; cross-origin `Location` security
  behavior follows the runtime's non-throwing shim.
- No live reader thread/Condvar queue, VM interrupt consumption, or cancel
  request mapping remain as listed in the T252 section; socket `AttachRing`,
  `LoadDocumentShm`, and `AttachFonts` still fail closed without descriptor
  transport.

## T262 real descriptor transport for v6 renderer socket commands

- `RendererChannel.recv_raw_with_fd`/`recv_v6_with_fd` and
  `KernelChannel.send_v6_with_fd` (ae-ipc `SCM_RIGHTS`) now back the renderer
  v6 loop: `run_protocol`/`run_protocol_v6` read every frame with its attached
  descriptor, close unexpected descriptors, and route descriptor commands
  through `RendererState.dispatch_v6`.
- `LoadDocumentShm` adopts the received POSIX shm descriptor read-only, maps
  and reads `url_bytes + html_bytes`, decodes URL+HTML, and feeds the existing
  real `LoadDocument` page/runtime pipeline.
- `AttachFonts` adopts the brokered font descriptor, reads the announced bytes,
  and materializes the frozen `AEFB` bundle through `attach_font_bundle`.
- `AttachRing` adopts the writable descriptor, validates header+slot capacity,
  stores the live `OsShmObject` beside the ring model, publishes damage frames
  through the shared mapping (header+slot written via `mmap`), reads validated
  headers from the mapping, and releases/closes descriptors on `DestroyView`
  and clean shutdown. The in-tree socket test creates a real shm ring, sends it
  via `SCM_RIGHTS`, loads a document + fonts over descriptors, and verifies the
  kernel-side mapping observes the published frame header and pixels.
- Tests: Blood `ae-renderer` = **25** active tests (24 prior + the descriptor
  transport test) vs Rust `80d9660b` **11**. Verification:
  `blood test crates/ae-renderer` 25/25, `blood check` ok,
  `blood lint crates/ae-renderer` exit 0.

Remaining renderer gaps after T262:
- Kernel `RendererHandle.attach_ring`/`attach_font_bundle` still send plain
  v6 frames without attached descriptors, so a live kernel-to-child renderer
  still gets `RingFailed`/missing-descriptor until `PeerLink` grows a
  descriptor-bearing send path.
- `BulkCommand` shared-memory sealing/open and `FrameRelease` ring accounting
  remain unported; `LoadDocumentShm`/font descriptors do not yet reject
  post-unlink/write-sealed objects beyond mapping checks.

## T277 bulk command open, realm interrupt latch, and kernel-handle parity test

- `package.blood`: added direct `ae-js-vm` dependency (for the realm interrupt
  API) and test-only `ae-kernel` dependency for the cross-crate wiring test.
- `page.blood`: `dispatch_v6` now handles `BulkCommand { bytes }` with its
  attached descriptor by calling `ae.ipc.open_bulk_command`, rejecting nested
  bulk commands and routing the inner ordinary command through `dispatch`;
  missing descriptors still fail closed typed. Added
  `RendererState.request_interrupt`/`clear_interrupt`/`interrupt_requested`
  and `cancel_active_task` over the real `ae.js.vm.Realm` interrupt latch;
  `Eval` checks a pre-latched interrupt (returns `Cancelled { task, request }`
  and clears it), maps `VmError.is_interrupted` to `Cancelled`, and tracks the
  active task/view so `Cancel` can latch the active realm; `run_protocol_v6`
  calls `cancel_active_task` on `Cancel`.
- Tests: Blood `ae-renderer` = **28** active tests (25 prior + sealed
  `BulkCommand` open/nested/missing-descriptor test + realm interrupt
  cancel/clear/retry test + cross-crate kernel-handle test covering real
  `AttachFonts`, `LoadDocumentShm`, and large `BulkCommand` routing through a
  real renderer process loop) vs Rust `80d9660b` **11**. `blood test
  crates/ae-renderer` 28/28, `blood check` ok, `blood lint crates/ae-renderer`
  no warnings/errors (existing advice only).

Remaining renderer gaps after T277:
- The protocol loop is still synchronous on one thread: a `Cancel` frame cannot
  be read while an eval is executing, so mid-eval cancellation can only be
  driven by a future reader thread calling the exposed interrupt latch;
  between-task `Cancel` still acknowledges immediately with `request: 0`.
- `CommandQueue`/Condvar wakeup is still off the live reader path, and the
  in-process kernel worker does not route descriptor frames through this
  renderer loop.
- `FrameRelease` ring accounting and post-unlink/write-sealed descriptor
  rejection beyond mapping checks remain unported; `Dom` unsupported ops,
  pointer hover/wheel, and IME composition-state gaps remain as previously
  listed.
