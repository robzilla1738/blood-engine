# ae-embed Blood port — status

Blood edition of the Rust crate `crates/ae-embed`, namespace `ae.embed`.

## Modules

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Complete: `ABI_VERSION`, `Embed`, `EmbedError`, `ScriptRunReport`, live-document CDP DOM bridge, script collection, snapshot sync, accessibility helpers; all 12 unit tests ported |
| `src/json.rs` | `json.blood` | Complete: no-depth-cap RFC 8259 reader, string writer, and stringifier; both unit tests ported |
| `src/sdk.rs` | `sdk.blood` | Complete: `HostSurface`, `EngineConfig`, `Engine`, `PartitionSpec`, `StoragePartition`, `ViewDelegate`, `AllowAllDelegate`, `WebView`, and agent accessors; all 6 unit tests ported |

## Deliberate Blood adaptations

- **No `Rc<RefCell<Document>>` / `DocumentBridge` sharing:** `Embed` owns
  `ae.runtime.RuntimeDomHost` directly. Because Blood cannot share that affine
  document with an attached `ae.devtools.DocumentBridge`, `Embed.cdp` answers
  the CDP `DOM.*` commands (`DOM.getDocument`, `DOM.querySelector`,
  `DOM.querySelectorAll`, `DOM.getOuterHTML`, `DOM.setAttributeValue`,
  `DOM.removeNode`, `DOM.requestChildNodes`) from the live host with the same
  JSON-RPC shapes and error codes as `ae-devtools`, and delegates every other
  CDP command (including `Runtime.evaluate`) to
  `ae.devtools.Session<NoDocument>`.
- **`DOM.requestChildNodes`:** the response is emitted, but `Embed` exposes no
  `take_events` API in Rust either; the CDP `DOM.setChildNodes` notification is
  not queued in the delegated session.
- **No trait objects:** `ViewDelegate` is a trait bound; `WebView<D:
  ViewDelegate>` stores the concrete delegate, and `StoragePartition.create_view`
  is generic over `D`. `WebView.embed_mut` is replaced by
  `WebView.with_embed_mut(body)` because Blood 0.0.26 has no mutable-reference
  return type.
- **No crate-root re-exports:** the Rust `pub use ae_agent::{..}` and
  `pub use ae_devtools::{GcConfig, GcHeapStats}` re-exports are absent in
  Blood; callers use `ae.agent.*` and `ae.gc.*` directly. `ae-gc` is declared
  as a direct dependency for the `GcConfig` / `GcHeapStats` signatures.
- **`HostSurface.detect_or_headless` needs `std.sys.Env`** because
  `ae.sandbox.display_server` reads the display environment in Blood.
- **`viewport` parameters use `ae.agent.NodeBounds`** (the Blood `ViewportRect`
  alias is an empty shim whose `.new` returns `NodeBounds`).

## Known dependency gaps (ae-js-vm arena tier)

Per `blood-engine/crates/ae-js-vm/PORT_STATUS.md`, the arena VM does not install a
`document` global, DOM wrappers, or host DOM event dispatch:

- Scripts that touch `document.*` cannot run; `Embed.evaluate`/runtime
  evaluation covers pure ECMAScript (`1+2`, bindings, arrays, exceptions).
- `Embed.run_document_scripts` still scans the live document, executes classic
  scripts in tree order, and runs the `WINDOW_NAMED_ELEMENTS` and
  `WINDOW_LOAD_SCRIPT` helpers; the load helper records one explicit realm
  error because `document` is absent. Module/data-block scripts and missing
  external sources are still counted/reported.
- `Embed.fire_mouse_event` delegates to `ae.devtools.Session.fire_mouse_event`,
  which reports the documented host error instead of dispatching listeners.
- `Realm.heap_stats` reports the arena tier's fixed 32 GiB reservation and zero
  collection counters, independent of `GcConfig`.

Ported tests exercise the live tree through `Embed.with_document_mut`,
`Embed.document`, and the CDP DOM bridge where the Rust tests used
`document.*` in JavaScript, and assert the explicit host-error behavior for
host clicks and the window load helper.

## Verification

- `blood check crates/ae-embed` — ok
- `blood test crates/ae-embed` — 20 picked / 20 passed / 0 failed
- `blood check` (workspace) — ok
- `blood lint crates/ae-embed/{lib,json,sdk}.blood` — exits 0 (advice-only notes)
