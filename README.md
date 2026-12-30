# Blood Engine

Blood Engine is the [Blood](https://blood-lang.org) edition of **Aux Engine**:
a parallel, from-scratch port of the 54-crate Aux Engine workspace into Blood
**0.0.26**. `blood-engine/` is the standalone workspace root for **Blood Engine
0.1.0** (all Blood packages carry version `0.1.0`), pinned by
[`workspace.blood`](workspace.blood) to Blood `0.0.26`. The Rust workspace at
the repository root remains the reference implementation and is not modified by
this tree.

> **Experimental, pre-alpha.** Blood Engine is a source-level port intended for
> development and conformance work. It is not production software. Read
> [docs/SECURITY.md](docs/SECURITY.md) before running untrusted input.

## At a glance

- **Crates:** 54 of 54 Rust workspace crates have Blood packages under
  `crates/<crate-name>/`; **53 are complete** and **`ae-js-vm` is partial**
  (arena interpreter with the T87 arena DOM platform and T96 gap closure;
  remaining gaps are documented in
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md)).
- **Ancillary packages:** `xtask` (22 tests), `bindings` (19 tests),
  `devtools-ui` (7 tests), and `fuzz` (76 tests; 20 seeded targets, 13 of them
  extended Blood-only targets).
- **Toolchain and version:** Blood **0.0.26**, pinned in
  [`workspace.blood`](workspace.blood); workspace members are `crates/*`,
  `devtools-ui`, `xtask`, `bindings`, and `fuzz`. All packages are version
  `0.1.0`.
- **Verification snapshot (2026-12-29, macOS arm64):**
  - `blood check` — clean (`ok: check`)
  - `blood test` — **4,361 picked / 4,361 passed**,
    0 failed, 0 refused, 3 intentional skips
    (`picked=4361 executed=4361 passed=4361 failed=0 skipped=3 refused=0`)
  - `blood test fuzz --fuzz 8` — 20 seeded fuzz targets pass (8 cases each);
    56 non-seeded tests skip in fuzz mode (`picked=20 executed=20 passed=20
    failed=0 skipped=56 refused=0`)
  - `blood lint --json` — 0 errors, 978 warnings,
    947 advice findings (1,925 total; exit 1; deferred style/perf/API-shape
    debt; see [docs/TESTING.md](docs/TESTING.md#lint-status))

Exact counts for a local run may differ with caching; see
[docs/STATUS.md](docs/STATUS.md) for how the snapshot was taken.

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
[docs/BUILDING.md](docs/BUILDING.md) for installing the toolchain,
[docs/TESTING.md](docs/TESTING.md) for scoped commands, and
[`fuzz/README.md`](fuzz/README.md) for the fuzz target mapping.

## Relationship to the Rust reference

- The Rust tree (`../crates/`, `../xtask/`, `../bindings/`, `../devtools-ui/`,
  `../fuzz/`) is the behavioural reference. It is unchanged by Blood Engine.
  The repository-root [`README.md`](../README.md) links to this Blood Engine
  edition and keeps the Rust reference instructions separate.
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
├── crates/<ae-*>/           # 54 Blood packages mirroring ../crates/
│   ├── package.blood        # Package name, version, deps, optional ffi block
│   ├── *.blood              # Source and tests mirroring the Rust module tree
│   ├── testdata/            # Vendored fixture slices where needed
│   └── PORT_STATUS.md       # Adaptation and gap notes where non-trivial
├── fuzz/                    # Blood port of ../fuzz (20 seeded targets, 76 tests)
├── xtask/                   # Blood port of the Rust xtask crate
├── bindings/                # Blood model of the root language bindings
├── devtools-ui/             # Blood port of devtools-ui/accessibility-panel.ts
├── docs/                    # This documentation set
├── CHANGELOG.md
└── LICENSE                  # MIT (copy of the repository-root LICENSE)
```

There are 967 `.blood` files totalling 735,655 lines (source, tests, and
generated data tables), plus vendored fixture slices under package
`testdata/` directories. The `.gitignore` excludes `/target`, `/.blood`, `*.swp`,
and `.DS_Store`.

## Documentation

| Document | Contents |
| --- | --- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Engine pipeline, crate layers, Blood adaptations (arena VM and DOM snapshot bridge, software/native Metal and opt-in Vulkan GPU HAL, FFI bridges, clean-room codecs), fuzz package |
| [docs/CRATE_MAP.md](docs/CRATE_MAP.md) | All 54 crates and ancillary packages (`xtask`, `bindings`, `devtools-ui`, `fuzz`): Rust crate → Blood package/namespace → status and notes |
| [docs/STATUS.md](docs/STATUS.md) | Current verification snapshot, complete vs. partial coverage, how status is tracked |
| [docs/PARITY.md](docs/PARITY.md) | Detailed parity and gap report per area, including `ae-js-vm` gaps, TLS/QUIC/HTTP-3 limits, native Metal/Vulkan/sandbox/Keychain/CoreText status, and clean-room implementations |
| [docs/BUILDING.md](docs/BUILDING.md) | Installing Blood 0.0.26, PATH, package layout, commands |
| [docs/TESTING.md](docs/TESTING.md) | Test commands, scoped runs, fuzz commands, skips, conventions, fixtures, lint status |
| [docs/PORTING.md](docs/PORTING.md) | Workflow for porting Rust modules and tests into Blood, fuzz/corpus guidance |
| [docs/CONVENTIONS.md](docs/CONVENTIONS.md) | Blood 0.0.26 idioms and traps, ownership, services, FFI, namespace mapping |
| [docs/SECURITY.md](docs/SECURITY.md) | Experimental security posture, crypto/TLS/QUIC and sandbox caveats, native FFI notes |
| [docs/RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md) | Release identity (Blood Engine 0.1.0 / Blood 0.0.26) and verification checklist |
| [fuzz/README.md](fuzz/README.md) | Rust fuzz target → Blood entry point mapping, URL invariants, JIT differential harness, fuzz commands |
| [CHANGELOG.md](CHANGELOG.md) | Release history (initial 0.1.0) |
| [`../SPEC.md`](../SPEC.md), [`../README.md`](../README.md), [`../docs/STATUS.md`](../docs/STATUS.md) | Rust reference specification, overview, and status |
| [`../SECURITY.md`](../SECURITY.md) | Rust reference security policy |

## Status summary and documented gaps

53 crates and all four ancillary packages are classed **complete**: their
public APIs, module coverage, and ported test suites exist and pass. "Complete"
describes port scope relative to the Rust reference crate, not conformance of
the overall engine against browsers. The port keeps the reference's own
documented limits. Key differences and gaps are:

- **`ae-js-vm` is partial (190 tests).** The arena interpreter implements core
  values, symbols, collections, typed arrays/`ArrayBuffer`/`DataView`/`Atomics`,
  classes/private fields/`super`, RegExp extensions and prototype symbol
  methods, `TextEncoder`/`TextDecoder`, `structuredClone`,
  `URL`/`URLSearchParams`, `AbortController`/`AbortSignal`, in-memory Web
  Storage, console capture, timers/rAF, generators and async functions/async
  generators (with async-iterator `return()` awaiting and async-generator
  `yield*` awaiting), Promise species and subclass construction,
  `Proxy`/`Reflect` with proxy-of-proxy forwarding and revoked-proxy paths,
  module graph linking/live bindings/TLA/dynamic `import()`/import
  attributes/JSON-text-bytes modules, module data maps, `import.meta.resolve`,
  deferred and `<module source>` namespaces, the WebAssembly JS API (including
  externref globals/values through a per-realm intern table), broad
  `crypto.subtle` (digest/HMAC, AES-GCM/CBC/CTR/KW, HKDF/PBKDF2, ECDSA/ECDH,
  RSA-OAEP/PSS/PKCS1-v1_5, Ed25519, X25519, key import/export, wrap/unwrap,
  JWK metadata validation and secret/public/private JWK export metadata),
  Intl constructors and Temporal basics with named-zone DST rules and
  DurationFormat/RelativeTimeFormat `formatToParts`/Segmenter rules, the T87
  arena DOM platform (`Document`/`Node`/`Element`/`Text`/`Comment`/`Attr`/
  `Doctype`/`ShadowRoot`, selectors, `innerHTML`/`outerHTML`,
  `DOMParser`/`XMLSerializer`, `classList`, capture/bubble + trusted events,
  MutationObserver microtasks, forms/validation/reset, CSSOM inline styles and
  stylesheets, Range/Selection, canvas 2D, FileReader shell, customElements
  registry and lifecycle, shadow roots, `NodeFilter`/`TreeWalker`/
  `NodeIterator`, `DOMRect`/`DOMRectReadOnly`, `Element.animate` style
  sampling, named window props, and window extras), `Array[Symbol.species]` and
  array copy-with methods, `WeakRef`/`FinalizationRegistry` with explicit
  weak-sweep collection, `Blob`/`File`, pure-arena streams with byte/BYOB
  readers and writable backpressure, `Headers`/`Request`/`Response`/`fetch`
  objects, and `ShadowRealm`. Remaining gaps include layout-backed synchronous
  reads inside script (`getBoundingClientRect` returns a zero rect,
  `getClientRects`/`offset*`/`client*` are empty/zero, `getComputedStyle`
  covers inline/UA only, `elementFromPoint` returns `null`, `document.fonts`
  settles immediately), shell animation cascade and
  transition/animation events into JS, customized built-in elements
  (`extends`), trait-object host delivery (stateful `DomHost`/`ConsoleHost`/
  `WebStorageHost` are not retained; snapshot sync is used instead), some
  exotic byte-stream/tee/pipe edge cases, WebAssembly imported JS callbacks
  rejected and per-call instance replay (no persistent unexported state, tags
  not bridged), deterministic per-realm CSPRNG, deterministic English/Western
  Intl/Temporal subset with simplified named-zone DST gap/overlap
  disambiguation and legacy bound-accessor leniency, explicit weak sweeps that
  do not reclaim arena cells, metadata-only JIT/GC hooks, source-phase imports
  beyond `<module source>`, and a `ShadowRealm` that shares caller intrinsics.
  The `ae-testing` test262 module data API wiring is in progress under T97.
  See [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate) and
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md) for the
  full list.
- **`ae-net` (317 tests) has clean-room TLS 1.3, protected QUIC, and HTTP/3,
  but is unaudited.** Standard RFC 8446 wire messages and handshake state
  machine, record protection with AES-128/256-GCM and ChaCha20-Poly1305,
  X.509 PEM/DER parsing and validation with roots, name constraints, EKU,
  CRL/OCSP material and revocation hooks, OCSP responder verification,
  IDNA/punycode host matching, exact civil-time validity bounds, RSA-PSS
  parameter inference/SPKI restrictions, P-521, client authentication
  (Ed25519, RSA-PSS, seeded deterministic ECDSA P-256/P-384/P-521), live PSK
  resumption/session-ticket storage, and TCP/HTTP 0-RTT early-data retry
  fallback are implemented in clean-room Blood. QUIC has protected
  packet/state/retry/stateless-reset/UDP layers, 0-RTT packets with rejection
  fallback, automatic transport-parameter exchange through TLS extension 0x0039
  with negotiated limits, close/draining and idle-timeout states, ECN,
  PATH_CHALLENGE migration with per-path anti-amplification, NEW_TOKEN,
  active-limit CID rotation, key-phase updates, NewReno congestion plus
  advisory pacing, and a frame-metadata retransmission ledger. `h3_protected`/
  `h3_client` implement HTTP/3 over protected QUIC with control streams,
  cancellation, server push, dynamic QPACK sessions with blocked-stream/
  capacity backpressure, RFC 7838 Alt-Svc auto-upgrade and HTTP/1.1 fallback,
  dynamic QPACK push consumption, push-to-cache wiring, and
  `HttpClient.with_http3(true)` (loopback requests, POST, GOAWAY drain,
  reconnect). Encrypted DNS transports include DoH (POST/GET, gzip/deflate,
  opt-in HTTP/2), DoT connection reuse, DoQ address failover, EDNS(0) helpers,
  and an opt-in retry policy. TLS/X.509 adds OCSP/CRL loopback fetch helpers
  with explicit `ServerConfig` refresh wiring and an opt-in macOS
  `KeychainFfi` bridge (`keychain_bridge.c`, isolated-keychain live-verified
  only). Remaining gaps: crypto/TLS/QUIC are unaudited and not interop-tested
  against external stacks; default `client_config` is structural-only; no
  native keychain outside macOS and the default login-keychain path is
  unverified; revocation remains snapshot-based with explicit fetch/refresh
  helpers (no in-handshake fetch or background scheduler); seeded P-521 ECDSA
  signing is deterministic but the deterministic signers are unaudited; HTTP/2
  0-RTT is not attempted; QUIC is a compact state machine without full RFC
  9002 frame packing or an enforced pacing scheduler; HTTP/3 dynamic QPACK
  encoder acknowledgment heuristics remain compact and pushed `:path`
  extraction decodes static-QPACK promises only; no DNS system-resolver
  integration, DNSSEC/TSIG, HTTP/3 DoH, or proxy; DoH/DoT default paths open a
  new connection per query; only loopback tests exist. `ae-net` carries 12
  advice-only lint findings.
- **`ae-gpu` (34 tests) routes portable `Device` through native Metal on macOS
  arm64 and exposes an opt-in native Vulkan bridge.** The portable `Device` and
  safe HAL execute on the real Metal driver via the 1,724-line `metal_bridge.c`
  C shim and safe `MetalFfi` extern service; `MetalDevice`, shader libraries,
  compute/render pipelines, buffers, textures, transfers, compute/render
  passes, and explicit release are live-tested in tree. `allow_ffi: true` and
  `needs { ae.gpu.MetalFfi }` are propagated through `ae-raster`,
  `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`, whose tests/`main`
  provide `MetalFfi`. T93 adds the opt-in Linux Vulkan 1.3 bridge
  (`vulkan_bridge.c`, `VulkanDevice`, safe `VulkanFfi`): `libvulkan.so.1`
  dlopen/dlsym, instance/physical/logical device, SPIR-V module, compute
  pipeline, host-visible buffer, dispatch, and explicit release; graphics
  pipeline/texture/render-pass entries preserve the Rust typed milestone
  errors. The bridge cross-compiles cleanly for Linux x86_64/aarch64 and its
  macOS stub symbols link and are tested, but **no live Linux Vulkan runtime
  was exercised**. The portable `Device` Vulkan path still uses the
  pure-Blood `software.blood` core over `ae-shader` IR; off macOS/without
  Linux `libvulkan.so.1`, native entry points return typed `BackendUnavailable`.
- **`ae-shell-headless` (141 tests).** T87's `RuntimeDomHost`↔realm snapshot
  bridge unblocked 10 previously scripted-blocked integration tests: CLI eval/
  render/serve, file/network loaders, render pipeline, deterministic PNG
  encoder, and static/scripted/shadow/golden/host-adapted tests now run against
  the live document with trusted `DOMContentLoaded`/`load`, canvas pixel/forms/
  shadow-root/stylesheet sync, and `window.onload`/named-window publication.
  `ae-raster` T95 removed whole-pixel rectangle snapping so `inline.png`,
  `block.png`, and `flex-grid.png` are byte-exact against their goldens (the
  shell-headless `PORT_STATUS.md` raster-snapping note is stale). Remaining
  gaps: layout-backed synchronous JS geometry/cascade-aware
  `getComputedStyle`, `document.fonts` settlement, script `fetch()` bridge,
  dynamic external script loader, nested `iframe`/`object` loading/painting,
  sequential prefetch, `@color-profile` resolution, and corpus-dependent tests
  listed in
  [`crates/ae-shell-headless/PORT_STATUS.md`](crates/ae-shell-headless/PORT_STATUS.md).
- **`ae-appkit`, `ae-gpu`, `ae-sandbox`, `ae-net`, `ae-text` and `ae-embed-ffi`
  use opt-in C/FFI bridges where needed.** `appkit_bridge.c` is the safe FFI
  shim for live AppKit window calls on macOS; `metal_bridge.c` plus `MetalFfi`
  route portable `Device` to native Metal on macOS arm64; `vulkan_bridge.c`
  plus `VulkanFfi` is the opt-in Linux Vulkan bridge (cross-compiled, live
  Linux runtime unverified); `ae-sandbox` keeps the audited `OsSandbox` surface
  and adds opt-in `LinuxSandboxFfi` (`sandbox_bridge.c`) for seccomp-BPF and
  Landlock (cross-compiled, live Linux runtime unverified; default Linux path
  remains `PR_SET_NO_NEW_PRIVS` only); `ae-net` adds opt-in macOS `KeychainFfi`
  (`keychain_bridge.c`); `ae-text` adds opt-in macOS `CoreTextFfi`
  (`coretext_bridge.c`, pure record codec tests only). See
  [docs/SECURITY.md](docs/SECURITY.md).
- **Clean-room data and codecs.** `ae-encoding` (67 tests) implements the full
  WHATWG decoder/encoder set including GBK, gb18030, EUC-KR, and ISO-2022-JP;
  `ae-url` (68 tests) carries Unicode 18.0 IDNA/NFC tables, the latest PSL
  (10,637 rules), and embedded full WPT corpora (2,675 IdnaTestV2 rows, 976
  urltestdata rows, and percent-encoding rows); `ae-text` (193 tests) covers
  composite `glyf`/`gvar`, CFF/CFF2 outlines with fixed-point Type 2 arithmetic/
  `seac`/encodings, GSUB/GPOS including FeatureVariations 1.1 and ppem GPOS/
  GDEF caret Devices, bidi/line breaking (Unicode 16 default LB rules)/grapheme
  clusters, and Thai/Lao/Khmer/Burmese dictionaries, with opt-in CoreText FFI;
  `ae-codec` (57 tests) covers WebP VP8 loop filter, bilinear chroma, ALPH,
  ICC/Exif orientation and WebP/GIF animation APIs; JPEG lossless/12-bit, PNG
  16-bit/Adam7/eXIf/iCCP, GIF, and ICC, plus PDF/XML/XSLT/regex/storage/shader
  replacements; `ae-pdf` (15 tests) adds xref/object streams, hybrid
  `XRefStm`, incremental `/Prev`, Flate/LZW/ASCIIHex/ASCII85/RunLength filters
  with TIFF/PNG predictors, `ToUnicode`/`Differences` font decoding, and Form
  XObjects. Known limits remain (APNG frames and non-tag Exif payloads are not
  decoded; GIF/WebP `decode_image` returns the first frame while the animation
  APIs expose all frames; WebP ANIM background fill is opt-in; JPEG rejects
  CMYK/YCCK and arithmetic/hierarchical frames; text has no AAT/color-font
  tables, small curated SA dictionaries, GDEF CaretValue format 2 skipped, and
  `shape_text*` defaults to `ppem = 0`; PDF inline images and `/ActualText`
  are skipped; regex tables stay on Unicode 17). Details are in
  [docs/PARITY.md](docs/PARITY.md#clean-room-code-data-and-codecs).
- **Host/VM integration.** T87 added the `RuntimeDomHost`↔realm snapshot
  bridge (`dom_sync.blood`) wired through `WindowProxy`, `Embed`, `Session`,
  and the headless shell, with trusted `DOMContentLoaded`/`load` dispatch,
  canvas pixel/forms/shadow-root/stylesheet sync, and trusted mouse events.
  `ae-runtime` (232 tests), `ae-embed` (20 tests), `ae-shell` (46 tests),
  `ae-shell-headless` (141 tests), `ae-testing` (284 tests), and `ae-devtools`
  (11 tests) expose host DOM/storage/snapshot APIs and sync snapshots around
  script/event execution. WPT DOM fixtures now report 18 PASS / 3 FAIL / 2
  UNSUPPORTED (only Worker/WebSocket absent). Remaining gaps are
  layout-backed JS geometry, stateful
  `ConsoleHost`/`WebStorageHost`/`FetchHost` trait delivery, dynamic external
  loader/fetch bridge, nested `iframe`/`object`, shell cascade animation
  integration, and corpus-dependent tests; active T97 changes the
  `ae-testing`/shell counts and test262 module-data wiring. 18 packages carry a
  `PORT_STATUS.md`; some snapshots (for example `ae-shell-headless` raster
  snapping and `ae-testing` test counts) predate the latest merges.
- **Fuzz package.** The `fuzz` workspace member contains 76 tests and 20
  seeded targets: the seven original Rust-mirrored targets (`css_parse`,
  `html_parse`, `ipc_schema_decode`, `js_parse`, `url_parse`, `wasm_decode`,
  `jit_diff`) plus 13 extended Blood-only parser/codec/network targets. It is a
  parity tool, not a replacement for the Rust libFuzzer workspace.
  `blood test fuzz --fuzz 8` runs all 20 seeded targets for 8 cases each and
  skips 56 non-seeded tests.
- **Lint debt.** `blood lint --json` reports 0 errors but 1,925 findings
  (978 warnings, 947 advice; exit 1). T110/T111 behavior-neutral cleanup passes
  reduced findings from 2,099; the remaining debt is concentrated in `ae-js-vm`
  (1,732), `ae-testing` (72), `ae-runtime` (31), `fuzz` (21), and
  `ae-shell-headless` (17), with `ae-net` at 12 advice-only findings. Leading
  categories are `needless_clone` 1,504, `clone_in_loop` 78, `silent_catch` 64,
  `shadowed_param` 49, `empty_catch_swallow` 41, `unwired_export` 41,
  `unmarked_copy` 36, `bool_param_flag` 28, `unused_fails` 19, and
  `silent_try_discard` 17. Remaining findings are deferred style/perf
  suggestions in behavior-sensitive VM/TLS/QUIC code, adapted tests/fuzz
  harnesses, and API-shape choices, not errors; see
  [docs/TESTING.md](docs/TESTING.md#lint-status).

## License

Blood Engine is licensed under the [MIT License](LICENSE), copied from the
repository-root [`LICENSE`](../LICENSE). Bundled data tables and fixtures retain
their upstream terms; see the root
[`THIRD_PARTY.md`](../THIRD_PARTY.md), including the Unicode license and the
html5lib/WPT notices.

The Rust reference implementation is also MIT licensed; its security policy is
in [`../SECURITY.md`](../SECURITY.md).
