# Blood Engine

Blood Engine is the [Blood](https://blood-lang.org) edition of **Aux Engine**:
a parallel, from-scratch port of the Aux Engine workspace into Blood **0.0.26**.
`blood-engine/` is the standalone workspace root for **Blood Engine 0.1.0** (all
Blood packages carry version `0.1.0`), pinned by
[`workspace.blood`](workspace.blood) to Blood `0.0.26`. The Rust workspace in
the upstream Aux Engine repository remains the reference implementation and is
not modified by this tree.

**Parity target: Aux Engine commit `80d9660b` (Dec 24, 2026).** The port
started from the Dec 14 commit `47e5ce48`; 730 upstream commits landed after
that point. The 80d9660b parity wave merged on current main covers T149–T243
and ports a substantial subset of those changes. This is a **parity port in
progress, not full 80d9660b parity**: exact remaining gaps are documented per
crate below, in [docs/PARITY.md](docs/PARITY.md), and in each package
`PORT_STATUS.md`.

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
- **Ancillary packages:** `xtask` (22 tests), `bindings` (19 tests),
  `devtools-ui` (7 tests), `fuzz` (262 tests; 88 seeded targets across 88
  target files: all 62 upstream libFuzzer targets plus 26 Blood-only targets;
  82 upstream seed files), and `cli` (0 tests; thin root CLI wrapper for
  `ae-shell-headless`).
- **Toolchain and version:** Blood **0.0.26**, pinned in
  [`workspace.blood`](workspace.blood); workspace members are `crates/*`,
  `devtools-ui`, `xtask`, `bindings`, `fuzz`, and `cli`. All packages are
  version `0.1.0`.
- **Verification snapshot (2026-12-30, macOS arm64, current main through
  T243):**
  - `blood check` — clean (`ok: check`)
  - `blood test --timeout 180` — **6,149 picked / 6,149 passed / 0 failed /
    80 skipped / 0 refused** (`picked=6149 executed=6149 passed=6149 failed=0
    skipped=80 refused=0`; skips are 79 documented `@skip`
    declarations plus the Linux-only Vulkan test skipped on macOS). See
    [docs/TESTING.md](docs/TESTING.md#recorded-verification-snapshot-2026-12-30-current-main-through-t243).
  - `blood test fuzz --fuzz 8` — 88 seeded fuzz targets pass (8 cases each);
    174 non-seeded tests skip in fuzz mode (`picked=88 executed=88 passed=88
    failed=0 skipped=174 refused=0`)
  - `blood lint --json` — 0 errors, **2,056 findings** (183 warnings,
    1,873 advice; exit 1; mechanical `needless_clone`/`unwired_export`/
    `shadowed_param`/`unmarked_copy` and intentional `unwired_export` debt; see
    [docs/TESTING.md](docs/TESTING.md#lint-status))
  - `blood run xtask -- status` — 0 violations
  - Link/anchor checker — 0 broken relative links or anchors across
    `README.md`, `CHANGELOG.md`, `docs/*.md`, and `fuzz/README.md`
  - Linux evidence: the last full live x86_64 Ubuntu 24.04 `blood test` run
    was at a pre-wave commit **4,542 passed / 0 failed / 37 macOS-only skips /
    0 refused**; T141 lavapipe Vulkan compute and T138 aarch64
    seccomp/Landlock probes also passed. No full Linux run was repeated across
    the T149–T243 parity wave; fresh Linux Docker arm64 verification is planned
    after this docs snapshot and will be appended to
    [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md). See
    [docs/STATUS.md](docs/STATUS.md).

Exact counts for a local run may differ with caching; see
[docs/STATUS.md](docs/STATUS.md) for how the snapshot was taken.

## What the 80d9660b parity wave added

The T149–T243 parity wave merged a substantial subset of `80d9660b`, not full
parity. Highlights include:

- **New crates:** `ae-idl` (interface compiler/parser/validator/Rust/fuzz/Vest
  codegens/CLI, 6 tests, byte-for-byte differential parity) and `ae-page`
  (107 active tests plus 16 skipped declarations: render/load/paint/layout/
  frames/settle/progressive/color-glyph v0/phase trace, plus T212/T231/T234/
  T239 color-glyph provider, SVG vector/image integration, WOFF1/WOFF2 font
  loading, decorations, cloned inline edges, select/mask-image/selection and
  offscreen-animation throttling). `ae-storage-kv` gained a durable paged
  B+tree v2/WAL/blob engine; `ae-storage` gained the IndexedDB server/proto/
  wire/service bridge (92 tests), and T232 added the kernel storage channel
  adapter/IDB batch round trip.
- **JS runtime and compiler pipeline:** `ae-js-vm` (277 tests) adds XHR,
  Canvas2D/OffscreenCanvas/PNG/DOMMatrix/Performance/MessageChannel/
  requestIdleCallback/FontFace, XPath/XSLTProcessor, HTML extras, IndexedDB JS
  bindings, rejection events, module Workers/`importScripts`/`WorkerLocation`,
  mark-and-sweep object/string reclamation, T214/T229 CSSOM View scroll state/
  APIs/events, and T237 exception routing/var env/BigInt/arguments/Array.from/
  descriptors/resizable views. T237 brings the 9-suite Test262 CI **tier0**
  scope to **1,328/1,328** (0 crashes, 0 harness errors, rc=0). `ae-codegen`
  (61 tests) adds full Arm64/x86-64 assemblers and emulators, CFG IR, CFG
  compiler/stack maps/deopt points, and `ae-js-bytecode` derives `Op` `Copy`.
  `ae-jit` (257 tests) adds T227 script-tier/region-planner deltas and 17
  deopt/tier2 tests; T242 aligns test262_vm tier2/variant expectations with
  80d deferred-boundary planner semantics.
- **Networking:** `ae-net` (489 tests) adds NET-12 typed cert errors/CT/CRLite/
  session store/exceptions/ECH/client certs, NET-08 Clear-Site-Data/persistent
  HSTS/cache/cookies/No-Vary-Search/206, SVCB/HTTPS/Happy Eyeballs v3/DNS
  cache, H2/H3/HTTP1/64K/MIME/CSP/CORS fixes, polled `NetworkService`/H2 pool/
  SAN + resolver coalescing/304 revalidation, two-tier disk cache/memory LRU/
  SWR/cookie persistence/multipart 206, T215 stale-if-error/bounded SWR
  drain+telemetry/disk index digests/partial persistence, and T228 Brotli
  `Content-Encoding: br` (shared with WOFF2 decoding). Remaining service/reactor
  gaps are documented below and in `crates/ae-net/PORT_STATUS.md`.
- **Graphics/text/codecs/PDF:** `ae-gpu` (54 tests: 53 macOS-runnable + 1
  Linux-only) adds live macOS Metal IOSurface shared surfaces and
  `MTLSharedEvent` timeline fences (T188), T220 parity audit, T235 R20a GPU
  raster core retained target/12 AOT pipelines/strip+glyph+compute passes/live
  Metal tests, and T238 unsnapped quad integration. `ae-raster` (88 tests) adds
  R19 compact formats/analytic AA/fast rasterizer (T220), analytic SVG coverage
  (T231), and T238 `HybridRasterizer` wiring to the R20a GPU core with live
  Metal parity. `ae-shader` (19 tests) adds T220 MSL/SPIR-V fixes and validates
  the R20a shader corpus. `ae-text` (252 tests) adds COLRv1 variation deltas/
  clip2/PaintGlyph2, EBDT/CBDT bitmaps, WOFF1/2, T228 Brotli-backed WOFF2,
  T234 callback-free WOFF1 decoding, packed shaping and R14 helpers.
  `ae-codec` (109 tests) adds BMP/ICO/CMYK JPEG/gain maps/scaling/unified
  animation/Exif and the full RFC 7932 Brotli decoder (T210, wired to T228).
  `ae-pdf` (47 tests) adds display-list/software rendering, image XObjects/
  inline images, clipping, shadings/patterns, CMaps/Type0/encodings, DCT/
  CCITT. `ae-xslt` (69 tests) adds T226 keys/variables/attribute-sets/
  namespaces/number fixes and WPT fixtures.
- **Rendering/runtime/platform:** `ae-dom` (198 tests) adds T217 atoms/indexes/
  shared attrs/typed `DomDelta`/slots/animation bounds/SMIL/CDATA/PI/tables/
  scroll offsets and T225 canvas path fill/stroke/blends/cross-canvas blit/slot
  revisions (all 33 new upstream DOM tests). `ae-css` (336 tests) and `ae-style`
  (330 tests) add T219 COW custom properties/CSSOM transform serialization/
  cascade and `@scope` caches/UA and presentational hints/marker animation/
  viewport absolutize. `ae-layout` (572), `ae-paint` (165), and `ae-runtime`
  (256) add T214/T229 nested scrollport offsets/scroll APIs and events, T231
  SVG markers/feImage/patterns/textPath/analytic AA/SMIL/vector integration, and
  T239 cloned inline edges/vertical decorations. `ae-html` (46), `ae-xml` (32),
  `ae-webidl` (3), and `ae-workers` (12) add T221 processing-instruction/depth/
  strip-text/charref/exposure/structured-clone deltas. `ae-renderer` (20),
  `ae-kernel` (36), `ae-ipc` (28), and `ae-ipc-schema` (58) add T211 renderer v6
  page routing/ring models/SHM descriptor models, T223 full typed v6 messages/
  domain bridge/codecs, T232 kernel storage channel/IDB batch round trip, and
  T241 `SharedBrowserKernel`/`IsolatedSession.with_browser_kernel`.
  `ae-sandbox` (30 tests) adds per-role profiles/scoped policy.
  `ae-shell-headless` (243 active tests plus 58 skipped declarations) adds
  WebDriver backend/CLI/loopback server, phase trace/tiers/probe/tolerant
  layout, T236 unskips/navigation wrappers, and T240 71 ported upstream tests/
  `SharedSubresourceCache`/stylesheet URL bases. `ae-shell` (144 tests) adds
  T213 WebDriver loopback CLI/window flags/context menu/find bar/icons/
  `CachedViewport`, T233 shared-kernel live tabs/retained viewport scene/hit-
  test/sprite caches/script directives/WebDriver fetch, and T241 shared-kernel
  `InteractiveBrowser` tabs/fixed-sticky scene diff/`HostPage`+AppKit surface
  lifecycle/attach_cycles/assert_host_clean/mid-text IME/WebDriver window
  states/Wayland smoke plan. `ae-embed` (100 tests) adds T224 tick_detailed/
  CSS animations/SPA/history/dynamic scripts/script tiers, and `ae-embed-ffi`
  (17 tests) adds contract-version/host-roundtrip exports.
  `ae-devtools` (20 tests) adds WebDriver Classic/BiDi protocol/transports;
  `ae-testing` (369 tests) adds receipt v2/replay/WPT server/perf_lab/
  js_micro/reftest/IDL cache/startup/Test262 VM/T207 R03+sandbox renderer
  tests.
- **Conformance and fuzz:** T222 ports all 62 upstream fuzz targets to **88
  Blood targets / 262 tests / 82 seed files** across 42 target seed directories
  with registry/coverage checker. T237 Test262 tier0 is **1,328/1,328** in the
  9-suite CI scope. T243 WPT is **677/678** (css-color 321/321, css-display
  225/226 with only `run-in/run-in-replaced-001.xht` failing exactly as Rust
  `80d9660b` on the same host, css-nesting 17/17, css-shadow 114/114). See
  [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md).
- **Smaller 80d deltas:** `ae-a11y` AAM/WPT corpus (179 tests), `ae-extensions`
  manifest/patterns/rules/storage/messaging (27 tests), `ae-audio`/
  `ae-webnn`/`ae-webrtc`/`ae-webgpu`/`ae-compositor` (30/12/15/12/15 tests),
  `ae-gc` moving/remembered/write barriers/deferred compaction (79 tests),
  `ae-regex` linear engine (60), `ae-url` search params (72), `ae-encoding`
  3,889 WPT rows + ISO-8859-8 fix (68), `ae-css`/`ae-style` webref registry and
  honest `CSS.supports`/shapes/parser fixes.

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
│   └── PORT_STATUS.md       # Adaptation and gap notes (52 packages)
├── fuzz/                    # Blood port of upstream fuzz (88 seeded targets, 262 tests)
├── xtask/                   # Blood port of the Rust xtask crate
├── bindings/                # Blood model of the upstream language bindings
├── devtools-ui/             # Blood port of devtools-ui/accessibility-panel.ts
├── cli/                     # Root CLI entry for ae-shell-headless (cli.headless.main)
├── docs/                    # This documentation set
├── CHANGELOG.md
└── LICENSE                  # MIT (copy of the upstream Aux Engine LICENSE)
```

There are 1,447 `.blood` files totalling 1,093,857 lines (source, tests, and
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
| [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md) | T152 baseline plus T161/T237 Test262 and T173/T187/T199/T202/T214/T243 WPT records against 80d9660b with caveats and evidence paths |
| [docs/BUILDING.md](docs/BUILDING.md) | Installing Blood 0.0.26, PATH, package layout, commands |
| [docs/TESTING.md](docs/TESTING.md) | Test commands, scoped runs, fuzz commands, skips, conventions, fixtures, lint status |
| [docs/PORTING.md](docs/PORTING.md) | Workflow for porting Rust modules and tests into Blood, fuzz/corpus guidance |
| [docs/CONVENTIONS.md](docs/CONVENTIONS.md) | Blood 0.0.26 idioms and traps, ownership, services, FFI, namespace mapping |
| [docs/SECURITY.md](docs/SECURITY.md) | Experimental security posture, crypto/TLS/QUIC and sandbox caveats, native FFI notes |
| [docs/RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md) | Release identity (Blood Engine 0.1.0 / Blood 0.0.26) and verification checklist |
| [fuzz/README.md](fuzz/README.md) | Rust fuzz target → Blood entry point mapping, URL invariants, JIT differential harness, fuzz commands |
| [CHANGELOG.md](CHANGELOG.md) | Release history (initial 0.1.0 and 80d parity wave) |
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
  has landed, including the former T211–T215 slices and later work through
  T243, but exact remaining gaps exist per crate. Still-open areas include:
  Test262 beyond the 9-suite CI tier0 scope (the recorded scope is now
  1,328/1,328 tier0; tiers 1–3, the full 54,117-file corpus, and WPT suites
  beyond css-color/display/nesting/shadow remain unmeasured/limited), the
  one same-host upstream WPT failure `css-display/run-in/run-in-replaced-001.xht`
  (Rust `80d9660b` fails it too on this host), **14 unported upstream
  `ae-shell-headless` tests** plus 58 skipped declarations, `ae-page`'s 16
  skipped declarations (15 dependency-gated tests plus the manual golden
  helper), 4 upstream `ae-testing` memory/launch test functions, remaining
  `ae-js-vm` semantic/arena gaps, async NetworkService/fetch streaming in
  shell/runtime/embed, and the per-crate gaps catalogued below and in
  [docs/PARITY.md](docs/PARITY.md).
- **`ae-js-vm` is partial (277 tests).** The arena interpreter implements core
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
  T153 adds arena mark-and-sweep object/string reclamation with free-list reuse;
  T214/T229 add clamped `Element.scrollTop`/`scrollLeft`, scroll methods,
  `scrollIntoView`, queued/coalesced `scroll` events and persisted offsets;
  T237 closes the 9-suite Test262 tier0 scope (1,328/1,328). Remaining gaps
  include same-evaluation mutation-then-layout reads, smooth scroll/scrollend
  and scrollbar painting, `Element.animate`/`listStyleImage` VM fallback,
  FontCheck without glyph shaping, pseudo-element CSSOM only
  `::before`/`::after`, in-process cooperative Workers without OS threads,
  host-driven WebSocket without bundled TCP, custom-element reaction
  timing/IndexedDB race corners, XPath variable/namespace simplifications,
  HTML streaming/date/file input extras, stateful host trait retention,
  stateless `fetch()` pointer, deterministic crypto CSPRNG, deterministic
  English/Western Intl/Temporal, metadata-only JIT/GC hooks, and ShadowRealm
  host `$262` hooks outside `importValue`. See
  [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate) and
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md).
- **`ae-net` (489 tests) has clean-room TLS 1.3, protected QUIC, HTTP/3,
  encrypted DNS and cache/privacy layers, but is unaudited.** T151 default
  issuer verification, T172 NET-12 certificates/CT/CRLite/session store/ECH/
  client certs, T185 NET-08 privacy/cache/cookies/206, T190 DNS SVCB/HTTPS/
  Happy Eyeballs/H2/H3/HTTP1/MIME/CSP/CORS, T194 polled NetworkService/H2
  pool/coalescing/304, T203 two-tier disk cache/LRU/SWR/cookie
  persistence/No-Vary-Search/multipart 206, T215 stale-if-error/bounded SWR
  drain/telemetry/disk digests/partial persistence, and T228 Brotli
  Content-Encoding are implemented. Remaining gaps: crypto/TLS/QUIC unaudited;
  external interop only loopback OpenSSL 3.6.3 TLS 1.3/HTTP/1.1 (no QUIC/
  HTTP3/DNS); default `client_config` structural-only; no non-macOS keychain and
  default login-keychain unverified; revocation snapshot-based with explicit
  fetch/refresh helpers; compact QUIC without full RFC 9002 pacing/frame
  packing; compact dynamic QPACK ack heuristics/static push-promise paths; no
  PAC fetching/evaluation; Basic-only HTTP/HTTPS proxy auth (SOCKS5
  no-auth/userpass only); no MASQUE/CONNECT-UDP/H3-over-proxy; no system
  resolver/DNSSEC/TSIG/EDNS policy; same-transport retry only; no autonomous
  background SWR thread; loopback tests only. `ae-net` carries 15 advice
  findings.
- **`ae-gpu` (54 tests: 53 macOS-runnable + 1 Linux-only) routes portable
  `Device` to native Metal on macOS arm64 and native Vulkan 1.3 on Linux with
  no silent software fallback.** T188 adds live macOS Metal IOSurface shared
  surfaces and `MTLSharedEvent` timeline fences (create/import/CPU roundtrip/
  GPU clear/typed errors); T177 adds swapchain validation deltas; T141 fixes
  SPIR-V interfaces; T235 adds the R20a GPU raster core (retained target, 12
  AOT pipelines, strip/glyph/compute passes, live Metal tests); T238 adds
  unsnapped quad integration for `ae-raster`. Earlier live Linux lavapipe
  compute was verified in T138/T141 on x86_64 Ubuntu 24.04 (`[7, 11, 17, 27]`)
  and aarch64 Docker (42), with `spirv-val` clean; Linux was not re-run after
  T207/T188/T235/T238. No physical GPU was exercised; non-coherent paths, async
  fence waits, and cross-process IOSurface handoff remain untested; persistent
  GPU glyph-atlas buffer caching is absent; graphics/texture/render-pass entries
  on the HAL remain typed milestone errors. C bridge sizes: `metal_bridge.c`
  2,462 lines, `vulkan_bridge.c` 2,302 lines.
- **`ae-shell-headless` (243 active tests, 58 skipped declarations, 301
  declarations).** CLI eval/render/serve, file/network loaders, render
  pipeline, deterministic PNG, WebDriver backend/CLI/loopback server (T204),
  phase trace/script tiers/`--probe-interactions`/tolerant layout (T191),
  100 top-sites gate, seeded HTTPS integration, T236 unskips/navigation
  wrappers, and T240's 71 ported upstream tests with `SharedSubresourceCache`
  and stylesheet URL bases. 58 skips are 57 documented gap declarations plus
  the manual `regenerate_goldens` helper; **14 upstream tests remain unported**
  (1 dynamic-stylesheet network_page case, 6 network_prefetch module-graph
  cases, 7 progressive_loading async-reactor cases). See
  [`crates/ae-shell-headless/PORT_STATUS.md`](crates/ae-shell-headless/PORT_STATUS.md).
- **`ae-page` (107 active tests, 16 skipped declarations, 123 declarations: 15
  dependency-gated tests plus the manual golden helper).** New 80d9660b crate
  covering render/load/paint/layout/frames/settle/progressive/color-glyph v0/
  phase trace; T212/T231/T234/T239 added the full color-glyph provider, SVG
  runtime/image integration, WOFF1/WOFF2 loading through `ae.text` decoders,
  and closed ten dependency skips (decorations, cloned inline edges, select,
  mask-image, light DOM selection, offscreen animation throttling). Remaining
  skips document 12 async/streaming `ae-net`/`ae-runtime` fetch-host/reactor
  gaps and 3 `ae-js-vm`/`ae-runtime` gaps (Path2D, readyState transitions,
  numeric Window named access); additional non-skipped limits are documented in
  [`crates/ae-page/PORT_STATUS.md`](crates/ae-page/PORT_STATUS.md).
- **FFI bridges.** `ae-appkit` (`appkit_bridge.c`, 510 lines; T179/T196 rich
  events/IME/surfaces), `ae-gpu` (`metal_bridge.c`/`vulkan_bridge.c`),
  `ae-sandbox` (`sandbox_bridge.c`, 1,185 lines; opt-in seccomp/Landlock
  live-probed on native aarch64 Docker; x86_64 probe under qemu emulation;
  default Linux path remains `PR_SET_NO_NEW_PRIVS`), `ae-net`
  (`keychain_bridge.c`, 683 lines; isolated-keychain probe only), `ae-text`
  (`coretext_bridge.c`, 365 lines; T209 hidden UI fonts), and `ae-embed-ffi`
  C ABI (`out_len` is `*mut u64`; T224 adds `aux_engine_contract_version`/
  `aux_engine_host_roundtrip` exports, while `ABI_VERSION` stays 1 and the C
  header does not yet declare them). See [docs/SECURITY.md](docs/SECURITY.md).
- **Clean-room data and codecs.** `ae-encoding` (68 tests) fixes ISO-8859-8
  and measures 3,889 WPT rows; `ae-url` (72 tests) adds `parse_query`,
  doubled-`??` handling and WPT URLSearchParams rows; `ae-text` (252 tests)
  covers COLRv1 variation deltas/clip2/PaintGlyph2, EBDT/CBDT bitmaps,
  WOFF1/WOFF2, T228/T234 WOFF decoding helpers, packed shaping and R14 helpers;
  `ae-codec` (109 tests) covers BMP/ICO/CMYK JPEG/gain maps/scaling/unified
  animation/Exif and the **full RFC 7932 Brotli decoder** (T210, wired to
  Content-Encoding br in T228); `ae-pdf` (47 tests) adds display-list/software
  renderer, image XObjects/inline images, clipping, shadings/patterns,
  CMaps/Type0/encodings, DCT/CCITT; `ae-xslt` (69 tests) adds T226 keys/
  variables/attribute-sets/namespaces/number fixes and recursion bounds.
  Known limits remain (some COLRv1/bitmap formats, IFD1 Exif, arithmetic/
  hierarchical JPEG, AVIF/JXL/JBIG2 payloads, PDF encryption/JPX/full CFF-CID/
  remote fetch, AAT/SVG-in-OT fonts, curated dictionaries, deterministic CFF
  random, `shape_text*` default `ppem = 0`, Unicode 17 regex tables) in
  [docs/PARITY.md](docs/PARITY.md#clean-room-code-data-and-codecs).
- **Host/VM integration.** `ae-runtime` (256 tests), `ae-embed` (100 tests),
  `ae-shell` (144 tests), `ae-shell-headless` (243 tests), `ae-testing` (369
  tests), `ae-devtools` (20 tests), `ae-page` (107 tests), and `ae-idl` (6
  tests) expose host DOM/storage/snapshot APIs, host contract v2/v3,
  WebDriver Classic/BiDi, snapshot bridge and layout handler; T211/T223 add
  renderer v6 page routing, SHM/ring models, and full typed v6 IPC messages;
  T232 adds the kernel storage channel adapter; T233/T241 add shared-kernel
  tabs, retained viewport scene/hit-test/sprite caches, `HostPage`/AppKit
  surface lifecycle and mid-text IME. Remaining gaps: same-evaluation
  mutation-then-layout reads, VM animation fallback, FontCheck without glyph
  shaping, limited pseudo-element CSSOM, child Window realms/cross-origin
  isolation, XHTML streaming, transport-agnostic embedding, full shell
  animation/timeline events, 5 JS persistence tests in `ae-embed`, 4 upstream
  `ae-testing` memory/launch tests, and native WindowServer/Linux Wayland live
  smoke. WPT DOM fixtures still report 20 PASS / 3 deliberate FAIL / 0
  UNSUPPORTED.
- **Fuzz package.** 262 tests and 88 seeded targets (all 62 upstream
  libFuzzer targets plus 26 Blood-only targets: `jit_diff` and 25 extended
  parser/codec/network targets) with 82 upstream seed files across 42 target
  seed directories; `blood test fuzz --fuzz 8` runs the 88 seeded targets for 8
  cases each and skips 174 non-seeded tests. It is a parity tool, not a
  libFuzzer replacement. See [`fuzz/README.md`](fuzz/README.md).
- **Lint debt.** `blood lint --json` reports **0 errors** and **2,056 findings**
  (183 warnings, 1,873 advice; exit 1) on current main at this snapshot.
  Dominant rules: `needless_clone` 1,602, `unwired_export` 131,
  `shadowed_param` 76, `unmarked_copy` 76, `bool_param_flag` 37,
  `redundant_self_copy` 23, `manual_for_else` 22, `clone_in_loop` 22,
  `unused_needs` 18, `large_copy_struct` 17, `swappable_str_params` 8,
  `clone_then_clear` 6, `unused_fails` 5, `while_push_grow` 4,
  `silent_catch` 4, `empty_catch_swallow` 2, `redundant_overflow_wrap` 2,
  `needless_get_cloned` 1. Per package: `ae-shell` 332, `ae-testing` 261,
  `ae-page` 211, `ae-storage` 181, `fuzz` 146, `ae-js-vm` 142, `ae-layout`
  134, `ae-style` 114, `ae-paint` 95, `ae-ipc-schema` 85, `ae-text` 82,
  `ae-embed` 76, `ae-css` 62, `ae-kernel` 33, `ae-shell-headless` 30,
  `ae-specgen` 19, `ae-net` 15, `ae-codegen` 12, `ae-runtime` 7, `ae-jit` 5,
  `ae-appkit` 3, `ae-extensions` 2, `ae-js-bytecode` 2, `ae-sandbox` 2, and
  single findings in `ae-dom`, `ae-js-syntax`, `ae-raster`, `ae-renderer`,
  `ae-wasm`. See [docs/TESTING.md](docs/TESTING.md#lint-status).

## License

Blood Engine is licensed under the [MIT License](LICENSE), copied from the
upstream Aux Engine [`LICENSE`](https://github.com/robzilla1738/aux-engine/blob/main/LICENSE). Bundled data tables and fixtures retain
their upstream terms; see [`THIRD_PARTY.md`](THIRD_PARTY.md), including the
Unicode license and the html5lib/WPT notices.

The upstream Aux Engine Rust reference implementation is also MIT licensed; its
security policy is in [`SECURITY.md`](https://github.com/robzilla1738/aux-engine/blob/main/SECURITY.md).
