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
| `src/lib.rs` | `lib.blood`, `lib_tests.blood` | Event loop, window proxy, Web Storage host, rendering update glue, public constants; storage/event-loop/JS-global tests ported. JS-DOM tests adapted in host tests because of the `ae.js.vm` arena gap. |
| `src/event_loop.rs` | `event_loop.blood` | `PumpTurn`, `PumpReport`, `EventLoop.pump`/timer driver; ported tests in `lib_tests.blood`. |
| `src/storage.rs` | `storage.blood`, `storage_tests.blood` | Complete Web Storage runtime, context/traversable ownership, revisioned events, UTF-16 quota handling; storage tests ported. |
| `src/scripts.rs` | `scripts.blood` | Classic script collection/preparation, defer/async/module skipping, dynamic drain, fuel; tests adapted to host-visible document state. |
| `src/dom.rs` | `dom.blood` | `RuntimeDomHost` and all `DomHost` methods, handle packing, XML import, style invalidation, shared nested documents/overrides. |
| `src/dom/hit_test.rs` | `dom/hit_test.blood` | `DocumentView`, `OfflineView`, `FileDocumentView`, CSSOM boxes/metrics, hit testing, intersection clip. |
| `src/dom/layout_tree.rs` (+ `controls.rs`, `table_boxes.rs`) | `dom/layout_tree.blood`, `dom/layout_tree/controls.blood`, `dom/layout_tree/table_boxes.blood`, `layout_tree_tests.blood` | Box-tree projection, generated content, run-in fixup, controls, table fixup; all 34 integration tests ported. |
| `src/dom/replaced.rs` | `dom/replaced.blood` | Image sniff/decode, data URLs, intrinsic sizing and `ReplacedElement`; all 16 unit tests ported. |
| `src/dom/selectors.rs` | `dom/selectors.blood` | Selector query adapter over `ae-style`/`ae-css`; unit tests ported. |
| `src/dom/style_element.rs` | `dom/style_element.blood` | Live `ae.dom.Document` element projection onto `ae.style.Element`; unit tests ported. |
| `src/dom/stylesheets.rs`, `src/dom/stylesheets/imports.rs` | `dom/stylesheets.blood`, `dom/stylesheets/imports.blood` | Stylesheet collection, loader abstraction, media, imports, color profiles; tests ported. |
| `src/dom/svg.rs`, `src/dom/svg/effects.rs`, `src/dom/svg/text.rs` | `dom/svg.blood`, `dom/svg/effects.blood`, `dom/svg/text.blood` | SVG geometry attributes, viewports, paint/effects, text run placement. |
| `tests/*.rs` | `*_tests.blood` | Layout tree integration suite ported directly; DOM/range/hit-test/client-rect/custom-element/focus/script/SPA suites adapted to host-level document assertions where the arena VM lacks DOM platform objects. |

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
2. **`ae.js.vm` arena host gap.** The Blood VM does not retain an installed
   `DomHost`, `ConsoleHost`, `WebStorageHost`, or `FetchHost`; it does not expose
   `fire_dom_content_loaded_and_window_load`, `fire_dom_load`,
   `fire_transition_event*`, `fire_animation_event`, `has_pending_animation_frames`,
   or `flush_details_toggles`. `RuntimeDomHost` still implements every `DomHost`
   method faithfully and is driven directly by embedders/tests; `WindowProxy`
   keeps the real document, style pass, timers, animation frames, and URL base.
   Script-visible DOM globals (`document`, `Element`, events, custom elements,
   MutationObserver, Selection, Range, forms, CSSOM JS objects, `localStorage`
   JS objects) are unavailable inside `Realm.eval` until `ae.js.vm` wires hosts.
   `WindowProxy.fire_*` transition/load hooks are host-side no-ops that maintain
   document state without invoking JS callbacks; the arena VM also has no console
   capture hook (`console_records` reads the host buffer).
3. **`DocumentRef` API shape.** Rust `Rc<RefCell<Document>>` borrow guards are
   replaced by the index token and callback/`view` accessors above;
   `WindowProxy.attach_nested_document` takes ownership of the child `Document`.
4. **Trait receiver and companion-function syntax.** Inherent Rust `impl` blocks
   are Blood companion functions (`Type.method(...)`); trait methods use
   `mut r#self: Self` receivers; shared mutable runtime state that is `Storable`
   (Web Storage state, style invalidation flags, console buffer) lives in
   `std.hot` generation-tagged boxes.
5. **No `unsafe`, no stubs.** All behavior is implemented in Blood using the
   ported dependencies; gaps caused by missing dependency APIs are stated here
   and in module comments rather than hidden behind placeholders.

6. **`:has-slotted` matcher workaround.** The current Blood `ae-style`
   matcher accepts a `<slot>` with no flattened assignments for `:has-slotted`
   (and the functional form's empty-assignment case). Because this task may not
   edit `ae-style`, selector queries whose list mentions `:has-slotted` project
   with `StyleElement.new_guarded`, which makes an unassigned slot's tag name
   fail the matcher's `tag_name() == "slot"` check. Assigned slots keep normal
   matching; the upstream matcher bug remains for style-sheet resolution.

## Verification status

- `blood check crates/ae-runtime` — ok
- `blood test crates/ae-runtime` — 224 picked / 224 passed (all Rust
  unit/integration test titles ported; VM-gap suites assert host-level
  equivalents as described above)
- `blood check` (workspace) — ok
- `blood lint crates/ae-runtime` — advisory/warning suggestions only (mostly
  needless string-literal clones and minor style advice); no lint errors
