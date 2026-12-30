# ae-kernel Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-kernel` (namespace
`ae.kernel`). It keeps the trusted kernel broker's site-per-process pool,
handshake, frame tree, site-scoped storage partition, history, and site
isolation behavior, and adds the feasible `80d9660b` pure/kernel state modules
on top of the v6 generated protocol.

## Ported behavior and hardening

- Sandboxed renderer pool (`RendererPool`, `RendererHandle`,
  `KernelSandbox.Live`/`InProcess`), site/origin/unique process assignment,
  OOPIF frame tree, partition cookies/cache, history, session restart and
  cross-site process isolation.
- v6 protocol negotiation: `RendererPool` sends generated `Hello` (6..6),
  validates `HelloAck`/`Reject` (`validate_hello_ack`, `KernelError.Negotiation`),
  sends `InitRenderer` at the accepted version, and validates the v6
  `RendererReady` reply (`validate_renderer_ready_v6`, fail-closed on
  sandbox-unenforced or mismatched pid). `RendererHandle.assign_site`, `ping`,
  and `shutdown` speak generated `LegacyKernel`/`LegacyRenderer` v6 messages.
  The in-process socket worker speaks the same v6 handshake/lifecycle.
- Legacy `validate_renderer_ready` remains for the original security tests;
  `kernel_security_tests.blood` adds v6 negotiation/ready tests.
- `view.blood`: `ViewBook` and `StaleReason` ported with stale view/nav/
  sequence rejection and view-id continuity across generations (1 test).
- `inbound.blood`: `Assembly` and `InboundFrame` frame header validation,
  ordered chunk reassembly, geometry/stride/chunk-count/damage checks
  (3 tests, including 5120x2880 first frame).
- `bulk.blood`: `BulkLedger` bounded unanswered-command accounting, single
  open `BulkBegin`/`BulkChunk` stream, cancellation/view-close draining,
  stall deadline expiry, stream smuggling/protocol-rule rejection, and
  `queued_charge`/`renderer_answered_request` helpers (5 tests).
- `trace.blood`: `Trace` JSONL writer (append via `std.sys.Fs`), `Counters`,
  `CounterKind`, `Val`, `redact_url` query-part collapsing, and counter
  line emission (2 tests).
- `browser.blood`: `TabId`, `SparePolicy`, `MemoryPressure`,
  `BrowserKernelStats`, `TabInfo`, `TabRegistration`, `KernelServices`, and
  single-owner `BrowserKernel` with site-process sharing, spare hits/sync
  spawns counters, memory-pressure spare trimming, pinned/active LRU discard,
  discard/restore and last-reference renderer shutdown (1 test: 20 tabs on 5
  sites share 5 renderers, 15 site reuses, 0 sync spawns, spare trim, LRU
  discard/restore, close keeps shared peer alive).
- 26 tests total (assign 2, frame 2, history 3, partition 1, session 1,
  kernel security 5, view 1, inbound 3, bulk 5, trace 2, browser 1).

## Verification

`blood check crates/ae-kernel`, `blood test crates/ae-kernel` (26/26),
`blood lint crates/ae-kernel` (0 findings), workspace `blood check`.

## Remaining gaps (HOST-04/HOST-05/HOST-06/HOST-09a/HOST-12/SEC-04)

The Rust reference at `80d9660b` is substantially ahead of Blood and depends
on unported SHM mapping, descriptor passing, async spare workers, and the
`ae-page`/`ae-embed` v2 surfaces. Not yet ported:

- `BrowserKernel` is single-owner and has one inline spare; the async spare
  pool/worker thread/Condvar, `SharedRenderer` demux inboxes with
  `MAX_QUEUED_ANSWER_BYTES` charges, `Arc<Mutex<BrowserKernel>>` shared tab
  sessions (`IsolatedSession.with_browser_kernel`), database broker/profile
  services, partition service registry, and multi-frame tab records are absent.
  Tab frames are root-frame-only in this port; tab process restart inside
  `BrowserKernel` is not wired.
- `BulkLedger` accounts shared bytes but does not hold `Ring`/`Lent` memory
  objects (no SHM mapping); protocol violations return errors without killing
  the renderer; no peer integration harness/`peer_tests.rs`.
- No kernel-owned POSIX SHM rings, view frame rings (`RingState`), view book
  wiring to renderer frames, or `append_frame`/ring damage presentation.
- No sandboxed `ae-decoder`, `ae-gpu-proc`, `ae-storage-proc` services,
  GPU service/surface contract 3, IOSurface/MTLSharedEvent, IndexedDB broker,
  decoder request/response codecs, or storage process/session plumbing.
- No kernel hang monitor (`poll_hangs`), pending request queue
  (`cancel_request`/`stop_frame`/`awaiting_cancel_ack`), renderer cancel
  thread/interrupt wiring, renderer reload/crash recovery beyond the existing
  `IsolatedSession.restart_process`, or request reply draining after timeout.
- Handshake reads are blocking (no `HANDSHAKE_TIMEOUT` because the kernel
  public API keeps its original `needs` row without `std.sys.Clock`); no
  handshake timeout error path.
- Full v6 page command set (`CreateView`, `LoadDocument`, `LoadDocumentShm`,
  `Eval`, `Tick`, DOM/A11y/input commands, `BulkCommand` sealing) is not
  routed by the kernel; `run_socket_renderer_worker` answers only lifecycle
  messages and rejects page commands.
- `kernel-demo`, `gpu_surface_harness`, `renderer_interrupt`,
  `storage_process`, and peer integration tests are not ported.
