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
that point. The 80d9660b parity wave merged on current main covers T149–T210
and ports a substantial subset of those changes, but is **not full 80d9660b
parity**: substantial gaps remain (see below), and active workers T211–T215
are still pending and not included in this snapshot.

> **Experimental, pre-alpha.** Blood Engine is a source-level port intended for
> development and conformance work. It is not production software. Read
> [docs/SECURITY.md](docs/SECURITY.md) before running untrusted input.

## At a glance

- **Crates:** **56 crate packages** under `crates/<crate-name>/` (all 54
  pre-80d crates plus the 80d9660b additions `ae-idl` and `ae-page`);
  **55 are complete** and **`ae-js-vm` is partial** (arena interpreter with
  extensive 80d/JIT/DOM/web-platform slices; remaining gaps are documented in
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md)).
- **Ancillary packages:** `xtask` (22 tests), `bindings` (19 tests),
  `devtools-ui` (7 tests), `fuzz` (131 tests; 36 seeded targets, 29 of them
  extended Blood-only targets), and `cli` (0 tests; thin root CLI wrapper for
  `ae-shell-headless`).
- **Toolchain and version:** Blood **0.0.26**, pinned in
  [`workspace.blood`](workspace.blood); workspace members are `crates/*`,
  `devtools-ui`, `xtask`, `bindings`, `fuzz`, and `cli`. All packages are
  version `0.1.0`.
- **Verification snapshot (2026-12-30, macOS arm64, current main through
  T149–T210; T211–T215 pending):**
  - `blood check` — clean (`ok: check`)
  - `blood test` — **5691 picked / 5685 passed**, 6 failed (transient),
    0 refused, **47 skipped** (`picked=5691 executed=5691 passed=5685 failed=6
    skipped=47 refused=0`; skips are documented platform/upstream `@skip`
    declarations). All 6 failures in the full run were 30 s timeouts/network
    assertions while other workers were compiling and testing concurrently;
    every one passed on individual rerun, and a second full run repeated 6
    transient failures under the same contention with every affected test
    passing individually. No persistent failure was observed. See
    [docs/TESTING.md](docs/TESTING.md#recorded-verification-snapshot-2026-12-30-current-main-through-t210).
  - `blood test fuzz --fuzz 8` — 36 seeded fuzz targets pass (8 cases each);
    95 non-seeded tests skip in fuzz mode (`picked=36 executed=36 passed=36
    failed=0 skipped=95 refused=0`)
  - `blood lint --json` — 0 errors, **1,647 findings** (129 warnings,
    1,518 advice; exit 1; mechanical `needless_clone`/`unmarked_copy`/
    `shadowed_param` and intentional `unwired_export` debt; see
    [docs/TESTING.md](docs/TESTING.md#lint-status))
  - `blood run xtask -- status` — 0 violations
  - Link/anchor checker — 0 broken relative links or anchors across
    `README.md`, `CHANGELOG.md`, `docs/*.md`, and `fuzz/README.md`
  - Linux evidence: the last full live x86_64 Ubuntu 24.04 `blood test` run
    was at a pre-wave commit **4,542 passed / 0 failed / 37 macOS-only skips /
    0 refused**; T141 lavapipe Vulkan compute and T138 aarch64
    seccomp/Landlock probes also passed. No full Linux run was repeated after
    the T149–T210 wave (T188 added live macOS Metal shared-surface tests and
    did not re-run Linux). See [docs/STATUS.md](docs/STATUS.md).

Exact counts for a local run may differ with caching; see
[docs/STATUS.md](docs/STATUS.md) for how the snapshot was taken.

## What the 80d9660b parity wave added

This wave is a substantial subset, not full parity. Highlights merged on
current main:

- **New crates:** `ae-idl` (interface compiler/parser/validator/Rust/fuzz/Vest
  codegens/CLI, 6 tests, byte-for-byte differential parity) and `ae-page`
  (render/load/paint/layout/frames/settle/progressive/color-glyph v0, 82 tests
  with 30 documented dependency skips). `ae-storage-kv` gained a durable paged
  B+tree v2/WAL/blob engine; `ae-storage` gained the IndexedDB server/proto/
  wire/service bridge (90 tests).
- **JS runtime:** `ae-js-vm` (264 tests) adds XHR, Canvas2D/OffscreenCanvas/
  PNG/DOMMatrix/Performance/MessageChannel/requestIdleCallback/FontFace,
  XPath/XSLTProcessor, HTML extras, IndexedDB JS bindings, rejection events,
  module Workers/`importScripts`/`WorkerLocation`, mark-and-sweep object/string
  reclamation (T153), and stack/Array map Test262 fixes (T161).
- **Networking:** `ae-net` (479 tests) adds NET-12 typed cert errors/CT/CRLite/
  session store/exceptions/ECH/client certs, NET-08 Clear-Site-Data/persistent
  HSTS/cache/cookies/No-Vary-Search/206, SVCB/HTTPS/Happy Eyeballs v3/DNS
  cache, H2/H3/HTTP1/64K/MIME/CSP/CORS fixes, polled `NetworkService`/H2 pool/
  SAN + resolver coalescing/304 revalidation, and the two-tier disk cache/
  memory LRU/SWR/cookie persistence/multipart 206 work.
- **Graphics/text/codecs/PDF:** `ae-gpu` (44 tests) adds live macOS Metal
  IOSurface shared surfaces and `MTLSharedEvent` timeline fences (T188);
  `ae-text` (247 tests) adds COLRv1 variation deltas/clip2/PaintGlyph2, EBDT/
  CBDT bitmaps, WOFF1/2, packed shaping and R14 helpers; `ae-codec` (108
  tests) adds BMP/ICO/CMYK JPEG/gain maps/scaling/unified animation and a full
  RFC 7932 Brotli decoder with static dictionary/transforms (T210);
  `ae-pdf` (47 tests) adds display-list/software rendering, image XObjects/
  inline images, clipping, shadings/patterns, CMaps/Type0/encodings, DCT/
  CCITT; `ae-shader` fixes SPIR-V; `ae-xslt` adds recursion bounds.
- **Rendering/runtime/platform:** `ae-page`, `ae-runtime` (248 tests) and
  `ae-layout`/`ae-paint`/`ae-raster`/`ae-css`/`ae-style` add R13–R17 slices
  (font/text wiring, `ch` units, shapes, blend modes/masks/backdrop/filter
  lists/clip-path/border-image, 3D transforms/projected paint, SVG geometry/
  filter graphs/software SVG renderer), depth safety/tolerant layout, and WPT
  fixes. `ae-kernel`/`ae-renderer`/`ae-ipc` add v6 hardening and T207 frame
  model/`DecoderService`; `ae-sandbox` adds per-role profiles/scoped policy;
  `ae-shell-headless` (212 tests) adds WebDriver backend/CLI/loopback server,
  phase trace/tiers/probe/tolerant layout; `ae-shell` (116 tests) adds
  WebDriver backend, broker HTTP/MIME/ScriptCache, PresentBuffer live patches,
  perf-lab runner, retained scene cache; `ae-devtools` (20 tests) adds
  WebDriver Classic/BiDi protocol/transports; `ae-embed` (87 tests) adds host
  contract v2/v3, navigation coordinator, storage adapters/database thread/
  broker; `ae-testing` (368 tests) adds receipt v2/replay/WPT server/perf_lab/
  js_micro/reftest/IDL cache/startup/Test262 VM/T207 R03+sandbox renderer
  tests.
- **Smaller 80d deltas:** `ae-a11y` AAM/WPT corpus (179 tests), `ae-extensions`
  manifest/patterns/rules/storage/messaging (27 tests), `ae-audio`/
  `ae-webnn`/`ae-webrtc`/`ae-webgpu`/`ae-compositor` (30/12/15/12/15 tests,
  OfflineAudioContext/rank-8 broadcast/WebRTC/WebGPU deltas), `ae-gc` moving/
  remembered/write barriers/deferred compaction (79 tests), `ae-regex` linear
  engine, `ae-url` search params, `ae-encoding` 3,889 WPT rows + ISO-8859-8
  fix, `ae-css`/`ae-style` 854-property webref registry and honest
  `CSS.supports`/shapes/parser fixes, fuzz round 4 (36 seeded/131 tests).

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
│   └── PORT_STATUS.md       # Adaptation and gap notes (48 packages)
├── fuzz/                    # Blood port of upstream fuzz (36 seeded targets, 131 tests)
├── xtask/                   # Blood port of the Rust xtask crate
├── bindings/                # Blood model of the upstream language bindings
├── devtools-ui/             # Blood port of devtools-ui/accessibility-panel.ts
├── cli/                     # Root CLI entry for ae-shell-headless (cli.headless.main)
├── docs/                    # This documentation set
├── CHANGELOG.md
└── LICENSE                  # MIT (copy of the upstream Aux Engine LICENSE)
```

There are 1,280 `.blood` files totalling 1,022,881 lines (source, tests, and
generated data tables), plus vendored fixture slices under package
`testdata/` directories. The `.gitignore` excludes `/target`, `/.blood`, `*.swp`,
and `.DS_Store`.

## Documentation

| Document | Contents |
| --- | --- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Engine pipeline, crate layers, Blood adaptations (arena VM/DOM snapshot bridge, native Metal/Vulkan/FFI bridges, clean-room codecs), fuzz package |
| [docs/CRATE_MAP.md](docs/CRATE_MAP.md) | All 56 crates and five ancillary packages (`xtask`, `bindings`, `devtools-ui`, `fuzz`, `cli`): Rust crate → Blood package/namespace → status and notes (61 entries) |
| [docs/STATUS.md](docs/STATUS.md) | Current verification snapshot, complete vs. partial coverage, how status is tracked |
| [docs/PARITY.md](docs/PARITY.md) | Detailed parity and gap report per area, including `ae-js-vm` gaps, TLS/QUIC/HTTP-3 limits, native Metal/Vulkan/sandbox/Keychain/CoreText status, clean-room implementations |
| [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md) | T152 baseline plus T161 Test262 and T173/T187/T199/T202/T214 WPT records against 80d9660b with caveats and evidence paths |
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

- **80d9660b parity is in progress, not complete.** Active workers T211–T215
  (T211 SHM/ring/decoder/renderer, T212 css-display flex/NBSP fonts, T213 shell
  WebDriver/window, T214 reftest comparison/mismatch, T215 network cache/
  service) are pending and their changes are not in this tree. Still-unported
  80d areas include: Test262/WPT semantic gaps (127 tier0 Test262 failures in
  the 9-suite CI scope; tiers 1–3 emit 0 cases; 8 css-display WPT failures
  pending T212: 6 flex/NBSP + 2 upstream run-in test bugs), **92 new upstream
  `ae-shell-headless` tests** (cssom_view 6, navigation_reliability 8,
  network_page 3, network_prefetch 6, progressive_loading 7, svg_effects 46,
  svg_scopes 2, svg_smil 14), `ae-page`'s 30 skipped declarations (29 dependency gaps + manual golden helper), 5
  `ae-testing` upstream test functions, `ae-codegen` assembler/CFG surfaces,
  full SVG-in-image/SMIL/3D inline contexts, async NetworkService/fetch
  streaming in shell/runtime/embed, and complete WPT/Test262 corpora.
- **`ae-js-vm` is partial (264 tests).** The arena interpreter implements core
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
  T153 adds arena mark-and-sweep object/string reclamation with free-list reuse.
  Remaining gaps include same-evaluation mutation-then-layout reads,
  `Element.animate`/`listStyleImage` VM fallback, FontCheck without glyph
  shaping, pseudo-element CSSOM only `::before`/`::after`, in-process
  cooperative Workers without OS threads, host-driven WebSocket without
  bundled TCP, custom-element reaction timing/IndexedDB race corners, XPath
  variable/namespace simplifications, HTML streaming/date/file input extras,
  stateful host trait retention, stateless `fetch()` pointer, deterministic
  crypto CSPRNG, deterministic English/Western Intl/Temporal, metadata-only
  JIT/GC hooks, and ShadowRealm host `$262` hooks outside `importValue`. See
  [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate) and
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md).
- **`ae-net` (479 tests) has clean-room TLS 1.3, protected QUIC, HTTP/3,
  encrypted DNS and cache/privacy layers, but is unaudited.** T151 default
  issuer verification, T172 NET-12 certificates/CT/CRLite/session store/ECH/
  client certs, T185 NET-08 privacy/cache/cookies/206, T190 DNS SVCB/HTTPS/
  Happy Eyeballs/H2/H3/HTTP1/MIME/CSP/CORS, T194 polled NetworkService/H2
  pool/coalescing/304, and T203 two-tier disk cache/LRU/SWR/cookie
  persistence/No-Vary-Search/multipart 206 are implemented. Remaining gaps:
  crypto/TLS/QUIC unaudited; external interop only loopback OpenSSL 3.6.3 TLS
  1.3/HTTP/1.1 (no QUIC/HTTP3/DNS); default `client_config` structural-only;
  no non-macOS keychain and default login-keychain unverified; revocation
  snapshot-based with explicit fetch/refresh helpers; compact QUIC without full
  RFC 9002 pacing/frame packing; compact dynamic QPACK ack heuristics/static
  push-promise paths; no PAC fetching/evaluation; Basic-only HTTP/HTTPS proxy
  auth (SOCKS5 no-auth/userpass only); no MASQUE/CONNECT-UDP/H3-over-proxy; no
  system resolver/DNSSEC/TSIG/EDNS policy; same-transport retry only; loopback
  tests only. `ae-net` carries 12 pre-existing advice findings (plus new debt
  overall). Active T215 network work pending.
- **`ae-gpu` (44 tests: 43 macOS-runnable + 1 Linux-only) routes portable
  `Device` to native Metal on macOS arm64 and native Vulkan 1.3 on Linux with
  no silent software fallback.** T188 adds live macOS Metal IOSurface shared
  surfaces and `MTLSharedEvent` timeline fences (create/import/CPU roundtrip/
  GPU clear/typed errors); T177 adds swapchain validation deltas; T141 fixes
  SPIR-V interfaces. Earlier live Linux lavapipe compute was verified in T138/
  T141 on x86_64 Ubuntu 24.04 (`[7, 11, 17, 27]`) and aarch64 Docker (42), with
  `spirv-val` clean; Linux was not re-run after T207/T188. No physical GPU was
  exercised; non-coherent paths, async fence waits, and cross-process IOSurface
  handoff remain untested; graphics/texture/render-pass entries remain typed
  milestone errors. C bridge sizes: `metal_bridge.c` 2,462 lines,
  `vulkan_bridge.c` 2,302 lines.
- **`ae-shell-headless` (212 tests, 10 skipped declarations).** CLI
  eval/render/serve, file/network loaders, render pipeline, deterministic PNG,
  WebDriver backend/CLI/loopback server (T204), phase trace/script
  tiers/`--probe-interactions`/tolerant layout (T191), 100 top-sites gate, and
  seeded HTTPS integration. 10 skips are documented 80d9660b dependency gaps
  plus the manual `regenerate_goldens` helper; 92 new upstream shell-headless
  tests remain unported (listed above). See
  [`crates/ae-shell-headless/PORT_STATUS.md`](crates/ae-shell-headless/PORT_STATUS.md).
- **`ae-page` (82 tests, 30 skipped declarations: 29 dependency gaps plus the manual golden helper).** New 80d9660b crate
  covering render/load/paint/layout/frames/settle/progressive/color-glyph v0/
  phase trace; skipped tests document missing simulator/runtime/network
  surfaces (including WOFF2 until page wiring uses the T210 Brotli decoder).
  Active T212 fixes the builtin NBSP font for css-display flex.
- **FFI bridges.** `ae-appkit` (`appkit_bridge.c`, 510 lines; T179/T196 rich
  events/IME/surfaces), `ae-gpu` (`metal_bridge.c`/`vulkan_bridge.c`),
  `ae-sandbox` (`sandbox_bridge.c`, 1,185 lines; opt-in seccomp/Landlock
  live-probed on native aarch64 Docker; x86_64 probe under qemu emulation;
  default Linux path remains `PR_SET_NO_NEW_PRIVS`), `ae-net`
  (`keychain_bridge.c`, 683 lines; isolated-keychain probe only), `ae-text`
  (`coretext_bridge.c`, 365 lines; T209 hidden UI fonts), and `ae-embed-ffi`
  C ABI (`out_len` is `*mut u64`). See [docs/SECURITY.md](docs/SECURITY.md).
- **Clean-room data and codecs.** `ae-encoding` (68 tests) fixes ISO-8859-8
  and measures 3,889 WPT rows; `ae-url` (72 tests) adds `parse_query`,
  doubled-`??` handling and WPT URLSearchParams rows; `ae-text` (247 tests)
  covers COLRv1 variation deltas/clip2/PaintGlyph2, EBDT/CBDT bitmaps,
  WOFF1/WOFF2, packed shaping and R14 helpers; `ae-codec` (108 tests) covers
  BMP/ICO/CMYK JPEG/gain maps/scaling/unified animation/Exif and the **full RFC
  7932 Brotli decoder** (T210); `ae-pdf` (47 tests) adds display-list/software
  renderer, image XObjects/inline images, clipping, shadings/patterns,
  CMaps/Type0/encodings, DCT/CCITT; `ae-xslt` bounds parser/evaluator recursion.
  Known limits remain (some COLRv1/bitmap formats, IFD1 Exif, arithmetic/
  hierarchical JPEG, AVIF/JXL/JBIG2 payloads, PDF encryption/JPX/full CFF-CID/
  remote fetch, AAT/SVG-in-OT fonts, curated dictionaries, deterministic CFF
  random, `shape_text*` default `ppem = 0`, Unicode 17 regex tables) in
  [docs/PARITY.md](docs/PARITY.md#clean-room-code-data-and-codecs).
- **Host/VM integration.** `ae-runtime` (248 tests), `ae-embed` (87 tests),
  `ae-shell` (116 tests), `ae-shell-headless` (212 tests), `ae-testing` (368
  tests), `ae-devtools` (20 tests), `ae-page` (82 tests), and `ae-idl` (6
  tests) expose host DOM/storage/snapshot APIs, host contract v2/v3,
  WebDriver Classic/BiDi, snapshot bridge and layout handler. Remaining gaps:
  same-evaluation mutation-then-layout reads, VM animation fallback,
  FontCheck without glyph shaping, limited pseudo-element CSSOM, child Window
  realms/cross-origin isolation, XHTML streaming, transport-agnostic embedding,
  and full shell animation/timeline events. WPT DOM fixtures still report 20
  PASS / 3 deliberate FAIL / 0 UNSUPPORTED.
- **Fuzz package.** 131 tests and 36 seeded targets (7 original Rust-mirrored
  plus 29 extended parser/codec/network targets through T180 round 4);
  `blood test fuzz --fuzz 8` runs the 36 seeded targets for 8 cases each and
  skips 95 non-seeded tests. It is a parity tool, not a libFuzzer replacement.
- **Lint debt.** `blood lint --json` reports **0 errors** and **1,647 findings**
  (129 warnings, 1,518 advice; exit 1) on current main at this snapshot.
  Dominant rules: `needless_clone` 1,271, `unwired_export` 76 (public
  test/fuzz/harness exports), `unmarked_copy` 70, `shadowed_param` 63,
  `bool_param_flag` 37, `clone_in_loop` 27, `manual_for_else` 20,
  `redundant_self_copy` 19, `unused_needs` 17, `large_copy_struct` 16,
  `swappable_str_params` 8, `clone_then_clear` 6, `while_push_grow` 5,
  `unused_fails` 5, `silent_catch` 4, `empty_catch_swallow` 2,
  `needless_get_cloned` 1. Per package: `ae-testing` 261, `ae-shell` 253,
  `ae-page` 169, `ae-storage` 152, `ae-js-vm` 127, `ae-layout` 108, `fuzz`
  91, `ae-ipc-schema` 85, `ae-paint` 83, `ae-text` 82, `ae-embed` 75,
  `ae-css` 62, `ae-style` 31, `ae-specgen` 19, `ae-shell-headless` 18,
  `ae-net` 15, and smaller counts in `ae-appkit`/`ae-js-bytecode`/
  `ae-extensions`/`ae-sandbox`/`ae-dom`/`ae-js-syntax`/`ae-raster`/
  `ae-renderer`/`ae-runtime`. See
  [docs/TESTING.md](docs/TESTING.md#lint-status).

## License

Blood Engine is licensed under the [MIT License](LICENSE), copied from the
upstream Aux Engine [`LICENSE`](https://github.com/robzilla1738/aux-engine/blob/main/LICENSE). Bundled data tables and fixtures retain
their upstream terms; see [`THIRD_PARTY.md`](THIRD_PARTY.md), including the
Unicode license and the html5lib/WPT notices.

The upstream Aux Engine Rust reference implementation is also MIT licensed; its
security policy is in [`SECURITY.md`](https://github.com/robzilla1738/aux-engine/blob/main/SECURITY.md).
