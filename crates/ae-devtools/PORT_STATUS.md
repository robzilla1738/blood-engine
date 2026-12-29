# ae-devtools Blood port — status

This package is the Blood edition of the Rust crate `crates/ae-devtools`,
exposed from namespace `ae.devtools`.

## Module mapping

| Rust source | Blood source | Status |
|---|---|---|
| `src/json.rs` | `json.blood` | Complete; crate-private `json::parse` / `json::stringify` are free helpers `json_parse` / `json_stringify` because Blood has no per-file module paths. Exact RFC 8259 grammar, depth cap 64, error messages/offsets, and compact writer preserved. |
| `src/lib.rs` | `lib.blood` | Complete public API (`RuntimeNode`, `DocumentBridge`, `Session`, `SessionError`, protocol constants) and all CDP/BiDi commands. |
| `src/lib.rs` `mod tests` (11 tests) | `lib_tests.blood` | All 11 Rust unit tests ported; 11/11 pass. |

## Blood adaptations

- **No trait objects (`Box<dyn ...>`)**: `Session` carries the optional
  `DocumentBridge` as type parameter `B` with default `NoDocument`.
  `Session.new` / `Session.with_gc_config` return `Session<NoDocument>`;
  `Session.attach_document` consumes the session and returns `Session<C>` with
  the attached bridge. `Session.install_dom` takes a generic
  `H: ae.js.vm.DomHost`.
- **No crate-root re-exports**: `GcConfig` and `GcHeapStats` appear through
  their defining types `ae.gc.GcConfig` / `ae.gc.GcHeapStats` instead of a
  crate-root `pub use`.
- **No `std::error::Error` / `Debug`**: `SessionError`, `RuntimeNode`,
  `JsonError`, and `Json` provide `std.Show` equivalents.
- **`DocumentBridge` and `DomHost` receivers**: trait methods use Blood's
  `mut r#self: Self` convention. `Session` preserves every protocol response
  shape, including CDP error codes and `BiDi` envelopes.

## Deliberate dependency gaps (`ae.js.vm` arena tier)

- **`Session.fire_mouse_event`**: the Blood `ae.js.vm` port does not expose
  host DOM mouse-event dispatch (`Realm.fire_dom_mouse_event` is an arena gap;
  `install_dom` records `dom_installed` and does not retain a host). Rather than
  silently dropping events, `Session.fire_mouse_event` returns an explicit
  `SessionError.Realm(VmError.Host(...))` (or "no DOM host installed" when no
  DOM was installed).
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
