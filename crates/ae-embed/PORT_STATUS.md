# ae-embed Blood port — status

Blood edition of the Rust crate `crates/ae-embed`, namespace `ae.embed`.
Rebased to the feasible host contract v2/v3 surface at Rust commit `80d9660b`.

## Modules

| Rust source at `80d9660b` | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Baseline host-less `Embed` retained (live-document sync, CDP DOM bridge, scripts/timers/events/fetch bridge/canvas/a11y) plus `set_url_base`, `set_document_url_live`, `host_insert_text`, `host_delete_back`, `host_set_selection`, `set_module_loader`, `next_wake_deadline_ms`. 13 of 26 Rust unit tests ported (remaining 13 are the pre-existing tick-detailed/CSS-animation/SPA/dynamic-link/script-tier/history_go suite). |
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
| `src/sdk.rs` | `sdk.blood` | Ported `AppearanceConfig`, `PartitionSpec.profile_dir`/`quota_bytes`, `persistent_at`, `with_quota`, `Engine.open_partition` (typed rejection for persistent profile dirs without `ae-storage-proc`), `StoragePartition` appearance/storage runtime/process-info/sync, expanded `ViewDelegate` hooks (`on_url_reputation`, `on_permission_request`, `on_auth_challenge`, `on_download`, `on_new_window`, `on_context_menu`, `on_find_result`), `WebView.new`, `set_fetch_handler`, `set_module_loader`, `tick_detailed`, `next_wake_deadline_ms`, reputation gating in `navigate_html`, URL-base install. 9 of 13 Rust sdk tests ported (the 4 missing depend on sandboxed storage/IndexedDB persistence). |
| `src/brokered.rs`, `src/storage_client.rs`, `src/database_thread.rs` | not ported | Blocked on unported cross-crate dependencies (see gaps). |
| `tests/host_contract.rs` | `host_tests.blood` | All 47 upstream contract tests ported and passing (including contract 3 swapchain/fence/zero-copy/exact-once release, adapted from 10,000 iterations to 100 for Blood test runtime while preserving every assertion category). |
| `examples/host_consumer.rs` | not ported | Examples are not part of the Blood package layout; the same flow is exercised by `host_tests.blood`. |

## Test counts

- Rust at `80d9660b`: 97 tests total — `lib.rs` 26, `json.rs` 2,
  `navigation.rs` 6, `sdk.rs` 13, `database_thread.rs` 3,
  `tests/host_contract.rs` 47.
- Blood now: 77 local tests (all passing):
  - `host_tests.blood`: 47 / 47 host-contract parity
  - `navigation.blood`: 6 / 6
  - `host.blood`/`host_runtime.blood`: covered through the 47 host tests
  - `sdk.blood`: 9 (6 baseline + delegate/appearance, open_partition, wake/module loader)
  - `lib.blood`: 13 (baseline)
  - `json.blood`: 2 (baseline)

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
  counter in a `std.hot` box because the `Clock` trait receiver is
  read-borrowed.
- **No `ABI_VERSION` bump.** `ABI_VERSION` stays `1` because `ae-embed-ffi`,
  `bindings`, and `ae-shell` tests pin `1` and the C ABI symbols were not
  extended; `host.CONTRACT_VERSION` is `3` as upstream.
- **Storage.** `StoragePartition.storage_runtime` is an in-memory
  `WebStorageRuntime`; `storage_process_pid`/`restarts` report `None` and
  `sync_storage` is a no-op for ephemeral memory. `Engine.open_partition`
  returns `EmbedError.Response` for a persistent `profile_dir` rather than
  silently downgrading persistence to memory.

## Verification

- `blood check` (workspace) — ok
- `blood test crates/ae-embed` — 77 picked / 77 passed / 0 failed / 0 skipped
- `blood lint crates/ae-embed/{host,host_runtime,host_tests,navigation,lib,sdk}.blood`
  — exits 0, no warnings/errors (advice-only notes remain)
- Combined dependent run
  `blood test crates/ae-embed crates/ae-page crates/ae-runtime crates/ae-shell`:
  448 picked / 447 passed / 1 failed / 30 skipped. The one failure is outside
  `crates/ae-embed`: `ae.page.filter_currentcolor_follows_the_first_line_color`
  fails standalone on this worktree base (ae-style/ae-page, unrelated to
  `ae-embed`). One earlier parallel run also hit a transient
  `ae.shell.interactive input post submission` failure that passed on rerun and
  in the final combined run.

## Remaining gaps (honest)

1. **Brokered storage / database thread adapters
   (`src/brokered.rs`, `src/storage_client.rs`, `src/database_thread.rs`).**
   Blood `ae-kernel` has no `BrokerClient`, `storage_proc::StorageProcessClient`,
   or `StorageScopeHeader`; Blood `ae-storage` has no `idb_wire` codec or the
   upstream `idb::{Command, Event, ErrorKind}` server command/event model
   (T175 documented the IndexedDB server layer as unported); Blood `ae-runtime`
   has no `LocalStorageBackend`, `DatabaseTransport`, or
   `WebStorageRuntime::route_databases`. Porting these requires those
   cross-crate surfaces and is therefore blocked without modifying other
   crates (out of scope for T178). Consequences: no `ae-storage-proc` spawn
   client / `storage_process_binary`, no cross-process IndexedDB batch thread,
   no persistent LocalStorage/IndexedDB across tabs or restarts.
2. **Embed storage integration / storage events.** `Embed.set_storage_runtime`,
   `storage_context`, `take_storage_events`, `pump_storage_events` and the
   corresponding `WebView` methods are absent because the arena
   `Realm.install_web_storage` ignores its host value and the host bridge is
   not wired in this Blood edition. `Engine.open_partition` persistent
   `profile_dir` rejects with a typed error.
3. **Expanded `lib.rs` host methods absent or adapted.** Missing:
   `script_tier`/`set_script_tier`, `cssom_state`, `dom_mutation_epoch`,
   `interrupt_handle`/`request_interrupt`/`clear_interrupt`,
   `set_document_view`, `set_transition_time_ms`, `set_fetch_handler`
   capture state is a fn pointer, `set_script_loader`, `drain_dynamic_scripts`,
   `take_pending_navigation`, `history_go`, and `tick_detailed`'s `TickReport`
   (Blood `WebView.tick_detailed` wraps `bool`). `Host.tick` does not emit
   `PageEvent.LocationRequested` because the arena realm does not expose a
   pending-location drain. Layout handler binding and CSS animation deadline
   reports remain arena gaps.
4. **SDK view surface gaps.** `WebView.set_script_loader`,
   `set_document_view`, `history_go`, `drain_dynamic_scripts`,
   `take_pending_navigation`, `set_transition_time_ms`, `take_storage_events`,
   `pump_storage_events` are absent; `set_module_loader`/`set_fetch_handler`
   accept capture-free function pointers; `on_new_window` returns
   `Option<WebView<AllowAllDelegate>>` because Box<dyn ViewDelegate> does not
   exist. The 4 storage/IDB sdk tests and the importmap/deferred-module test
   are not ported (modules/data blocks are skipped by the arena script runner).
5. **Pre-existing lib test gaps.** 13 of the 26 upstream `lib.rs` tests were
   already unported before T178 (tick-detailed mutation flags, CSS animation
   wakeups, SPA fetch/dynamic-chunk test, history_go, pending location,
   dynamic links, script tiers). The host work does not add them.
6. **`ABI_VERSION`.** Remains `1` rather than upstream `3`; host contract
   version is `3`.
