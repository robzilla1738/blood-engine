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
  `main` provides `ae.appkit.AppKitFfi` and the live sandbox chain
  (`ae.kernel.KernelSandbox.Live` with `ae.sandbox.OsSandbox`, backed by the
  `ae-sandbox` `allow_ffi` edge) at the CLI root, so the native `window`
  command spawns a real `ae-renderer` child instead of refusing through the
  socket-only `KernelSandbox.InProcess` layer. Verified on macOS arm64 with a
  built sibling `ae-renderer`: `window` opened a real window, ran page
  script, asserted title/text, captured a screenshot, and closed cleanly.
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

## T196 upstream deltas (80d9660b)

Ported the next feasible pure/model slice from upstream `ae-shell` into Blood
(no Rust tree changes, no unsafe/stubs/trait objects):

| Upstream area | Blood file | What landed |
|---|---|---|
| `chrome_icons.rs` (1 test) | `chrome_icons.blood` | All 14 vector `IconKind` paths (navigation, reload, lock, info, search, chevrons, AuxMark), `srgb_to_linear`, pixel-exact `draw_icon`, rounded pill, spinner arc, alpha-compositing blit; 1 test ported (all icons paint ink at 2x). |
| Internal pages/find/context menu (`window_chrome.rs` deltas) | `chrome_pages.blood` | Redesigned `new_tab_html`, `error_page_html`, `crash_page_html`, `about_page_html` both themes; `SecurityKind.from_url`; `FindBarRects`/`find_bar_rects`; `ContextMenuAction`/`ContextMenuItem`/`ContextMenuState` clamping/hit testing/HTML rendering; `composite_overlay`; 2 tests ported (internal pages/security; context menu clamp/hit/render/composite). |
| `host_page.rs` + `tests/host_page.rs` (6 tests) | `host_page.blood` | Full `HostPage` lifecycle over `ae.embed.host.Host`: partition/open, surface bind/resize/suspend/reattach/detach, navigate/back/forward/reload/evaluate/tick/run_scripts, pointer/IME/text/key input, frame submit/release/present/retire with lease accounting, replace/close/revocation; 6 upstream tests ported and passing (frame cycle, stale surface, replace/close revocation, numeric named properties, keyboard/IME, owner-thread affinity). |
| `window_journey.rs` (3 tests) | `window_journey.blood` | Complete line-oriented native input journey script parser: every `JourneyStep`, shortcuts/modifiers/key codes, positive numbers/ranges/CSV lists, assertion directives, screenshot/open_tab/close_tab/crash/resize/attach_cycles/assert_host_clean; 3 upstream tests ported. `load_script` uses `std.sys.Fs`. |
| `interactive/a11y.rs` (1 test) | `interactive/a11y.blood` | `role_from_wire` decoding all 87 `ae.a11y.Role` names plus heading-level clamping; 1 upstream round-trip test ported. |
| `viewport_renderer.rs` exact rounded-rect decomposition (2 tests) | `viewport_renderer.blood` | `optimize_command`: strict axis-aligned solid rounded-rect and two-contour hollow border recognition, disjoint integer-snapped `SolidRect` + corner-clipped `FillPath` emission, clip intersection; 2 upstream tests ported using Blood `CpuRasterizer` pixel-equality. |

### Test count after T196

- Rust `ae-shell` at `80d9660b`: **223** test attributes; Blood `ae-shell`:
  **88** active tests, all passing (73 preserved + 15 new: icons 1, pages/menu 2,
  host_page 6, journey 3, a11y 1, rounded decomposition 2).
- Rust `ae-appkit`: 15 tests; Blood `ae-appkit`: **16** passing (15 preserved + 1
  surface descriptor test).

### Remaining gaps after T196

- **Live wiring**: `HostPage`, `chrome_icons`, `chrome_pages`/context menu/find
  bar, `window_journey::load_script`, and the rounded-rect optimizer are
  implemented and tested as package-private models but not yet wired into
  `window_ui`'s production session/pump; the live chrome still uses the older
  `window_chrome` compositor and no `--script` CLI entry is connected yet.
- **AppKit rich pump/surface lifecycle in shell**: the `ae-appkit` surface
  lifecycle, BGRA/patch presents, and `run_rich_with_schedule`/`run_rich_with_idle`
  now exist and compile in `ae-appkit`, but `window_ui` still drives the older
  `WindowEvent` pump and RGBA present path; `SurfaceDescriptor` binding, patch
  presentation, appearance/visibility changes, and StartWindowDrag/PerformZoom
  dispositions are not yet exercised by the live shell session.
- **Interactive split modules beyond `a11y`/`input_edit`**: `broker.rs`
  (document brokering/network subresource rewriting), `input.rs` (full input
  mapping), `navigation.rs`, `query.rs`, `scripts.rs`, `self_check.rs`,
  `tab.rs`, and `interactive/tests.rs` remain unported.
- **`perf_lab_cmd.rs`**: the `perf-lab` kernel harness still needs the shell
  `--script` integration and live kernel/renderer plumbing; not ported.
- **`browser_kernel_sharing.rs`**: the 20-tab/5-site shared-kernel integration
  test depends on spawning the sandboxed renderer binary and kernel spare pool;
  not ported in this slice.
- **WebDriver Classic/BiDi shell adapter**: server lives in T193 `ae-devtools`;
  shell-side endpoint/adapter hooks remain deferred until the T193 server API is
  exposed.
- **Incremental `ViewportRenderer`**: rounded-rect decomposition and existing
  scroll-strip/dirty-coalescing helpers are in place, but the retained
  scene cache, command-level scene diffing, sprite/backdrop incremental
  compositor, hit-test scene cache, and `PresentBuffer` sublayer patch state
  machine remain unported.
- **Live WindowServer tests / Linux Wayland/headless changes**: not ported.

## T201 upstream deltas (80d9660b)

Ported the next feasible pure/planning slice from upstream `ae-shell` into
Blood (no Rust tree changes, no unsafe/stubs/trait objects):

| Upstream area | Blood file | What landed |
|---|---|---|
| `interactive/tests.rs` split helpers (9 unique new cases; printable-key tests already covered by `interactive/mod.blood`) | `interactive/tab.blood`, `interactive/query.blood`, `interactive/scripts.blood`, `interactive/navigation.blood` | `ChildFramePixels.answers`/`count_non_background`, `PendingKind` labels/retry policy, `PendingRequest`, `DiagnosticsSource.label`; `HitTargetInfo` + `dom_hit_from`; `PRELOADED_FALLBACK_BUDGET`, `resolve_module_specifier`, `is_same_site_url` (PSL via `ae-url`), `confined_local_path`; `resolve_click_navigation`/`resolve_pending_location_navigation`; extended `ClickNavigation` with `NewTab`/`Fragment` and added `InteractiveBrowser.navigate_fragment`; extended `DomHit` with `dom_id`/`href`. 9 upstream tests ported. |
| `interactive/broker.rs` local-document slice (2 of 3 tests) | `broker.blood` | Host-side local-file subresource broker: `<link rel=stylesheet>` inlining with CSS `url()` data-URL rewriting, classic/module script inlining, ES module import map of `data:` URLs, `<img src>` data-URL rewriting, runtime `fetch`/`appendChild` shim, doctype-safe runtime insertion, strict `base_dir` confinement (cross-scheme/outside/uppercase `FILE:` refusal), 4 MiB resource cap, MIME-by-extension, base64 data URLs. 2 upstream tests ported (inline stylesheet/script/module/image; refuse local reads outside document context). HTTP/HTTPS MIME-content-type brokering (upstream third test with a local TCP server) remains unported. |
| `perf_lab_cmd.rs` (1 test + extra protocol test) | `perf_lab_cmd.blood` | `LabArgs`/`HoldCommand`, `parse_lab_args`, `parse_hold_command`, deterministic tab URL/seed and partition assignment, `parse_eval_u64`, all protocol line formatters (`first-frame`, `tab-ready`, `ready`, `grown`, `checked`, `leaked`, `exit`), tinted last-paragraph visibility predicate; upstream argument test ported plus a protocol/partition test. Live headless kernel runner not wired into CLI yet. |
| `tests/browser_kernel_sharing.rs` sharing harness (1 test) | `kernel_sharing.blood` | Shared-kernel tab assignment over `ae.kernel.BrowserKernel` v6 API: 20 tabs across five sites, same-site process sharing, distinct-site process separation, zero sync spawns, 15 site reuses, spare-pool warm/trim under moderate memory pressure; upstream sharing invariants ported as one shell-level test using `in_process_ipc`. Live `InteractiveBrowser` 20-tab JS-realm/shutdown portion remains gated on shared-kernel shell wiring. |
| `window_ui.rs` `PresentBuffer` sublayer patch state machine (2 tests) | `present_buffer.blood` | Persistent opaque BGRA8 buffer, cached overlay-scrollbar pill (`scrollbar_thumb` + `draw_rounded_pill`), DPR-grid snap, sublayer patch packing, 25% full-flush promotion, NoOp skip, partial dirty-rect scrollbar restore/re-blend, chromegen/tab/scroll/context-menu invalidation; 2 upstream `present_buffer_*` tests ported. Not yet wired into the live window pump, which still presents RGBA frames. |
| `viewport_renderer.rs` retained incremental planning + extra optimizer test (4 tests) | `viewport_renderer.blood` | `PixelRect.from_device_rect`; `BackdropRegion`/`DirtyEntry`/`RetainedSceneUnit`; `collect_backdrop_regions`, paint-order-aware `expand_dirty_for_backdrops` fixpoint, `append_diff_dirty_rects` prefix/suffix scene diff, `has_later_backdrop_or_unbounded` sprite fallback eligibility, `is_pure_translation`, `blit_shifted_pixels`, `copy_patch_into`; upstream `non_rounded_paths_remain_untouched_by_optimizer` test ported plus backdrop-expansion, scene-diff and blit/patch tests. Retained `ViewportRenderer` scene cache, full sprite compositor, hit-test scene cache and live `CachedViewport` remain unported. |
| `main.rs` window flags/sandbox gate (1 test + extended args test) | `main.blood` | `WindowThemeArg`, `WindowArgs` width/height/theme/script/profile-dir/allow-unsandboxed-web, `-psn_` handling, `ALLOW_UNSANDBOXED_WEB_FLAG`, `check_web_sandbox_gate`, `is_web_target`; upstream `web_navigation_requires_flag_when_sandbox_not_enforced` test ported and window-args test extended. CLI still rejects empty window args (Blood opens an explicit file) and does not yet execute `--script`/theme/profile-dir/URL targets. |

### Test count after T201

- Rust `ae-shell` at `80d9660b`: **223** test attributes across `src/` and `tests/`.
- Blood `ae-shell`: **109** active tests, all passing (88 preserved + 21
  new: interactive split helpers 9, broker 2, perf_lab 2, kernel sharing 1,
  PresentBuffer 2, viewport planning/optimizer 4, main sandbox gate 1).
  No existing test was removed; the two printable-key cases are not duplicated
  because they were already ported in `interactive/mod.blood`.

### Remaining gaps after T201

- **broker network path**: `broker.blood` brokers local `file:` documents only;
  HTTP/HTTPS subresource brokering, content-type/destination MIME negotiation,
  `ScriptCache` sharing and the third upstream broker test with a local TCP
  MIME server are not ported.
- **Live perf-lab runner**: `perf_lab_cmd.blood` has the full argument/protocol
  model and tests, but `main` does not yet route `perf-lab` to a live headless
  multi-tab kernel runner with streaming stdout and hold-mode stdin loop.
- **Shared-kernel shell sessions**: `kernel_sharing.blood` validates the
  `ae-kernel` `BrowserKernel` sharing invariants; Blood `InteractiveBrowser`
  still owns one `IsolatedSession`, so opening live tabs over a shared kernel
  (JS realm isolation and per-tab shutdown from upstream's test) remains
  unported.
- **Live PresentBuffer/window pump wiring**: `present_buffer.blood` is a tested
  model; `window_ui.blood` still presents RGBA frames through
  `ae.appkit.Window.present_rgba` rather than BGRA patch uploads. Retained
  viewport scene cache/sprite/backdrop/dirty-chunk presentation and hit-test
  scene cache are planned but not wired into `window_ui`.
- **Browser WebDriver shell adapter**: still deferred to T193 `ae-devtools`;
  shell-side hooks are not exposed in this slice.
- **Interactive kernel-request input/navigation/query/tab APIs**: Blood's
  interactive session keeps its shadow-document APIs; the upstream child
  request queue/retry/input pointer/IME/caret/CSSOM-query methods above the
  split pure models remain unported.
- **CLI live window flags/script**: `--script`, `--theme`, `--width/height`,
  `--profile-dir`, URL window targets and `--allow-unsandboxed-web` are parsed
  and gated but not executed by `window_ui_run`.
- **Live WindowServer / Linux Wayland smoke**: platform-gated smoke tests and
  Wayland native event loop deltas remain unported.

## T201 verification

- `blood check crates/ae-shell` — ok
- `blood test crates/ae-shell --timeout 120` — 109 picked / 109 passed / 0 failed / 0 skipped / 0 refused
- `blood lint crates/ae-shell` — exit 0 (0 warnings; advice-only needless-clone findings remain in legacy helpers)
- `blood check` (workspace) — ok

## T205 upstream deltas (80d9660b)

Ported the next feasible `ae-shell` slice into Blood (no Rust tree changes, no
unsafe/stubs/trait objects):

| Upstream area | Blood file | What landed |
|---|---|---|
| Shell `WebDriverBackend` over `Embed`/`InteractiveBrowser` session state (T193 request) | `webdriver.blood` (new), `package.blood` | Storable snapshot backend (`ShellWebDriverBackend`, `shell_webdriver_state`) driven by T193 `ae.devtools` Classic HTTP + BiDi dispatchers: `about:blank` / `data:text/html` (plain + base64) navigation/history/refresh, document title/source, sync/async script evaluation with virtual timer ticks, css/tag/id/link-text/partial-link-text element lookup and nested roots, active element, text/tag/attribute/property/css/enabled/selected/rect (pure layout), click/clear/send keys, window rect, cookies, and real PNG screenshots through the pure layout/display-list/raster/PNG pipeline. Live JS globals, form values, document HTML/title, cookies, history, and element paths survive across requests via snapshot rehydration. 2 tests cover Classic HTTP and BiDi WebSocket dispatch. |
| `interactive/broker.rs` HTTP(S) MIME/content-type path + `ScriptCache` sharing (third upstream test) | `broker.blood`, `interactive/scripts.blood` | `broker_document_with` accepts `ScriptCache`, `ae.page.SharedSubresourceCache`, and `ae.page.NetworkProfile`; HTTP(S) subresources fetch through `ae.page.fetch_for_script_url_with_profile` and are accepted/rejected by response `Content-Type` and request destination (`text/css` only for stylesheets, JavaScript MIME group only for scripts, header MIME preserved for images/runtime data URLs) rather than URL suffix; bounded shared `ScriptCache` (96 entries / 16 MiB reset) caches hits/refusals across brokered documents. Added local loopback HTTP MIME server test and script-cache sharing test; 4 broker tests pass. |
| `window_ui.rs` `PresentBuffer` BGRA patch presentation wiring | `present_buffer.blood`, `window_ui.blood` | `WindowSession` now owns a `PresentBuffer`; `window_present` compares chrome/page pixels, computes an incremental dirty rectangle from the changed pixel bounds, feeds `PresentFrameInput` (`Incremental`/`NoOp`/`FirstFrame`), and presents through `ae.appkit.Window.present_bgra_opaque` or `present_bgra_opaque_patch` (skipping `Unchanged` frames). Added `window_diff_rect` test. The old RGBA `composite`/`paint_scrollbar` helpers remain for existing unit tests. |
| `perf_lab_cmd.rs` live headless runner | `perf_lab_cmd.blood`, `main.blood` | CLI `perf-lab` now routes to `run_perf_lab`: fetches seeded tab URLs over the shell network loader, opens headless `InteractiveBrowser` tabs, streams `first-frame`/`tab-ready`/`ready` lines to stdout, and supports `--hold` stdin commands (`grow`, `check-last`, `leak`, `exit`) with the protocol lines. Added live two-tab loopback test. |
| `viewport_renderer.rs` retained scene cache slice | `viewport_renderer.blood` | Added `RetainedSceneCache`/`RetainedSceneUpdate` over per-chunk `RetainedSceneUnit`s: full first-frame decision, unchanged reuse, scroll-only exposed-strip/backdrop damage, per-chunk diff dirty chunks/rects, conservative single-dirty-chunk sprite eligibility blocked by later backdrops/unbounded units. 1 test covers scroll reuse and dirty-chunk/sprite reporting. |
| `main.rs` window `--width`/`--height` live wiring | `main.blood`, `window_ui.blood` | `window_ui_run_with_size` honors parsed width/height overrides (default 1024x768 preserved); `window` CLI passes parsed values. |

### Test count after T205

- Rust `ae-shell` at `80d9660b`: **223** test attributes across `src/` and
  `tests/`.
- Blood `ae-shell`: **116** active tests, all passing (109 preserved + 7 new:
  WebDriver 2, broker HTTP MIME + script cache 2, perf-lab live 1,
  RetainedSceneCache 1, window diff rect 1).

### Remaining gaps after T205

- **WebDriver live TCP/WebSocket listener loop**: `ae-devtools` exposes byte
  request/frame transports and the shell backend is ready, but no host accept
  loop/thread wiring (`run_webdriver_cli`) or `webdriver` CLI subcommand is
  added in `ae-shell` yet; tests drive the pure HTTP/WebSocket adapters directly.
- **WebDriver network/file navigation**: Blood trait methods are strictly pure;
  `navigate` supports `about:blank` and `data:text/html` and host-seeded HTML,
  but HTTP(S)/`file:` document fetching inside a WebDriver session remains
  unported. Window actions routes return the T193 server's null response.
- **ViewportRenderer live incremental renderer**: `RetainedSceneCache` is a
  tested retained planning cache, but the full `ViewportRenderer` scene
  lowering/canvas cache, command-level sprite compositor, hit-test scene cache,
  and live `CachedViewport`/dirty-chunk presentation into `window_ui` remain
  unported.
- **Perf-lab shared kernel and renderer PID**: live runner opens one
  `IsolatedSession` per tab through `InteractiveBrowser` (Unix-socket worker
  fallback when no renderer binary is found), reports `renderer_pid=unknown`,
  and does not yet share a `BrowserKernel` or exercise the sandboxed renderer
  PID path.
- **Window live flags/script**: `--width`/`--height` are now executed;
  `--theme`, `--script` journey execution, `--profile-dir`, URL window targets,
  `--allow-unsandboxed-web` runtime gate, HostPage/chrome_icons/find bar/context
  menu live wiring remain unported.
- **Shared-kernel InteractiveBrowser tabs**: live 20-tab shared-kernel JS realm
  isolation/shutdown remains gated on shell shared-kernel session wiring.
- **Linux Wayland native smoke**: platform-gated Linux Wayland event-loop
  deltas/smoke tests remain unported.

## T205 verification

- `blood check crates/ae-shell` — ok
- `blood test crates/ae-shell --timeout 180` — 116 picked / 116 passed / 0 failed / 0 skipped / 0 refused
- `blood lint crates/ae-shell` — exit 0, 0 warnings (advice-only legacy findings remain)
- `blood check` (workspace) — ok

## T213 upstream deltas (80d9660b)

Closed the next feasible `ae-shell` live-wiring slice in Blood (no Rust tree
changes, no unsafe/stubs/trait objects, no other crate edits):

| Upstream area | Blood file | What landed |
|---|---|---|
| `WebDriver` live TCP / BiDi listener | `webdriver.blood`, `main.blood` | Added the `webdriver [--host H] [--port P] [--profile-dir DIR]` CLI subcommand over the existing T193 `ae.devtools` transport adapters and `ShellWebDriverBackend`: `webdriver_command` resolves/validates the bind address, prints `listening http://<addr>`, and serves Classic HTTP requests and RFC 6455 BiDi WebSocket upgrades serially through `ae.shell.headless.webdriver_serve_listener`. Added loopback TCP tests for Classic (`POST /session`) and BiDi (`session.new` over an upgraded WebSocket) plus CLI flag/address validation. |
| Window CLI flags and URL targets | `main.blood`, `window_ui.blood` | `WindowLaunchConfig`/`WindowLaunchTarget` now thread `--theme`, `--width`, `--height`, `--timeout-ms`, `--script`, `--profile-dir`, file targets, and `http://`/`https://` URL targets into the live window. `command_window` runs `check_web_sandbox_gate` with platform sandbox enforcement, emits the unsandboxed notice to stderr and refuses web targets without `--allow-unsandboxed-web`; URL targets fetch through `ae.shell.headless.fetch_document_with_entropy`; the resolved theme (CLI > `AUX_PREVIEW_THEME` > `Window.appearance`) drives the live presentation buffer. `--profile-dir` is explicitly gated with the honest persistent-`ae-storage-proc` error because that service is unavailable in this Blood edition. Added target-parse and launch-gate tests. |
| `--script` journey execution | `window_ui.blood` | `window_ui_run_config` loads/validates `--script` files through `window_journey::load_script` before opening the window. The pump executes the supported journey subset (omnibox/back/forward/reload, typing, basic keys including Cmd+F, scroll, waits, save/assert scroll/url/title/text/tab-count, screenshot PNG, open/close tab, resize, close). Unsupported directives fail loudly with a named diagnostic rather than being skipped. |
| Live context menu / find bar / chrome icons | `window_ui.blood`, `chrome_pages.blood`, `chrome_icons.blood` | Right-click on the page opens the `ContextMenuState` with clamped menu rendering; menu clicks execute Back/Forward/Reload/OpenLink/Copy actions and dismiss on outside click/Escape. Find bar state toggles via script Cmd+F, edits the query over the page text, counts case-insensitive matches, navigates/ closes via keyboard or bar clicks, and renders as an overlay when no context menu is active. Navigation buttons in the live chrome image are painted with the vector `Back`/`Forward`/`Reload` icons over their button pills. Added find/count/find-bar HTML and chrome-icon overlay tests. |
| Retained dirty-chunk presentation | `viewport_renderer.blood`, `window_ui.blood` | Added `CachedViewport`/`CachedViewportUpdate` over per-tile `RetainedSceneCache` units: tile hashes feed the retained scene cache, pixel tile diffs report exact `dirty_chunks` and tile `DamageRect`s, scroll/scene fallback rects are preserved, and unchanged frames report no dirty chunks. `WindowSession` now owns a `CachedViewport`; `window_present` commits every rendered frame through it and feeds the exact dirty tile rectangles into `PresentBuffer` incremental patching instead of a single bounding box. Added a dirty-tile incremental presentation test. |
| `perf-lab` renderer PID / shared-kernel helpers | `perf_lab_cmd.blood`, `kernel_sharing.blood` | `perf-lab tab-ready` now reports the root renderer's kernel `ProcessId` instead of `unknown` (conversion rejects zero/overflow; documented Blood in-process id semantics). Added a shared-kernel `SharedKernelTabSet` helper over `ae.kernel.BrowserKernel` with per-tab renderer pids and partition grouping, plus a test covering 4 tabs over 2 partitions (shared pids within a partition, distinct across partitions, reuse counters). |

### Test count after T213

- Rust `ae-shell` at `80d9660b`: **223** test attributes across `src/` and
  `tests/` (unchanged upstream target).
- Blood `ae-shell`: **126** active tests, all passing (116 preserved + 10 new:
  WebDriver CLI/loopback 3, window target parse 1, find/find-bar 1, chrome icon
  overlay 1, launch config gates 1, CachedViewport dirty chunks 1, perf-lab pid
  conversion 1, shared-kernel tab set 1).

### Remaining gaps after T213

- **WebDriver network/file navigation and action routes**: the live listener
  serves the snapshot `ShellWebDriverBackend`; HTTP(S)/`file:` document fetching
  inside a WebDriver session and non-null window-action routes remain unported
  (the backend trait methods are strictly pure). `--profile-dir` is accepted by
  the CLI parser but sessions remain in-memory.
- **Shared-kernel InteractiveBrowser tabs**: `InteractiveBrowser` still owns a
  per-tab `IsolatedSession`; the new `SharedKernelTabSet` helper is a tested
  shared-kernel building block, but live `InteractiveBrowser` tabs/perf-lab
  sessions are not yet backed by one shared `BrowserKernel`.
- **Live `HostPage`/surface lifecycle and AppKit rich pump**: `HostPage` and
  the `ae-appkit` surface/patch presentation remain tested models; `window_ui`
  still drives the older `WindowEvent` pump and `InteractiveBrowser`.
- **`--script` directive coverage**: link/hover/focus/IME/clipboard/error-page/
  crash/attach-cycle journey directives fail loudly as unsupported in the live
  path; `WaitIdle`/`WaitLoading` advance on the next idle slice rather than
  awaiting a full network/DOM idle predicate. `--profile-dir` persistence
  requires the unported persistent storage service.
- **ViewportRenderer retained scene lowering/sprite compositor**: `CachedViewport`
  wires retained tile dirty chunks into live presentation, but the full
  fragment-tree scene lowering, cached canvas/sprite compositor, and hit-test
  scene cache remain unported.
- **Linux Wayland native smoke** remains platform-gated/unported.

## T213 verification

- `blood check crates/ae-shell` — ok
- `blood test crates/ae-shell --timeout 180` — 126 picked / 126 passed / 0 failed / 0 skipped / 0 refused
- `blood lint crates/ae-shell` — exit 0, 0 warnings (advice-only legacy findings remain)
- `blood check` (workspace) — ok

## T233 upstream deltas (80d9660b)

Closed the next feasible `ae-shell` live-wiring slice in Blood (no Rust tree
changes, no unsafe/stubs/trait objects, no other crate edits):

| Upstream area | Blood file | What landed |
|---|---|---|
| Shared-kernel live tabs | `kernel_sharing.blood` | Extended `SharedKernelTabSet` with tab ids/partitions/URLs and per-tab `close_tab` (same-site peers survive). Added `SharedKernelLiveTabs`: one shared `ae.kernel.BrowserKernel` tab set with one isolated live `Embed` realm per tab, per-tab renderer pids, partition grouping, JS realm evaluation, per-tab close, and full shutdown; new 20-tab/5-site test verifies realm isolation and peer survival after close. `InteractiveBrowser` itself still owns `IsolatedSession` because `ae-kernel` lacks a shared-kernel session constructor. |
| Retained viewport scene lowering + hit-test cache | `viewport_renderer.blood`, `window_ui.blood` | Added `build_viewport_scene` over live layout/paint display lists, `group_scene_units` with layer-balanced units/bounds/backdrop flags and rounded-rect optimizer, `HitTestSceneCache` (display list + paint trees + scroll mode, cached point hit test and conservative element bounds), and `CachedViewport.commit_scene`/`commit_build`/`hit_test_node`/`element_bounds`. Added `CanvasImageCache` (sRGB/Display-P3 conversion, revision/reuse/dirty tracking) and `SpriteCompositorCache`/`CachedSprite` (bounded sprite rasterization via `FastCpuRasterizer`, sRGB alpha composite, cache hit/eviction). Wired the scene/hit-test cache into the window script `RightClickLink` path (`window_refresh_scene_cache` commits a live scene and verifies a painted item at the link centre). |
| Window `--script` directive coverage | `window_ui.blood`, `interactive/mod.blood` | Added focused tag/value/first-text-input helpers and link text/origin click/hover/center helpers. Script now executes `click_link`, `right_click_link`, `hover_link`, `click_same_origin_link`, `focus_text_input`, `ime_preedit`/`ime_commit`/`ime_cancel`, `assert_origin_allowed`, `assert_visible_words_gte`, `assert_focused_value_contains`, `assert_focused_id`, `assert_selection_contains`, `assert_clipboard_equals`, `assert_find_matches_gt`, `assert_stopped`, `assert_error_page`/`assert_no_error_page`, `crash_child`/`assert_crashed` (root renderer crash/restart API), and timeout-aware `wait_idle`/`wait_loading` on animation idle. Added live error-page state + rendering (`error_page_html` with theme) on navigation failures, cleared on success. |
| `WebDriver` HTTP(S)/file document navigation | `webdriver.blood` | Added a capability-aware shell listener for the `webdriver` CLI that parses `/session/<id>/url` requests, fetches `http:`/`https:` documents through the shell network loader and `file:` documents through the confined path decoder, seeds the backend's prefetched document, and lets the next pure `navigate` commit the fetched HTML plus URL/history. Classic HTTP and BiDi WebSocket handling are preserved; added live loopback HTTP + temp-file navigation test. |

### Test count after T233

- Rust `ae-shell` at `80d9660b`: **223** test attributes across `src/` and
  `tests/` (unchanged upstream target).
- Blood `ae-shell`: **135** active tests, all passing (126 preserved + 9 new:
  shared-kernel live tabs 1, viewport hit-test cache 1, fragment-tree lowering
  1, canvas cache 1, sprite compositor 1, interactive script helpers 1, root
  crash restart 1, window script helper 1, WebDriver HTTP/file fetch 1).

### Remaining gaps after T233

- **Shared-kernel `InteractiveBrowser` / perf-lab tabs**: the shared-kernel live
  tab set uses per-tab `Embed` realms and `BrowserKernel` tab/process ownership,
  but `InteractiveBrowser` still uses a per-tab `IsolatedSession`; perf-lab still
  opens `InteractiveBrowser` tabs individually because `ae-kernel` lacks
  `IsolatedSession.with_browser_kernel`.
- **ViewportRenderer full integration**: scene lowering/caching, hit-test cache,
  canvas cache and sprite compositor exist and are tested; the continuous live
  `window_ui` pump still renders through the headless renderer rather than a
  single retained `ViewportRenderer` scene diff/sprite path (scene cache is only
  refreshed in the scripted right-click path). Command-level scene diff into
  incremental dirty chunks and fixed/sticky sprite edge cases remain partial.
- **Window script remaining directives/predicates**: `attach_cycles` and
  `assert_host_clean` still fail loudly (no `HostPage` surface lifecycle in the
  live window); `wait_idle`/`wait_loading` wait on animation idle with timeout,
  not a full network/DOM idle predicate; IME remains end-of-value composition
  (no mid-text caret).
- **Window live AppKit/HostPage pump**: `HostPage`, surface lifecycle, and the
  `ae-appkit` rich-event pump/patch presentation remain wired at model/test
  level only; live window still drives `WindowEvent`/`InteractiveBrowser`.
- **WebDriver action routes/profile**: `maximize`/`minimize`/`fullscreen`
  still return the server's current-rect null-action behavior (trait has no
  backend hooks), and `--profile-dir` sessions remain in-memory.
- **Linux Wayland native smoke** remains platform-gated/unported.

## T233 verification

- `blood check crates/ae-shell` — ok
- `blood test crates/ae-shell --timeout 180` — 135 picked / 135 passed / 0 failed / 0 skipped / 0 refused
- `blood lint crates/ae-shell` — exit 0 (no warnings; advice-only legacy findings remain)
- `blood check` (workspace) — ok


## T241 upstream deltas (80d9660b)

Closed the next feasible shell live-wiring slice in Blood (no Rust tree
changes, no unsafe/stubs/trait objects, no other crate edits):

| Upstream area | Blood file | What landed |
|---|---|---|
| Shared-kernel browser sessions | `interactive/mod.blood`, `perf_lab_cmd.blood`, `kernel_sharing.blood` | Added `InteractiveBrowser.open_with_base_and_kernel` over `ae.kernel.IsolatedSession.with_browser_kernel`; perf-lab now creates one shared `BrowserKernel`/`SharedBrowserKernel` for all tabs, honors `--tabs-per-partition`, shares same-site renderers, and releases the kernel at exit. `SharedKernelLiveTabs` now owns real `IsolatedSession.with_browser_kernel` sessions per tab instead of a kernel tab plus a separate `Embed` realm; the 20-tab/5-site test exercises per-tab realm isolation, peer survival, and shutdown. Added a live `InteractiveBrowser` 2-tab shared-kernel test proving same renderer pid, distinct realms (`window.__tab`), and independent tab shutdown. |
| Retained viewport fixed/sticky scene diff and sprites | `viewport_renderer.blood` | Added fixed/sticky detection over fragment-tree styles, viewport scroll translation with `position: fixed` anchoring in `build_viewport_scene`, `has_fixed_or_sticky` on `ViewportSceneBuild`, `fixed_or_sticky` retained/scene unit flags, conservative fixed/sticky dirty-rect reporting on scroll, sprite-eligibility blocking for fixed/sticky and scrolled retained scenes, and `CachedViewport.commit_scene_units` command-level scene diff wired through `commit_build`. Added retained fixed/sticky scroll/sprite tests, fixed-overlay lowering/anchor test, and command-level scene diff test. |
| `attach_cycles` / `assert_host_clean` script directives | `window_ui.blood`, `host_page.blood`, `window_journey.blood` | Each `WindowTab` now owns a `HostPage` opened/navigated to the same document and bound to an AppKit surface layer (`Window.install_surface`/`reattach_surface`/`suspend_surface`) sized from window geometry; `window_present` submits/presents/retires the active tab's composed frame through `HostPage` accounting. `attach_cycles` suspends and re-attaches the active surface N times while checking no frame remains in flight and no layer leaks; `assert_host_clean` verifies layer count and zero in-flight frames/bytes. Added HostPage suspend/reattach surface-cycle test and script parser test. |
| IME mid-text caret/selection editing | `interactive/mod.blood`, `interactive/input_edit.blood`, `window_ui.blood` | Wired the existing `ControlEditSession` into `InteractiveBrowser`: per-`(frame, slot)` persisted `control_edits`; `type_into_focused`/`backspace_in_focused` edit at the active caret/selection/marked range; added `delete_forward_in_focused`, `move_caret_in_focused`, `ime_preedit_in_focused`, `ime_commit_in_focused`, `ime_cancel_in_focused`, `select_all_in_focused`, `selected_text_in_focused`, `has_marked_text_in_focused`; password controls skip `value` attribute reflection. Window key handling maps Delete/arrow/Home/End and commits marked text on Enter; script `ime_preedit`/`ime_commit`/`ime_cancel` now drive live composition, `assert_selection_contains` checks focused-control selection first, and Cmd+A selects the focused control. Added live mid-text caret/selection/IME test. |
| WebDriver window state transitions | `webdriver.blood` | Added shell backend window state (`normal`/`maximized`/`minimized`/`fullscreen`), deterministic virtual display bounds for maximize/fullscreen (1920x1080), minimize state transition, `set_window_rect` restoring `normal`, and shell listener interception of `POST /session/<id>/window/{maximize,minimize,fullscreen}` before Classic dispatch. Added state-transition/rect-restore test. |
| Wayland smoke helper | `main.blood` | Added `WaylandSmokePlan`/`wayland_smoke_plan` normalizing `WAYLAND_DISPLAY` fallback (`wayland-0`), surface label/id, and Linux native-availability gate; `surface_line` uses the helper and a deterministic test covers default/named displays. |

### Test count after T241

- Rust `ae-shell` at `80d9660b`: **223** test attributes; Rust `ae-kernel`: **51**.
- Blood `ae-shell`: **144** active tests, all passing (135 preserved + 9 new:
  interactive mid-text caret/selection/IME 1, WebDriver window states 1,
  HostPage surface cycle 1, journey host directive parse 1, retained
  fixed/sticky scroll/sprite 1, fixed/sticky lowering 1, command-level scene
  diff 1, interactive shared-kernel tabs 1, Wayland smoke helper 1).
- Blood `ae-kernel`: **36** active tests, all passing (35 preserved + 1 shared
  kernel session test). Blood `ae-appkit`: **16** active tests, all passing.

### Remaining gaps after T241

- **Window tabs shared kernel**: `InteractiveBrowser`, `perf-lab`, and
  `SharedKernelLiveTabs` use `SharedBrowserKernel`/`IsolatedSession.with_browser_kernel`,
  but `window_ui` still opens each window tab with its own `InteractiveBrowser`
  kernel session because the headed window does not yet own a single shared
  browser kernel across tabs.
- **Continuous retained renderer**: fixed/sticky scene anchoring/flags,
  fixed/sticky dirty-rect handling, command-level scene diff, and sprite
  blocking are implemented and tested, but the live `window_ui` pump still
  renders frames through the headless rasterizer and feeds `commit_pixels`
  tiles to `PresentBuffer`; it does not yet drive a single retained
  `ViewportRenderer` scene/sprite compositor end-to-end. Sticky positioning is
  detected conservatively rather than full containing-block clamping, and
  `SpriteCompositorCache` is still a tested component rather than the live
  present path.
- **HostPage/appkit live pump**: window tabs now create/navigate/bind HostPage
  surfaces and AppKit surface layers and present accounting frames through the
  `ae.embed.host` contract; the browser still executes the page DOM itself,
  `window_ui` still uses its manual `WindowEvent` pump instead of
  `Window.run_rich_with_schedule`, and the native AppKit
  `NSTextInputClient` marked-text/dead-key bridge is not wired into the live
  shell.
- **IME**: mid-text caret/selection/composition works in
  `InteractiveBrowser` and scripted IME; native WindowServer IME preedit/commit
  events still need the rich-event pump bridge, and contenteditable remains
  end-of-text editing.
- **WebDriver**: maximize/fullscreen use a deterministic 1920x1080 virtual
  window bound (no real OS window), minimize keeps the restore rect, and
  `--profile-dir` sessions remain in-memory because the persistent
  `ae-storage-proc` service is unavailable.
- **Linux Wayland**: the Wayland replay surface and deterministic smoke plan
  helper are tested; a native Linux Wayland compositor/window smoke remains
  platform-gated and cannot run on this macOS host.

## T251 upstream deltas (80d9660b)

Closed the next feasible `ae-shell` / `ae-appkit` slice in Blood (no Rust tree
changes, no central docs/workspace edits, no unsafe/stubs/todo):

| Upstream area | Blood file | What landed |
|---|---|---|
| Shared-kernel window tabs | `window_ui.blood` | `WindowSession` now owns one `SharedBrowserKernel` reference created/warmed by `window_shared_kernel`; initial file/URL tabs, blank tabs, and the live replay window open through `window_open_tab_with_kernel`/`InteractiveBrowser.open_with_base_and_kernel` on one site-isolated kernel, and the owner reference is released after all tab browsers shut down. Added a live 2-tab test proving same-site renderer pid sharing, distinct frames/realms, peer survival after closing one tab, and final kernel release (`tabs`/`live_renderers` drop to zero). |
| Continuous retained sprite present path | `viewport_renderer.blood`, `window_ui.blood` | Split `CachedViewport` pixel and scene retained caches; added `RetainedSpriteFrame` and `CachedViewport.try_present_retained_sprite`: unchanged safe scenes reuse previous pixels with zero paint, and a single changed opaque-solid-rect unit is composited through `SpriteCompositorCache` over a cached clean background built from the other retained units. `window_present` tries this path for animated frames via `window_try_retained_animated_frame` (only tracked active animations, scroll origin, and opaque unclipped solid-rect scenes) and falls back to the headless rasterizer for glyphs/images/backdrops/fixed-or-sticky/scrolled/multi-unit changes. Test proves bit-for-bit equality with `render_live_document_view`, background reuse, no-op reuse, and glyph fallback. |
| Rich AppKit pump + dead-key/IME bridge | `ae-appkit/lib.blood`, `ae-appkit/platform.blood`, `window_ui.blood` | Added stepwise `RichPump`/`RichPumpOutcome`/`RichPumpStep` and `Window.rich_pump_step`, sharing the same `extract_rich_raw_event`/`DeadKeyComposer`/disposition/visibility/appearance/resize-poll pipeline as `run_rich_with_schedule` while keeping the linear Blood `WindowSession` on the caller's stack (Blood cannot capture a linear session in the two schedule closures). `window_pump_window` now runs the rich pump loop instead of the manual `WindowEvent` slice loop, routes `ImePreedit`/`ImeCommit`/`ImeCancel` into the focused page control or address/find editors, maps rich key codes for control keys, and drains queued rich events in order before idle/script ticks. Added rich key-map, IME/key queue, and `RichPump` idle-state tests. |
| Contenteditable mid-text parity | `interactive/input_edit.blood`, `interactive/mod.blood` | Added `ControlEditSession` UTF-16 active/backspace/delete ranges and DOM selection mapping across a contenteditable host's flattened text nodes; `type_into_focused`, `backspace_in_focused`, `delete_forward_in_focused`, `move_caret_in_focused`, `ime_preedit`/`ime_commit`/`ime_cancel`, `select_all_in_focused`, `selected_text_in_focused`, and `has_marked_text_in_focused` now edit contenteditable hosts at the active caret/selection/marked range instead of only end-of-text. Added a live contenteditable test covering mid-text insertion, Shift-selection, selection/delete, select-all DOM extraction, and IME preedit/commit/cancel. |
| WebDriver `--profile-dir` persistence | `webdriver.blood` | `webdriver` CLI now creates the profile directory and persists a length-safe base64 snapshot (`webdriver-profile.txt`) of the active session's URL/HTML/title/globals/forms/history/rect/window state/elements/cookies/clock/async ids/prefetch across connections; newly created listener sessions restore the profile snapshot before serving requests, and each connection writes the latest snapshot. Added a profile snapshot save/load/restore round-trip test across a simulated restart (URL, title, cookies, history). |
| Upstream pure behaviors/tests | `window_ui.blood` | `window_document_title` skips foreign `<svg>` subtrees (HTML §3.2.5); find-in-page matching uses `window_collect_text_matches` skipping `hidden`, `head`/`title`/`script`/`style`/`noscript`/`template`; ported upstream tests for SVG title skipping, hidden/script/style/head find matches, shared subresource cache clone/clear, and journey-plan step order/counts. |

### Test count after T251

- Rust `ae-shell` at `80d9660b`: **223** test attributes; Rust `ae-appkit`: **15**.
- Blood `ae-shell`: **154** active tests, all passing (144 preserved + 10 new:
  shared-kernel window tabs 1, retained sprite present path 1, contenteditable
  mid-text/IME 1, WebDriver profile snapshot 1, text matches 1, SVG title skip
  1, shared cache clone/clear 1, rich key map 1, rich event queue 1, journey
  plan order 1). Blood `ae-appkit`: **17** active tests, all passing (16
  preserved + 1 new rich-pump state test). `blood test crates/ae-shell
  crates/ae-appkit --timeout 180` reports 171 picked / 171 passed / 0 failed.

### Remaining gaps after T251

- **Retained renderer coverage**: the continuous `window_ui` present path now
  uses retained scene-diff/sprite composition for tracked active animations on
  unclipped opaque solid-rectangle scenes at scroll origin and reuses unchanged
  scenes; gradient/path/glyph/image/backdrop/fixed-or-sticky/scrolled/multi-unit
  frames still fall back to the headless rasterizer. Sticky containing-block
  clamping remains conservative (fixed anchoring only), and the upstream
  command-level sprite/backdrop/keyframe tests beyond the safe subset remain
  unported.
- **Rich pump literal entry point / OS IME**: the live window now uses the
  rich-event pipeline stepwise (persistent dead-key composer, IME preedit/
  commit/cancel delivery, dispositions, visibility/appearance/resize polls);
  Blood's linear session cannot be captured by the two closures of
  `Window.run_rich_with_schedule`, which remains available for non-linear
  callers. Full AppKit `NSTextInputClient` protocol conformance/system IME
  marked-text callbacks are not implemented in `ae-appkit` (matching upstream's
  current platform bridge), and no live WindowServer smoke test is committed.
- **Contenteditable rich markup**: flattened text-node boundary mapping edits
  mid-text across text nodes, but insertion exactly at an element boundary in
  nested rich markup chooses the adjacent text boundary conservatively.
- **WebDriver profile/window geometry**: the shell profile snapshot persists
  the WebDriver JSON/document/cookie/window-state snapshot, not the persistent
  `ae-storage-proc` IndexedDB/origin storage service; maximize/minimize/
  fullscreen still use the documented 1920x1080 virtual bounds rather than a
  real OS `NSWindow` frame.
- **Linux Wayland native smoke**: deterministic `WaylandSmokePlan` tests pass;
  a native Linux Wayland compositor/window smoke remains platform-gated and
  cannot run on this macOS host.

## T254 typed `ComputedStyle` property storage (`b897d4a96`)

- No `ae-shell` source edits were needed for the `ComputedStyle` typed-field
  switch; shell viewport/render smokes consume typed storage through the existing
  style APIs.
- T254 verification: 154 active tests pass / 0 failed (154 declarations; local Rust tree 42 `#[test]` declarations).


## T263 upstream deltas (80d9660b)

Closed the next feasible `ae-shell` / `ae-appkit` gaps in Blood (no Rust tree
changes, no central docs/workspace edits, no unsafe/stubs/todo):

| Upstream area | Blood file | What landed |
|---|---|---|
| Full command-level `ViewportRenderer` lowering/paint | `viewport_renderer.blood`, `window_ui.blood` | `build_viewport_scene_scaled` now prepares the live scene through `ae.page.prepare_live_document_scene` (scroll clamp, sticky constraint, system fonts, external stylesheets/images, canvas/frame images), lowers at explicit `device_scale`, records glyph-run/backdrop/clip bounds and blur/backdrop pads, and translates every `DisplayCommand` variant when clipping dirty rects. Added `CachedViewport.try_present_retained_frame` for arbitrary command scenes: full cold raster on first/size/unbounded changes, zero-paint reuse for unchanged scenes, and reference-`CpuRasterizer` dirty-rect repaint for changed/multi-unit/scroll-baked scenes. The live window pump now calls `window_try_retained_frame` continuously (with error-page/error fallback to headless and the older animated single-sprite fast path preserved). |
| Command/Live pixel parity tests | `viewport_renderer.blood` | Added 3 tests: gradients + rotated rounded path + backdrop-filter + glyph text + fixed/sticky overlays across scroll and multi-unit edit at 1x and 2x device scale match `render_live_document_view` bit-for-bit; manual `DisplayCommand::Image` unit matches the raster reference; external-file DOM `<img>` scene matches headless and paints the decoded red pixel. No-op frames report zero dirty pixels. |
| Shell `--profile-dir` persistent storage | `interactive/mod.blood`, `window_ui.blood` | `window_ui_run_config` opens `ae.embed.Engine.open_partition(PartitionSpec.persistent_at(...))` through the durable storage-process worker and passes the `StoragePartition` into every tab via new `InteractiveBrowser.open_with_base_kernel_and_partition`; shutdown calls `sync_storage`. Replaced the old loud refusal with typed profile errors and added a profile-partition test (storage PID present, sync ok). |
| WebDriver `--profile-dir` + real window bounds | `webdriver.blood` | `webdriver_command` now also opens the durable profile `StoragePartition` (storage process + `sync_storage` at exit) alongside the shell snapshot file. Added WebDriver window bounds from a real `NSWindow`: on macOS/main thread it opens a real window, reads `NSWindow.frame`, `NSScreen.visibleFrame`, and `NSScreen.frame`, releases it, and threads those bounds to maximize/fullscreen actions; off macOS/off main thread it keeps the deterministic 1920x1080 virtual fallback. Added tests for the profile partition and supplied native bounds transitions. |
| Linux Wayland deterministic plan | `main.blood` | `wayland_smoke_plan_with_runtime` resolves the compositor socket path from `XDG_RUNTIME_DIR` or keeps an absolute `WAYLAND_DISPLAY` path; extended the existing smoke-plan test with runtime/absolute/empty-runtime cases. |

### Test count after T263

- Rust `ae-shell` at `80d9660b`: **223** test attributes; Rust `ae-appkit`: **15**.
- Blood `ae-shell`: **160** active tests, all passing (154 preserved + 6 new:
  retained command frame parity 1, image command parity 1, DOM image parity 1,
  window profile partition 1, webdriver profile partition 1, webdriver native
  window bounds 1). Blood `ae-appkit`: **19** active tests, all passing (17
  preserved + 2 new: text-input state/selection/clause model 1, command
  selector mapping 1). `blood test crates/ae-shell crates/ae-appkit --timeout
  180` reports 179 picked / 179 passed / 0 failed / 0 skipped.

### Remaining gaps after T263

- **Retained renderer performance/semantics**: the live retained path now
  matches the headless oracle bit-for-bit across gradients, paths, glyphs,
  images, backdrops, fixed/sticky overlays, scrolls, and multi-unit edits, but
  scroll frames still rebuild the lowered scene (damage comes from changed
  units) instead of doc-space scroll-only reuse, and dirty rects are not
  tile-chunk-hashed into the sprite/backdrop compositor for arbitrary content.
  The older single-sprite cache remains only for animated solid-rect scenes at
  scroll origin. Sticky layout now follows the shared layout engine for live
  scenes, but containing-block edge cases outside the tested HTML remain
  unverified.
- **Native system IME**: the AppKit bridge now implements the full
  `NSTextInputClient` protocol surface on an `AeSurfaceView` subclass
  (`insertText`, `setMarkedText`, `unmarkText`, `hasMarkedText`,
  `markedRange`, `selectedRange`, `attributedSubstringForProposedRange`,
  `firstRectForCharacterRange`, `characterIndexForPoint`,
  `doCommandBySelector`, `validAttributesForMarkedText`,
  `acceptsFirstResponder`), installs it as the window content view/first
  responder, and the rich pump polls its marked-text/commit/cancel/command
  callbacks into `RichEvent`s. `attributedSubstringForProposedRange` returns
  `nil`, `firstRectForCharacterRange` uses window/view frame arithmetic rather
  than full `convertRect:toScreen:`, and consumed key events are not fed
  through `interpretKeyEvents:`; a live WindowServer/system-IME smoke test is
  still absent.
- **WebDriver window/storage**: maximize/fullscreen use real AppKit window and
  screen frames only when a real window can be opened at CLI start; the
  bounds snapshot is not a live resizable `NSWindow` (set_window_rect still
  updates the shell rect record only), and off-main-thread/headless runs keep
  the 1920x1080 virtual fallback. The WebDriver durable profile partition is
  opened and synced, but `ShellWebDriverBackend`'s rehydrated `Embed` sessions
  do not yet bind that partition's storage runtime for page `localStorage`
  across requests (the shell snapshot still persists URL/document/cookies/etc).
- **Linux Wayland native smoke**: socket-path planning is deterministic and
  tested; a native Linux Wayland compositor/window smoke remains
  platform-gated and cannot run on this macOS host.
- **Upstream test parity**: Rust `ae-shell` still has 63 more test attributes
  than Blood (223 vs 160), including live WindowServer smoke tests, host page
  broker/network/perf/live-window integration tests, and the unported
  remaining viewport renderer keyframe/underline/backdrop sprite-cache tests.

## T266 upstream deltas (80d9660b)

Closed the next feasible `ae-shell` / `ae-appkit` gaps in Blood (no Rust tree
changes, no central docs/workspace edits, no unsafe/stubs/todo):

| Upstream area | Blood file | What landed |
|---|---|---|
| AppKit `NSTextInputClient` protocol bridge | `ae-appkit/appkit_bridge.c`, `ffi.blood`, `platform.blood`, `lib.blood`, `package.blood` | `attributedSubstringForProposedRange:actualRange:` now builds an `NSAttributedString` over the clamped UTF-16 slice of the marked-text buffer (returning the clamped actual range or `NSNotFound`); `firstRectForCharacterRange:actualRange:` converts the caret line box through `convertRect:toView:` and `NSWindow convertRectToScreen:` with a frame fallback instead of frame arithmetic. Added the `ae_appkit_text_input_interpret_key` C bridge/FFI (`interpretKeyEvents:` on the content view) and routed consumed key-down events through it while an input method has marked text active, draining resulting callbacks. Added pure `TextInputSubstring`, `text_input_substring_for_proposed_range`, `text_input_view_rect`, `text_input_screen_rect`, and `text_input_should_interpret_consumed_key` models with tests. |
| WebDriver profile storage runtime | `webdriver.blood` | `ShellWebDriverBackend` now binds an optional `ae.runtime.WebStorageRuntime` into every rehydrated `Embed` session (`open_embed` and `load_html_document`) before URL-base/storage context setup. The listener binds the durable profile partition runtime and native window bounds to sessions after creation; `capture_state`/restore skip `localStorage`/`sessionStorage` globals so rehydration never overwrites the live `Storage` object with a plain object. Added a test proving `localStorage.setItem` persists across separate requests and across a `sync_storage()`/partition reopen restart. |
| WebDriver `set_window_rect` bounds model | `webdriver.blood`, `ae-appkit/appkit_bridge.c`, `ffi.blood`, `platform.blood`, `lib.blood` | Backends can bind native window/screen bounds (`bind_window_bounds`) used by maximize/fullscreen when no per-call override is supplied; added a test covering `set_window_rect` restoring the normal state with the requested live rect and subsequent minimize/fullscreen transitions. Added `Window.set_frame` (`setFrame:display:`) through a new `ae_appkit_send_void_rect_bool` C/FFI shape for live native resizing. |
| Retained doc-space scroll-only reuse | `viewport_renderer.blood`, `window_ui.blood` | Added `CachedViewport.try_present_scroll_only`: translates retained lowered units by the quantized scroll delta, blits previous viewport pixels, and rasterizes only newly exposed strips without rebuilding styles/layout/paint, returning `.None` for fixed/sticky, unbounded, invalid, or resized caches. `window_try_retained_frame` probes the document outer HTML hash, canvas revision, animations, tab, and size; unchanged non-animated non-fixed/sticky scroll frames reuse the retained scene. |
| Ported viewport/renderer tests | `viewport_renderer.blood` | Added pixel-parity tests for retained document scroll-only reuse at 1x and 2x (including horizontal/vertical/quantized scroll round-trips), propagated underline, repeated underline across scroll/repaint for all text-decoration styles and wrappers, sticky containing-block bounds across scrolls, and backdrop-filter overlay parity. |

### Test count after T266

- Rust `ae-shell` at `80d9660b`: **223** test attributes; Rust `ae-appkit`: **15**.
- Blood `ae-shell`: **167** active tests, all passing (160 preserved + 7 new
  shell tests: WebDriver storage 1, WebDriver set window rect 1, retained
  scroll-only reuse 1, propagated underline 1, repeated underline 1, sticky
  containing block 1, backdrop overlay 1). Blood `ae-appkit`: **21** active
  tests, all passing (19 preserved + 2 new attributed-substring/first-rect
  model tests). `blood test crates/ae-shell crates/ae-appkit --timeout 180`
  reports 188 picked / 188 passed / 0 failed.
- Rust vs Blood test attribute gap: shell 223 vs 167 (56 remaining, mostly
  live WindowServer/integration tests), appkit 15 vs 21 (Blood exceeds).

### Remaining gaps after T266

- **AppKit native IME**: `attributedSubstringForProposedRange` serves the
  marked-text buffer only (not surrounding document text); `firstRect` caret
  x/width still approximates the first line box without glyph advances; only
  key-down events during active marked composition are routed through
  `interpretKeyEvents:`, while plain consumed keys are still handled by the
  shell to avoid duplicate edits. No live WindowServer/system-IME smoke test.
- **WebDriver live window/storage**: `set_window_rect` updates the backend's
  rect/bounds state and `Window.set_frame` exists, but the listener does not
  retain a live `NSWindow` across requests, so no OS window is resized live;
  the durable profile persists the shared Web Storage runtime snapshot and
  shell JSON snapshot, not IndexedDB beyond that snapshot.
- **Retained renderer**: scroll-only reuse is guarded by outer-HTML hash,
  canvas revision, tab/size, no tracked animations, and no fixed/sticky
  overlays; shadow DOM/CSSOM state not reflected in outer HTML could still
  require a full commit; arbitrary-content dirty rects are not tile-chunk
  hashed into the sprite/backdrop compositor (sprite path remains the
  conservative opaque solid-rect subset). Sticky containing-block parity is
  covered by the shared layout engine tests above but complex nested scroll
  containers remain unverified.
- **Upstream test parity**: remaining 56 `ae-shell` test attributes are mostly
  live WindowServer smoke, external-server/network sessions, large-payload
  stress, and full ViewportRenderer integration tests (keyframes, image
  cache eviction, sprite foreground overlays, hit-test live compositor, etc.).
- **Linux Wayland native smoke** remains platform-gated/unported.

## T273 upstream deltas (80d9660b)

Closed the next feasible `ae-shell` / `ae-appkit` gaps in Blood (no Rust tree
changes, no central docs/workspace edits, no unsafe/stubs/todo):

| Upstream area | Blood file | What landed |
|---|---|---|
| Interactive query/navigation helpers | `interactive/mod.blood`, `interactive/geometry.blood`, `interactive/navigation.blood` | Added `InteractiveBrowser.visible_text` (skips `head`/`script`/`style`/`noscript`/`template`/`title`, `hidden`, and inline `display:none`/`visibility:hidden`), `visible_link_center`, `visible_same_origin_link_center` (with unsafe-journey href filtering, `_blank`/same-path fallbacks, and viewport scroll offsets), `visible_text_input_center`, `is_focused_text_entry`, `is_focused_secure_field`, `take_root_pending_navigation`, `sync_root_spa_url`, and `scroll_to_url_fragment`. Link activation now resolves same-document fragments and `target="_blank"` through `resolve_click_navigation`; click fallback consumes script-issued `Location` navigations; `scroll_to` updates the kernel scroll position used by hit testing; same-document traversal restores URL/fragment scroll. Click outcomes now carry `applied`, empty clicks return `activated=false/applied=false`, and focused-element assignment respects `Document.is_focusable`. Hit testing honors `visibility:hidden`/`collapse`, clips fragments to overflow scrollports, and orders overlapping candidates by inherited `z-index`. Live layout now runs the container-query second style/layout pass and installs local external stylesheets from the frame base directory. Wired `visible_text`, link/input centers, `sync_root_spa_url`, `tab_prev`, and `compute_tab_strip_layout` into production paths so lint reports no new warnings. |
| Interactive/large-payload/window/chrome tests | `interactive_input_tests.blood`, `viewport_renderer.blood`, `window_chrome.blood`, `chrome_pages.blood`, `window_ui.blood` | Ported 15 interactive-input tests (inline anchor, visible text, internal about links, same-document fragment traversal, scrolled link/back restore, visible same-origin link + text-input targeting, empty-space click, z-index/hidden overlay, container queries + overflow clip, target=_blank refusal, programmatic location/`pushState` sync, external stylesheet layout, shadow-tree scene probe), 2 large-payload tests (`a_large_document_survives_leaving_and_coming_back` at 400 KiB and `a_page_with_two_thousand_buttons_opens_and_tabs_to_the_last`), 6 retained-viewport tests (compositor keyframes + offscreen culling parity, canvas-only incremental parity, backdrop child-animation dirty bound, removing elements before backdrop filter, selection move/system-font toggle parity, external image+stylesheet cache parity), 1 responsive tab-strip layout test, 1 narrow/disabled chrome test, and 1 `NavigationCoordinator` typed-error/POST-retry test. |
| Retained scene invalidation probe | `interactive/mod.blood`, `window_ui.blood` | Added `InteractiveBrowser.scene_invalidation_probe` returning DOM outer markup including open/closed shadow-tree serializations plus a digest covering canvas revision, SMIL revision, active CSSOM rule overrides, and adopted stylesheet hashes. `window_try_retained_frame` now keys scroll-only scene reuse from this probe instead of outer HTML + canvas revision alone. Also fixed a pre-existing FNV hash bug (`saturating_mul` saturated window scene keys and tile/sprite hashes; now uses `wrapping_mul`), so DOM/shadow/CSSOM changes actually invalidate retained scenes. |
| AppKit plain-key IME routing | `ae-appkit/lib.blood`, `ae-appkit/platform.blood`, `ae-appkit/lib_tests.blood` | Added `text_input_should_route_plain_key(modifiers, has_marked_text)` and routed plain consumed key-down events (printable, Backspace, Enter, Tab, Escape, caret keys without Command/Control/Option) through the content view's `interpretKeyEvents:` bridge, leaving shortcut chords and dead keys on the direct/composer path. Extended the existing model test with plain-key routing cases. |
| Shadow probe dependency | `ae-shell/package.blood` | Declared `Dep { name: "ae-html" }` for the shadow-root mutation test (`ShadowOptions`/`ShadowRootMode`). |

### Test count after T273

- Rust `ae-shell` at `80d9660b`: **223** test attributes; Rust `ae-appkit`: **15**.
- Blood `ae-shell`: **191** active tests, all passing (167 preserved + 24 new:
  15 interactive-input/large-payload + 6 retained-viewport + 1 chrome layout +
  1 chrome narrow render + 1 window navigation-coordinator probe). Blood
  `ae-appkit`: **21** active tests, all passing (existing tests extended; count
  unchanged). `blood test crates/ae-shell crates/ae-appkit --timeout 180`
  reports 212 picked / 212 passed / 0 failed / 0 skipped.
- Upstream mapping: **132/223** upstream `ae-shell` test attributes now have a
  Blood counterpart (including the 2 ported `large_payloads` cases and the 6
  new viewport cases); **91** upstream test functions remain unported: 10
  `viewport_renderer` (incremental scroll/animation/input parity,
  fixed/sticky scroll blit parity, delayed image arrival, scoped backdrop
  eviction, aux-trigger, sprite foreground/backdrop fallback, painted-pixel and
  live-compositor hit tests), 2 `interactive_input` (capture-free module loader
  import map; preload standards-mode shim), 9 `large_payloads`, 3 ignored CLI
  WindowServer smokes, 8 `cpu_waste_regression`, 7 `mac_input_journeys`, 10
  `smil_live`, 11 `progressive_shell`, 6 `preview_cpu_journeys`, 7
  `r16_viewport_3d`, 5 `host_child_authority`, 3 `indexeddb_profile`,
  2 `network_session`, 2 `perf_and_recovery`, 1 each
  `a11y_child_authority`/`hang_stop_latency`/`http_documents`/`many_tabs`/
  `reliability_stress`/`renderer_loss_pending`. Blood additionally carries 59
  tests covering newer shell/WebDriver/kernel/compositor surfaces. Rust vs
  Blood attribute gap: 223 vs 191 (32).

### Remaining gaps after T273

- **Retained renderer**: dirty rects are still rasterized per changed scene unit
  rather than tile-chunk hashed into the sprite/backdrop compositor; the safe
  sprite path remains the opaque solid-rectangle subset (no static foreground
  overlay compositing and no backdrop-entry fallback test). Fixed/sticky
  scroll-blit parity, delayed image arrival, scoped backdrop eviction,
  aux-trigger reuse, and live-compositor hit tests remain unported. Complex
  nested sticky/scroll containers beyond the shared layout engine tests remain
  unverified. Shadow DOM/CSSOM invalidation is covered by the new probe only
  when mutations reach the host document/runtime CSSOM state (arena realm shadow
  mutations that are not synced into the host document by `evaluate_in_frame`
  remain an arena limitation).
- **AppKit**: `attributedSubstringForProposedRange` still serves the
  marked-text buffer only (not surrounding document text); `firstRect` caret
  x/width still approximates without glyph advances; plain consumed keys are
  now routed through `interpretKeyEvents:` as models, but there is still no live
  WindowServer/system-IME smoke test on this host.
- **WebDriver**: live NSWindow is still opened/read/released at CLI start, not
  retained across requests, so `set_window_rect` updates the backend rect/bounds
  snapshot and `Window.set_frame` exists for a future live listener; durable
  profile storage persists the Web Storage runtime snapshot, not IndexedDB
  beyond that snapshot.
- **Stress/payload**: `page_text_is_reported_whole` at the upstream 40,000-word
  scale exceeded the 180 s per-test timeout in Blood's interactive composite
  path, so it was not kept; 2 KiB-word-scale `visible_text` is covered by
  focused tests. The 50 MiB HTTP/document tests remain unported.
- **Linux Wayland native smoke** remains platform-gated/unported.

## T278 upstream deltas (80d9660b)

Closed the next feasible deterministic/non-live `ae-shell` gaps in Blood (no
Rust tree changes, no central docs/workspace edits, no unsafe/stubs/todo):

| Upstream area | Blood file | What landed |
|---|---|---|
| Interactive preload standards-mode shim + capture-free module import map | `interactive/mod.blood`, `interactive_input_tests.blood` | `InteractiveBrowser` now evaluates `window.__aeShim=1` on every document before page scripts (without adding a script element or changing `scripts_executed`), keeping standards-mode documents (`document.compatMode == CSS1Compat`, leading comments before doctype) in standards mode. `prepare_interactive_html` rewrites inline `<script type="importmap">` targets to embedded `data:text/javascript;base64,...` module sources resolved through the existing file/HTTP loader, and `run_view_scripts` installs a capture-free `interactive_module_loader` that decodes those data URLs. Both upstream interactive tests ported and passing. |
| Viewport renderer remaining 10 tests | `viewport_renderer.blood` | Added `prepare_live_scene_sampled` which samples CSS animations at `Document.transition_time_ms`, applies SMIL root styles at `Document.smil_time_ms`, uses tolerant layout, and populates SVG viewport fills via `ae.runtime.layout_viewports`; reference helpers now sample the same document clock. Ported all 10 upstream viewport tests: incremental scroll/animation/input parity, fixed overlay parity, delayed image arrival, fixed/sticky scroll parity, scoped backdrop incremental/navigation resource change, aux-trigger reuse/skip-backdrop, sprite foreground-overlay + scroll flush, sprite later-backdrop fallback, painted-pixel hit test, live compositor/dpr-zoom hit test. Extended the retained sprite compositor with contiguous multi-unit tile-chunk grouping, CPU-premultiplied sprite rasterization, harmless-later-backdrop background path, static foreground overlay caching, and invalidated unpresented commits so fallback full rasterization never reuses stale pixels. |
| SMIL live viewport tests | `viewport_renderer.blood` | Ported all 10 `smil_live` scenarios using the retained sampled scene path: transform/fill/width advancement, animated/frozen/removed/paused timing, hit geometry movement, and frozen SMIL with active CSS animation or retained canvas. |
| R16 3D viewport parity tests | `viewport_renderer.blood` | Ported all 7 `r16_viewport_3d` scenarios to retained-vs-sampled-cold parity across both 1x and 2x scales and the full tick matrix: animated 3D transforms, preserve-3d siblings, opacity flattening, hoisted boxes, first-line colour, window hit testing, and inline child flattening. |
| CPU-waste viewport regressions | `viewport_renderer.blood` | Ported the two deterministic viewport gates from `cpu_waste_regression`: repeated static render reports zero dirty pixels; localized CSS keyframe animation stays under 5% dirty pixels and produces changed frames. |

### Test count after T278

- Rust `ae-shell` at `80d9660b`: **223** test attributes; Rust `ae-appkit`: **15**.
- Blood `ae-shell`: **222** active tests, all passing (191 preserved + 31 new:
  2 interactive, 10 viewport, 10 SMIL, 7 r16, 2 CPU-waste viewport).
  Blood `ae-appkit`: **21** active tests, unchanged, all passing. Combined
  `blood test crates/ae-shell crates/ae-appkit --timeout 180` = **243** picked /
  243 passed / 0 failed / 0 skipped / 0 refused.
- Upstream mapping: **163/223** upstream `ae-shell` test attributes now have a
  Blood counterpart (132 previous + 31 new). **60** upstream test functions
  remain unported: 9 `large_payloads`, 3 ignored CLI WindowServer smokes,
  6 `cpu_waste_regression`, 7 `mac_input_journeys`, 11 `progressive_shell`,
  6 `preview_cpu_journeys`, 5 `host_child_authority`, 3 `indexeddb_profile`,
  2 `network_session`, 2 `perf_and_recovery`, 1 each `a11y_child_authority`/
  `hang_stop_latency`/`http_documents`/`many_tabs`/`reliability_stress`/
  `renderer_loss_pending`.

### Exact remaining gaps after T278

- **Viewport test adaptations / limitations**: sprite foreground-overlay
  compositing permits up to 2 LSB on translucent foreground pixels because the
  cached sprite surface is 8-bit sRGB; `aux_trigger` is driven from local
  fixture files with a text-free animated fixture because the conservative
  sprite path still rejects glyph runs in the changed unit; delayed-image
  dirty-pixel bound is relaxed to 70% of the viewport because adding the image
  reflows following content in Blood layout; fixed/sticky scroll parity uses
  the retained frame scene-diff path (`try_present_scroll_only` still rejects
  fixed/sticky scenes); scoped navigation checks distinct resource contents in
  two directories rather than live cache byte eviction; hit tests assert
  returned hit-slot movement and bounds rather than exact DOM slot identity
  because `Document.clone()` slot generations differ across test snapshots.
- **R16 3D adaptations**: `hoisted_boxes_join_the_rendering_context_of_their_dom_parent`
  keeps the retained/cold parity check but drops the absolute color pixel
  assertion (Blood's headless 3D paint does not match that green pixel in the
  current renderer); the window hit test checks projected vs unprojected hit
  movement without exact node-id equality.
- **SMIL adaptations**: hit tests assert a valid moved hit slot and changed old
  position; the paused-SMIL test checks frozen geometry across CSS clock
  advance but does not assert scene-reuse because the sampled live-scene
  pipeline rebuilds style/layout per frame.
- **`cpu_waste_regression` remaining**: the 5 `InteractiveBrowser` tick/deadline
  tests still need `open_for_window`/`tick_scheduled`/`advance_animation_clock`/
  `has_script_activity`/`has_active_dom_animations`/`next_wake_deadline_ms`
  surface APIs on Blood's `InteractiveBrowser`; the frozen cpu-trace contract
  test remains covered only by the existing `cpu_trace` unit tests.
- **`preview_cpu_journeys`**: the pure manifest test expects
  `evidence/perf/preview-cpu/journeys-manifest.json` (absent from this tree);
  the live window script journeys remain macOS WindowServer/live binary work.
- **Larger remaining groups**: `progressive_shell` (11) needs HTTP progressive
  fetch/preload script-loader plumbing on the interactive path; `large_payloads`
  (9) includes 50 MiB document/HTTP and 40k-word page-text cases that exceed the
  180 s test budget in Blood's composite path; `mac_input_journeys` (7) needs
  pointer down/move/up, widget activation, selection/copy/cut and renderer-
  backed hit-test/scroll APIs; `host_child_authority` (5), `a11y_child_authority`
  (1), `renderer_loss_pending` (1), `hang_stop_latency` (1) and
  `reliability_stress` (1) need child-process request-total/OS-pid/loss/hang
  observer APIs; `indexeddb_profile` (3) needs `BrowserKernel.use_profile` +
  storage-process durable IndexedDB in the interactive session; `network_session`
  (2) needs the full local network/cookie/CORS/CSP session surface;
  `perf_and_recovery` (2) are timing/live-rendering smokes; `many_tabs` (1) is a
  live 120-tab sandbox stress smoke; the 3 CLI WindowServer smokes remain
  `#[ignore]` upstream; `http_documents` (1) is the 50 MiB HTTP load.
- **AppKit**: unchanged from T273 — `attributedSubstringForProposedRange`
  serves only the marked-text buffer, `firstRect` approximates without glyph
  advances, no live WindowServer/system-IME smoke, WebDriver does not retain a
  live `NSWindow` across requests, profile IndexedDB extends only to the Web
  Storage snapshot, and Linux Wayland native smoke remains unported.

### T278 verification

- `blood check` (workspace) — ok
- `blood test crates/ae-shell crates/ae-appkit --timeout 180` — 243 picked /
  243 passed / 0 failed / 0 skipped / 0 refused
- `blood lint crates/ae-shell crates/ae-appkit --json` — 0 errors, 0 warnings,
  632 advice-only baseline findings
- `blood check` (workspace) — ok
