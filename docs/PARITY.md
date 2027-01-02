# Parity and Known Gaps

Blood Engine 0.1.0 is a source-level port of Aux Engine. It preserves the Rust
reference's crate boundaries, public API naming, constants, error variants, and
ported unit/integration tests, but it is **not** binary-compatible with Rust
and it is **not** full browser conformance. This page gives the honest detail
behind the status labels in [STATUS.md](STATUS.md) and [CRATE_MAP.md](CRATE_MAP.md).

**Parity target: Aux Engine commit `80d9660b` (Dec 24, 2026).** The original
port matched the Dec 14 commit `47e5ce48`. The 80d9660b parity wave merged on
current main covers T149–T243 plus wave-2 gap closures T245–T278. This is a
**parity port in progress, not full parity**; the exact remaining gaps are listed below and in each package
`PORT_STATUS.md`.

The Rust reference also documents engine-wide limits in
[`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md). Those
reference limits carry over unless noted here.

## ae-js-vm: the partial crate

`ae-js-vm` (`ae.js.vm`, 308 tests) is the only crate marked **Partial**. It
replaces Rust's NaN-boxed values and moving GC cells with a typed `JsValue`
enum and `Vec` arenas, and uses explicit `fails` values instead of panics. The
full module map is in
[`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md).

### Implemented

- **Values, objects, classes, modules:** typed `JsValue` arena, symbols and
  symbol-keyed properties, collections/typed arrays/`ArrayBuffer`/`DataView`/
  `Atomics`, classes/private fields/`super`, generators/async functions/async
  generators, Promises with species/subclass construction, Proxy/Reflect
  (invariants, proxy-of-proxy, revoked paths), module graph linking/live
  bindings/TLA/dynamic `import()`/import attributes/JSON-text-bytes modules/
  deferred namespaces/source-phase imports/`import.source`/`import.meta.resolve`.
- **WebAssembly JS API:** validate/compile/instantiate, persistent live
  instances, imported JS function callbacks through resumable host steps,
  Memory/Table/Global/Tag/Exception, externref interning/tables and GC roots,
  start functions calling imported JS, multi-value host-callback arity.
- **WebCrypto, Intl/Temporal:** broad `crypto.subtle` (digest/HMAC/AES-GCM-CBC-
  CTR-KW/HKDF/PBKDF2/ECDSA/ECDH/RSA/Ed25519/X25519, import/export, sign/verify/
  encrypt/decrypt/derive/wrap/unwrap, JWK metadata validation/export);
  `Intl` constructors and `Temporal` basics with named-zone DST subset,
  `DurationFormat`/`RelativeTimeFormat` `formatToParts`, extended `Segmenter`.
- **Browser platform:** `structuredClone`, `URL`/`URLSearchParams`,
  `Event`/`DOMException`, `AbortController`/`AbortSignal`, in-memory Web
  Storage, console capture, timers/rAF, `WeakRef`/`FinalizationRegistry`,
  `Blob`/`File`/Blob URLs, pure-arena streams/`Headers`/`Request`/`Response`/
  `fetch` objects, Web Animations basics, `EventTarget`, `ShadowRealm`.
  T149 adds classic and module Workers (module graphs, `importScripts`,
  `WorkerLocation`, realm-switched timers) and transport GC roots. T153 adds
  explicit mark-and-sweep reclamation of unreachable objects and interned
  strings into reuse free lists and automatic allocation-debt collection at
  interpreter safepoints, now also inside nested interpreter frames when
  ancestor frames are rooted at call boundaries (most native callbacks still
  suppress collection, but `Function.prototype.call`/`apply`, bound functions,
  and Array iteration callbacks explicitly root their state and permit
  collection; plain script calls use heap frames with a 16,384 `MAX_CALL_DEPTH` limit and native re-entry is capped at 128, and the
  `nested calls collect automatically and record peak live cells` and
  `webpack-style bundle callbacks collect and preserve results` tests verify
  nested collection and peak live cells; reclaiming environments too; still not
  a moving/concurrent GC).
  T183 adds Base64, `PromiseRejectionEvent`, `DOMMatrix`, Performance Timeline,
  Screen/postMessage, `requestIdleCallback`, `MessageChannel`/`MessagePort`,
  XHR, Canvas2D/OffscreenCanvas/ImageData/PNG/Path2D, `FontFace`/`FontFaceSet`.
  T192 adds DOM XPath 1.0, `XSLTProcessor` over `ae-xslt`, HTML `<dialog>`/
  table construction/DataTransfer/FileList/marquee/streams, iterable
  FontFaceSet, unhandled rejection events, navigator extras, and in-memory
  W3C IndexedDB 3.0 JS bindings.
- **Arena DOM platform:** Node/Document/Element/Text/Comment/DocumentFragment/
  DocumentType/Attr/ShadowRoot wrappers, selectors, `innerHTML`/`outerHTML`,
  `DOMParser`/`XMLSerializer`, capture/bubble/trusted events, MutationObserver
  microtasks, forms/validation/reset/submission payloads/form state restore,
  CSSOM inline styles/sheets/rules, Range/Selection, canvas 2D, FileReader
  shell, customElements (customized built-ins, form-associated internals,
  scoped registries), shadow roots, `NodeFilter`/`TreeWalker`/`NodeIterator`,
  `DOMRect`/`DOMRectReadOnly`, `Element.animate` style sampling, named window
  props/extras, `Realm.set_layout_handler` queries.
- **T161/T214/T229/T237 fixes and slices:** stack-safety hardening and Array
  `map` length/sparse semantics; clamped `Element.scrollTop`/`scrollLeft` state
  (T214), `Element.scroll`/`scrollTo`/`scrollBy`/`scrollIntoView`, window
  scroll methods, queued/coalesced `scroll` events and persisted offsets
  (T229); exception routing/var env/BigInt/arguments/Array.from/descriptors/
  resizable views (T237). T261/T265 add guarded-region runtime execution and
  telemetry, forced deopt, loop-OSR interpreter hook, VM interrupt latch,
  script-tier execution, and deferred-boundary dispatch. The selected 9-suite
  Test262 scope matches Rust `80d9660b` exactly: tier0 **1,328/1,328**, tier1
  377/1,328, tier2 1,311/1,328, tier3 949/1,328 (unavailable 17/17/173 and
  deoptimized 934/0/206 identical to Rust; see
  [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md)).

### Missing or simplified (documented gaps)

- Without a layout handler, layout-backed reads keep host-bound samples or empty
  defaults; a same-evaluation mutation followed by a layout read observes the
  pre-evaluation host snapshot (no re-entrant host callback).
- `Element.animate`/`listStyleImage` animated computed styles keep the VM
  fallback; `document.fonts.check` is a family/generic availability check
  without glyph-coverage shaping; pseudo-element CSSOM covers only
  `::before`/`::after`. Smooth scroll animation/`scrollend`, scrollbar
  painting, wheel/pointer scroll hit-test routing, and layout/hit-test
  consumption of nested scroll offsets remain gaps.
- Workers are single-threaded cooperative in-process realms (no OS threads),
  though module graphs, `importScripts`, and `WorkerLocation` are implemented;
  WebSocket transport is host-driven with no bundled TCP client.
- Some form/reaction corners remain partial: full custom-element reaction
  timing, IndexedDB connection versionchange blocking/close events and some
  request race/abort corners, and host `ae.storage.IdbServer` wiring
  (`Realm.set_idb_handler` not exposed). IndexedDB JS is in-memory per realm.
- XPath 1.0 variable bindings and exotic axes/functions are simplified;
  XPath/XSLT namespace serialization reconstructs declarations; XSLTProcessor
  does not fetch external documents through a loader. HTML streaming insertion,
  numeric/date/file input extras, `HTMLScriptElement.supports`,
  `HTMLSelectedContentElement`, and window accessor receiver/replaceable
  semantics remain unported.
- Stateful host trait retention (`DomHost`/`ConsoleHost`/`WebStorageHost`/
  `FetchHost`) is replaced by snapshot sync and a stateless function-pointer
  `fetch()` handler; some exotic byte-stream/tee/pipe/autoAllocateChunkSize
  edges remain; XHTML is not streamed.
- Realm crypto CSPRNGs are seeded from system entropy (`std.sys.Random`) at
  realm creation, including isolated ShadowRealm and Worker realms; seeded
  deterministic TLS signers and RSA key-size/exponent limits remain; Intl/Temporal is a
  deterministic English/Western subset with simplified DST gap/overlap
  disambiguation and legacy bound-accessor leniency.
- No native machine-code JIT execution: guarded regions, loop OSR, forced
  deopt, and tiers execute through the safe interpreter/emulator hooks. There
  is no moving compaction or background GC; ShadowRealm host `$262` source-phase
  hooks remain outside `importValue`.
- The curated WPT DOM fixtures report 20 PASS / 3 deliberate FAIL / 0
  UNSUPPORTED (the three FAIL rows are deliberate failure-reporting fixtures);
  `corpus fetch()` stays host-lexical. Full Test262/WPT semantic gaps remain:
  a full tier0 corpus run recorded 42,427/52,336 passed, 9,908 failed, 1
  harness error, and 0 timeouts/crashes on `0c69d1332`; selected 9-suite
  `--gc-stress` passed 1,328/1,328; full tier1–3 corpus runs remain
  unmeasured; other WPT suites are not run.

## JavaScript pipeline beyond the VM

- **`ae-js-syntax`, `ae-js-bytecode` (34/12 tests):** complete parsers and
  bytecode compiler; T186 shares a private-name chain across functions; T218
  derives `Op` `Copy, Eq`. `ae-js-bytecode` still omits one upstream test
  (`a_tree_too_tall_for_the_stack_is_a_compile_error`, no tree-height/compile
  stack probe) and copies private names per function in memory.
- **`ae-jit` (273 tests):** all planners and lowering ports are present (region,
  inline, loop OSR, safepoint, Tier 3, cache, deopt/integer/f64/multi-region/
  peak-return, T186 script-tier/private-chain deltas, T227 negated numeric/
  deferred call+head-env boundaries/guarded own-property/call regions and 17
  deopt/tier2 tests, plus T261/T265 runtime regression tests). The arena VM now
  invokes guarded-region eval/telemetry/forced deopt, loop-OSR interpreter
  hooks, the interrupt latch, and script-tier execution; plans and typed
  refusals remain honest. GC safepoints are real over `ae-gc` with explicit
  `Root.release`. Native machine-code execution remains absent (safe emulator);
  some deferred boundary plans dispatch via the interpreter without entries,
  and exotic/proxy/instanceof/equality guard bails remain.
- **`ae-codegen` (61 tests):** IR, equality saturation, ISLE lowering, T218 full
  Arm64/x86-64 assemblers and safe emulators, CFG IR/compiler/stack maps/deopt
  points, register allocation, constant blinding, Spectre masking, and T186
  unwind-table encoders (DWARF `.eh_frame`, macOS compact unwind, Windows
  `.pdata`/`.xdata`). `PublishedLeaves` validates strict W^X batches and
  executes leaves through the safe ISA emulator; no native executable page is
  mapped or called. Native W^X publication (`mprotect`/`MAP_JIT`/`VirtualAlloc`)
  remains the exact gap.
- **`ae-wasm` (180 tests; upstream 173 plus 7 compatibility/API tests):**
  numeric WebAssembly 3.0 interpreter (validation/execution, fixed SIMD,
  reference types, exceptions, stack switching, memory64, threads atomics, Wasm
  GC struct/i31 storage), T186 unshared-memory wait/atomic and shared memory64
  deltas, resumable host calls and persistent live instances for the JS bridge,
  and T276 `CallSession`/`CallStep`/`HostAbort`/`resume_call`/deferred
  start/tags. Wasm GC opcodes are not executed (arrays decoded/rejected); JIT
  leaves reuse safe emulation with a deterministic fallback blinding key;
  shared-memory wait/notify is modeled for a single agent; uncaught exception
  detail after guest `throw_ref` reports no exn_id.
- **`ae-jit-masm` (2 tests):** same scope as Rust — arm64 threaded-interpreter
  dispatch skeleton; no x86-64 backend and never maps/executes bytes.

## Networking (`ae-net`)

The HTTP/transport stack is clean-room Blood (**503 tests**; see
[`../crates/ae-net/PORT_STATUS.md`](../crates/ae-net/PORT_STATUS.md)):

- **HTTP/1.1:** message model, incremental parser (T190 64 KiB header lines),
  chunked coding, header/body limits, pooled connections, TLS ticket
  harvesting, 0-RTT early-request retry fallback, HTTP/HTTPS/SOCKS5 proxies
  (Basic auth, IPv4/IPv6 CIDR bypass, pool isolation, per-hop redirects,
  dedicated proxy TLS trust, DoT/DoH proxy), 206 partial ranges (T185/T203),
  multipart 206 decomposition, MIME groups/PNG minimization, CSP/CORS security
  fixes.
- **HTTP/2:** clean-room frame codec, HPACK integration, flow control, RFC 9218
  priority, Extended CONNECT, T190 protocol/window/GOAWAY and client upload/
  1xx/retry/address-interleaving fixes, T194 `H2Pool` with connection reuse,
  SAN coalescing/isolation, and 421 retry.
- **HTTP/3/QPACK:** QUIC varints/frame codec, QPACK static/dynamic sessions
  with blocked-stream/capacity backpressure, `h3_protected`/`h3_client` over
  protected QUIC, SETTINGS/GOAWAY/MAX_PUSH_ID/CANCEL_PUSH, server push/push-
  cache, Alt-Svc auto-upgrade/fallback, dynamic QPACK push consumption, and
  `HttpClient.with_http3(true)` loopback/reconnect. T190 adds H3 SETTINGS
  validation fixes.
- **DNS:** wire codec with compression-loop/depth limits and TCP fallback;
  T190 adds SVCB/HTTPS parsing/candidate ordering/cache and Happy Eyeballs v3;
  EDNS(0) OPT helpers with automatic resolver OPT/DO-bit attachment; DoH
  (POST/GET/gzip-deflate/opt-in HTTP/2/opt-in HTTP/3/PSK resumption/proxy), DoT
  (reuse/PSK/proxy), DoQ (address failover), opt-in bounded same-transport
  retry; T194 resolver coalescing and DNS cache.
- **TLS 1.3 / X.509 (T151/T172):** RFC 8446 wire/handshake state machine and
  record protection (AES-128/256-GCM, ChaCha20-Poly1305), X.509 PEM/DER
  validation with roots/name constraints/EKU/CRL/OCSP, OCSP responder
  signature verification/nonce/freshness, IDNA host matching, civil-time
  bounds, RSA-PSS inference/SPKI restrictions, P-521, client auth (Ed25519,
  RSA-PSS, seeded ECDSA), PSK resumption/session tickets/0-RTT, loopback
  OCSP/CRL refresh helpers, opt-in macOS `KeychainFfi`. T151 makes certificate
  issuer verification the default on all product TLS paths. T172 NET-12 adds
  typed certificate error classification, strong-crypto chain checks, CT SCT
  parsing/verification, CRLite cascading Bloom filters, partition-isolated
  session/KX-hint store, certificate exceptions/interstitials, ECH
  config/policy/acceptance, and client-certificate import/resolver selection.
- **NET-08 privacy/cache/cookies (T185/T194/T203/T215):** Clear-Site-Data
  enforcement, persistent HSTS, disk-persistent two-tier cache with hash-named
  entry files, memory byte-budget LRU, deterministic stale-while-revalidate
  queue, cookie disk persistence/same-site/third-party policy, No-Vary-Search
  disk/partial lookup, RFC 9110 byte ranges/206 partial cache, code cache,
  304 revalidation, polled `NetworkService` with shared cookie loader/disk
  hooks, T215 RFC 5861 stale-if-error fallback, bounded SWR queue/telemetry/pump
  auto-drain, per-entry disk index SHA-256 digests, and incomplete partial
  set persistence/promotion. T228 adds Brotli `Content-Encoding: br` (responses
  and raw TLS DoH bodies). T260 adds measured per-hop fetch timing spans
  (`Dns`/`Connect`/`Tls`/`Request`/`ResponseHeaders`/`ResponseBody`) and phase
  traces. T275 adds resolver config/split-horizon fallback, Happy Eyeballs
  racer state machine, `ReactorHandle` queue envelope, per-request TLS override,
  range revalidation, H2 multi-chunk fix, and 1/100 MiB bulk tests.
- **HTTP client helpers:** reputation, user agent, partitions, redirect modes,
  per-stage wall-clock timeouts, H2 header filtering, loopback tests with
  scripted servers, WPT fetch rows, negotiated H3 metrics/push-cache counters,
  and 18 advice-only lint findings.

### Remaining gaps (honest list)

- **Security status:** Blood's `std.crypto`, `ae.storage.crypto`, and the TLS/
  QUIC stack are **unaudited**. External interop evidence remains limited to
  loopback OpenSSL 3.6.3 TLS 1.3/HTTP/1.1 probes (no external QUIC/HTTP/3/DNS
  interop). Deterministic ECDSA/RSA-PSS signers are unaudited.
- **TLS/X.509:** no native keychain outside macOS; default login-keychain path,
  ACL prompts, and non-macOS stores are unverified (`Unavailable`). Revocation
  remains snapshot-based with explicit fetch/refresh helpers (no in-handshake
  fetch, background scheduler, or arbitrary callbacks). Default `client_config`
  is structural-only unless explicit roots/verifier/trust provider are used.
  Key material is not auto-zeroized (explicit helpers). HTTP/2 early data is
  not attempted; HTTP/1.1 0-RTT is limited to `http/1.1` tickets fitting the
  ticket allowance.
- **QUIC/HTTP-3:** compact state machine rather than full RFC 9000/9001/9002
  frame packing/pacing; key rotation is count-based; dynamic QPACK ack
  heuristics remain compact; pushed `:path` extraction decodes static-QPACK
  promises only; no MASQUE/CONNECT-UDP/H3-over-proxy; when a proxy is active
  ALPN `h3` is filtered out. No external interop tests.
- **Proxy/DNS:** no PAC fetching or in-client `PacEvaluator` evaluation; proxy
  auth is Basic-only for HTTP/HTTPS and SOCKS5 no-auth/userpass only (no
  Digest/NTLM/Negotiate); no proxy option for DoQ/plaintext; no proxy TLS
  resumption/0-RTT; no system resolver integration, DNSSEC, TSIG, EDNS
  COOKIE/ECS policy; HTTP/1.1 DoH and default DoT open a new connection per
  query; DoQ has no 0-RTT/resumption/retry tokens; retry is same-transport only;
  EDNS/COOKIE/ECS per-resolution options are limited.
- **Service/reactor model:** T194's `NetworkService` is a polled state machine
  with deterministic tests, not an async background reactor; T275 adds explicit
  deterministic `ReactorHandle`/`ReactorMsg` FIFO queues but still no mio/OS
  reactor thread, cross-thread channels, or mid-socket in-flight cancellation
  within 5 ms. Happy Eyeballs racing is caller-driven because `std.sys.Net`
  exposes only blocking connect; the resolver worker is caller-pumped and
  `NetworkService.resolve_host` performs synchronous misses; `H2Pool` sharing
  remains logical (blocking `HttpClient` sockets are per authority); the
  per-request TLS override does not cover resolver TLS config. T203/T215 disk
  cache writes/eviction/SWR are synchronous and client/service callers must poll
  refreshes (no autonomous background thread or automatic retry/backoff);
  refreshed cookies from service pump auto-drain are not copied back into
  `PartitionState` until the next load sync; stale-if-error fallback does not
  cover range requests; partial disk lookup requires preload; `idb`/fetch async
  streaming/credits/keepalive integration remains absent in shell/runtime/embed
  callers.
- All network tests are loopback/scripted or in-memory; no live external
  network conformance run was made. `ae-net` declares `ae-specgen` for JSON
  tests.

## Graphics and shaders

- **`ae-gpu` (56 tests: 55 macOS-runnable + 1 Linux-only):** safe HAL plus
  portable `Device` routing `BackendKind.Metal` on macOS arm64 to native Metal
  (`metal_bridge.c`, 2,462 lines; `MetalFfi`) and `BackendKind.Vulkan` to
  native Vulkan 1.3 (`vulkan_bridge.c`, 2,302 lines; `VulkanFfi`) on every host
  with typed `BackendUnavailable` off Linux/missing `libvulkan.so.1` (no silent
  software fallback). T141 fixes valid SPIR-V interfaces/merge placement/
  `FragCoord`/matrix/scalar `mix` and contains the Vulkan loader probe. T177
  adds shared-surface/swapchain validation deltas. T188 adds live macOS Metal
  IOSurface shared surfaces (`MetalSharedSurface` create/import/read/write) and
  `MTLSharedEvent` timeline fences with GPU clear/signal and live roundtrip
  tests on this macOS arm64 host. T220 audits the 80d delta. T235 adds the R20a
  GPU raster core (`GpuTarget` retained framebuffer, 12 AOT pipelines on Metal/
  10 compute on Vulkan, strip/quad render passes, glyph atlas, all R20a compute
  pass encoders, live Metal tests); T238 adds unsnapped quad payloads and
  removes unused persistent buffers; T255 adds tight layer bounds, persistent
  glyph-atlas buffer cache, and render-pass wrapper. Earlier T138/T141 Linux
  evidence: live lavapipe compute on x86_64 Ubuntu 24.04 (`[7, 11, 17, 27]`)
  and aarch64 Docker (42), `spirv-val` clean; Linux was not re-run after
  T207/T188/T235/T238/T255; the final wave-2 Linux Docker run passed
  6,445/6,445 (0 failed, 57 skipped, 0 refused); a prior cloud Linux x86_64 VM
  run passed 6,448/6,448 (active Linux verification now uses GitHub-hosted CI
  and E2B Linux). No physical GPU was exercised; non-coherent paths, async fence waits,
  and cross-process IOSurface handoff remain untested; Linux dmabuf and Windows
  D3D12 shared surfaces are typed `BackendUnavailable`; HAL graphics/texture/
  render-pass entries remain typed milestone errors matching Rust; full
  upstream display-list live parity remains open.
- **Capability propagation:** workspace grants `allow_ffi: true` on `ae-gpu`
  through `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`
  with `provide { MetalFfi, VulkanFfi }` at roots. The pure-Blood
  `software.blood` core is a standalone helper module only.
- **`ae-shader` (19 tests):** WGSL/GLSL ES 3.00 parsers/validator, MSL 3.x and
  SPIR-V 1.5 emitters, T141/T177/T220 emission fixes, T235 R20a shader corpus
  validation; compiler/validator only (MSL not compiled/executed in-crate;
  GLSL ES 3.00 vertex/fragment only; in-tree validator).
- **`ae-raster` (91 tests):** CPU scanline/sample rasterizer with analytic
  fractional coverage, R19 compact formats (`Rgba16F`/`Rgba8Premul`), fixed-point
  analytic AA, deterministic fast CPU rasterizer/tiling/SIMD-name profiles, and
  hybrid GPU pipelines; T169/T176 R15 alpha masks, blend modes, backdrop/filter
  lists, clip-path/arcs, border-image, drop-shadow; T181 R16 projected images;
  T200 R17 SVG filter/mask surface primitives; T220 R19/R20a shader corpus;
  T231 analytic SVG coverage helper; T238 `HybridRasterizer` wired to
  `ae.gpu.GpuRasterCore` scene/target path (compute/render passes, layers/filters/
  blurs/backdrop/glyph/image/projected-image, live Metal parity tests,
  shader consolidation). `inline.png`/`block.png`/`flex-grid.png` remain
  byte-exact; no full WPT paint conformance suite. T255 adds tight per-layer
  bounds, persistent GPU glyph-atlas buffer cache, and render-pass fast-path
  wrapper; T278 adds sampled scene pipeline and sprite compositor grouping.
  Remaining gaps: true tile-local culling/occlusion, OS thread pool/CPUID SIMD,
  decoration line command tests, upstream `TextLines`/multi-stop `FillGradient`,
  final live physical-GPU Linux Vulkan evidence (wave-2 lavapipe passed).
- **`ae-paint` (165 tests):** property trees, cached display lists, hit
  testing, box decoration/effects/text lowering, R15 blend modes/masks/
  backdrop/filter lists/clip-path/border-image, R16 3D transform projected
  paint/hit testing, R17 SVG software renderer/filter graphs, T208 R13/R14
  text-shadow/emphasis/autospace/wrap-style/initial-letter/line-clamp wiring,
  T214/T229 nested scrollport translation/persistence, T231 SVG markers/
  feImage/patterns/analytic fill+stroke AA, T239 cloned inline decorations/
  vertical text decoration lowering. Remaining gaps: full SVG
  reference-shadow-tree/SMIL integration, full R16 inline 3D context
  propagation, nested filter fallback, text glyph outlines in the surface
  renderer, `feTile` pass-through, simplified turbulence/lighting, GPU SVG
  surfaces/filter tiling caches, scrollbar/wheel scroll interaction, and no WPT
  paint conformance run.
- **`ae-compositor` (15 tests):** tiling/transforms/clock/frame schedule/
  `present_one_frame` plus T177 `FramePacer` visibility/motion/damage pacer and
  retained `LayerTree`.
- **`ae-webgpu` (20 tests):** WebGPU limits/features/adapter/device/error
  scopes/validators plus WGSL compute validation and optional increment
  dispatch through `ae-gpu`; T270 adds CPU resources/pipelines/bind groups/
  command encoder/render+compute execution and shader cache. Not a W3C WebGPU
  implementation: CPU backend only, single-mip/single-sample/uncompressed
  textures, depth/stencil attachments/resolve targets rejected, one color
  attachment, no MSAA/non-triangle topologies/indirect dispatch/timestamp
  queries, and shader uniform-buffer indexing/storage-texture writes not
  evaluated by the software WGSL interpreter.

## Platform, FFI, and process isolation

- **`ae-appkit` (21 tests):** live macOS window through `appkit_bridge.c`
  (1,175-line C shim) and `AppKitFfi`; T179 rich input/IME/clipboard/trace/patch
  state; T196 surface lifecycle/rich pump and descriptor tests; T263/T266/T273
  full `NSTextInputClient` protocol, `interpretKeyEvents:` plain-key routing,
  clamped substring/screen-rect models, and `Window.set_frame`. Main-thread
  checks; CPU RGBA frame upload; explicit `Window.release`. Live AppKit tests
  are macOS-gated; off macOS `Window.open` returns typed `UnsupportedPlatform`.
  Marked-text-only substring, approximate caret x/width without glyph advances,
  direct `CAMetalLayer`/`IOSurface` presentation, and live WindowServer/system-
  IME smoke stay out of scope.
- **`ae-sandbox` (31 tests):** per-role macOS Seatbelt profiles (renderer/
  decoder/network/storage/gpu/extension-host), scoped-profile validation,
  macOS strict `sandbox_init`; Linux default remains `PR_SET_NO_NEW_PRIVS` only
  with opt-in `LinuxSandboxFfi` (`sandbox_bridge.c`, 1,185 lines) implementing
  seccomp-BPF deny-lists and Landlock rulesets, scoped `SandboxScope`
  directories/environment validation (T159 HOST-04/HOST-05). Earlier T138 live
  aarch64 Docker probes verified seccomp `EPERM` and Landlock apply; x86_64
  seccomp was only exercised under qemu emulation; namespace isolation remains
  a policy model; child fd inheritance passes `AE_IPC_SOURCE_FD` and calls
  `dup2` onto fd 3 inside the child (`adopt_inherited_ipc_fd` /
  `posix_bridge.c`), leaving parent fd 3 untouched.
- **`ae-kernel` (48 tests):** broker, renderer pool, site isolation, OOPIFs,
  v6 Hello/HelloAck/InitRenderer/RendererReady negotiation (T171), view/bulk/
  inbound/trace models, `BrowserKernel` tab sharing, T207 in-process frame
  model/`DecoderService` and frame poisoning, T211 ring book/decoder sandbox
  handshake, T232 `storage_proc` channel adapter over real `ae-ipc` channels
  with IDB batch decode/step/events and durable bucket handle cache, and T241
  `SharedBrowserKernel`/`IsolatedSession.with_browser_kernel` (per-tab process
  references, restart, shutdown), T262 real forked/supervised storage child
  and POSIX descriptor transport, and T277 descriptor-bearing
  `LoadDocumentShm`/`AttachFonts`/`AttachRing`/sealed `BulkCommand` routing.
  Remaining gaps: single-owner `SharedBrowserKernel` not cross-thread safe, no
  live shared-renderer socket reply demux, async spare worker/Condvar pool
  absent, partition service registry/limit_databases absent, no separately
  built `ae-storage-proc` executable/execve/seccomp binary or inherited fd-3
  handshake/SCM_RIGHTS blob pipe, decoder/GPU OS children and binary harnesses
  unported, in-process socket worker still reads plain `recv_v6`, retained ring
  mapping/frame demux absent, window_ui tabs still per-tab kernel.
  `KernelSandbox` separates live OS sandbox spawn from in-process socket worker.
- **`ae-renderer` (28 tests):** sandbox-first renderer handshake loop (v1 and
  v6), split writer, lifecycle commands, bulk/queue hardening (T159/T171),
  fail-closed macOS forbidden-read check, T211 v6 page command routing,
  in-memory frame-ring publication, decoder sandbox handshake. T262 adds real
  POSIX SHM/SCM_RIGHTS descriptor transport; T277 opens sealed `BulkCommand`
  descriptors and wires the realm interrupt latch/cancel. Remaining gaps:
  synchronous single-thread protocol loop with no dedicated reader thread
  (mid-eval cancel needs a future thread), snapshot-inequality mutation
  detection, limited Dom ops fail closed, FontFace ring accounting/unlink
  beyond mapping checks, hover/wheel beyond dispatch, IME composition state.
- **`ae-ipc` (37 tests):** framed Unix-socket channels, inherited fd adoption,
  deadline/partial-frame reads, raw/chunked long messages, v6 reading, T211
  pure in-memory SHM ring/header model, descriptor table, surface handle
  metadata, document-slot decode, damage-row publication/validation. T262 adds
  real POSIX SHM/memfd/seals/`SCM_RIGHTS`/process supervision primitives; T277
  adds sealed bulk commands, `SO_RCVTIMEO`/`SO_SNDTIMEO` socket timeouts, and
  descriptor-owning surface/fence handles. Remaining gaps: macOS shm still
  cannot grow past initial mapping, no combined descriptor+metadata send helper,
  blocking reads rely on per-call deadlines, `RendererWriter` non-owning.
  `ae-ipc-schema` (58 tests): v6 generated IDL codecs/bridge/fixtures plus T223
  full typed `KernelToRendererV6`/`RendererToKernelV6` messages, domain bridge,
  generated codecs and tests (compatibility aliases stay legacy lifecycle
  subset; inverted version ranges checked by bridge validators).
- **`ae-embed-ffi` (17 tests):** exports `aux_engine_abi_version`/
  `aux_engine_eval`; pointer/UTF-8/length validation, fresh realm per eval;
  `out_len` is `MutPtr<u64>` (64-bit ABI match to `size_t *`; generated header
  spells `uint64_t *`). Python cdylib smoke represented by direct symbol calls.
- **`ae-net` Keychain / `ae-text` CoreText:** opt-in bridges (`keychain_bridge.c`
  683 lines; `coretext_bridge.c` 365 lines); committed tests exercise pure
  record/stub paths only; isolated-keychain macOS probe passed outside suite;
  default login keychain unverified; CoreText live tests require caller
  capability/provide.
- **`bindings` (19 tests):** models the C ABI contract; not a compiled
  Swift/Kotlin/Python/TS binding package. **`ae-a11y`:** pure-Blood
  `NSAccessibility` adapter model, no AppKit link.

## Host runtime, shells, embedding, and testing

- **`ae-runtime` (261 tests):** `RuntimeDomHost` implements every `DomHost`
  method, event loop, `WindowProxy`, Web Storage runtime, script preparation,
  document views/hit testing, layout-tree projection, replaced content,
  stylesheets/imports, SVG text/effects; `dom_sync.blood` snapshot bridge,
  trusted `DOMContentLoaded`/`load`, script-fetch queue, nested-frame document
  bridge, `@color-profile` ICC application, synchronous `layout_host.blood`
  handler over host layout snapshots, T173 render hot-box release/idle reftest
  loops, T202 WAAPI alpha color-mix/first-letter splice/template clone/parser-
  ordered scripts, T214/T229 scroll persistence/events/carrier attributes,
  T231 SVG vector collector/SMIL sampler, T239 decoration carrier updates.
  Remaining seams: same-evaluation mutation-then-layout reads, VM
  `Element.animate`/`listStyleImage` fallback, FontCheck without glyph
  shaping, pseudo-element CSSOM beyond `::before`/`::after`, shell animation
  timeline/events, stateful host trait objects, child Window realm/cross-origin
  isolation, SMIL syncbase/keyTimes/repeat/animateMotion/root box projection.
- **`ae-embed` (114 tests):** live-document CDP DOM bridge, SDK, T178/T189 host
  contract v2/v3 (partitions/views/surfaces/frames/input/prompts/downloads,
  navigation coordinator, storage adapters, database thread, broker, storage
  client, module script loading), T224 tick_detailed/CSS animations/SPA/
  history/dynamic scripts/script tiers, T257 all 5 JS persistence tests/shared
  IndexedDB cross-tab upgrades/durable restart/`LocalStorageBackend`, and T268
  opt-in real OS storage child/per-view database transport/external CSS
  invalidation/interrupt/LocationRequested parity. Gaps: same-evaluation layout
  reads, full child Window realm, no headed OS window, transport-agnostic,
  `ABI_VERSION` stays 1/header missing T224 exports, no dedicated `ae-idb-io`
  thread, synchronous `DatabaseThread` drain.
- **`ae-page` (128 tests, 129 declarations; 1 skipped: the manual golden
  helper):** new 80d9660b crate (T155) covering render/scene/frame/cache,
  style/layout/paint/PNG, loaders/subresource cache/progressive events/images,
  interaction probe, settle/frames, color glyphs, phase trace; T212 full
  color-glyph provider, T231 SVG runtime/image integration, T234 WOFF1/WOFF2
  loading through `ae.text` decoders, T239 ten unskipped decoration/clone/
  select/mask-image/selection/animation-throttle tests, and T245–T260 closing
  all dependency skips (Path2D/readyState/numeric Window named access, 11
  async/streaming fetches, login TLS/H2 session pooling/cookie jar, phase
  trace). Remaining limits: synchronous polled fetch host without incremental
  ReadableStream chunks or in-flight socket cancel, SVG text/textPath legacy
  path, SMIL root box animation.
- **`ae-devtools` (20 tests):** CDP/BiDi session plus T193 WebDriver Classic
  HTTP router, BiDi dispatcher/events, HTTP/1.1 and RFC 6455 WebSocket
  transports; T205 shell WebDriver backend. No Perfetto or full CDP.
- **`ae-shell` (237 tests):** interactive browser/chrome/replay/geometry/CLI/
  native pump, T179 input/IME/clipboard/trace/chrome, T196 icons/pages/
  host_page/window_journey/a11y, T201 split helpers/broker/perf-lab/
  PresentBuffer/kernel sharing/viewport planning, T205 WebDriver backend,
  broker HTTP/MIME/ScriptCache, PresentBuffer live patches, perf-lab runner,
  retained scene cache, T213 WebDriver loopback CLI/window flags/context menu/
  find bar/icons/CachedViewport dirty chunks, T233 shared-kernel live tabs/
  retained viewport scene/hit-test/sprite caches/script directives/WebDriver
  HTTP+file fetch, T241 shared-kernel InteractiveBrowser tabs/fixed+sticky scene
  diff/HostPage+AppKit surface lifecycle/attach_cycles/assert_host_clean/
  mid-text IME/WebDriver window states/Wayland smoke plan, T263/T266/T273/T278
  retained command-level ViewportRenderer/scroll-only reuse/tile/sprite
  grouping, AppKit `NSTextInputClient` full protocol/`interpretKeyEvents:`/
  screen rect/plain-key routing, WebDriver durable storage runtime/live bounds,
  Wayland plan, and 31 new upstream tests. Remaining gaps: 60 upstream shell
  test functions unported (large payloads, progressive shell, cpu-waste
  regression, mac input journeys, preview CPU journeys, child authority,
  indexeddb profile, network session, perf/recovery, many tabs, ignored CLI
  WindowServer smokes), contenteditable end-of-text editing, WebDriver virtual
  window fallback, no live WindowServer/system-IME smoke, native Linux Wayland
  smoke platform-gated, live Chrome/WindowServer/Wayland/Linux x86_64 evidence.
- **`ae-shell-headless` (318 tests, 319 declarations; 1 skipped declaration:
  the manual golden helper):** CLI/render/serve, loaders, PNG,
  T87/T97/T125/T129/T137/T143/T144 integration, T191 phase trace/tiers/probe/
  tolerant layout, T204 WebDriver backend/CLI/loopback server, top-sites
  100-app gate, seeded HTTPS integration, T236 unskips r14/bounded hydration +
  navigation/CSSOM/SVG tests, T240 71 ported upstream tests/
  `SharedSubresourceCache`/stylesheet URL bases, and T245–T260 porting all 14
  remaining upstream tests, closing all SVG/CSSOM/phase-trace blockers, and
  adding real 8 MiB-stack 10k-deep rendering. 0 upstream tests remain unported;
  only the manual golden helper is skipped.
- **`ae-testing` (390 tests, 390 passed):** complete harness
  surface (ratchet, Test262, WPT DOM/WASM/HTML5lib/URL selector/perf/
  repeatability/oracle/IPC-fuzz/startup/idlharness, CLI bins); T184 receipt v2/
  replay/WPT server/prelude/memory/startup/runner deltas; T197 perf_lab/
  js_micro/reftest Chrome/replay+raster bench/IDL cache/startup/Test262 VM
  deltas; T207 R03/sandbox renderer tests and `DecoderService` integration; T229
  scroll test active; T242 Test262 VM tier2/variant expectations aligned to
  80d deferred-boundary planner semantics, and T274 real Chrome WebDriver
  session/`measure_chrome_tabs`, live wptserve document/include/cookie bridge,
  and Test262 module OSR evidence. 0 upstream test functions remain unported.
  Remaining gaps: raster_bench fast-config parity, Chrome oracle honest error
  without Chrome, live startup/launch smoke skips without built binaries,
  `run_wptserve`/test_driver stateful hooks limited.
- **`ae-agent` (14 tests):** agent primitives over `ae-a11y`/`ae-storage-kv`;
  no known port-specific gap.
- **`ae-idl` (6 tests):** new 80d9660b interface compiler/parser/validator/
  codegens/CLI with byte-for-byte differential parity; only OS-error suffix and
  symlink-following differences documented in `PORT_STATUS.md`.
- **`ae-storage` / `ae-storage-kv`:** 93 / 38 tests (2 skipped heavy gates;
  40 local declarations for kv). T164 cache quota/OPFS/clone/IdbKey/durable
  partition; T175 IndexedDB server/proto/wire/service bridge (all 20 upstream
  integration tests); T232 `idb_submit`/durable bucket handle cache tests; T158
  durable paged CoW B+tree v2/WAL/blob engine; T264 concurrent shared group
  commit/shared-mutex coalescing, lazy `PinnedSnapshot`/CoW, exact
  `DurableStore.transaction` base reads/bytes, and blob-local snapshot errors.
  Gaps: legacy IndexedDB API retained alongside new server layer, storage
  process is fork-based without a separately built execve/seccomp binary or
  descriptor blob pipes, windowed reads materialized, per-operation bucket lock
  reopening, default materialized `Snapshot`, blind transaction byte hint, no
  SQLite benchmark harness, base-page corruption granularity.
- **`ae-dom` (198 tests):** T217 atoms/indexes/shared attrs/typed `DomDelta`/
  slots/animation bounds/SMIL/CDATA/PI/tables/scroll offsets and T225 canvas
  path fill/stroke/blends/cross-canvas blit/slot revisions (all 33 new upstream
  DOM tests). Remaining gaps: shared `AttrStore` not wired into document flat
  attr spans; `NodeIterator`/`TreeWalker` absent upstream too; explicit
  transition guard release; clock-free animation checks; no cached
  `flat_tree_parent`; linear slot collision storage; no `AnimationBounds`
  alias.
- **`ae-css` (336 tests) / `ae-style` (338 tests):** T219 viewport absolutize
  and COW custom properties/CSSOM transform serialization/cascade/`@scope`
  caches/UA+presentational hints/marker animation. Remaining gaps: font-display/
  unicode-range consumers and layout/runtime consumption of values helpers;
  outer SVG transform presentation attribute not injected into cascade; two
  typed-interner tests unported; generated registry ownership/performance
  caching; T254 migrates `ComputedStyle` to typed `PropertyId` storage across
  style/layout/paint/render-tree/runtime/js-vm/page/shell/headless.

## Fuzz harnesses (`fuzz`)

The workspace `fuzz` package ports all 62 upstream libFuzzer targets at
`80d9660b` and adds 26 Blood-only targets, for **88 targets / 262 tests / 82
seed files** across 42 target seed directories. It is a deterministic/invariant
parity harness, not a libFuzzer replacement:

- All 62 upstream-named targets (`css_parse`, `html_parse`,
  `ipc_schema_decode`, `js_parse`, `url_parse`, `wasm_decode`, generated
  `ipc_*` schema targets, codecs, net, pdf, style, text, storage, webdriver,
  etc.) have Blood entry points mapped in [`../fuzz/README.md`](../fuzz/README.md).
- The 26 Blood-only targets are `jit_diff` (full Tier 0 vs Tier 1 differential
  runner) plus 25 extended parser/codec/network targets: `codec_image_decode`,
  `codec_exif_meta`, `codec_bmp_ico_cmyk_gainmap`, `css_selector_match`,
  `css_shape_parse`, `extensions_manifest_match`, `idl_parse_validate_generate`,
  `ipc_v6_codec`, `net_dns_decode`, `net_http1_h2_decode`,
  `net_mime_cookie_decode`, `net_ocsp_crl_decode`, `net_proxy_decode`,
  `net_quic_h3_decode`, `net_tls_ct_crlite_ech`, `net_tls_x509_decode`,
  `pdf_extract`, `pdf_filter_chain`, `pdf_render_parse`, `regex_linear_heavy`,
  `storage_idb_wire`, `text_color_tables`, `text_font_linebreak`,
  `text_woff_colrv1`, and `webdriver_http_bidi_parse`.
- `blood test fuzz --fuzz 8` runs all 88 seeded targets for 8 cases each and
  skips the 174 non-seeded tests (`picked=88 executed=88 passed=88 failed=0
  skipped=174 refused=0`). The Rust `fuzz/` Cargo workspace remains
  authoritative; see [`../fuzz/README.md`](../fuzz/README.md).

## Clean-room code, data, and codecs

| Crate | What is ported | Honest limits |
| --- | --- | --- |
| `ae-encoding` | Full WHATWG label resolution, BOM sniff, HTML meta prescan, encoding-change algorithm, streaming decoders/encoders for UTF-8/UTF-16, all single-byte encodings, Shift_JIS, EUC-JP, Big5, GBK, gb18030 (two/four-byte ranges, GB18030-2022 overrides), EUC-KR, ISO-2022-JP; tables/vectors from `encoding_rs` 0.8.44; T174 ISO-8859-8 fix and vendored WPT corpus (3,889 rows, same as upstream) | No known WHATWG encoding decoder gap; clean-room implementation is not externally audited |
| `ae-url` | WHATWG URL parser/setters, IPv4/IPv6, IDNA/UTS46, Punycode, PSL, origins, `URLSearchParams`; T174 `parse_query`, doubled-`??` query rules and WPT URLSearchParams rows (78); embedded Unicode 18.0 tables, latest PSL (10,637 rules), embedded corpora (2,675 IdnaTestV2, 976 urltestdata, percent-encoding, 93 toascii) | Corpus snapshots are embedded rather than live WPT runs; no known row failures in embedded corpora |
| `ae-regex` | ECMA-262 parser, prioritized NFA/Pike VM, explicit-stack backtracker, class sets, `v`-mode sets, Unicode 17 tables, T174 linear engine/backtracer and stack-exhaustion guard | Unicode 17.0.0; no known parse/regex gap beyond reference scope; catastrophic-backtracking resistance not formally proven |
| `ae-text` | Face parser (cmap 4/12/14, metrics, glyf/gvar/CFF/CFF2), bidi UAX #9, line break UAX #14, grapheme clusters, GSUB/GPOS/GDEF, dictionaries, builtin fonts, filesystem discovery; T166 font matching/variation/synthetic style/unicode-range/font-display/COLR v1/CPAL/EBDT-CBDT/WOFF1-WOFF2/packed shaping/R14 helpers; T209 COLRv1 variation deltas/clip2/PaintGlyph2, more bitmap formats, CoreText hidden UI fonts; T276 composite CBDT/EBDT PNG components, ClusterGlyphs, zero-copy TTC scan, Borrowed blob | No full AAT tables or SVG-in-OT color fonts; some COLRv1 paint ops and bitmap formats remain approximated; `Cluster.glyphs` remains a Vec; CFF `random` deterministic per glyph; SA dictionaries curated; `shape_text*` defaults `ppem = 0`; CoreText live FFI unverified in committed suite |
| `ae-codec` | PNG/JPEG/GIF/WebP/BMP/ICO/APNG/animated images; Exif metadata; ICC matrix profiles; gain maps/scaling; **full RFC 7932 Brotli decoder with static dictionary/transforms (T210, wired to HTTP br/WOFF2 in T228/T234)**; AVIF/JXL sniff fail-closed | IFD1/thumbnail Exif not traversed; default `decode_image` defaults to first frame while animation APIs expose all; arithmetic/hierarchical JPEG unsupported; AVIF/JXL/JBIG2 payloads not decoded; ICC supports only matrix RGB display profiles; PNG 16-bit scaling keeps high byte |
| `ae-storage` / `ae-storage-kv` | IndexedDB server/proto/wire/service bridge (93 tests), WebCrypto primitives, WebAuthn/FedCM, durable paged CoW B+tree v2/WAL/blob engine (38 active tests, 2 skipped heavy gates); T264 shared group commit/PinnedSnapshot/CoW/exact transaction bytes/blob-local errors | Crypto unaudited; system-entropy-seeded per-realm CSPRNG in JS; legacy IndexedDB API retained; default materialized Snapshot/blind transaction byte hint; transport outside crate |
| `ae-pdf` | Clean-room reader (xref/object/hybrid streams, filters incl. DCT/CCITT, CMaps/Type0/encodings, Form XObjects) plus T163 display-list/software vector renderer, T206 image XObjects/inline-image decoding, clipping enforcement, shadings/patterns; T267/T272 blend modes, soft masks (TR/BC/G/Matte), Separation/DeviceN/Lab, function 0/4 shadings, ShadingType1, patterns, text mode 3/widths, Type0 widths/UseCMap, ICCBased/Indexed bases, DCT Decode, T.6 uncompressed, Type1 encodings (64 tests) | Encryption, linearization, JPX/JBIG2 filters, full CFF/CID fidelity, remote fetch, and full PDF rendering conformance remain open; caps `MAX_PDF_BYTES` 8 MiB and decompressed streams |
| `ae-xml` / `ae-xslt` | Streaming namespace-aware XML 1.0/XHTML parser; XPath 1.0 and XSLT 1.0 over strict tree (paths, predicates, functions, templates, modes, vars, AVTs, copy, sort, keys, `document()` loader); T142 recursion bounds | No XSLT 2.0/XPath 2.0; recursion backstops are explicit limits |
| `ae-shader` | WGSL/GLSL ES 3.00 parsing, validation, MSL 3.x/SPIR-V 1.5 emission, T141/T177 fixes | Compiler/validator only; execution runs through `ae-gpu` |
| `ae-css` / `ae-style` | CSS Syntax, values/colors, animations, selectors, media, containers, counters, timelines, view transitions, CSS Shapes L1; T182 854-property webref registry with honest `CSS.supports`, section48/filter/font/media parser fixes; T208 R13/R14 font/text/style wiring; T219 COW custom properties/CSSOM transform serialization/cascade caches/UA+presentational hints/marker animation/viewport absolutize; T254 typed `PropertyId` `ComputedStyle` migration across style/layout/paint/render-tree/runtime/js-vm/page/shell/headless | Some probe-regression/WPT relative-specificity cases remain skipped/unported; outer SVG transform presentation attribute not injected into cascade; generated registry ownership/performance caching remain gaps |
| `ae-specgen` / `ae-webidl` / `ae-idl` | Spec tables, WebIDL descriptors/DOMJIT, new 80d IDL compiler/parser/validator/codegens/CLI; T221 `[LegacyNoInterfaceObject]`/`[Exposed]` | `ae-idl` has only OS-error-suffix/symlink-following differences; generated outputs are Rust-shaped source |
| `ae-layout` / `ae-paint` / `ae-raster` / `ae-compositor` | Fragment layout, CSS Shapes float exclusion, R16 3D transforms/projected paint, R17 SVG geometry/filter graphs/software renderer, R15 masks/blends/backdrop/filter/clip/border-image, T208 R13/R14 text wiring, T214/T229 scrollport offsets, T231 SVG markers/feImage/patterns/textPath/analytic AA/SMIL/vector integration, T238 R20a GPU raster core wiring, T239 cloned inline/vertical decorations, T254 typed property migration, T255 tight bounds/glyph-atlas cache/render-pass wrapper, T278 sampled scene pipeline/sprite compositor grouping, CPU/GPU rasterizer, pacer/layer tree | Full SVG-in-image/SMIL syncbase/keyTimes/root box, 3D inline context propagation, nested filter fallback, text glyph outlines in surface renderer, full WPT paint conformance, tile-local culling/OS threads/CPUID SIMD, final wave-2 live Linux Vulkan verification, and live physical-GPU coverage remain open; see per-crate `PORT_STATUS.md` |
| `ae-html` / `ae-xml` / `ae-xslt` / `ae-workers` | HTML depth cap/PI iterative serializer, XML strip-text/charrefs/`OutputNode::Removed`, T226 XSLT keys/variables/attribute-sets/namespaces/number/WPT fixtures, workers structured clone/terminate/lifecycle | No XPath 2.0/XSLT 2.0; explicit recursion ceilings; workers are in-process queues/frame clock only, no OS threads/JS realms/display |

## Other reference-scope limits

- **`ae-dom`:** not implemented and not stubbed — `document.all`, manual slot
  assignment, declarative shadow adoption, focus delegation, node iterators,
  `Attr` wrappers, `AbortSignal` listeners, legacy trusted-event aliases,
  JS custom-element `this` construction; no `EditContext`/`execCommand`/
  `designMode`/`NSTextInputClient`. T217/T225 add the audited 80d DOM/canvas
  surface (198 tests) while leaving the shared `AttrStore` integration and
  exact structural notes above open.
- **`ae-extensions`:** does not claim third-party extensions (uBlock Origin,
  1Password, React DevTools, Vimium) load; no declarative-rule count cap.
- **`ae-audio`:** CPU `OfflineAudioContext` graph/quantum renderer and
  `AudioParam` automation; no device output, live AudioNode graph/clock, or
  `cancelAndHoldAtTime`.
- **`ae-webnn`:** CPU tensors up to 4,096 elements/32 nodes, rank up to 8,
  broadcasting, unary/element-wise/softmax/reshape/transpose/rank-2 matmul; no
  CoreML/BNNS/Metal, model formats, or quantized/integer tensors.
- **`ae-webrtc`:** T269 adds SDP fingerprint/mux, STUN integrity/fingerprint,
  ICE check exchange/role conflict, TURN allocation/auth/nonce, DTLS/SRTP/SCTP
  models, and UDP loopback tests; still no external interop, TURN binds an
  in-memory relay model, DTLS is a bounded record/fragment/cookie/Finished
  model, and SCTP congestion/SACK reliability is not modeled.
- **`ae-workers`:** in-process queues/frame clock; not OS threads/JS realms/display.
- **`ae-devtools`:** CDP subset + BiDi + T193 WebDriver Classic/BiDi protocol/
  transport; no Perfetto or full CDP.
- **`ae-gpu`:** native Metal is macOS arm64 only; native Vulkan is Linux-only
  at runtime and verified on lavapipe (T141; not re-run in T188/T235/T238/T255,
  final wave-2 Linux Docker run passed 6,445/6,445); shared surfaces/fences and R20a
  raster-core parity have live macOS evidence only; HAL
  graphics/texture/render-pass entries remain typed milestone errors; full
  upstream display-list live parity remains open.
- **`ae-shell`:** Wayland adapter does not provide a native Linux window; only
  macOS arm64 has a native window path; T241/T263 Wayland smoke plan is a
  tested deterministic helper, native Wayland smoke remains platform-gated;
  60 upstream shell test functions remain unported and no live
  Chrome/WindowServer/system-IME smoke exists.
- **`ae-a11y`:** runs the full pinned static WPT corpus (1,188 rows) through a
  test-local reader; general external WPT harness scripts/dynamic
  `aria-utils.js`/`test_driver` rows and a native `NSAccessibility` adapter are
  unported.
- **`ae-kernel`/`ae-renderer`/`ae-ipc`:** T262/T277 add real POSIX
  SHM/memfd/seals/`SCM_RIGHTS`/process supervision, descriptor-bearing IPC,
  sealed `BulkCommand`, socket timeouts, surface/fence handles, and realm
  interrupt/cancel. Remaining: no separately built execve/seccomp storage
  binary or inherited fd-3 handshake/blob pipe, no decoder/GPU OS children, no
  renderer reader thread (mid-eval cancel needs a future thread), no retained
  kernel ring mapping/FrameReady demux, macOS shm cannot grow past initial
  mapping.
- **Legacy compatibility APIs:** `ae-ipc-schema` compatibility aliases stay on
  the legacy lifecycle subset, `ae-storage` retains the legacy IndexedDB API
  alongside the new server layer, and `ae-embed` keeps `ABI_VERSION` 1 with a
  C header that does not declare the T224 exports.
- **`ae-renderer`/`ae-sandbox`:** default Linux kernel enforcement is
  `PR_SET_NO_NEW_PRIVS` only; opt-in seccomp/Landlock live-probed on aarch64
  Docker; namespace rules remain a policy model.
- **`ae-pdf`:** now includes a software vector renderer, image XObjects, blend
  modes, soft masks, Separation/DeviceN/Lab, function 0/4 shadings,
  ShadingType1, patterns, Type0 widths/UseCMap, ICCBased/Indexed bases, DCT
  Decode, T.6 uncompressed, and Type1 encodings, but still lacks encryption,
  linearization, JPX/JBIG2, full CFF/CID fidelity, and remote fetch.
- **`xtask` (22 tests):** port of Rust xtask CLI + Blood-native `xtask status`
  audit; `verify`/`perf` shell out to Rust Cargo/Node and `ledger` scans Rust
  sources. Use `blood check`/`blood test`/`blood lint` for Blood Engine.
- **`fuzz`:** deterministic totality/invariant + JIT differential across 88
  seeded targets (262 tests, 82 seed files); Rust libFuzzer workspace remains
  authoritative.

## Recommended follow-up order

1. Continue `ae-js-vm` gaps: full tier1–3 Test262 corpus/WPT suites beyond
   the selected 9-suite scope (the selected scope matches Rust tier-for-tier;
   full tier0 result is recorded in CONFORMANCE_80D9660B.md),
   WPT DOM rows, full IndexedDB host wiring, HTML streaming/date/file inputs,
   window accessor semantics, XPath edge cases, smooth scroll/scrollend/
   scrollbar painting, native machine-code JIT execution, and remaining GC
   gaps (automatic collection is still suppressed inside native callbacks and
   there is no moving or concurrent collector).
2. Close shell/headless/embed seams: 60 unported `ae-shell` test functions
   (large payloads, progressive shell, cpu-waste regression, mac input
   journeys, preview CPU journeys, child authority, indexeddb profile, network
   session, perf/recovery, many tabs, ignored CLI WindowServer smokes), live
   Chrome/WindowServer/Wayland evidence, same-evaluation layout reads, child
   Window realm/cross-origin isolation, XHTML streaming, FontCheck glyph
   coverage, stateful fetch/async NetworkService streaming, and
   transport-agnostic embedding.
3. Extend live Linux verification beyond the passed wave-2 Docker Ubuntu 24.04
   arm64 run (6,445/6,445, 0 failed, 57 skipped; pre-wave-2 was 6,105/6,105) and
   a prior cloud Linux x86_64 run (6,448/6,448, 0 failed, 57 skipped); active
   Linux verification now runs on GitHub-hosted CI and E2B Linux, and final
   GitHub Actions Linux arm64 and x86-64 runs each passed 6,508/6,508
   (57 skipped)
   to physical GPU hardware, non-coherent paths, native Windows/macOS shared
   surfaces, and live x86_64 hardware.
4. Harden/interop-test `ae-net`: external QUIC/HTTP/3/DNS/TLS interop, crypto
   audit, non-macOS keychains, revocation auto-refresh, full RFC 9002 pacing,
   dynamic QPACK push paths, PAC evaluation, Digest/NTLM/Negotiate proxy auth,
   MASQUE/CONNECT-UDP, system resolver/DNSSEC/TSIG, mio/OS reactor thread and
   in-flight cancellation, caller-driven Happy Eyeballs racing, resolver
   worker, autonomous background SWR thread/retry backoff, and stale-if-error
   range coverage.
5. Close GPU/WebGPU residuals: final Linux Vulkan evidence for the wave-2
   scene/target path, true tile-local culling/OS thread pool/CPUID SIMD,
   decoration line commands, full upstream display-list live parity, and
   WebGPU CPU-backend limitations (single-mip textures, depth/stencil/MSAA).
6. Close PDF residuals: encryption, linearization, JPX/JBIG2 filters, full
   CFF/CID fidelity, and remote fetch.
7. Close kernel/renderer/ipc residuals: separately built execve/seccomp storage
   binary, inherited fd-3 handshake/SCM_RIGHTS blob pipe, decoder/GPU OS
   children, renderer reader thread, retained ring mapping/FrameReady demux,
   and macOS shm growth.
8. Continue focused `blood lint` cleanup from the current snapshot (0 errors,
   2,896 findings: 259 warnings, 2,637 advice; see
   [TESTING.md](TESTING.md#lint-status)); mechanical `needless_clone`
   (2,268 advice plus 10 warnings), `unwired_export` (138), `unmarked_copy`
   (80), `shadowed_param` (99), `bool_param_flag` (40) dominate.
9. Re-validate clean-room parsers/codecs against pinned corpora where
   feasible and keep `blood test fuzz --fuzz 8` in the loop.

## Current verification context

The macOS arm64 snapshot on the code tree (`0c69d1332`) is
**6,557 picked / 6,557 passed / 0 failed / 8 skipped / 0 refused**
(`picked=6557 executed=4827 passed=6557 failed=0 skipped=8 refused=0
cached=1730`; `blood check` ok; `blood test fuzz --fuzz 8`: 88 seeded targets
passed, 174 skipped; `blood lint --json`: 0 errors, 259 warnings, 2,637 advice
= 2,896 findings; `blood run xtask -- status`: 0 violations). Final GitHub
Actions run `53320817079` passed all six check/test jobs: macOS arm64
6,557/6,557 (8 skipped), Linux arm64 and Linux x86-64 each 6,508/6,508
(57 skipped). Full tier 0 Test262 on `0c69d1332` recorded 42,427/52,336 passed,
9,908 failed, 1 harness error, 0 timeouts/crashes, and the selected 9-suite
tier-0 `--gc-stress` scope passed 1,328/1,328. Earlier Docker Linux evidence:
the wave-2 Linux Docker run on the merged tree passed **6,445/6,445, 0 failed,
57 skipped, 0 refused** (`blood check` ok), with a prior cloud Linux x86_64
VM run passing **6,448/6,448** (see
[CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md); active Linux verification
now uses GitHub-hosted CI and E2B Linux); the pre-wave-2 tree run
passed 6,105/6,105 with 125 skips. Earlier live x86_64
Ubuntu 24.04 evidence (pre-wave) was 4,542/4,542 with 37 skips. See
[STATUS.md](STATUS.md) and [TESTING.md](TESTING.md).

## See also

- [STATUS.md](STATUS.md) — verification snapshot and coverage.
- [CRATE_MAP.md](CRATE_MAP.md) — crate-by-crate mapping and status.
- [ARCHITECTURE.md](ARCHITECTURE.md) — how the adaptations fit together.
- [SECURITY.md](SECURITY.md) — security implications of the gaps above.
- [TESTING.md](TESTING.md) — commands, fuzz harnesses, skips, fixtures, lint.
- [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md) — Test262/WPT records.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release verification flow.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target mapping.
- [`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md) and
  the other 51 package `PORT_STATUS.md` files — primary package-level records.
