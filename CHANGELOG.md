# Changelog

All notable changes to **Blood Engine 0.1.0**, the standalone Blood 0.0.26
edition of Aux Engine under `blood-engine/`. The Rust workspace in the upstream
Aux Engine repository is versioned and documented separately and is untouched by
Blood Engine changes.

## [0.1.0] — 2026-12-29

Initial Blood Engine release: a full-workspace Blood 0.0.26 port of Aux Engine
with the standalone workspace identity **Blood Engine 0.1.0**. Every Blood
package is version `0.1.0`; the workspace pins toolchain **0.0.26** in
[`workspace.blood`](workspace.blood). The renamed/expanded tree is documented
under `blood-engine/`; the Rust reference remains unchanged.

### Added

- Blood workspace (`workspace.blood`) with members `crates/*`, `devtools-ui`,
  `xtask`, `bindings`, and `fuzz`, pinned to Blood toolchain **0.0.26**.
- **54 Blood crate packages** under `crates/`, one per Rust workspace crate,
  with matching package names and dotted namespaces (for example `ae-net` →
  `ae.net`, `ae-js-vm` → `ae.js.vm`). 53 crates are complete; `ae-js-vm` is
  partial.
- **Four ancillary packages:** `xtask` (22 tests, including the Blood-native
  `xtask status` workspace/docs integrity audit), `bindings` (19 tests),
  `devtools-ui` (7 tests), and the **`fuzz`** package (76 tests; 20 seeded
  targets: 7 original Rust-mirrored targets plus 13 extended Blood-only parser/
  codec/network targets).
- Ported unit and integration test suites across the workspace, with vendored
  fixtures under package `testdata/` directories, generated data tables, and
  embedded full corpora in `.blood` files. Totals: 971 `.blood` files,
  741,590 lines.
- Documentation set under `docs/`:
  [ARCHITECTURE.md](docs/ARCHITECTURE.md), [CRATE_MAP.md](docs/CRATE_MAP.md),
  [STATUS.md](docs/STATUS.md), [PARITY.md](docs/PARITY.md),
  [BUILDING.md](docs/BUILDING.md), [TESTING.md](docs/TESTING.md),
  [PORTING.md](docs/PORTING.md), [CONVENTIONS.md](docs/CONVENTIONS.md),
  [SECURITY.md](docs/SECURITY.md),
  [RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md), and
  [`fuzz/README.md`](fuzz/README.md). The upstream Aux Engine repository's
  [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) links to this Blood Engine edition.
- MIT [`LICENSE`](LICENSE) copied from the upstream Aux Engine license.

### JavaScript runtime (`ae-js-vm`, 197 tests, partial)

The arena interpreter implements core values/symbols/collections, typed arrays/
`ArrayBuffer`/`DataView`/`Atomics`, classes/private fields/`super`, RegExp
extensions and prototype symbol methods, `TextEncoder`/`TextDecoder`,
`structuredClone`, `URL`/`URLSearchParams`, `Event`/`DOMException`,
`AbortController`/`AbortSignal`, in-memory Web Storage, console capture,
timers/rAF, Promises with `@@species` and subclass construction, **generators
and async functions/async generators** (async-iterator `return()` promises
awaited; async-generator `yield*` awaiting, iterator close/finally unwinding),
**`Proxy`/`Reflect`** with common trap invariants plus proxy-of-proxy forwarding
and revoked-proxy paths, **module graph linking/live bindings/TLA/dynamic
`import()`/import attributes/JSON-text-bytes modules/module data maps/
`import.meta.resolve`/deferred and `<module source>` namespaces**, the
**WebAssembly JS API** (including externref globals/values through a per-realm
intern table), broad **`crypto.subtle`** (SHA/HMAC/AES-GCM-CBC-CTR-KW/HKDF/
PBKDF2/ECDSA/ECDH/RSA-OAEP-PSS-PKCS1/Ed25519/X25519, raw/JWK/SPKI/PKCS8
import/export, derive/sign/verify/encrypt/decrypt/wrap/unwrap including
AES-GCM/CBC/CTR/RSA-OAEP, `getRandomValues`, `randomUUID`, JWK metadata
validation, and **secret/public/private JWK export metadata**), **Intl
constructors and Temporal basics** with named-zone DST/offset/generic names,
`DurationFormat`/`RelativeTimeFormat` `formatToParts`, extended `Segmenter`
rules, and Temporal `since`/`until` rounding, `Array[Symbol.species]` and array
copy-with methods, `WeakRef`/`FinalizationRegistry` with explicit weak-sweep
clearing/cleanup, `Blob`/`File`, pure-arena **streams** with byte/BYOB readers
and writable `size`-based backpressure, **`Headers`/`Request`/`Response`/
`fetch` objects**, Web Animations basics with `Element.animate` style sampling,
`EventTarget`, `window`/`self`/`frames` aliases, `ShadowRealm`, and the **T87/T109
arena DOM platform** installed by `Interp.install_dom_platform`:
Document/Node/Element/Text/Comment/DocumentFragment/DocumentType/Attr/
ShadowRoot wrappers, selectors, `innerHTML`/`outerHTML`, `DOMParser`/
`XMLSerializer`, `classList`, capture/bubble/once/stop/preventDefault/trusted
events, MutationObserver microtasks, forms/validation/reset, CSSOM inline
styles and stylesheet/sheet-list/rule objects, Range/Selection, canvas 2D
pixels, FileReader shell, customElements registry with construction/upgrade/
lifecycle callbacks, shadow roots, `NodeFilter`/`TreeWalker`/`NodeIterator`,
`DOMRect`/`DOMRectReadOnly`, `Element.animate`/`getAnimations` sampling, named
window properties, and window extras. T96 added microtask exception
continuation and async-iterator disposal awaiting. T109 adds a separate
intrinsic set and realm switching for `ShadowRealm`, `WebAssembly.Tag` with tag
imports/exports, externref `Table` JS `get`/`set`/`grow` with imported table
bridging, customized built-in elements (`extends`, parser `is`,
upgrades/lifecycle), form-associated custom element basics with
`ElementInternals`, and source-phase imports/`import.source` for JSON/text/bytes
module source objects.

Remaining gaps (see `crates/ae-js-vm/PORT_STATUS.md`): layout-backed
synchronous reads inside script (`getBoundingClientRect` returns a zero
`DOMRect`, `getClientRects`/`offset*`/`client*` empty/zero, `getComputedStyle`
inline/UA only, `elementFromPoint` null, `document.fonts` immediate), shell
animation cascade and transition/animation events into JS, full form
submission/state callbacks, `ElementInternals` ARIA reflection, scoped
registries and full custom-element reaction timing, stateful
`DomHost`/`ConsoleHost`/`WebStorageHost` trait delivery (snapshot sync
instead), a stateless function-pointer `fetch()` handler, some exotic
byte-stream/tee/pipe edges, WebAssembly imported JS functions rejected /
per-call instance replay without persistent unexported state or start replay /
module-defined tag identities regenerated on replay with no
`WebAssembly.Exception` / exported-only externref table writes not injectable,
deterministic per-realm CSPRNG and storage-limited RSA key parameters,
deterministic English/Western Intl/Temporal subset with simplified named-zone
DST gap/overlap disambiguation and legacy accessor leniency, weak sweeps not
reclaiming arena cells, metadata-only JIT/GC tiering, `eval('import.meta')`
SyntaxError, and limited ShadowRealm `importValue` breadth (JSON/text/bytes
source-phase modules and host `$262` module source hooks outside it). The
`ae-testing` test262 module-data wiring closed in T97.

### Transport and networking (`ae-net`, 322 tests)

- Standard TLS 1.3 RFC 8446 wire messages and handshake state machine
  (ClientHello/ServerHello/HelloRetryRequest/EncryptedExtensions/Certificate/
  CertificateVerify/Finished), AES-128/256-GCM and ChaCha20-Poly1305 record
  protection, KeyUpdate/alerts/close_notify, X25519/P-256/P-384 key shares,
  RSA-PSS/ECDSA P-256/P-384/P-521/Ed25519 CertificateVerify; PKCS#8/SPKI
  validation.
- X.509 DER/PEM parsing and validation with root stores, trust-provider and
  standard distribution PEM bundle loaders, name constraints, EKU, client
  authentication, CRL/OCSP parsing and revocation hooks
  (`ServerConfig.with_client_auth_revocation_material`/
  `with_client_auth_revoked_serials`), OCSP responder signature verification
  (RSA-PKCS1/PSS/ECDSA/Ed25519, fail-closed), IDNA/punycode host matching
  (including T99/T102 invalid non-ASCII UTF-8 boundary fail-closed fix), exact
  civil calendar-day validity bounds, RSA-PSS parameter inference and
  `id-RSASSA-PSS` SPKI parameter restrictions, P-521 support, explicit
  zeroization helpers.
- Live PSK resumption/session-ticket storage over TCP (`TlsTicketStore`,
  `ServerConnection.with_ticket_store`, client ticket APIs, post-handshake
  NewSessionTicket sealed under application keys), 0-RTT early-data key
  schedule, client-certificate signing with Ed25519, seeded deterministic
  RSA-PSS, and seeded deterministic ECDSA P-256/P-384/P-521 (RFC 6979-style
  HMAC-DRBG nonces, low-S normalization; no `std.sys.Random`).
- HTTP/1.1 and HTTP/2 clients harvest NewSessionTicket messages and
  automatically resume with cached unexpired tickets; HTTP/1.1 requests
  fitting `max_early_data_size` are emitted as TLS 0-RTT early application data
  (multi-record 16 KiB chunks) and resent over 1-RTT on rejection; server
  rejection skip bounds are configurable. Loopback tests cover accepted,
  rejected, and zero-bound handshakes.
- OCSP/CRL refresh helpers: atomic `X509RevocationMaterial.refresh_from_pem`/
  `refresh_from_der`, clear/add helpers, explicit `ServerConfig` refresh/clear
  wiring, SHA-256 OCSP request construction, and loopback-cleartext
  `HttpClient` fetch helpers (`x509_fetch_crl`/`x509_fetch_ocsp`) plus
  `X509RevocationRefreshPlan`. T114 adds `_with_config` fetch/plan helpers
  accepting a caller `ClientConfig` (pinned verifier or explicit trust roots,
  HTTPS accept/reject loopback tests), an OCSP request nonce extension
  encoding, and a dedicated gzip/deflate DoH loopback test.
- Opt-in native macOS Keychain FFI bridge: `keychain_bridge.c` (683 lines),
  safe `KeychainFfi` service, `keychain_*` APIs, isolated keychain helpers, PEM
  bundle adapters, and `KeychainProvider`/trust-store-shaped helpers. Seven
  pure tests cover validation/status mapping/in-memory roundtrips; an isolated
  temporary-keychain live probe passed in a standalone fixture copy outside the
  repo. The default login-keychain path, ACL prompts, and non-macOS backends
  are unverified/stubs.
- Protected QUIC packet layer (Initial/0-RTT/Handshake/1-RTT, header
  protection, Retry integrity, version negotiation, coalescing, frame codecs,
  CRYPTO reassembly, key phase), protected state machine (stream limits,
  RESET_STREAM/STOP_SENDING, stream priority, proactive MAX_STREAMS, path
  validation, 0-RTT packets with rejection fallback, ECN marking/ACK_ECN/CE
  response, server-endpoint PATH_CHALLENGE with per-path anti-amplification,
  NEW_TOKEN, stateless reset, multi-CID dispatch, active-limit CID rotation,
  automatic key rotation, RFC 9002 NewReno congestion/persistent congestion with
  advisory pacing, frame-metadata retransmission ledger with priority/epoch
  ordering, PTO handling), automatic TLS `quic_transport_parameters` extension
  0x0039 exchange and negotiated limits, connection close/draining/idle-timeout
  states, and loopback UDP adapter (`quic_udp.blood`).
- HTTP/3 over protected QUIC: control-stream tracker (SETTINGS/GOAWAY/
  MAX_PUSH_ID/CANCEL_PUSH), RESET_STREAM cancellation, stream-state table,
  server push basics/push cancellation, dynamic QPACK sessions with
  blocked-stream/capacity backpressure, RFC 7838 Alt-Svc auto-upgrade/fallback,
  dynamic QPACK push consumption and RFC 9111 push-to-cache wiring, and
  `HttpClient.with_http3(true)` over UDP loopback with persistent connections,
  POST, multiple requests, GOAWAY drain, automatic reconnect, and
  `NegotiatedProtocol.Http3`/connection counters.
- Encrypted DNS resolver transports: DoH (RFC 8484) HTTP/1.1 POST and GET,
  gzip/deflate `Content-Encoding`, opt-in HTTP/2 via `HttpClient`, and T114
  opt-in HTTP/3 over protected QUIC with loopback GET and pinned-config POST;
  DoT (RFC 7858) with connection-reuse helper; DoQ (RFC 9250) over protected
  QUIC with multi-address failover; EDNS(0) OPT encode/parse helpers; bounded
  resolver retry policy.
- Honest gaps: crypto/TLS/QUIC are unaudited and not interop-tested; default
  `client_config` is structural-only; no non-macOS keychain and default
  login-keychain path unverified; no automatic key zeroization (explicit
  helpers only); deterministic signers unaudited; revocation snapshot-based
  with explicit refresh/fetch helpers (no in-handshake fetch, background
  scheduler, arbitrary callbacks, per-plan TLS config on the refresh plan,
  `requestorName`, or OCSP response nonce verification; default fetch helpers
  still use structural TLS checks, while T114 `_with_config` variants are
  loopback-tested over pinned/root-trusted HTTPS); HTTP/2 0-RTT absent; compact
  QUIC lacks full RFC 9002 frame packing and an enforced pacing scheduler,
  0-RTT uses conservative pre-parameter defaults, key rotation is count-based,
  closing before 1-RTT keys omits a long-header close frame; HTTP/3 dynamic
  QPACK encoder ack heuristics remain compact and pushed `:path` extraction
  decodes static-QPACK promises only; manual EDNS(0) OPT helpers; no
  system-resolver integration, DNSSEC/TSIG, EDNS COOKIE/ECS policy, or proxy;
  HTTP/1.1 DoH and default DoT
  open a new connection per query, DoT reuse is opt-in with no
  session-resumption test; DoQ lacks 0-RTT/resumption/retry tokens; retry is
  opt-in same-transport only with no cross-transport fallback; only loopback
  tests exist. `ae-net` carries 12 advice-only lint findings after T111.

### Encoding, URL, codecs, PDF, and text

- **`ae-encoding` (67 tests):** full WHATWG encoder/decoder set including GBK,
  gb18030 (two/four-byte ranges and GB18030-2022 overrides), EUC-KR, and
  ISO-2022-JP with stateful streaming; Big5/Shift_JIS/EUC-JP/single-byte fixes;
  tables and vectors regenerated from `encoding_rs` 0.8.44.
- **`ae-url` (68 tests):** Unicode 18.0 IDNA/NFC tables, latest Public Suffix
  List (10,637 rules), embedded full WPT corpora: 2,675 IdnaTestV2 rows, 976
  urltestdata rows, percent-encoding rows, and 93 toascii rows.
- **`ae-codec` (57 tests):** PNG grayscale/RGB/indexed/gray+alpha/RGBA at
  1/2/4/8/16-bit including Adam7 interlacing, per-pass filters, `tRNS`,
  `eXIf` orientation extraction/application, and `iCCP` extraction; JPEG
  lossless Huffman (predictors 1–7, point transforms) and 12-bit baseline/
  progressive with Exif orientation and ICC APP2; GIF first-frame decode plus
  animated GIF API (compositing, local/global tables, disposal 0/1/2/3, loop
  metadata); WebP VP8 loop filter/bilinear chroma, VP8L, ALPH filtering,
  ICCP extraction, Exif orientation, and animated WebP API (blending/disposal,
  opt-in ANIM background fill); ICC matrix RGB validation. Limits: APNG frames
  and non-tag Exif payloads not decoded; default `decode_image` returns first
  GIF/WebP frame while animation APIs expose all frames; JPEG rejects CMYK/YCCK
  and arithmetic/hierarchical frames.
- **`ae-text` (193 tests):** composite `glyf` outlines and transforms, `gvar`
  outline interpolation and phantom metric deltas, CFF/CFF2 charstrings
  (INDEX/DICT/FDSelect/subroutines/variation blends), fixed-point Type 2
  arithmetic matching FreeType rounding, legacy `seac` (rejected for CID-keyed
  fonts per spec), predefined Standard/Expert/ExpertSubset charsets and
  encodings, glyph-name APIs, FeatureVariations 1.0/1.1 (including
  `ADD_DEFAULT_LOOKUPS`/condition records), ppem-aware GPOS Device formats 1-3
  and GDEF ligature carets (CaretValue 1/3 with Device/VariationIndex), broad
  GSUB/GPOS lookup coverage, UAX #14 line breaking with CSS tailoring (Unicode
  16 default LB rules), grapheme clusters, bidi, and Thai/Lao/Khmer/Burmese
  dictionaries. Limits: no AAT/color-font tables; CFF `random` deterministic
  per glyph; GDEF CaretValue format 2 skipped; dictionaries curated;
  `shape_text*` defaults `ppem = 0`; opt-in macOS `CoreTextFfi` bridge
  (`coretext_bridge.c`, 365 lines) with pure record codec tests only.
- **`ae-pdf` (19 tests, 0 lint findings):** classic xref tables, incremental
  `/Prev`, PDF 1.5 xref streams (`/W`, `/Index`, bounds), indirect xref
  `/Length`, object streams (`/N`, `/First`) with cycle/limit checks, hybrid
  `/XRefStm`, filter chains (`FlateDecode`/`LZWDecode` with `EarlyChange`/
  `ASCIIHexDecode`/`ASCII85Decode`/`RunLengthDecode`), TIFF predictor 2 and PNG
  predictors 10–15, safe inline image (`BI`/`ID`/`EI`) skipping,
  StandardEncoding/MacRomanEncoding tables with indirect `/Encoding`
  dictionaries, `ToUnicode` CMap `bfchar`/`bfrange`, `/Differences` glyph names,
  direct `/ActualText` replacement, and Form XObject recursion (depth 8,
  shared budget, `/Matrix` ignored). Limits: inline-image pixels and image
  XObjects not decoded, named `/Properties` `/ActualText` not resolved, Type0
  without `ToUnicode` lacks CID/CFF maps, simple fonts without `/Encoding` use
  WinAnsi fallback, no rendering/encryption/linearization, unsupported filters
  (DCT/JPX/CCITTFax/JBIG2/Crypt) typed `Unsupported`.

### Graphics, shell, and platform

- **`ae-gpu` (34 tests):** safe HAL plus portable `Device`, which routes its
  Metal backend through the real native macOS arm64 Metal driver in
  `metal/native.blood` via the 1,724-line `metal_bridge.c` C shim and safe
  `MetalFfi` service (device lifecycle, compute/render pipelines, stage-in
  reflection, shared buffers/textures, transfers, dispatch/render pass, typed
  error paths, explicit release). Live native Metal tests run in-tree.
  `allow_ffi: true` + `needs { ae.gpu.MetalFfi }` propagate through
  `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`.
  T93 adds an opt-in native Linux Vulkan 1.3 bridge (`vulkan_bridge.c`, 2,235
  lines, `VulkanFfi`/`VulkanDevice`): `libvulkan.so.1` dlopen/dlsym,
  device/queue, SPIR-V module, compute pipeline/layout, host-visible buffer,
  dispatch, explicit release, and Rust typed milestone errors for graphics/
  texture/render-pass. Cross-compiled for Linux x86_64/aarch64 and macOS stub
  tests pass; live Linux Vulkan runtime is unverified. Portable `Device` on
  Vulkan still uses `software.blood`; off-macOS Metal returns
  `BackendUnavailable`.
- **`ae-raster` (51 local tests):** T95 removed rectangle snapping and matched
  Rust fractional-edge coverage; `inline.png`, `block.png`, and `flex-grid.png`
  are byte-exact against shell-headless goldens. A scoped `blood test
  crates/ae-raster` graph query reports 127 picked including transitive
  `ae.paint`/`ae.shell`/`ae.testing` tests.
- **`ae-sandbox` (16 tests):** T103 adds opt-in Linux kernel enforcement via
  `sandbox_bridge.c` (833 lines) and `LinuxSandboxFfi`: seccomp-BPF deny-list
  filters (architecture checks, x32 range, EPERM categories, allow baseline)
  and Landlock rulesets (ABI probe, `.NoFilesystem`, `.PartitionReadWrite`),
  with `apply_linux_kernel_sandbox` running Landlock then seccomp. Cross-
  compiled cleanly for Linux x86_64/aarch64; macOS stub tests pass; live
  Linux kernel enforcement unverified. Default Linux path remains
  `PR_SET_NO_NEW_PRIVS` only; namespace isolation stays a policy model.
- **`ae-shell-headless` (172 tests):** T87's snapshot bridge unblocked 10
  previously scripted-blocked integration tests (scripted DOM mutations,
  trusted load events, canvas pixels, shadow roots/forms/stylesheets, dynamic
  inline scripts, `window.onload`). T97 ported serve-stdin/binary CLI cases,
  script `fetch()` through `OpenedLoader`/`NetLoader`, dynamic external classic
  script loading, nested static `iframe`/`object` child viewport rasterization,
  Selection export sync, vendored WPT selection/filters fixtures, network
  page/fetch/redirect/external-resource tests, 100 top-sites cases in 20
  batches plus the daily-driver smoke test, shadow closed-root paint with
  host-side `elementFromPoint` adaptation, and exact byte-equality golden
  tests; `web_animation_paint.blood` was renamed
  `web_animation_paint_tests.blood` and the production workspace loader fixed.
  Remaining gaps (layout-backed geometry/cascade for `font_ready`/`list_image`,
  live external network image, concurrent prefetch, parent-to-child
  `contentWindow`/`contentDocument` mutation and nested-frame `onload`,
  scripted `web_animation`, ignored golden-regenerate helper, `@color-profile`)
  are documented in `crates/ae-shell-headless/PORT_STATUS.md`.
- **`ae-runtime` (232 tests), `ae-embed` (20 tests), `ae-devtools` (11 tests),
  `ae-shell` (46 tests):** T87 added the `RuntimeDomHost`↔realm snapshot bridge
  (`dom_sync.blood`) with shadow-root/canvas/form/stylesheet sync, trusted
  `DOMContentLoaded`/`window load` dispatch, and trusted mouse-event dispatch
  with `clientX`/`clientY`/`preventDefault` honored through `Embed`,
  `ae.devtools.Session`, and interactive shell clicks. `Session.install_dom`
  installs the arena DOM platform. T97 added `script_fetch.blood` host-driven
  `fetch()` work queues, dynamic external classic script sources, Selection
  export sync, bare-identifier `ReferenceError`, and body `onload`. Remaining
  limits are layout-backed script geometry/cascade, stateful host trait
  retention, frame `contentWindow` cross-realm access, full
  WAAPI/custom-element behavior, and arena heap telemetry.
- **`ae-testing` (285 tests):** WPT DOM fixtures run against the arena DOM
  platform and report 18 PASS / 3 FAIL / 2 UNSUPPORTED (only Worker/WebSocket
  absent); corpus `fetch()` remains host-lexical. T97 closed the test262
  module data-map wiring (bytes/text/JSON module preload through the host
  loader) and added cooperative agent-execution/Atomics fallbacks.
- **`xtask` (22 tests), `bindings` (19 tests), `devtools-ui` (7 tests):**
  T99/T104 added the Blood-native `xtask status` audit (workspace membership,
  relative links in `STATUS.md`/`README.md`, and package-attached numeric
  test-count claims against non-skipped source `test "..."` declarations),
  expanded `bindings` interpreter/contract coverage, and expanded
  `devtools-ui` panel renderer tests. T97 fixed the workspace loader so
  `blood run xtask -- status` works; its pure unit tests also pass.
- **`fuzz` (76 tests; 20 seeded targets):** T99/T104 added 13 extended
  parser/codec/network targets beyond the original seven, each with
  deterministic edge tests and a `(seed: u64, mut t: std.Tape)` seeded run.
  `blood test fuzz --fuzz 8` runs all 20 seeded targets for 8 cases each and
  skips 56 non-seeded tests.

### Lint cleanup

- T110/T111/T112 behavior-neutral cleanup passes reduced earlier debt (T112
  cleared `ae-pdf` to 0), while T97/T109/T114 added new code and findings.
  Measured on current main: **1,992 total findings** (`errors=0`, warnings=1,000,
  advice=992; perf 1,654, correctness 183, style 155), with the focused
  T115/T116 lint cleanup still in progress and totals to be refreshed after
  those merges. T111 left `ae-net` at 12 advice-only findings (0 warnings) and
  T110 cleaned `fuzz`/stable crates. Remaining debt is concentrated in
  `ae-js-vm` (1,749), `ae-testing` (87), `ae-shell-headless` (54),
  `ae-runtime` (42), `fuzz` (21), `ae-shell` (14), and `ae-net` (12), with
  `ae-pdf` at 0; categories are dominated by `needless_clone` (1,563),
  `clone_in_loop` (80), `silent_catch` (68), `shadowed_param` (52),
  `empty_catch_swallow` (41), `unwired_export` (41), `unmarked_copy` (37),
  `bool_param_flag` (28), `unused_fails` (18), and `silent_try_discard` (17).
  Remaining items are intentional/justified behavior, fuzz/adapted-test, and
  API-shape findings or deferred clone/style debt tracked in
  [docs/TESTING.md](docs/TESTING.md#lint-status).

### Complete coverage

- Complete crates (53): `ae-a11y`, `ae-agent`, `ae-appkit`, `ae-audio`,
  `ae-base`, `ae-codec`, `ae-codegen`, `ae-compositor`, `ae-css`,
  `ae-devtools`, `ae-dom`, `ae-embed`, `ae-embed-ffi`, `ae-encoding`,
  `ae-extensions`, `ae-gc`, `ae-gpu`, `ae-html`, `ae-ipc`, `ae-ipc-schema`,
  `ae-jit`, `ae-jit-masm`, `ae-js-bytecode`, `ae-js-syntax`, `ae-kernel`,
  `ae-layout`, `ae-net`, `ae-paint`, `ae-pdf`, `ae-raster`, `ae-regex`,
  `ae-render-tree`, `ae-renderer`, `ae-runtime`, `ae-sandbox`, `ae-shader`,
  `ae-shell`, `ae-shell-headless`, `ae-specgen`, `ae-storage`,
  `ae-storage-kv`, `ae-style`, `ae-testing`, `ae-text`, `ae-url`, `ae-wasm`,
  `ae-webgpu`, `ae-webidl`, `ae-webnn`, `ae-webrtc`, `ae-workers`, `ae-xml`,
  `ae-xslt`.
- Partial crate (1): **`ae-js-vm`** — see the runtime section above and
  `crates/ae-js-vm/PORT_STATUS.md`.

### Notable Blood adaptations

- **Arena JavaScript VM and DOM platform:** typed `JsValue` enum and `Vec`
  arenas replace NaN-boxed GC cells and moving GC; no `unsafe`; host
  installers use generic bounds because Blood has no stored trait objects.
  `Realm` still does not retain `DomHost`/`ConsoleHost`/`WebStorageHost`/
  `FetchHost`; in-memory storage and console records live on the realm,
  `fetch` uses a function-pointer handler API, and the runtime uses
  `ae.runtime.dom_sync` snapshot import/export with the arena DOM platform
  instead of retaining the affine `ae.dom.Document`. Weak sweeps clear
  unreachable `WeakRef` targets/invoke cleanup callbacks without reclaiming
  arena cells.
- **GPU HAL and native Metal/Vulkan:** portable `Device` validates through the
  safe HAL and routes its Metal backend to the native macOS arm64 driver via
  `MetalFfi` plus `metal_bridge.c`; the pure-Blood `software.blood` core over
  `ae-shader` IR is kept for the Vulkan portability path and helper tests.
  Capacities are explicit: `allow_ffi: true` grants and
  `provide { ae.gpu.MetalFfi }` roots are wired through `ae-raster`,
  `ae-paint`, `ae-compositor`, `ae-webgpu`, and `ae-shell`. The opt-in Vulkan
  bridge (`VulkanFfi`/`vulkan_bridge.c`) is Linux-only at runtime, cross-
  compiled/unverified against a live driver, and not wired into portable
  `Device` yet.
- **Safe codegen and JIT planners:** `ae-codegen` emits arm64/x86-64 and runs
  leaves through safe byte-stream emulators (no native executable pages);
  `ae-jit` ports planners/safepoints/loop compilers but runtime entry points
  evaluate at Tier 0 with empty telemetry; `ae-wasm` JIT leaves use the safe
  emulator and a deterministic fallback blinding key.
- **FFI bridges:** `ae-appkit` uses `appkit_bridge.c` and the safe `AppKitFfi`
  service for live macOS windows; `ae-gpu` routes Metal through `MetalFfi`
  and adds opt-in `VulkanFfi`; `ae-sandbox` keeps macOS Seatbelt and adds
  opt-in Linux `LinuxSandboxFfi` (seccomp-BPF/Landlock; default path still
  `PR_SET_NO_NEW_PRIVS` only); `ae-net` adds opt-in macOS `KeychainFfi`;
  `ae-text` adds opt-in macOS `CoreTextFfi`; `ae-embed-ffi` exports the C ABI
  with `out_len: *mut u64`; `ae-kernel` isolates sandbox spawn behind the
  `KernelSandbox` service; `bindings` models the binding contract with a
  `Native` service.
- **Clean-room data and codecs:** pure-Blood implementations replace external
  Rust crates for encoding (`ae-encoding`), URL/IDNA/PSL (`ae-url`, Unicode 18
  tables + full embedded corpora), regex (Unicode 17 tables), text/OpenType
  shaping (`ae-text`, CFF/CFF2 fixed-point, composite/gvar, extended GSUB/GPOS,
  FeatureVariations 1.1, Device carets, dictionaries, UAX #14), PNG/JPEG/GIF/
  WebP/ICC (`ae-codec`), PDF (`ae-pdf`, xref/object streams/filters/predictors/
  inline-image skipping/ActualText/encoding tables/fonts/Form XObjects), XML/
  XSLT, shaders, and WebCrypto primitives
  (`ae-storage.crypto`).
- **Ownership and services:** no `Drop` (explicit `close`/`release`/`defer`),
  no `Rc<RefCell<_>>`/`Arc` in application code (owned values, `std.hot` boxes,
  index tokens/callbacks), and explicit `needs`/`provide` service rows for host
  I/O/randomness/FFI (`OsSandbox`, `LinuxSandboxFfi`, `AppKitFfi`,
  `KernelSandbox`, `MetalFfi`, `VulkanFfi`, `KeychainFfi`, `CoreTextFfi`,
  `Native`).
- **Honest host/VM integration:** `ae-runtime` (232 tests), `ae-embed` (20
  tests), `ae-devtools` (11 tests), `ae-shell` (46 tests),
  `ae-shell-headless` (172 tests), and `ae-testing` (285 tests) synchronize
  DOM snapshots, adapt script-dependent tests, and report `ERROR`/`UNSUPPORTED`
  rows rather than fabricating passes; 18 packages carry `PORT_STATUS.md` files
  recording adaptations and gaps (where a package snapshot lags, the measured
  snapshot in [docs/STATUS.md](docs/STATUS.md) is authoritative).
- **Transport and platform gaps documented:** `ae-net` TLS 1.3/X.509/QUIC/
  HTTP-3 are clean-room and unaudited with no external interop, default
  `client_config` structural-only, and remaining gaps (non-macOS/default
  keychain, snapshot revocation with loopback fetch helpers, per-plan TLS
  config/requestorName/response nonce verification, HTTP/2 early data, compact
  QUIC pacing/frame packing, dynamic QPACK push promise path limits, DNS system
  integration/DNSSEC/TSIG/proxy, DoH/DoT connection reuse defaults, DoQ
  0-RTT/retry tokens) recorded in
  [docs/PARITY.md](docs/PARITY.md#networking-ae-net); default Linux sandbox
  enforcement is `PR_SET_NO_NEW_PRIVS` only with opt-in seccomp/Landlock
  cross-compiled/live-unverified; live Linux Vulkan runtime unverified;
  `ae-js-vm` remaining gaps are itemized in
  [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate).

### Verification

- `blood check` — `ok: check` (whole workspace).
- `blood test` — `ok listed=0 picked=4409 executed=4409 passed=4409 failed=0 skipped=3 refused=0`.
- `blood test fuzz --fuzz 8` — picked=20 executed=20 passed=20 failed=0 skipped=56 refused=0 — 20 seeded targets × 8 cases; 56 non-seeded tests skipped in fuzz mode.
- `blood lint --json` — `count=1992 errors=0 warnings=1000 advice=992` (exit 1; measured before T115/T116 lint cleanup merges); intentional/deferred findings documented
  in [docs/TESTING.md](docs/TESTING.md#lint-status).
- Blood toolchain: 0.0.26 (`blood 0.0.26`), pinned in
  [`workspace.blood`](workspace.blood); release identity Blood Engine 0.1.0.
- Rust reference tree untouched; existing Rust working-tree state was left
  as-is. Documentation links/anchors verified with a local checker (relative
  links/anchors all resolve); `CRATE_MAP.md` covers all 58 entries (54 crates
  plus `xtask`, `bindings`, `devtools-ui`, and `fuzz`). The upstream Aux Engine
  repository's README links to this edition.

### Known limitations

- Experimental, pre-alpha; not production software. See
  [docs/SECURITY.md](docs/SECURITY.md).
- The port is not full browser conformance; the test suite is the ported
  unit/integration suite with curated fixture slices and embedded corpora, not
  complete WPT/Test262 runs.
- Cryptography, TLS 1.3, X.509, QUIC, and HTTP/3 are unaudited clean-room
  implementations without external interop verification; JS WebCrypto defaults
  to a deterministic per-realm CSPRNG; seeded deterministic TLS signers are
  unaudited.
- Native Metal routes portable `Device` on macOS arm64 only when an
  `allow_ffi: true` root provides `MetalFfi`; the Vulkan portability path uses
  the pure-Blood software core, and the opt-in native Vulkan bridge is
  cross-compiled but not live-verified on Linux.
- Opt-in Linux seccomp/Landlock bridge is cross-compiled but not live-verified
  on a Linux kernel; default Linux sandbox enforcement remains
  `PR_SET_NO_NEW_PRIVS`.
- Lint debt remains at 1,992 findings (0 errors), deferred to focused
  per-package cleanup; the T115/T116 focused lint cleanup is in progress and
  lint totals will be refreshed after those merges.
- Native Linux verification of Blood Engine is not recorded for this release.

[0.1.0]: https://github.com/robzilla1738/aux-engine
