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
| `src/interactive/mod.rs` | `interactive/mod.blood` | Complete: `InteractiveBrowser`, process launcher, error display, recorder delegate, frame runtimes, history + BFCache, navigation (http/https/file/POST), focus/tab ring, typing/backspace, selection/copy, scrolling, ticking, resize, OOPIF stitching, a11y crossing paths, realm/partition isolation checks, crash/restart recovery, telemetry, telemetry-derived receipts; 2 tests ported |
| `src/interactive/geometry.rs` | `interactive/geometry.blood` | Complete: `A11yBounds`, layout/paint/hit-test/a11y flattening, DOM serialization, display-list selection highlighting, non-background-pixel count |
| `src/interactive/replay.rs` | `interactive/replay.blood` | Complete: canonical page constants, digest/telemetry/trace types, JSON/summary serializers, eight-step journey driver, cross-surface equivalence test ported |
| `src/window_ui.rs` | `window_ui.blood` | Complete: chrome composition, scrollbar overlay, document title, session/tab state, chrome/page click and key routing, address bar editing, navigation/reload, resize, live-window replay driver + receipt; 4 pure unit tests ported |
| `src/main.rs` | `main.blood` | Complete CLI (`open`, `demo-tabs`, `eval`, `snapshot`, `window`, `replay`, default smoke report), tab strip, address-bar file resolution, replay surface parsing; 8 tests ported |
| `tests/chrome_render.rs` | `chrome_render_tests.blood` | All 3 pixel-level chrome tests ported |
| `tests/interactive_input.rs` | `interactive_input_tests.blood` | All 10 tests ported (adapted where the VM gap blocks JS listeners) |
| `tests/cli.rs` | `cli_tests.blood` | 4 active tests ported by invoking `shell_run` directly; the two `#[ignore]` macOS WindowServer smoke tests are omitted like their upstream `ignore` |

## Blood adaptations

- **No trait objects / `Arc` / `Rc<RefCell<_>>` / `Box<dyn>`.** `ViewDelegate`
  is a concrete `RecordingDelegate`; shared navigation/crash logs use
  `std.hot` shared boxes; frame maps use a `Vec<(FrameId, FrameRuntime)>`
  (insertion order mirrors the Rust `BTreeMap` order for these frame ids).
  `PathBuf` maps to `str`, `usize` to `u64`, `Instant`/`Timer` to
  `std.time.Timer` + `std.sys.Clock`.
- **`ae.js.vm` arena tier gaps.** The arena VM has no DOM platform objects,
  `window` alias, or host DOM event dispatch; `Embed.fire_mouse_event` reports
  `EmbedError.Session`. `InteractiveBrowser.click_at` treats that documented
  gap as a non-canceled event so host-side focus, checkbox/radio toggling,
  link resolution, and form submission still run. Realm-isolation probes use
  `globalThis.__rootSecret`/`globalThis.__childSecret` instead of `window.*`
  (same global object; `window` is not installed in `ae.devtools.Session`'s
  realm). Test pages that relied on JS DOM listeners are adapted:
  - authoritative click/link/checkbox/scroll/typing/form/GET/POST/tick flows
    are exercised end-to-end;
  - `preventDefault` listener cancellation and JS listener observation cannot
    be observed and are documented in the adapted test;
  - the tick test uses `globalThis.ticks` and checks it through
    `evaluate_in_frame` instead of writing `document.getElementById(...)`;
    the host DOM output path remains covered by the selection/editing tests.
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
  the portable `ae.gpu.Device` Metal path reaches the native driver through
  `ae.gpu.MetalFfi`. Interactive browser methods, window sessions, and tests
  that tick or drive the browser carry the capability and provide
  `ae.gpu.MetalFfi` at their roots.
- **Geometry / layout borrows.** `Document.transition_time_ms`,
  `RenderTree.build_scoped_with_options`, and `render_live_document_view`
  require mutable `Document` access in Blood; the port routes those through
  `Embed.with_document_mut` and clones small values where needed. `DisplayListBuilder`
  consumes its `FragmentTree`/`StyleMap`, so live paint passes clones.
- **`Element`/`StyleMap` accessors.** `ComputedStyle` reads clone via
  `.to_owned()`; pointer-events checks use `std.text.eq_ignore_ascii_case`.
- **CLI tests.** The Rust `tests/cli.rs` spawns the compiled binary; the Blood
  port calls `shell_run` directly (same arguments/exit text) because tests run
  in-process. The two `#[ignore]` WindowServer tests are omitted.

## Verification

- `blood check crates/ae-shell` — ok
- `blood test crates/ae-shell` — all ported tests pass
- `blood check` (workspace) — ok
