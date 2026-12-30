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
  embedded full corpora in `.blood` files. Totals: 887 `.blood` files,
  674,898 lines.
- Documentation set under `docs/`:
  [ARCHITECTURE.md](docs/ARCHITECTURE.md), [CRATE_MAP.md](docs/CRATE_MAP.md),
  [STATUS.md](docs/STATUS.md), [PARITY.md](docs/PARITY.md),
  [BUILDING.md](docs/BUILDING.md), [TESTING.md](docs/TESTING.md),
  [PORTING.md](docs/PORTING.md), [CONVENTIONS.md](docs/CONVENTIONS.md),
  [SECURITY.md](docs/SECURITY.md),
  [RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md), and
  [`fuzz/README.md`](fuzz/README.md).
- MIT [`LICENSE`](LICENSE) copied from the repository-root license.

### JavaScript runtime (`ae-js-vm`, 152 tests, partial)

The arena interpreter now implements core values/symbols/collections, typed
arrays/`ArrayBuffer`/`DataView`/`Atomics`, classes/private fields/`super`,
RegExp extensions and prototype symbol methods, `TextEncoder`/`TextDecoder`,
`structuredClone`, `URL`/`URLSearchParams`, `Event`/`DOMException`,
`AbortController`/`AbortSignal`, in-memory Web Storage, console capture,
timers/rAF, Promises, **generators and async functions/async generators**,
**`Proxy`/`Reflect`**, **module graph linking/live bindings/TLA/dynamic
`import()`/import attributes/JSON-text-bytes modules**, the **WebAssembly JS
API**, broad **`crypto.subtle`** (SHA/HMAC/AES-GCM-CBC-CTR-KW/HKDF/PBKDF2/
ECDSA/ECDH/RSA-OAEP-PSS-PKCS1/Ed25519/X25519, raw/JWK/SPKI/PKCS8 import/export,
derive/sign/verify/encrypt/decrypt/wrap/unwrap, `getRandomValues`,
`randomUUID`), **Intl constructors and Temporal basics**, `Array[Symbol.species]`,
`WeakRef`/`FinalizationRegistry`, `Blob`/`File`, and `ShadowRealm`.

Remaining gaps (see `crates/ae-js-vm/PORT_STATUS.md`): async-generator `yield*`
awaiting, Promise species, deferred/source-phase module edge cases and
`import.meta.resolve`, partial Proxy invariants, WebAssembly imported JS
function rejection / per-call instance replay / no non-null `externref` or tag
bridge, deterministic per-realm CSPRNG and AES-KW-only wrap/unwrap, deterministic
English/Western Intl/Temporal subset, no retained storage/console host
callbacks, no-op weak GC, absent streams/fetch and DOM/window/document wrappers,
Web Animations, simplified array edges, metadata-only JIT/GC tiering, and
shared-intrinsics ShadowRealm.

### Transport and networking (`ae-net`, 240 tests)

- Standard TLS 1.3 wire messages and handshake state machine (ClientHello/
  ServerHello/HelloRetryRequest/EncryptedExtensions/Certificate/
  CertificateVerify/Finished), AES-128/256-GCM and ChaCha20-Poly1305 record
  protection, KeyUpdate/alerts/close_notify, X25519/P-256/P-384 key shares,
  RSA-PSS/ECDSA P-256/P-384/P-521/Ed25519 CertificateVerify.
- X.509 DER/PEM parsing and validation with root stores, trust-provider and
  standard PEM bundle loaders, name constraints, EKU, client authentication,
  CRL/OCSP parsing and revocation material, P-521 support, live PSK resumption/
  session tickets and 0-RTT early-data primitives.
- Protected QUIC packet layer (Initial/Handshake/1-RTT, header protection,
  Retry integrity, version negotiation, coalescing, frame codecs, key phase),
  protected state machine (stream limits, RESET_STREAM/STOP_SENDING, path
  validation, anti-amplification, NEW_TOKEN, stateless reset, multi-CID
  dispatch, key rotation, RFC 9002 persistent congestion/ECN response), and
  loopback UDP adapter (`quic_udp.blood`).
- `h3_protected.blood`: RFC 9114 HTTP/3 request/response over protected QUIC
  streams with static QPACK and loopback end-to-end tests.
- Honest gaps: crypto/TLS/QUIC are unaudited and not interop-tested; default
  `client_config` is structural-only; no keychain; OCSP responder signatures
  are not verified; no automatic key zeroization; no QUIC 0-RTT packets,
  server-side migration, outgoing ECN marking, full CID rotation, or complete
  per-path anti-amplification; protected HTTP/3 has no server push/GOAWAY/
  cancellation/dynamic QPACK/`HttpClient` integration; encrypted DNS transports
  remain absent (plaintext DNS only).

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

- **`ae-gpu` (19 tests):** portable safe HAL keeps the pure-Blood
  `software.blood` core over `ae-shader` IR; added native macOS arm64 Metal
  bridge (`metal_bridge.c`, 1,724 lines) and opt-in `MetalDevice` API behind
  `MetalFfi`, with compute/render pipelines, shared buffers/textures, transfers,
  dispatch/render pass, and explicit release. Live path verified in a standalone
  FFI-root workspace on macOS arm64. Portable `Device` remains software because
  downstream `allow_ffi: true` propagation is not wired; native Vulkan absent.
- **`ae-shell-headless` (131 tests):** ported 52 additional static integration
  tests and 3 shadow-render tests; `:has-slotted` matcher fixed in
  `ae-style`/`ae-render-tree`; remaining scripted tests documented in
  `crates/ae-shell-headless/PORT_STATUS.md`.
- `ae-dom`/`ae-render-tree` flattened slot traversal fix without reentrant box
  lease; `ae-runtime` hit-test module load fix; expanded `ae-gpu` and `ae-net`
  status documentation.

### Lint cleanup

- Workspace lint cleanup passes reduced findings from the earlier 4,991
  snapshot to **1,943 total findings** (`errors=0`,
  warnings=885, advice=1,058) across
  `clone_in_loop`, `shadowed_param`, `manual_for_else`, and mechanical lint
  categories. Remaining debt is deferred and tracked in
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

- **Arena JavaScript VM:** typed `JsValue` enum and `Vec` arenas replace
  NaN-boxed GC cells and moving GC; no `unsafe`; host installers use generic
  bounds because Blood has no stored trait objects. `Realm` still does not
  retain `DomHost`/`ConsoleHost`/`WebStorageHost`/`FetchHost`; in-memory storage
  and console records live on the realm, and `heap_stats` reports the fixed
  reservation with zero collection counters.
- **GPU HAL and native Metal:** portable `Device` executes over pure-Blood
  `software.blood`; native Metal is isolated behind `MetalFfi` and requires an
  `allow_ffi: true` program root. `ae-raster`, `ae-paint`, `ae-compositor`, and
  `ae-webgpu` submit through the software HAL unless an embedder opts into the
  native API.
- **Safe codegen and JIT planners:** `ae-codegen` emits arm64/x86-64 and runs
  leaves through safe byte-stream emulators (no native executable pages);
  `ae-jit` ports planners/safepoints/loop compilers but runtime entry points
  evaluate at Tier 0 with empty telemetry; `ae-wasm` JIT leaves use the safe
  emulator and a deterministic fallback blinding key.
- **FFI bridges:** `ae-appkit` uses `appkit_bridge.c` and the safe `AppKitFfi`
  service for live macOS windows; `ae-gpu` uses `metal_bridge.c` behind
  `MetalFfi`; `ae-sandbox` uses the `OsSandbox` extern service with macOS
  Seatbelt and Linux `PR_SET_NO_NEW_PRIVS` only; `ae-embed-ffi` exports the C
  ABI with `out_len: *mut u64`; `ae-kernel` isolates sandbox spawn behind the
  `KernelSandbox` service; `bindings` models the binding contract with a
  `Native` service.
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
- **Honest host/VM integration:** `ae-runtime`, `ae-embed`, `ae-devtools`,
  `ae-shell`, `ae-shell-headless`, and `ae-testing` drive host DOM and snapshot
  APIs directly, adapt script-dependent tests, and report `ERROR`/`UNSUPPORTED`
  rows rather than fabricating passes; eleven packages carry `PORT_STATUS.md`
  files recording adaptations and gaps.
- **Transport and platform gaps documented:** `ae-net` TLS 1.3/X.509/QUIC/
  HTTP-3 are clean-room and unaudited with no external interop, default
  client_config structural-only, and the remaining connection/migration/0-RTT/
  dynamic-QPACK/encrypted-DNS gaps recorded in
  [docs/PARITY.md](docs/PARITY.md#networking-ae-net); Linux sandbox enforcement
  is `PR_SET_NO_NEW_PRIVS` only; native Vulkan is absent; `ae-js-vm` remaining
  gaps are itemized in [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate).

### Verification

- `blood check` — `ok: check` (whole workspace).
- `blood test` — `ok listed=0 picked=4077 executed=4077 passed=4077 failed=0 skipped=3 refused=0`.
- `blood test fuzz --fuzz 8` — picked=7 executed=7 passed=7 failed=0 skipped=24 refused=0 — 7 seeded targets × 8 cases; 24 non-seeded tests skipped in fuzz mode.
- `blood lint --json` — `count=1943 errors=0 warnings=885 advice=1058` (exit 1); deferred debt documented
  in [docs/TESTING.md](docs/TESTING.md#lint-status).
- Blood toolchain: 0.0.26 (`blood 0.0.26`), pinned in
  [`workspace.blood`](workspace.blood); release identity Blood Engine 0.1.0.
- Rust reference tree untouched; existing Rust working-tree state was left
  as-is. Documentation links/anchors verified with an uncommitted local checker;
  `CRATE_MAP.md` covers all 54 crates plus `xtask`, `bindings`, `devtools-ui`,
  and `fuzz`.

### Known limitations

- Experimental, pre-alpha; not production software. See
  [docs/SECURITY.md](docs/SECURITY.md).
- The port is not full browser conformance; the test suite is the ported
  unit/integration suite with curated fixture slices and embedded corpora, not
  complete WPT/Test262 runs.
- Cryptography, TLS 1.3, X.509, QUIC, and HTTP/3 are unaudited clean-room
  implementations without external interop verification; JS WebCrypto defaults
  to a deterministic per-realm CSPRNG.
- Native Metal is opt-in and macOS-only (portable `Device` remains software);
  native Vulkan is absent.
- Lint debt remains at 1,943 findings (0 errors), deferred to
  focused per-package cleanup.
- Native Linux verification of Blood Engine is not recorded for this release.

[0.1.0]: https://github.com/robzilla1738/aux-engine
