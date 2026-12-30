# ae-shell Blood port — status

Blood 0.0.26 edition of `crates/ae-shell` (namespace `ae.shell`). It preserves
the Rust crate's public types, constants, errors, interactive browser behavior,
window chrome, replay journey/telemetry/receipts, native-window receipt maths,
CLI surface, and all ported unit/integration tests where the ported dependencies
expose the required behavior.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | `CRATE_NAME` marker plus shared private formatting/test helpers |
| `src/window_chrome.rs` | `window_chrome.blood` | Complete: constants, `ChromeTab`/`ChromeState`/`ChromeHit`, tab/address geometry, scrollbar thumb/click maths, hit testing, HTML escaping/truncation, address parsing, chrome HTML builder; 7 tests ported |
| `src/live_replay.rs` | `live_replay.blood` | Complete: step verdicts, click/focus/a11y records, isolation/BFCache verdicts, frame statistics/percentile maths, RSS, human/JSON receipts, bounds delta; 7 tests ported |
| `src/interactive/mod.rs` | `interactive/mod.blood` | Complete: `InteractiveBrowser`, process launcher, error display, recorder delegate, frame runtimes, history + BFCache, navigation (http/https/file/POST) with OS TLS entropy for HTTPS document/POST/script loads, focus/tab ring, typing/backspace, selection/copy, scrolling, ticking, resize, OOPIF stitching, a11y crossing paths, realm/partition isolation checks, crash/restart recovery, telemetry, telemetry-derived receipts; 2 tests ported |
| `src/interactive/geometry.rs` | `interactive/geometry.blood` | Complete: `A11yBounds`, layout/paint/hit-test/a11y flattening, DOM serialization, display-list selection highlighting, non-background-pixel count |
| `src/interactive/replay.rs` | `interactive/replay.blood` | Complete: canonical page constants, digest/telemetry/trace types, JSON/summary serializers, eight-step journey driver, cross-surface equivalence test ported (1 test) |
| `src/window_ui.rs` | `window_ui.blood` | Complete: chrome composition, scrollbar overlay, document title, session/tab state, chrome/page click and key routing, address bar editing, navigation/reload, resize, live-window replay driver + receipt; 4 pure unit tests ported |
| `src/main.rs` | `main.blood` | Complete CLI (`open`, `demo-tabs`, `eval`, `snapshot`, `window`, `replay`, default smoke report), tab strip, address-bar file resolution, replay surface parsing; 8 active tests ported (the Rust `window_refuses_honestly_off_macos` test is `cfg(not(all(target_os = "macos", target_arch = "aarch64")))` and is not ported) |
| `tests/chrome_render.rs` | `chrome_render_tests.blood` | All 3 pixel-level chrome tests ported |
| `tests/interactive_input.rs` | `interactive_input_tests.blood` | All 10 tests ported with scripted DOM listeners, trusted click coordinates, `preventDefault` cancellation, and timer/DOM-output synchronization |
| `tests/cli.rs` | `cli_tests.blood` | 4 active tests ported by invoking `shell_run` directly; the two `#[ignore]` macOS WindowServer smoke tests are omitted like their upstream `ignore` |

## Blood adaptations

- **No trait objects / `Arc` / `Rc<RefCell<_>>` / `Box<dyn>`.** `ViewDelegate`
  is a concrete `RecordingDelegate`; shared navigation/crash logs use
  `std.hot` shared boxes; frame maps use a `Vec<(FrameId, FrameRuntime)>`
  (insertion order mirrors the Rust `BTreeMap` order for these frame ids).
  `PathBuf` maps to `str`, `usize` to `u64`, `Instant`/`Timer` to
  `std.time.Timer` + `std.sys.Clock`.
- **Arena DOM integration.** The `ae.js.vm` arena tier installs DOM platform
  wrappers and `Embed` synchronizes the live `RuntimeDomHost` document to/from
  the realm around evaluation, document scripts, timers, and host mouse events.
  Page scripts can listen to trusted clicks, inspect `clientX`/`clientY`, and
  cancel activation with `preventDefault`; `InteractiveBrowser.click_at`
  propagates real dispatch results into focus, checkbox/radio toggling, link
  navigation, and form submission. `Embed.tick` synchronizes timer/rAF DOM
  mutations (for example `textContent` writes) back to the host document.
  Seeded HTTPS navigation and script loads are wired through
  `ae.shell.headless.fetch_*_with_entropy` (see below), and the
  headless-rendered native-window path uses the runtime's layout-query handler.
  Remaining arena/script limits for the `InteractiveBrowser` path: it drives an
  `Embed`-owned realm that syncs through `dom_host_sync_import` without
  layout-box binding or the script `fetch()` bridge, so arbitrary layout-backed
  script geometry/CSSOM reads and script `fetch()` remain gaps there;
  pseudo-element CSSOM, full WAAPI/custom-element upgrade reactions, and full
  child `Window` realms remain arena gaps listed in `ae-js-vm/PORT_STATUS.md`.
- **GC heap telemetry.** The arena tier's `heap_stats` reports the fixed
  reservation with zero committed/collection counters. `MemorySnapshot`
  surfaces the real values; the replay test asserts committed `<=` reserved
  and startup/frame telemetry remain recorded.
- **Native window pump.** Blood has no `Rc<RefCell<Session>>` and the session
  owns a linear kernel (`IsolatedSession`). `window_ui` drives the native
  window with a per-slice loop using the documented `ae.appkit.AppKitFfi`
  selector/`objc_msgSend` bridge shapes (`nextEventMatchingMask:…`,
  `sendEvent:`, `displayIfNeeded`, content-view frame polling) and reuses
  `ae.appkit`'s safe `Window` open/present/posting/close/receipt helpers,
  `classify_raw_event`, and `content_point_to_css`. Event delivery, forwarding,
  resize polling, frame presentation counting, timeout/user-close reasons, and
  receipt formatting match the Rust pump. The stretchy re-present fallback when
  a handler chooses not to present after a resize is omitted (our handlers
  always present).
- **`ae-appkit` dependency.** Added `Dep { name: "ae-appkit", allow_ffi: true }`
  to `package.blood` (the Rust crate had the macOS-only target dependency).
  `main` provides `ae.appkit.AppKitFfi` and `ae.kernel.KernelSandbox.InProcess`
  at the CLI root.
- **`ae-gpu` capability.** Added `Dep { name: "ae-gpu", allow_ffi: true }`
  (plus `allow_ffi: true` on `ae-raster`, `ae-compositor`, and `ae-paint`) so
  the portable `ae.gpu.Device` Metal and Vulkan paths reach their native
  drivers through `ae.gpu.MetalFfi` and `ae.gpu.VulkanFfi`. Interactive
  browser methods, window sessions, and tests that tick or drive the browser
  carry both capabilities and provide both at their roots.
- **Geometry / layout borrows.** `Document.transition_time_ms`,
  `RenderTree.build_scoped_with_options`, and `render_live_document_view`
  require mutable `Document` access in Blood; the port routes those through
  `Embed.with_document_mut` and clones small values where needed. `DisplayListBuilder`
  consumes its `FragmentTree`/`StyleMap`, so live paint passes clones.
- **`Element`/`StyleMap` accessors.** `ComputedStyle` reads clone via
  `.to_owned()`; pointer-events checks use `std.text.eq_ignore_ascii_case`.
- **CLI tests.** The Rust `tests/cli.rs` spawns the compiled binary; the Blood
  port calls `shell_run` directly (same arguments/exit text) because tests run
  in-process. The two `#[ignore]` WindowServer tests are omitted like upstream,
  and the Rust `main.rs` test `window_refuses_honestly_off_macos` is
  `cfg`-excluded on this macOS arm64 host and is not ported.
- **Seeded HTTPS navigation.** `InteractiveBrowser.navigate_to_url`,
  `InteractiveBrowser.navigate` (POST), external classic-script loads, and the
  interactive/native-window/replay entry roots thread `std.sys.Random` so HTTPS
  document, POST, and script fetches draw OS TLS entropy through
  `fetch_document_with_entropy`, `fetch_document_post_with_entropy`, and
  `fetch_script_with_entropy`. Tests and CLI roots provide `std.sys.Random`
  through `std.sys.Host`/`main`; framework-free unseeded helpers remain
  available for callers that cannot hold the capability.

## Verification

- `blood check crates/ae-shell` — ok
- `blood test crates/ae-shell` — 46 picked / 46 passed / 0 failed / 0 skipped
  (`window_chrome` 7, `live_replay` 7, `interactive/mod` 2,
  `interactive/replay` 1, `window_ui` 4, `main` 8, `chrome_render_tests` 3,
  `interactive_input_tests` 10, `cli_tests` 4; the Rust reference has 49 test
  attributes: these 46 active cases plus 2 ignored WindowServer smoke tests and
  the cfg-gated off-macOS test)
- `blood check` (workspace) — ok
- Remaining arena/script limits: `InteractiveBrowser` uses the `Embed` realm
  (no layout-query handler wiring or script `fetch()` bridge yet, so only the
  headless-rendered native-window path has synchronous layout snapshots);
  pseudo-element CSSOM, full WAAPI/custom-element upgrade reactions, and full
  child `Window` realms remain arena gaps; see `ae-js-vm/PORT_STATUS.md`.
