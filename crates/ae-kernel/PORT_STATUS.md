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
- `frame_render.blood`: deterministic in-process frame/document model for
  `IsolatedSession.extent`/`set_extent`, `attach_font_bundle` (validates and
  stores the frozen `AEFB` bundle and materializes faces for `@font-face`),
  `load_in_frame` (real `ae-page` render + PNG decode, generation/sequence
  acceptance, full-frame damage, trace event), `eval_in_frame` (retained
  `ae-runtime.WindowProxy` realm, real script evaluation, DOM-change detection
  and live repaint with captured CSSOM/adopted sheet state), `frame_view`,
  `frames_presented`, and `destroy_view_in_frame`. Window hot boxes are
  released on navigation/restart/shutdown.
- `decoder.blood`: decoder wire protocol (`AED1` magic/version, request,
  response, ready, set-output, shutdown, need-buffer, error codecs and bounds),
  `inspect_font_bytes`, and `DecoderService` over the real `ae-codec`/`ae-pdf`
  codecs with spawn/restart/crash/request/failure counters, output-slot growth
  accounting, and typed `InvalidInput`/`UnsupportedFormat`/`LimitExceeded`
  errors. `warm` now round-trips the frozen `Ready` handshake through the
  codecs and fails closed with `SandboxNotEnforced` when the modelled child
  does not confirm its OS sandbox (`with_sandbox_enforced`); `simulate_crash`
  drives deterministic crash/restart recovery because Blood has no
  descriptor-passing SHM/child-process surface here.
- `ring.blood`: kernel frame ring book over `ae.ipc.ShmRing` with single-slot
  per-view rings, bounded publish/damage validation, one-frame leases
  (`FrameLease`/`release_frame`), `keep_ring` lifecycle, and `ViewBook`
  acceptance integration rejecting stale view/navigation/sequence frames
  (`RingError.Stale`). Ports the renderer `only_a_closing_view_gives_up_its_ring`
  ring retention behaviour on the kernel side.
- `storage_proc.blood`: kernel-scoped `StorageScopeHeader` envelope
  (validated four-tuple fields, `encode_envelope`/`decode_envelope`,
  `bucket_key`), `StorageServer` in-memory/durable constructors over the real
  `ae-storage.StorageService`, full typed `ClientToStorage` dispatch
  (OpenBucket/Get/Put/CommitWriteSet/Delete/Scan/GetQuota/Persist/Credit/Idb),
  bounded reply handle table framing, bounded scan credit and error detail,
  typed `StorageError` → `StorageErrorCode` mapping, `idb` batch decode →
  `StorageService.idb_step` → `idb_wire.encode_events_within` splitting with
  per-page unsent backlog and `idb_has_events`/`more`, plus the `ae-ipc`
  `RendererChannel` request loop and `StorageProcessClient` (`from_channel`,
  `send_request`, `recv_reply`, `call`, `idb_step`, `idb_exchange`, `close`).
  Three cross-crate tests drive real `ae.ipc.channel_pair()` sockets (scope
  envelope/bounds/out-of-band handle rejection, scoped Web Storage/quota/scan
  credit/error mapping, IndexedDB batches over a threaded channel server
  including multi-batch backlog draining and oversized-batch rejection without
  restart).
- 35 tests total (assign 2, frame 2, history 3, partition 1, session 1,
  kernel security 5, view 1, inbound 3, bulk 5, trace 2, browser 1, decoder 4,
  ring 2, storage channel 3).

## Verification

`blood check crates/ae-kernel`, `blood test crates/ae-kernel` (35/35),
`blood lint crates/ae-kernel` (0 errors/warnings; existing baseline advice only),
workspace `blood check`.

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
- Kernel frame rings are a pure in-memory `ae.ipc.ShmRing` model (`ring.blood`)
  integrated with `ViewBook`; there is still no kernel-owned POSIX SHM
  mapping/lending over `SCM_RIGHTS`, no `FrameReady` demux into live renderer
  frames, and no `append_frame`/ring damage presentation to hosts. Kernel v6
  page commands still route through the T207 in-process frame model rather
  than a live renderer child (the renderer package now implements v6 page
  command routing over its own real `ae-page`/`ae-runtime` pipeline).
- `DecoderService` runs an in-process decoder model with the real codecs, the
  modelled `Ready` sandbox handshake, and the frozen wire codecs/crash
  counters; there is no OS-sandboxed `ae-decoder` child, kernel-allocated
  POSIX SHM ring mapping, or `SCM_RIGHTS` descriptor transport. `ae-gpu-proc`
  services, GPU surface contract 3, IOSurface/MTLSharedEvent, and IndexedDB
  broker (`DatabaseBroker`/`BrokerClient` renderer socket routing and
  view→bucket binding) remain absent.
- **Storage process.** `storage_proc.blood` now supplies the kernel-scoped
  `ClientToStorage`/`StorageToClient` channel server/client and in-process
  `StorageService` wiring, but there is no OS-sandboxed `ae-storage-proc`
  child binary, `SandboxProfile::Storage` self-test/startup, `SCM_RIGHTS` blob
  pipe transfer, or SIGKILL/EOF child restart supervisor. `StorageProcessClient`
  therefore has no `restart_count`/`child_pid`/`spawn`/`shutdown` OS child
  surface; callers pass an already-connected channel. Request/response is
  synchronous over one channel; there is no concurrent renderer socket thread
  pool (`idb_broker.blood`).
- Frame rendering goes through the deterministic in-process `ae-page`/
  `ae-runtime` model (including brokered font materialization); it does not
  route `CreateView`/`LoadDocument`/`LoadDocumentShm`/`Eval`/`Tick`/`AttachFonts`
  through a live renderer child or SHM frame rings. `load_in_frame` and
  `eval_in_frame` therefore share the in-process model used by
  `IsolatedSession.in_process_ipc`.
- No kernel hang monitor (`poll_hangs`), pending request queue
  (`cancel_request`/`stop_frame`/`awaiting_cancel_ack`), renderer cancel
  thread/interrupt wiring, renderer reload/crash recovery beyond the existing
  `IsolatedSession.restart_process`, or request reply draining after timeout.
- Handshake reads are blocking (no `HANDSHAKE_TIMEOUT` because the kernel
  public API keeps its original `needs` row without `std.sys.Clock`); no
  handshake timeout error path.
- Full v6 page command routing is still absent from `RendererHandle` and
  `run_socket_renderer_worker`: the worker answers only lifecycle messages, so
  the page tests use the in-process frame model rather than child IPC.
- `kernel-demo`, `gpu_surface_harness`, `renderer_interrupt`,
  `storage_process` binary, and peer integration tests are not ported;
  `storage_proc_tests.blood` covers the framing/IDB/credit/error behaviors
  without a child process.
- `RendererHandle` still exposes only lifecycle `assign_site`/`ping`/`shutdown`;
  it has no page-command send/attach-ring/attach-font/database-broker methods
  or reply demux yet.


## T241 shared-kernel session deltas (80d9660b)

Ported the feasible shared-kernel browser-session slice from Rust
`IsolatedSession::with_browser_kernel` into Blood without `unsafe`, stubs, or
Rust-tree edits:

- `browser.blood`: added `BrowserKernel.into_shared` / `SharedBrowserKernel`
  (`share`, `release`, reference-counted `std.hot` ownership of a
  `BrowserKernel` with explicit final shutdown), `BrowserKernel.alloc_frame_id`,
  `ping_process`, `acquire_process_for_tab` (adds a per-tab process reference
  released on `close_tab`), `restart_process` (replaces the crashed handle,
  updates mapped clusters and tab references), and matching
  `SharedBrowserKernel` forwarding methods (`open_tab`,
  `acquire_process_for_tab`, `ping_process`, `restart_process`, `close_tab`,
  `alloc_view`, `alloc_nav`, `alloc_frame_id`, `stats`, `set_spare_policy`,
  `wait_for_spare`). `TabSlot` tracks extra process references acquired by
  navigations/child frames so closing a tab releases exactly its references.
- `session.blood`: added `IsolatedSession.with_browser_kernel` backed by
  `SharedBrowserKernel`, `browser_tab_id`, `shared_browser_kernel`, and
  `eval_current_in_frame`; shared sessions reuse `(partition, site)` renderers,
  allocate globally unique frame/view/nav ids through the kernel, route root
  navigation/child-frame assignment, ping, restart, and shutdown through the
  shared kernel (shutdown closes only this tab and releases the session's
  handle), and keep independent frame trees, view books, and runtime realms.
  Added a 2-tab/1-renderer same-site test verifying distinct root frames/tab
  ids/views, per-tab script realm isolation (`A` vs `B`), peer survival after
  one tab closes, and final renderer shutdown.

### Test count after T241

- Rust `ae-kernel` at `80d9660b`: **51** test attributes.
- Blood `ae-kernel`: **36** active tests, all passing (35 preserved + 1 new
  shared-kernel session test).

### Remaining gaps after T241

- `SharedBrowserKernel` is a reference-counted `std.hot`-boxed single-owner
  kernel, not `Arc<Mutex<BrowserKernel>>`; it is not safe for concurrent
  cross-thread use. Blood's in-process frame model does not demux live
  renderer socket replies across shared tabs (no `SharedRenderer` inbox/queued
  byte budget), and `restart_process` updates kernel/session process maps but
  does not have a live shared renderer child to rebind.
- The async spare worker/Condvar pool, `limit_databases`/profile storage
  process, partition service registry, and multi-frame kernel tab records
  beyond the added extra-process references remain absent as listed above.
- `window_ui` window tabs still construct their own `IsolatedSession` per tab;
  only `InteractiveBrowser` shared-kernel entry points, `perf-lab`, and
  `SharedKernelLiveTabs` use the shared kernel so far.

## T252 peer, database broker, and storage child model deltas (80d9660b)

Ported the feasible remaining kernel IPC/broker slices with genuine
implementations and cross-crate tests (no stubs/unsafe/Rust-tree edits):

- `idb_broker.blood`: browser `DatabaseBroker.in_memory`/`persistent`
  (`Shared<Mutex<DatabaseBrokerState>>` over the real `ae-storage.StorageService`
  or spawned `StorageProcessClient`), `DatabaseBroker.connect` over a real
  `ae.ipc.channel_pair()` socket, `RendererDocuments.bind`/`unbind`/
  `bound_views` keyed by `(partition, site, origin, "default")`, renderer
  worker routing (`view`/`page` request header, `DONE`/`MORE`/`REFUSED`
  replies, per-renderer server page numbers, `MAX_DOCUMENTS`, encoded command
  batches split with `encode_events_within`), disconnect cleanup sending
  `Disconnect` for every page a renderer held, and `BrokerClient.new`/
  `exchange`/`close` with generation reporting and bounded `send_long`/
  `recv_long` frames. Three tests in `idb_broker_tests.blood` cover view
  confinement, unbound/unknown-view rejection, disconnected-renderer release
  allowing a waiting upgrade, and unbind/disconnect key cleanup.
- `storage_proc.blood`: `StorageProcessClient.spawn`/
  `spawn_with_bottle_quota`/`profile_dir`/`child_pid`/`restart_count`/
  `shutdown`/`simulate_crash` child-process surface modelled as an in-process
  worker thread over a real socket pair backed by the durable
  `StorageService.open(profile_dir, total_quota)` (synthetic deterministic
  model pid, not an OS pid), transparent restart in `call`/`idb_step`,
  `idb_step_no_restart` for workers that cannot capture `std.sys.Unix`, and
  `handle_channel_within` for cancellable serving. One crash-recovery test
  verifies zero-quota rejection, pid/restart counters, durable value survival
  across a simulated crash, pid change, and shutdown.
- `peer.blood`: live kernel-side `PeerLink` over a real `ae.ipc.KernelChannel`
  with request `PeerPending` queue, view-routed reply inbox, bounded unread
  answer charging via `queued_charge`/`MAX_QUEUED_ANSWER_BYTES`, dropped
  replies for unknown/forgotten views, `Pong` control routing, hang monitor
  `poll_hangs`, `cancel_request`/`awaiting_cancel_ack`, streamed bulk-answer
  reassembly through `BulkLedger.receive`, and explicit close. Tests in
  `peer_tests.blood` cover demux/budget fail-closed, hang cancel/ack, and a
  200 KB streamed `EvalDone` answer.
- Test count: Rust `ae-kernel` at `80d9660b` = **51** test attributes; Blood
  `ae-kernel` = **43** active tests (35 prior + 3 broker + 1 storage child +
  3 peer + 1 from earlier T241 session delta).

### Remaining gaps after T252

- No OS-sandboxed `ae-storage-proc` child executable, `SandboxProfile::Storage`
  startup self-test, `SCM_RIGHTS` blob-pipe transfer, or OS SIGKILL supervisor:
  `StorageProcessClient.spawn` models the child as an in-process thread and
  `child_pid` is a synthetic model id; `simulate_crash` models EOF, not OS
  signal delivery.
- No POSIX SHM `mmap`/`memfd_create`/seals/`SCM_RIGHTS` descriptor transport;
  `ShmRing`/`ShmObject`/`ShmDescriptorTable` are validated models. Broker
  sockets are returned as `BrokerClient` rather than passed as renderer OS
  descriptors, and `RendererHandle`/`BrowserKernel` are not yet wired to
  `DatabaseBroker`/`RendererDocuments` or `PeerLink`; their existing lifecycle
  surface and in-process T207 frame model remain unchanged.
- `DatabaseBroker` persistent workers route IndexedDB via
  `StorageProcessClient.idb_step_no_restart` (no transparent child restart
  inside the broker worker because `std.sys.Unix` is not shareable across
  worker threads); broker-owned view binding/unbind is not yet invoked from
  `RendererHandle` navigation/destroy paths.
- `RendererHandle` still has no page-command send/attach-ring/attach-font/
  broker reply demux path; `PeerLink` is a standalone integration surface and
  the async spare pool/Condvar worker (`SharedRenderer`), shared-kernel inbox
  charging, and `BrowserKernel` re-wiring to it remain absent.
- `kernel-demo`, `gpu_surface_harness`, `renderer_interrupt`,
  `storage_process` binary, and upstream OS child peer tests remain unported.

## T259 live peer, broker lifecycle, and async spare worker deltas

Closed the T252 standalone-surface gaps by wiring the existing implementations
into the live kernel lifecycle (no stubs, no `unsafe`, no Rust-tree edits):

- `lib.blood` / `peer.blood`: `RendererHandle` now owns a live `PeerLink`
  instead of a bare channel and exposes page-command send, inline
  `LoadDocument` send, database view bind/unbind, `attach_ring`/`has_ring`
  (tracking attached ring views), `attach_font_bundle`, `destroy_view`/
  `close_view`, view-demultiplexed `take_page_reply`, `pump_reply`,
  `take_control`, pending-request count, `poll_hangs`, `cancel_request`/
  `cancel_task`, and `awaiting_cancel_ack`. `PeerLink` adds
  `take_within_for_view` (replies for other views are queued and charged),
  `cancel_task`, `take_channel`, and task→view routing for `Cancelled` replies
  whose renderer reports request 0. `RendererHandle.from_channel` supports
  scripted live-peer tests; `shutdown`/`destroy` release route bindings and
  close the broker client before closing the channel.
- `browser.blood`: replaced the inline single spare with a real background
  spare worker thread owning a `RendererPool`; `wait_for_spare` blocks on a
  semaphore/Condvar-style ready handoff (no busy polling), `set_target` trims
  excess spares off-thread, take/spawn/stop lifecycle is serialized through
  shared state, and worker exit returns its shared handles for cleanup.
  `BrowserKernel` now starts the worker lazily, takes async spares before
  sync fallback (preserving zero sync spawns in the twenty-tab test),
  forwards peer page/ring/font/reply/hang/cancel/queue operations to a
  process handle, exposes `open_tab_with_databases` (attaches
  `DatabaseBroker`, binds the root view) and `process_bound_views`, and shuts
  the worker and all live renderers down cleanly.
- `idb_broker.blood`: `DatabaseBroker.connect` now uses the loopback TCP
  channel pair (`ae.ipc.channel_pair_net`) so it no longer needs the
  non-shareable Unix service; the broker worker still serves the real socket
  protocol and disconnect cleanup. `BrokerClient.close` joins its worker with
  `std.sys.Net` only (Thread join needs no extra service).
- `ae-ipc/lib.blood` + `ae-sandbox/lib.blood`: added
  `channel_pair_net_fds`/`channel_pair_net` over loopback TCP so the async
  spare worker can create renderer channels from a background thread where
  `std.sys.Unix` is unavailable; `spawn_sandboxed_child` uses those FDs and
  `KernelSandbox`/`OsSandbox` are now shareable services. `ChildFd` handoff
  semantics and the protocol are unchanged.
- New tests in `t259_wiring_tests.blood` (4): live page reply demux and
  hang/cancel acknowledgement through the task→view route; ring
  failed/attached, font bundle announcement control reply, and broker
  bind/unbind on LoadDocument/destroy/close; other-view inbox charging and
  budget fail-closed; BrowserKernel broker root-view binding, font
  forwarding/control demux, and peer hang/queue monitors over the in-process
  worker.
- Test counts: Rust `ae-kernel` at `80d9660b` = **51** test attributes;
  Blood `ae-kernel` = **47** active tests (43 preserved + 4 new). Full
  allowed-crate run: **188** passed, 0 failed.

### Remaining gaps after T259

- No OS-descriptor-passing SHM (`mmap`/`memfd_create`/seals/`SCM_RIGHTS`):
  rings and font bundles are still announced over the socket without an
  attached descriptor; kernel `AttachRing` removals are model-only and
  `LoadDocumentShm`/`AttachFonts` still fail closed typed in the renderer.
- The in-process socket renderer worker still serves only lifecycle plus
  `Cancel`/`AttachFonts` error replies; `BrowserKernel` page commands are
  wired to `PeerLink`, but the in-process backend does not run the full
  `ae-renderer` page pipeline. `RendererHandle`/`BrowserKernel` page commands
  are exercised against scripted live peers in `t259_wiring_tests.blood`;
  `IsolatedSession` frame loads/evals still use the in-process `ae-page`
  model rather than routing through `RendererHandle.send_load_document`.
- The async spare worker spawns real renderer worker/sandbox endpoints off
  the UI thread, but uses a loopback TCP channel pair and synthetic process
  IDs; there is no POSIX socketpair/descriptor-permission model, no real
  SIGKILL child supervision, and no OS-sandboxed `ae-storage-proc`,
  `ae-decoder`, `ae-gpu-proc`, `gpu_service`/`GpuService`,
  `gpu_surface_harness`, `kernel-demo`, or `renderer_interrupt` integration
  test. Storage `child_pid` remains a synthetic model id.
- Renderer still uses a single synchronous protocol loop: `CommandQueue`
  remains off the live reader path, `Cancel` replies immediately with
  request 0 (the peer derives the view from the task route), and no VM
  interrupt flag is consumed mid-eval. `TakeNavigation` is now implemented in
  `ae-renderer`; the kernel does not yet forward pending navigations into a
  live session.
- `BrowserKernel` does not own a persistent `DatabaseBroker`/profile service
  registry; `open_tab_with_databases` takes a broker borrowed from the
  caller and attaches it to the renderer process. `limit_databases`/
  `use_profile` are not forwarded from `BrowserKernel`.

## T262 real OS storage child supervision

- Initially added kernel-owned `os_bridge.c` + shareable `KernelPosixFfi`
  (same C ABI boundary pattern as `ae-ipc`, unique `ae_kernel_*` symbols).
  Step A removed the duplicate `os_bridge.c` and `KernelPosixFfi`; `ae-kernel`
  now points directly at `ae.ipc.PosixIpcFfi` (`ae-ipc`'s `posix_bridge.c`,
  which adds `fd_set_timeouts`). Verified `blood check` and `blood test
  crates/ae-kernel` 48/48 on macOS arm64 and Linux arm64 (Docker Ubuntu 24.04
  native arm64).
- `StorageProcessClient.spawn*` now forks a real OS child over an AF_UNIX
  `socketpair`: the child opens the durable `ae.storage.StorageService` profile
  and serves the framed `StorageServer` channel until EOF; the parent holds the
  real OS pid. `child_pid` is the real pid (not the deterministic hash model).
- `simulate_crash` sends real `SIGKILL` (`kill(pid, 9)`) and reaps with
  `waitpid`; the next `call`/`idb_step` restart path forks a new child against
  the same durable profile, closes the old channel, and updates
  `restart_count`/`child_pid`. `shutdown`/`close` kills and reaps the child.
- Tests: Blood `ae-kernel` = **47** active tests, all passing (including
  spawned storage child pid/restart/crash recovery with durable data, plus all
  prior scope/credit/IndexedDB channel tests) vs Rust `80d9660b` **51**.
  Verification: `blood test crates/ae-kernel` 47/47, `blood check` ok,
  `blood lint crates/ae-kernel` exit 0; C bridge compiles clean for macOS and
  zig x86_64/aarch64 Linux.
- Build wiring note: the kernel's own FFI block makes Blood require
  `allow_ffi: true` on every direct dependent edge of `ae-kernel`
  (`ae-shell`, `ae-testing`, `fuzz`) and on `ae-ipc` in the kernel package;
  these manifest flags are the only edits outside the task's crate list.

Remaining kernel storage gaps after T262:
- The child is a forked copy of the kernel process, not a separately built
  `ae-storage-proc` executable; there is no `execve`, seccomp/Landlock/Seatbelt
  self-test in the child, no inherited IPC fd 3 handshake, and no
  `SCM_RIGHTS` blob-pipe transfer.
- `ae-embed`'s storage worker remains a dedicated OS thread model (see its
  PORT_STATUS); the kernel's `StorageProcessClient` still uses one channel per
  child without a concurrent renderer socket thread pool, and `ae-storage-proc`
  binary/peer harness wiring remains absent.

## T277 live descriptor-bearing sends and bulk command routing

- `peer.blood`: `PeerLink.send` now encodes first and automatically seals
  payloads larger than `MAX_HTML_BYTES` into a read-only sealed shared-memory
  object announced as `BulkCommand` with the descriptor attached, charging the
  payload bytes through `BulkLedger.admit` until the answer settles. Added
  `send_with_fd_accounted`/`send_with_fd` (descriptor-bearing frame + pending
  route + shared-byte accounting) and `shared_bytes()`.
- `lib.blood`: `RendererHandle.attach_font_bundle` creates a real read-only
  sealed shm object holding the `AEFB` bundle and sends `AttachFonts` with its
  descriptor; `attach_ring` creates the writable named `SHM_HEADER+slot` object
  and sends `AttachRing` with its descriptor, closing the sender copy after
  send and keeping the model bytes for `has_ring`/reply acceptance;
  `send_load_document` sends `LoadDocument` inline when HTML fits
  `MAX_HTML_BYTES` and otherwise seals `url || html` and sends
  `LoadDocumentShm` with its descriptor and shared-byte accounting; added
  `RendererHandle.shared_bytes` and `RendererHandle.close`.
- `browser.blood`: propagated `ae.ipc.PosixIpcFfi` through the descriptor/page
  command wrappers (`send_load_document`, `send_page_command`, `attach_ring`,
  `attach_font_bundle`, `destroy_view`, `close_view`, `cancel_request`,
  `restart_process`/`open_tab_with_databases` where reached).
- Tests: Blood `ae-kernel` = **48** active tests (47 prior +
  `t277_wiring_tests.blood` scripted live peer that checks real descriptor
  payloads for `AttachFonts`/`AttachRing`/`LoadDocumentShm`) plus the
  cross-crate `ae-renderer` test that drives a real renderer through
  `RendererHandle` for descriptors and a large `BulkCommand`. Rust `ae-kernel`
  at `80d9660b` = **51** test attributes. `blood test crates/ae-kernel` 48/48,
  `blood check` ok, `blood lint crates/ae-kernel` no warnings/errors (existing
  advice only).

Remaining kernel gaps after T277:
- The in-process `run_socket_renderer_worker` still reads plain `recv_v6` and
  does not adopt descriptor frames or run the full renderer page pipeline;
  descriptor acceptance is verified against the real renderer package and
  scripted peers, not the in-process worker.
- `RendererHandle.attach_ring` closes the kernel's sender object after sending;
  there is no retained kernel mapping/FrameReady demux to read published ring
  frames yet.
- Storage child is still fork-based (no separately built `ae-storage-proc`
  executable/execve, seccomp/Landlock/Seatbelt self-test, inherited fd-3
  handshake, or `SCM_RIGHTS` blob-pipe transfer); decoder/GPU-proc OS children,
  IndexedDB broker OS descriptor handoff, and binary harnesses
  (`kernel-demo`/`gpu_surface_harness`/`renderer_interrupt`/`storage_process`)
  remain unported.
- `BrowserKernel` still lacks full async shared inbox/multi-frame workspace
  and the kernel hang monitor is exercised through live/scripted peer APIs
  rather than a host event loop forwarding pending navigations.
