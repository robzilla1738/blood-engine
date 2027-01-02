# Changelog

All notable changes to **Blood Engine 0.1.0**, the standalone Blood 0.0.26
edition of Aux Engine under `blood-engine/`. The Rust workspace in the upstream
Aux Engine repository is versioned and documented separately and is untouched by
Blood Engine changes.

## [Unreleased] — 2027-01-01

- **Documentation verification refresh (2027-01-02):** verification snapshots
  across `README.md`, `docs/STATUS.md`, `docs/TESTING.md`,
  `docs/BUILDING.md`, `docs/PARITY.md`, `docs/SECURITY.md`,
  `docs/CRATE_MAP.md`, `docs/ARCHITECTURE.md`, `docs/RELEASE_CHECKLIST.md`,
  and `docs/CONFORMANCE_80D9660B.md` were refreshed to the final verified
  code tree `0c69d1332`: `blood test --timeout 300` passed **6,557/6,557**
  (8 skipped, 0 failed), fuzz **88/88**, lint 0 errors and **2,896 findings**
  (259 warnings, 2,637 advice), full Test262 tier 0 **42,427/52,336 passed**
  with 19 improvements and 2 documented direct-eval regressions, 9-suite
  `--gc-stress` **1,328/1,328**, and GitHub Actions run `53320817079` passed
  all six check/test jobs on macOS arm64, Linux x86-64, and Linux arm64.
- **Final Test262 tier 0 and gc-stress verification (2027-01-02):** on clean
  `blood-engine/main` commit `0c69d13328ffe8f709d403f73f821f58cf8c7bcc`
  (runner binary sha256
  `e376b2378ad85edf5e9af8a959ac7cd23707d456061b05fd5d0e1bd30bc05240`) the
  complete non-staging tier-0 corpus (52,336 cases) finished with **42,427
  passed, 9,908 failed, 1 harness error, 0 timeouts/crashes, 0 missing or
  duplicate cases**. Versus the prior `c1c4d1eb0` run (42,410 passed), 19
  cases moved to pass (arrow lexical `this`/`new.target` and private
  method/arrow cases) and 2 regressed:
  `language/expressions/this/S11.1.1_A3.2.js` and
  `language/expressions/this/S11.1.1_A4.2.js`, where direct `eval("this")`
  returns the global object now tagged `[object Window]`; the two prior
  Atomics timeouts now complete as failures. The 9-suite tier-0 `--gc-stress`
  scope passed **1,328/1,328** with clean receipts, and GitHub Actions run
  `53313830980` passed all six `blood check`/`blood test` jobs on macOS arm64,
  Linux x86-64, and Linux arm64 (attempt 2 after the initial Linux x86-64 test
  was OOM-killed while three local runners shared the Docker VM memory).
  Evidence:
  `evidence/conformance/test262-full-tier0-0c69d1332-summary.json` (sha256
  `9c398fb627a9af06ee0fd10414b95072f3511bd86a469c52213cfd3b28e340e5`),
  `evidence/conformance/test262-full-tier0-0c69d1332-2027-01-02.json.gz`
  (sha256 `c5ec79b0e7e39adaf03712a3bd0aa2cd83d85250cfb33b2c30d68166e788ae5a`),
  and `evidence/conformance/gc-stress-test262-2027-01-02/`.
- **Arrow lexical capture and DOM snapshot cleanup (item 7 site rerun):** arrow
  functions now capture lexical `this` and `new.target` on their closure object
  and restore both in `call_user`, tail-call, and script frames, with the GC
  marking the captured values; this removes MDN's Glean upload-worker
  `TypeError` retry loop. `dom_import_snapshot` now detaches unmapped stale
  nodes and drops their stale child links before custom-element upgrades,
  removing git-scm.com's pagefind `for(;this.firstChild;)` loop. Added
  regression tests `arrow functions capture lexical this and new.target` and
  `dom sync import detaches old tree before custom element upgrades`. All 12
  accessible sites completed with exit 0 and fresh Chrome reference captures:
  11 pass, github.com fails (top navigation paints but the hero h1 is not
  visible and 3 core-bundle syntax errors are logged at 42.4 s / 4.3 GiB peak
  RSS), and Stack Overflow/W3C remain `site refused the browser` (not retried).
  MDN and git-scm.com finish with zero script errors; every visible difference
  from Chrome on every site is listed in
  `evidence/compat-lab/item7-site-rerun-2027-01-02/`. Verification: `blood
  check` ok; `blood test --timeout 300` reported `picked=6557 executed=4827
  passed=6557 failed=0 skipped=8 refused=0 cached=1730`; `blood run xtask --
  status` passed with 0 violations. Current source declares 6,558 non-skipped
  tests and 7 `@skip` declarations (6,565 declarations total).
- **CSS layout fallback audit:** page-settable layout values in `ae-layout`
  now fall back instead of aborting or dropping content. Grid, flex, table,
  multicol, math, shape, ruby, vertical writing-mode, alignment, gap, sizing,
  font, and position values are normalized or caught at the block formatter
  boundary, with fallback subtrees rewritten to block display so table/grid
  re-entry cannot fail again. Fallbacks are counted through
  `used_unsupported_style_count` and `LayoutResult.unsupported_values`; depth
  guards, text shaping failures, and internal formatter invariants still
  return errors. Added
  `crates/ae-shell-headless/testdata/pages/unusual-values.html` and the
  `render unusual grid flex position values fall back and are counted` test.
  Verification: `blood check` ok; `blood test --timeout 300` reported
  `picked=6555 executed=4825 passed=6555 failed=0 skipped=8 refused=0
  cached=1730`; `blood run xtask -- status` passed with 0 violations. Current
  source declares 6,556 non-skipped tests and 7 `@skip` declarations (6,563
  declarations total).
- **Script performance and git-scm.com recursion fixes:** the window global now
  defines its own `Symbol.toStringTag` as `"Window"`, so jQuery's
  `$.isPlainObject(window)` no longer recurses into `globalThis` and
  jquery-ui's `Maximum call stack size exceeded` is gone; `document.referrer`
  and anchor/area URL components now follow the document base, removing
  git-scm.com's session.js error. Same-evaluation layout refresh reuses
  computed-style snapshots and cached style resolvers for style-only changes,
  shares resolver pass caches, and serves layout reads from the cached pass,
  cutting python.org live profile script time from 18.30 s to 13.68 s
  (local mirror `script_run` 13.93 s to 7.78 s) with zero script errors.
  git-scm.com release runs drop from 5.43 s script / 1.12 GB RSS with two
  errors to 1.37 s script / 683.6 MB RSS with zero errors; evidence in
  `evidence/compat-lab/item5-scripts-perf-2027-01-02/`. Verification:
  `blood check` ok; `blood test --timeout 300` reported `picked=6554
  executed=4825 passed=6554 failed=0 skipped=8 refused=0 cached=1729`;
  `blood run xtask -- status` passed with 0 violations. Current source declares
  6,555 non-skipped tests and 7 `@skip` declarations (6,562 declarations
  total).
- **Layout and content compatibility fixes:** script-side layout state now
  refreshes synchronously after same-evaluation DOM mutations in both the
  `WindowProxy` and `Embed` paths, with layout sessions, viewport propagation,
  document scroll offsets, and installed fonts preserved through refresh.
  Replaced images preserve intrinsic aspect ratio under CSS constraints, links
  inside `<select>` keep only the selected option painted while retaining
  intrinsic width, split transparent borders keep miter geometry, table-row
  heights apply, and absolute shrink-to-fit controls align without painting
  hidden option text. Live release checks pass on example.com (English and
  shaped Arabic), www.rust-lang.org, news.ycombinator.com, www.debian.org,
  www.python.org, and www.mozilla.org with zero script errors; evidence in
  `evidence/compat-lab/item4-layout-content-2027-01-02/`. Verification:
  `blood check` ok; `blood test --timeout 300` reported `picked=6551
  executed=4822 passed=6551 failed=0 skipped=8 refused=0 cached=1729`;
  `blood lint --json` reports 0 errors (2,866 findings: 258 warnings, 2,608
  advice); `blood run xtask -- status` passed with 0 violations. Current source declares
  6,552 non-skipped tests and 7 `@skip` declarations (6,559 declarations
  total).
- **Named/system fonts and headless parity:** filesystem font descriptors now
  parse weight/italic style suffixes and standard TTC collections, the standard
  loader deduplicates by path/PostScript and defers CJK-only collections to the
  on-demand fallback path, and workload faces without color glyph tables skip
  per-glyph color lowering. `ae-page` and `ae-shell-headless` share the same
  system-face loading, charset filtering, WOFF decoding, and full `GlyphText`
  path, confirmed byte-identical by the named bold/symbol fallback parity test.
  Wikipedia release runs finish in 8.43–8.77 s at 883–886 MiB peak RSS with
  zero script errors; evidence in
  `evidence/compat-lab/item3-system-fonts-2027-01-02/`.
- **Wikipedia idle redraw fix:** `window_idle_tick` now presents only when a
  timer/RAF turn mutates DOM or style, scrolls, or an active animation needs a
  frame (`InteractiveBrowser.tick_detailed`), and compiled JavaScript
  functions/call frames share a single constant pool instead of cloning it per
  function or call. Wikipedia release runs finish in 7.50–7.77 s at 732.9–739.3
  MiB peak RSS (target <10 s and <1 GiB) with zero script errors; evidence in
  `evidence/compat-lab/item2-wikipedia-idle-2027-01-01/`.
- **GitHub performance fix:** github.com now paints its first frame under 15 s
  in release runs (13.36–13.95 s across three runs, down from a >30 s style
  resolution hang). The resolver no longer clones inherited custom-property
  maps, parent styles, or hot-box facts per element; candidate matching uses
  indexed/bloom pruning; CSS collection parses once when no `@import` candidate
  exists; layout shares shaped runs; paint/lowering avoid display-list and
  style clones; glyph rasterization walks only active edges. Added the reduced
  `github-style-loop.html` regression fixture and evidence in
  `evidence/compat-lab/item1-github-perf-2027-01-01/`; the guarded fd 3 crash
  no longer reproduces on github.com.
- **Window chrome redesign:** the headed macOS shell now uses one calm tab row
  where the active tab is the address field, quiet tabs sit on the strip, and
  the shared light/dark palette in `chrome_theme.blood` carries oxblood as its
  only accent. New-tab, error, crash, and about pages share one layout with
  working buttons; context menu and find bar float on cards; chrome rendering
  is cached by document HTML and controls/hover paint over the rendered text.
- **Retina rendering:** chrome and page frames render at the window backing
  scale. Chrome text, icons, the mark, overlays, and page content stay sharp on
  Retina displays instead of being upscaled from 1x points.
- **Address search and hint:** address-bar input now goes through
  `resolve_omnibox_input`, so words search DuckDuckGo while URLs and hosts
  navigate directly; the empty-field hint reads "Search or enter address".
- **macOS app icon packaging:** `scripts/build-macos-app.sh` builds
  `Blood Engine.app` with `packaging/macos/BloodEngine.icns`, `Info.plist`, and
  the release shell/renderer binaries.
- **macOS live window behavior:** traffic-light events forward to AppKit,
  empty-strip drags start native window drags, double-clicks zoom, and entering
  full screen hides the empty toolbar.
- **CI portability fixes:** ChromeTabsSession detects early child exit on
  Linux, scripted-server idle grace covers slow platforms, and the SATB pause
  test warms up lazy allocations before measurement.
- **Verification (2027-01-01, macOS arm64, Blood 0.0.26):** `blood check` ok;
  `blood test --timeout 300` reported `picked=6543 executed=4813 passed=6543
  failed=0 skipped=8 refused=0 cached=1730`; `blood lint --json` reported
  0 errors, 251 warnings, 2,586 advice (2,837 findings); `blood run xtask -- status`
  passed with 0 violations. Current source declares 6,544 non-skipped tests and 7
  `@skip` declarations (6,551 declarations total).

## [0.1.0] — 2026-12-30

Initial Blood Engine release plus the 80d9660b parity wave through T243 and the
wave-2 gap closures (T245–T278) merged on current main. Every Blood package is
version `0.1.0`; the workspace pins toolchain **0.0.26** in
[`workspace.blood`](workspace.blood). The tree is
documented under `blood-engine/`; the Rust reference remains unchanged.

**Parity target: Aux Engine `80d9660b` (Dec 24, 2026).** The port started from
the Dec 14 commit `47e5ce48`; 730 upstream commits followed. The current tree
ports a substantial subset of those changes and is a **parity port in
progress, not full 80d9660b parity**; exact remaining gaps are documented per
crate in `PORT_STATUS.md` files, [docs/PARITY.md](docs/PARITY.md), and
[docs/STATUS.md](docs/STATUS.md).

### Added

- Blood workspace (`workspace.blood`) with members `crates/*`, `devtools-ui`,
  `xtask`, `bindings`, `fuzz`, and `cli`, pinned to Blood toolchain **0.0.26**.
- **56 Blood crate packages** under `crates/`, mirroring the Rust workspace
  one-for-one including the 80d9660b additions `ae-idl` and `ae-page`. 55 crates
  are classed complete for ported API/module/test scope (with documented gaps
  and limits); `ae-js-vm` is partial. **53 packages carry `PORT_STATUS.md`**
  (`ae-base`, `ae-jit-masm`, and `ae-js-syntax` record limits in module
  comments and docs).
- **Five ancillary packages:** `xtask` (22 tests, including the Blood-native
  `xtask status` workspace/docs integrity audit), `bindings` (19 tests),
  `devtools-ui` (7 tests), the **`fuzz`** package (**262 tests; 88 targets**:
  all 62 upstream libFuzzer targets at `80d9660b` plus 26 Blood-only targets —
  `jit_diff` and 25 extended parser/codec/network targets — with **82 upstream
  seed files** across 42 target seed directories and a registry/coverage
  checker), and **`cli`** (0 tests; root CLI wrapper for `ae-shell-headless`
  with `entry: "cli.headless.main"`).
- Buildable CLI/library entry points: `blood build cli.headless.main -o
  ae-shell-headless` (eval/render/serve CLI), `blood build ae.shell.main -o
  ae-shell` (`eval` and `replay --surface headless --ipc-worker`), and
  `blood build ae.embed.ffi --emit cdylib|staticlib` exporting
  `aux_engine_abi_version`/`aux_engine_eval` (T224 adds
  `aux_engine_contract_version`/`aux_engine_host_roundtrip`; `ABI_VERSION`
  remains `1` and the C header does not yet declare the new exports).
  `ae-shell` declares `entry: "ae.shell.main"`; `cli.headless.main` is the
  supported headless entry because Blood 0.0.26 rejects a non-root package's
  `main` with `needs` as a binary entry.
- Ported unit and integration test suites across the workspace, with vendored
  fixtures under package `testdata/` directories, generated data tables, and
  embedded full corpora in `.blood` files. Current source totals: **1,494
  `.blood` files, 1,189,217 lines** across 56 crates and 5 ancillary packages
  (61 entries), declaring **6,543 non-skipped tests and 7 `@skip`
  declarations** (6,550 declarations). The full macOS run picks 6,542 (the
  Linux-only Vulkan test is skipped on macOS) with 8 runtime skips.
- Documentation set under `docs/`:
  [ARCHITECTURE.md](docs/ARCHITECTURE.md), [CRATE_MAP.md](docs/CRATE_MAP.md),
  [STATUS.md](docs/STATUS.md), [PARITY.md](docs/PARITY.md),
  [CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md),
  [BUILDING.md](docs/BUILDING.md), [TESTING.md](docs/TESTING.md),
  [PORTING.md](docs/PORTING.md), [CONVENTIONS.md](docs/CONVENTIONS.md),
  [SECURITY.md](docs/SECURITY.md),
  [RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md), and
  [`fuzz/README.md`](fuzz/README.md).
- MIT [`LICENSE`](LICENSE) copied from the upstream Aux Engine license.
- **CI workflow (2027-01-01):** add `.github/workflows/ci.yml` with separate
  `blood check` and `blood test` jobs on macOS arm64, Linux x86-64, and Linux
  arm64 runners; install Clang on Linux and pinned Blood 0.0.26 from the
  release installer, then run the workspace check and test suite.
- **Full Test262 tier 0 rerun (2027-01-01):** the full non-staging tier-0
  corpus (52,336 cases) was rerun on `c1c4d1eb0`; 42,410 passed, 9,923 failed,
  1 harness error, 2 timeouts, 0 missing/duplicate. Versus `14c369c39`
  (36,794 passed) this is +5,617 improvements and 1 regression, the documented
  `built-ins/encodeURIComponent/S15.1.3.4_A2.4_T1.js` lone-surrogate sentinel
  collision; versus `028245b1` there are 0 regressions and +2,362 improvements.
  A preliminary sweep exposed 60 additional regressions from earlier built-in
  work; they were fixed (Math descriptors, primitive String symbol lookups,
  `matchAll` validation, String-wrapper own keys, array length error order,
  proxy `for..in`, TypedArray `toLocaleString`, and `RegExp.prototype.compile`
  subclass checks) before the final run. Evidence:
  `evidence/conformance/test262-full-tier0-c1c4d1eb0-summary.json` (sha256
  `9eadcc66ba4b4fb386df09d04e926996677d2da508045aa71bf714c3874d6151`) and
  `evidence/conformance/test262-full-tier0-c1c4d1eb0-2027-01-01.json.gz` (sha256
  `f9622a01e3d3005881ff86dca368c69231169b6e91755730d4197b42f3f52da6`).
- **Heap script call frames (2027-01-01):** plain synchronous
  script-to-script calls in `ae-js-vm` now suspend caller frames on a heap
  stack and trampoline returns and throws instead of recursing through native
  Blood frames; `sum(10000)` returns `50005000`, caller registers, lexical
  environments, and try/catch/finally unwinding stay intact, suspended frames
  are GC-marked, `MAX_CALL_DEPTH` is 16,384, and native re-entry remains capped
  at 128 to protect callbacks, proxies, constructors, generators, and async
  resume. Tests cover deep recursion, environment preservation, throw/finally
  unwinding, and GC stress.
- **Live window site sample (2027-01-01):** `ae-shell window` loaded ten
  signed-out public sites on macOS with PNG screenshots, timings, peak memory,
  and script-error diagnostics under
  `evidence/compat-lab/live-window-10-2027-01-01/`; window receipts now include
  truncated script error messages. The first common script error was fixed:
  single-statement lexical restrictions no longer leak into nested function,
  arrow, block, or class static-block bodies, removing the syntax errors on
  MDN and rust-lang.org (rust-lang.org then reports no script errors) and
  covered by a syntax regression test. All ten sites rendered (1024x768 PNG
  screenshots); six had zero script errors and five errors remained across
  Wikipedia, MDN, lite CNN, and git-scm (`report.json` sha256
  `cb87e3eb46b89c881aaf6d853c0e8c197b81386fdf5bd52ff6211eb3b7558eaf`).
- **Window network content (2027-01-01):** `ae-shell` installs the queued
  script fetch bridge in `InteractiveBrowser` and pumps fetch/XHR requests after
  page scripts, evaluation, and timer frames; HTTP(S) external stylesheets are
  fetched and have relative URLs rewritten before inlining for layout; window
  render options carry the document URL and TLS entropy seeds so images and web
  fonts load. Script fetch enforces page-origin CORS with the shared response
  check, same-origin credentials, opaque `no-cors` responses, and preflight
  requests; only `file:` documents may load or navigate to `file:` scripts,
  stylesheets, links, redirects, and forms. Tests cover the bridge, credentials
  and preflight behavior, HTTP stylesheet/image/font loading, and the four
  local-file refusal routes.
- **Callback GC permission (2027-01-01):** `ae-js-vm` permits automatic arena
  collection inside user callbacks invoked through `Function.prototype.call`,
  `Function.prototype.apply`, bound functions, and Array iteration callbacks
  (`forEach`, `map`, `filter`, `reduce`, `sort`), rooting species results,
  filter/flatMap collections, reduce accumulators, and sort snapshots across
  callbacks. A webpack-style module bundle allocation probe reduced macOS peak
  RSS from 1.35 GB to 103 MB and peak live cells from 985,585 to 48,739
  (`evidence/conformance/webpack-callback-gc-2027-01-01.json`, sha256 `9bc18cd73ab3cde944b5396edc6ceee71d363531ed18cd344dc07cd574a563a8`).
  The selected 9-suite Test262 tier0 scope also passed **1,328/1,328** with
  `--gc-stress` (0 failed, 0 harness errors).
- **Common built-in behavior (2027-01-01):** `ae-js-vm` fixes ECMAScript
  whitespace handling in trim and adds trimLeft/trimRight aliases; descriptor
  canonicalization, validation, and array/typed-array/arguments handling for
  Object.defineProperty and Object.defineProperties; Promise combinators
  including allKeyed and allSettledKeyed, try, withResolvers, capability and
  species checks, observable catch/finally/then, self-resolution, and
  asynchronous thenable adoption; RegExp prototype accessors, escape, compile,
  species, observable symbol methods, and String Iterator; strict iterator
  protocol for destructuring and spread with rest-object exclusion.
- **Everyday built-ins (2027-01-01):** `ae-js-vm` adds the Date setters and
  locale/date string methods, String locale casing and `String.raw`, Set
  union/intersection/difference/symmetricDifference/isSubsetOf/isSupersetOf/
  isDisjointFrom, Object.groupBy and Map.groupBy,
  Object.getOwnPropertyDescriptors, `__defineGetter__`/`__defineSetter__`/
  `__lookupGetter__`/`__lookupSetter__`/`__proto__`, Array.fromAsync and
  Array.prototype.toLocaleString, Number/BigInt toLocaleString, and the
  remaining Math functions (`cbrt`, `log2`, `log10`, `log1p`, `expm1`,
  hyperbolic and inverse hyperbolic functions).
- **Nested-call GC safety (2026-12-31):** `ae-js-vm` automatic arena
  collection now runs at safepoints in nested interpreter frames whose ancestor
  frames are rooted at call boundaries, while keeping the then-current `MAX_CALL_DEPTH = 128`.
  Suspended await/thenable frames, environments, awaiting values, and async
  result promises are rooted; native callbacks, native constructors, proxy
  traps, coercion hooks, and unrooted host re-entries suppress nested
  collection. The new `nested calls collect automatically and record peak live
  cells` test covers nested collection, peak live cells, reachable globals, and
  depth-limit cleanup; a 100,000-object/string nested-allocation probe reduced
  peak RSS from 253.5 MiB on `1e97898c` to 28.0 MiB on `028245b1b`
  (`evidence/conformance/nested-call-gc-028245b1-2026-12-31.json`).

### Wave-2 gap closures (T245–T278, 2026-12-31)

The wave-2 tasks closed most feasible remaining `80d9660b` gaps without adding
new packages or changing the workspace version/toolchain:

- **Shell/headless/page:** `ae-shell-headless` ported all 14 remaining
  upstream tests (7 progressive loading, 6 module graph, dynamic stylesheet),
  closed all 51 skipped blocker declarations plus all SVG blockers, added real
  8 MiB-stack 10k-deep rendering (`r01`) and measured phase-trace HTTP hop
  timing: **314 active tests, 1 skipped declaration** (manual golden helper).
  `ae-page` closed all dependency skips (Path2D/readyState/numeric named
  access, 11 async/streaming fetches, login TLS/H2 session pooling/cookie
  jar): **127 active tests, 1 skipped declaration**. `ae-shell` added retained
  command-level `ViewportRenderer`, scroll-only reuse/tile/sprite grouping,
  full AppKit `NSTextInputClient`/`interpretKeyEvents:`/screen-rect/plain-key
  routing, WebDriver durable storage runtime/live bounds, Wayland plan, and 31
  new upstream tests: **230 active tests** (`ae-appkit` 21, 251 combined); 60
  upstream shell test functions remain unported.
- **Embed/storage/process:** `ae-embed` ported all 5 JS persistence tests,
  added shared IndexedDB cross-tab upgrades/durable restart,
  `LocalStorageBackend`, opt-in real OS storage child, per-view database
  transport, external CSS invalidation, and interrupt/LocationRequested
  parity: **112 tests**. `ae-ipc`/`ae-kernel`/`ae-renderer` gained real POSIX
  SHM/memfd/seals/`SCM_RIGHTS`/process supervision, forked OS storage child
  SIGKILL recovery, descriptor-bearing `LoadDocumentShm`/`AttachFonts`/
  `AttachRing`, sealed `BulkCommand`/bulk credit, socket timeouts,
  surface/fence handles, and renderer realm interrupt/cancel: **37 / 48 / 28
  tests**. `ae-storage-kv` gained concurrent shared group commit/shared-mutex
  coalescing, lazy `PinnedSnapshot`/CoW, exact `DurableStore.transaction` base
  reads/bytes, and blob-local snapshot errors: **38 active tests, 2 skipped
  heavy gates** (`ae-storage` 93 tests).
- **VM/JIT/style:** `ae-js-vm` completed guarded-region runtime execution/
  telemetry/forced deopt, loop-OSR interpreter hook, VM interrupt latch, and
  script-tier execution, and closed test262 tier1–3 parity on the selected
  9-suite scope (**284 tests**; `ae-jit` **273 tests**). Typed `PropertyId`
  `ComputedStyle` storage (`PropertyMap`/`PropertyIdSet`/`CssomColorTokens` +
  `property_index`) migrated across style/layout/paint/render-tree/runtime/
  js-vm/page/shell/headless (`ae-style` **337 tests**).
- **GPU/WebGPU/WebRTC/PDF/a11y/text/wasm:** `ae-gpu` added tight layer bounds,
  persistent glyph-atlas buffer cache, and render-pass wrapper (**56 tests**;
  `ae-raster` 91 with sampled scene pipeline/sprite compositor grouping);
  `ae-webgpu` added CPU resources/pipelines/bind groups/command encoder/
  render+compute execution/shader cache (**20 tests**); `ae-webrtc` added SDP
  fingerprint/mux, STUN integrity/fingerprint, ICE checks/role conflict, TURN
  allocation/auth/nonce, DTLS/SRTP/SCTP models, UDP loopback (**35 tests**);
  `ae-pdf` added blend modes, soft masks, Separation/DeviceN/Lab, function 0/4
  shadings, stroke/uncolored patterns, text mode 3/widths, Type0 widths/
  UseCMap, ICCBased/Indexed bases, ShadingType1, softmask TR/BC/G/Matte, DCT
  Decode, T.6 uncompressed, Type1 encodings (**64 tests**); `ae-a11y` runs the
  full pinned static WPT corpus (1,188 rows: accname 510, wai-aria 264,
  html-aam 362, core-aam 8, svg-aam 44; **179 tests**); `ae-text` added
  composite CBDT/EBDT PNG components, `ClusterGlyphs`, zero-copy TTC scan,
  Borrowed blob (**258 tests**); `ae-wasm` added `CallSession`/`CallStep`/
  `HostAbort`/`resume_call`/deferred start/tags (**180 tests**).
- **Net/testing:** `ae-net` added resolver config/split-horizon fallback,
  Happy Eyeballs racer, `ReactorHandle` queue envelope, per-request TLS
  override, range revalidation, H2 multi-chunk fix, and 1/100 MiB bulk tests
  (**503 tests**); per-hop fetch timing spans/phase trace landed in T260.
  `ae-testing` added a real Chrome WebDriver session/`measure_chrome_tabs`,
  live wptserve document/include/cookie bridge, and Test262 module OSR
  evidence (**388 tests**; `ae-devtools` 20).
- **Verification snapshot (2026-12-31, macOS arm64, GC-hardened tree at
  `14c369c39`):** `blood check` ok; `blood test --timeout 240` ->
  `ok listed=0 picked=6499 executed=4698 passed=6499 failed=0 skipped=8
  refused=0 cached=1801`; `blood test fuzz --fuzz 8` -> `picked=88 executed=88
  passed=88 failed=0 skipped=174 refused=0`; `blood lint --json` ->
  `count=2655 errors=0 warnings=202 advice=2453`; `blood run xtask -- status`
  -> 0 violations; Markdown links/anchors -> 0 broken. Linux: final wave-2
  Docker Ubuntu 24.04 arm64 run on the merged tree passed
  **6,445/6,445 passed / 0 failed / 57 skipped / 0 refused** (`blood check`
  ok); the boat.dev Linux x86_64 Ubuntu 24.04 VM run on the GC/crypto tree
  passed **6,448/6,448 passed / 0 failed / 57 skipped / 0 refused** (see
  [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md)); the
  pre-wave-2 tree run was 6,105/6,105 with 125 skips.
- **Conformance:** selected 9-suite Test262 scope matches Rust `80d9660b`
  exactly: tier0 1,328/1,328, tier1 377/1,328, tier2 1,311/1,328, tier3
  949/1,328 (tier2 deoptimized 0; unavailable 17/17/173 matching Rust;
  deoptimized 934/0/206); WPT remains **677/678** and top-sites 100/100.
- **Remaining honest gaps:** live Chrome/WindowServer/Wayland/Linux x86_64
  evidence; 60 unported upstream `ae-shell` test functions; PDF JPX/JBIG2/
  encryption/linearization/full CFF-CID/remote fetch; Test262 full tier1–3
  corpus (full tier0 result in [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md));
  kernel no separately built execve/seccomp storage binary, decoder/GPU OS
  children, or renderer reader thread; net no mio/OS reactor thread or
  in-flight cancellation, caller-driven Happy Eyeballs/resolver; security
  external interop/crypto audit; legacy compatibility APIs (`ae-ipc-schema`
  aliases, legacy `ae-storage` IndexedDB API, `ae-embed` `ABI_VERSION` 1);
  and lint debt.

### 80d9660b parity wave (T149–T243)

This wave merged a substantial subset of upstream `80d9660b`, not full parity.
The T211–T215 slices are now merged along with later T217–T243 work.

- **New crates:** `ae-idl` (6 tests: AST/parser/validator/Rust+fuzz+Vest
  codegens/CLI, byte-for-byte differential parity) and `ae-page` (127 active
  tests, 1 skipped declaration, 128 declarations: the manual golden helper after
  wave-2 closed all dependency skips; render/load/paint/layout/frames/settle/
  progressive/color-glyph v0/phase trace, T212 full color-glyph provider,
  T231 SVG runtime/image integration, T234 WOFF1/WOFF2 loading through
  `ae.text` decoders, T239 ten unskipped decoration/clone/select/mask-image/
  selection/animation-throttle tests). `ae-storage-kv` now includes the durable
  paged CoW B+tree v2 with CRC32C meta pages, WAL/torn-tail recovery, blobs,
  checkpoints, and crash sweep (38 active tests, 2 skipped heavy gates after T264);
  `ae-storage` adds the IndexedDB server/proto/wire/service bridge (93 tests,
  all 20 upstream integration tests), and T232 adds the kernel storage channel
  adapter/IDB batch round trip and durable bucket handle cache.
- **JavaScript runtime and compiler pipeline (`ae-js-vm`, 284 tests,
  partial):** XHR, Canvas2D/OffscreenCanvas/PNG/DOMMatrix, Performance
  Timeline, MessageChannel, requestIdleCallback, FontFace, XPath/XSLTProcessor,
  HTML extras, IndexedDB JS bindings, rejection events; classic/module Workers
  with `importScripts`/`WorkerLocation` and realm-switched timers (T149);
  explicit arena mark-and-sweep object/string reclamation with free-list reuse
  (T153); stack-safety and Array `map` length/sparse Test262 fixes (T161);
  T214/T229 clamped `Element.scrollTop`/`scrollLeft`, scroll methods,
  `scrollIntoView`, queued/coalesced `scroll` events, and persisted offsets;
  T237 exception routing/var env/BigInt/arguments/Array.from/descriptors/
  resizable views, bringing the 9-suite Test262 CI **tier0** scope to
  **1,328/1,328** with 0 crashes and 0 harness errors.
  `ae-codegen` (61 tests) adds T218 full Arm64/x86-64 assemblers and
  emulators, CFG IR, CFG compiler, stack maps and deopt points; `ae-js-bytecode`
  derives `Op` `Copy`. `ae-jit` (273 tests) adds T227 script-tier/region
  planner deltas and 17 deopt/tier2 tests; T242 aligns test262_vm tier2/variant
  expectations with 80d deferred-boundary planner semantics. `ae-wasm` reaches
  180 tests (173 upstream plus 7 compatibility/API tests) with T186 threads/memory64/GC deltas.
- **Networking (`ae-net`, 503 tests):** T151 default certificate issuer
  verification; T172 NET-12 typed certificate errors, strong-crypto chain
  checks, CT SCT parsing/verification, CRLite cascading Bloom filters,
  partition-isolated session/KX-hint store, certificate exceptions/
  interstitials, ECH config/policy/acceptance, client-certificate import/
  resolver selection; T185 NET-08 Clear-Site-Data, persistent HSTS/cache,
  cookie policy, No-Vary-Search, 206 ranges, code cache; T190 SVCB/HTTPS DNS,
  Happy Eyeballs v3, DNS cache, H2/H3/HTTP1 64 KiB header/MIME/CSP/CORS fixes;
  T194 polled `NetworkService`, `H2Pool`, SAN coalescing, resolver coalescing,
  shared cookie loader, disk-cache hooks, 304 revalidation; T203 two-tier disk
  cache, memory byte-budget LRU, deterministic stale-while-revalidate queue,
  cookie persistence, No-Vary-Search disk/partial lookup, multipart 206; T215
  RFC 5861 stale-if-error fallback, bounded SWR queue with telemetry and
  service pump auto-drain, per-entry disk index digests, and incomplete partial
  set persistence/promotion; T228 Brotli `Content-Encoding: br` and raw DoH
  Brotli body decoding.
- **Graphics/text/codecs/PDF:** `ae-gpu` (56 tests: 55 macOS-runnable + 1
  Linux-only) adds T188 native macOS Metal IOSurface shared surfaces and
  `MTLSharedEvent` timeline fences, T177 swapchain deltas, T141 SPIR-V
  interface fixes, T220 parity audit, T235 R20a GPU raster core (retained
  target, 12 AOT pipelines, strip/glyph/compute passes, live Metal tests), and
  T238 unsnapped quad integration. `ae-raster` (91 tests) adds R15/R16/R17
  slices, T220 R19 compact formats/analytic AA/fast rasterizer, T231 analytic
  SVG coverage, and T238 `HybridRasterizer` wiring to the R20a GPU core with
  live Metal parity and shader consolidation into `ae-gpu`. `ae-text` (258
  tests) adds T166 font matching/variation/synthetic styles/unicode-range/
  font-display/COLRv1/CPAL/WOFF1/WOFF2/packed shaping/R14 helpers, T209
  COLRv1 variation deltas/clip2/PaintGlyph2, EBDT/CBDT bitmap formats, CoreText
  hidden UI fonts, T228 Brotli-backed WOFF2, and T234 callback-free WOFF1
  decoding. `ae-codec` (109 tests) adds BMP/ICO/CMYK JPEG/gain maps/scaling/
  unified animation/Exif and the **full RFC 7932 Brotli decoder with static
  dictionary/transforms (T210)** plus AVIF/JXL fail-closed sniffing. `ae-pdf`
  (64 tests) adds display lists and a software vector renderer (T163), image
  XObjects/inline images/clipping/shadings/patterns (T206), CMaps/Type0/
  encodings (T198), DCT/CCITT, and Form Matrix application. `ae-shader` (19
  tests) adds T141/T177/T220 MSL/SPIR-V fixes and validates the R20a shader
  corpus (T235); `ae-xslt` (69 tests) adds T142 recursion bounds and T226 keys/
  variables/attribute-sets/namespaces/number fixes plus WPT fixtures.
- **Rendering/style/layout:** `ae-dom` (198 tests) adds T217 atoms/indexes,
  shared immutable attrs, typed `DomDelta`, flattened slots, tracked-animation
  bounds/deadline APIs, SMIL timeline, CDATA/PI/tables/scroll offsets, and T225
  canvas path fill/stroke/blends/cross-canvas blit/slot revisions (all 33 new
  upstream DOM tests). `ae-css` (336 tests) adds CSS Shapes L1 (T168), T182
  filter/font/media/section48 parser fixes, T208 R13/R14 font/text wiring, and
  T219 viewport-relative value absolutization. `ae-style` (337 tests) adds the
  854-property webref registry with honest `CSS.supports`, T182 computed-value
  fixes, T208 style wiring, and T219 COW custom properties/CSSOM transform
  serialization/cascade and `@scope` caches/UA and presentational hints/marker
  animation. `ae-layout` (572 tests) adds shape float exclusion, R16 3D
  transform value core, R17 SVG path/SMIL geometry, T208 `ch` unit/font-text
  wiring, T214/T229 nested scrollport projection and persisted offsets, T231
  markers/feImage/patterns/textPath, and T239 cloned inline edges. `ae-paint`
  (165 tests) adds R15 blend/mask/backdrop/filter/clip-path/border-image, R16
  projected paint/hit testing, R17 SVG software renderer/filter graphs, T208
  text paint wiring, T214/T229 nested scrollport translation, T231 SVG markers/
  feImage/patterns/analytic fill/stroke AA, and T239 inline box decorations/
  vertical text decoration lowering. `ae-raster` (91 tests) adds R15/R16/R17/
  R19/T231/T238 slices. `ae-runtime` (258 tests) adds T173/T202/T214/T229
  scroll and content deltas, T231 SVG vector/SMIL handler, and T239 decoration
  carrier updates. `ae-compositor` (15 tests) adds `FramePacer` and retained
  `LayerTree`.
- **Platform/kernel/shell/embed/testing:** `ae-kernel` (48 tests),
  `ae-renderer` (28 tests), `ae-ipc` (37 tests), and `ae-ipc-schema` (58 tests)
  add v6 handshake hardening, T207 frame model/`DecoderService`, T211 renderer
  v6 page routing/kernel ring book/IPC SHM ring and descriptor models/decoder
  sandbox handshake, T223 full typed `KernelToRendererV6`/`RendererToKernelV6`
  messages/domain bridge/codecs/tests, T232 kernel storage channel adapter/
  IDB batch round trip, and T241 `SharedBrowserKernel`/
  `IsolatedSession.with_browser_kernel`/per-tab process references. `ae-sandbox`
  (30 tests) adds per-role Seatbelt profiles and scoped policy; `ae-appkit`
  (21 tests) adds rich events/IME/surfaces (T179/T196); `ae-shell` (237 tests)
  adds WebDriver backend/broker/PresentBuffer/perf-lab/retained scene cache,
  T213 WebDriver loopback CLI/window flags/context menu/find bar/icons/
  `CachedViewport` dirty chunks, T233 shared-kernel live tabs/retained viewport
  scene/hit-test/sprite caches/script directives/WebDriver HTTP+file fetch, and
  T241 shared-kernel `InteractiveBrowser` tabs/fixed+sticky scene diff/
  `HostPage`+AppKit surface lifecycle/attach_cycles/assert_host_clean/mid-text
  IME/WebDriver window states/Wayland smoke plan. `ae-shell-headless` (314
  active tests, 1 skipped declaration) adds WebDriver backend/CLI/loopback
  server, phase trace/script tiers/probe/tolerant layout, T191/T204/T236/T240
  deltas including 71 ported upstream tests, `SharedSubresourceCache`, and
  stylesheet URL bases (wave-2 ported all 14 remaining upstream tests). `ae-devtools` (20
  tests) adds WebDriver Classic HTTP router, BiDi dispatcher/events, and
  HTTP/WebSocket transports; `ae-embed` (112 tests) adds host contract v2/v3,
  navigation coordinator, storage adapters/database thread/broker, module
  scripts, and T224 tick_detailed/CSS animations/SPA/history/dynamic scripts/
  script tiers; `ae-embed-ffi` (17 tests) adds contract-version/host-roundtrip
  exports. `ae-testing` (388 tests) adds receipt v2/replay/WPT server/prelude/
  memory/startup/runner deltas, perf_lab/js_micro/reftest/IDL cache/startup/
  Test262 VM deltas, T207 R03/sandbox renderer tests, and T242 Test262 VM
  expectation alignment.
- **Smaller deltas:** `ae-a11y` (179 tests) AAM/style-projection/WPT corpus;
  `ae-audio` (30) `OfflineAudioContext`; `ae-webnn` (12) rank-8
  broadcasting/tensor ops; `ae-webrtc` (35) signaling/ICE/STUN state machines;
  `ae-webgpu` (20) WebGPU limits/validators; `ae-gc` (79) external bytes/
  remembered set/write barriers/moving collections/deferred compaction;
  `ae-embed-ffi` (17) C ABI/contract exports; `ae-extensions` (27) manifest/
  patterns/rules/storage/messaging; `ae-regex` (60) linear Pike VM/backtracker;
  `ae-url` (72) `URLSearchParams.parse_query`/WPT rows; `ae-encoding` (68)
  3,889 WPT rows + ISO-8859-8 fix; `ae-html` (46)/`ae-xml` (32)/`ae-webidl`
  (3)/`ae-workers` (12) T221 processing-instruction/depth/strip-text/charref/
  exposure/structured-clone deltas; `ae-storage` (93)/`ae-storage-kv` (38
  active, 2 skipped heavy gates) durable engine deltas; fuzz T222 grows to
  **88 targets/262 tests/82 seeds**.
- **Conformance records:** Test262 9-suite CI tier0 scope went from the T161
  record of 1,201/1,328 to **1,328/1,328** in T237 (0 crashes, 0 harness
  errors, rc=0); T152 baseline and T161 records remain in
  [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md). WPT css-color
  went from an aborted T152 baseline to 313/7 (T173), 315/5 (T187), 319/1
  (T199), 316/4 (T202 branch run), 321/321 (T214 pre-run), and is **321/321**
  in the final T243 run; css-display is **225/226** (only
  `run-in/run-in-replaced-001.xht` fails, the same as Rust `80d9660b` on the
  same host; upstream test/reference text inconsistency); css-nesting
  **17/17**; css-shadow **114/114** (T243). Total **677/678**, matching Rust
  same-host. Top-sites synthetic 100-app gate remains 20 batches × 5 apps =
  100/100 passing (latest recorded T152/T187; not rerun for T237/T243). Full
  records, caveats, and evidence paths are in
  [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md).
- **Lint debt:** `blood lint --json` reports 0 errors and 2,874 findings (243
  warnings, 2,631 advice; exit 1). Dominant rules: `needless_clone` 2,298
  (1 warning + 2,297 advice), `unwired_export` 137, `shadowed_param` 96,
  `unmarked_copy` 80, `clone_in_loop` 47. No lint config disables were added. See
  [docs/TESTING.md](docs/TESTING.md#lint-status).

### Verification

- `blood check` — `ok: check` (whole workspace).
- `blood test --timeout 240` — the last recorded full run at `028245b1b` passed
  `ok listed=0 picked=6542 executed=6541 passed=6542 failed=0 skipped=8
  refused=0 cached=1` on macOS arm64. The current tree declares 6,543 non-skipped
  tests and 7 `@skip` declarations (6,550 declarations), so the macOS full run
  picks 6,542 because the Linux-only Vulkan test (`ae.gpu.live linux vulkan
  portable device computes via wgsl spirv`) is skipped on macOS, which
  reported 8 runtime skips. Skips are documented platform/upstream
  `@skip` declarations (1 manual golden helper each in `ae-page`/
  `ae-shell-headless`, 2 `ae-render-tree` timing harnesses, 2 `ae-storage-kv`
  heavy gates, 1 `ae-style` WPT skip, plus the Linux-only `ae-gpu` test). See
  [docs/TESTING.md](docs/TESTING.md) for the exact list.
- `blood test fuzz --fuzz 8` — picked=88 executed=88 passed=88 failed=0
  skipped=174 refused=0 — 88 seeded targets × 8 cases; 174 non-seeded tests
  skipped in fuzz mode.
- `blood lint --json` — `count=2874 errors=0 warnings=243 advice=2631` (exit
  1; findings documented in [docs/TESTING.md](docs/TESTING.md#lint-status)).
- `blood run xtask -- status` — status audit passed: 0 violations (workspace
  membership, relative links, package-attached numeric claims).
- Markdown link/anchor checker — 0 broken relative links/anchors across
  `README.md`, `CHANGELOG.md`, `docs/*.md`, and `fuzz/README.md`.
- Linux evidence: an earlier pre-wave-2 full Docker **Ubuntu 24.04 arm64**
  run passed **6,105 picked / 6,105 passed / 0 failed / 125 skipped / 0
  refused** (`blood check` ok); the final wave-2 Linux Docker run passed
  **6,445/6,445, 0 failed, 57 skipped, 0 refused** (`blood check` ok); the
  boat.dev Linux x86_64 Ubuntu 24.04 VM run passed **6,448/6,448, 0 failed,
  57 skipped, 0 refused** (recorded in
  [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md)); earlier live
  x86_64 Ubuntu 24.04 evidence (pre-wave) was 4,542 passed / 0 failed / 37
  skips / 0 refused, with T141 lavapipe compute and T138/T141 aarch64
  seccomp/Landlock probes.
- Buildable entry points verified during the T149–T243 wave: `blood build
  cli.headless.main -o ae-shell-headless`, `blood build ae.shell.main -o
  ae-shell`, and `blood build ae.embed.ffi --emit cdylib|staticlib` exporting
  `aux_engine_abi_version`/`aux_engine_eval` (plus T224 contract exports);
  `blood build ae.shell.headless.main` remains rejected by the non-root `needs`
  restriction.
- Blood toolchain: 0.0.26 (`blood 0.0.26`), pinned in
  [`workspace.blood`](workspace.blood); release identity Blood Engine 0.1.0.
- Rust reference tree untouched; existing Rust working-tree state was left
  as-is.

### Known limitations

- Experimental, pre-alpha; not production software. See
  [docs/SECURITY.md](docs/SECURITY.md).
- Not full 80d9660b parity and not full browser conformance. Remaining gaps
  include Test262 beyond the selected 9-suite scope (the selected scope matches
  Rust tier-for-tier; the full tier0 corpus run recorded 40,048/52,336 passed,
  12,287 failed, 1 harness error, and 0 timeout/crash in
  [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md), rerun with
  identical counts on `028245b1b` with the nested-call GC fix; full tiers 1–3
  remain unmeasured), WPT suites
  beyond css-color/display/nesting/shadow, the same-host upstream `run-in`
  failure, **60 unported upstream `ae-shell` test functions**, PDF JPX/JBIG2/
  encryption/linearization/full CFF-CID/remote fetch, kernel no separately
  built execve/seccomp storage binary/decoder-GPU OS children/renderer reader
  thread, net no mio/OS reactor thread or in-flight cancellation, security
  external interop/crypto audit, legacy compatibility APIs (`ae-ipc-schema`
  aliases, legacy `ae-storage` IndexedDB API, `ae-embed` `ABI_VERSION` 1),
  live Chrome/WindowServer/Wayland/Linux x86_64 evidence. Full per-crate limits are in
  `PORT_STATUS.md` and [docs/PARITY.md](docs/PARITY.md).
- Cryptography, TLS 1.3, X.509, QUIC, HTTP/3, and the T210 Brotli decoder are
  unaudited clean-room implementations; external interop evidence is limited to
  loopback OpenSSL 3.6.3 TLS 1.3/HTTP/1.1 probes (no external QUIC/HTTP3/DNS
  interop); JS WebCrypto realms are seeded from system entropy with a per-realm CSPRNG
  (ShadowRealm/Worker derived keys), and automatic allocation-debt GC at
  interpreter safepoints, including nested interpreter frames with rooted
  ancestor frames (native callbacks still suppress collection), keeps
  long-running page memory flat; seeded
  deterministic TLS signers are unaudited; network tests are loopback-only.
- Native Metal routes portable `Device` on macOS arm64 only when an
  `allow_ffi: true` root provides `MetalFfi`; portable Vulkan routes to native
  `VulkanDevice` via `VulkanFfi` on every host with typed `BackendUnavailable`
  off Linux/missing `libvulkan.so.1` (no software fallback). T188 shared
  surfaces/timeline fences, T235/T238 GPU raster core, and T255
  tight-bounds/glyph-atlas cache/render-pass wrapper are live-verified
  same-process on macOS only; Linux lavapipe compute evidence is from T138/T141
  and the wave-2 Docker run passed 6,445/6,445; no physical GPU was
  exercised; non-coherent paths and async/cross-process fence handoff are
  untested.
- Opt-in Linux seccomp/Landlock bridge was live-probed on native aarch64 Docker
  (seccomp `EPERM`, Landlock apply); x86_64 seccomp only under qemu emulation;
  default Linux sandbox enforcement remains `PR_SET_NO_NEW_PRIVS` only.
- Lint debt remains at 2,874 findings (0 errors; 243 warnings, 2,631 advice)
  after the parity waves, deferred for focused cleanup.

### See also

- [docs/STATUS.md](docs/STATUS.md)
- [docs/PARITY.md](docs/PARITY.md)
- [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md)
- [docs/TESTING.md](docs/TESTING.md)
- [docs/SECURITY.md](docs/SECURITY.md)

[0.1.0]: https://github.com/robzilla1738/aux-engine
