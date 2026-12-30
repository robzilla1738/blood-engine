# ae-embed Blood port — status

Blood edition of the Rust crate `crates/ae-embed`, namespace `ae.embed`.

## Modules

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Complete: `ABI_VERSION`, `Embed`, `EmbedError`, `ScriptRunReport`, live-document CDP DOM bridge, script collection, `RuntimeDomHost`↔realm snapshot sync around evaluation/scripts/timers/host events, trusted script load/DOMContentLoaded/window load/click dispatch, canvas pixel transfer, accessibility helpers; all 12 unit tests ported |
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

## Arena DOM and dependency notes

`ae.js.vm.Realm.install_dom` cannot retain the stateful `RuntimeDomHost`
(`ae.dom.Document` holds a GC heap with closure-bearing type ops and is not
`Storable`/`Portable`). `Embed` therefore owns `RuntimeDomHost` directly and
synchronizes snapshots through `ae.runtime.dom_host_sync_import`/`export` around
evaluation, document scripts, timers, and host events:

- Arena `document`/Element/event/CSSOM/canvas/DOMParser/Selection/customElements
  wrappers are installed. Scripts mutate the live tree, and `Embed.cdp` `DOM.*`
  commands read the synchronized host document.
- `Embed.run_document_scripts` scans the live document, runs classic scripts in
  tree order, executes named-window publication and load handlers, fires trusted
  `DOMContentLoaded` + window `load`, and exports all resulting tree, style,
  shadow-root, form-state, and canvas updates. Modules/data blocks and missing
  external sources are still skipped/reported by the shared script runner.
- `Embed.eval_js` and `Embed.cdp` surround `Runtime.evaluate`/other CDP commands
  with snapshot import/export; `Embed.tick` does the same around timers and
  animation frames.
- `Embed.fire_mouse_event` dispatches a trusted `MouseEvent` (clientX/clientY/
  button) into realm listeners, honors `preventDefault`, and exports listener
  mutations.
- Remaining gaps: shell render still uses `ae.runtime.WindowProxy` directly;
  `Embed` does not wire the runtime's stateful `script_fetch` queue or install a
  `FetchHost`, so script `fetch()` in an `Embed` page requires the embedder to
  install a stateless transport via `Realm.set_fetch_handler` (or
  `WindowProxy.set_fetch_handler_fn`); layout-backed synchronous geometry/CSSOM
  cascade reads inside script and full custom-element upgrade/WAAPI remain
  arena gaps; no headed OS window; `Realm.heap_stats` reports the arena tier's
  fixed 32 GiB reservation and zero collection counters, independent of
  `GcConfig`.

Ported tests exercise the live tree through scripted pages, `Embed.with_document_mut`,
`Embed.document`, and the CDP DOM bridge; the script/event tests assert real
listener dispatch, trusted events, cancellation, inline handlers, and onload
style mutation.

## Verification

- `blood check crates/ae-embed` — ok
- `blood test crates/ae-embed` — 25 picked / 25 passed / 0 failed / 0 skipped
  (20 local `ae.embed` tests: `lib.blood` 12, `sdk.blood` 6, `json.blood` 2;
  plus 5 transitive dependency tests from `ae-embed-ffi` and `ae-shell` when
  run through this package query)
- `blood check` (workspace) — ok
- `blood lint crates/ae-embed/{lib,json,sdk}.blood` — exits 0 (advice-only notes)
