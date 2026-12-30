# Blood Engine

Blood Engine is the [Blood](https://blood-lang.org) edition of **Aux Engine**:
a parallel, from-scratch port of the 54-crate Aux Engine workspace into Blood
**0.0.26**. `blood-engine/` is the standalone workspace root for **Blood Engine
0.1.0** (all Blood packages carry version `0.1.0`), pinned by
[`workspace.blood`](workspace.blood) to Blood `0.0.26`. The Rust workspace in the upstream Aux Engine
repository remains the reference implementation and is not modified by
this tree.

> **Experimental, pre-alpha.** Blood Engine is a source-level port intended for
> development and conformance work. It is not production software. Read
> [docs/SECURITY.md](docs/SECURITY.md) before running untrusted input.

## At a glance

- **Crates:** 54 of 54 Rust workspace crates have Blood packages under
  `crates/<crate-name>/`; **53 are complete** and **`ae-js-vm` is partial**
  (arena interpreter with the T87 arena DOM platform, T96 gap closure, and
  T109 platform/module gap closure; remaining gaps are documented in
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md)).
- **Ancillary packages:** `xtask` (22 tests), `bindings` (19 tests),
  `devtools-ui` (7 tests), `fuzz` (76 tests; 20 seeded targets, 13 of them
  extended Blood-only targets), and `cli` (0 tests; thin root CLI wrapper for
  `ae-shell-headless`).
- **Toolchain and version:** Blood **0.0.26**, pinned in
  [`workspace.blood`](workspace.blood); workspace members are `crates/*`,
  `devtools-ui`, `xtask`, `bindings`, `fuzz`, and `cli`. All packages are
  version `0.1.0`.
- **Verification snapshot (2026-12-30, macOS arm64):**
  - `blood check` — clean (`ok: check`)
  - `blood test` — **4,470 picked / 4,470 passed**,
    0 failed, 0 refused, 4 intentional skips
    (`picked=4470 executed=4470 passed=4470 failed=0 skipped=4 refused=0`)
  - `blood test fuzz --fuzz 8` — 20 seeded fuzz targets pass (8 cases each);
    56 non-seeded tests skip in fuzz mode (`picked=20 executed=20 passed=20
    failed=0 skipped=56 refused=0`)
  - `blood lint --json` — 0 errors, 43 warnings,
    63 advice findings (106 total; exit 1; deferred style/perf/API-shape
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
├── crates/<ae-*>/           # 54 Blood packages mirroring upstream crates/
│   ├── package.blood        # Package name, version, deps, optional ffi block
│   ├── *.blood              # Source and tests mirroring the Rust module tree
│   ├── testdata/            # Vendored fixture slices where needed
│   └── PORT_STATUS.md       # Adaptation and gap notes where non-trivial
├── fuzz/                    # Blood port of upstream fuzz (20 seeded targets, 76 tests)
├── xtask/                   # Blood port of the Rust xtask crate
├── bindings/                # Blood model of the upstream language bindings
├── devtools-ui/             # Blood port of devtools-ui/accessibility-panel.ts
├── cli/                     # Root CLI entry for ae-shell-headless (cli.headless.main)
├── docs/                    # This documentation set
├── CHANGELOG.md
└── LICENSE                  # MIT (copy of the upstream Aux Engine LICENSE)
```

There are 978 `.blood` files totalling 753,395 lines (source, tests, and
generated data tables), plus vendored fixture slices under package
`testdata/` directories. The `.gitignore` excludes `/target`, `/.blood`, `*.swp`,
and `.DS_Store`.

## Documentation

| Document | Contents |
| --- | --- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Engine pipeline, crate layers, Blood adaptations (arena VM and DOM snapshot bridge, native Metal/Vulkan GPU HAL, FFI bridges, clean-room codecs), fuzz package |
| [docs/CRATE_MAP.md](docs/CRATE_MAP.md) | All 54 crates and five ancillary packages (`xtask`, `bindings`, `devtools-ui`, `fuzz`, `cli`): Rust crate → Blood package/namespace → status and notes (59 entries) |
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
| [`SPEC.md`](https://github.com/robzilla1738/aux-engine/blob/main/SPEC.md), [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md), [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) | Upstream Aux Engine Rust reference specification, overview, and status |
| [`SECURITY.md`](https://github.com/robzilla1738/aux-engine/blob/main/SECURITY.md) | Upstream Aux Engine Rust reference security policy |

## Status summary and documented gaps

53 crates and all ancillary packages (`xtask`, `bindings`, `devtools-ui`,
`fuzz`, and the thin `cli` wrapper) are classed **complete**: their public APIs,
module coverage, and ported test suites exist and pass. "Complete" describes
port scope relative to the Rust reference crate, not conformance of the overall
engine against browsers. The port keeps the reference's own documented limits.
Key differences and gaps are:

- **`ae-js-vm` is partial (203 tests).** The arena interpreter implements core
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
  deferred namespaces, source-phase imports and `import.source` for
  `<module source>` plus JSON/text/bytes module source objects, the
  WebAssembly JS API (including `WebAssembly.Tag` with tag imports/exports,
  `WebAssembly.Exception`, imported JavaScript function callbacks via resumable
  host-call steps, persistent live instances with start-once/unexported state,
  exported-only externref table writes, externref globals/values through a
  per-realm intern table, and externref `Table` JS `get`/`set`/`grow` with
  imported table bridging), broad `crypto.subtle` (digest/HMAC,
  AES-GCM/CBC/CTR/KW, HKDF/PBKDF2, ECDSA/ECDH, RSA-OAEP/PSS/PKCS1-v1_5,
  Ed25519, X25519, key import/export, wrap/unwrap, JWK metadata validation and
  secret/public/private JWK export metadata), Intl constructors and Temporal
  basics with named-zone DST rules and DurationFormat/RelativeTimeFormat
  `formatToParts`/Segmenter rules, the T87/T109/T124 arena DOM platform
  (`Document`/`Node`/`Element`/`Text`/`Comment`/`Attr`/`Doctype`/`ShadowRoot`,
  selectors, `innerHTML`/`outerHTML`, `DOMParser`/`XMLSerializer`, `classList`,
  capture/bubble + trusted events, MutationObserver microtasks,
  forms/validation/reset, CSSOM inline styles and stylesheets, Range/Selection,
  canvas 2D, FileReader shell, customElements registry/lifecycle including
  customized built-in elements (`extends`/parser `is`), form-associated
  `ElementInternals` with ARIA reflection and `formAssociatedCallback`/
  `formDisabledCallback`, shadow roots, `NodeFilter`/`TreeWalker`/
  `NodeIterator`, `DOMRect`/`DOMRectReadOnly`, `Element.animate` style
  sampling, named window props, and window extras), `Array[Symbol.species]` and
  array copy-with methods, `WeakRef`/`FinalizationRegistry` with explicit
  weak-sweep collection, `Blob`/`File`, pure-arena streams with byte/BYOB
  readers and writable backpressure, `Headers`/`Request`/`Response`/`fetch`
  objects, and `ShadowRealm` (separate intrinsic set, realm switching, and
  JSON/text/bytes `importValue` module data). Remaining gaps include
  layout-backed synchronous reads inside script (`getBoundingClientRect` and
  `offset*` reflect host-bound geometry only during font settlement,
  `getClientRects` returns empty, `client*`/`scroll*` reflect only bound
  metrics, `getComputedStyle` covers inline/UA declarations plus the
  `listStyleImage` author/animation cascade, `elementFromPoint` returns
  `null`), full shell animation cascade/transition/animation events into JS
  (animation-owned keyframe/easing sampling for `listStyleImage`/`display`
  and CSS transition/`transitionend` dispatch are implemented), trait-object
  host delivery (stateful
  `DomHost`/`ConsoleHost`/`WebStorageHost` are not retained; snapshot sync is
  used instead), some exotic byte-stream/tee/pipe edge cases, WebAssembly start
  functions that call an imported JS function during instantiation (unsupported)
  plus multi-value host-callback results read as indexed object properties
  rather than full `CreateListFromArrayLike`, and externref intern tables that
  are not GC traced/swept, deterministic per-realm CSPRNG and storage-limited
  RSA key parameters, deterministic English/Western Intl/Temporal subset with
  simplified named-zone DST gap/overlap disambiguation and legacy
  bound-accessor leniency, explicit weak sweeps that do not reclaim arena cells,
  metadata-only JIT/GC hooks, `eval('import.meta')` parser SyntaxError, partial
  form submission encodings/`formStateRestoreCallback`/scoped registries and
  custom-element reaction timing, and ShadowRealm host `$262` source-phase
  hooks outside `importValue`. See
  [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate) and
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md) for the
  full list.
- **`ae-net` (358 tests) has clean-room TLS 1.3, protected QUIC, and HTTP/3,
  but is unaudited.** Standard RFC 8446 wire messages and handshake state
  machine, record protection with AES-128/256-GCM and ChaCha20-Poly1305,
  X.509 PEM/DER parsing and validation with roots, name constraints, EKU,
  CRL/OCSP material and revocation hooks, OCSP responder verification plus
  requestorName, response nonce echo and freshness verification, IDNA/punycode
  host matching, exact civil-time validity bounds, RSA-PSS parameter
  inference/SPKI restrictions, P-521, client authentication (Ed25519, RSA-PSS,
  seeded deterministic ECDSA P-256/P-384/P-521), live PSK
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
  opt-in HTTP/2, and T114 opt-in HTTP/3 over protected QUIC with loopback GET
  and pinned-config POST), DoT connection reuse and PSK resumption, DoH PSK
  resumption, DoQ address failover, EDNS(0) helpers with automatic
  `ResolverOptions.edns`/`edns_do_bit` OPT attachment, and an opt-in retry
  policy. TLS/X.509 adds OCSP/CRL loopback fetch helpers, T114 `_with_config`
  variants taking a caller `ClientConfig`, T119 per-plan TLS configuration
  (`X509RevocationRefreshPlan.with_client_config`) and verified fetch/refresh
  helpers, explicit `ServerConfig` refresh wiring, and an opt-in macOS
  `KeychainFfi` bridge (`keychain_bridge.c`, isolated-keychain live-verified
  only). HTTP proxy transport supports `ProxySettings`, absolute-form HTTP
  requests, CONNECT tunnels for HTTPS, Basic auth, bypass rules (including IPv4
  CIDR and port wildcards), pool isolation, per-hop redirects, and DoH-over-
  proxy; SOCKS5 supports no-auth/userpass, CONNECT host/IP/HTTPS tunnels,
  `socks5://`/`socks5h://`, and DoH-over-SOCKS5; HTTPS proxy URLs run TLS to
  the proxy, CONNECT, and a nested TLS 1.3 handshake to the target. Remaining
  gaps: crypto/TLS/QUIC are unaudited and not interop-tested against external
  stacks; default `client_config` is structural-only; no native keychain
  outside macOS and the default login-keychain path is unverified; revocation
  remains snapshot-based with explicit fetch/refresh helpers (no in-handshake
  fetch or background scheduler; default fetch helpers still use structural
  TLS checks); seeded P-521 ECDSA signing is deterministic but the
  deterministic signers are unaudited; HTTP/2 0-RTT is not attempted; QUIC is a
  compact state machine without full RFC 9002 frame packing or an enforced
  pacing scheduler; HTTP/3 dynamic QPACK encoder acknowledgment heuristics
  remain compact and pushed `:path` extraction decodes static-QPACK promises
  only; no PAC fetching or in-client PAC evaluation (only `from_pac_result`
  parsing), no Digest/NTLM/Negotiate proxy auth, no IPv6 CIDR bypass, no
  proxy option for DoT/DoQ/plaintext resolvers, no MASQUE/CONNECT-UDP or
  HTTP/3-over-proxy, no separate proxy TLS trust configuration, and no DNS
  system-resolver integration, DNSSEC, TSIG, or EDNS COOKIE/ECS policy;
  HTTP/1.1 DoH and default DoT open a new connection per query; DoQ has no
  0-RTT/resumption or retry tokens; retry is same-transport only; only
  loopback tests exist. `ae-net` carries 12 advice-only lint findings.
- **`ae-gpu` (37 tests) routes portable `Device` to native Metal on macOS
  arm64 and to native Vulkan 1.3 on every host with no silent software
  fallback.** The portable `Device` and safe HAL execute on the real Metal
  driver via the 1,724-line `metal_bridge.c` C shim and safe `MetalFfi` extern
  service; `MetalDevice`, shader libraries, compute/render pipelines, buffers,
  textures, transfers, compute/render passes, and explicit release are
  live-tested in tree. `VulkanDevice`/`VulkanFfi` over `vulkan_bridge.c`
  implements `libvulkan.so.1` dlopen/dlsym, instance/physical/logical device,
  SPIR-V module, compute pipeline, host-visible buffer, dispatch, and explicit
  release; graphics pipeline/texture/render-pass entries preserve the Rust
  typed milestone errors. T118 wires portable `Device.new(BackendKind.Vulkan)`
  to the native `VulkanDevice` on every host: Linux creates the native device
  and missing `libvulkan.so.1` maps to typed `BackendUnavailable`; non-Linux
  hosts (including macOS) return typed `BackendUnavailable` with no silent
  software fallback. `Metal` and `Device.new_preferred()` remain on the native
  Metal path unchanged. `allow_ffi: true` and both `MetalFfi` and `VulkanFfi`
  capabilities are propagated through `ae-raster`, `ae-compositor`,
  `ae-webgpu`, `ae-paint`, and `ae-shell`, whose tests/`main` provide both
  services. The bridge cross-compiles cleanly for Linux x86_64/aarch64 and its
  macOS stub symbols link and are tested, but **no live Linux Vulkan runtime
  was exercised**. The pure-Blood `software.blood` core over `ae-shader` IR is
  retained as a standalone helper module only.
- **`ae-shell-headless` (183 tests plus 1 skipped manual `regenerate_goldens`
  helper; 162 of 162 active Rust test functions represented).** T87's
  `RuntimeDomHost`↔ realm snapshot bridge, T97 integration, T125, and T129
  port/settlement work closed the scripted CLI/serve, render, network, golden,
  WPT, and top-sites gaps: serve-stdin/binary CLI tests, script `fetch()` via
  `OpenedLoader`/`NetLoader`, dynamic external classic script loading
  (deferred and dynamic), nested static `iframe`/`object` child viewport
  rasterization, shadow closed-root painting with host-side `elementFromPoint`
  adaptation, vendored WPT selection/filters fixtures, network
  page/fetch/redirect/external-resource tests, 100 top-sites cases in 20
  batches plus the daily-driver smoke test, the six remaining `render.rs`
  cases (XHTML inline script, inline rAF paint, opacity transition/
  `transitionend`, script-built element list, decoration face offsets, and
  32-frame animation-loop single-cascade invariant), and the live
  `https://example.com/` render case. CSS transition/`transitionend` dispatch
  into the realm, linear DOM reconciliation, and OS-TLS entropy seeding for
  document fetch are implemented. T129 closed Font Loading, Web Animations,
  and concurrent prefetch: `document.fonts` keeps one stable `FontFaceSet` per
  document whose pending `ready` settles during the rendering update with
  host layout metric binding and host font injection; property-indexed
  keyframes/easing/`currentColor`/`listStyleImage` animation cascade sampling
  feeds a cascade-aware `getComputedStyle.listStyleImage`; and bounded
  worker-thread prefetch uses per-worker HTTP clients merged into the shared
  cache with `std.sys.Threads` propagated through the public render entry
  points (`render_html`, `render_xhtml`, `render_url`,
  `render_live_document*`) and their callers. `web_animation_paint.blood` was
  renamed `web_animation_paint_tests.blood`, and the production workspace
  loader was fixed so `blood run xtask -- status` works. Remaining gaps:
  scripted `contentWindow`/`contentDocument` mutation and parent frame `onload`
  dispatch crossing realms in nested replaced elements; synchronous
  layout-backed `document.elementFromPoint` and arbitrary script-time
  geometry/cascade reads (the realm cannot call host layout synchronously);
  unseeded HTTPS subresource loads in `net_loader` until callers provide
  `std.sys.Random`; the skipped golden-regenerate maintenance helper; and
  `@color-profile` resolution, listed in
  [`crates/ae-shell-headless/PORT_STATUS.md`](crates/ae-shell-headless/PORT_STATUS.md).
- **`ae-appkit`, `ae-gpu`, `ae-sandbox`, `ae-net`, `ae-text` and `ae-embed-ffi`
  use opt-in C/FFI bridges where needed.** `appkit_bridge.c` is the safe FFI
  shim for live AppKit window calls on macOS; `metal_bridge.c` plus `MetalFfi`
  route portable `Device` to native Metal on macOS arm64; `vulkan_bridge.c`
  plus `VulkanFfi` routes portable `Device` Vulkan to the native Linux Vulkan
  1.3 bridge on every host (typed `BackendUnavailable` off Linux/missing
  `libvulkan.so.1`; cross-compiled, live Linux runtime unverified);
  `ae-sandbox` keeps the audited `OsSandbox` surface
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
  urltestdata rows, and percent-encoding rows); `ae-text` (194 tests) covers
  composite `glyf`/`gvar`, CFF/CFF2 outlines with fixed-point Type 2 arithmetic/
  `seac`/encodings, GSUB/GPOS including FeatureVariations 1.1 and ppem GPOS/
  GDEF caret Devices and CaretValue format 2 `glyf` point indices, bidi/line
  breaking (Unicode 16 default LB rules)/grapheme clusters, and
  Thai/Lao/Khmer/Burmese dictionaries, with opt-in CoreText FFI;
  `ae-codec` (61 tests) covers WebP VP8 loop filter, bilinear chroma, ALPH,
  ICC/Exif orientation and WebP/GIF/APNG animation APIs (`png_decode_animation`
  with `acTL`/`fcTL`/`fdAT`, dispose/blend/delays/loops/orientation); JPEG
  lossless/12-bit, PNG 16-bit/Adam7/eXIf/iCCP, GIF, and ICC, plus
  PDF/XML/XSLT/regex/storage/shader replacements; `ae-pdf` (19 tests, 0 lint
  findings) adds xref/object streams, hybrid `XRefStm`, incremental `/Prev`,
  indirect xref `/Length`, safe inline image (`BI`/`ID`/`EI`) skipping,
  Flate/LZW/ASCIIHex/ASCII85/RunLength filters with TIFF/PNG predictors,
  StandardEncoding/MacRomanEncoding tables with indirect `/Encoding`
  dictionaries, `ToUnicode`/`Differences` font decoding, direct `/ActualText`
  replacement, and Form XObjects (matrix accepted but not applied). Known
  limits remain (non-tag Exif payloads are not decoded; default
  `decode_image` returns the default/first frame for GIF/WebP/APNG while the
  animation APIs expose all frames; WebP ANIM background fill is opt-in; JPEG
  rejects CMYK/YCCK and arithmetic/hierarchical frames; text has no
  AAT/color-font tables, small curated SA dictionaries, CFF outlines have no
  format 2 caret point numbering, and `shape_text*` defaults to `ppem = 0`;
  PDF inline-image pixels and DCT/JPX/CCITTFax/JBIG2/Crypt filters are
  unsupported, named `/Properties` `/ActualText` is not resolved, Type0
  without `ToUnicode` lacks CID/CFF maps, encryption and rendering are out of
  scope; regex tables stay on Unicode 17). Details are in
  [docs/PARITY.md](docs/PARITY.md#clean-room-code-data-and-codecs).
- **Host/VM integration.** T87 added the `RuntimeDomHost`↔realm snapshot
  bridge (`dom_sync.blood`) wired through `WindowProxy`, `Embed`, `Session`,
  and the headless shell, with trusted `DOMContentLoaded`/`load` dispatch,
  canvas pixel/forms/shadow-root/stylesheet sync, and trusted mouse events.
  T97 added the host-driven script `fetch()` queue
  (`OpenedLoader`/`NetLoader`), dynamic external classic script loading,
  Selection export sync, the bare-identifier `ReferenceError` guard, body
  `onload`, nested static `iframe`/`object` child viewport rasterization, and
  the test262 module data-map wiring in `ae-testing` (bytes/text/JSON module
  data through the host loader plus cooperative agent/Atomics fallbacks).
  `ae-runtime` (232 tests), `ae-embed` (20 tests), `ae-shell` (46 tests),
  `ae-shell-headless` (183 tests), `ae-testing` (285 tests), and `ae-devtools`
  (11 tests) expose host DOM/storage/snapshot APIs and sync snapshots around
  script/event execution. WPT DOM fixtures report 18 PASS / 3 FAIL / 2
  UNSUPPORTED (only Worker/WebSocket absent). T129 adds `document.fonts`
  settlement, animation keyframe/easing and `listStyleImage` cascade sampling,
  host-bound layout metrics during font settlement, and `std.sys.Threads`
  propagation through the render entry points and `cli.headless.main` (which
  also requires `std.sys.Random`). Remaining gaps are arbitrary script-time
  layout-backed geometry/cascade reads, stateful
  `ConsoleHost`/`WebStorageHost`/`FetchHost` trait delivery, frame
  `contentWindow`/`contentDocument` mutation and `onload` crossing realms,
  full shell animation/timeline cascade and animation event dispatch,
  in-script `elementFromPoint`, `@color-profile`, and corpus/network-dependent
  tests.
  Twenty packages carry a `PORT_STATUS.md`; where a package snapshot lags,
  this page's measured snapshot and passing tests are authoritative.
- **Fuzz package.** The `fuzz` workspace member contains 76 tests and 20
  seeded targets: the seven original Rust-mirrored targets (`css_parse`,
  `html_parse`, `ipc_schema_decode`, `js_parse`, `url_parse`, `wasm_decode`,
  `jit_diff`) plus 13 extended Blood-only parser/codec/network targets. It is a
  parity tool, not a replacement for the Rust libFuzzer workspace.
  `blood test fuzz --fuzz 8` runs all 20 seeded targets for 8 cases each and
  skips 56 non-seeded tests.
- **Lint debt.** `blood lint --json` reports 0 errors but 106 findings
  (43 warnings, 63 advice; exit 1) on current main at this snapshot. Earlier
  T110/T111/T112/T115/T116/T126 cleanup passes reduced debt (T112 cleared
  `ae-pdf` to 0, T116 cleaned `ae-js-vm`, and T126 removed `ae-net` needless
  clones/unused needs); T129's additional VM/runtime/headless-worker and
  `std.sys.Threads` service changes account for the current total. Current
  concentration: `ae-js-vm` (22 advice), `fuzz` (21 warnings), `ae-testing`
  (20: 17 warnings, 3 advice), `ae-shell-headless` (15: 5 warnings, 10
  advice), `ae-net` (12 advice), `ae-runtime` (5 advice), `ae-js-bytecode` (3
  advice), `ae-layout` (2 advice), with single advice findings in `ae-css`,
  `ae-dom`, `ae-js-syntax`, `ae-paint`, `ae-storage`, and `ae-wasm`, and
  `ae-pdf`/`ae-gpu` at 0. Leading categories are `unwired_export` (40),
  `needless_clone` (21), `bool_param_flag` (19), `swappable_str_params` (9),
  `unused_needs` (6), `shadowed_param` (4), `unmarked_copy` (3),
  `large_copy_struct` (3), and `clone_in_loop` (1). Remaining findings are
  deferred style/perf suggestions in behavior-sensitive VM/TLS/QUIC code,
  adapted tests/fuzz harnesses, and API-shape choices, not errors; a
  follow-up lint-cleanup pass is pending and counts will be refreshed after it
  lands. See [docs/TESTING.md](docs/TESTING.md#lint-status).

## License

Blood Engine is licensed under the [MIT License](LICENSE), copied from the
upstream Aux Engine [`LICENSE`](https://github.com/robzilla1738/aux-engine/blob/main/LICENSE). Bundled data tables and fixtures retain
their upstream terms; see [`THIRD_PARTY.md`](THIRD_PARTY.md), including the
Unicode license and the html5lib/WPT notices.

The upstream Aux Engine Rust reference implementation is also MIT licensed; its
security policy is in [`SECURITY.md`](https://github.com/robzilla1738/aux-engine/blob/main/SECURITY.md).
