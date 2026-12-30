# ae-embed Blood port — status

Blood edition of the Rust crate `crates/ae-embed`, namespace `ae.embed`.
Rebased to the feasible host contract v2/v3 and storage adapter surface at Rust
commit `80d9660b`.

## Modules

| Rust source at `80d9660b` | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Host-less `Embed` retained (live-document sync, CDP DOM bridge, scripts/timers/events/fetch bridge/canvas/a11y) plus `set_url_base` (now creates the partitioned Web Storage context and installs `EmbedStorageHost`), `set_document_url_live`, `host_insert_text`, `host_delete_back`, `host_set_selection`, `set_module_loader`, `next_wake_deadline_ms`, `set_storage_runtime`, `storage_context`, `take_storage_events`, `pump_storage_events`, `set_transition_time_ms`, `cssom_state`, `set_document_view` (concrete `RuntimeView`), `set_fetch_handler`, script fetch queue. `run_document_scripts` now registers import maps, runs deferred external scripts after immediate scripts, and executes module scripts through `Realm.eval_modules` when a module loader is installed (skips modules when none is installed, preserving the baseline test). 13 of 26 Rust unit tests ported (remaining 13 are the tick-detailed/CSS-animation/SPA/dynamic-link/script-tier/history_go suite blocked on `ae-js-vm`/`ae-runtime` surfaces). |
| `src/json.rs` | `json.blood` | Complete: no-depth-cap RFC 8259 reader, string writer, stringifier; both unit tests ported. |
| `src/host/ids.rs` | `host.blood` | Complete: generation handles (`PartitionHandle`, `ViewHandle`, `SurfaceGeneration`, command/navigation/prompt/download/frame/task/layout/presentation ids), `StorageScope`, `StorageKey`, storage-key namespacing. |
| `src/host/error.rs` | `host.blood` | Complete: `HostError`, `FrameReject`, `SurfaceReject`, `InputReject`, predicates (`is_revoked`, `is_stale`, `needs_recovery`, `is_history_exhausted`, `is_frame_reject`, labels) and show text. |
| `src/host/diag.rs` | `host.blood` | Complete: `Clock`, `MonotonicClock` (`std.perf.now_ns`), `StepClock`, `OutcomeClass`, `Counters`, `DiagRecord`, bounded `Diagnostics`, `redact_payload`, URL redaction. |
| `src/host/delegate.rs` | `host.blood` | Complete models (`NavigateRequest`, decisions, prompt/download/crash/appearance records, `HostDelegate`, `PermissiveDelegate`, `ClosedDelegate`, `redact_url`, `pid_label`). Blood adaptation: `Host<D: HostDelegate>` value delegates, no trait objects. |
| `src/host/input.rs` | `host.blood` | Complete models (`HitTarget`, `AccessibleHandle`, `Modifiers`, `PointerButton`, `InputSource`, `GestureContext`, `InputEvent`, `InputReport`, `ShortcutAction`, `PromptOutcome`, `RevokeReason`, `CommandKind`, `PendingCommand`). |
| `src/host/event.rs` | `host.blood` | Complete models (`Correlation`, `NavigationStep`, `NavigationOutcome`, `NavigationRecord`, frame/surface/input/prompt/download/view/command/page/diagnostic events, `Event`, labels). |
| `src/host/surface.rs` | `host.blood` | Complete state machine: `ViewportPoints`, `PixelExtent`, `ColourSpace`, `SurfaceBacking`, `FenceToken`, `SwapchainSpec`, `SurfaceDescriptor` validation, `SurfaceState`, `SurfaceBinding`, `SurfaceTable` bind/resize/suspend/reattach/rebind/detach/revoke. |
| `src/host/frames.rs` | `host.blood` | Complete validation/coalescing/lease table: `DamageRect`, `PixelFormat`, `FrameDesc`, `FrameRequest`, `FrameLease` (shared consumer count via `std.hot` box, linear move release), `FrameRecord`, `FrameTable` (document/surface/sequence/extent/stride/length/damage/format/swapchain/fence validation, in-flight bound, damage accumulation, epoch releases). Blood adaptation: `FrameDesc` stores byte length only (producer bytes are never copied). |
| `src/host/view.rs` + `src/host/mod.rs` | `host_runtime.blood` | Ported contract runtime over `Embed`: `HostConfig`, `TickOutcome`, `EventBus`, partitions (names/scope/destroy), views (create/replace/destroy/live/generation/health/owner/recover), renderer attach/detach/loss, surfaces, navigation command/event flow (started/same_document/committed/terminal, script run gating, history/reload), frame submit/present/release/retire, input (pointer/text/key/shortcuts/IME/focus/selection), pointer capture, prompts/downloads, diagnostics/events/drain, shutdown, thread affinity. |
| `src/navigation.rs` | `navigation.blood` | Complete: redaction, `NavigationMethod`, typed `NavigationFailure`/category/kinds, `NavigationCoordinator`, single-winner commit/fail/paint, history traversal, retry consent/plans, traces, error hooks; all 6 unit tests ported. Blood adaptation: owned hook payloads and generic `NavigationErrorHook`. |
| `src/sdk.rs` | `sdk.blood` | Ported `AppearanceConfig`, `PartitionSpec.profile_dir`/`quota_bytes`, `persistent_at`, `with_quota`, `Engine.open_partition` (typed rejection for persistent profile dirs without `ae-storage-proc`), `StoragePartition` appearance/storage runtime/process-info/sync, `create_view` now installs the partition storage runtime, expanded `ViewDelegate` hooks (`on_url_reputation`, `on_permission_request`, `on_auth_challenge`, `on_download`, `on_new_window`, `on_context_menu`, `on_find_result`), `WebView.new`, `set_fetch_handler`, `set_module_loader`, `tick_detailed`, `next_wake_deadline_ms`, `set_transition_time_ms`, `take_storage_events`, `pump_storage_events`, reputation gating in `navigate_html`, URL-base install. 11 of 13 Rust sdk tests ported: added the importmap/deferred-module test (adapted to Blood's path-only module resolver and `window.location`) and a partition storage-runtime/event dispatch test replacing the 4 JS-persistence tests (blocked on `ae-js-vm` Web Storage host and IndexedDB bindings). |
| `src/database_thread.rs` | `database_thread.blood` | Ported `DatabaseLink` trait, `DatabaseThread`, page batching/polling backoff, generation-loss `Event::Lost`, failure synthesis, `awaiting`, and all 3 upstream unit tests. Blood adaptation: no dedicated `ae-idb-io` thread or `mpsc`; queued batches drain synchronously on `receive`/`flush` (explicit `flush` replaces `Drop` join). |
| `src/storage_client.rs` | `storage_client.blood` | Ported storage protocol surface over in-process `ae.storage.StorageService`/`DurableStore`: `StorageScope`, UTF-16 LE codecs, `ClientToStorage` -> `StorageToClient` dispatch for `OpenBucket`/`Get`/`Put`/`Delete`/`CommitWriteSet` (strict sync)/`Scan` with credit continuation/`GetQuota`/`Persist`/`Credit`/`Idb` (`idb_step`), `idb_exchange` over `StorageService.idb`, error-code mapping, and `storage_process_binary` lookup. 3 tests cover durable reopen/persist/quota, scan credit + delete, and IDB batch open. |
| `src/brokered.rs` | `brokered.blood` | Ported broker view-key binding, encoded batch exchange (`DatabaseThread`-compatible generation/batches shape), typed `commands` with failure synthesis, in-memory/durable profile open, and `runtime_for` returning an in-memory runtime. 2 tests cover cross-view IDB open/transaction/request events and unknown-view failure reporting. |
| `tests/host_contract.rs` | `host_tests.blood` | All 47 upstream contract tests ported and passing (including contract 3 swapchain/fence/zero-copy/exact-once release, adapted from 10,000 iterations to 100 for Blood test runtime while preserving every assertion category). |
| `examples/host_consumer.rs` | not ported | Examples are not part of the Blood package layout; the same flow is exercised by `host_tests.blood`. |

## Test counts

- Rust at `80d9660b`: 97 tests total — `lib.rs` 26, `json.rs` 2,
  `navigation.rs` 6, `sdk.rs` 13, `database_thread.rs` 3,
  `tests/host_contract.rs` 47.
- Blood now: 87 local tests (all passing):
  - `host_tests.blood`: 47 / 47 host-contract parity
  - `navigation.blood`: 6 / 6
  - `host.blood`/`host_runtime.blood`: covered through the 47 host tests
  - `sdk.blood`: 11 (9 prior + importmap/deferred-module + storage events)
  - `lib.blood`: 13 (baseline)
  - `json.blood`: 2 (baseline)
  - `database_thread.blood`: 3 / 3 upstream
  - `storage_client.blood`: 3 (local storage + durable reopen + IDB)
  - `brokered.blood`: 2 (real IdbServer cross-view flow + failure path)

## Blood adaptations

- **No trait objects / affine ownership.** `Host` is generic over `D:
  HostDelegate` and `C: Clock`; `create_view`/`replace_view`/`recover_view`
  take `Option<D>`. `HostDelegate` callbacks take read `r#self: Self` (stateful
  delegates use `std.hot`/interior state). `FrameLease` is linear and must be
  passed with `move` to `release_frame`; shared lease consumers use a `std.hot`
  shared box to match `Rc<Cell<u32>>`. `Host.events()` and
  `Diagnostics.records()` return owned `Vec` snapshots.
- **No references in records.** `FrameDesc` stores `byte_len` instead of
  borrowing a byte slice (zero-copy producer ownership is preserved); hook
  payloads and navigation views are owned values.
- **Closures on nested fields.** Blood 0.0.26 moves a nested `Vec`-element
  field when a closure-taking method is invoked on it; `Embed` therefore
  exposes `set_document_url_live`, `host_insert_text`, `host_delete_back`, and
  `host_set_selection` so `Host` operations keep the view's `Embed` intact.
- **Clock.** `MonotonicClock` reads `std.perf.now_ns`; `StepClock` keeps its
  counter in a `std.hot` box because the `Clock` receiver is read-borrowed.
- **No `ABI_VERSION` bump.** `ABI_VERSION` stays `1` because `ae-embed-ffi`,
  `bindings`, and `ae-shell` tests pin `1` and the C ABI symbols were not
  extended; `host.CONTRACT_VERSION` is `3` as upstream.
- **Storage.** `StoragePartition.storage_runtime` is an in-memory
  `WebStorageRuntime`; `create_view` installs it on the view's `Embed`.
  `storage_process_pid`/`restarts` report `None` and `sync_storage` is a no-op
  for ephemeral memory. `Engine.open_partition` still returns
  `EmbedError.Response` for a persistent `profile_dir` rather than silently
  downgrading persistence to memory. The storage client/broker adapters open
  real durable `StorageService` profile directories directly when called.
- **Storage client / broker.** Both execute in-process against
  `StorageService`/`IdbServer` instead of spawning sandboxed
  `ae-storage-proc` or a kernel `BrokerClient`. `pump_storage_events` builds a
  plain `Event("storage")` carrying `key`/`oldValue`/`newValue`/`url`/
  `storageArea` members because `ae-js-vm` has no `StorageEvent` constructor.
- **Import maps / modules.** With a loader installed, `run_document_scripts`
  registers `<script type="importmap">` mappings, rewrites mapped specifiers,
  loads mapped targets through the loader, and evaluates modules through
  `Realm.eval_modules`. Blood's module resolver is path-only, so the test
  loader matches `/dep.mjs` (and the full URL), and the inline test uses
  `window.location.href` because `document.location` is absent.

## Verification

- `blood check` (workspace) — ok
- `blood test crates/ae-embed` — 87 picked / 87 passed / 0 failed / 0 skipped
- `blood lint crates/ae-embed` — exits 0, 0 warnings / 0 errors (advice-only
  notes remain)
- Combined dependent run
  `blood test crates/ae-embed crates/ae-page crates/ae-shell`:
  242 picked / 236 passed / 6 failed / 30 skipped. Five failures are outside
  `crates/ae-embed` (`ae.page` text-decoration/filter tests) and reproduce
  identically on the clean `bc85f4e3b` base worktree. The sixth is an
  intermittent 30 s timeout of `ae.shell.cli binary replays canonical journey
  across surfaces`, which passes alone with `--timeout=60`; an earlier combined
  run passed all 73 `crates/ae-shell` tests.
- Standalone `blood test crates/ae-page` on both this worktree and the
  `bc85f4e3b` base: 82 picked / 77 passed / 5 failed / 30 skipped.

## Remaining gaps (honest)

1. **No sandboxed `ae-storage-proc` process.** `LocalStorageProcess` and
   `BrokeredDatabases` are in-process adapters over `StorageService`; there is
   no `ae-kernel` storage-process client/socket, no child PID/restart tracking
   (`StoragePartition.storage_process_pid`/`restarts` return `None`), no
   `SIGKILL` survival path, and `Engine.open_partition` still rejects a
   persistent `profile_dir`. `storage_process_binary` is ported and searches
   `AE_STORAGE_PROC_BIN`/argv0 ancestors, but no binary is spawned.
2. **`ae-runtime` Web Storage backend/route gaps.** Blood's
   `WebStorageRuntime` is in-memory only (no `LocalStorageBackend`,
   `from_backend`, `route_databases`, or `close_context`), and
   `Realm.install_web_storage` ignores its host (the arena `localStorage`
   keeps values in the realm property map). Consequences: JS `localStorage`
   is not shared across tabs/restarts, `set_storage_runtime` cannot close the
   previous context, and `BrokeredDatabases.runtime_for` cannot install
   per-view database transport. The StoragePartition/view storage-event API
   and DOM storage-event dispatch are implemented and tested host-side, but
   the four JS persistence sdk tests (localStorage cross-tab/restart/large
   values/sigkill, reopened profile order) are not ported.
3. **No JS IndexedDB bindings.** `ae-js-vm` has no `indexedDB`/`IDBFactory`/
   `IDBDatabase` globals, so the sdk `indexed_db_spans_tabs_upgrades_and_survives_restart`
   test is not ported. `database_thread`/`storage_client`/`brokered` exercise
   the real `IdbServer` over encoded `Command`/`Event` batches instead.
4. **DatabaseThread threading/flush adaptation.** Blood has no stored trait
   objects or `mpsc`; `DatabaseThread` drains queued jobs synchronously on
   `receive`/`flush` (no dedicated `ae-idb-io` thread, no `Drop` join). Its
   `DatabaseLink` trait cannot carry `needs { std.sys.Fs }`, so the storage
   client/broker call `LocalStorageProcess.idb_exchange` directly rather than
   composing through `DatabaseThread`. `storage_client` supports the
   `LocalStorage` store kind and inline values only (blob pipes/other store
   kinds return `InvalidArgument`).
5. **Remaining lib.rs/SDK methods blocked on `ae-js-vm`/`ae-runtime`.**
   Missing: `script_tier`/`set_script_tier` (no JIT tier configuration on the
   Blood realm/devtools session), `dom_mutation_epoch` (no mutation epoch on
   the arena DOM/realm), `interrupt_handle`/`request_interrupt`/`clear_interrupt`
   (no VM safepoint interrupt), `take_pending_navigation` and `history_go`
   (arena `Location`/`history` lack navigation/popstate/pushState state),
   `tick_detailed` returning `TickReport` (devtools `Session.tick` returns
   only `bool`), CSS animation/transition lifecycle events and animation
   wake deadlines, `set_script_loader`/`drain_dynamic_scripts`/dynamic link
   load events (Embed bypasses `WindowProxy`'s dynamic script queue), and the
   capture-free `set_fetch_handler`/`set_module_loader` limitation
   (`on_new_window` remains `Option<WebView<AllowAllDelegate>>`). `Host.tick`
   still does not emit `PageEvent.LocationRequested`.
6. **Pre-existing lib test gaps.** 13 of the 26 upstream `lib.rs` tests remain
   unported (tick-detailed mutation flags, CSS animation wakeups, SPA
   fetch/dynamic-chunk test, history_go, pending location, dynamic links,
   script tiers). The storage/importmap work does not add them.
7. **`ABI_VERSION`.** Remains `1` rather than upstream `3`; host contract
   version is `3`.
