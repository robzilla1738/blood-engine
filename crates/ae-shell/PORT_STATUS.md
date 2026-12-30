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
- T179 baseline note: the original 46-test baseline below is preserved; after
  T179 `blood test crates/ae-shell` is 73 picked / 73 passed / 0 failed / 0
  skipped (see the T179 sections above).
- original baseline: `blood test crates/ae-shell` — 46 picked / 46 passed / 0 failed / 0 skipped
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

## T179 upstream deltas (80d9660b)

Ported from the Rust `ae-shell` / `ae-appkit` changes at `80d9660b` into
Blood (no trait objects/unsafe/stubs):

| Upstream area | Blood file | What landed |
|---|---|---|
| `clipboard.rs` (2 tests) | `clipboard.blood` | OS pasteboard adapter (`/usr/bin/pbcopy`/`pbpaste` via `spawn_stdin`/`Process.run`), `AUX_CLIPBOARD_FILE`, `AUX_CLIPBOARD_ISOLATED`, process-local isolated backing, 512 MiB payload limit; 2 tests ported (isolated round-trip uses a per-process scratch file under `TMPDIR` because Blood has no process-global `OnceLock`). |
| `trace.rs` (4 tests) | `trace.blood` | `aux-engine/trace@1` contract: `TraceIds`, `RedactedUrl`, `RedactedTextMeta`, `RedactedHeadersMeta`, all `TraceEvent` variants, URL/header redaction, JSONL serialization, in-memory and file trace writers; 4 tests ported (explicit `flush` adaptation for no destructors). |
| `cpu_trace.rs` (9 tests) | `cpu_trace.blood` | `aux-engine/cpu-trace@2` collector: wake reasons, fallback reasons/counters, damage report, bounded timing ring, present cadence/on-time/120 Hz miss accounting, input-latency stamps split chrome/page and OS/scripted, refresh override/measured cadence, JSON serializer, flush; 9 tests ported with deterministic timestamp backdating instead of sleeps. |
| `interactive/input_edit.rs` (1 test) | `interactive/input_edit.blood` | `CaretMove` and `ControlEditSession` over `ae.dom.CompositionSession`: caret/selection, select-all, insert/backspace/delete-forward, cut, word/caret movement, marked-text preedit/commit/cancel; 1 test ported. |
| `window_chrome.rs` omnibox (2 tests) + URL/search resolution | `window_chrome.blood` | `ThemeMode`, `OmniboxEditState` (caret, selection, marked text, word jump, line deletes), `OmniboxAction` and `resolve_omnibox_input` (internal pages, URL/scheme refusal, bare-host scheme, IPv4/localhost, DuckDuckGo query encoding); 3 tests ported (`omnibox_editing_supports_selection_caret_and_cut`, `omnibox_word_jump_and_line_delete_handle_urls_and_unicode`, `omnibox_url_vs_search_detection_is_accurate`). Local-path file branch of upstream `resolve_omnibox_input` is omitted because the helper is capability-free. |
| `window_ui.rs` helpers (7 tests) | `window_ui.blood` | `key_code_for` wired into the live key poster, `next_zoom_percent`, `parse_theme_str`/`resolve_initial_theme` (CLI > env > AppKit Appearance), `is_same_document_fragment`, `page_render_dimensions`, `scale_rgba_nearest`, `count_ring_pixels`, `settle_wake_delay`, restored settle constants; 7 tests ported. |
| `viewport_renderer.rs` incremental helpers (1 test) | `viewport_renderer.blood` | `FrameRenderStats`, `PixelRect` geometry/union/overlap, scroll origin/delta quantization, `exposed_scroll_strips`, `coalesce_dirty_rects`, damage-rect conversion; the upstream exposed-strip/coalescing test is ported. |
| `ae-appkit` models/platform | `crates/ae-appkit` | See `ae-appkit/PORT_STATUS.md`: rich events, dead-key IME composer, visibility/wait scheduling, appearance/modifiers/key codes, timestamped events, patch validation, Retina scale, window visibility/appearance/title/About/minimize/close helpers, NSMenu installation; 6 new tests (15 total, matching Rust). |

### Test count

- Rust `ae-shell` at `80d9660b`: **223** test attributes across `src/` and
  `tests/` (plus 15 in `ae-appkit`, 238 total).
- Blood `ae-shell`: **73** active tests, all passing (previous 46 preserved +
  27 new: clipboard 2, trace 4, cpu_trace 9, input_edit 1, omnibox 3,
  window_ui helpers 7, viewport_renderer 1). Rust `ae-appkit`: 15 tests;
  Blood `ae-appkit`: 15 passing.

### Remaining gaps after T179

- **Not ported ae-shell modules**: `chrome_icons.rs`, `host_page.rs`,
  `live_replay.rs` live-journey extensions, `perf_lab_cmd.rs`,
  `window_journey.rs`, and the split `interactive/{a11y,broker,input,input_edit,
  navigation,query,scripts,self_check,tab,tests}.rs` beyond the ported
  `input_edit` model. WebDriver Classic/BiDi server (`ae-shell`/headless
  server), headless Linux Wayland backend changes, browser-kernel sharing
  tests, and the interactive split remain unported because the corresponding
  Blood embed v2 / kernel surfaces are not available.
- **Interactive input/IME/clipboard wiring**: `ControlEditSession`,
  `OmniboxEditState`, `DeadKeyComposer` and `clipboard.blood` are implemented
  and tested but not yet wired into `InteractiveBrowser.type_into_focused` /
  `backspace_in_focused` or the native window key binding path. Interactive
  typing still edits at the end of the focused control (no mid-text caret or
  IME commit through the live session), and `Cmd+C/V/X` do not yet call the
  clipboard adapter from the window pump.
- **Trace/CPU trace wiring**: `SessionTrace` and `CpuTraceCollector` exist
  with schema-complete serializers but the native window pump does not yet
  emit trace records or flush the CPU trace at session end.
- **Incremental ViewportRenderer**: only the pure scroll-strip/dirty-coalescing
  helpers and stats shape are ported; the retained scene/scene-diff/sprite/
  backdrop incremental renderer, `PresentBuffer` sublayer patch presentation,
  and `viewport_renderer.rs`'s retained fast path remain unported.
- **Window chrome/Retina**: the upstream redesigned chrome (themes, find bar,
  context menu, scaled HTML, vector icons, NTP/error/crash/about pages, tab
  overflow layout) is not ported; Blood keeps its existing chrome compositor.
  `OmniboxEditState` is available as a model but the existing chrome still
  renders its older address editing path.
- **AppKit rich pump/menus**: menu installation and window operations are
  compiled on macOS, but the rich event pump and surface lifecycle remain
  unported as detailed in `ae-appkit/PORT_STATUS.md`.

## T179 verification

- `blood check` — ok (workspace)
- `blood lint crates/ae-shell crates/ae-appkit` — exit 0 (0 warnings; advice-
  only findings remain from the new helper modules)
- `blood test crates/ae-shell crates/ae-appkit crates/ae-page crates/ae-testing`
  — see final task report for the exact pass counts on the committed tree.
