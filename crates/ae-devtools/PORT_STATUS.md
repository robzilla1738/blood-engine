# ae-devtools Blood port — status

This package is the Blood edition of the Rust crate `crates/ae-devtools`,
exposed from namespace `ae.devtools`.

## Module mapping

| Rust source | Blood source | Status |
|---|---|---|
| `src/json.rs` | `json.blood` | Complete; crate-private `json::parse` / `json::stringify` are free helpers `json_parse` / `json_stringify` because Blood has no per-file module paths. Exact RFC 8259 grammar, depth cap 64, error messages/offsets, and compact writer preserved. |
| `src/lib.rs` | `lib.blood` | Complete public API (`RuntimeNode`, `DocumentBridge`, `Session`, `SessionError`, protocol constants), all CDP/BiDi commands, `Session.tick` timer/rendering-frame pumping, and `Session.fire_mouse_event` trusted mouse-event dispatch through the realm DOM. |
| `src/lib.rs` `mod tests` (11 tests) | `lib_tests.blood` | All 11 Rust unit tests ported; 11/11 pass. |

## Blood adaptations

- **No trait objects (`Box<dyn ...>`)**: `Session` carries the optional
  `DocumentBridge` as type parameter `B` with default `NoDocument`.
  `Session.new` / `Session.with_gc_config` return `Session<NoDocument>`;
  `Session.attach_document` consumes the session and returns `Session<C>` with
  the attached bridge. `Session.install_dom` takes a generic
  `H: ae.js.vm.DomHost` and installs the arena DOM platform wrappers alongside
  it; `Session.fire_mouse_event` dispatches a trusted `MouseEvent` to realm
  listeners (with clientX/clientY/button) and reports the cancellation result.
- **No crate-root re-exports**: `GcConfig` and `GcHeapStats` appear through
  their defining types `ae.gc.GcConfig` / `ae.gc.GcHeapStats` instead of a
  crate-root `pub use`.
- **No `std::error::Error` / `Debug`**: `SessionError`, `RuntimeNode`,
  `JsonError`, and `Json` provide `std.Show` equivalents.
- **`DocumentBridge` and `DomHost` receivers**: trait methods use Blood's
  `mut r#self: Self` convention. `Session` preserves every protocol response
  shape, including CDP error codes and `BiDi` envelopes.

## Blood dependency notes

- **DOM host synchronization:** `Session` does not own `RuntimeDomHost`; the
  realm owns an arena DOM snapshot. `Embed` and `WindowProxy` synchronize host
  snapshots around evaluation and events through
  `ae.runtime.dom_host_sync_import`/`export`. A caller using `Session` directly
  after `install_dom` operates on the realm's arena document; callers that need
  the runtime host tree should use `Embed`/`WindowProxy` or perform the snapshot
  sync themselves.
- **Unbound identifier `ReferenceError`**: the Blood arena tier's
  `Interp.get_prop_by_key` returns `Ok(undefined)` for missing properties, so
  its `get_name` path resolves an unbound bare identifier such as `nope` as
  `undefined` instead of throwing `ReferenceError`. Before delegating an
  evaluation, `Session.evaluate` / `Session.run_script` check a bare
  identifier against `Interp.resolve_binding` and the global object's own
  properties and report the ECMAScript `ReferenceError` when neither exists.
  Compound expressions reading missing globals (for example `missingVar + 1`)
  still ride the arena tier's missing-property behavior; fixing that belongs in
  `ae.js.vm`.

## Verification

- `blood check crates/ae-devtools` — ok
- `blood test crates/ae-devtools` — 11 picked / 11 passed / 0 failed
- `blood lint crates/ae-devtools` — 0 findings
- `blood check` (workspace) — ok
