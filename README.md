# Blood Engine

Blood Engine is the [Blood](https://blood-lang.org) edition of **Aux Engine**:
a parallel, from-scratch port of the Aux Engine workspace into Blood **0.0.30**.
`blood-engine/` is the standalone workspace root for **Blood Engine 0.1.0** (all
Blood packages carry version `0.1.0`), pinned by
[`workspace.blood`](workspace.blood) to Blood `0.0.30`. Every line of engine,
browser, build, and test code we own is written in Blood (zero owned C, C++,
Objective-C, Rust, Python, or shell sources — enforced in CI); the operating
system's own native libraries (such as AppKit, Metal, CoreText, CoreFoundation,
Security, libc, and `libvulkan`) are still called directly through Blood FFI.
The Rust workspace in the upstream Aux Engine repository remains the reference
implementation and is not modified by this tree.

> **Security notice:** Blood Engine's TLS and cryptography implementations are
> **unaudited**. Do not enter real passwords, accounts, or payment information
> in this browser. Read [docs/SECURITY.md](docs/SECURITY.md) before browsing
> untrusted sites.

**Parity target: Aux Engine commit `80d9660b` (Dec 24, 2026).** The port
started from the Dec 14 commit `47e5ce48`; 730 upstream commits landed after
that point. The T149–T243 parity wave and the wave-2 gap closures (T245–T278)
merged on current main port a substantial subset of those changes. This is a
**parity port in progress, not full 80d9660b parity**: exact remaining gaps are
documented per crate below, in [docs/PARITY.md](docs/PARITY.md), and in each
package `PORT_STATUS.md`.

> **Experimental, pre-alpha.** Blood Engine is a source-level port intended for
> development and conformance work. It is not production software. Read
> [docs/SECURITY.md](docs/SECURITY.md) before running untrusted input.

## At a glance

- **Crates:** **56 crate packages** under `crates/<crate-name>/` (all 54
  pre-80d crates plus the 80d9660b additions `ae-idl` and `ae-page`);
  **55 are classed complete** for ported API/module/test scope with documented
  gaps, and **`ae-js-vm` is partial** (arena interpreter with extensive
  80d/JIT/DOM/web-platform slices; remaining gaps are documented in
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md)).
  "Complete" is not a claim of full 80d9660b parity.
- **Ancillary packages:** `xtask` (35 tests), `bindings` (19 tests),
  `devtools-ui` (7 tests), `fuzz` (262 tests; 88 seeded targets across 88
  target files: all 62 upstream libFuzzer targets plus 26 Blood-only targets;
  82 upstream seed files), and `cli` (0 tests; thin root CLI wrapper for
  `ae-shell-headless`).
- **Toolchain and version:** Blood **0.0.26**, pinned in
  [`workspace.blood`](workspace.blood); workspace members are `crates/*`,
  `devtools-ui`, `xtask`, `bindings`, `fuzz`, and `cli`. All packages are
  version `0.1.0`.
- **Verification snapshot (2027-01-02, macOS arm64; final verified code tree
  `0c69d1332`):**
  - `blood check` — clean (`ok: check`)
  - `blood test --timeout 300` — **6,557 picked / 6,557 passed / 0 failed /
    8 skipped / 0 refused** (`picked=6557 executed=4827 passed=6557 failed=0
    skipped=8 refused=0 cached=1730`; the 8 skips are 7 `@skip` declarations
    plus the Linux-only Vulkan test skipped on macOS). Current source declares **6,558
    non-skipped tests, 7 `@skip` declarations, 6,565 declarations total**. See
    [docs/TESTING.md](docs/TESTING.md#recorded-verification-snapshot-2027-01-02-code-tree-at-0c69d1332).
  - `blood test fuzz --fuzz 8` — 88 seeded fuzz targets pass (8 cases each);
    174 non-seeded tests skip in fuzz mode (`picked=88 executed=88 passed=88
    failed=0 skipped=174 refused=0`)
  - `blood lint --json` — 0 errors, **2,896 findings** (259 warnings,
    2,637 advice; exit 1; mechanical `needless_clone`/`unwired_export`/
    `shadowed_param`/`unmarked_copy` and intentional `unwired_export`/test
    debt; see [docs/TESTING.md](docs/TESTING.md#lint-status))
  - `blood run xtask -- status` — 0 violations
  - Link/anchor checker — 0 broken relative links or anchors across
    `README.md`, `CHANGELOG.md`, `docs/*.md`, and `fuzz/README.md`
  - GitHub Actions — [`.github/workflows/ci.yml`](.github/workflows/ci.yml)
    runs separate `blood check` and `blood test --timeout 240` jobs on macOS
    arm64, Linux x86-64, and Linux arm64 runners with pinned Blood 0.0.26.
    Final run `53320817079` passed all six jobs: macOS arm64
    `picked=6557 passed=6557 skipped=8 cached=2527`; Linux x86-64 and Linux
    arm64 each `picked=6508 passed=6508 skipped=57 cached=2527`.
  - Test262 — full tier 0 on code tree `0c69d1332` finished
    **42,427/52,336 passed, 9,908 failed, 1 harness error, 0 timeouts/crashes**
    (0 missing/duplicate); 9-suite tier-0 `--gc-stress` passed **1,328/1,328**.
    See [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md).
  - Historical Linux evidence: the wave-2 Docker **Ubuntu 24.04 arm64**
    (Blood 0.0.26 linux-arm64) full run passed **6,445/6,445 tests, 0 failed,
    57 skipped, 0 refused** (`blood check` ok); an earlier cloud Linux x86_64
    Ubuntu 24.04 VM run passed **6,448/6,448 tests, 0 failed, 57 skipped,
    0 refused** (cached full run `executed=4395 cached=2053`; an uncached rerun
    had one timing-sensitive kernel SHM failure that passed isolated rerun).
    Active Linux verification now runs on GitHub-hosted CI and E2B Linux. The
    prior pre-wave-2 tree passed 6,105/6,105 (125 skips); earlier live x86_64
    Ubuntu 24.04 evidence (pre-wave) was 4,542 passed / 0 failed / 37
    macOS-only skips / 0 refused, plus T141 lavapipe Vulkan compute and T138
    aarch64 seccomp/Landlock probes.
Exact counts for a local run may differ with caching; see
[docs/STATUS.md](docs/STATUS.md) for how the snapshot was taken.

## What the parity waves added

The T149–T243 parity wave and the wave-2 gap closures (T245–T278) merged a
substantial subset of `80d9660b`, not full parity. Highlights include:

- **New crates:** `ae-idl` (interface compiler/parser/validator/Rust/fuzz/Vest
  codegens/CLI, 6 tests, byte-for-byte differential parity) and `ae-page`
  (127 active tests, 1 skipped declaration: the manual golden helper;
  render/load/paint/layout/frames/settle/progressive/color-glyph v0/phase
  trace). Wave-2 closed every `ae-page` dependency skip: Path2D, readyState
  transitions, numeric Window named access, async/streaming fetches, sendBeacon
  budget, and the login TLS/H2 session pooling/cookie jar fixture. `ae-storage`
  gained the IndexedDB server/proto/wire/service bridge (93 tests); T232 added
  the kernel storage channel adapter/IDB batch round trip.
- **JavaScript runtime and compiler pipeline:** `ae-js-vm` (308 tests, partial)
  adds XHR, Canvas2D/OffscreenCanvas/PNG/DOMMatrix/Performance/MessageChannel/
  requestIdleCallback/FontFace, XPath/XSLTProcessor, HTML extras, IndexedDB JS
  bindings, rejection events, module Workers/`importScripts`/`WorkerLocation`,
  mark-and-sweep object/string/environment reclamation with automatic
  allocation-debt collection at interpreter safepoints, including nested
  interpreter frames while ancestor frames are rooted (suspended await/thenable
  frames stay rooted; native callbacks, native constructors, proxy traps, and
  coercion hooks suppress nested collection; plain script calls now use heap frames with `MAX_CALL_DEPTH` 16,384 while native re-entry stays capped at 128), plus
  GC stress mode and the `nested calls collect automatically and record peak
  live cells` test, system-entropy-seeded
  realm CSPRNGs, T214/T229 CSSOM View scroll state/
  APIs/events, and T237 exception routing/var env/BigInt/arguments/Array.from/
  descriptors/resizable views. T261/T265 complete the guarded-region runtime,
  real loop-OSR interpreter hook, VM interrupt latch, script-tier execution,
  forced-deopt telemetry, and deferred-boundary dispatch; the selected 9-suite
  Test262 scope matches Rust `80d9660b` exactly (tier0 1,328/1,328, tier1
  377/1,328, tier2 1,311/1,328, tier3 949/1,328; see
  [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md)). `ae-codegen`
  (61 tests) adds full Arm64/x86-64 assemblers and emulators, CFG IR, CFG
  compiler/stack maps/deopt points, and `ae-js-bytecode` derives `Op` `Copy`.
  `ae-jit` (273 tests) adds T227 script-tier/region-planner deltas, 17
  deopt/tier2 tests, and T261/T265 runtime regression tests; T242 aligns
  test262_vm tier2/variant expectations with 80d deferred-boundary semantics.
- **Networking:** `ae-net` (503 tests) adds NET-12 typed cert errors/CT/CRLite/
  session store/exceptions/ECH/client certs, NET-08 Clear-Site-Data/persistent
  HSTS/cache/cookies/No-Vary-Search/206, SVCB/HTTPS/Happy Eyeballs v3/DNS
  cache, H2/H3/HTTP1/64K/MIME/CSP/CORS fixes, polled `NetworkService`/H2 pool/
  SAN + resolver coalescing/304 revalidation, two-tier disk cache/memory LRU/
  SWR/cookie persistence/multipart 206, T215 stale-if-error/bounded SWR
  drain+telemetry/disk index digests/partial persistence, T228 Brotli
  `Content-Encoding: br`, T260 per-hop measured fetch timing spans/phase trace,
  and T275 resolver config/split-horizon fallback, Happy Eyeballs racer,
  `ReactorHandle` queue envelope, per-request TLS override, range revalidation,
  H2 multi-chunk fix, and 1/100 MiB bulk tests. Remaining service/reactor gaps
  are documented below and in `crates/ae-net/PORT_STATUS.md`.
- **Graphics/text/codecs/PDF:** `ae-gpu` (56 tests: 55 macOS-runnable + 1
  Linux-only) adds live macOS Metal IOSurface shared surfaces and
  `MTLSharedEvent` timeline fences (T188), T220 parity audit, T235 R20a GPU
  raster core (retained target, 12 AOT pipelines, strip/glyph/compute passes,
  live Metal tests), T238 unsnapped quad integration, and T255 tight layer
  bounds, persistent glyph-atlas buffer cache, and render-pass wrapper.
  `ae-raster` (91 tests) adds R19 compact formats/analytic AA/fast rasterizer,
  analytic SVG coverage, T238 `HybridRasterizer` GPU wiring with live Metal
  parity, T255 bounded-dispatch/glyph-atlas cache tests, and T278 sampled scene
  pipeline/sprite compositor grouping. `ae-shader` (19 tests) validates the
  R20a shader corpus. `ae-text` (258 tests) adds COLRv1 variation deltas/clip2/
  PaintGlyph2, EBDT/CBDT bitmaps, WOFF1/2, Brotli-backed WOFF2, callback-free
  WOFF1 decoding, packed shaping, R14 helpers, and T276 composite CBDT/EBDT
  PNG components, ClusterGlyphs, zero-copy TTC scan, and Borrowed blob.
  `ae-codec` (109 tests) adds BMP/ICO/CMYK JPEG/gain maps/scaling/unified
  animation/Exif and the full RFC 7932 Brotli decoder. `ae-pdf` (64 tests)
  adds display-list/software rendering, image XObjects/inline images,
  clipping, shadings/patterns, CMaps/Type0/encodings, DCT/CCITT, blend modes,
  soft masks (`TR`/`BC`/`G`/`Matte`), Separation/DeviceN/Lab, function 0/4
  shadings, ShadingType1, patterns, text mode 3/widths, Type0 widths/UseCMap,
  ICCBased/Indexed bases, DCT Decode, T.6 uncompressed, and Type1 encodings.
  `ae-xslt` (69 tests) adds T226 keys/variables/attribute-sets/namespaces/
  number fixes and WPT fixtures.
- **Rendering/runtime/platform:** T254 migrates `ComputedStyle` to typed
  `PropertyId` storage (`PropertyMap`/`PropertyIdSet`/`CssomColorTokens` +
  `property_index`) across style/layout/paint/render-tree/runtime/js-vm/page/
  shell/headless. `ae-dom` (198 tests) adds T217 atoms/indexes/shared attrs/
  typed `DomDelta`/slots/animation bounds/SMIL/CDATA/PI/tables/scroll offsets
  and T225 canvas path fill/stroke/blends/cross-canvas blit/slot revisions.
  `ae-css` (336 tests) and `ae-style` (338 tests) add T219 COW custom
  properties/CSSOM transform serialization/cascade and `@scope` caches/UA and
  presentational hints/marker animation/viewport absolutize. `ae-layout`
  (572), `ae-paint` (165), and `ae-runtime` (257) add T214/T229 nested
  scrollport offsets/scroll APIs and events, T231 SVG markers/feImage/patterns/
  textPath/analytic AA/SMIL/vector integration, and T239 cloned inline
  edges/vertical decorations. `ae-html` (46), `ae-xml` (32), `ae-webidl` (3),
  and `ae-workers` (12) add T221 deltas. `ae-renderer` (28), `ae-kernel` (48),
  `ae-ipc` (37), and `ae-ipc-schema` (58) add T211 renderer v6 page routing/
  ring models/SHM descriptor models, T223 full typed v6 messages/domain
  bridge/codecs, T232 kernel storage channel/IDB batch round trip, T241
  `SharedBrowserKernel`/`IsolatedSession.with_browser_kernel`, T262 real POSIX
  SHM/memfd/seals/SCM_RIGHTS/process supervision and forked OS storage child,
  and T277 descriptor-bearing `LoadDocumentShm`/`AttachFonts`/`AttachRing`,
  sealed `BulkCommand`/bulk credit, socket timeouts, surface/fence handles,
  and renderer realm interrupt/cancel. `ae-sandbox` (31 tests) adds per-role
  profiles/scoped policy.
- **Shell/embed/AppKit/testing:** `ae-shell-headless` (318 active tests, 1
  skipped declaration: the manual golden helper) adds WebDriver backend/CLI/
  loopback server, phase trace/tiers/probe/tolerant layout, T236 unskips/
  navigation wrappers, T240 71 ported upstream tests/`SharedSubresourceCache`/
  stylesheet URL bases, T245–T260 all 14 remaining upstream tests (7
  progressive loading, 6 module graph, dynamic stylesheet), all SVG/CSSOM/
  phase-trace blockers, and real 8 MiB-stack 10k-deep rendering. `ae-shell`
  (230 tests) adds T213/T233/T241/T263/T266/T273/T278 retained command-level
  `ViewportRenderer`, scroll-only reuse/tile/sprite grouping, AppKit
  `NSTextInputClient` full protocol/interpretKeyEvents/screen rect, WebDriver
  durable storage runtime/live bounds, Wayland plan, and 31 new upstream
  tests; 60 upstream shell test functions remain unported. `ae-embed` (113
  tests) adds T224 host contract/dynamic scripts, T257 all 5 JS persistence
  tests, shared IndexedDB cross-tab upgrades/durable restart, `LocalStorageBackend`,
  T268 opt-in real OS storage child, per-view DB transport, external CSS
  invalidation, and interrupt/LocationRequested parity. `ae-appkit` (21 tests)
  adds rich events/IME/surfaces, T266/T273 substring/screen-rect/
  `interpretKeyEvents:`/plain-key routing. `ae-devtools` (20 tests) adds
  WebDriver Classic/BiDi protocol/transports; `ae-testing` (390 tests) adds
  receipt v2/replay/WPT server/perf_lab/js_micro/reftest/IDL cache/startup/
  Test262 VM/T207 R03+sandbox renderer tests/T274 real Chrome WebDriver
  session, measure_chrome_tabs, live wptserve document/include/cookie bridge,
  and Test262 module OSR evidence.
- **Conformance and fuzz:** T222 ports all 62 upstream fuzz targets to **88
  Blood targets / 262 tests / 82 seed files** across 42 target seed directories
  with registry/coverage checker. T237 Test262 tier0 is **1,328/1,328** in the
  9-suite CI scope; T265 adds tier1 377/1,328, tier2 1,311/1,328, tier3
  949/1,328, matching Rust exactly on the selected scope. T243 WPT is
  **677/678** (css-color 321/321, css-display 225/226 with only
  `run-in/run-in-replaced-001.xht` failing exactly as Rust `80d9660b` on the
  same host, css-nesting 17/17, css-shadow 114/114). Top-sites remains
  100/100. See [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md).
- **Smaller 80d deltas:** `ae-a11y` full pinned static WPT corpus (1,188 rows:
  accname 510, wai-aria 264, html-aam 362, core-aam 8, svg-aam 44; 179 tests),
  `ae-extensions` manifest/patterns/rules/storage/messaging (27 tests),
  `ae-audio`/`ae-webnn`/`ae-webrtc`/`ae-webgpu`/`ae-compositor` (30/12/35/20/
  15 tests; T269 adds SDP/STUN/ICE/TURN/DTLS/SRTP/SCTP models and UDP
  loopback; T270 adds CPU WebGPU resources/pipelines/bind groups/command
  encoder/render+compute execution/shader cache), `ae-gc` (79 tests),
  `ae-regex` (60), `ae-url` (72), `ae-encoding` (68, 3,889 WPT rows +
  ISO-8859-8 fix), `ae-css`/`ae-style` webref registry and honest
  `CSS.supports`/shapes/parser fixes.

## Quick start

```sh
export PATH="$HOME/.blood/bin:$PATH"
cd blood-engine
blood check
blood test
blood test fuzz --fuzz 8
blood lint
```

`blood check`, `blood test`, and `blood lint` operate on the Blood workspace in
`blood-engine/`; no Rust build is required for the Blood tree. See
[docs/BUILDING.md](docs/BUILDING.md) for installing the toolchain, verified
`blood build` entry points (`cli.headless.main` for the headless CLI,
`ae.shell.main` for the interactive shell, and the `ae.embed.ffi` C ABI
library artifacts), [docs/TESTING.md](docs/TESTING.md) for scoped commands, and
[`fuzz/README.md`](fuzz/README.md) for the fuzz target mapping.

## Relationship to the Rust reference

- The Rust tree in the upstream Aux Engine repository (`crates/`, `xtask/`,
  `bindings/`, `devtools-ui/`, `fuzz/`) is the behavioural reference. It is
  unchanged by Blood Engine. The upstream Aux Engine repository's
  [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) links to this Blood Engine edition and keeps the
  Rust reference instructions separate.
- Each Blood package mirrors one Rust crate: package name = Rust crate name,
  namespace = crate name with `-` replaced by `.` (for example `ae-net` → package
  `ae-net`, namespace `ae.net`). A few packages add sub-namespaces that mirror
  Rust modules (for example `ae.testing.wpt_dom`). The `fuzz` package shares
  one flat `fuzz` namespace.
- Rust source files map to same-named `.blood` files (or directories when a
  module has children). Public API names, constants, error variants, and unit
  tests are ported with the same semantics where Blood 0.0.26 allows it.
- Blood has no `unsafe`, no `usize`-as-index convention, no destructors, and no
  trait objects. Ports use Blood idioms: `std.Show` for `Display`, `Result` and
  `fails` for errors and panics, explicit `Root.release`/`close` for linear
  resources, and service rows for host I/O. See
  [docs/CONVENTIONS.md](docs/CONVENTIONS.md).

## Layout

```text
blood-engine/
├── workspace.blood          # Workspace members and toolchain pin (0.0.26)
├── crates/<ae-*>/           # 56 Blood packages mirroring upstream crates/
│   ├── package.blood        # Package name, version, deps, optional ffi block
│   ├── *.blood              # Source and tests mirroring the Rust module tree
│   ├── testdata/            # Vendored fixture slices where needed
│   └── PORT_STATUS.md       # Adaptation and gap notes (53 packages)
├── fuzz/                    # Blood port of upstream fuzz (88 seeded targets, 262 tests)
├── xtask/                   # Blood port of the Rust xtask crate
├── bindings/                # Blood model of the upstream language bindings
├── devtools-ui/             # Blood port of devtools-ui/accessibility-panel.ts
├── cli/                     # Root CLI entry for ae-shell-headless (cli.headless.main)
├── docs/                    # This documentation set
├── CHANGELOG.md
└── LICENSE                  # MIT (copy of the upstream Aux Engine LICENSE)
```

There are 1,494 `.blood` files totalling 1,189,217 lines (source, tests, and
generated data tables), plus vendored fixture slices under package
`testdata/` directories and 82 seed files under `fuzz/seeds/`. The `.gitignore`
excludes `/target`, `/.blood`, `*.swp`, and `.DS_Store`.

## Documentation

| Document | Contents |
| --- | --- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Engine pipeline, crate layers, Blood adaptations (arena VM/DOM snapshot bridge, native Metal/Vulkan/FFI bridges, clean-room codecs), fuzz package |
| [docs/CRATE_MAP.md](docs/CRATE_MAP.md) | All 56 crates and five ancillary packages (`xtask`, `bindings`, `devtools-ui`, `fuzz`, `cli`): Rust crate → Blood package/namespace → status and notes (61 entries) |
| [docs/STATUS.md](docs/STATUS.md) | Current verification snapshot, complete vs. partial coverage, how status is tracked |
| [docs/PARITY.md](docs/PARITY.md) | Detailed parity and gap report per area, including `ae-js-vm` gaps, TLS/QUIC/HTTP-3 limits, native Metal/Vulkan/sandbox/Keychain/CoreText status, clean-room implementations |
| [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md) | T152/T161/T237/T265 Test262 and T173–T243 WPT records plus wave-2 verification snapshot against 80d9660b with caveats and evidence paths |
| [docs/BUILDING.md](docs/BUILDING.md) | Installing Blood 0.0.26, PATH, package layout, commands |
| [docs/TESTING.md](docs/TESTING.md) | Test commands, scoped runs, fuzz commands, skips, conventions, fixtures, lint status |
| [docs/PORTING.md](docs/PORTING.md) | Workflow for porting Rust modules and tests into Blood, fuzz/corpus guidance |
| [docs/CONVENTIONS.md](docs/CONVENTIONS.md) | Blood 0.0.26 idioms and traps, ownership, services, FFI, namespace mapping |
| [docs/SECURITY.md](docs/SECURITY.md) | Experimental security posture, crypto/TLS/QUIC and sandbox caveats, native FFI notes |
| [docs/RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md) | Release identity (Blood Engine 0.1.0 / Blood 0.0.26) and verification checklist |
| [fuzz/README.md](fuzz/README.md) | Rust fuzz target → Blood entry point mapping, URL invariants, JIT differential harness, fuzz commands |
| [CHANGELOG.md](CHANGELOG.md) | Release history (initial 0.1.0, 80d parity wave, and wave-2 gap closures) |
| [`SPEC.md`](https://github.com/robzilla1738/aux-engine/blob/main/SPEC.md), [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md), [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) | Upstream Aux Engine Rust reference specification, overview, and status |
| [`SECURITY.md`](https://github.com/robzilla1738/aux-engine/blob/main/SECURITY.md) | Upstream Aux Engine Rust reference security policy |

## Status summary and documented gaps

55 crates and all ancillary packages (`xtask`, `bindings`, `devtools-ui`,
`fuzz`, and the thin `cli` wrapper) are classed **complete**: their public APIs,
module coverage, and ported test suites exist and pass. "Complete" describes
port scope relative to the Rust reference crate, not conformance of the overall
engine against browsers or full 80d9660b parity. Key differences and remaining
gaps are:

- **80d9660b parity is in progress, not complete.** The T149–T243 parity wave
  and wave-2 gap closures (T245–T278) have landed, but exact remaining gaps
  exist per crate. Still-open areas include: Test262 beyond the selected
  9-suite scope (the selected scope matches Rust tier-for-tier; full tier 0
  on `0c69d1332` recorded **42,427/52,336 passed, 9,908 failed, 1 harness
  error, 0 timeouts/crashes**, and the selected 9-suite tier-0 `--gc-stress`
  scope passed **1,328/1,328** as recorded in
  [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md); full tiers
  1–3 remain unmeasured; unavailable counts 17/17/173 match Rust),
  WPT suites beyond css-color/display/nesting/shadow, the one same-host
  upstream WPT failure `css-display/run-in/run-in-replaced-001.xht`, **60
  unported upstream `ae-shell` test functions**, remaining `ae-js-vm` semantic/
  arena gaps, PDF JPX/JBIG2/encryption/linearization/full CFF-CID/remote fetch,
  kernel no separately built execve/seccomp storage binary or renderer reader
  thread, net no mio/OS reactor thread or in-flight cancellation, security
  crypto/TLS/QUIC/Brotli external interop and audit, legacy compatibility APIs
  (`ae-ipc-schema` aliases, legacy `ae-storage` IndexedDB API, `ae-embed`
  `ABI_VERSION` 1), live Chrome/WindowServer/Wayland/Linux x86_64 evidence,
  and lint debt. The
  per-crate gaps are catalogued below and in [docs/PARITY.md](docs/PARITY.md).
- **`ae-js-vm` is partial (308 tests).** The arena interpreter implements core
  values, symbols, collections, typed arrays/`ArrayBuffer`/`DataView`/`Atomics`,
  classes/private fields/`super`, RegExp extensions, `TextEncoder`/`TextDecoder`,
  `structuredClone`, `URL`/`URLSearchParams`, `AbortController`/`AbortSignal`,
  Web Storage, timers/rAF, generators/async, Promise species/subclasses,
  `Proxy`/`Reflect`, modules/source-phase imports/`import.meta.resolve`,
  WebAssembly JS API (Tag/Exception/externref/resumable callbacks/persistent
  instances/start functions), broad `crypto.subtle`, Intl/Temporal subsets,
  streams/`Headers`/`Request`/`Response`/`fetch` objects, Web Animations
  basics, `Blob`/`File`/Blob URLs, `WeakRef`/`FinalizationRegistry`, Worker
  (classic + module/`importScripts`/`WorkerLocation`) and WebSocket interfaces,
  ShadowRealm, and the arena DOM platform (selectors, events, MutationObserver,
  forms/submission/form-state restore, CSSOM, Range/Selection, canvas 2D,
  customElements including customized built-ins/form-associated internals/
  scoped registries, shadow roots, TreeWalker/NodeIterator, DOMRect,
  `Element.animate` sampling, XPath/XSLTProcessor, HTML extras, IndexedDB JS).
  T261/T265 add guarded-region runtime, forced deopt/telemetry, loop-OSR
  interpreter hook, VM interrupt latch, and script-tier execution; the selected
  Test262 scope matches Rust on tiers 0–3. Remaining gaps include
  same-evaluation mutation-then-layout reads, smooth scroll/scrollend and
  scrollbar painting, `Element.animate`/`listStyleImage` VM fallback, FontCheck
  without glyph shaping, pseudo-element CSSOM only `::before`/`::after`,
  in-process cooperative Workers without OS threads, host-driven WebSocket
  without bundled TCP, custom-element reaction timing/IndexedDB race corners,
  XPath variable/namespace simplifications, HTML streaming/date/file input
  extras, stateful host trait retention, stateless `fetch()` pointer,
  system-entropy-seeded realm CSPRNG, deterministic English/Western Intl/Temporal,
  no native machine-code JIT execution (safe emulator), and ShadowRealm host
  `$262` hooks outside `importValue`. See
  [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate) and
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md).
- **`ae-net` (503 tests) has clean-room TLS 1.3, protected QUIC, HTTP/3,
  encrypted DNS and cache/privacy layers, but is unaudited.** T151 default
  issuer verification, T172 NET-12 certificates/CT/CRLite/session store/ECH/
  client certs, T185 NET-08 privacy/cache/cookies/206, T190 DNS SVCB/HTTPS/
  Happy Eyeballs/H2/H3/HTTP1/MIME/CSP/CORS, T194 polled NetworkService/H2
  pool/coalescing/304, T203 two-tier disk cache/LRU/SWR/cookie
  persistence/No-Vary-Search/multipart 206, T215 stale-if-error/bounded SWR
  drain/telemetry/disk digests/partial persistence, T228 Brotli
  Content-Encoding, T260 measured per-hop fetch timing spans/phase trace,
  and T275 resolver config/split-horizon fallback, Happy Eyeballs racer,
  `ReactorHandle` queue envelope, per-request TLS override, range
  revalidation, H2 multi-chunk fix, and 1/100 MiB bulk tests are implemented.
  Remaining gaps: crypto/TLS/QUIC unaudited; external interop only loopback
  OpenSSL 3.6.3 TLS 1.3/HTTP/1.1 (no QUIC/HTTP3/DNS); default `client_config`
  structural-only; no non-macOS keychain and default login-keychain unverified;
  revocation snapshot-based with explicit fetch/refresh helpers; compact QUIC
  without full RFC 9002 pacing/frame packing; compact dynamic QPACK ack
  heuristics/static push-promise paths; no PAC fetching/evaluation; Basic-only
  HTTP/HTTPS proxy auth (SOCKS5 no-auth/userpass only); no MASQUE/CONNECT-UDP/
  H3-over-proxy; no system resolver/DNSSEC/TSIG/EDNS policy; same-transport
  retry only; no mio/OS reactor thread, cross-thread channels, or mid-socket
  in-flight cancellation; caller-driven Happy Eyeballs racer; caller-pumped/
  synchronous resolver worker; H2 transport sharing is logical only; per-
  request TLS override does not cover resolver TLS config; no autonomous
  background SWR thread; loopback tests only. `ae-net` carries 18 advice
  findings.
- **`ae-gpu` (56 tests: 55 macOS-runnable + 1 Linux-only) routes portable
  `Device` to native Metal on macOS arm64 and native Vulkan 1.3 on Linux with
  no silent software fallback.** T188 adds live macOS Metal IOSurface shared
  surfaces and `MTLSharedEvent` timeline fences; T177 adds swapchain validation
  deltas; T141 fixes SPIR-V interfaces; T235 adds the R20a GPU raster core
  (retained target, 12 AOT pipelines, strip/glyph/compute passes, live Metal
  tests); T238 adds unsnapped quad integration; T255 adds tight layer bounds,
  persistent glyph-atlas buffer cache, and render-pass wrapper. Earlier live
  Linux lavapipe compute was verified in T138/T141 on x86_64 Ubuntu 24.04
  (`[7, 11, 17, 27]`) and aarch64 Docker (42), with `spirv-val` clean; the
  final wave-2 Linux Docker run passed 6,445/6,445 tests (0 failed, 57
  skipped, 0 refused), including the Linux-only lavapipe compute test; no
  physical GPU was exercised;
  non-coherent paths, async fence waits, and cross-process IOSurface handoff
  remain untested; graphics/texture/render-pass entries on the HAL remain
  typed milestone errors. C bridge sizes: `metal_bridge.c` 2,462 lines,
  `vulkan_bridge.c` 2,302 lines.
- **`ae-shell-headless` (318 active tests, 1 skipped declaration, 319
  declarations).** CLI eval/render/serve, file/network loaders, render
  pipeline, deterministic PNG, WebDriver backend/CLI/loopback server (T204),
  phase trace/script tiers/`--probe-interactions`/tolerant layout (T191),
  100 top-sites gate, seeded HTTPS integration, T236 unskips/navigation
  wrappers, T240 71 ported upstream tests with `SharedSubresourceCache` and
  stylesheet URL bases, and T245–T260 ported all 14 remaining upstream tests
  (7 progressive loading, 6 module graph, dynamic stylesheet), closed all SVG/
  CSSOM/phase-trace blockers, and added real 8 MiB-stack 10k-deep rendering.
  Only the manual `regenerate_goldens` helper remains skipped. See
  [`crates/ae-shell-headless/PORT_STATUS.md`](crates/ae-shell-headless/PORT_STATUS.md).
- **`ae-page` (127 active tests, 1 skipped declaration, 128 declarations: the
  manual golden helper).** New 80d9660b crate covering render/load/paint/
  layout/frames/settle/progressive/color-glyph v0/phase trace; T212/T231/T234/
  T239 added the full color-glyph provider, SVG runtime/image integration,
  WOFF1/WOFF2 loading through `ae.text` decoders, and closed ten dependency
  skips; T245/T247/T258/T260 closed all remaining dependency skips (Path2D,
  readyState transitions, numeric Window named access, 11 async/streaming
  fetches, login TLS/H2 session pooling/cookie jar, sendBeacon). Remaining
  limits are the synchronous polled fetch host (no incremental ReadableStream
  chunks or in-flight socket cancel), SVG text/textPath legacy path, and SMIL
  root box animation; see
  [`crates/ae-page/PORT_STATUS.md`](crates/ae-page/PORT_STATUS.md).
- **`ae-shell` (237 tests) and `ae-appkit` (21 tests), 258 combined.** The headed macOS window uses the single-row chrome redesign with a shared light/dark palette, oxblood accent, cached chrome rendering, working internal/error pages, hover controls, macOS traffic-light forwarding, window dragging/full-screen toolbar handling, backing-scale Retina rendering, and address-bar DuckDuckGo search through `resolve_omnibox_input`; `scripts/build-macos-app.sh` packages `Blood Engine.app` with `BloodEngine.icns`. T263/T266/T273/T278 add
  retained command-level `ViewportRenderer`, scroll-only reuse/tile/sprite
  grouping, full AppKit `NSTextInputClient` protocol/`interpretKeyEvents:`/
  screen rect/plain-key routing, WebDriver durable storage runtime/live bounds,
  Wayland plan, and 31 new upstream shell tests. **60 upstream shell test
  functions remain unported** (9 `large_payloads`, 11 `progressive_shell`, 6
  `preview_cpu_journeys`, 7 `mac_input_journeys`, 5 `host_child_authority`,
  3 `indexeddb_profile`, 2 `network_session`, 2 `perf_and_recovery`, 1 each
  `a11y_child_authority`/`hang_stop_latency`/`http_documents`/`many_tabs`/
  `reliability_stress`/`renderer_loss_pending`, plus 3 ignored CLI WindowServer
  smokes and 6 `cpu_waste_regression`); no live WindowServer/system-IME smoke,
  native Linux Wayland smoke remains platform-gated, AppKit substring is
  marked-text only and caret x/width approximate without glyph advances.
- **FFI bridges.** `ae-appkit` (`appkit_bridge.c`, 1,175 lines; T263/T266/T273
  rich events/IME/NSTextInputClient/surfaces), `ae-gpu`
  (`metal_bridge.c`/`vulkan_bridge.c`), `ae-sandbox` (`sandbox_bridge.c`,
  1,185 lines; opt-in seccomp/Landlock live-probed on native aarch64 Docker;
  x86_64 probe under qemu emulation; default Linux path remains
  `PR_SET_NO_NEW_PRIVS`), `ae-ipc` (`posix_bridge.c`, 1,300 lines; T262/T277
  real POSIX SHM/memfd/seals/SCM_RIGHTS/process primitives), `ae-kernel`
  (uses `ae-ipc`'s `posix_bridge.c` for the forked/supervised storage child),
  `ae-embed`
  (uses `ae-ipc`'s `posix_bridge.c` for the opt-in real OS storage child),
  `ae-net`
  (`keychain_bridge.c`, 683 lines; isolated-keychain probe only), `ae-text`
  (`coretext_bridge.c`, 365 lines; T209 hidden UI fonts), and `ae-embed-ffi`
  C ABI (`out_len` is `*mut u64`; T224 adds `aux_engine_contract_version`/
  `aux_engine_host_roundtrip` exports, while `ABI_VERSION` stays 1 and the C
  header does not yet declare them). See [docs/SECURITY.md](docs/SECURITY.md).
- **Clean-room data and codecs.** `ae-encoding` (68 tests) fixes ISO-8859-8
  and measures 3,889 WPT rows; `ae-url` (72 tests) adds `parse_query`,
  doubled-`??` handling and WPT URLSearchParams rows; `ae-text` (258 tests)
  covers COLRv1 variation deltas/clip2/PaintGlyph2, EBDT/CBDT bitmaps,
  WOFF1/WOFF2, T228/T234 WOFF decoding helpers, packed shaping, R14 helpers,
  and T276 composite CBDT/EBDT PNG components, ClusterGlyphs, zero-copy TTC
  scan, and Borrowed blob; `ae-codec` (109 tests) covers BMP/ICO/CMYK JPEG/gain
  maps/scaling/unified animation/Exif and the **full RFC 7932 Brotli decoder**
  (T210, wired to Content-Encoding br in T228); `ae-pdf` (64 tests) adds
  display-list/software renderer, image XObjects/inline images, clipping,
  shadings/patterns, CMaps/Type0/encodings, DCT/CCITT, blend modes, soft masks,
  Separation/DeviceN/Lab, function 0/4 shadings, ShadingType1, patterns, text
  mode 3/widths, Type0 widths/UseCMap, ICCBased/Indexed bases, DCT Decode,
  T.6 uncompressed, and Type1 encodings; `ae-xslt` (69 tests) adds T226 keys/
  variables/attribute-sets/namespaces/number fixes and recursion bounds.
  Known limits remain (some COLRv1/bitmap formats, IFD1 Exif, arithmetic/
  hierarchical JPEG, AVIF/JXL/JBIG2 payloads, PDF encryption/JPX/full CFF-CID/
  remote fetch, AAT/SVG-in-OT fonts, curated dictionaries, deterministic CFF
  random, `shape_text*` default `ppem = 0`, Unicode 17 regex tables) in
  [docs/PARITY.md](docs/PARITY.md#clean-room-code-data-and-codecs).
- **Host/VM/storage/WebGPU/WebRTC integration.** `ae-runtime` (261 tests),
  `ae-embed` (114 tests), `ae-shell` (237 tests), `ae-shell-headless` (318
  tests), `ae-testing` (390 tests), `ae-devtools` (20 tests), `ae-page` (127
  tests), `ae-idl` (6 tests), `ae-storage` (93 tests), `ae-storage-kv` (38
  tests, 2 skipped heavy gates), `ae-wasm` (180 tests), `ae-webgpu` (20 tests),
  `ae-webrtc` (35 tests), `ae-a11y` (179 tests), `ae-kernel` (48 tests),
  `ae-ipc` (37 tests), `ae-renderer` (28 tests), `ae-appkit` (21 tests), and
  `ae-jit` (273 tests) expose host DOM/storage/snapshot APIs, host contract v2/
  v3, WebDriver Classic/BiDi, snapshot bridge and layout handler. T257/T264/
  T268 close shared IndexedDB cross-tab upgrades/durable restart,
  `LocalStorageBackend`, opt-in real OS storage child, per-view DB transport,
  shared leader group commit/shared-mutex coalescing, lazy `PinnedSnapshot`/CoW,
  exact `DurableStore.transaction` base reads/bytes, and blob-local snapshot
  errors. T269 adds WebRTC SDP/STUN/ICE/TURN/DTLS/SRTP/SCTP models and UDP
  loopback; T270 adds CPU WebGPU resources/pipelines/bind groups/command
  encoder/render+compute execution/shader cache; T271 runs the full pinned
  static a11y WPT corpus (1,188 rows); T274 adds real Chrome WebDriver session/
  `measure_chrome_tabs`, live wptserve document/include/cookie bridge, and
  Test262 module OSR evidence; T276 adds wasm `CallSession`/`CallStep`/
  `HostAbort`/`resume_call`/deferred start/tags. Remaining gaps:
  same-evaluation mutation-then-layout reads, VM animation fallback, FontCheck
  without glyph shaping, limited pseudo-element CSSOM, child Window realms/
  cross-origin isolation, XHTML streaming, transport-agnostic embedding, full
  shell animation/timeline events, live Chrome/WindowServer/Wayland/Linux
  x86_64 evidence, 60 unported shell tests, WebGPU CPU-only/single-mip
  restrictions, WebRTC in-memory TURN/bounded DTLS/no external interop,
  a11y static corpus without dynamic WPT/`test_driver` rows or native
  `NSAccessibility`, storage-kv default materialized `Snapshot`/per-operation
  descriptors/no SQLite benchmark, kernel no separately built execve/seccomp
  storage binary or dedicated renderer reader thread, PDF JPX/JBIG2/Crypt,
  legacy compatibility APIs, and security external interop/crypto audit. WPT
  DOM fixtures still report 20 PASS / 3 deliberate FAIL / 0 UNSUPPORTED.
- **Fuzz package.** 262 tests and 88 seeded targets (all 62 upstream
  libFuzzer targets plus 26 Blood-only targets: `jit_diff` and 25 extended
  parser/codec/network targets) with 82 upstream seed files across 42 target
  seed directories; `blood test fuzz --fuzz 8` runs the 88 seeded targets for 8
  cases each and skips 174 non-seeded tests. It is a parity tool, not a
  libFuzzer replacement. See [`fuzz/README.md`](fuzz/README.md).
- **Lint debt.** `blood lint --json` reports **0 errors** and **2,896 findings**
  (259 warnings, 2,637 advice; correctness 173, style 336, perf 2,387; exit 1)
  on current main at this snapshot.
  Dominant rules: `needless_clone` 2,278 (10 warnings + 2,268 advice),
  `unwired_export` 138, `shadowed_param` 99, `unmarked_copy` 80,
  `clone_in_loop` 50, `bool_param_flag` 40, `unused_needs` 39,
  `unused_fails` 38, `manual_for_else` 31, `redundant_self_copy` 27,
  `large_copy_struct` 17, `sleep_in_test` 15, `swappable_str_params` 9,
  `unused_local` 7, `silent_catch` 7, `clone_then_clear` 6,
  `empty_catch_swallow` 4, `while_push_grow` 4, `redundant_overflow_wrap` 2,
  `conditional_assert` 1, `map_double_probe` 1, `needless_get_cloned` 1,
  `silent_try_discard` 1, `reverse_pop_drain` 1. Per package: `ae-shell` 656,
  `ae-page` 313, `ae-testing` 289, `ae-js-vm` 279, `ae-layout` 183,
  `ae-storage` 181, `fuzz` 146, `ae-style` 129, `ae-paint` 98, `ae-embed` 95,
  `ae-shell-headless` 91, `ae-ipc-schema` 85, `ae-text` 80, `ae-css` 64,
  `ae-kernel` 52, `ae-runtime` 29, `ae-specgen` 19, `ae-net` 18, `ae-jit` 14,
  `ae-renderer` 13, `ae-codegen` 12, `ae-render-tree` 11, `ae-ipc` 10,
  `ae-js-syntax` 9, `ae-appkit` 6, `ae-raster` 3, and 2 each in
  `ae-a11y`, `ae-extensions`, `ae-js-bytecode`, `ae-sandbox`, plus 1 each in
  `ae-dom`, `ae-embed-ffi`, `ae-wasm`. See
  [docs/TESTING.md](docs/TESTING.md#lint-status).

## License

Blood Engine is licensed under the [MIT License](LICENSE), copied from the
upstream Aux Engine [`LICENSE`](https://github.com/robzilla1738/aux-engine/blob/main/LICENSE). Bundled data tables and fixtures retain
their upstream terms; see [`THIRD_PARTY.md`](THIRD_PARTY.md), including the
Unicode license and the html5lib/WPT notices.

The upstream Aux Engine Rust reference implementation is also MIT licensed; its
security policy is in [`SECURITY.md`](https://github.com/robzilla1738/aux-engine/blob/main/SECURITY.md).
