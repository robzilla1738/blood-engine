# Changelog

All notable changes to **Blood Engine 0.1.0**, the standalone Blood 0.0.26
edition of Aux Engine under `blood-engine/`. The Rust workspace in the upstream
Aux Engine repository is versioned and documented separately and is untouched by
Blood Engine changes.

## [0.1.0] — 2026-12-30

Initial Blood Engine release plus the 80d9660b parity wave (T149–T210 merged on
current main; active T211–T215 pending and not included). Every Blood package is
version `0.1.0`; the workspace pins toolchain **0.0.26** in
[`workspace.blood`](workspace.blood). The tree is documented under
`blood-engine/`; the Rust reference remains unchanged.

**Parity target: Aux Engine `80d9660b` (Dec 24, 2026).** The port started from
the Dec 14 commit `47e5ce48`; the current tree ports a substantial subset of
the 730 subsequent upstream commits but is **not full 80d9660b parity**.

### Added

- Blood workspace (`workspace.blood`) with members `crates/*`, `devtools-ui`,
  `xtask`, `bindings`, `fuzz`, and `cli`, pinned to Blood toolchain **0.0.26**.
- **56 Blood crate packages** under `crates/`, mirroring the Rust workspace
  one-for-one including the 80d9660b additions `ae-idl` and `ae-page`. 55 crates
  are complete; `ae-js-vm` is partial. 48 packages carry `PORT_STATUS.md`.
- **Five ancillary packages:** `xtask` (22 tests, including the Blood-native
  `xtask status` workspace/docs integrity audit), `bindings` (19 tests),
  `devtools-ui` (7 tests), the **`fuzz`** package (131 tests; 36 seeded targets:
  7 original Rust-mirrored targets plus 29 extended Blood-only parser/codec/
  network targets through T180 round 4), and **`cli`** (0 tests; root CLI
  wrapper for `ae-shell-headless` with `entry: "cli.headless.main"`).
- Buildable CLI/library entry points: `blood build cli.headless.main -o
  ae-shell-headless` (eval/render/serve CLI), `blood build ae.shell.main -o
  ae-shell` (`eval` and `replay --surface headless --ipc-worker`), and
  `blood build ae.embed.ffi --emit cdylib|staticlib` exporting
  `aux_engine_abi_version`/`aux_engine_eval`. `ae-shell` declares
  `entry: "ae.shell.main"`; `cli.headless.main` is the supported headless entry
  because Blood 0.0.26 rejects a non-root package's `main` with `needs` as a
  binary entry.
- Ported unit and integration test suites across the workspace, with vendored
  fixtures under package `testdata/` directories, generated data tables, and
  embedded full corpora in `.blood` files. Totals: **1,280 `.blood` files,
  1,022,881 lines** across 56 crates and 5 ancillary packages (61 entries).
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

### 80d9660b parity wave (T149–T210)

This wave merged a substantial subset of upstream `80d9660b`. Active workers
T211–T215 are pending and are not included.

- **New crates:** `ae-idl` (6 tests: AST/parser/validator/Rust+fuzz+Vest
  codegens/CLI, byte-for-byte differential parity) and `ae-page` (82 tests, 30
  skipped declarations: 29 dependency gaps plus the manual golden helper;
  render/load/paint/layout/frames/settle/progressive/color-glyph v0/phase
  trace). `ae-storage-kv` now includes the durable paged
  CoW B+tree v2 with CRC32C meta pages, WAL/torn-tail recovery, blobs,
  checkpoints, and crash sweep (32 active tests, 2 skipped heavy gates);
  `ae-storage` adds the IndexedDB server/proto/wire/service bridge (90 tests,
  all 20 upstream integration tests).
- **JavaScript runtime (`ae-js-vm`, 264 tests, partial):** XHR, Canvas2D/
  OffscreenCanvas/PNG/DOMMatrix, Performance Timeline, MessageChannel,
  requestIdleCallback, FontFace, XPath/XSLTProcessor, HTML extras, IndexedDB JS
  bindings, rejection events (T183/T192); classic/module Workers with
  `importScripts`/`WorkerLocation` and realm-switched timers (T149); explicit
  arena mark-and-sweep object/string reclamation with free-list reuse (T153);
  stack-safety and Array `map` length/sparse Test262 fixes (T161).
  `ae-wasm` reaches 173/173 parity with T186 threads/memory64/GC deltas.
- **Networking (`ae-net`, 479 tests):** T151 default certificate issuer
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
  cookie persistence, No-Vary-Search disk/partial lookup, multipart 206.
- **Graphics/text/codecs/PDF:** `ae-gpu` (44 tests) adds T188 native macOS
  Metal IOSurface shared surfaces and `MTLSharedEvent` timeline fences live-
  verified on macOS, T177 swapchain deltas, and T141 SPIR-V interface fixes;
  earlier T138/T141 lavapipe compute evidence remains on x86_64 Ubuntu 24.04
  and aarch64 Docker. `ae-text` (247 tests) adds T166 font matching/variation/
  synthetic styles/unicode-range/font-display/COLRv1/CPAL/WOFF1/WOFF2/packed
  shaping/R14 helpers and T209 COLRv1 variation deltas/clip2/PaintGlyph2,
  EBDT/CBDT bitmap formats, CoreText hidden UI fonts. `ae-codec` (108 tests)
  adds BMP/ICO/CMYK JPEG/gain maps/scaling/unified animation/Exif and the **full
  RFC 7932 Brotli decoder with static dictionary/transforms (T210)** plus
  AVIF/JXL fail-closed sniffing. `ae-pdf` (47 tests) adds display lists and a
  software vector renderer (T163), image XObjects/inline images/clipping/
  shadings/patterns (T206), CMaps/Type0/encodings (T198), DCT/CCITT, and Form
  Matrix application. `ae-shader` adds T141/T177 SPIR-V fixes; `ae-xslt` adds
  recursion bounds (T142).
- **Rendering/style/layout:** `ae-css` (335 tests) adds CSS Shapes L1 (T168),
  T182 filter/font/media/section48 parser fixes, and T208 R13/R14 font/text
  wiring; `ae-style` (297 tests) adds the 854-property webref registry with
  honest `CSS.supports`, T182 computed-value fixes, and T208 style wiring;
  `ae-layout` (569 tests) adds shape float exclusion, R16 3D transform value
  core, R17 SVG path/SMIL geometry, T208 `ch` unit/font-text wiring, and
  depth-safety/tolerant layout; `ae-paint` (158 tests) adds R15 blend/mask/
  backdrop/filter/clip-path/border-image, R16 projected paint/hit testing, R17
  SVG software renderer/filter graphs, and T208 text paint wiring; `ae-raster`
  (72 tests) adds R15 mask/blend/filter primitives, R16 projected images, and
  R17 SVG filter/mask primitives; `ae-compositor` (15 tests) adds `FramePacer`
  and retained `LayerTree`.
- **Platform/kernel/shell/embed/testing:** `ae-kernel` (28 tests) and
  `ae-renderer` (13 tests) add v6 handshake hardening, view/inbound/bulk/trace
  models, `BrowserKernel`, T207 frame model and `DecoderService`; `ae-ipc`
  (21 tests) adds deadline/partial-frame reads and v6 accessors; `ae-ipc-schema`
  (51 tests) adds v6 generated IDL codecs/legacy bridge/fixtures;
  `ae-sandbox` (30 tests) adds per-role Seatbelt profiles and scoped policy;
  `ae-appkit` (16 tests) adds rich events/IME/surfaces (T179/T196);
  `ae-shell` (116 tests) adds WebDriver backend, broker HTTP/MIME/ScriptCache,
  PresentBuffer live patches, perf-lab runner, retained scene cache, chrome
  pages/host_page/window_journey/a11y, and T201 split helpers/T213 pending;
  `ae-shell-headless` (212 tests) adds WebDriver backend/CLI/loopback server,
  phase trace/script tiers/probe/tolerant layout, and 80d static/CLI deltas;
  `ae-devtools` (20 tests) adds WebDriver Classic HTTP router, BiDi dispatcher/
  events, and HTTP/WebSocket transports; `ae-embed` (87 tests) adds host
  contract v2/v3, navigation coordinator, storage adapters/database thread/
  broker/client, and module scripts; `ae-testing` (368 tests) adds receipt v2/
  replay/WPT server/prelude/memory/startup/runner deltas, perf_lab/js_micro/
  reftest Chrome/replay+raster bench/IDL cache/startup/Test262 VM deltas, and
  T207 R03/sandbox renderer tests; `ae-runtime` (248 tests) adds T173 hot-box
  release/idle reftest loops and T202 WAAPI alpha color-mix/first-letter
  splice/template clone/parser-ordered scripts.
- **Smaller deltas:** `ae-a11y` (179 tests) AAM/style-projection/WPT corpus;
  `ae-audio` (30) `OfflineAudioContext`; `ae-webnn` (12) rank-8
  broadcasting/tensor ops; `ae-webrtc` (15) signaling/ICE/STUN state machines;
  `ae-webgpu` (12) WebGPU limits/validators; `ae-gc` (79) external bytes/
  remembered set/write barriers/moving collections/deferred compaction;
  `ae-embed-ffi` (14) unchanged C ABI; `ae-extensions` (27) manifest/patterns/
  rules/storage/messaging; `ae-regex` (60) linear Pike VM/backtracker;
  `ae-url` (72) `URLSearchParams.parse_query`/WPT rows; `ae-encoding` (68)
  3,889 WPT rows + ISO-8859-8 fix; `fuzz` round 4 (T180) grows to 36 seeded
  targets/131 tests.
- **Conformance records:** Test262 9-suite CI scope T161 1,201/1,328 tier0
  passes with no crashes (while 37/38, array-map 206/216); WPT css-color went
  from an aborted T152 baseline to 313/7 (T173), 315/5 (T187), 319/1 (T199),
  316/4 (T202 branch run) and 321/321 in a T214 pre-run on main ancestor
  `7c6859d55`; css-display 218/8 (6 flex/NBSP blocked on active T212, 2
  upstream run-in test bugs), css-shadow 114/114, css-nesting 17/17. Full
  records, caveats, and evidence paths are in
  [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md).
- **Lint debt:** `blood lint --json` reports 0 errors and 1,647 findings (129
  warnings, 1,518 advice; exit 1). Dominant rules: `needless_clone` 1,271,
  `unwired_export` 76, `unmarked_copy` 70, `shadowed_param` 63. No lint config
  disables were added. See
  [docs/TESTING.md](docs/TESTING.md#lint-status).

### Verification

- `blood check` — `ok: check` (whole workspace).
- `blood test` — `ok listed=0 picked=5691 executed=5691 passed=5685
  failed=6 skipped=47 refused=0` on macOS arm64, current main through
  T210 (active T211–T215 pending). The 6 failures were transient 30 s
  timeouts/network assertions under heavy concurrent host load; every one
  passed individually on rerun, and a second full run repeated 6 transient
  failures (cached=1943) with all affected tests passing individually. Skips
  are documented platform/upstream `@skip` declarations (30 `ae-page`
  skipped declarations, 10 shell-headless skipped declarations including the
  manual golden helper, 2 `ae-storage-kv` heavy gates, 2 render-tree timing
  harnesses, style WPT relative specificity, Linux-only Vulkan test, and 1
  `ae-testing` R03 renderer scrollTop skip). See
  [docs/TESTING.md](docs/TESTING.md) for the exact list.
- `blood test fuzz --fuzz 8` — picked=36 executed=36 passed=36 failed=0
  skipped=95 refused=0 — 36 seeded targets × 8 cases; 95 non-seeded tests
  skipped in fuzz mode.
- `blood lint --json` — `count=1647 errors=0 warnings=129 advice=1518` (exit 1;
  findings documented in [docs/TESTING.md](docs/TESTING.md#lint-status)).
- `blood run xtask -- status` — status audit passed: 0 violations (workspace
  membership, relative links, package-attached numeric claims).
- Markdown link/anchor checker — 0 broken relative links/anchors across
  `README.md`, `CHANGELOG.md`, `docs/*.md`, and `fuzz/README.md`.
- Linux evidence: last full live x86_64 Ubuntu 24.04 `blood test` was at a
  pre-wave commit and reported 4,542 passed / 0 failed / 37 macOS-only skips /
  0 refused; T141 lavapipe Vulkan compute and T138/T141 aarch64 Docker
  seccomp/Landlock probes passed. No full Linux run was repeated after the
  T149–T210 wave (T188 added live macOS shared-surface/fence tests and did not
  re-run Linux); do not claim a Linux run for T149–T210 without running it.
- Buildable entry points verified: `blood build cli.headless.main -o
  ae-shell-headless`, `blood build ae.shell.main -o ae-shell`, and `blood build
  ae.embed.ffi --emit cdylib|staticlib` exporting
  `aux_engine_abi_version`/`aux_engine_eval`; `blood build
  ae.shell.headless.main` remains rejected by the non-root `needs` restriction.
- Blood toolchain: 0.0.26 (`blood 0.0.26`), pinned in
  [`workspace.blood`](workspace.blood); release identity Blood Engine 0.1.0.
- Rust reference tree untouched; existing Rust working-tree state was left
  as-is.

### Known limitations

- Experimental, pre-alpha; not production software. See
  [docs/SECURITY.md](docs/SECURITY.md).
- Not full 80d9660b parity and not full browser conformance. Active workers
  T211–T215 are pending. Remaining 80d gaps include Test262/WPT semantic gaps
  (tier1–3 emit 0 cases; 127 tier0 failures; 8 css-display failures pending
  T212), **92 new upstream shell-headless tests unported**, `ae-page` 30
  skipped declarations, 5 `ae-testing` upstream test functions, `ae-codegen`
  assembler/CFG surfaces, full SVG-in-image/SMIL/3D inline contexts, async
  NetworkService/fetch streaming in shell/runtime/embed, and complete
  WPT/Test262 corpora.
- Cryptography, TLS 1.3, X.509, QUIC, HTTP/3, and the T210 Brotli decoder are
  unaudited clean-room implementations; external interop evidence is limited to
  loopback OpenSSL 3.6.3 TLS 1.3/HTTP/1.1 probes (no external QUIC/HTTP3/DNS
  interop); JS WebCrypto defaults to a deterministic per-realm CSPRNG; seeded
  deterministic TLS signers are unaudited; network tests are loopback-only.
- Native Metal routes portable `Device` on macOS arm64 only when an
  `allow_ffi: true` root provides `MetalFfi`; portable Vulkan routes to native
  `VulkanDevice` via `VulkanFfi` on every host with typed `BackendUnavailable`
  off Linux/missing `libvulkan.so.1` (no software fallback). T188 shared
  surfaces/timeline fences are live-verified same-process on macOS only; Linux
  lavapipe compute evidence is from T138/T141 and was not re-run for this wave;
  no physical GPU was exercised; non-coherent paths and async/cross-process
  fence handoff are untested.
- Opt-in Linux seccomp/Landlock bridge was live-probed on native aarch64 Docker
  (seccomp `EPERM`, Landlock apply); x86_64 seccomp only under qemu emulation;
  default Linux sandbox enforcement remains `PR_SET_NO_NEW_PRIVS` only.
- Lint debt remains at 1,647 findings (0 errors; 129 warnings, 1,518 advice)
  from the 80d parity wave, deferred for focused cleanup.
- Documentation and status must be refreshed after active T211–T215 land
  (test counts/skips, lint, WPT records, remaining-gap list).

### See also

- [docs/STATUS.md](docs/STATUS.md)
- [docs/PARITY.md](docs/PARITY.md)
- [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md)
- [docs/TESTING.md](docs/TESTING.md)
- [docs/SECURITY.md](docs/SECURITY.md)

[0.1.0]: https://github.com/robzilla1738/aux-engine
