# ae-runtime Blood port — module status

This package is the Blood edition of the Rust crate `crates/ae-runtime`
(namespace `ae.runtime`). It preserves the public DOM host, event loop, classic
script preparation, Web Storage runtime, document view/CSSOM geometry glue,
layout-tree projection, replaced content, SVG text/effects, and selector/style
projection on top of the ported `ae-dom`, `ae-layout`, `ae-render-tree`,
`ae-style`, `ae-text`, `ae-storage`, `ae-url`, `ae-xml`, and `ae-css` packages.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `lib_tests.blood` | Event loop, window proxy, Web Storage host, rendering update glue, public constants, `WindowProxy.set_fetch_handler_fn`, `fire_trusted_dom_event`, trusted `DOMContentLoaded`/`load` dispatch, script/event/timer snapshot sync, bare-identifier `ReferenceError` guard, body `onload` fallback; storage/event-loop/JS-global tests ported. |
| `src/event_loop.rs` | `event_loop.blood` | `PumpTurn`, `PumpReport`, `EventLoop.pump`/timer driver; ported tests in `lib_tests.blood`. |
| `src/storage.rs` | `storage.blood`, `storage_tests.blood` | Complete Web Storage runtime, context/traversable ownership, revisioned events, UTF-16 quota handling; storage tests ported. T257 adds `LocalStorageBackend` (`memory`/`from_partition`/`with_process`/`process_info`), `WebStorageRuntime.from_backend`, `local_process_info`, `process_handle`/`set_process_info`, `sync`, `route_databases` with a copyable `DatabaseTransport` queue and `database_send`/`database_receive`/`database_awaiting`, and `close_context` (adaptation: concrete handle instead of `Box<dyn>`, no function pointers in hot cells). |
| `src/scripts.rs` | `scripts.blood` | Classic script collection/preparation, defer/async/module skipping, dynamic drain, fuel, live `document.currentScript` stack, trusted script load/error dispatch, `pending_script_sources` for loader-driven dynamic externals; scripted `dynamic_scripts_tests.blood` and host-visible tests pass. |
| `src/dom.rs` snapshot bridge | `dom_sync.blood`, `dom_sync_tests.blood` | Host↔realm snapshot import/export, shadow-root/canvas/form/stylesheet/selection sync, minimal child reconciliation, and nested-frame `contentDocument`/`contentWindow.document` bridge helpers (`install_nested_frame_documents`, `frame_document_html`); 9 scripted end-to-end tests cover mutation, host-import, trusted events, shadow roots, forms, load events, fetch handler pointer, canvas pixels, and frame document mutation. |
| `src/fetch.rs` bridge | `script_fetch.blood` | Host-driven `window.fetch()` queue for the arena realm: normalizes `Request` fields and headers into pending requests, settles them through `Response` objects with URL/status/headers/body/redirected state, and rejects transport errors with `TypeError`; wired into the headless renderer via `NetLoader.fetch_for_script`. |
| `src/dom.rs` | `dom.blood` | `RuntimeDomHost` and all `DomHost` methods, handle packing, XML import, style invalidation, shared nested documents/overrides. |
| `src/dom/hit_test.rs` | `dom/hit_testing.blood` | `DocumentView`, `OfflineView`, `FileDocumentView` (with configurable CSS viewport), CSSOM boxes/metrics, hit testing, intersection clip, and one-pass layout snapshot helpers. |
| `src/dom.rs` layout host bridge | `layout_host.blood`, `layout_host_tests.blood` | Stateless `ae.js.vm.Realm` layout-query handler backed by per-node `std.hot` boxes, one host layout pass per evaluation boundary, hit-test/geometry/CSSOM/font queries, and runtime viewport/font-check glue; layout handler tests cover scripted geometry, offsets, styles, viewport, closed-shadow retargeting, cross-evaluation DOM sync, font checks, and `document.fonts.ready` layout settlement. |
| `src/dom/layout_tree.rs` (+ `controls.rs`, `table_boxes.rs`) | `dom/layout_tree.blood`, `dom/layout_tree/controls.blood`, `dom/layout_tree/table_boxes.blood`, `layout_tree_tests.blood` | Box-tree projection, generated content, run-in fixup, controls, table fixup; all 34 integration tests ported. |
| `src/dom/replaced.rs` | `dom/replaced.blood` | Image sniff/decode, data URLs, intrinsic sizing and `ReplacedElement`; all 16 unit tests ported. |
| `src/dom/selectors.rs` | `dom/selectors.blood` | Selector query adapter over `ae-style`/`ae-css`; unit tests ported. |
| `src/dom/style_element.rs` | `dom/style_element.blood` | Live `ae.dom.Document` element projection onto `ae.style.Element`; unit tests ported. |
| `src/dom/stylesheets.rs`, `src/dom/stylesheets/imports.rs` | `dom/stylesheets.blood`, `dom/stylesheets/imports.blood` | Stylesheet collection, loader abstraction, media, imports, color profiles; tests ported plus `color_profile_sources` and `apply_color_profiles_from_bytes` for capability-holding loaders (`@color-profile` ICC bytes are prefetched by `ae-shell-headless` and applied to `color(--name ...)` uses). |
| `src/dom/svg.rs`, `src/dom/svg/effects.rs`, `src/dom/svg/text.rs` | `dom/svg.blood`, `dom/svg/effects.blood`, `dom/svg/text.blood` | SVG geometry attributes, viewports, paint/effects, text run placement. |
| `tests/*.rs` | `*_tests.blood` | Layout tree integration suite ported directly; scripted DOM bridge/sync flow covered in `dom_sync_tests.blood` and `dynamic_scripts_tests.blood`; range/hit-test/client-rect/custom-element/focus/SPA/forms/shadow suites retain host-level assertions isolating runtime document algorithms while the JS wrappers are covered in `ae-js-vm/dom_tests.blood`. |

## Blood adaptations and dependency gaps

1. **No trait objects / shared `Rc<RefCell<...>>`.** Blood 0.0.26 has no
   `Box<dyn DocumentView>`, `Arc<Stylesheet>`, or `Rc<RefCell<...>>`. `ae.dom.Document`
   owns a `GcHeap` containing function-pointer type ops and is therefore affine
   (not `Storable`/`Portable`): it cannot live in `std.hot`/`Shared`. The runtime
   therefore owns documents directly in `RuntimeDomHost.shared.documents` and
   exposes a copyable index token `DocumentRef` plus callback-style shared access
   (`WindowProxy.document()` returns `Option<view Document>`,
   `RuntimeDomHost.with_primary_document[_mut]` run closures over the tree).
   Views use the concrete `RuntimeView` enum (`Offline`/`File`) instead of
   `Rc<dyn DocumentView>`; `AdoptedSheetMap` is a concrete wrapper over
   `Map<Option<NodeSlot>, Vec<Stylesheet>>`.
2. **`ae.js.vm` arena host model and snapshot bridge.** Blood 0.0.26 cannot
   store a `DomHost` trait object or `std.hot` box holding `ae.dom.Document`
   (`ae.gc.GcHeap` carries closure-bearing type ops, so `Document` is neither
   `Storable` nor `Portable`). `WindowProxy` therefore owns `RuntimeDomHost`
   directly and uses `dom_sync.blood` to import the host tree into the realm's
   arena DOM before script/event execution and export mutations back afterward.
   The realm installs the full arena DOM platform (`document`, Element/Node
   wrappers, events, forms, CSSOM inline/sheets, canvas 2D, DOMParser, Range/
   Selection, MutationObserver, shadow roots, and the `customElements`
   registry/lifecycle) through `Realm.install_dom`/`install_dom_standalone`.
   `WindowProxy.eval`,
   `run_due_timers`, `update_rendering`, script collection/drain/load/error
   paths, host trust events, and `fire_trusted_dom_content_loaded_and_load`
   synchronize snapshots; canvas pixels, shadow roots, and Selection ranges
   transfer into/out of the host document. `install_script_fetch_bridge` /
   `script_fetch_pending` / `settle_script_fetch` provide the stateful
   host-driven `fetch()` transport (the headless loader drains and settles the
   queue), while `set_fetch_handler_fn` remains available for a stateless
   pointer. `pending_script_sources` exposes queued external classic script
   `src` values for loader-driven dynamic scripts. `RuntimeView.OfflineWithFonts`/
   `FileWithFonts` carry a host load-set font collection for layout; the runtime
   installs it when `document.fonts.ready` is pending, binds host layout
   `offset*`/rect metrics into the realm before settlement, and exports
   `listStyleImage`/`display` animation samples onto the host document.
   Nested frame `contentDocument`/`contentWindow.document` access and
   serialization back to the renderer are provided by
   `install_nested_frame_documents`/`frame_document_html` over arena
   `DOMParser` child documents; the bridge does not expose the full child
   `Window` API or child-realm script execution during parent evaluation.
   Synchronous layout-backed reads now use the merged
   `ae.js.vm.Realm.set_layout_handler` API: `WindowProxy` builds a layout
   snapshot from one host `DocumentView` pass before script/event/timer/frame
   evaluations that mention geometry, hit testing, CSSOM, viewport, or font
   APIs. Because the VM handler is a stateless function pointer, each
   `Element`/`Document` realm node is bound to an opaque `std.hot`
   `LayoutHostBox` handle; the query's own handle identifies the snapshot entry
   and real host handles are translated on export. Static scripted
   `getBoundingClientRect`/`offset*`/`client*`, `getComputedStyle`,
   `elementFromPoint`/`elementsFromPoint` (including closed-shadow retargeting
   after a prior evaluation), viewport metrics, `document.fonts.check` family
   checks, and `document.fonts.ready` settlement work end-to-end.
   `Element.scrollTop`/`scrollLeft` offsets are canonically stored on the
   backing `ae.dom.Document` scroll map, reflected through DOM snapshot
   `scroll_left`/`scroll_top` fields, and mirrored after DOM export onto
   private carrier attributes on the primary document
   (`data-ae-internal-scroll-left/top`) so cloned render documents (whose
   `clone_document` drops `html_hooks`) observe them. DOM sync filters the
   carrier attributes from script snapshots and `RuntimeDomHost`
   `inner_html`/`outer_html`/shadow-root HTML strip them from host-visible
   serialization; raw `ae.dom.Document.outer_html` still contains them because
   the kernel uses the serialized change as its repaint trigger. `LayoutArena`
   reads the canonical document map with the carrier-attribute fallback for
   cloned documents and projects offsets onto `Fragment.scrollport` for paint;
   `LayoutQuery.ViewportSize` reads the live document box viewport. Window
   scroll offsets sync from the realm into the host document scroll offset and
   back on import. Remaining host seam gaps: mutations made and then read
   inside one script evaluation observe the snapshot taken before that
   evaluation (the next host sync/evaluation refreshes it); smooth scrolling,
   scrollbar painting, and wheel/pointer scroll routing are absent; scripts
   using `Element.animate` /
   `listStyleImage` keep the VM animation fallback rather than the layout
   handler so paused animation sampling stays live; `FontCheck` is a family /
   generic availability check rather than full glyph-coverage shaping;
   pseudo-element CSSOM is not wired end-to-end (the runtime snapshot records
   `::before`/`::after` style entries, but the VM `getComputedStyle` ignores
   its `pseudoElt` argument); stateful
   `ConsoleHost`/`WebStorageHost` callbacks and transition/animation event
   dispatch into JS remain; see
   `ae-js-vm/PORT_STATUS.md` for the full platform gap list.
3. **`DocumentRef` API shape.** Rust `Rc<RefCell<Document>>` borrow guards are
   replaced by the index token and callback/`view` accessors above;
   `WindowProxy.attach_nested_document` takes ownership of the child `Document`.

4. **Explicit hot-box lifecycle release.** Blood `std.hot` handles have no
   implicit destructor, so `RuntimeDomHost.release_hot_boxes`/`close` and
   `WindowProxy.release` explicitly drop layout snapshot (`LayoutHostBox`),
   style-invalidation and console boxes, and `ae.dom.Document.close` releases a
   document's GC heap cells and slot-allocator box. `ae-shell-headless` closes
   temporary parse documents, taken live documents, and windows around each
   render so repeated reftest renders in one process do not exhaust the
   65,536-slot process table (the former `std.hot.box_new_shared` trap in
   `css-color`). `dom_sync` also mirrors focus state between realm and host so
   scripted `element.focus()` / `blur()` drive host `:focus`/`:focus-within`
   styling.
4. **Trait receiver and companion-function syntax.** Inherent Rust `impl` blocks
   are Blood companion functions (`Type.method(...)`); trait methods use
   `mut r#self: Self` receivers; shared mutable runtime state that is `Storable`
   (Web Storage state, style invalidation flags, console buffer) lives in
   `std.hot` generation-tagged boxes.
5. **No `unsafe`, no stubs.** All behavior is implemented in Blood using the
   ported dependencies; gaps caused by missing dependency APIs are stated here
   and in module comments rather than hidden behind placeholders.

6. **`:has-slotted` projection guard.** The `ae-style` matcher now implements
   CSS Shadow 1 §3.2.5 flattened-assignment semantics (bare `:has-slotted`
   requires at least one flattened assigned node; functional
   `:has-slotted(list)` requires both an assigned node and every flattened
   assigned node to match), and `ae-render-tree` flattening follows
   `SlotAssignments.any_flattened`, so style-sheet resolution no longer needs a
   workaround. The runtime still projects selector-query candidates whose
   selector list mentions `:has-slotted` with `StyleElement.new_guarded`
   (unassigned slots report a non-`slot` tag name); assigned slots keep normal
   matching, and `dom/selectors.blood` covers renaming/reprojection.

## Verification status

- `blood check crates/ae-runtime` — ok
- T229 scroll persistence/events slice (source target `80d9660b`):
  `blood check crates/ae-runtime` ok; `blood test crates/ae-runtime` — 251
  picked / 251 passed / 0 failed (added 3 `layout_host_tests.blood` tests for
  window scroll offsets/queued events/host paint state, element scroll
  persistence and carrier-attribute filtering, and queued coalesced element
  scroll events; upstream Rust `crates/ae-runtime` has 428 `#[test]`
  declarations).
- `blood test crates/ae-runtime` — 239 picked / 239 passed / 0 failed / 0
  skipped (T214 scroll-state follow-up: added nested-scrollport carrier
  attributes, `LayoutArena` scroll projection, live document viewport in
  `LayoutQuery.ViewportSize`, and host `set_element_scroll_offset`; full
  T214 rerun recorded in the task report) (all 224 non-scratch Rust reference test functions are represented;
  the `zz_scratch::dump_run_in` debug helper is omitted, 9 added Blood tests
  cover scripted DOM sync/bridge flows including nested-frame document access,
  and 6 layout handler tests cover synchronous scripted geometry, hit testing,
  CSSOM styles, viewport, closed-shadow retargeting, cross-evaluation DOM sync,
  font checks, and font-ready layout settlement; layout/replaced/selector/
  style/stylesheet/SVG suites are ported directly)
- `blood check` (workspace) — ok
- `blood lint crates/ae-runtime` — advisory/warning suggestions only (mostly
  needless string-literal clones and minor style advice); no lint errors

## T231 SVG vector and SMIL handler

- Added `dom/svg_vector.blood`: copies inline `<svg>` subtrees containing
  vector shapes (or SMIL animation) into `ae.layout.SvgNode` trees with
  computed CSS presentation/transform properties and SMIL overrides, then
  routes them through `collect_svg_node_draws_with_stats`. `<text>` subtrees
  remain on the legacy text path. Legacy rect rendering now honors element
  `opacity` alongside `fill-opacity`.
- Added `dom/svg_smil.blood`: samples `<animate>`, `<set>`, and
  `<animateTransform>` at the document SMIL timeline (`smil_sample_at`),
  including from/to/by/values, numeric/color/transform interpolation, additive
  transform stacking, freeze/remove, and `has_pending_smil_work` /
  `smil_sample_changed_since` timeline queries; `svg_smil_tests.blood` adds 4
  sampler tests.
- Remaining SMIL gaps: syncbase/event begin values, keyTimes/keySplines,
  repeat/durEnd, animateMotion, and layout-tree root width/height projection
  (`dom/layout_tree.blood` is owned by T229, deliberately untouched); SMIL
  overrides are not yet applied to the legacy text path.


## T247 nested frame viewport metrics and scroll-aware geometry

- `RuntimeDomHost.nested_frame_layouts` lays out every attached nested frame
  document in its frame's content viewport (computed from the parent iframe
  fragment border/padding box) and exposes per-element box metrics in tree
  order; `install_nested_frame_documents` injects viewport/client/scroll
  accessors and clamps/persists child scroll offsets onto the internal carrier
  attributes. `WindowProxy.set_document_html` imports those carrier attributes
  into the canonical element scroll map so child paint/scroll state survives
  the DOM sync round trip.
- `ae-render-tree` resolves viewport-relative lengths against the cascade media
  viewport so child-frame `vw`/`vh` metrics and layout match the frame box.
- `layout_host_refresh` records containing scrollport elements, translates the
  snapshot by document scroll while restoring fixed boxes, and applies live
  scroll offsets to `getBoundingClientRect`/`getClientRects`/hit tests in the
  same evaluation (scroll port updates mutate the box payload).
- Added `dom_host_sync_import_layout`/`dom_host_sync_export_layout` for embedders
  that drive a realm directly; `ae-embed` uses them when an eval references
  layout APIs.
- Verification: `blood test crates/ae-runtime --timeout 180` passes (266 local
  tests); combined `ae-layout ae-paint ae-raster ae-runtime` 1,081 passed;
  shell `cssom_view` 6/6, `ae-embed` 100/100.
- Remaining gaps (exact): child-frame metric injection is a JS shim over
  DOMParser child documents rather than a second host layout snapshot, so child
  DOM mutations made after the initial metrics are not re-measured during the
  same evaluation; layout snapshot still refreshes only at evaluation
  boundaries for host-side mutations; scroll offsets beyond the JS-clamped
  values are not re-clamped in snapshots.


## T258 runtime fetch bridge updates

- `script_fetch.blood`'s installed bridge now handles `AbortController`
  (pre-aborted fetch rejects immediately; aborting a queued fetch rejects with
  `AbortError`, removes the queue entry, and filters it when the host drains),
  exposes response bodies through the VM `ReadableStream` reader, wraps
  `XMLHttpRequest` over the same queued fetch transport
  (open/setRequestHeader/send/abort/status/headers/responseText/load/error
  events), and provides `navigator.sendBeacon` with a 64 KiB budget. The
  native arena `XMLHttpRequest` remains installed for direct VM use; page
  bridge tests are in `ae-page/tests_integration.blood`.
- Remaining: the page XHR wrapper does not implement timeout/upload-progress or
  synchronous requests; response bodies are delivered to the VM as one chunk;
  abort cannot cancel an already-started host socket; `blood test
  crates/ae-runtime --timeout 180` -> 256 passed, 0 failed, 0 skipped.

## T254 typed ComputedStyle migration
Runtime layout-tree style construction/access migrated to typed `PropertyMap`/
`PropertyIdSet`/`CssomColorTokens`; all runtime tests pass. Also fixed a
pre-existing `Document.transition_time_ms` unsigned-underflow clamp.

## T257 storage backend/route slice

- `blood test crates/ae-runtime --timeout 60` — 257 picked / 257 passed / 0 failed / 0 skipped.
- Added `LocalStorageBackend`, `WebStorageRuntime.from_backend`, `route_databases` (`DatabaseTransport.memory`/`queue_event`/`sent_count`/`last_sent_page`), `database_send`/`database_receive`/`database_awaiting`, `close_context`, `local_process_info`, `process_handle`, `set_process_info`, and `sync`; per-write durable persistence is driven by `ae-embed` after each JS mutation because `std.hot` cells cannot hold function pointers/trait objects.
