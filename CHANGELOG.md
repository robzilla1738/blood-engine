# Changelog

All notable changes to **Blood Engine 0.1.0**, the standalone Blood 0.0.26
edition of Aux Engine under `blood-engine/`. The Rust workspace in the upstream
Aux Engine repository is versioned and documented separately and is untouched by
Blood Engine changes.

## [0.1.0] — 2026-12-30

Initial Blood Engine release plus the 80d9660b parity wave through T243 merged on
current main. Every Blood package is version `0.1.0`; the workspace pins
toolchain **0.0.26** in [`workspace.blood`](workspace.blood). The tree is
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
  and limits); `ae-js-vm` is partial. **52 packages carry `PORT_STATUS.md`**
  (`ae-base`, `ae-jit-masm`, `ae-js-syntax`, and `ae-render-tree` record limits
  in module comments and docs).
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
  embedded full corpora in `.blood` files. Source totals: **1,447 `.blood`
  files, 1,093,871 lines** across 56 crates and 5 ancillary packages (61
  entries), declaring **6,151 non-skipped tests and 79 `@skip` declarations**
  (6,230 declarations). The full macOS run picks 6,150 (the Linux-only
  Vulkan test is skipped on macOS) with 80 runtime skips.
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

### 80d9660b parity wave (T149–T243)

This wave merged a substantial subset of upstream `80d9660b`, not full parity.
The T211–T215 slices are now merged along with later T217–T243 work.

- **New crates:** `ae-idl` (6 tests: AST/parser/validator/Rust+fuzz+Vest
  codegens/CLI, byte-for-byte differential parity) and `ae-page` (107 active
  tests, 16 skipped declarations, 123 declarations: 15 dependency-gated tests
  plus the manual golden helper; render/load/paint/layout/frames/settle/
  progressive/color-glyph v0/phase trace, T212 full color-glyph provider,
  T231 SVG runtime/image integration, T234 WOFF1/WOFF2 loading through
  `ae.text` decoders, T239 ten unskipped decoration/clone/select/mask-image/
  selection/animation-throttle tests). `ae-storage-kv` now includes the durable
  paged CoW B+tree v2 with CRC32C meta pages, WAL/torn-tail recovery, blobs,
  checkpoints, and crash sweep (32 active tests, 2 skipped heavy gates);
  `ae-storage` adds the IndexedDB server/proto/wire/service bridge (92 tests,
  all 20 upstream integration tests), and T232 adds the kernel storage channel
  adapter/IDB batch round trip and durable bucket handle cache.
- **JavaScript runtime and compiler pipeline (`ae-js-vm`, 277 tests,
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
  derives `Op` `Copy`. `ae-jit` (257 tests) adds T227 script-tier/region
  planner deltas and 17 deopt/tier2 tests; T242 aligns test262_vm tier2/variant
  expectations with 80d deferred-boundary planner semantics. `ae-wasm` reaches
  173/173 parity with T186 threads/memory64/GC deltas.
- **Networking (`ae-net`, 489 tests):** T151 default certificate issuer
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
- **Graphics/text/codecs/PDF:** `ae-gpu` (54 tests: 53 macOS-runnable + 1
  Linux-only) adds T188 native macOS Metal IOSurface shared surfaces and
  `MTLSharedEvent` timeline fences, T177 swapchain deltas, T141 SPIR-V
  interface fixes, T220 parity audit, T235 R20a GPU raster core (retained
  target, 12 AOT pipelines, strip/glyph/compute passes, live Metal tests), and
  T238 unsnapped quad integration. `ae-raster` (88 tests) adds R15/R16/R17
  slices, T220 R19 compact formats/analytic AA/fast rasterizer, T231 analytic
  SVG coverage, and T238 `HybridRasterizer` wiring to the R20a GPU core with
  live Metal parity and shader consolidation into `ae-gpu`. `ae-text` (252
  tests) adds T166 font matching/variation/synthetic styles/unicode-range/
  font-display/COLRv1/CPAL/WOFF1/WOFF2/packed shaping/R14 helpers, T209
  COLRv1 variation deltas/clip2/PaintGlyph2, EBDT/CBDT bitmap formats, CoreText
  hidden UI fonts, T228 Brotli-backed WOFF2, and T234 callback-free WOFF1
  decoding. `ae-codec` (109 tests) adds BMP/ICO/CMYK JPEG/gain maps/scaling/
  unified animation/Exif and the **full RFC 7932 Brotli decoder with static
  dictionary/transforms (T210)** plus AVIF/JXL fail-closed sniffing. `ae-pdf`
  (47 tests) adds display lists and a software vector renderer (T163), image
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
  T219 viewport-relative value absolutization. `ae-style` (330 tests) adds the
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
  vertical text decoration lowering. `ae-raster` (88 tests) adds R15/R16/R17/
  R19/T231/T238 slices. `ae-runtime` (256 tests) adds T173/T202/T214/T229
  scroll and content deltas, T231 SVG vector/SMIL handler, and T239 decoration
  carrier updates. `ae-compositor` (15 tests) adds `FramePacer` and retained
  `LayerTree`.
- **Platform/kernel/shell/embed/testing:** `ae-kernel` (36 tests),
  `ae-renderer` (20 tests), `ae-ipc` (28 tests), and `ae-ipc-schema` (58 tests)
  add v6 handshake hardening, T207 frame model/`DecoderService`, T211 renderer
  v6 page routing/kernel ring book/IPC SHM ring and descriptor models/decoder
  sandbox handshake, T223 full typed `KernelToRendererV6`/`RendererToKernelV6`
  messages/domain bridge/codecs/tests, T232 kernel storage channel adapter/
  IDB batch round trip, and T241 `SharedBrowserKernel`/
  `IsolatedSession.with_browser_kernel`/per-tab process references. `ae-sandbox`
  (30 tests) adds per-role Seatbelt profiles and scoped policy; `ae-appkit`
  (16 tests) adds rich events/IME/surfaces (T179/T196); `ae-shell` (144 tests)
  adds WebDriver backend/broker/PresentBuffer/perf-lab/retained scene cache,
  T213 WebDriver loopback CLI/window flags/context menu/find bar/icons/
  `CachedViewport` dirty chunks, T233 shared-kernel live tabs/retained viewport
  scene/hit-test/sprite caches/script directives/WebDriver HTTP+file fetch, and
  T241 shared-kernel `InteractiveBrowser` tabs/fixed+sticky scene diff/
  `HostPage`+AppKit surface lifecycle/attach_cycles/assert_host_clean/mid-text
  IME/WebDriver window states/Wayland smoke plan. `ae-shell-headless` (243
  active tests, 58 skipped declarations) adds WebDriver backend/CLI/loopback
  server, phase trace/script tiers/probe/tolerant layout, T191/T204/T236/T240
  deltas including 71 ported upstream tests, `SharedSubresourceCache`, and
  stylesheet URL bases (14 upstream tests remain unported). `ae-devtools` (20
  tests) adds WebDriver Classic HTTP router, BiDi dispatcher/events, and
  HTTP/WebSocket transports; `ae-embed` (100 tests) adds host contract v2/v3,
  navigation coordinator, storage adapters/database thread/broker, module
  scripts, and T224 tick_detailed/CSS animations/SPA/history/dynamic scripts/
  script tiers; `ae-embed-ffi` (17 tests) adds contract-version/host-roundtrip
  exports. `ae-testing` (369 tests) adds receipt v2/replay/WPT server/prelude/
  memory/startup/runner deltas, perf_lab/js_micro/reftest/IDL cache/startup/
  Test262 VM deltas, T207 R03/sandbox renderer tests, and T242 Test262 VM
  expectation alignment.
- **Smaller deltas:** `ae-a11y` (179 tests) AAM/style-projection/WPT corpus;
  `ae-audio` (30) `OfflineAudioContext`; `ae-webnn` (12) rank-8
  broadcasting/tensor ops; `ae-webrtc` (15) signaling/ICE/STUN state machines;
  `ae-webgpu` (12) WebGPU limits/validators; `ae-gc` (79) external bytes/
  remembered set/write barriers/moving collections/deferred compaction;
  `ae-embed-ffi` (17) C ABI/contract exports; `ae-extensions` (27) manifest/
  patterns/rules/storage/messaging; `ae-regex` (60) linear Pike VM/backtracker;
  `ae-url` (72) `URLSearchParams.parse_query`/WPT rows; `ae-encoding` (68)
  3,889 WPT rows + ISO-8859-8 fix; `ae-html` (46)/`ae-xml` (32)/`ae-webidl`
  (3)/`ae-workers` (12) T221 processing-instruction/depth/strip-text/charref/
  exposure/structured-clone deltas; `ae-storage` (92)/`ae-storage-kv` (32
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
- **Lint debt:** `blood lint --json` reports 0 errors and 2,057 findings (183
  warnings, 1,874 advice; exit 1). Dominant rules: `needless_clone` 1,602,
  `unwired_export` 131, `shadowed_param` 76, `unmarked_copy` 76. No lint config
  disables were added. See [docs/TESTING.md](docs/TESTING.md#lint-status).

### Verification

- `blood check` — `ok: check` (whole workspace).
- `blood test --timeout 180` — `ok listed=0 picked=6150 executed=4031
  passed=6150 failed=0 skipped=80 refused=0 cached=2119` on macOS arm64,
  current main through T243. Source declarations are 6,150 non-skipped tests and
  79 `@skip` declarations; runtime skip 80 includes the Linux-only Vulkan test
  (`ae.gpu.live linux vulkan portable device computes via wgsl spirv`)
  skipped on macOS. Skips are documented platform/upstream `@skip` declarations
  (58 `ae-shell-headless` declarations, 16 `ae-page` declarations, 2
  `ae-render-tree` timing harnesses, 2 `ae-storage-kv` heavy gates, 1
  `ae-style` WPT skip, plus the Linux-only `ae-gpu` test). See
  [docs/TESTING.md](docs/TESTING.md) for the exact list.
- `blood test fuzz --fuzz 8` — picked=88 executed=88 passed=88 failed=0
  skipped=174 refused=0 — 88 seeded targets × 8 cases; 174 non-seeded tests
  skipped in fuzz mode.
- `blood lint --json` — `count=2057 errors=0 warnings=183 advice=1874` (exit 1;
  findings documented in [docs/TESTING.md](docs/TESTING.md#lint-status)).
- `blood run xtask -- status` — status audit passed: 0 violations (workspace
  membership, relative links, package-attached numeric claims).
- Markdown link/anchor checker — 0 broken relative links/anchors across
  `README.md`, `CHANGELOG.md`, `docs/*.md`, and `fuzz/README.md`.
- Linux evidence: fresh Docker **Ubuntu 24.04 arm64** (native arm64, Blood
  0.0.26 linux-arm64) full `blood test` on the final tree passed **6,105
  picked / 6,105 passed / 0 failed / 125 skipped / 0 refused** (`blood check`
  ok). The first Linux pass exposed and fixed a real cross-signed-root
  selection bug in `ae-net` (prefer trusted roots over untrusted
  cross-signed intermediates) plus two macOS-only font tests and the
  macOS-only shell window-config test were target-gated; the deep runtime
  tests' timeout was raised to 300 s. Earlier live x86_64 Ubuntu 24.04
  evidence (pre-wave) was 4,542 passed / 0 failed / 37 skips / 0 refused,
  with T141 lavapipe compute and T138/T141 aarch64 seccomp/Landlock probes.
- Buildable entry points verified during the wave: `blood build cli.headless.main
  -o ae-shell-headless`, `blood build ae.shell.main -o ae-shell`, and
  `blood build ae.embed.ffi --emit cdylib|staticlib` exporting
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
  include Test262 beyond the recorded 9-suite tier0 scope (tiers 1–3 and the
  full 54,117-file corpus are not measured/limited), WPT suites beyond
  css-color/display/nesting/shadow, the same-host upstream `run-in` failure,
  **14 unported upstream `ae-shell-headless` tests**, `ae-page` 16 skipped
  declarations, 4 upstream `ae-testing` memory/launch tests, `ae-embed` 5 JS
  persistence tests, async NetworkService/fetch streaming in shell/runtime/
  embed, `ae-net` service/reactor and cache-privacy residuals, full
  `ae-js-vm` semantic/arena gaps, and GPU glyph-atlas upload caching/Linux
  re-verification. See per-crate `PORT_STATUS.md` files and
  [docs/PARITY.md](docs/PARITY.md).
- Cryptography, TLS 1.3, X.509, QUIC, HTTP/3, and the T210 Brotli decoder are
  unaudited clean-room implementations; external interop evidence is limited to
  loopback OpenSSL 3.6.3 TLS 1.3/HTTP/1.1 probes (no external QUIC/HTTP3/DNS
  interop); JS WebCrypto defaults to a deterministic per-realm CSPRNG; seeded
  deterministic TLS signers are unaudited; network tests are loopback-only.
- Native Metal routes portable `Device` on macOS arm64 only when an
  `allow_ffi: true` root provides `MetalFfi`; portable Vulkan routes to native
  `VulkanDevice` via `VulkanFfi` on every host with typed `BackendUnavailable`
  off Linux/missing `libvulkan.so.1` (no software fallback). T188 shared
  surfaces/timeline fences and T235/T238 GPU raster core parity are live-verified
  same-process on macOS only; Linux lavapipe compute evidence is from T138/T141
  and was not re-run for this wave; no physical GPU was exercised; non-coherent
  paths and async/cross-process fence handoff are untested.
- Opt-in Linux seccomp/Landlock bridge was live-probed on native aarch64 Docker
  (seccomp `EPERM`, Landlock apply); x86_64 seccomp only under qemu emulation;
  default Linux sandbox enforcement remains `PR_SET_NO_NEW_PRIVS` only.
- Lint debt remains at 2,057 findings (0 errors; 183 warnings, 1,874 advice)
  from the parity wave, deferred for focused cleanup.

### See also

- [docs/STATUS.md](docs/STATUS.md)
- [docs/PARITY.md](docs/PARITY.md)
- [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md)
- [docs/TESTING.md](docs/TESTING.md)
- [docs/SECURITY.md](docs/SECURITY.md)

[0.1.0]: https://github.com/robzilla1738/aux-engine
