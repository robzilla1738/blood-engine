# Parity and Known Gaps

Blood Engine 0.1.0 is a source-level port of Aux Engine. It preserves the Rust
reference's crate boundaries, public API naming, constants, error variants, and
ported unit/integration tests, but it is **not** binary-compatible with Rust
and it is **not** full browser conformance. This page gives the honest detail
behind the status labels in [STATUS.md](STATUS.md) and [CRATE_MAP.md](CRATE_MAP.md).

The Rust reference also documents engine-wide limits in
[`../../docs/STATUS.md`](../../docs/STATUS.md) (for example, no native Linux
ARM64 verification, pending conformance runs, and open roadmap nodes). Those
reference limits carry over unless noted here.

## ae-js-vm: the partial crate

`ae-js-vm` (`ae.js.vm`, 166 tests) is the only crate marked **Partial**. It
replaces Rust's NaN-boxed values and moving GC cells with a typed `JsValue`
enum and `Vec` arenas, and uses explicit `fails` values instead of panics. The
full module map is in
[`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md); that
file's verification snapshot still records the earlier 152-test checkpoint,
while the current tree runs 166 tests.

### Implemented (arena interpreter and extensions)

- **Arena values and symbols:** real Symbol primitives, descriptions,
  `Symbol.for`/`Symbol.keyFor`, well-known symbols (`iterator`, `asyncIterator`,
  `toStringTag`, `toPrimitive`, `species`, `hasInstance`, `isConcatSpreadable`,
  `match`, `matchAll`, `replace`, `search`, `split`, `disposables`),
  symbol-keyed properties via encoded internal keys,
  `Object.getOwnPropertySymbols`, symbol-skipping keys/JSON, boxed Symbol
  unwrapping, implicit Symbol-to-string TypeError.
- **Objects, functions, scopes, closures, classes:** class fields, private
  names/methods and brand checks, `super()`/`super.prop`, computed static keys,
  `RunInitializers`, local `var` bindings that do not leak to global, exception
  unwinding, BigInt equality.
- **Builtins and collections:** `Map`/`Set`/`WeakMap`/`WeakSet` with live
  iterators, `getOrInsert`/`getOrInsertComputed`, live `forEach`; array/string
  iterators and `Array.from`; `ArrayBuffer`, `SharedArrayBuffer`, 11 typed
  arrays, `DataView`, basic `Atomics`, endianness, BigInt elements,
  resize/transfer, `Uint8Clamped` rounding, sort/map/filter/reduce/find/copy/
  iterators.
- **Strings and RegExp:** `TextEncoder`/`TextDecoder` over `ae-encoding` with
  labels, BOM, fatal errors, streaming replay, and `encodeInto`;
  `exec`/`test`/`match`/`matchAll`/`search`/`replace`/`split`, named groups,
  duplicate-name collapsing, `/d` indices, replacement patterns/callbacks,
  global/sticky `lastIndex`, escaped source, RegExp constructor from RegExp-like
  objects, and prototype `[Symbol.match/matchAll/replace/search/split]` methods
  with `String.prototype` dispatch through those symbols.
- **Promises, generators, and async:** Promise constructor/resolve/reject/then/
  catch/finally/all/race/allSettled/any with thenable adoption, resolver/
  finally callbacks, pending-input combinators, microtask drain; Promise
  `@@species` getter, species-derived `.then`/`.catch`/`.finally`, static
  combinators using the receiver constructor prototype, constructor-prototype
  derived promises, and `class extends Promise` subclass prototypes; sync/async
  generators (`GeneratorStart`, `Yield`, `next`/`return`/`throw`,
  iterator/asyncIterator protocols), async functions with `Await` suspension/
  continuations, async generators, async-from-sync iterators, and `for await`
  `GetAsyncIterator`/`Await` stepping. Async-generator `yield*` acquires async
  iterators, awaits delegated next/return/throw results and yielded values,
  forwards return/throw, and catches delegated rejection; `IterClose` invokes
  iterator `return()` on loop abort and `unwind_to`/`finally` records route
  abrupt completions through pending finally handlers.
- **Proxy and Reflect:** `Proxy` traps for get/set/has/deleteProperty/ownKeys/
  getOwnPropertyDescriptor/defineProperty/getPrototypeOf/setPrototypeOf/
  isExtensible/preventExtensions/apply/construct, forwarding,
  `Proxy.revocable`/revoker binding, and the `Reflect` namespace; core property
  operations route through traps and callable/constructable proxies participate
  in call/construct. Fundamental invariants are enforced for non-configurable
  data/accessor properties, target extensibility, ownKeys completeness,
  descriptor compatibility, prototype invariants, and trap-returned
  extensibility agreement.
- **Modules:** module graph prepare/compile/link/evaluate with per-module
  environments and `import.meta` (including `import.meta.resolve`), live import
  binding cells, namespace objects (sorted keys, null prototype, live
  accessors), top-level await and dependency ordering, cycle TDZ, JSON/text/
  bytes module defaults, dynamic `import()` graph extension through loaders/
  module data maps (`set_module_byte_data`/text/json/source, `clear_module_data`,
  `prepare_graph_with_data`), `with { type }` attributes, `import defer * as ns`
  and dynamic `import.defer()` lazy `[object Deferred Module]` namespaces
  (evaluate on get/has/descriptor access, re-export chains, shared evaluation
  errors), and source-phase `<module source>` imports returning cached
  `%AbstractModuleSource%` instances (host `$262.AbstractModuleSource` preferred,
  internal `[object ModuleSource]` fallback); dynamic `import.source` supports
  `<module source>` only.
- **WebAssembly JS API:** `WebAssembly.validate/compile/instantiate`, `Module`
  exports/imports/customSections, `Instance` exports with JS↔Wasm conversions,
  `Memory` buffer/grow, `Table`, `Global`, imported memory/table/global/function
  linking, `CompileError`/`LinkError`/`RuntimeError`, and promise APIs over
  `ae-wasm`.
- **WebCrypto:** brand-checked `crypto`/`crypto.subtle` over
  `ae.storage.crypto`: SHA-1/256/384/512 digest, HMAC, AES-GCM/CBC/CTR/KW,
  HKDF/PBKDF2, ECDSA P-256/P-384/P-521, ECDH, RSA-OAEP/PSS/PKCS1_v1_5,
  Ed25519, X25519, `raw`/`jwk`/`spki`/`pkcs8` import/export, `generateKey`,
  `sign`/`verify`, `encrypt`/`decrypt`, `deriveBits`/`deriveKey`,
  `wrapKey`/`unwrapKey` (AES-KW, AES-GCM, AES-CBC, AES-CTR, RSA-OAEP),
  `getRandomValues`, and `randomUUID`; JWK metadata validation
  (`kty`/`alg`/`use`/`key_ops`/`ext`) and secret JWK export metadata are
  implemented.
- **Intl and Temporal:** `Intl.getCanonicalLocales`, `Intl.Locale`,
  `Intl.PluralRules`, `Collator`, `DateTimeFormat`, `NumberFormat`,
  `ListFormat`, `RelativeTimeFormat`, `DisplayNames`, `DurationFormat`, and
  `Segmenter` over CLDR 49 tables; `Temporal` `Duration`, `Instant`,
  `PlainDate`/`PlainTime`/`PlainDateTime`/`PlainYearMonth`/`PlainMonthDay`,
  `ZonedDateTime`, `TimeZone`, and `Now`. `Intl.Collator.prototype.compare`,
  `Intl.NumberFormat.prototype.format`, and `Intl.DateTimeFormat.prototype.format`
  are accessor getters returning cached per-instance bound functions (with
  legacy prototype-receiver compatibility for ported tests).
- **Browser-adjacent helpers:** `structuredClone` (Date, RegExp, boxed
  primitives, Error, Map/Set, ArrayBuffer/typed arrays/DataView cloning,
  ArrayBuffer transfer), `URL`/`URLSearchParams` over `ae.url`,
  `Event`/`DOMException`, `AbortController`/`AbortSignal` (`abort`/`any`/
  `timeout`, listener options, `onabort`), in-memory `localStorage`/
  `sessionStorage` and `Storage`, console record capture (drainable through
  `Realm.take_console_records`), timers (`run_due_timers`,
  `next_timer_deadline`), `performance.now`/`timeOrigin`, `queueMicrotask`,
  `requestAnimationFrame`/`cancelAnimationFrame`, `Array[Symbol.species]` and
  array copy-with methods, `WeakRef`/`FinalizationRegistry` (with explicit
  mark/sweep clearing unreachable WeakRef targets and invoking cleanup
  callbacks), `Blob`/`File`, and `ShadowRealm`.
- **Streams, fetch objects, and Web Animations basics:** pure-arena
  `ReadableStream`/`WritableStream`/`TransformStream`, default controllers/
  readers/writers, queuing strategies (`highWaterMark`/`size`), enqueue/close/
  error, reader read/cancel/releaseLock/closed, writer write/close/abort/
  releaseLock/ready/closed/desiredSize, promise serialization, `pipeTo`/
  `pipeThrough`/`tee`, `values`/async iteration, and transform start/transform/
  flush wiring; `Headers` (case-insensitive, sorted combined iteration,
  validation, forEach/entries/keys/values/size), `Request`, `Response` (status/
  statusText/ok/type/url/headers/body/clone/body mixin, static `json`/`error`/
  `redirect`), Blob/File body integration with lazy `ReadableStream` bodies,
  and `fetch()` over `HostFetchRequest`/`HostFetchResponse` via
  `Realm.set_fetch_handler(fn(HostFetchRequest) -> Result<HostFetchResponse, str>)`;
  `DocumentTimeline`/`AnimationTimeline`, `KeyframeEffect` timing/keyframe APIs,
  `Animation` playback/timing/ready/finished/events, `EventTarget`
  (`addEventListener`/`removeEventListener`/`dispatchEvent`, once/object
  handleEvent), and `window`/`self`/`frames` global aliases with `EventTarget`
  methods on `globalThis`. CSS layout/sampling/interpolation and real DOM
  wrappers remain gaps.
- **Pure DOM helper modules and JIT metadata:** host data types,
  `resolve_module_specifier`, 200-method `DomHost` trait with default bodies,
  DOM event/options/target-key helpers, traversal filter, namespace/equality
  helpers, parser dispatch, range/text helpers, CSS style declaration helpers,
  custom-element name grammar, `HTML_INTERFACES`, `MutationObserverInit`
  conversion, window-event brand checks, property cache, and JIT metadata
  types.

### Missing or simplified (documented gaps)

These are calls that fail or surfaces that are absent rather than fake stubs:

- **Async disposal and microtask ordering:** async iteration disposal on abrupt
  completion invokes an async iterator's `return()` but does not await the
  returned promise before propagating the completion; async module/generator
  rejection paths are exercised for direct TLA rejection and generator returns;
  `queueMicrotask` continuation ordering is FIFO as implemented.
- **Module edge cases:** source-phase imports reject everything except
  `<module source>`; dynamic `import.source` supports `<module source>` only;
  module data maps and `prepare_graph_with_data` are exposed on `Realm`, but
  the Rust `ae-testing` test262 executor has not been rewired to call them;
  `eval('import.meta')` remains a parser SyntaxError.
- **Proxy invariant checking:** invariants are enforced for the common traps;
  proxy-of-proxy revocation edge cases and some exotic target descriptor corner
  cases remain simplified.
- **WebAssembly:** imported JS functions are rejected with explicit `TypeError`
  (stateless `HostFunc` cannot capture the JS callback); `ae.wasm.Instance`
  cannot be stored in a `std.hot` box because it holds `HostFunc` closures, so
  instance execution is replayed per call with canonical shared memory/table/
  global state synced — unexported/internal module state does not persist and
  start functions re-run on replay; non-null `externref` table/global values and
  tag imports/exports are not bridged.
- **WebCrypto:** default per-realm CSPRNG is deterministically seeded from realm
  state because `std.sys.Random` capabilities cannot be propagated through
  `call_crypto_native`; embedders/tests can seed with
  `Interp.seed_crypto_random()`. `wrapKey`/`unwrapKey` support AES-KW plus
  AES-GCM/AES-CBC/AES-CTR/RSA-OAEP; RSA key sizes/exponents follow storage
  limits; JWK import validates `kty`/`alg`/`use`/`key_ops`/`ext`, RSA canonical
  exponents and multi-prime forms, but JWK export metadata (`alg`/`ext`/
  `key_ops`) is emitted only for secret keys (public/private RSA/EC export
  metadata omitted to preserve existing ported tests).
- **Intl/Temporal:** deterministic English/Western subset rather than full CLDR
  catalogs; collation accent folding is Latin-only; `DateTimeFormat` uses
  ISO Gregorian/UTC fallback for named zones; number/currency/unit names are
  common subsets; `DisplayNames` short/dialect names simplified;
  `DurationFormat` per-unit display options/`formatToParts` missing;
  `RelativeTimeFormat.formatToParts` simplified; `Segmenter` word/sentence
  segmentation is ASCII-oriented; bound accessor getters keep legacy
  prototype-property leniency for existing tests (a prototype getter may return
  the last bound function); Temporal is ISO Gregorian/fixed-offset with
  `since`/`until` rounding options ignored and fixed duration conversions.
- **Storage host:** `Realm.install_web_storage` installs in-memory arena-backed
  `localStorage`/`sessionStorage`; the generic `WebStorageHost` callback table
  is not retained (no trait objects), so embedder persistence, quota,
  transactions, and storage events are not delivered. Host persistence must go
  through `ae-storage` directly.
- **Console host:** records are captured on the realm and drained via
  `Realm.take_console_records`; `ConsoleHost` trait-object delivery is not
  possible, and `console.dir`/`table`/`group`/preview cycle formatting are
  partial.
- **WeakRef/FinalizationRegistry:** `Realm.collect_minor`/`collect_major` run an
  explicit mark/sweep weak-reference pass that clears unreachable WeakRef
  targets and invokes FinalizationRegistry cleanup callbacks, but arena object
  cells are not reclaimed and collection is not automatic on allocation
  pressure.
- **Streams/DOM/platform:** streams are pure-arena with simplified byte/BYOB
  stream and complex backpressure semantics; `fetch()` uses a function-pointer
  handler API because Blood 0.0.26 has no trait objects, so `FetchHost` is not
  stored directly. Native DOM wrappers (`Document`/`Node`/`Element`, DOM
  events, ranges, observers, custom-element upgrade, forms, canvas, CSSOM,
  selection, shadow DOM, navigation), CSS animation sampling/interpolation, and
  full DOM `window`/`document` globals remain arena gaps. `Event` and
  `DOMException` are installed for `AbortSignal` even without a DOM host;
  `EventTarget`, `window`/`self`/`frames` aliases, and Web Animations basics
  exist without DOM wrappers. `Blob`/`File` are implemented standalone, and a
  DOM host trait-object bridge is not feasible without a larger API redesign.
- **Array edges:** `ArraySpeciesCreate` is applied by `map`/`filter`/`slice`/
  `splice`/`concat`/`flat`/`flatMap`; `toSpliced`/`toSorted`/`copyWithin`/
  `toReversed`/`with` exist with generic array-like handling; extended-length
  and exotic descriptor corner cases remain simplified.
- **JIT/GC:** tiering hooks remain metadata-only; `Realm.collect_*` now sweep
  weak references but do not reclaim arena cells, and the Rust crate's moving-
  GC/safepoint/deopt tests are not ported.
- **ShadowRealm:** uses a persistent alternate global environment sharing the
  caller's intrinsic prototypes rather than a completely separate intrinsic
  set; `importValue` supports source modules over the host loader or module
  source data map and rejects unsupported module types.
- **Strings:** strings are UTF-8 `str`; lone UTF-16 surrogates render as U+FFFD
  outside sentinel-storage tests.

### Downstream effects

The arena VM's missing host retention and native DOM/platform wrappers still
explain most adaptations in `ae-runtime`, `ae-embed`, `ae-devtools`,
`ae-shell`, `ae-shell-headless`, and `ae-testing` (streams/fetch objects,
`EventTarget`, Web Animations basics, and `window`/`self`/`frames` aliases exist
but do not replace DOM wrappers):

- Scripts that touch `document.*`, CSSOM, DOM Web Animations (`Element.animate`),
  canvas 2D, `getComputedStyle`, dynamic DOM insertion, or `window.onload`
  cannot observe or mutate the document. Host-side tests exercise DOM operations
  through `Embed.with_document_mut`, `Embed.document`, and `RuntimeDomHost`
  directly.
- `ae-devtools` guards bare unbound identifiers on `evaluate`/`run_script`
  (arena missing properties otherwise resolve as `undefined`); compound
  expressions reading missing globals still follow arena behavior.
- `ae-devtools.Session.fire_mouse_event` and `Embed.fire_mouse_event` return an
  explicit host error instead of silently dropping events.
- `ae-shell` treats the VM mouse-event gap as a non-canceled event so host-side
  focus/toggling/link/form handling still runs; JS listener cancellation is not
  observable and is documented in adapted tests.
- `ae-shell-headless` `serve` reads stdin to EOF before replying, uses
  `WindowProxy.eval` instead of the Rust CDP `Embed` session (the Blood
  `ae-embed` package itself is complete), and resolves unbound identifiers as
  `undefined`; its CLI rejection test uses a syntax error. `NetLoader.fetch_for_script`
  remains unwired because the arena VM does not retain a `FetchHost` trait
  object (fetch exists with a function-pointer handler API).
- `ae-testing` runners execute real scripts and publish honest
  `ERROR`/`UNSUPPORTED` rows for missing DOM/WASM surfaces rather than
  fabricating passes. Its WPT DOM prelude evaluates a `var`→`let` copy as a
  workaround for the arena VM's function-local `var` behavior. Although the
  `WebAssembly` JS API now exists, its replay/import/`externref` limits above
  keep `wpt_wasm` and idlharness rows honestly classified where surfaces are
  incomplete; the test262 executor has not yet been rewired to the new module
  data-map APIs.

## JavaScript pipeline beyond the VM

- **`ae-js-syntax`, `ae-js-bytecode`:** complete parsers and bytecode compiler;
  no known port-specific gap beyond the VM semantics below.
- **`ae-jit`:** all planners and lowering ports are present (region, inline,
  loop OSR, safepoint, Tier 3, cache tests, deopt/integer/f64/multi-region/peak
  return tests). However, Blood `ae-js-vm` exposes no region-entry, OSR,
  forced-deopt, or telemetry hooks:
  - `run`, `run_function`, `eval_in`, `eval_in_report`,
    `eval_tier1_programs_report`, and tier-2/tier-3 wrappers evaluate through
    `Realm.eval` (the exact Tier 0 oracle) and return empty runtime telemetry
    (`entries = 0`, `completed = 0`, empty bailouts/regions/property caches,
    `max_frames = 0`). Plans and typed refusals are still reported honestly.
  - Loop OSR compilers are public and tested by driving compiled leaves
    directly; the interpreter does not invoke them at runtime.
  - GC safepoints are real over `ae-gc`, with explicit `Root.release`.
  - Tests that would assert Rust-specific JS outcomes compare against actual
    Tier 0 `Realm.eval` behavior where the arena VM differs (for example logical
    right shift on negative values in tested paths, `var`/loop completion
    differences, array holes/mapped `arguments`, `$262` helpers).
  - `tier3::run` is exposed as `tier3_run` to avoid a flat-namespace collision;
    plan/telemetry types live in `jit_types.blood`; randomization uses explicit
    `needs { std.sys.Random }`.
- **`ae-codegen`:** IR, equality saturation, ISLE lowering, arm64 and x86-64
  encoders, register allocation, constant blinding, and Spectre masking are
  ported. `emulate` runs the safe byte interpreter. `PublishedLeaves` performs
  strict W^X batch validation (empty, misaligned, foreign ISA, inconsistent
  arity) and then executes each leaf through the safe emulator for its ISA; no
  native executable page is mapped or called. `wx_execute` returns
  `JitUnavailable` for foreign ISA or unsupported host.
- **`ae-wasm`:** numeric interpreter covers WebAssembly 3.0 types, validation,
  execution, integer/float operations, fixed-width SIMD, reference types,
  exceptions, stack switching, memory64, threads atomics, and Wasm GC
  struct/i31 storage. Limits:
  - Wasm GC opcodes are not executed; structs/i31 are allocated for host/tests
    and arrays are decoded but rejected.
  - JIT leaves and loop OSR reuse `ae-codegen` safe emulation. Native execution
    is recorded separately from emulation/interpretation.
  - `Instance` has no `std.sys.Random` service, so compiled leaves use a
    deterministic fallback blinding key instead of OS entropy.
  - Shared-memory wait/notify is decoded and modeled in the shared store; a
    single-agent view has no other agent to notify. `ae-testing`'s WAT runner
    reports `Unsupported` for cross-agent shared-memory thread spawning.
- **`ae-jit-masm`:** same scope as the Rust crate — an arm64 threaded-interpreter
  dispatch skeleton assembler. No x86-64 backend; bytes are never mapped or
  executed.

## Networking (`ae-net`)

The HTTP/transport stack is clean-room Blood (**262 tests**; see
[`../crates/ae-net/PORT_STATUS.md`](../crates/ae-net/PORT_STATUS.md)):

- **HTTP/1.1:** message model, incremental parser, chunked coding, header/body
  limits, partitioned pooling.
- **HTTP/2:** clean-room frame codec, HPACK integration, flow control, RFC 9218
  priority, RFC 8441 Extended CONNECT; synchronous embedder-driven state machine.
- **HTTP/3:** QUIC varints, HTTP/3 frame codec, QPACK static-table codec plus
  the dynamic QPACK table/encoder/decoder instruction streams in
  `qpack_dyn.blood`; `h3_protected.blood` wires RFC 9114 frames and streams
  over protected QUIC, and `h3_client.blood` adds persistent UDP client
  sessions for `HttpClient.with_http3(true)`.
- **DNS:** clean-room wire codec (A/AAAA queries, compression-pointer loop and
  depth limits, TCP fallback) with a plaintext resolver only.
  `ResolverTransport` deliberately omits DoH/DoT/DoQ because those transports
  are not implemented.
- **Client helpers:** cache, cookies, HSTS, proxy, reputation, user agent,
  partitions, redirect modes, per-stage wall-clock `Timeouts`, H2 header
  filtering, loopback tests with scripted servers, WPT fetch rows, and opt-in
  HTTP/3 routing with `NegotiatedProtocol.Http3`,
  `HttpClient.h3_connections_opened`, and `HttpClient.h3_goaway_events`.

### Transport capabilities now implemented

- **TLS 1.3 wire protocol:** `tls_messages.blood` implements standard RFC 8446
  handshake messages/extensions and `tls_handshake.blood` drives
  ClientHello/ServerHello/HelloRetryRequest/EncryptedExtensions/Certificate/
  CertificateVerify/Finished; `tls.blood` provides record protection with
  `TLS_AES_128_GCM_SHA256`, `TLS_AES_256_GCM_SHA384`, and
  `TLS_CHACHA20_POLY1305_SHA256`, per-direction sequence numbers, KeyUpdate,
  alerts, and close_notify. Supported key shares are X25519/P-256/P-384;
  server CertificateVerify supports RSA-PSS, ECDSA P-256/P-384/P-521, and
  Ed25519, with client verification against leaf SPKI. Live cross-connection
  resumption is wired to real TCP connections: `ServerConnection` owns a
  `TlsTicketStore` (with `with_ticket_store` and ticket-store accessors),
  post-handshake NewSessionTicket messages are sealed under application
  traffic keys, and `ClientConnection` exposes
  `receive_session_tickets`/`take_session_tickets`/`take_ticket_store`,
  `psk_selected`, `early_data_offered/accepted`, and `early_traffic_secret`;
  a loopback test resumes over PSK with early data accepted. Client-certificate
  signing covers Ed25519, RSA-PSS (seeded deterministic EMSA-PSS), and seeded
  deterministic ECDSA P-256/P-384 (RFC 6979-style HMAC-DRBG nonces, low-S
  normalization).
- **X.509 and trust:** DER/PEM parsing and validation, root stores
  (`RootCertStore`, `from_der`, `from_pem`), `TrustStoreProvider` and standard
  distribution PEM bundle paths, server/client chain verification, EKU and
  name-constraint enforcement (including intermediate SANs), P-521 support,
  client-certificate authentication, and DER CRL/OCSP parsing with revocation
  material integrated into verification. OCSP responder signatures are
  cryptographically verified (RSA-PKCS1/RSA-PSS/ECDSA/Ed25519, using embedded
  responder certificates authorized by the issuer when present) and OCSP
  status fails closed on invalid responder signatures. Certificate host
  matching normalizes IDNA/punycode via `ae.url.domain_to_ascii`; timestamps
  enforce exact civil calendar-day validity bounds; RSA-PSS parameters are
  inferred when omitted and `id-RSASSA-PSS` SPKI keys are supported. Client
  authentication includes `ServerConfig.with_client_auth_revocation_material`
  and `with_client_auth_revoked_serials` hooks checked during verification.
  Explicit zeroization helpers exist (`tls_zeroize_bytes`,
  `tls_zeroize_byte_vecs`, ticket-store zeroize).
- **QUIC:** protected packet layer (Initial/0-RTT/Handshake/1-RTT key
  derivation, AES and ChaCha20 AEAD, header protection, packet-number coding,
  Retry integrity, version negotiation, coalescing, frame codecs, CRYPTO
  reassembly, 1-RTT key phase), protected state machine (stream limits,
  RESET_STREAM/STOP_SENDING, stream priority scheduling, proactive MAX_STREAMS
  granting, path validation, 0-RTT packet emission/processing and rejection
  fallback, outgoing/incoming ECN with ACK_ECN and CE congestion response,
  server-endpoint PATH_CHALLENGE on changed source addresses with per-path
  anti-amplification, NEW_TOKEN, stateless reset, multi-CID dispatch, active-
  limit CID rotation, automatic key rotation, RFC 9002 congestion/persistent
  congestion, and a frame-metadata retransmission ledger), and a loopback UDP
  transport adapter (`quic_udp.blood`).
- **HTTP/3 over protected QUIC:** `h3_protected.blood` sets up client control/
  QPACK streams, validates server SETTINGS, encodes/decodes requests/responses
  and DATA/FIN, and is tested end-to-end over a TLS 1.3-over-QUIC loopback
  handshake (including asserting request path bytes are not plaintext on the
  protected 1-RTT wire). `H3ControlTracker` parses SETTINGS/GOAWAY/MAX_PUSH_ID/
  CANCEL_PUSH; cancellation uses RESET_STREAM; server push writes PUSH_PROMISE
  and push streams and supports CANCELLED_PUSH; `H3StreamTable` enforces stream
  ID parity, half-close/reset state, GOAWAY decrease-only IDs, MAX_PUSH_ID
  increase-only limits, and push cancellation. `H3DynamicEndpoint` runs dynamic
  QPACK encoder/decoder streams with `SETTINGS_QPACK_BLOCKED_STREAMS`
  blocked-stream budgets, parked-section retry/backpressure, capacity-limit
  checks, deferred oversized inserts, and literal fallback. `h3_client.blood`
  backs `HttpClient.with_http3(true)` over real UDP sockets with persistent
  per-origin sessions, headers/POST/multiple requests, GOAWAY drain, automatic
  reconnect, and connection/GOAWAY counters.

### Remaining gaps (honest list)

- **Security status:** Blood's `std.crypto`, `ae.storage.crypto`, and the TLS/
  QUIC stack are early, **unaudited**, and not production-ready. The TLS and
  QUIC implementations are not interoperability-tested against external
  stacks. Do not rely on them for production confidentiality or integrity.
- **TLS/X.509:**
  - No native platform keychain access (no FFI); only standard PEM bundle
    paths and the `TrustStoreProvider` abstraction.
  - `ServerConfig` exposes revocation material/serial hooks, not arbitrary
    function-pointer callbacks (function types are not `Portable` in Blood);
    OCSP material must be supplied up front, and there is no live OCSP/CRL
    network fetcher.
  - Seeded deterministic ECDSA signing covers P-256/P-384; P-521 client-
    certificate signing still requires `std.sys.Random`. The custom-BigInt
    deterministic ECDSA and seeded RSA-PSS derivations are unaudited.
  - TCP wrappers do not emit 0-RTT application records before handshake
    completion (TLS early_data negotiation is exposed on connections).
  - CRL/OCSP/PSS/ECDSA fixtures are generated locally; there are no external
    interop tests.
  - Key material in `Vec<u8>` is not automatically zeroized (Blood has no
    destructors); zeroization helpers are explicit.
  - Default `client_config` still performs only structural certificate checks,
    not trust-anchor authentication; use explicit roots/verifier/trust-provider
    configuration when trust is required.
- **QUIC:**
  - Still a compact protected state machine rather than full RFC 9000/9001/
    9002: ledger-based retransmission covers CRYPTO/STREAM/control metadata but
    lacks RFC 9002 per-frame priority/in-flight epoch weighting;
    transport-parameter negotiation of stream/CID limits is still explicit API
    configuration; no external interop tests against independent QUIC stacks.
- **HTTP/3:**
  - HTTP/3 is opt-in via `HttpClient.with_http3(true)` rather than Alt-Svc
    discovery; the `HttpClient` path does not yet integrate dynamic QPACK or
    consume server push; no external interop tests; the legacy static helpers
    remain in-tree.
- **Live network tests are loopback/scripted.** `ScriptedServer` and
  `tls_loopback_tests.blood` use real loopback TCP/UDP but no external
  processes, real DNS, or external servers. This is a port-testing scope limit,
  not a claim of live-internet conformance. Encrypted DNS transports remain
  absent.
- `ae-net` declares `ae-specgen` as a dependency; its MIME-type tests use
  `ae.specgen.parse_json`.

## Graphics and shaders

- **`ae-gpu` (24 tests):** the safe HAL is complete (types, validation,
  resources, pipelines, command encoding, error variants, tests). The portable
  `Device` API validates every request and, on macOS arm64, routes
  `BackendKind.Metal` to the real native Metal driver in `metal/native.blood`
  (`MetalDevice`) through the safe `MetalFfi` service backed by
  `metal_bridge.c` (1,724-line C shim; C mode on all targets, stubs off Apple).
  `Device.new`, `new_preferred`, shader compilation, pipeline/resource creation,
  transfers, compute dispatch, render-pass execution, and release carry
  `needs { MetalFfi }`; off macOS `BackendKind.Metal` returns
  `BackendUnavailable` with no silent software fallback. The live in-tree tests
  cover device lifecycle, compute/buffer roundtrip, triangle render/texture
  roundtrip, stage-in draw, typed error paths, WGSL differential semantics, and
  stage-in packing/validation. Direct `MetalDevice`/`MetalShaderLibrary`/
  `MetalComputePipeline`/`MetalRenderPipeline`/`MetalBuffer`/`MetalTexture`
  APIs expose MSL library compilation, compute/render pipelines (including
  Metal `vertexAttributes` stage-in reflection), shared buffers/textures, CPU
  read/write, compute dispatch, one-draw render pass, and explicit release with
  HAL validation and typed `GpuError` variants.
- **Capability propagation:** Blood 0.0.26 computes `.Ffi` capability from
  workspace-root reachability along `allow_ffi: true` edges. The workspace
  grants `allow_ffi: true` on `ae-gpu` in `ae-raster`, `ae-compositor`,
  `ae-webgpu`, and `ae-paint`; `ae-shell` grants `allow_ffi: true` on `ae-gpu`,
  `ae-raster`, `ae-compositor`, and `ae-paint` and provides `ae.gpu.MetalFfi`
  alongside `AppKitFfi`/`KernelSandbox` at its `main`/test roots. Package tests
  provide `MetalFfi` as well. Every function transitively reaching the native
  Metal driver carries `needs { ae.gpu.MetalFfi }`.
- **Pure-Blood software core and native Vulkan gap:** `software.blood` has no
  FFI and remains the execution core over `ae-shader` IR for the Vulkan
  portability path (`vulkan/mod.blood` preserves SPIR-V validation,
  host-visible buffer state, software compute dispatch, and typed milestone
  errors for incomplete graphics/texture operations; `vulkan_api_load_probe`
  returns `BackendUnavailable`) and pure helper tests. Native Vulkan is not
  implemented: there is no `libvulkan.so.1` dlopen/dlsym bridge and no Linux
  Vulkan runtime verification on this macOS host.
- **`ae-shader`:** WGSL/GLSL parsers, validator, MSL 3.x and SPIR-V 1.5 emitters
  are complete; no GPU execution. Execution runs through the `ae-gpu` portable
  `Device` (native Metal on macOS when `MetalFfi` is provided; software core for
  the Vulkan portability path and helper tests).
- **`ae-raster`:** CPU scanline/sample rasterizer plus `HybridRasterizer`, which
  builds WGSL shaders and submits through the preferred `ae-gpu` backend
  (native Metal on macOS with `MetalFfi`; Vulkan execution is Linux-only and
  untested here). CPU and hybrid GPU results match within test bounds. Flat
  rectangle edges snap to whole pixels; the shell-headless inline golden shows
  a one-row antialiasing difference on 0.8px auto text decorations relative to
  the Rust fractional-edge rasterizer. `ae-raster` does not parse font bytes;
  glyph outlines are supplied by `ae-text`.
- **`ae-compositor`:** tile grid, transforms, clock, frame schedule, and
  `present_one_frame` over the `ae-gpu` Metal render path (7 tests; needs
  `MetalFfi` and returns typed errors when Metal is unavailable).
- **`ae-webgpu`:** validates compute WGSL and dispatches a single increment
  shader through the portable `ae-gpu` `Device(BackendKind.Metal)` when Metal is
  available, returning `ValidatedOnly` otherwise; it is not a W3C WebGPU
  implementation.

## Platform, FFI, and process isolation

- **`ae-appkit`:** live macOS window through a dedicated C/Objective-C shim
  (`appkit_bridge.c`, 486 lines) and the safe `AppKitFfi` service. Requires the
  main thread; CPU RGBA frames are uploaded as `CGImage` into a `CALayer`.
  `CAMetalLayer`/Metal textures, `IOSurface` zero-copy, and `CVDisplayLink`
  pacing are out of scope. Blood has no destructors: callers must use
  `Window.release`. The native window path is macOS-only; `ae-shell` adds
  `Dep { name: "ae-appkit", allow_ffi: true }`.
- **`ae-sandbox`:**
  - macOS applies a real strict Seatbelt profile via `sandbox_init`
    (`(version 1) (deny default) (allow sysctl-read)`), with `sandbox_free_error`
    for errors.
  - Linux enforces `prctl(PR_SET_NO_NEW_PRIVS)` only. seccomp-BPF and Landlock
    are **policy models, not kernel-enforced filters**.
  - Blood has no `pre_exec`: child-side inheritance of the IPC fd is reproduced
    by temporarily binding the child socket end to fd 3 in the parent around
    spawn and restoring any previous descriptor afterwards; this window is
    process-wide rather than isolated in the forked child.
  - FFI symbols are declared in `package.blood` (`sandbox_init`,
    `sandbox_free_error`, `prctl`, `strlen`, `memcpy`, `dup2`, `fcntl`,
    `close`).
- **`ae-kernel`:** complete broker logic; `KernelSandbox` service has a `Live`
  layer (delegates to `ae.sandbox`) and an `InProcess` layer used by
  `IsolatedSession.in_process_ipc` tests so the kernel package does not need FFI
  capability in-process.
- **`ae-renderer`:** applies `SandboxProfile.Renderer` and runs the handshake
  loop. `verify_sandbox_blocks_forbidden_read` checks `/etc/hosts` denial on
  macOS only; elsewhere it returns true because only `PR_SET_NO_NEW_PRIVS` is
  applied.
- **`ae-embed-ffi`:** exports `aux_engine_abi_version` and `aux_engine_eval`;
  every call validates pointers, UTF-8, and lengths and creates a fresh realm
  (no handle survives across calls). `out_len` uses `MutPtr<u64>` because Blood
  rejects `MutPtr<std.ffi.CSize>` in `@export`; on 64-bit hosts the binary ABI
  matches `size_t *`, while the generated header spells `uint64_t *`. The
  Python cdylib smoke test is represented by direct exported-symbol tests; the
  extracted ABI was additionally probed with the Rust smoke script in a
  standalone probe package (see `crates/ae-embed-ffi/PORT_STATUS.md`).
- **`ae-gpu` native Metal:** `metal_bridge.c` plus `MetalFfi` is the other
  native C shim. It is opt-in at program roots: any root that calls portable
  `Device` Metal operations or `MetalDevice` adds
  `Dep { name: "ae-gpu", allow_ffi: true }` and
  `provide { ae.gpu.MetalFfi }`; the workspace grants `allow_ffi: true` in
  `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`. Off
  macOS, `MetalDevice.new`/`Device(BackendKind.Metal)` return
  `BackendUnavailable`; C stubs keep Linux links working. The pure-Blood
  `software.blood` core remains for the Vulkan portability path and helper
  tests; native Vulkan FFI is absent.
- **`bindings`:** models the C ABI contract and binding error/retry behavior
  through a `Native` service (`Native.CAbi` layer using `CSymbols`, plus
  deterministic test providers). It is not a compiled Swift/Kotlin/Python/TS
  binding package in Blood; `ae-embed-ffi` holds the actual exported C symbols.
- **`ae-ipc` / `ae-ipc-schema`:** complete framed Unix-socket channels and
  binary wire validation; file descriptors are linear and closed explicitly.
- **`ae-a11y`:** the macOS `NSAccessibility` adapter is a pure-Blood model
  (role/attribute/action data), with no AppKit link.

## Host runtime, shells, embedding, and testing

- **`ae-runtime` (224 tests):** full host-side DOM host (`RuntimeDomHost` implements every
  `DomHost` method), event loop, `WindowProxy`, Web Storage runtime, script
  preparation, document views/hit testing, layout-tree projection, replaced
  content, stylesheets/imports, SVG text/effects. Adaptations:
  - `Document` is affine (`GcHeap` with function-pointer type ops); it lives in
    `RuntimeDomHost.shared.documents` and is reached through a copyable
    `DocumentRef` token plus callback/view accessors instead of
    `Rc<RefCell<Document>>`. Views use a concrete `RuntimeView` enum instead of
    `Box<dyn DocumentView>`.
  - `WindowProxy.fire_*` transition/load hooks maintain host state without
    invoking JS callbacks; the VM still lacks host retention/DOM globals.
  - Selector queries mentioning `:has-slotted` use a guarded projection
    (`StyleElement.new_guarded`) for selector query projection; the underlying
    flattening matcher fix now lives in `ae-style`/`ae-render-tree`.
  - Shared mutable state that is `Storable` uses `std.hot` cells.
- **`ae-embed`:** complete embedding API and live-document CDP DOM bridge.
  `Embed` owns `RuntimeDomHost`; CDP `DOM.*` commands are answered directly and
  other commands delegate to `ae.devtools.Session<NoDocument>`. `ViewDelegate`
  is a generic bound (no trait objects); `WebView.embed_mut` becomes
  `with_embed_mut(body)` because Blood has no mutable-reference return type.
  Scripts touching `document.*` are limited by the VM gap; `run_document_scripts`
  still scans the live tree, executes classic scripts, and reports the missing
  `document` realm error for the window load helper. `fire_mouse_event` reports
  an explicit error. `heap_stats` reports the arena fixed reservation/zero
  collection counters. Rust crate-root re-exports are absent; callers use
  `ae.agent.*` and `ae.gc.*`.
- **`ae-devtools`:** `Session<B>` carries `DocumentBridge` as a type parameter
  with `NoDocument` default; `attach_document` consumes and returns
  `Session<C>`. Complete CDP/BiDi command coverage in crate scope; WebDriver
  Classic, Perfetto, and the rest of CDP are absent as in the Rust crate.
  Host mouse dispatch reports explicit `SessionError.Realm(...)`;
  unbound-identifier guards are applied on eval (compound missing-global reads
  still follow arena behavior).
- **`ae-shell` (46 tests):** interactive browser, chrome, replay, geometry,
  CLI, and native window pump are ported, with `allow_ffi: true` grants on
  `ae-appkit` and the GPU packages and `MetalFfi`/`AppKitFfi` provided at
  `main`/test roots. Adaptations: no `Arc`/`Rc<RefCell<_>>`/trait objects
  (concrete `RecordingDelegate`, `std.hot` boxes, `Vec` frame map); native pump
  drives AppKit per-slice via the documented bridge selectors; the stretchy
  re-present fallback when a handler does not present after resize is omitted
  (handlers always present); JS DOM listener `preventDefault` and observation
  are not observable through the arena VM (its `EventTarget` exists without DOM
  wrappers); realm-isolation probes use `globalThis.*`; CLI tests call
  `shell_run` in-process; the two Rust `#[ignore]` WindowServer smoke tests are
  omitted.
- **`ae-shell-headless` (131 tests):** complete CLI/render pipeline and
  deterministic PNG encoder with 52 added static integration tests and 3 added
  shadow-render tests; `:has-slotted` flattening semantics are fixed in
  `ae-style`/`ae-render-tree`. Documented gaps:
  - `ae-embed` is used as marker-only here; CLI eval/serve use
    `WindowProxy.eval` over the arena VM instead of the Rust CDP session; serve
    reads stdin to EOF before replying.
  - No DOM platform JS; classic scripts run through `WindowProxy` with a
    preloaded source map and cannot mutate the document. `window.onload`/named
    element publication are not executed against a DOM bridge; XHTML is
    imported then walked rather than streamed.
  - Nested `iframe`/`object` loading, `sync_nested_frames`/`LoadedFrame` glue,
    and child-viewport rasterization are not ported (no mutable borrow seam for
    recursive rendering); the static nested-frame test is not ported.
  - Network prefetch is sequential; the host Fetch bridge in
    `NetLoader.fetch_for_script` is not wired; script header filtering is
    ported and tested.
  - `@color-profile` resolution is not invoked; sheets keep authored colors.
  - Flat rectangle edge snapping differs from the Rust fractional-edge
    rasterizer on `inline.png` (dimensions/semantic ink match; one-row
    antialiasing difference on 0.8px auto text decorations). Block and flex-grid
    goldens match byte-for-byte.
  - Remaining scripted/DOM-dependent and corpus-dependent integration tests
    (canvas 2D, dynamic scripts, `daily_driver`, `top_sites`, `font_ready`,
    `list_image` animation/selection, script-driven `network_page`/`prefetch`,
    `replaced_elements` nested frame, closed shadow root, shadow stylesheets
    live list, and similar cases) are listed with reasons in
    [`../crates/ae-shell-headless/PORT_STATUS.md`](../crates/ae-shell-headless/PORT_STATUS.md).
- **`ae-testing` (284 tests):** complete harness surface (ratchet, Test262,
  WPT DOM/WASM, HTML5lib, URL suite, wasm suite/WAT, perf, repeatability,
  oracle, IPC fuzz, startup, idlharness, CLI bins) with adaptations:
  - Trait objects become generic executor bounds; owned executors replace
    `Rc<RefCell<_>>`; maps/sets are explicitly sorted where Rust iteration order
    was observable.
  - Single-threaded deterministic runners replace OS thread scopes/pools; `jobs`
    selection/clamping semantics preserved; available parallelism defaults to 1.
  - `ipc_fuzz` classifies structured errors as `Rejected`; panic paths are
    retained as enum variants for API compatibility but never expected.
  - Committed fixture slices under `testdata/` replace untracked `.corpora`:
    `wpt-dom/`, `wpt-dom-external/`, `wpt-wasm/`, `wpt/css/selectors/`, and
    `idlharness/`. Other crates also vendor slices under `testdata/`.
  - Arena VM host-DOM gaps and WebAssembly replay/import limits are reported as
    honest `ERROR`/`UNSUPPORTED` rows. WAT runner reports `Unsupported` for
    cross-agent shared-memory threads; `perf` uses an in-VM DOM model when no
    host DOM bridge exists; `startup.sample_spare_assign` drives
    `IsolatedSession` because the Blood `RendererPool` is linear and has no
    public shutdown.
  - The main-checkout `idlharness` additions are included with committed
    fixtures under `testdata/idlharness/`.

## Fuzz harnesses (`fuzz`)

The workspace `fuzz` package is a Blood 0.0.26 port of the Rust fuzz targets
(31 tests; 7 seed-parameterized). It is a deterministic/invariant parity harness,
not a libFuzzer replacement:

- `css_parse`, `html_parse`, `ipc_schema_decode`, `js_parse`, `url_parse`, and
  `wasm_decode` run totality and invariant checks over bytes, lossy UTF-8,
  UTF-16 unit pairs, malformed modules/frames, and URL setter/structural
  invariants; each has a deterministic test suite plus a
  `(seed: u64, mut t: std.Tape)` totality test.
- `jit_diff` ports the differential runner: SplitMix64 case streams, expression
  generator, Tier 0 vs Tier 1 bit-exact comparison, NaN payload accounting,
  deopt counting, minimization, option parsing, and CLI `main`. `JitOracle`
  calls `ae.jit.emit` under `provide { std.sys.Random.Fixed }` so tests are
  deterministic and need no host randomness grant.
- `blood test fuzz --fuzz 8` runs the 7 seeded targets (8 cases each) and reports
  24 non-seeded tests skipped in fuzz mode. The Rust `fuzz/` Cargo workspace
  remains the authoritative libFuzzer harness definition. See
  [`../fuzz/README.md`](../fuzz/README.md) for the full mapping.

## Clean-room code, data, and codecs

| Crate | What is ported | Honest limits |
| --- | --- | --- |
| `ae-encoding` | Full WHATWG label resolution, BOM sniff, 1024-byte HTML meta prescan, encoding-change algorithm, streaming decoders/encoders for UTF-8/UTF-16, all single-byte encodings, Shift_JIS, EUC-JP, Big5, GBK, gb18030 (two/four-byte ranges and GB18030-2022 overrides), EUC-KR, and ISO-2022-JP; tables/vectors regenerated from `encoding_rs` 0.8.44; `TextEncoder` | No known WHATWG encoding decoder gap; clean-room tables/state machines are not externally audited |
| `ae-url` | WHATWG URL parser/setters, IPv4/IPv6, IDNA/UTS46, Punycode, PSL, origins, `URLSearchParams`; embedded Unicode 18.0 IDNA/NFC tables and latest PSL (10,637 rules); embedded full WPT corpora: 2,675 IdnaTestV2 rows, 976 urltestdata rows, percent-encoding rows, 93 toascii rows; Verus/Kani models mirrored as tests | Corpus snapshots are embedded rather than live WPT runs; no known row failures in the embedded corpora |
| `ae-regex` | ECMA-262 16th edition parser, prioritized NFA with memoization, explicit-stack backtracker, class sets, Unicode 17 tables (ICU4X 2.4 + Unicode 17 deltas), emoji sequences, `v`-mode sets | Unicode data version is 17.0.0; no known parse/regex gap beyond the reference's own scope |
| `ae-text` | Face parser: cmap 4/12/14, metrics (`hhea`/`OS/2`/`post`/`hmtx`), simple and composite `glyf` outlines, `gvar` outline interpolation and phantom metric deltas, `fvar`/`hvar`/`mvar` variation deltas, CFF/CFF2 charstrings (INDEX/DICT/FDSelect/subroutines/CFF2 blends), GSUB types 1–6/8 + extension 7, GPOS types 1–8 + extension 9 (reverse chaining, cursive, mark-to-base/ligature/mark, contextual/chaining formats, feature variations, VariationIndex/device adjustments, lookup flags), UAX #9 bidi, UAX #14 line breaking (Unicode 16 default LB rules with CSS `line-break`/`word-break`), UAX #29 grapheme clusters/word breaks, builtin fonts, font matching, filesystem font discovery | No AAT tables (`morx`/`kerx`), no color-font tables (COLR/CPAL/SVG/bitmap); complex-script shaping is bounded by the ported GSUB/GPOS/bidi paths; macOS font discovery scans font directories and derives family names from filenames (pure-FS, no CoreText unsafe) |
| `ae-codec` | Bounded zlib/gzip inflate; non-interlaced PNG 8-bit plus 1/2/4-bit indexed; baseline/progressive 8/12-bit JPEG plus lossless Huffman (SOF3 predictors 1–7, point transforms), Exif orientation 1–8, ICC APP2; GIF first frame; WebP lossless/lossy/extended with VP8 loop filter, bilinear chroma upsampling, ALPH raw/lossless with none/horizontal/vertical/gradient filtering, first animation frame; ICC matrix RGB profile parsing/matrix/curves | PNG rejects interlaced, 16-bit, and unsupported depths/chunks; JPEG rejects CMYK/YCCK, arithmetic-coded, and hierarchical frames; WebP does not apply extended color profiles or Exif orientation; animated GIF/WebP return only the first frame; ICC supports only RGB matrix display profiles (`mntr`/`spac`), others return typed `Unsupported` |
| `ae-storage` | IndexedDB-shaped stores/indexes/ranges/cursors/transactions; OPFS file map; Web Storage; Cache API; durable partition images with fsync/rename/checksum; WebCrypto service primitives (SHA digests, HMAC, HKDF, PBKDF2, AES-GCM/CBC/CTR/KW, Ed25519, X25519, ECDSA P-256/P-384/P-521, RSA-OAEP/PSS/PKCS1-v1_5); WebAuthn software authenticator; FedCM mediation; gated devices | Crypto primitives are unaudited (see [SECURITY.md](SECURITY.md)); JS `crypto.subtle` in `ae-js-vm` bridges the broad surface with a deterministic per-realm CSPRNG default and AES-KW/AES-GCM/AES-CBC/AES-CTR/RSA-OAEP wrapping (public/private JWK export metadata omitted); WebAuthn is a test authenticator, not a platform dialog; FedCM requires embedder mediation; service-level algorithm normalization/JWK/JS exception mapping are outside `ae.storage.crypto` |
| `ae-storage-kv` | MVCC B+ tree, snapshots, copy-on-write transactions, conflict detection, forks | Rust `Arc` sharing replaced by owned tree copies with identical observable semantics; memory/perf characteristics may differ |
| `ae-pdf` | Classic-xref PDF reader, minimal page-tree content-stream text extraction, bounded `FlateDecode` | No rendering, forms, remote fetching, cross-reference streams; caps `MAX_PDF_BYTES` 8 MiB and decompressed streams 1 MiB |
| `ae-xml` / `ae-xslt` | Streaming namespace-aware XML 1.0/XHTML parser; XPath 1.0 and XSLT 1.0 over the strict tree (paths, predicates, functions, templates, modes, vars, AVTs, copy, sort, keys) | XSLT recursion backstop 16,384 and cycle detection; no XSLT 2.0/XPath 2.0 features (matches reference crate scope) |
| `ae-shader` | WGSL/GLSL ES 3.00 parsing, semantic/type validation, MSL 3.x and SPIR-V 1.5 emission | Compiler/validator only; execution runs through the `ae-gpu` portable `Device` (native Metal on macOS when `MetalFfi` is provided; pure-Blood software core for the Vulkan portability path and helper tests), not native drivers directly |
| `ae-specgen` | JSON, WebIDL parser, SHA-256, embedded spec snapshots, deterministic HTML/CSS/WebIDL/AAM emitters and manifest | Emitted tables/manifest validated byte-identical to the Rust reference during the port; outputs are Rust-shaped source text because the crate's contract is spec-table generation |
| `ae-paint` / `ae-raster` / `ae-compositor` | Property trees, display list lowering, CPU rasterizer, hybrid GPU paths, tiling/schedule/present | Portable `Device` routes Metal to the native macOS driver when the `MetalFfi` capability is provided (with `needs` propagated through raster/paint/compositor/webgpu/shell); the pure-Blood software core remains the Vulkan portability path and helper-test path, and native Vulkan is absent. Flat rectangle edge snapping; output matches CPU within test bounds, not byte-identical for every fractional-edge fixture |

## Other reference-scope limits

These are not Blood-port regressions; they are limits of the corresponding Rust
crate that the port preserves deliberately:

- **`ae-dom`:** not implemented and not stubbed — `document.all`, manual slot
  assignment, declarative shadow adoption, focus delegation, node iterators,
  `Attr` wrappers (`createAttribute(NS)` returns data not nodes), `AbortSignal`
  listeners, trusted-event legacy aliases, running a custom element constructor
  as JavaScript `this`; `EditContext`, `execCommand`, `designMode`, and the
  AppKit `NSTextInputClient` binding are absent.
- **`ae-extensions`:** does not claim uBlock Origin, 1Password, React DevTools,
  or Vimium load or pass; no declarative-rule count cap.
- **`ae-audio`:** CPU gain-and-sum graph, no automation curve and no device
  output.
- **`ae-webnn`:** CPU element-wise `add`/`relu` only, up to 4,096 elements and
  32 nodes; no CoreML/BNNS/Metal.
- **`ae-webrtc`:** in-process SDP/ICE/loopback data message only; no DTLS,
  SRTP, SCTP, STUN, TURN, or sockets.
- **`ae-workers`:** in-process queues/frame clock, not OS threads, JS realms, or
  a display; service worker claims only existing clients after activation.
- **`ae-devtools`:** CDP subset plus BiDi `script.evaluate`; no WebDriver
  Classic, Perfetto, or full CDP.
- **`ae-shell`:** Wayland adapter does not provide a native Linux window; only
  macOS arm64 has a native window path.
- **`ae-renderer` / `ae-sandbox`:** Linux kernel enforcement is
  `PR_SET_NO_NEW_PRIVS` only; Linux arm64 native verification is not claimed.
- **`xtask`:** the Blood package is a port of the Rust xtask CLI; its
  `verify`/`perf` commands shell out to Cargo/Node for the **Rust** workspace
  gates. It is not the Blood Engine verification runner; use `blood check`,
  `blood test`, and `blood lint` for Blood Engine.
- **`fuzz`:** the Blood package mirrors deterministic totality/invariant and JIT
  differential checks; the Rust libFuzzer `fuzz/` workspace remains
  authoritative for coverage-guided fuzzing.

## Recommended follow-up order

1. Continue `ae-js-vm` in focused increments for the remaining gaps: native
   DOM/window/document wrappers, CSSOM/selection/shadow DOM/forms/canvas,
   CSS animation sampling → async-iterator `return()` promise disposal and
   exotic Proxy/per-invocation edges → WebAssembly imported functions/
   persistent instances/`externref`/tags → CSPRNG/Random propagation deep into
   WebCrypto and public/private JWK export metadata → Intl/Temporal locale/
   segmenter/accessor legacy edges → stream byte/BYOB/backpressure semantics →
   weak-sweep cell reclamation and JIT/GC hooks. Re-run the full
   `blood check && blood test` after each increment because adapted tests assert
   current arena behavior and `ae-testing`/`ae-jit`/shell tests may need
   expectations updated.
2. Continue native GPU coverage: validate native Vulkan on Linux when a Linux
   Vulkan runtime is available, keep pure-Blood `software.blood` as the
   portability/helper path, and maintain the `allow_ffi: true` +
   `provide { ae.gpu.MetalFfi }` propagation through `ae-raster`,
   `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell` if portable
   `Device` signatures change. Treat the Metal/AppKit C shims as native attack
   surfaces.
3. Harden and interop-test `ae-net` TLS 1.3/X.509/QUIC/HTTP/3 against external
   stacks, audit the clean-room crypto, and close the documented gaps: native
   keychain/live OCSP-CRL fetch/revocation callbacks, seeded P-521 client
   signing, TCP 0-RTT application records, RFC 9002 per-frame priority/in-flight
   epoch weighting and transport-parameter limit negotiation, Alt-Svc/dynamic
   QPACK/server-push consumption in `HttpClient`, and encrypted DNS transports.
4. Continue focused per-package `blood lint` cleanup on behavior-sensitive code
   and non-test source from the current 2,099 findings (`errors=0`; see
   [TESTING.md](TESTING.md#lint-status)).
5. Re-validate clean-room parsers/codecs against pinned Rust corpora where
   feasible (url/IdnaTestV2, WPT CSS syntax/selectors/cascade, html5lib, MIME
   types, encoding, codec/text fixtures) and record results in package
   `PORT_STATUS.md` files; keep `blood test fuzz --fuzz 8` in the loop for
   decoder/JIT changes.

## See also

- [STATUS.md](STATUS.md) — verification snapshot and coverage.
- [CRATE_MAP.md](CRATE_MAP.md) — crate-by-crate mapping and status.
- [ARCHITECTURE.md](ARCHITECTURE.md) — how the adaptations fit together.
- [SECURITY.md](SECURITY.md) — security implications of the gaps above.
- [TESTING.md](TESTING.md) — commands, fuzz harnesses, skips, fixtures, lint.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release verification flow.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target mapping.
- [`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md) and
  the other ten package `PORT_STATUS.md` files — primary package-level records.
