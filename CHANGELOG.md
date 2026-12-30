# Changelog

All notable changes to **Blood Engine 0.1.0**, the standalone Blood 0.0.26
edition of Aux Engine under `blood-engine/`. The Rust workspace at the
repository root is versioned and documented separately and is untouched by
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
- **Four ancillary packages:** `xtask` (14 tests), `bindings` (14 tests),
  `devtools-ui` (2 tests), and the new **`fuzz`** package (31 tests, including
  7 seed-parameterized property/fuzz targets) mirroring the Rust fuzz targets
  `css_parse`, `html_parse`, `ipc_schema_decode`, `js_parse`, `url_parse`,
  `wasm_decode`, and `jit_diff`.
- Ported unit and integration test suites across the workspace, with vendored
  fixtures under package `testdata/` directories, generated data tables, and
  embedded full corpora in `.blood` files. Totals: 899 `.blood` files,
  690,881 lines.
- Documentation set under `docs/`:
  [ARCHITECTURE.md](docs/ARCHITECTURE.md), [CRATE_MAP.md](docs/CRATE_MAP.md),
  [STATUS.md](docs/STATUS.md), [PARITY.md](docs/PARITY.md),
  [BUILDING.md](docs/BUILDING.md), [TESTING.md](docs/TESTING.md),
  [PORTING.md](docs/PORTING.md), [CONVENTIONS.md](docs/CONVENTIONS.md),
  [SECURITY.md](docs/SECURITY.md),
  [RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md), and
  [`fuzz/README.md`](fuzz/README.md). The repository-root [`README.md`](../README.md)
  links to this Blood Engine edition.
- MIT [`LICENSE`](LICENSE) copied from the repository-root license.

### JavaScript runtime (`ae-js-vm`, 166 tests, partial)

The arena interpreter implements core values/symbols/collections, typed arrays/
`ArrayBuffer`/`DataView`/`Atomics`, classes/private fields/`super`, RegExp
extensions and prototype symbol methods, `TextEncoder`/`TextDecoder`,
`structuredClone`, `URL`/`URLSearchParams`, `Event`/`DOMException`,
`AbortController`/`AbortSignal`, in-memory Web Storage, console capture,
timers/rAF, Promises with `@@species` and subclass construction, **generators
and async functions/async generators** (async-generator `yield*` awaiting,
iterator close/finally unwinding), **`Proxy`/`Reflect`** with common trap
invariants, **module graph linking/live bindings/TLA/dynamic `import()`/import
attributes/JSON-text-bytes modules/module data maps/`import.meta.resolve`/
deferred and `<module source>` namespaces**, the **WebAssembly JS API**, broad
**`crypto.subtle`** (SHA/HMAC/AES-GCM-CBC-CTR-KW/HKDF/PBKDF2/ECDSA/ECDH/
RSA-OAEP-PSS-PKCS1/Ed25519/X25519, raw/JWK/SPKI/PKCS8 import/export,
derive/sign/verify/encrypt/decrypt/wrap/unwrap including AES-GCM/CBC/CTR/
RSA-OAEP, `getRandomValues`, `randomUUID`, JWK metadata), **Intl constructors
and Temporal basics** with bound accessor getters, `Array[Symbol.species]` and
array copy-with methods, `WeakRef`/`FinalizationRegistry` with explicit
weak-sweep clearing/cleanup, `Blob`/`File`, pure-arena **streams**,
**`Headers`/`Request`/`Response`/`fetch` objects**, Web Animations basics,
`EventTarget`, `window`/`self`/`frames` aliases, and `ShadowRealm`.

Remaining gaps (see `crates/ae-js-vm/PORT_STATUS.md`; its verification line
still records the earlier 152-test checkpoint): native DOM/window/document
wrappers, CSSOM/selection/shadow DOM/forms/canvas/navigation, CSS animation
sampling/interpolation, async-iterator `return()` promise disposal not awaited,
exotic Proxy revocation/descriptor edges, WebAssembly imported JS function
rejection / per-call instance replay / no non-null `externref` or tag bridge,
deterministic per-realm CSPRNG and omitted public/private JWK export metadata,
deterministic English/Western Intl/Temporal subset with legacy accessor
leniency, no retained storage/console/fetch host trait objects, weak sweeps not
reclaiming arena cells, simplified stream byte/BYOB/backpressure, metadata-only
JIT/GC tiering, `eval('import.meta')` SyntaxError, and shared-intrinsics
ShadowRealm.

### Transport and networking (`ae-net`, 262 tests)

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
  (RSA-PKCS1/PSS/ECDSA/Ed25519, fail-closed), IDNA/punycode host matching,
  exact civil calendar-day validity bounds, RSA-PSS parameter inference and
  `id-RSASSA-PSS` SPKI keys, P-521 support, explicit zeroization helpers.
- Live PSK resumption/session-ticket storage over TCP (`TlsTicketStore`,
  `ServerConnection.with_ticket_store`, client ticket APIs, post-handshake
  NewSessionTicket sealed under application keys), 0-RTT early-data key
  schedule, and client-certificate signing with Ed25519, seeded deterministic
  RSA-PSS, and seeded deterministic ECDSA P-256/P-384 (P-521 still requires
  randomness).
- Protected QUIC packet layer (Initial/0-RTT/Handshake/1-RTT, header
  protection, Retry integrity, version negotiation, coalescing, frame codecs,
  CRYPTO reassembly, key phase), protected state machine (stream limits,
  RESET_STREAM/STOP_SENDING, stream priority, proactive MAX_STREAMS, path
  validation, 0-RTT packets with rejection fallback, ECN marking/ACK_ECN/CE
  response, server-endpoint PATH_CHALLENGE on changed source addresses with
  per-path anti-amplification, NEW_TOKEN, stateless reset, multi-CID dispatch,
  active-limit CID rotation, key rotation, RFC 9002 congestion/persistent
  congestion, frame-metadata retransmission ledger), and loopback UDP adapter
  (`quic_udp.blood`).
- HTTP/3 over protected QUIC: control-stream tracker (SETTINGS/GOAWAY/
  MAX_PUSH_ID/CANCEL_PUSH), RESET_STREAM cancellation, stream-state table,
  server push basics and push cancellation, dynamic QPACK sessions with
  blocked-stream/capacity backpressure, legacy static helpers, and
  `HttpClient.with_http3(true)` over UDP loopback with persistent connections,
  POST, multiple requests, GOAWAY drain, automatic reconnect, and
  `NegotiatedProtocol.Http3`/connection counters.
- Honest gaps: crypto/TLS/QUIC are unaudited and not interop-tested; default
  `client_config` is structural-only; no native keychain, live OCSP/CRL fetch,
  or arbitrary revocation callbacks; no automatic key zeroization (explicit
  helpers only); seeded P-521 ECDSA signing still requires randomness; TCP
  wrappers do not emit 0-RTT application records before handshake completion;
  compact QUIC lacks full RFC 9002 per-frame priority/in-flight epoch weighting
  and transport-parameter limit negotiation; HTTP/3 is opt-in (no Alt-Svc), the
  `HttpClient` path lacks dynamic QPACK integration and server-push application
  consumption; encrypted DNS transports remain absent (plaintext DNS only).

### Encoding, URL, codecs, and text

- **`ae-encoding` (67 tests):** full WHATWG encoder/decoder set including GBK,
  gb18030 (two/four-byte ranges and GB18030-2022 overrides), EUC-KR, and
  ISO-2022-JP with stateful streaming; Big5/Shift_JIS/EUC-JP/single-byte fixes;
  tables and vectors regenerated from `encoding_rs` 0.8.44.
- **`ae-url` (68 tests):** Unicode 18.0 IDNA/NFC tables, latest Public Suffix
  List (10,637 rules), embedded full WPT corpora: 2,675 IdnaTestV2 rows, 976
  urltestdata rows, percent-encoding rows, and 93 toascii rows.
- **`ae-codec` (41 tests):** WebP VP8 loop filter and bilinear chroma upsampling,
  ALPH raw/lossless with none/horizontal/vertical/gradient filtering, extended
  images and first-frame animation; JPEG lossless Huffman (predictors 1–7,
  point transforms) and 12-bit baseline/progressive; composite/ICC paths.
  Limits: PNG rejects interlace/unsupported depths; JPEG rejects CMYK/YCCK and
  arithmetic/hierarchical frames; WebP extended profiles/Exif orientation are
  not applied; animated GIF/WebP return only the first frame.
- **`ae-text` (163 tests):** composite `glyf` outlines and transforms, `gvar`
  outline interpolation and phantom metric deltas, CFF/CFF2 charstrings
  (INDEX/DICT/FDSelect/subroutines/variation blends), extended GSUB/GPOS lookup
  coverage (reverse chaining, cursive, mark-to-ligature/mark, contextual/
  chaining positioning, feature variations, VariationIndex/device adjustments,
  lookup flags), UAX #14 line breaking with CSS tailoring (Unicode 16 default
  LB rules), grapheme clusters, bidi. Limits: no AAT/color-font tables, no
  CoreText-backed discovery.

### Graphics, shell, and platform

- **`ae-gpu` (24 tests):** safe HAL plus portable `Device`, which routes its
  Metal backend through the real native macOS arm64 Metal driver in
  `metal/native.blood` via the 1,724-line `metal_bridge.c` C shim and safe
  `MetalFfi` service (device lifecycle, compute/render pipelines, stage-in
  reflection, shared buffers/textures, transfers, dispatch/render pass, typed
  error paths, explicit release). Live native Metal tests run in-tree.
  `allow_ffi: true` + `needs { ae.gpu.MetalFfi }` are propagated through
  `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`, whose
  tests/`main` provide `MetalFfi`. The pure-Blood `software.blood` core over
  `ae-shader` IR remains for the Vulkan portability path and pure helper tests;
  native Vulkan FFI is absent (`vulkan/mod.blood` keeps typed milestone errors
  and software compute). Off macOS, `BackendKind.Metal` returns
  `BackendUnavailable`.
- **`ae-shell-headless` (131 tests):** ported static/shadow/golden/host-adapted
  integration tests; `:has-slotted` matcher fixed in
  `ae-style`/`ae-render-tree`; remaining scripted tests documented in
  `crates/ae-shell-headless/PORT_STATUS.md`.
- `ae-dom`/`ae-render-tree` flattened slot traversal fix without reentrant box
  lease; `ae-runtime` hit-test module load fix; expanded `ae-gpu` and `ae-net`
  status documentation.

### Lint cleanup

- Workspace lint cleanup passes cleared `clone_in_loop` copies,
  `shadowed_param`/`manual_for_else` findings, and mechanical clone/style
  findings across safe non-network crates (down from the earlier 4,991
  snapshot), while recent `ae-js-vm`/`ae-net` feature code added suggestions.
  The current snapshot is **2,099 total findings** (`errors=0`, warnings=881,
  advice=1,218; perf 1,708, correctness 231, style 160), concentrated in
  `ae-js-vm` (1,345) and `ae-net` (587). Remaining items are intentional/
  justified behavior, fuzz/adapted-test, and API-shape findings or deferred
  clone/style debt tracked in [docs/TESTING.md](docs/TESTING.md#lint-status).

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

- **Arena JavaScript VM:** typed `JsValue` enum and `Vec` arenas replace
  NaN-boxed GC cells and moving GC; no `unsafe`; host installers use generic
  bounds because Blood has no stored trait objects. `Realm` still does not
  retain `DomHost`/`ConsoleHost`/`WebStorageHost`/`FetchHost`; in-memory storage
  and console records live on the realm, `fetch` uses a function-pointer handler
  API, and weak sweeps clear unreachable `WeakRef` targets/invoke cleanup
  callbacks without reclaiming arena cells. Pure-arena streams, fetch objects,
  `EventTarget`, Web Animations basics, and `window`/`self`/`frames` aliases do
  not replace native DOM wrappers.
- **GPU HAL and native Metal:** portable `Device` validates through the safe HAL
  and routes its Metal backend to the native macOS arm64 driver via `MetalFfi`
  plus `metal_bridge.c`; the pure-Blood `software.blood` core over `ae-shader`
  IR is kept for the Vulkan portability path and helper tests. Capacities are
  explicit: `allow_ffi: true` grants and `provide { ae.gpu.MetalFfi }` roots are
  wired through `ae-raster`, `ae-paint`, `ae-compositor`, `ae-webgpu`, and
  `ae-shell`; native Vulkan FFI is absent.
- **Safe codegen and JIT planners:** `ae-codegen` emits arm64/x86-64 and runs
  leaves through safe byte-stream emulators (no native executable pages);
  `ae-jit` ports planners/safepoints/loop compilers but runtime entry points
  evaluate at Tier 0 with empty telemetry; `ae-wasm` JIT leaves use the safe
  emulator and a deterministic fallback blinding key.
- **FFI bridges:** `ae-appkit` uses `appkit_bridge.c` and the safe `AppKitFfi`
  service for live macOS windows; `ae-gpu` routes portable `Device` Metal calls
  (and the explicit `MetalDevice` API) through `metal_bridge.c` behind
  `MetalFfi`, with `allow_ffi: true` edges in `ae-raster`/`ae-compositor`/
  `ae-webgpu`/`ae-paint`/`ae-shell`; `ae-sandbox` uses the `OsSandbox` extern
  service with macOS Seatbelt and Linux `PR_SET_NO_NEW_PRIVS` only;
  `ae-embed-ffi` exports the C ABI with `out_len: *mut u64`; `ae-kernel`
  isolates sandbox spawn behind the `KernelSandbox` service; `bindings` models
  the binding contract with a `Native` service.
- **Clean-room data and codecs:** pure-Blood implementations replace external
  Rust crates for encoding (`ae-encoding`), URL/IDNA/PSL (`ae-url`, Unicode 18
  tables + full embedded corpora), regex (Unicode 17 tables), text/OpenType
  shaping (`ae-text`, CFF/CFF2, composite/gvar, extended GSUB/GPOS, UAX #14),
  PNG/JPEG/GIF/WebP/ICC (`ae-codec`), PDF (`ae-pdf`), XML/XSLT, shaders, and
  WebCrypto primitives (`ae-storage.crypto`).
- **Ownership and services:** no `Drop` (explicit `close`/`release`/`defer`),
  no `Rc<RefCell<_>>`/`Arc` in application code (owned values, `std.hot` boxes,
  index tokens/callbacks), and explicit `needs`/`provide` service rows for host
  I/O/randomness/FFI (`OsSandbox`, `AppKitFfi`, `KernelSandbox`, `MetalFfi`,
  `Native`).
- **Honest host/VM integration:** `ae-runtime` (224 tests), `ae-embed`,
  `ae-devtools`, `ae-shell`, `ae-shell-headless`, and `ae-testing` (284 tests)
  drive host DOM and snapshot APIs directly, adapt script-dependent tests, and
  report `ERROR`/`UNSUPPORTED` rows rather than fabricating passes; eleven
  packages carry `PORT_STATUS.md` files recording adaptations and gaps (some
  verification snapshots predate this refresh, as noted in
  [docs/STATUS.md](docs/STATUS.md)).
- **Transport and platform gaps documented:** `ae-net` TLS 1.3/X.509/QUIC/
  HTTP-3 are clean-room and unaudited with no external interop, default
  client_config structural-only, and remaining gaps (native keychain, live
  OCSP/CRL fetch/arbitrary revocation callbacks, seeded P-521 signing, TCP 0-RTT
  application records, RFC 9002 per-frame priority/epoch weighting, transport-
  parameter limit negotiation, Alt-Svc/dynamic QPACK/push consumption in
  `HttpClient`, encrypted DNS) recorded in
  [docs/PARITY.md](docs/PARITY.md#networking-ae-net); Linux sandbox enforcement
  is `PR_SET_NO_NEW_PRIVS` only; native Vulkan is absent; `ae-js-vm` remaining
  gaps are itemized in [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate).

### Verification

- `blood check` — `ok: check` (whole workspace).
- `blood test` — `ok listed=0 picked=4118 executed=4118 passed=4118 failed=0 skipped=3 refused=0`.
- `blood test fuzz --fuzz 8` — picked=7 executed=7 passed=7 failed=0 skipped=24 refused=0 — 7 seeded targets × 8 cases; 24 non-seeded tests skipped in fuzz mode.
- `blood lint --json` — `count=2099 errors=0 warnings=881 advice=1218` (exit 1); intentional/deferred findings documented
  in [docs/TESTING.md](docs/TESTING.md#lint-status).
- Blood toolchain: 0.0.26 (`blood 0.0.26`), pinned in
  [`workspace.blood`](workspace.blood); release identity Blood Engine 0.1.0.
- Rust reference tree untouched; existing Rust working-tree state was left
  as-is. Documentation links/anchors verified with a local checker (190+
  relative links/anchors all resolve); `CRATE_MAP.md` covers all 58 entries
  (54 crates plus `xtask`, `bindings`, `devtools-ui`, and `fuzz`). The
  repository-root README links to this edition.

### Known limitations

- Experimental, pre-alpha; not production software. See
  [docs/SECURITY.md](docs/SECURITY.md).
- The port is not full browser conformance; the test suite is the ported
  unit/integration suite with curated fixture slices and embedded corpora, not
  complete WPT/Test262 runs.
- Cryptography, TLS 1.3, X.509, QUIC, and HTTP/3 are unaudited clean-room
  implementations without external interop verification; JS WebCrypto defaults
  to a deterministic per-realm CSPRNG.
- Native Metal routes portable `Device` on macOS arm64 only when an
  `allow_ffi: true` root provides `MetalFfi`; the Vulkan portability path uses
  the pure-Blood software core and native Vulkan is absent.
- Lint debt remains at 2,099 findings (0 errors), deferred to focused
  per-package cleanup.
- Native Linux verification of Blood Engine is not recorded for this release.

[0.1.0]: https://github.com/robzilla1738/aux-engine
