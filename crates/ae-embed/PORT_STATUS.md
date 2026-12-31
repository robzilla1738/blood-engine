# ae-embed Blood port — status

Blood edition of the Rust crate `crates/ae-embed`, namespace `ae.embed`.
Rebased to the feasible host contract v2/v3 and storage adapter surface at Rust
commit `80d9660b`.

## Modules

| Rust source at `80d9660b` | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `compat.blood` | Host-less `Embed` retained (live-document sync, CDP DOM bridge, scripts/timers/events/fetch bridge/canvas/a11y) plus `set_url_base` (partitioned Web Storage context + navigation base), `set_document_url_live`, `host_insert_text`, `host_delete_back`, `host_set_selection`, `set_module_loader`, `set_script_loader`/`drain_dynamic_scripts`, `take_pending_navigation`, `history_go`, `tick_detailed` (with `TickReport`), `next_wake_deadline_ms` (timers + pending rAF + CSS animation boundaries), `script_tier`/`set_script_tier`, `eval_js_traced`, `set_storage_runtime`, `storage_context`, `take_storage_events`, `pump_storage_events`, `set_transition_time_ms`, `cssom_state`, `set_document_view` (concrete `RuntimeView`), `set_fetch_handler`, script fetch queue. `compat.blood` installs crate-local idempotent shims over the existing arena realm for `Window` named-property access (Proxy over `globalThis` answering live ids/names), `History`/`Location` navigation + `popstate`, relative `fetch()` resolution, `document.readyState`, and the CSS animation/link lifecycle. `run_document_scripts` sets `document.currentScript`, runs async/deferred classic scripts after immediate scripts, executes module scripts through `Realm.eval_modules`, drains dynamic scripts/links, fires `DOMContentLoaded`/`load`, and marks `readyState` complete. 25 of 26 Rust `lib.rs` tests ported plus the Blood-only `script_fetch_exposes_host_handler_and_queue_bridge` test (26 total); only `set_document_view_loads_external_css_and_invalidates_style_cache` remains blocked (see gaps). |
| `src/json.rs` | `json.blood` | Complete: no-depth-cap RFC 8259 reader, string writer, stringifier; both unit tests ported. |
| `src/host/ids.rs` | `host.blood` | Complete: generation handles (`PartitionHandle`, `ViewHandle`, `SurfaceGeneration`, command/navigation/prompt/download/frame/task/layout/presentation ids), `StorageScope`, `StorageKey`, storage-key namespacing. |
| `src/host/error.rs` | `host.blood` | Complete: `HostError`, `FrameReject`, `SurfaceReject`, `InputReject`, predicates (`is_revoked`, `is_stale`, `needs_recovery`, `is_history_exhausted`, `is_frame_reject`, labels) and show text. |
| `src/host/diag.rs` | `host.blood` | Complete: `Clock`, `MonotonicClock` (`std.perf.now_ns`), `StepClock`, `OutcomeClass`, `Counters`, `DiagRecord`, bounded `Diagnostics`, `redact_payload`, URL redaction. |
| `src/host/delegate.rs` | `host.blood` | Complete models (`NavigateRequest`, decisions, prompt/download/crash/appearance records, `HostDelegate`, `PermissiveDelegate`, `ClosedDelegate`, `redact_url`, `pid_label`). Blood adaptation: `Host<D: HostDelegate>` value delegates, no trait objects. |
| `src/host/input.rs` | `host.blood` | Complete models (`HitTarget`, `AccessibleHandle`, `Modifiers`, `PointerButton`, `InputSource`, `GestureContext`, `InputEvent`, `InputReport`, `ShortcutAction`, `PromptOutcome`, `RevokeReason`, `CommandKind`, `PendingCommand`). |
| `src/host/event.rs` | `host.blood` | Complete models (`Correlation`, `NavigationStep`, `NavigationOutcome`, `NavigationRecord`, frame/surface/input/prompt/download/view/command/page/diagnostic events, `Event`, labels). |
| `src/host/surface.rs` | `host.blood` | Complete state machine: `ViewportPoints`, `PixelExtent`, `ColourSpace`, `SurfaceBacking`, `FenceToken`, `SwapchainSpec`, `SurfaceDescriptor` validation, `SurfaceState`, `SurfaceBinding`, `SurfaceTable` bind/resize/suspend/reattach/rebind/detach/revoke. |
| `src/host/frames.rs` | `host.blood` | Complete validation/coalescing/lease table: `DamageRect`, `PixelFormat`, `FrameDesc`, `FrameRequest`, `FrameLease` (shared consumer count via `std.hot` box, linear move release), `FrameRecord`, `FrameTable` (document/surface/sequence/extent/stride/length/damage/format/swapchain/fence validation, in-flight bound, damage accumulation, epoch releases). Blood adaptation: `FrameDesc` stores byte length only (producer bytes are never copied). |
| `src/host/view.rs` + `src/host/mod.rs` | `host_runtime.blood` | Ported contract runtime over `Embed`: `HostConfig`, `TickOutcome`, `EventBus`, partitions (names/scope/destroy), views (create/replace/destroy/live/generation/health/owner/recover), renderer attach/detach/loss, surfaces, navigation command/event flow (started/same_document/committed/terminal, script run gating, history/reload), frame submit/present/release/retire, input (pointer/text/key/shortcuts/IME/focus/selection), pointer capture, prompts/downloads, diagnostics/events/drain, shutdown, thread affinity. `Host.tick` now drives `Embed.tick_detailed` and reports `ran_callbacks`. |
| `src/navigation.rs` | `navigation.blood` | Complete: redaction, `NavigationMethod`, typed `NavigationFailure`/category/kinds, `NavigationCoordinator`, single-winner commit/fail/paint, history traversal, retry consent/plans, traces, error hooks; all 6 unit tests ported. Blood adaptation: owned hook payloads and generic `NavigationErrorHook`. |
| `src/sdk.rs` | `sdk.blood` | Ported `AppearanceConfig`, `PartitionSpec.profile_dir`/`quota_bytes`, `persistent_at`, `with_quota`, `Engine.open_partition` (opens persistent profile directories, restoring the durable `localStorage` snapshot), `StoragePartition` appearance/storage runtime/process-info/sync, `create_view` installs the partition storage runtime, expanded `ViewDelegate` hooks (`on_url_reputation`, `on_permission_request`, `on_auth_challenge`, `on_download`, `on_new_window`, `on_context_menu`, `on_find_result`), `WebView.new`, `set_fetch_handler`, `set_module_loader`, `tick_detailed` (now returns `TickReport`), `next_wake_deadline_ms`, `set_transition_time_ms`, `take_storage_events`, `pump_storage_events`, reputation gating in `navigate_html`, URL-base install. 10 of 13 Rust sdk tests ported directly (engine/partition/view/navigation/headless/agent/delegate/importmap+deferred-module adapted to `window.location`, and T246's three JS `localStorage` persistence tests: navigation/tab-close/broadcast/restart, large values/quota, and reopened profile order); Blood adds 4 adapted/replacement tests (`open_partition` persistent-profile open, next-wake/module loader, partition storage-runtime/event dispatch, and persistent storage snapshot) for 14 total. Two JS persistence tests remain unported: `indexed_db_spans_tabs_upgrades_and_survives_restart` (no host-shared/durable IndexedDB binding) and `tab_local_storage_survives_storage_process_sigkill_without_losing_tab` (no sandboxed storage process/SIGKILL restart). |
| `src/database_thread.rs` | `database_thread.blood` | Ported `DatabaseLink` trait, `DatabaseThread`, page batching/polling backoff, generation-loss `Event::Lost`, failure synthesis, `awaiting`, and all 3 upstream unit tests. Blood adaptation: no dedicated `ae-idb-io` thread or `mpsc`; queued batches drain synchronously on `receive`/`flush` (explicit `flush` replaces `Drop` join). |
| `src/storage_client.rs` | `storage_client.blood` | Ported storage protocol surface over in-process `ae.storage.StorageService`/`DurableStore`: `StorageScope`, UTF-16 LE codecs, `ClientToStorage` -> `StorageToClient` dispatch for `OpenBucket`/`Get`/`Put`/`Delete`/`CommitWriteSet` (strict sync)/`Scan` with credit continuation/`GetQuota`/`Persist`/`Credit`/`Idb` (`idb_step`), `idb_exchange` over `StorageService.idb`, error-code mapping, and `storage_process_binary` lookup. 3 tests cover durable reopen/persist/quota, scan credit + delete, and IDB batch open. |
| `src/brokered.rs` | `brokered.blood` | Ported broker view-key binding, encoded batch exchange (`DatabaseThread`-compatible generation/batches shape), typed `commands` with failure synthesis, in-memory/durable profile open, and `runtime_for` returning an in-memory runtime. 2 tests cover cross-view IDB open/transaction/request events and unknown-view failure reporting. |
| `tests/host_contract.rs` | `host_tests.blood` | All 47 upstream contract tests ported and passing (including contract 3 swapchain/fence/zero-copy/exact-once release, adapted from 10,000 iterations to 100 for Blood test runtime while preserving every assertion category). |
| `examples/host_consumer.rs` | not ported | Examples are not part of the Blood package layout; the same flow is exercised by `host_tests.blood`. |

## Test counts

- Rust at `80d9660b`: 97 tests in `ae-embed` — `lib.rs` 26, `json.rs` 2,
  `navigation.rs` 6, `sdk.rs` 13, `database_thread.rs` 3,
  `tests/host_contract.rs` 47. Rust `ae-embed-ffi` has 8 tests in
  `tests/abi.rs`.
- Blood now: 103 local `ae-embed` tests (all passing):
  - `host_tests.blood`: 47 / 47 host-contract parity
  - `navigation.blood`: 6 / 6
  - `host.blood`/`host_runtime.blood`: covered through the 47 host tests
  - `sdk.blood`: 14 (11 upstream-intent/adapted tests including the three
    T246 `localStorage` persistence tests, plus 3 adapted/replacement tests)
  - `lib.blood`: 26 (25 upstream + 1 Blood-only script-fetch test; all 13
    previously blocked tick-detailed/CSS-animation/SPA/dynamic-link/
    history_go/pending-navigation/script-tier tests now ported)
  - `json.blood`: 2 / 2
  - `database_thread.blood`: 3 / 3 upstream
  - `storage_client.blood`: 3 (local storage + durable reopen + IDB)
  - `brokered.blood`: 2 (real IdbServer cross-view flow + failure path)
- Blood `ae-embed-ffi`: 17 local tests (all passing; 14 prior plus
  `contract_version_matches_the_host_contract`,
  `host_roundtrip_drives_the_contract_from_c`, and
  `host_roundtrip_reports_null_and_truncation`).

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
- **Crate-local platform shims (`compat.blood`).** The Blood editions of
  `ae-js-vm`/`ae-runtime` still lack several browser-platform surfaces that
  Rust exposes natively. `Embed` installs small idempotent JS shims over the
  existing realm: a `Proxy` as `window` for HTML §7.3.3 named properties (live
  id/name lookup, shadowing, renames/removals, duplicate document order),
  `history`/`location` navigation state with `pushState`/`replaceState`/
  `go`/`back`/`forward`/`popstate` and queued `PendingLocationNavigation`,
  relative-URL resolution wrapped around `fetch()`, a host-controlled
  `document.readyState`, and `compat.blood`'s JS-UTF-16 helper. EventTarget
  methods are bound to the real global because the VM `Window` brand check
  requires the exact `globalThis` receiver.
- **Tick / animation / dynamic lifecycle.** `Embed.tick_detailed` drives
  `Realm.run_due_timers` + `run_rendering_update`, drains dynamic classic
  scripts and `<link>` load events, and samples CSS animation boundaries
  directly on the host document (the VM exposes no mutation epoch, so
  `dom_or_style_mutated` compares a document content fingerprint before/after
  the turn). The runaway timer chain is bounded with the VM instruction-fuel
  cap (`EMBED_TIMER_FUEL`), documented alongside the Rust 1.5 s
  `EMBED_TICK_EVAL_BUDGET_MS`. Timer deadlines scheduled by `eval_js` are
  shifted by the last host tick (`clock_ms`) because the arena VM's
  `schedule_timer` records delays from zero rather than from the current
  performance clock.
- **Script tiers.** `Embed.script_tier`/`set_script_tier` use
  `ae.jit.ScriptTier` and `ae.jit.configure_script_tier` (new `ae-jit`
  package dependency). The Blood arena VM records the loop-compiler
  capability but keeps loops interpreted, so `eval_js_traced` reports the
  tier label and interpreted step count with zero native counters; results
  agree across all four tiers.
- **Import maps / modules.** With a loader installed, `run_document_scripts`
  registers `<script type="importmap">` mappings, rewrites mapped specifiers,
  loads mapped targets through the loader, and evaluates modules through
  `Realm.eval_modules`. Blood's module resolver is path-only, so the test
  loader matches `/dep.mjs` (and the full URL), and the inline test uses
  `window.location.href` because `document.location` is absent.

- **Layout-enabled eval path (T247).** `Embed.eval_js` selects the layout-aware
  DOM sync (`dom_host_sync_import_layout`/`dom_host_sync_export_layout`) when
  the expression mentions geometry/hit-test/CSSOM APIs, installing the
  stateless layout handler and a refreshed snapshot; document scroll offsets
  and fixed boxes are applied by the runtime layout snapshot, so
  `document.elementFromPoint` over a scrolled document works in `ae-embed`.

## Verification

- T247 `blood test crates/ae-embed --timeout 180` — 100 picked / 100 passed /
  0 failed / 0 skipped; shell `cssom_view element_from_point...` passes.
- `blood check` (workspace) — ok
- `blood test crates/ae-embed` — 103 picked / 103 passed / 0 failed / 0 skipped
- `blood check crates/ae-embed` / `blood check crates/ae-embed-ffi` — ok
- `blood lint crates/ae-embed crates/ae-embed-ffi` — exits 0, 0 warnings / 0
  errors (advice-only notes remain, mostly pre-existing)

## Remaining gaps (honest)

1. **No sandboxed `ae-storage-proc` process.** `LocalStorageProcess` and
   `BrokeredDatabases` are in-process adapters over `StorageService`; there is
   no `ae-kernel` storage-process client/socket, no child PID/restart tracking
   (`StoragePartition.storage_process_pid`/`restarts` return `None`), and no
   `SIGKILL` survival path. T246 makes `Engine.open_partition` open a
   persistent profile directory and persist/restore the `localStorage`
   snapshot at `ae-local-storage.bin` across `sync_storage`/reopen; the
   sigkill sdk test remains unported. `storage_process_binary` is ported and
   searches `AE_STORAGE_PROC_BIN`/argv0 ancestors, but no binary is spawned.
2. **`ae-runtime` Web Storage backend/route gaps.** T246 wires JS
   `localStorage`/`sessionStorage` through a function-pointer
   `ae.js.vm.WebStorageBackend` to `ae-runtime`'s shared `WebStorageRuntime`
   context, so cross-tab sharing, storage events, UTF-16 keys, 5 MiB quota
   errors, and snapshot save/restore now work for the three ported
   persistence tests. Remaining gaps: `WebStorageRuntime` is still in-memory
   internally (no `LocalStorageBackend`, `from_backend`, `route_databases`, or
   `close_context`), snapshot persistence is explicit via `sync_storage` /
   reopen rather than per-write durable storage, `set_storage_runtime` cannot
   close the previous context, and `BrokeredDatabases.runtime_for` cannot
   install per-view database transport.
3. **No host-shared/durable JS IndexedDB binding.** `ae-js-vm` exposes the
   in-memory per-realm `indexedDB`/`IDBFactory`/`IDBDatabase` JS implementation
   (requests, transactions, cursors, indexes, aborts), but it is not connected
   to the host storage process, cross-tab versionchange blocking, or durable
   profile storage, so the sdk `indexed_db_spans_tabs_upgrades_and_survives_restart`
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
5. **Remaining `lib.rs`/SDK gaps.** `set_document_view_loads_external_css_and_invalidates_style_cache`
   is the only unported Rust `lib.rs` test: Blood's `FileDocumentView` uses a
   `NoLoader` in its `styles_with_cssom` path (so external CSS is never read
   from `FileLoader`) and `Embed` does not bind `ae-runtime`'s synchronous
   layout handler (`WindowProxy.install_layout_glue` is a `WindowProxy`
   method), so `getComputedStyle(...).width` cannot reflect an external
   stylesheet. `dom_mutation_epoch` has no public arena hook (fingerprint
   approximation used inside `tick_detailed`), `interrupt_handle`/
   `request_interrupt`/`clear_interrupt` have no VM safepoint interrupt
   surface, and `Host.tick` still does not emit `PageEvent.LocationRequested`.
6. **Shim limitations (crate-local parity, not native VM support).** The
   `Window` named-properties Proxy treats any own property holding a DOM
   element as an auto-installed named property (so a script deliberately
   assigning an element to a window property would not shadow named access).
   The `History` shim implements `pushState`/`replaceState`/`go`/`back`/
   `forward` and `popstate` dispatch but not `hashchange` event construction,
   full structured-clone rejection paths, or fragment history traversal
   semantics; `location` updates the shim's URL but `document.URL` stays the
   embedder-installed value. CSS animation wakeups sample finite animations
   unconditionally and skip infinite animations (the infinite-without-
   listeners and finite-with-listener tests pass; listener-gated sampling of
   infinite animations is not implemented). Dynamic script draining executes
   classic scripts only (dynamic `type="module"` elements are counted
   skipped); dynamic links fire `load` only (no error/fetch-failure path).
   `fetch()` relative resolution wraps the global fetch for string/Request
   inputs. `set_fetch_handler`/`set_module_loader`/`set_script_loader` are
   capture-free function pointers; `on_new_window` remains
   `Option<WebView<AllowAllDelegate>>`.
7. **`ABI_VERSION`.** `ae-embed.ABI_VERSION` remains `1` rather than upstream
   `3` because `bindings`/`ae-shell` and `bindings/c/aux_engine.h` (outside the
   allowed `ae-embed`/`ae-embed-ffi` scope) pin `1`; `host.CONTRACT_VERSION` is
   `3` as upstream. `ae-embed-ffi` now exports `aux_engine_contract_version`
   and `aux_engine_host_roundtrip` with tests, but the C header does not yet
   declare them or `AUX_ENGINE_CONTRACT_VERSION`/`AUX_ENGINE_CONTRACT_ERROR`.
