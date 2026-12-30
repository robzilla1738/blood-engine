# Changelog

All notable changes to **Blood Engine 0.1.0**, the standalone Blood 0.0.26
edition of Aux Engine under `blood-engine/`. The Rust workspace in the upstream
Aux Engine repository is versioned and documented separately and is untouched by
Blood Engine changes.

## [0.1.0] — 2026-12-30

Initial Blood Engine release: a full-workspace Blood 0.0.26 port of Aux Engine
with the standalone workspace identity **Blood Engine 0.1.0**. Every Blood
package is version `0.1.0`; the workspace pins toolchain **0.0.26** in
[`workspace.blood`](workspace.blood). The renamed/expanded tree is documented
under `blood-engine/`; the Rust reference remains unchanged.

### Added

- Blood workspace (`workspace.blood`) with members `crates/*`, `devtools-ui`,
  `xtask`, `bindings`, `fuzz`, and `cli`, pinned to Blood toolchain **0.0.26**.
- **54 Blood crate packages** under `crates/`, one per Rust workspace crate,
  with matching package names and dotted namespaces (for example `ae-net` →
  `ae.net`, `ae-js-vm` → `ae.js.vm`). 53 crates are complete; `ae-js-vm` is
  partial.
- **Five ancillary packages:** `xtask` (22 tests, including the Blood-native
  `xtask status` workspace/docs integrity audit), `bindings` (19 tests),
  `devtools-ui` (7 tests), the **`fuzz`** package (101 tests; 26 seeded
  targets: 7 original Rust-mirrored targets plus 19 extended Blood-only
  parser/codec/network targets), and **`cli`** (0 tests; root CLI wrapper for
  `ae-shell-headless` with `entry: "cli.headless.main"`).
- Buildable CLI/library entry points (T128): `blood build cli.headless.main -o
  ae-shell-headless` (eval/render/serve CLI), `blood build ae.shell.main -o
  ae-shell` (`eval` and `replay --surface headless --ipc-worker`), and
  `blood build ae.embed.ffi --emit cdylib|staticlib` exporting
  `aux_engine_abi_version`/`aux_engine_eval`. `ae-shell` declares
  `entry: "ae.shell.main"`; `ae.shell.headless.main` remains rejected by the
  Blood 0.0.26 non-root `needs` binary-entry restriction, so `cli.headless.main`
  is the supported headless entry and wraps public `ae.shell.headless.run(args)`.
- Ported unit and integration test suites across the workspace, with vendored
  fixtures under package `testdata/` directories, generated data tables, and
  embedded full corpora in `.blood` files. Totals: 1,003 `.blood` files,
  767,290 lines.
- **T134–T146 improvement wave:** `ae-js-vm` layout-query handler, Function
  constructor, wasm start/arity, ShadowRealm dependencies, FormData/ARIA
  reflection, and Worker/WebSocket interfaces; `ae-net` dedicated proxy TLS
  trust, IPv6 CIDR bypass, DoT proxy, and OpenSSL 3.6.3 loopback interop;
  `ae-codec` full Exif metadata and `ae-text` COLR/CPAL color tables; `ae-pdf`
  named `/Properties` `/ActualText` and `DCTDecode`; `ae-audio` AudioParam
  automation, `ae-webnn` tensor ops, `ae-webrtc` STUN/ICE candidates, and
  `ae-workers` lifecycle helpers; `ae-shader`/`ae-gpu` valid SPIR-V interfaces
  and live Linux lavapipe Vulkan compute; six new fuzz targets (26 seeded);
  `ae-xslt` parser/evaluator depth guard; seeded HTTPS/shell navigation,
  `@color-profile` ICC application, nested-frame `contentWindow`/`onload`
  bridge, synchronous layout host, and embed fetch hooks; and lint cleanup to
  76 intentional findings.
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

### JavaScript runtime (`ae-js-vm`, 220 tests, partial)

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
**WebAssembly JS API** (including `WebAssembly.Tag` tag imports/exports with
stable linked identities, `WebAssembly.Exception`, imported JavaScript function
callbacks through resumable host-call steps, persistent live instances with
start-once/unexported state, exported-only externref table writes, externref
globals/values through a per-realm intern table, and externref `Table` JS
`get`/`set`/`grow`), broad **`crypto.subtle`** (SHA/HMAC/AES-GCM-CBC-CTR-KW/HKDF/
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
module source objects. T124 adds WebAssembly imported JS callbacks via
resumable host-call steps, persistent live instances/start-once, exported-only
externref table writes, `WebAssembly.Exception` construction/materialization,
ShadowRealm `importValue` JSON/text/bytes module data, and `ElementInternals`
ARIA reflection with `formAssociatedCallback`/`formDisabledCallback`.
`ae-wasm` gained resumable host-call suspension (`HostStep`/`HostFunc.suspend`/
`invoke_step`/`resume_step`/`cancel_step`) and persistent live instance support
for this bridge.

T134 adds the `LayoutQuery`/`Realm.set_layout_handler` protocol
(`getBoundingClientRect`/`getClientRects`/`offset*`/`client*`/`scroll*`,
`elementFromPoint`/`elementsFromPoint`, viewport, `getComputedStyle`, and font
availability/ready gating), a real `Function` constructor with Script-goal
`import.meta` `SyntaxError`, WebAssembly start functions that call imported JS
through a hidden resumable export, multi-value `CreateListFromArrayLike` arity
checks, ShadowRealm `importValue` source-phase/non-source dependencies,
`FormData`/`requestSubmit`/`formdata` events, and ARIA string/element-reference
reflection. T145 adds real Worker and WebSocket interfaces: Workers run classic
scripts in isolated in-process arena realms with script-loader/handler hooks,
structured-clone messages, async error/terminate, and Blob URLs; WebSockets
implement the state machine, constants, events, host transport hooks, and
`MessageEvent`/`CloseEvent`/`ErrorEvent`; weak-GC root tracing covers transport
payloads, WebSocket and Blob URL registries, and wasm externref intern seeds.
The curated WPT DOM fixtures now report 20 PASS / 3 deliberate FAIL /
0 UNSUPPORTED (the three FAIL rows are deliberate failure-reporting fixtures
in `reported-failures.html`).

Remaining gaps (see `crates/ae-js-vm/PORT_STATUS.md`): without a layout handler
layout-backed reads keep host-bound samples or empty defaults; a
same-evaluation mutation followed by a layout read observes the pre-evaluation
host snapshot (no re-entrant host callback); `Element.animate`/`listStyleImage`
animated computed styles keep the VM fallback; `document.fonts.check` lacks
glyph-coverage shaping; pseudo-element CSSOM covers only `::before`/`::after`;
Workers are single-threaded cooperative in-process realms (no module worker
scripts, `importScripts`, or `WorkerLocation`); WebSocket transport is
host-driven with no bundled TCP client; externref tracing is not sweeping; full
form submission encodings/`formStateRestoreCallback`/scoped registries and
full custom-element reaction timing remain partial; XHTML is not streamed;
stateful `DomHost`/`ConsoleHost`/`WebStorageHost` trait delivery (snapshot sync
instead), a stateless function-pointer `fetch()` handler, some exotic
byte-stream/tee/pipe edges, deterministic per-realm CSPRNG and storage-limited
RSA key parameters, deterministic English/Western Intl/Temporal subset with
simplified named-zone DST gap/overlap disambiguation and legacy accessor
leniency, weak sweeps not reclaiming arena cells, metadata-only JIT/GC tiering,
and ShadowRealm host `$262` source-phase hooks outside `importValue` remain.
The `ae-testing` test262 module-data wiring closed in T97.

### Transport and networking (`ae-net`, 366 tests)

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
  (RSA-PKCS1/PSS/ECDSA/Ed25519, fail-closed), OCSP requestorName and response
  nonce echo/freshness verification, IDNA/punycode host matching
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
  encoding, and a dedicated gzip/deflate DoH loopback test. T119 adds
  requestorName encoding, response nonce echo/freshness verification,
  `X509RevocationRefreshPlan.with_client_config`, verified fetch/refresh
  helpers, and `ServerConfig` refresh with caller TLS configuration.
- Proxy transports: HTTP proxy (`ProxySettings`, absolute-form HTTP, CONNECT
  tunnels for HTTPS, Basic auth, bypass rules including IPv4 and T135 IPv6 CIDR
  and port wildcards, pool isolation, per-hop redirects, DoH-over-proxy),
  SOCKS5 (`socks5://`/`socks5h://`, no-auth/userpass, CONNECT host/IP, HTTPS
  tunnel, DoH-over-SOCKS5), and HTTPS proxy URLs (TLS to proxy, CONNECT, nested
  TLS 1.3 handshake to target, Basic auth). T135 adds dedicated proxy TLS trust
  (`ProxySettings.tls_config`/`HttpClient.with_proxy_tls_config`, isolated from
  target trust and covered by wrong-pin tests), IPv6 CIDR bypass, and
  `ResolverOptions.dot_proxy` over HTTP/HTTPS/SOCKS5 CONNECT including reused
  DoT connections. All proxy paths are loopback-tested.
- T135 external OpenSSL 3.6.3 loopback interop probes (standalone, outside the
  default suite): Blood client against `openssl s_server` completed TLS 1.3
  with ALPN `http/1.1`, pinned-certificate TLS GET, wrong-pin rejection, and
  TLS 1.2 fail-closed (`TLS alert: protocol_version`); `openssl s_client`
  against a Blood `ServerConnection` reported `Verification: OK`, TLS 1.3,
  `TLS_AES_128_GCM_SHA256`, `rsa_pss_rsae_sha256`, ALPN `http/1.1`, and
  received HTTP 200.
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
  opt-in HTTP/3 over protected QUIC with loopback GET and pinned-config POST,
  PSK resumption (`ResolverOptions.doh_resume`), and proxy routing through
  `ResolverOptions.doh_proxy`; DoT (RFC 7858) with connection-reuse helper and
  T119 PSK resumption (`ResolverOptions.dot_resume`/`resolve_dot_resumed`);
  DoQ (RFC 9250) over protected QUIC with multi-address failover; EDNS(0) OPT
  encode/parse helpers with T119 automatic `ResolverOptions.edns`/
  `edns_do_bit` attachment; bounded resolver retry policy.
- Honest gaps: crypto/TLS/QUIC are unaudited; external interop evidence is
  limited to loopback TLS 1.3/HTTP/1.1 against the local OpenSSL 3.6.3 CLI (no
  external QUIC/HTTP/3/DNS interop); default `client_config` is structural-only;
  no non-macOS keychain and default login-keychain path unverified; no automatic
  key zeroization (explicit helpers only); deterministic signers unaudited;
  revocation snapshot-based with explicit refresh/fetch helpers (no
  in-handshake fetch, background scheduler, or arbitrary callbacks; default
  fetch helpers still use structural TLS checks, while T114/T119 configured
  variants are loopback-tested over pinned/root-trusted HTTPS); HTTP/2 0-RTT
  absent; compact QUIC lacks full RFC 9002 frame packing and an enforced pacing
  scheduler, 0-RTT uses conservative pre-parameter defaults, key rotation is
  count-based, closing before 1-RTT keys omits a long-header close frame;
  HTTP/3 dynamic QPACK encoder ack heuristics remain compact and pushed `:path`
  extraction decodes static-QPACK promises only; no PAC fetching or in-client
  PAC evaluation, proxy auth is Basic only for HTTP/HTTPS proxies and SOCKS5
  supports no-auth/userpass only, no Digest/NTLM/Negotiate proxy auth, no
  DoQ/plaintext resolver proxy, no MASQUE/CONNECT-UDP or HTTP/3-over-proxy, no
  proxy TLS resumption/0-RTT; no system-resolver integration, DNSSEC/TSIG, or
  EDNS COOKIE/ECS policy; HTTP/1.1 DoH and default DoT open a new connection
  per query; DoQ lacks 0-RTT/resumption/retry tokens; retry is opt-in
  same-transport only with no cross-transport fallback; only loopback tests
  exist. `ae-net` carries 12 advice-only lint findings after T111/T126.

### Encoding, URL, codecs, PDF, and text

- **`ae-encoding` (67 tests):** full WHATWG encoder/decoder set including GBK,
  gb18030 (two/four-byte ranges and GB18030-2022 overrides), EUC-KR, and
  ISO-2022-JP with stateful streaming; Big5/Shift_JIS/EUC-JP/single-byte fixes;
  tables and vectors regenerated from `encoding_rs` 0.8.44.
- **`ae-url` (68 tests):** Unicode 18.0 IDNA/NFC tables, latest Public Suffix
  List (10,637 rules), embedded full WPT corpora: 2,675 IdnaTestV2 rows, 976
  urltestdata rows, percent-encoding rows, and 93 toascii rows.
- **`ae-codec` (66 tests):** PNG grayscale/RGB/indexed/gray+alpha/RGBA at
  1/2/4/8/16-bit including Adam7 interlacing, per-pass filters, `tRNS`,
  `eXIf` orientation extraction/application, `iCCP` extraction, and animated
  PNG API (`png_decode_animation`/`PngAnimation`/`PngFrame`, `acTL`/`fcTL`/
  `fdAT` sequence validation, default-image participation, source/over
  blending, disposal none/background/previous, delays/loops/orientation, still
  PNG one-frame animation); JPEG
  lossless Huffman (predictors 1–7, point transforms) and 12-bit baseline/
  progressive with Exif orientation and ICC APP2; GIF first-frame decode plus
  animated GIF API (compositing, local/global tables, disposal 0/1/2/3, loop
  metadata); WebP VP8 loop filter/bilinear chroma, VP8L, ALPH filtering,
  ICCP extraction, Exif orientation, and animated WebP API (blending/disposal,
  opt-in ANIM background fill); ICC matrix RGB validation. T136 adds full
  Exif/TIFF metadata extraction from JPEG, PNG `eXIf`, and WebP EXIF payloads
  (IFD0/Exif/GPS/Interop, all standard TIFF value types, caps/loop protection,
  malformed fail-closed). Limits: IFD1/thumbnail Exif is not traversed and
  unknown TIFF types are skipped; default `decode_image` returns the
  default/first GIF/WebP/APNG frame while animation APIs expose all frames;
  JPEG rejects CMYK/YCCK and arithmetic/hierarchical frames.
- **`ae-text` (199 tests):** composite `glyf` outlines and transforms, `gvar`
  outline interpolation and phantom metric deltas, CFF/CFF2 charstrings
  (INDEX/DICT/FDSelect/subroutines/variation blends), fixed-point Type 2
  arithmetic matching FreeType rounding, legacy `seac` (rejected for CID-keyed
  fonts per spec), predefined Standard/Expert/ExpertSubset charsets and
  encodings, glyph-name APIs, FeatureVariations 1.0/1.1 (including
  `ADD_DEFAULT_LOOKUPS`/condition records), ppem-aware GPOS Device formats 1-3
  and GDEF ligature carets (CaretValue 1-3 with Device/VariationIndex,
  including CaretValue format 2 `glyf` outline point indices), broad
  GSUB/GPOS lookup coverage, UAX #14 line breaking with CSS tailoring (Unicode
  16 default LB rules), grapheme clusters, bidi, and Thai/Lao/Khmer/Burmese
  dictionaries. T136 adds COLR v0 base glyph/layer records and CPAL v0/v1
  palette APIs with malformed-table fail-closed behavior. Limits: no AAT
  tables; COLR v1 paint graphs and CPAL labels are not interpreted; CFF
  `random` deterministic per glyph; CFF/CFF2 outlines have no format 2 caret
  point numbering; dictionaries curated; `shape_text*` defaults `ppem = 0`;
  opt-in macOS `CoreTextFfi` bridge (`coretext_bridge.c`, 365 lines) with pure
  record codec tests only.
- **`ae-pdf` (22 tests, 0 lint findings):** classic xref tables, incremental
  `/Prev`, PDF 1.5 xref streams (`/W`, `/Index`, bounds), indirect xref
  `/Length`, object streams (`/N`, `/First`) with cycle/limit checks, hybrid
  `/XRefStm`, filter chains (`FlateDecode`/`LZWDecode` with `EarlyChange`/
  `ASCIIHexDecode`/`ASCII85Decode`/`RunLengthDecode`), TIFF predictor 2 and PNG
  predictors 10–15, safe inline image (`BI`/`ID`/`EI`) skipping,
  StandardEncoding/MacRomanEncoding tables with indirect `/Encoding`
  dictionaries, `ToUnicode` CMap `bfchar`/`bfrange`, `/Differences` glyph names,
  direct and T138 named `/Properties` `/ActualText` replacement (page and Form
  resources), DCTDecode JPEG decoded via `ae-codec` to canonical RGBA8 with
  text extraction over DCT image XObjects, and Form XObject recursion (depth 8,
  shared budget, `/Matrix` ignored). Limits: inline-image pixels and image
  XObjects are not decoded for text extraction; DCT returns canonical straight
  RGBA8 rather than ColorSpace-specific samples; JPX/CCITTFax/JBIG2/Crypt
  filters remain typed `Unsupported`; Type0 without `ToUnicode` lacks CID/CFF
  maps; simple fonts without `/Encoding` use WinAnsi fallback; Form `/Matrix`
  is ignored; no rendering/encryption/linearization.

### Graphics, shell, and platform

- **`ae-gpu` (38 tests: 37 macOS + 1 Linux-only):** safe HAL plus portable `Device`, which routes its
  Metal backend through the real native macOS arm64 Metal driver in
  `metal/native.blood` via the 1,724-line `metal_bridge.c` C shim and safe
  `MetalFfi` service (device lifecycle, compute/render pipelines, stage-in
  reflection, shared buffers/textures, transfers, dispatch/render pass, typed
  error paths, explicit release). Live native Metal tests run in-tree.
  Native Vulkan 1.3 (`vulkan_bridge.c`, 2,235 lines, `VulkanFfi`/
  `VulkanDevice`): `libvulkan.so.1` dlopen/dlsym, device/queue, SPIR-V module,
  compute pipeline/layout, host-visible buffer, dispatch, explicit release,
  and Rust typed milestone errors for graphics/texture/render-pass.
  Cross-compiled for Linux x86_64/aarch64 and macOS stub tests pass. T141
  emits valid SPIR-V 1.5 interface variables (all statically-used globals
  including helper-call closure), rejects missing interface variables and
  misplaced merge instructions, fixes `FragCoord`, matrix decorations, and
  scalar `mix`, and contains the Vulkan loader probe; the Linux-only in-tree
  test `ae.gpu.live linux vulkan portable device computes via wgsl spirv`
  passes on x86_64 Ubuntu 24.04 lavapipe (returning `[7, 11, 17, 27]`), with
  `spirv-val --target-env vulkan1.2` clean for sample shaders. Live lavapipe
  probes also passed on native aarch64 Docker (native compute returns 42);
  no physical GPU was exercised, non-coherent memory paths were not forced,
  and many live Linux features remain unverified. T118 wires portable
  `Device.new(BackendKind.Vulkan)` to native `VulkanDevice` on every host with
  no silent software fallback (typed `BackendUnavailable` off Linux/missing
  `libvulkan.so.1`); `Metal` and `Device.new_preferred()` remain on the native
  Metal path. `allow_ffi: true` + `needs { ae.gpu.MetalFfi, ae.gpu.VulkanFfi }`
  propagate through `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and
  `ae-shell`, whose roots provide both. `software.blood` is retained only as a
  helper module.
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
  compiled cleanly for Linux x86_64/aarch64; macOS stub tests pass. T138
  records live Linux probes on native aarch64 Docker (seccomp `socket` returns
  `EPERM`; Landlock `.NoFilesystem` and `.PartitionReadWrite` apply) and
  cross-built x86_64/aarch64 probes; x86_64 seccomp was only exercised under
  Docker qemu emulation. Default Linux path remains `PR_SET_NO_NEW_PRIVS`
  only; namespace isolation stays a policy model.
- **`ae-shell-headless` (189 tests plus 1 skipped manual `regenerate_goldens`
  helper; 162/162 active Rust test functions represented):** T87's snapshot
  bridge unblocked 10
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
  T125 ported the six remaining `render.rs` cases (XHTML inline script, inline
  rAF paint, opacity transition/`transitionend`, script-built element list,
  decoration face offsets, 32-frame animation-loop single-cascade invariant),
  the live `https://example.com/` render case, CSS transition/`transitionend`
  dispatch into the realm, linear DOM reconciliation, and OS-TLS entropy
  seeding for document fetch. T129 closed Font Loading, Web Animations, and
  concurrent prefetch: stable per-document `document.fonts` `FontFaceSet`/
  pending `ready` settlement with host layout metric binding and host font
  injection for `font_ready`; easing/property-indexed keyframes/`currentColor`/
  `listStyleImage` cascade sampling and cascade-aware
  `getComputedStyle.listStyleImage` for both `list_image` tests; and bounded
  worker-thread bucket prefetch with per-worker HTTP clients, shared cache
  merge, and `std.sys.Threads` propagation through the public render entry
  points (`render_html`, `render_xhtml`, `render_url`,
  `render_live_document*`) and callers for the concurrent `network_prefetch`
  test. T137/T144 port seeded HTTPS subresources/prefetch/script/document
  fetches and wire the synchronous layout-query handler into runtime/headless
  with host layout snapshots (geometry/offsets/client/scroll/CSSOM styles/hit
  testing/closed-shadow retargeting/viewport/font checks/font-ready), add 6
  runtime layout-host tests, and un-adapt static scripted hit-test/fieldset/
  CSSOM-view/closed-shadow/generated-text cases; T137 adds nested frame
  `contentWindow`/`contentDocument` mutation and parent frame `onload`
  bridging plus `@color-profile` ICC prefetch/parse/application; T143 adds
  seeded shell interactive HTTPS GET/POST and script loading and ae-embed
  script fetch bridge hooks. Remaining gaps: same-evaluation
  mutation-then-layout-read observes the pre-evaluation snapshot (no
  re-entrant host callback); nested-frame `contentWindow` exposes only
  `{document}` (no full child Window realm, navigator/location/events, or
  cross-origin isolation); XHTML is imported and walked rather than streamed;
  scripts using `Element.animate`/`listStyleImage` keep the VM animation
  fallback; FontCheck is a family/generic check without glyph-coverage
  shaping; pseudo-element CSSOM covers only `::before`/`::after`; the skipped
  golden-regenerate helper; and `ae-embed` remains transport-agnostic,
  documented in `crates/ae-shell-headless/PORT_STATUS.md`.
- **`ae-runtime` (239 tests), `ae-embed` (21 tests), `ae-devtools` (11 tests),
  `ae-shell` (46 tests):** T87 added the `RuntimeDomHost`↔realm snapshot bridge
  (`dom_sync.blood`) with shadow-root/canvas/form/stylesheet sync, trusted
  `DOMContentLoaded`/`window load` dispatch, and trusted mouse-event dispatch
  with `clientX`/`clientY`/`preventDefault` honored through `Embed`,
  `ae.devtools.Session`, and interactive shell clicks. `Session.install_dom`
  installs the arena DOM platform. T97 added `script_fetch.blood` host-driven
  `fetch()` work queues, dynamic external classic script sources, Selection
  export sync, bare-identifier `ReferenceError`, and body `onload`. T125 added
  CSS transition/`transitionend` dispatch into the realm, linear DOM
  reconciliation, and OS-TLS entropy seeding for document fetch. T129 adds
  stable `document.fonts` settlement with host font injection, host layout
  metric binding during settlement, animation keyframe/easing and
  `listStyleImage`/`display` cascade sampling exported to the host,
  hit-testing/dom-sync exports, and `std.sys.Threads` propagation through the
  public render entry points and their callers/tests (`cli.headless.main` also
  needs `std.sys.Random`). T137/T143/T144 add the synchronous layout-query
  handler with host layout snapshots, seeded HTTPS subresources and shell
  interactive HTTPS GET/POST/script loading, nested frame
  `contentWindow`/`contentDocument` mutation and parent `onload` bridging,
  `@color-profile` ICC application, and embed script fetch bridge hooks.
  `ae-shell` declares `entry: "ae.shell.main"` and provides both GPU
  capabilities. Remaining limits are same-evaluation mutation-then-layout
  reads, `Element.animate`/`listStyleImage` VM fallback, FontCheck without
  glyph-coverage shaping, pseudo-element CSSOM only `::before`/`::after`,
  XHTML non-streaming, full child Window realm/cross-origin isolation,
  stateful host trait retention, and arena heap telemetry.
- **`ae-testing` (285 tests):** WPT DOM fixtures run against the arena DOM
  platform and report 20 PASS / 3 deliberate FAIL / 0 UNSUPPORTED (the three
  FAIL rows are deliberate failure-reporting fixtures); corpus `fetch()`
  remains host-lexical. T97 closed the test262 module data-map wiring
  (bytes/text/JSON module preload through the host loader) and added
  cooperative agent-execution/Atomics fallbacks.
- **`xtask` (22 tests), `bindings` (19 tests), `devtools-ui` (7 tests), `cli`
  (0 tests):** T99/T104 added the Blood-native `xtask status` audit (workspace
  membership, relative links in `STATUS.md`/`README.md`, and package-attached
  numeric test-count claims against non-skipped source `test "..."`
  declarations), expanded `bindings` interpreter/contract coverage, and
  expanded `devtools-ui` panel renderer tests. T97 fixed the workspace loader
  so `blood run xtask -- status` works; its pure unit tests also pass. T128
  added the root `cli` package (`cli.headless.main`, `headless.blood` calls
  public `ae.shell.headless.run(args)`) so the headless CLI is buildable under
  Blood 0.0.26's non-root `needs` binary-entry restriction; T129 added
  `std.sys.Random` and `std.sys.Threads` to `cli.headless.main`; and declared
  `entry: "ae.shell.main"` on `ae-shell`.
- **`fuzz` (101 tests; 26 seeded targets):** T99/T104 added 13 extended
  parser/codec/network targets beyond the original seven, and T140 added six
  more (`codec_exif_meta`, `text_color_tables`, `net_proxy_decode`,
  `net_dns_decode`, `net_ocsp_crl_decode`, `pdf_filter_chain`), each with
  deterministic edge tests and a `(seed: u64, mut t: std.Tape)` seeded run.
  `blood test fuzz --fuzz 8` runs all 26 seeded targets for 8 cases each and
  skips 75 non-seeded tests.

### Lint cleanup

- T110/T111/T112/T115/T116/T126/T132/T146 behavior-neutral cleanup passes
  removed all mechanical debt (`needless_clone`, `clone_in_loop`,
  `shadowed_param`, `unused_needs`, `unused_fails`, `silent_catch`,
  `while_push_grow`, `swappable_str_params` in private helpers, etc.); T112
  cleared `ae-pdf` to 0. T146 reduced 95 findings to 76 (`Interp.transport_tasks`
  as a `VecDeque`, private `dom_make_event_instance`) with no lint config
  disables. Measured on current main at this snapshot: **76 total findings**
  (`errors=0`, warnings=46, advice=30; correctness 46, style 27, perf 3).
  All 76 are intentional: `unwired_export` (46 warnings: 27 public fuzz target
  entry points, 17 `ae-testing` public harness/utility exports, and 2
  `ae-shell-headless` public wrappers) and public-API advice
  (`bool_param_flag` 19, `swappable_str_params` 5, `unmarked_copy` 3,
  `large_copy_struct` 3). Per package: `fuzz` 27, `ae-testing` 17, `ae-net`
  12, `ae-js-vm` 6, `ae-js-bytecode` 3, `ae-layout` 2, `ae-shell-headless` 2,
  with single advice findings in `ae-css`, `ae-dom`, `ae-js-syntax`,
  `ae-paint`, `ae-runtime`, `ae-storage`, and `ae-wasm`; `ae-pdf`, `ae-gpu`,
  `ae-text`, `ae-codec`, and most others are at 0. See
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
  `MetalFfi` plus `metal_bridge.c`, and its Vulkan backend to native
  `VulkanDevice` via `VulkanFfi` plus `vulkan_bridge.c` on every host with no
  silent software fallback (typed `BackendUnavailable` off Linux/missing
  `libvulkan.so.1`). The pure-Blood `software.blood` core over `ae-shader` IR
  is retained only as a helper module.
  Capabilities are explicit: `allow_ffi: true` grants and
  `provide { ae.gpu.MetalFfi, ae.gpu.VulkanFfi }` roots are wired through
  `ae-raster`, `ae-paint`, `ae-compositor`, `ae-webgpu`, and `ae-shell`. The
  native Vulkan bridge (`VulkanFfi`/`vulkan_bridge.c`) is cross-compiled and
  live-verified for compute on lavapipe (x86_64 Ubuntu 24.04 and native aarch64
  Docker); no physical GPU was exercised, non-coherent paths were not forced,
  and graphics/texture/render-pass entries remain typed milestone errors
  matching Rust.
- **Safe codegen and JIT planners:** `ae-codegen` emits arm64/x86-64 and runs
  leaves through safe byte-stream emulators (no native executable pages);
  `ae-jit` ports planners/safepoints/loop compilers but runtime entry points
  evaluate at Tier 0 with empty telemetry; `ae-wasm` JIT leaves use the safe
  emulator and a deterministic fallback blinding key.
- **FFI bridges:** `ae-appkit` uses `appkit_bridge.c` and the safe `AppKitFfi`
  service for live macOS windows; `ae-gpu` routes Metal through `MetalFfi` and
  Vulkan through `VulkanFfi`; `ae-sandbox` keeps macOS Seatbelt and adds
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
  I/O/randomness/threads/FFI (`std.sys.Threads` with `std.sys.Threads.Live`
  for bounded headless prefetch, `OsSandbox`, `LinuxSandboxFfi`, `AppKitFfi`,
  `KernelSandbox`, `MetalFfi`, `VulkanFfi`, `KeychainFfi`, `CoreTextFfi`,
  `Native`).
- **Honest host/VM integration:** `ae-runtime` (239 tests), `ae-embed` (21
  tests), `ae-devtools` (11 tests), `ae-shell` (46 tests),
  `ae-shell-headless` (189 tests), and `ae-testing` (285 tests) synchronize
  DOM snapshots, adapt script-dependent tests, and report `ERROR`/`UNSUPPORTED`
  rows rather than fabricating passes; 26 packages carry `PORT_STATUS.md` files
  (including `ae-a11y` and `ae-agent` from T122) recording adaptations and gaps
  (where a package snapshot lags, the measured
  snapshot in [docs/STATUS.md](docs/STATUS.md) is authoritative).
- **Transport and platform gaps documented:** `ae-net` TLS 1.3/X.509/QUIC/
  HTTP-3 are clean-room and unaudited with loopback OpenSSL 3.6.3 TLS
  1.3/HTTP/1.1 interop evidence only, default `client_config` structural-only,
  and remaining gaps (non-macOS/default keychain, snapshot revocation without
  auto-refresh, HTTP/2 early data, compact QUIC pacing/frame packing, dynamic
  QPACK push promise path limits, PAC fetching/in-client evaluation, Basic-only
  HTTP/HTTPS proxy auth and SOCKS5 no-auth/userpass, no Digest/NTLM/Negotiate,
  no DoQ/plaintext resolver proxy, MASQUE/CONNECT-UDP/H3-over-proxy, no proxy
  TLS resumption/0-RTT, DNS system integration/DNSSEC/TSIG, DoH/DoT connection
  reuse defaults, DoQ 0-RTT/retry tokens) recorded in
  [docs/PARITY.md](docs/PARITY.md#networking-ae-net); default Linux sandbox
  enforcement is `PR_SET_NO_NEW_PRIVS` only with opt-in seccomp/Landlock
  live-verified on native aarch64 Docker (x86_64 probe under qemu emulation);
  live Linux Vulkan compute verified on lavapipe only (no physical GPU);
  `ae-js-vm` remaining gaps are itemized in
  [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate).

### Verification

- `blood check` — `ok: check` (whole workspace).
- `blood test` — `ok listed=0 picked=4574 executed=4574 passed=4574 failed=0 skipped=5 refused=0` (5 intentional skips: two render-tree timing harnesses, style WPT relative specificity, shell-headless `regenerate_goldens`, and the Linux-only live Vulkan test skipped on macOS).
- `blood test fuzz --fuzz 8` — picked=26 executed=26 passed=26 failed=0 skipped=75 refused=0 — 26 seeded targets × 8 cases; 75 non-seeded tests skipped in fuzz mode.
- `blood lint --json` — `count=76 errors=0 warnings=46 advice=30` (exit 1;
  all intentional public test/fuzz-export and API-shape findings documented
  in [docs/TESTING.md](docs/TESTING.md#lint-status)).
- Linux evidence: a live x86_64 Ubuntu 24.04 full `blood test` on the latest
  merged tree (before the final lint-only T146 and layout `for-else` commits)
  reported 4,542 passed / 0 failed / 37 macOS-only skips / 0 refused; T138
  cross-target Blood builds for x86_64/aarch64 Linux via zig `BLOOD_CC`
  wrappers succeeded (cli, ae-shell with C bridges, sandbox probe), and live
  Docker aarch64 lavapipe Vulkan compute plus seccomp/Landlock probes passed.
- `blood run xtask -- status` — status audit passed: 0 violations (workspace
  membership, relative links in `STATUS.md`/`README.md`, numeric test-count
  claims).
- Buildable entry points verified: `blood build cli.headless.main -o
  ae-shell-headless` (`./ae-shell-headless "1+2"` → `3`, render/serve work),
  `blood build ae.shell.main -o ae-shell` (`eval "1+2"` → `3`, `replay
  --surface headless --ipc-worker` works), and `blood build ae.embed.ffi
  --emit cdylib|staticlib` exports `aux_engine_abi_version`/`aux_engine_eval`;
  `blood build ae.shell.headless.main` is rejected by the non-root `needs`
  binary-entry restriction.
- Blood toolchain: 0.0.26 (`blood 0.0.26`), pinned in
  [`workspace.blood`](workspace.blood); release identity Blood Engine 0.1.0.
- Rust reference tree untouched; existing Rust working-tree state was left
  as-is. Documentation links/anchors verified with a local checker (relative
  links/anchors all resolve); `CRATE_MAP.md` covers all 59 entries (54 crates
  plus `xtask`, `bindings`, `devtools-ui`, `fuzz`, and `cli`). The upstream Aux
  Engine repository's README links to this edition.

### Known limitations

- Experimental, pre-alpha; not production software. See
  [docs/SECURITY.md](docs/SECURITY.md).
- The port is not full browser conformance; the test suite is the ported
  unit/integration suite with curated fixture slices and embedded corpora, not
  complete WPT/Test262 runs.
- Cryptography, TLS 1.3, X.509, QUIC, and HTTP/3 are unaudited clean-room
  implementations; external interop evidence is limited to loopback OpenSSL
  3.6.3 TLS 1.3/HTTP/1.1 probes (no external QUIC/HTTP/3/DNS interop); JS
  WebCrypto defaults to a deterministic per-realm CSPRNG; seeded deterministic
  TLS signers are unaudited.
- Native Metal routes portable `Device` on macOS arm64 only when an
  `allow_ffi: true` root provides `MetalFfi`; portable Vulkan routes to native
  `VulkanDevice` via `VulkanFfi` on every host with typed `BackendUnavailable`
  off Linux/missing `libvulkan.so.1` (no software fallback). Live Linux Vulkan
  compute is verified on lavapipe (x86_64 and aarch64 Docker) only; no
  physical GPU was exercised, non-coherent paths were not forced, and many
  live Linux features remain unverified; `software.blood` is retained only as
  a helper module.
- Opt-in Linux seccomp/Landlock bridge is live-verified on native aarch64
  Docker (seccomp `EPERM`, Landlock apply); x86_64 seccomp was only examined
  under Docker qemu emulation; default Linux sandbox enforcement remains
  `PR_SET_NO_NEW_PRIVS`.
- Lint debt remains at 76 intentional findings (0 errors; 46 warnings,
  30 advice) covering public test/fuzz exports and API-shape advice.
- Native x86_64 Linux verification is recorded for the suite and Vulkan test
  above but not for every feature in this release.

[0.1.0]: https://github.com/robzilla1738/aux-engine
