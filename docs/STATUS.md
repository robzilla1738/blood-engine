# Status

This page records the current state of **Blood Engine 0.1.0** (`blood-engine/`),
the standalone Blood 0.0.30 edition of Aux Engine. **Parity target: Aux
Engine commit `80d9660b` (Dec 24, 2026).** The port started from the Dec 14
commit `47e5ce48`; 730 upstream commits followed. The T149–T243 parity wave
and wave-2 gap closures (T245–T278) merged on current main cover a substantial
subset, but this is a **parity port in progress, not full 80d9660b parity**;
exact remaining gaps are documented per crate in `PORT_STATUS.md` files and
[PARITY.md](PARITY.md). For the crate-by-crate mapping see
[CRATE_MAP.md](CRATE_MAP.md). The Rust reference's own status is separate:
[`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md).

## Verification snapshot

Taken on **2027-01-02** on **Darwin arm64 (macOS)** with Blood **0.0.26**
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) from `blood-engine/`
at code tree `0c69d1332` (final verified tree; docs/evidence commit
`7c5d0308b`, includes T149–T278, window chrome redesign, Retina rendering,
address-bar search, arrow lexical capture, DOM snapshot cleanup, and
automatic GC collection in nested calls). No Rust files were modified or built for
these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test --timeout 300` | `ok listed=0 picked=6557 executed=4827 passed=6557 failed=0 skipped=8 refused=0 cached=1730` |
| `blood test fuzz --fuzz 8` | `ok listed=0 picked=88 executed=88 passed=88 failed=0 skipped=174 refused=0` — 88 seeded targets × 8 cases; 174 non-seeded tests skipped in fuzz mode |
| `blood lint --json` | Exit 1 because findings exist: `count=2896 errors=0 warnings=259 advice=2637` |
| `blood run xtask -- status` | Status audit passed: 0 violations (workspace membership, relative links, package-attached numeric claims) |
| Markdown link/anchor checker | 0 broken relative links/anchors over `README.md`, `CHANGELOG.md`, `docs/*.md`, `fuzz/README.md` |
| GitHub Actions run `53320817079` | All six `blood check`/`blood test` jobs passed on macOS arm64 (`picked=6557 passed=6557 skipped=8 cached=2527`), Linux x86-64 (`picked=6508 passed=6508 skipped=57 cached=2527`), and Linux arm64 (`picked=6508 passed=6508 skipped=57 cached=2527`) |
| Test262 full tier 0 | `42,427/52,336 passed, 9,908 failed, 1 harness error, 0 timeouts/crashes` on `0c69d1332`; selected 9-suite `--gc-stress` `1,328/1,328` |

A warm test cache can report fewer executed tests and a cache count; picked,
passed, failed, and skipped counts are meaningful. Per-package non-skipped
source declarations: `ae-a11y` 179, `ae-agent` 14, `ae-appkit` 21, `ae-audio`
30, `ae-base` 5, `ae-codec` 109, `ae-codegen` 61, `ae-compositor` 15, `ae-css`
336, `ae-devtools` 20, `ae-dom` 198, `ae-embed` 114, `ae-embed-ffi` 17,
`ae-encoding` 68, `ae-extensions` 27, `ae-gc` 79, `ae-gpu` 56 (55
macOS-runnable + 1 Linux-only), `ae-html` 46, `ae-idl` 6, `ae-ipc` 37,
`ae-ipc-schema` 58, `ae-jit` 273, `ae-jit-masm` 2, `ae-js-bytecode` 12,
`ae-js-syntax` 34, `ae-js-vm` 308, `ae-kernel` 48, `ae-layout` 574, `ae-net`
503, `ae-page` 128 (1 skip; 129 declarations), `ae-paint` 165, `ae-pdf` 64,
`ae-raster` 91, `ae-regex` 60, `ae-render-tree` 35 (2 skips; 37 declarations),
`ae-renderer` 28, `ae-runtime` 261, `ae-sandbox` 31, `ae-shader` 19,
`ae-shell` 237, `ae-shell-headless` 318 (1 skip; 319 declarations),
`ae-specgen` 9, `ae-storage` 93, `ae-storage-kv` 38 (2 upstream heavy gates
skipped; 40 local declarations), `ae-style` 338 (1 WPT skip; 339 declarations),
`ae-testing` 390, `ae-text` 258, `ae-url` 72, `ae-wasm` 180, `ae-webgpu` 20,
`ae-webidl` 3, `ae-webnn` 12, `ae-webrtc` 35, `ae-workers` 12, `ae-xml` 32,
`ae-xslt` 69, `fuzz` 262, `xtask` 22, `bindings` 19, `devtools-ui` 7, `cli` 0;
total **6,558 non-skipped source declarations**, **7 `@skip` declarations**,
and **6,565 declarations** including skipped/target-gated tests. The macOS run
picks 6,557 (the Linux-only Vulkan test is not picked on macOS and is reported
as skipped) with 8 runtime skips. Scoped queries include
transitive dependency tests (for example `blood test crates/ae-testing` reports
390 picked / 390 passed / 0 skipped). All skips are listed below.

**Linux caveat:** GitHub Actions run `53320817079` passed both Linux
architecture test jobs on this tree: Linux arm64 and Linux x86-64 each reported
**6,508 picked / 6,508 passed / 0 failed / 57 skipped / 0 refused**
(`cached=2527`). Earlier Docker evidence: an earlier full Docker **Ubuntu
24.04 arm64** run (native arm64, Blood 0.0.26 linux-arm64) on the pre-wave-2
tree passed **6,105 picked / 6,105 passed / 0 failed / 125 skipped / 0
refused** (`blood check` ok), with the Linux-only Vulkan test passing on
lavapipe; see [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md) for the
fixlog (cross-signed root selection and macOS-only test gating). The wave-2
Linux Docker run on the merged tree passed **6,445/6,445, 0 failed, 57 skipped,
0 refused** (`blood check` ok). A prior cloud Linux x86_64 Ubuntu 24.04 VM
run on the GC/crypto tree passed **6,448/6,448, 0 failed, 57 skipped,
0 refused** (see [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md); active
Linux verification now uses GitHub-hosted CI and E2B Linux). Earlier live
x86_64 Ubuntu 24.04 evidence (pre-wave) was 4,542 passed / 0 failed / 37
macOS-only skips / 0 refused. No physical GPU was exercised, non-coherent
memory paths were not forced, and many live Linux features remain unverified.

### Intentional/document gaps skips (8)

`blood test` reports 8 skipped tests on macOS arm64: 7 `@skip` declarations
plus the Linux-only `ae-gpu` live Vulkan test skipped by target OS. They are
recorded skips, not failures, and are excluded from picked/passed totals.

| Package | Test | Reason |
| --- | --- | --- |
| `ae.gpu` | `ae.gpu.live linux vulkan portable device computes via wgsl spirv` | target os mismatch (requires linux) |
| `ae.page` | `ae.page.golden_pages regenerate_goldens` | writes testdata/golden; run manually to regenerate |
| `ae.render` | `ae.render.tree.tests paired cached versus uncached timing` | manual measurement: paired cached vs uncached build timing |
| `ae.render` | `ae.render.tree.timing resolve cost grid full` | full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node |
| `ae.shell` | `ae.shell.headless.golden_pages regenerate_goldens` | writes testdata/golden; run manually to regenerate |
| `ae.storage` | `ae.storage.kv.crash wal crash recovery 100k points` | 100,000 crash points gate; run with --release -- --ignored |
| `ae.storage` | `ae.storage.kv.scaling commit cost 1mib vs 1gib within 10 percent` | writes a 1 GiB database; run with --release -- --ignored |
| `ae.style` | `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` | relative scoped selectors gain :scope specificity in ae-css desugaring |

All skips are excluded from picked/passed totals. `ae-page` and
`ae-shell-headless` each account for 1 skipped declaration (the manual golden
helper), `ae-storage-kv` for 2 upstream `#[ignore]` heavy gates,
`ae-render-tree` for 2 timing harnesses, `ae-style` for 1 WPT
relative-specificity skip, and `ae-gpu` for the Linux-only Vulkan test.

### Lint status

`blood lint --json` reports **0 errors** and **2,896 findings** (259 warnings,
2,637 advice; correctness 173, style 336, perf 2,387) on current main at this
snapshot. Exit status is 1 because findings exist. `unwired_export` (138
warnings) covers public test/fuzz/harness exports and public CLI wrappers; the
large mechanical advice groups are `needless_clone` (2,268 advice plus 10
warnings), `shadowed_param` (99), `unmarked_copy` (80), `clone_in_loop` (50
warnings), `bool_param_flag` (40), `unused_needs` (39), `unused_fails` (38),
`manual_for_else` (31), `redundant_self_copy` (27 warnings),
`large_copy_struct` (17), `sleep_in_test` (15 warnings),
`swappable_str_params` (9), `unused_local` (7 warnings), `clone_then_clear`
(6), `silent_catch` (7 warnings), `empty_catch_swallow` (4 warnings),
`while_push_grow` (4), `redundant_overflow_wrap` (2), `conditional_assert` (1
warning), `map_double_probe` (1), `needless_get_cloned` (1),
`silent_try_discard` (1), and `reverse_pop_drain` (1). Per package:
`ae-shell` 656, `ae-page` 313, `ae-testing` 289, `ae-js-vm` 279, `ae-layout`
183, `ae-storage` 181, `fuzz` 146, `ae-style` 129, `ae-paint` 98, `ae-embed`
95, `ae-shell-headless` 91, `ae-ipc-schema` 85, `ae-text` 80, `ae-css` 64,
`ae-kernel` 52, `ae-runtime` 29, `ae-specgen` 19, `ae-net` 18, `ae-jit` 14,
`ae-renderer` 13, `ae-codegen` 12, `ae-render-tree` 11, `ae-ipc` 10,
`ae-js-syntax` 9, `ae-appkit` 6, `ae-raster` 3, and 2 each in `ae-a11y`,
`ae-extensions`, `ae-js-bytecode`, `ae-sandbox`, plus 1 each in `ae-dom`,
`ae-embed-ffi`, `ae-wasm`. Lint debt is
documented, not blocking check/test. See [TESTING.md](TESTING.md#lint-status).

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 56 | 56/56 Blood packages exist (54 pre-80d + `ae-idl`, `ae-page`) |
| Complete port scope | 55 | Public API/module coverage and ported tests pass (with documented reference/Blood gaps and limits; not full 80d9660b parity) |
| Partial crates | 1 | `ae-js-vm` — arena interpreter (308 tests) with T149–T237 and T261/T265 slices; remaining gaps in `crates/ae-js-vm/PORT_STATUS.md` |
| Ancillary packages | 5 | `xtask` (22 tests), `bindings` (19 tests), `devtools-ui` (7 tests), `fuzz` (262 tests; 88 seeded targets, 82 seed files), and `cli` (0 tests; thin root CLI wrapper for `ae-shell-headless`) |
| Packages with `PORT_STATUS.md` | 53 | Listed below; `ae-base`, `ae-jit-masm`, and `ae-js-syntax` record limits in module comments/docs |

"Complete" means the Blood package covers the Rust crate's modules, public API
shape, and ported test suite with documented Blood adaptations and remaining
gaps. It does not mean the whole engine matches browsers, full 80d9660b parity,
or erases reference-scope limits.

### Complete crates (55)

`ae-a11y`, `ae-agent`, `ae-appkit`, `ae-audio`, `ae-base`, `ae-codec`,
`ae-codegen`, `ae-compositor`, `ae-css`, `ae-devtools`, `ae-dom`, `ae-embed`,
`ae-embed-ffi`, `ae-encoding`, `ae-extensions`, `ae-gc`, `ae-gpu`, `ae-html`,
`ae-idl`, `ae-ipc`, `ae-ipc-schema`, `ae-jit`, `ae-jit-masm`,
`ae-js-bytecode`, `ae-js-syntax`, `ae-kernel`, `ae-layout`, `ae-net`,
`ae-page`, `ae-paint`, `ae-pdf`, `ae-raster`, `ae-regex`, `ae-render-tree`,
`ae-renderer`, `ae-runtime`, `ae-sandbox`, `ae-shader`, `ae-shell`,
`ae-shell-headless`, `ae-specgen`, `ae-storage`, `ae-storage-kv`, `ae-style`,
`ae-testing`, `ae-text`, `ae-url`, `ae-wasm`, `ae-webgpu`, `ae-webidl`,
`ae-webnn`, `ae-webrtc`, `ae-workers`, `ae-xml`, `ae-xslt`.

Several have honest limits that do not reduce port scope but matter for users:

- **`ae-js-vm` (partial, 320 tests):** arena interpreter with `JsValue`/`Vec`
  arenas, WebAssembly JS API, broad WebCrypto, Intl/Temporal subset, modules/
  source-phase/ShadowRealm, Worker/WebSocket interfaces, streams/fetch objects,
  DOM platform with XPath/XSLTProcessor/HTML extras/IndexedDB JS, mark-and-sweep
  reclamation (T153), automatic allocation-debt collection at rooted interpreter
  safepoints including nested JS frames with rooted ancestor frames
  (plain script calls use heap frames with `MAX_CALL_DEPTH` 16,384 and native re-entry capped at 128; suspended await/thenable frames stay rooted;
  native constructors, proxy traps, coercion hooks, and unrooted native callbacks
  suppress nested collection, while call/apply/bound and Array iteration
  callbacks explicitly root helper state and permit collection; covered by the
  `nested calls collect automatically and record peak live cells` and
  `webpack-style bundle callbacks collect and preserve results` tests), T214/T229 scroll state/APIs/events, T237 Test262 tier0
  fixes, and T261/T265 guarded-region runtime, forced deopt/telemetry, loop-OSR
  interpreter hook, VM interrupt latch, script-tier execution, and selected
  Test262 tier1–3 parity (tier0 1,328/1,328, tier1 377/1,328, tier2
  1,311/1,328, tier3 949/1,328 matching Rust exactly). Remaining gaps are
  itemized in [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate) and
  `crates/ae-js-vm/PORT_STATUS.md` (same-evaluation layout reads, smooth scroll/
  scrollend/scrollbar painting, VM animation fallback, glyph-coverage FontCheck,
  limited pseudo-element CSSOM, cooperative in-process Workers, host-driven
  WebSocket, reaction/IDB race corners, XPath/HTML streaming extras, stateful
  host traits, system-entropy-seeded CSPRNG and GC stress mode (deterministic
  English/Western Intl/Temporal subset), native-callback automatic-GC
  suppression (no moving/concurrent GC), no native machine-code JIT execution,
  full tier0 Test262 corpus result recorded (42,427/52,336 passed, 9,908
  failed, 1 harness error, 0 timeout/crash; selected 9-suite `--gc-stress`
  1,328/1,328; full tier1–3 unmeasured)).
- **`ae-net` (525 tests):** clean-room TLS 1.3/X.509/OCSP/CRL, protected QUIC,
  HTTP/3/QPACK, DoH/DoT/DoQ, proxies, HTTP/2 pool, polled NetworkService,
  NET-08 privacy/cache/cookies/206, NET-12 typed cert errors/CT/CRLite/session
  store/ECH/client certs, T203 two-tier disk cache/LRU/SWR/cookie
  persistence/multipart 206, T215 stale-if-error/bounded SWR drain+telemetry/
  disk index digests/partial persistence, T228 Brotli Content-Encoding, T260
  measured per-hop fetch timing spans/phase trace, and T275 resolver config/
  split-horizon fallback, Happy Eyeballs racer, `ReactorHandle` queue envelope,
  per-request TLS override, range revalidation, H2 multi-chunk fix, and
  1/100 MiB bulk tests. Honest gaps: crypto/TLS/QUIC unaudited; external
  interop limited to loopback OpenSSL 3.6.3 TLS 1.3/HTTP/1.1; default
  `client_config` structural-only; no non-macOS keychain/default keychain
  unverified; snapshot revocation with explicit fetch/refresh helpers; compact
  QUIC/QPACK (no full RFC 9002 pacing; static push-promise paths); no PAC
  evaluation; Basic-only HTTP/HTTPS proxy auth (SOCKS5 no-auth/userpass); no
  MASQUE/CONNECT-UDP/H3-over-proxy; no system resolver/DNSSEC/TSIG/EDNS policy;
  same-transport retry only; no mio/OS reactor thread, cross-thread channels,
  or mid-socket in-flight cancellation; caller-driven Happy Eyeballs racer;
  caller-pumped/synchronous resolver worker; logical-only H2 transport sharing;
  per-request TLS override not applied to resolver TLS config; no autonomous
  background SWR thread; all tests loopback.
- **`ae-gpu` (66 tests, incl. 1 Linux-only):** portable `Device`
  routes Metal to native macOS arm64 (`metal_bridge.c` 2,462 lines) and Vulkan
  to native Linux 1.3 (`vulkan_bridge.c` 2,302 lines) with no silent software
  fallback; T188 adds live macOS IOSurface shared surfaces and `MTLSharedEvent`
  timeline fences; T235 adds the R20a GPU raster core (retained target, 12 AOT
  pipelines, strip/glyph/compute passes, live Metal tests); T238 adds unsnapped
  quad integration; T255 adds tight layer bounds, persistent glyph-atlas buffer
  cache, and render-pass wrapper. Earlier T138/T141 lavapipe compute verified on
  x86_64 Ubuntu 24.04 and aarch64 Docker; the wave-2 Linux Docker run passed
  6,445/6,445 (0 failed, 57 skipped, 0 refused), including lavapipe; a prior
  cloud Linux x86_64 VM run passed 6,448/6,448 (0 failed, 57 skipped, 0
  refused), and final GitHub Actions Linux arm64 and x86-64 runs each passed
  6,508/6,508 (57 skipped). Active Linux verification now uses GitHub-hosted
  CI and E2B Linux. Linux was re-run after T207/T188/T235/T238/T255 on
  this tree. No physical GPU, non-coherent paths, async fence waits, or
  cross-process surface handoff verified; HAL graphics/texture/render-pass
  entries remain typed milestone errors.
- **`ae-shell-headless` (318 active tests, 1 skipped declaration, 319
  declarations):** CLI/render/serve, loaders, PNG, phase trace/tiers/probe/
  tolerant layout (T191), WebDriver backend/CLI/loopback server (T204), 100
  top-sites gate, seeded HTTPS integration, T236 unskips/navigation wrappers,
  T240 71 ported upstream tests/`SharedSubresourceCache`/stylesheet URL bases,
  and T245–T260 porting all 14 remaining upstream tests, closing all SVG/CSSOM/
  phase-trace blockers, and adding real 8 MiB-stack 10k-deep rendering. Only
  the manual golden helper remains skipped.
- **`ae-page` (127 active tests, 1 skipped declaration, 128 declarations):**
  new 80d9660b crate (render/load/paint/layout/frames/settle/progressive/color
  glyph v0/phase trace); T212 adds the full color-glyph provider, T231 SVG
  runtime/image integration, T234 WOFF1/WOFF2 loading through `ae.text`
  decoders, T239 closes 10 dependency skips, and T245–T260 close all remaining
  dependency skips (Path2D/readyState/numeric Window named access, 11
  async/streaming fetches, login TLS/H2 session pooling/cookie jar, sendBeacon
  budget, phase trace). Only the manual golden helper is skipped; remaining
  limits are the synchronous polled fetch host, SVG text/textPath legacy path,
  and SMIL root box animation.
- **`ae-codec` (145 tests), `ae-text` (261 tests), `ae-pdf` (90 tests):** see
  the clean-room summary and [PARITY.md](PARITY.md#clean-room-code-data-and-codecs).
  `ae-codec` includes full RFC 7932 Brotli (T210, wired to HTTP br/WOFF2 in
  T228), BMP/ICO/CMYK JPEG/gain maps/scaling/unified animation; `ae-text`
  includes COLRv1 variation deltas/clip2/PaintGlyph2, EBDT/CBDT bitmaps,
  WOFF1/2 (T228/T234), packed shaping, R14 helpers, and T276 composite CBDT/
  EBDT PNG components, ClusterGlyphs, zero-copy TTC scan, and Borrowed blob;
  `ae-pdf` includes display-list/software rendering, image XObjects/inline
  images, clipping, shadings/patterns, CMaps/Type0/encodings, DCT/CCITT, blend
  modes, soft masks, Separation/DeviceN/Lab, function 0/4 shadings,
  ShadingType1, patterns with text mode 3/widths, Type0 widths/UseCMap,
  ICCBased/Indexed bases, softmask TR/BC/G/Matte, DCT Decode, T.6 uncompressed,
  and Type1 encodings; pure-Blood AVIF/AV1, JPEG XL, JPXDecode, JBIG2Decode,
  and PDF R2–R6 encryption have landed. Remaining limits: PDF linearization/
  full CFF-CID/remote fetch; IFD1 Exif;
  arithmetic/hierarchical JPEG; some COLRv1/bitmap formats; AAT/SVG-in-OT
  fonts; curated dictionaries; deterministic CFF random; `shape_text*` default
  `ppem = 0`; Unicode 17 regex tables.
- **Other 80d deltas:** `ae-a11y` (179 tests) full pinned static WPT corpus
  (1,188 rows: accname 510, wai-aria 264, html-aam 362, core-aam 8, svg-aam
  44) plus role/platform and render-path checks; `ae-audio` (30)
  OfflineAudioContext; `ae-webnn` (12) rank-8 broadcasting; `ae-webrtc` (35)
  state machines plus T269 SDP/STUN/ICE/TURN/DTLS/SRTP/SCTP models and UDP
  loopback; `ae-webgpu` (20) limits/validators plus T270 CPU resources/
  pipelines/bind groups/command encoder/render+compute execution/shader cache;
  `ae-compositor` (15) pacer/layer tree; `ae-gc` (79) moving/remembered/write
  barriers/deferred compaction; `ae-storage` (93) IndexedDB server/proto/wire/
  service bridge + T232 IDB batch round trip; `ae-storage-kv` (38 tests, 2
  skipped heavy gates) durable B+tree v2/WAL/blobs/checkpoints + T264 shared
  group commit/shared-mutex coalescing, lazy PinnedSnapshot/CoW, exact
  DurableStore.transaction base reads/bytes, and blob-local snapshot errors;
  `ae-testing` (390 tests) receipt v2/replay/WPT server/perf_lab/js_micro/
  reftest/IDL cache/startup/Test262 VM/T207 R03+sandbox renderer tests/T242
  Test262 VM expectations/T274 Chrome WebDriver session, measure_chrome_tabs,
  live wptserve document/include/cookie bridge, and Test262 module OSR
  evidence; `ae-devtools` (20) WebDriver Classic/BiDi protocol and transports;
  `ae-embed` (112) host contract v2/v3/navigation/storage adapters/database
  thread/broker + T224 tick_detailed/CSS animations/SPA/history/dynamic
  scripts/script tiers + T257 shared IndexedDB/LocalStorageBackend/final 2
  persistence tests + T268 opt-in real OS storage child/per-view DB
  transport/external CSS invalidation/interrupt/LocationRequested; `ae-embed-ffi`
  (17) C ABI + contract exports; `ae-shell` (222) WebDriver backend/broker/
  PresentBuffer live patches/perf-lab/retained scene cache/chrome pages +
  T213/T233/T241/T263/T266/T273/T278 deltas including retained command-level
  ViewportRenderer, scroll-only reuse/tile/sprite grouping, AppKit
  NSTextInputClient full protocol/interpretKeyEvents/screen rect, WebDriver
  durable storage runtime/live bounds, Wayland plan, and 31 new tests (60
  upstream shell test functions remain unported); `ae-appkit` (21) full
  NSTextInputClient protocol/plain-key routing; `ae-kernel` (48) v6 hardening/
  BrowserKernel/DecoderService/frame model/T211 ring book/T232 storage channel/
  T241 shared kernel/T262 real OS storage child supervision/T277 descriptor-
  bearing LoadDocumentShm/AttachFonts/AttachRing and sealed BulkCommand routing;
  `ae-renderer` (28) T211 v6 page routing/ring publication/decoder sandbox
  handshake/T262 POSIX descriptor transport/T277 BulkCommand open and realm
  interrupt/cancel; `ae-ipc` (37) T211 SHM ring/descriptor models/T262 real POSIX
  SHM/memfd/seals/SCM_RIGHTS/process supervision/T277 sealed bulk commands,
  socket timeouts, surface/fence handles; `ae-ipc-schema` (58) T223 full typed
  v6 messages/domain bridge/codecs; `ae-sandbox` (30) per-role profiles/scoped
  policy; `ae-idl` (6) interface compiler/parser/validator/codegens/CLI;
  `ae-codegen` (61) T218 full assemblers/emulators/CFG IR/compiler/stack maps/
  deopt; `ae-dom` (198) T217/T225 DOM deltas; `ae-jit` (273) T227 script tier/
  region deltas/deopt tests and T261/T265 runtime regression tests;
  `ae-js-bytecode` (12) `Op` `Copy`; `ae-regex` (60) linear engine; `ae-url`
  (72) URLSearchParams; `ae-encoding` (68) 3,889 WPT rows + ISO-8859-8 fix;
  `ae-css` (336)/`ae-style` (337) webref registry/honest `CSS.supports`/shapes/
  parser/font-text/T219 wiring/T254 typed PropertyId ComputedStyle migration;
  `ae-layout` (572)/`ae-paint` (165)/`ae-raster` (91) R13–R20a/T214/T229/T231/
  T238/T239/T254/T255/T278 slices; `ae-runtime` (257) T173/T202/T214/T229/T231/
  T239/T254/T257 deltas; `ae-html` (46)/`ae-xml` (32)/`ae-webidl` (3)/
  `ae-workers` (12) T221 deltas; `ae-xslt` (69) T226 deltas; `ae-shader` (19)
  T141/T177/T220 fixes; `ae-wasm` (180) T276 CallSession/CallStep/HostAbort/
  resume_call/deferred start/tags.
- **Fuzz package:** 262 tests across 88 seeded targets (all 62 upstream
  libFuzzer targets plus 26 Blood-only targets: `jit_diff` and 25 extended
  parser/codec/network targets) with 82 upstream seed files across 42 target
  seed directories and 174 deterministic non-seeded tests. `blood test fuzz
  --fuzz 8` runs the 88 seeded targets for 8 cases each and skips 174
  non-seeded tests. See [`../fuzz/README.md`](../fuzz/README.md).
- **`ae-appkit`/`ae-sandbox`/`ae-gpu`/`ae-net`/`ae-text`/`ae-embed-ffi`/`ae-ipc`/
  `ae-kernel`/`ae-embed` FFI bridges:** opt-in native C shims
  (`appkit_bridge.c` 1,175 lines, `sandbox_bridge.c` 1,185 lines,
  `metal_bridge.c` 2,462 lines, `vulkan_bridge.c` 2,302 lines,
  `keychain_bridge.c` 683 lines, `coretext_bridge.c` 365 lines,
  `posix_bridge.c` 1,300 lines (shared by `ae-ipc`/`ae-kernel`/`ae-embed`)).
  See [SECURITY.md](SECURITY.md).

## How status is tracked

1. **Code, tests, and manifests are authoritative.** `package.blood` records
   package membership, dependencies, and FFI; `*.blood` files hold source and
   tests. A status claim must be backed by a passing scoped or workspace test.
2. **53 packages carry `PORT_STATUS.md`** with module maps, deliberate
   adaptations, and dependency gaps: `ae-a11y`, `ae-agent`, `ae-appkit`,
   `ae-audio`, `ae-codec`, `ae-codegen`, `ae-compositor`, `ae-css`,
   `ae-devtools`, `ae-dom`, `ae-embed`, `ae-embed-ffi`, `ae-encoding`,
   `ae-extensions`, `ae-gc`, `ae-gpu`, `ae-html`, `ae-idl`, `ae-ipc`,
   `ae-ipc-schema`, `ae-jit`, `ae-js-bytecode`, `ae-js-vm`, `ae-kernel`,
   `ae-layout`, `ae-net`, `ae-page`, `ae-paint`, `ae-pdf`, `ae-raster`,
   `ae-regex`, `ae-render-tree`, `ae-renderer`, `ae-runtime`, `ae-sandbox`,
   `ae-shader`, `ae-shell`, `ae-shell-headless`, `ae-specgen`, `ae-storage`,
   `ae-storage-kv`, `ae-style`, `ae-testing`, `ae-text`, `ae-url`, `ae-wasm`,
   `ae-webgpu`, `ae-webidl`, `ae-webnn`, `ae-webrtc`, `ae-workers`, `ae-xml`,
   and `ae-xslt`. Three crates without one (`ae-base`, `ae-jit-masm`,
   `ae-js-syntax`) record limits in module comments and this documentation
   set.
3. **Docs mirror those files.** [CRATE_MAP.md](CRATE_MAP.md) maps each crate
   and status (61 entries); [PARITY.md](PARITY.md) details gaps by area;
   [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md) records Test262/WPT
   evidence; this page records the latest verification snapshot and coverage
   totals; [CHANGELOG.md](../CHANGELOG.md) records releases/parity waves;
   [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) defines the release flow;
   [`../fuzz/README.md`](../fuzz/README.md) maps fuzz targets.
4. **Status vocabulary:** *Complete* (ported API/module/test scope with notes,
   not full 80d parity), *Partial* (material unimplemented portion: currently
   only `ae-js-vm`), and the ancillary packages (complete). Reference-scope
   limits and remaining parity gaps are kept as notes rather than hidden.
5. **Updating status:** when a gap closes or behavior changes, update the
   relevant `PORT_STATUS.md`/source comment, this page's snapshot, the affected
   rows in [CRATE_MAP.md](CRATE_MAP.md)/[PARITY.md](PARITY.md), `README.md`
   numbers, and [CHANGELOG.md](../CHANGELOG.md). Re-run `blood check` and the
   whole workspace `blood test` after `ae-js-vm` changes; run
   `blood test fuzz --fuzz 8` after fuzz/decoder/VM/JIT changes; run
   `blood run xtask -- status` and the Markdown link/anchor checker after
   documentation edits. This page was refreshed in T279 after the wave-2 gap
   closures; keep the pending-gap list current as remaining blockers close.

## Related documents

- [ARCHITECTURE.md](ARCHITECTURE.md) — pipeline and Blood adaptations.
- [PARITY.md](PARITY.md) — honest gap detail per crate/area.
- [CRATE_MAP.md](CRATE_MAP.md) — all 56 crates and five ancillary packages (61 entries).
- [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md) — Test262/WPT records.
- [TESTING.md](TESTING.md) — commands, fuzz runs, skips, fixtures, lint status.
- [SECURITY.md](SECURITY.md) — experimental security posture.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release identity and checks.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target mapping and invariants.
- [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) — Rust reference status.
- [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) — upstream Rust reference overview.
