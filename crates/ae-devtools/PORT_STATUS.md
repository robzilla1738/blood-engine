# ae-devtools Blood port — status

This package is the Blood edition of the Rust crate `crates/ae-devtools`,
exposed from namespace `ae.devtools`.

Parity target: Rust upstream `80d9660b`; Blood baseline matched `47e5ce48`.
This task (T193) ports the feasible W3C WebDriver Classic/BiDi server protocol
surface from upstream `src/webdriver/**` without touching the Rust tree or
workspace crates.

## Module mapping

| Rust source | Blood source | Status |
|---|---|---|
| `src/json.rs` | `json.blood` | Complete; crate-private `json::parse` / `json::stringify` are free helpers `json_parse` / `json_stringify` because Blood has no per-file module paths. Exact RFC 8259 grammar, depth cap 64, error messages/offsets, and compact writer preserved. |
| `src/lib.rs` | `lib.blood` | Complete public API (`RuntimeNode`, `DocumentBridge`, `Session`, `SessionError`, protocol constants), all CDP/BiDi commands, `Session.tick` timer/rendering-frame pumping, and `Session.fire_mouse_event` trusted mouse-event dispatch through the realm DOM. |
| `src/lib.rs` `mod tests` (11 tests) | `lib_tests.blood` | All 11 baseline Rust unit tests ported; 11/11 pass. |
| `src/webdriver/mod.rs` | `webdriver.blood` | Complete pure protocol surface: `WebDriverError` and all §6.6 constructors, `SessionTimeouts`, `WindowRect`, `ElementRect`, `CookieRecord`, `WebDriverBackend`, `SessionState`, `WebDriverServerState`, `ELEMENT_KEY`, `SHADOW_KEY`, `base64_encode`. |
| `src/webdriver/classic.rs` | `webdriver.blood` | W3C WebDriver Classic HTTP/JSON router (`webdriver_classic_dispatch`, flat-namespace name for `classic::dispatch`): `/status`, session create/delete/capabilities (alwaysMatch/firstMatch/webSocketUrl), timeouts, navigation/history/title/source, window handles/new/select/close/rect/maximize/minimize/fullscreen, element(s) lookup/active/nested/text/name/attribute/property/css/enabled/selected/rect/click/clear/value, execute sync/async, cookies, screenshot, alert/actions/frame routes, and all W3C status/error envelopes. |
| `src/webdriver/bidi.rs` | `webdriver.blood` | W3C WebDriver BiDi command dispatcher (`webdriver_bidi_dispatch`): JSON envelope/id parsing, `session.status`/`new`/`end`/`subscribe`/`unsubscribe`, `browsingContext.getTree`/`create`/`navigate`/`reload`/`captureScreenshot`, `script.evaluate`/`callFunction`/`getRealms`, subscription-gated event queue, and automatic session creation when no session exists. |
| `src/webdriver/server.rs` | `webdriver.blood` | Byte-level transport adapters: HTTP/1.1 request parser (`webdriver_parse_http_request`, 64 KiB head/16 MiB body limits, Content-Length validation, trailing early data), response renderer (`webdriver_render_http_response`), combined Classic HTTP handler (`webdriver_handle_http`), RFC 6455 accept-key/handshake (`webdriver_websocket_accept`, `webdriver_websocket_handshake`), path session-id extraction (`webdriver_session_id_from_path`), and framed WebSocket router (`WebDriverWsConnection`, `webdriver_ws_process`) reusing `ae.net` `WsDecoder`/`encode_ws_frame`/`websocket_accept_key`. |
| `src/webdriver/tests.rs` (2 tests) | `webdriver_tests.blood` | Both upstream tests ported and adapted to byte-level HTTP/WebSocket transport (Classic HTTP session/elements/cookies/errors and BiDi WebSocket navigate/events/evaluate). Added 7 Blood tests covering transport parser/limits/handshake/helpers, Classic session capabilities/timeouts/window/elements/navigation/script/cookies/errors, BiDi session/domains/subscriptions/auto-create/argument validation, and protocol helpers. 9 webdriver tests pass. |

## Blood adaptations

- **No trait objects (`Box<dyn ...>`)**: `WebDriverBackend` is a generic bound
  `S: WebDriverBackend + std.Storable` on `WebDriverServerState<S>` and the
  dispatch/transport functions. `SessionState` itself is non-generic; each
  session's backend lives in a `std.hot` box handle (`u64`), and every backend
  trait call uses `std.hot.with_box_mut<S, R>` for one mutable borrow. This also
  avoids Blood 0.0.26's generic-place borrow-checker limitation when a session
  collection push and a mutable backend trait call share one function. The
  Rust `BackendFactory` (`Box<dyn FnMut ...>`) becomes a zero-capture
  `fn() -> Result<S, WebDriverError>` pointer.
- **No crate-root re-exports**: `GcConfig` and `GcHeapStats` appear through
  their defining types `ae.gc.GcConfig` / `ae.gc.GcHeapStats` instead of a
  crate-root `pub use`.
- **No `std::error::Error` / `Debug`**: `SessionError`, `RuntimeNode`,
  `JsonError`, `WebDriverError`, `WebDriverTransportError`, and session/state
  types provide `std.Show` equivalents.
- **Flat namespace renames**: upstream `classic::dispatch` / `bidi::dispatch`
  are `webdriver_classic_dispatch` / `webdriver_bidi_dispatch`; private server
  `ParsedRequest` is public `WebDriverHttpRequest`; `HttpResponse` is
  `ae.devtools.HttpResponse`; transport failures are `WebDriverTransportError`;
  frame-router results are `WebDriverWsBatch`. `SessionTimeouts` derives `Copy`.
- **`DocumentBridge`, `DomHost`, and `WebDriverBackend` receivers**: trait
  methods use Blood's `mut r#self: Self` convention. `Session` preserves every
  protocol response shape, including CDP error codes and `BiDi` envelopes.
- **WebSocket reuse**: `ae-devtools` adds an `ae-net` package dependency for
  the existing Blood RFC 6455 codec/handshake helpers instead of duplicating
  frame parsing.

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

## Remaining gaps (exact)

- **Live loopback TCP/WebSocket server**: upstream `webdriver/server.rs` binds
  `TcpListener`, spawns accept/WebSocket threads, and manages `RunningWebDriverServer`/
  `serve_blocking` stop flags. Blood contains no socket/thread orchestration
  here; the host must bind the listener, read chunks, call
  `webdriver_parse_http_request`/`webdriver_handle_http` or
  `webdriver_websocket_handshake` + `webdriver_ws_process`, and write returned
  frames. Request parsing and frame routing limits/rules match upstream.
- **Host `WebDriverBackend` implementations**: no `ae-shell`/`ae-shell-headless`
  `WebDriverBackend` adapter is added in this task (Rust shell/headless crates
  are outside the allowed `crates/ae-devtools/**` boundary). Embedders implement
  the trait over their browser session; `MockBackend` in `webdriver_tests.blood`
  is the reference test host.
- **Session CDP/BiDi protocol splits/updates**: upstream `80d9660b` also split
  `src/lib.rs` into `cdp.rs`/`bidi.rs`/`dom.rs`/`page_runtime.rs`/`network.rs`/
  `accessibility.rs` and expanded `Session` with Page/Target/Accessibility/
  Network/Fetch/Debugger/Emulation/Input domains, `TickReport`, script-tier and
  interrupt hooks, and richer `Session` BiDi browsingContext/script state. Those
  domains depend on newer unported `ae-embed`/`ae-kernel`/`ae-jit`/`ae-js-vm`
  surfaces and would change the existing baseline `Session.cdp`/`Session.bidi`
  expectations; the 11 baseline tests remain unchanged and passing. The new
  WebDriver Classic/BiDi server protocol lives independently in `webdriver.blood`.
- **Rust vs Blood test count**: upstream Rust has 20 tests (8 `tests.rs`, 10
  `tests_dom.rs`, 2 `webdriver/tests.rs`); Blood has 20 tests (11 baseline
  `lib_tests.blood` + 9 `webdriver_tests.blood`) with all 2 upstream WebDriver
  tests ported. The 8 additional upstream CDP/BiDi/DOM protocol tests and the
  `noop_commands_return_explicit_errors` test from `tests_dom.rs` are not
  ported because their Session commands are part of the unported protocol
  split above; Blood's 7 additional WebDriver tests instead cover Classic/BiDi
  server, transport, error envelopes, subscriptions, and session lifecycle.

## Verification

- `blood check crates/ae-devtools` — ok
- `blood test crates/ae-devtools` — 20 picked / 20 passed / 0 failed
- `blood lint crates/ae-devtools` — 0 findings
- `blood check` (workspace) — ok
