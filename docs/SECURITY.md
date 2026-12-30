# Security Posture

> **Experimental, pre-alpha software — not for production use.**
> Blood Engine 0.1.0 is a research port of Aux Engine to the pre-alpha Blood
> 0.0.26 language. Use controlled test pages and inputs in an isolated
> development environment. Do not expose it to untrusted web content, use it
> with sensitive accounts or credentials, or rely on it for confidentiality,
> integrity, or isolation guarantees.

The Rust reference's policy is in [`../../SECURITY.md`](../../SECURITY.md);
this page records the additional and changed risks specific to Blood Engine.
Report vulnerabilities privately as described in the Rust reference policy
(below). For engine-wide reference limits also see
[`../../docs/STATUS.md`](../../docs/STATUS.md) and
[`../../SPEC.md`](../../SPEC.md); the specification describes a target
architecture, not a certified implementation.

## What "passes" does and does not mean

- `blood check` and `blood test` (4,118 passed, 0 failed, 3 skipped
  at the recorded snapshot) verify the ported API surface and ported test
  suite. `blood test fuzz --fuzz 8` runs 7 seeded fuzz targets for 8 cases each;
  it is a local determinism/totality check, not a coverage-guided fuzzing
  campaign. None of these are a security audit or full conformance run. Test
  fixtures are curated slices and embedded corpora, not complete WPT/Test262
  runs.
- The Rust reference's proof artifacts (Verus/Kani models, SMT checks, Miri
  runs, fuzzing) did not certify Blood Engine. `ae-gc` and `ae-url` mirror some
  Kani/Verus proof obligations as ordinary Blood tests over concrete witnesses
  and bounded sweeps; these are **not formal proofs**. The full-domain GC
  compressed-pointer sweep is represented by a 1,000,000-offset window.
- The Blood compiler/toolchain itself is pre-alpha. The toolchain's own package
  documentation warns that Blood cryptography/TLS packages are early,
  pre-alpha, and unaudited. Blood Engine does not depend on Blood's `tls`
  package, but the compiler and standard library are not audited.

## Networking and transport assumptions

- **TLS 1.3 is implemented in clean-room Blood, but is not production
  security.** `ae-net` provides RFC 8446 wire messages and a client/server
  handshake state machine, record protection (AES-128/256-GCM,
  ChaCha20-Poly1305), X.509 PEM/DER validation with roots, name constraints,
  EKU, CRL/OCSP material and revocation hooks, OCSP responder signature
  verification, client authentication (Ed25519, RSA-PSS, and seeded
  deterministic ECDSA P-256/P-384; P-521), live PSK resumption/session-ticket
  storage and a 0-RTT early-data key schedule with TCP ticket APIs, IDNA host
  matching, RSA-PSS inference/SPKI, and exact civil-time validity bounds.
  However the crypto/TLS stack is **unaudited**, has no external
  interoperability tests, and has the specific gaps in
  [PARITY.md](PARITY.md#networking-ae-net): default `client_config` is
  structural-only (not trust-anchor authentication), there is no native
  keychain, no live OCSP/CRL fetcher or arbitrary revocation callbacks, seeded
  P-521 signing still requires randomness, TCP wrappers do not emit 0-RTT
  application records before handshake completion, and key material is not
  automatically zeroized (explicit `tls_zeroize_*`/ticket helpers only). Do not
  send secrets over an `https://` fetch in Blood Engine or rely on its transport
  for confidentiality or integrity.
- **QUIC and HTTP/3 have protected, compact state machines.** `quic_protection`,
  `quic_state`, `quic_udp`, `quic_recovery`, `h3_protected`, `h3_client`, and
  `qpack_dyn` provide packet/header protection, key update, Retry/version
  negotiation/coalescing, a protected connection state machine with 0-RTT
  packet transmission and rejection fallback, ECN marking/ACK_ECN response,
  PATH_CHALLENGE migration with per-path anti-amplification, NEW_TOKEN,
  stateless reset, active-limit CID rotation, key rotation, RFC 9002 congestion
  response, a frame-metadata retransmission ledger, loopback UDP transport, and
  HTTP/3 over protected QUIC with control streams (SETTINGS/GOAWAY/MAX_PUSH_ID/
  CANCEL_PUSH), server push basics and push cancellation, an explicit
  stream-state table, dynamic QPACK sessions with blocked-stream/capacity
  backpressure, and opt-in `HttpClient.with_http3(true)` persistent loopback
  sessions with GOAWAY drain and reconnect. They are not full RFC 9000/9001/
  9002/9114 implementations: the QUIC state machine is compact (no full
  RFC 9002 per-frame priority/in-flight epoch weighting; stream/CID transport
  limits are explicit API configuration), the `HttpClient` path does not
  integrate dynamic QPACK or consume server push, HTTP/3 is opt-in rather than
  Alt-Svc-driven, and there are no external interop tests. Treat them as
  unaudited experimental code.
- **Encrypted DNS transports (DoH/DoT/DoQ) are absent.** Only plaintext DNS
  resolution exists; `ResolverTransport` deliberately omits the encrypted
  variants.
- **HTTP/2 and HTTP/3 wire codecs are clean-room ports** with validation and
  limits, but have not been fuzzed or audited against hostile peers; the same
  applies to TLS, X.509, and QUIC. Client timeouts exist to bound blocking
  fetches, not to make hostile servers safe.
- **Test servers are loopback/scripted.** `ScriptedServer` and TLS/QUIC loopback
  tests bind loopback sockets; they do not exercise live internet peers.

## Cryptography

- **Unaudited clean-room crypto.** `ae-storage.crypto` implements SHA digests,
  HMAC, HKDF, PBKDF2, AES-GCM/CBC/CTR/KW, Ed25519, X25519, ECDSA P-256/384/521,
  and RSA-OAEP/PSS/PKCS1-v1_5 in pure Blood. These implementations are not
  externally audited, have not been checked for constant-time behavior or
  side-channel resistance, have no automatic key zeroization, and have no FIPS
  or hardware-backed key storage claims. Assume no production-grade security.
- **JS WebCrypto is broad but not secure randomness by default.** The
  `ae-js-vm` `crypto.subtle` bridge now covers digest/HMAC, AES-GCM/CBC/CTR/KW,
  HKDF/PBKDF2, ECDSA/ECDH, RSA-OAEP/PSS/PKCS1-v1_5, Ed25519, X25519,
  import/export (raw/JWK/SPKI/PKCS8), derive/sign/verify/encrypt/decrypt/
  wrap/unwrap (AES-KW, AES-GCM, AES-CBC, AES-CTR, RSA-OAEP), `getRandomValues`,
  and `randomUUID`, with JWK metadata validation (`kty`/`alg`/`use`/`key_ops`/
  `ext`) and secret-key JWK export metadata. Its default per-realm
  CSPRNG is deterministically seeded from realm state because `std.sys.Random`
  capabilities cannot be propagated through the native call path; tests can
  seed with `Interp.seed_crypto_random()`. Do not rely on `getRandomValues` or
  `randomUUID` for secrecy in this port. Public/private RSA/EC JWK export
  metadata is omitted.
- **WebAuthn is a software test authenticator.** It is an in-process ceremony
  state machine with P-256 ES256 signatures; it does not open a platform
  dialog, speak CTAP, or emit a CBOR attestation object, and must not be treated
  as a security key.
- **FedCM and device APIs are mediation models.** FedCM returns credentials
  only after embedder mediation; device reads remain hidden until the embedder
  grants them.
- **Blinding/randomness.** Tests/tools that need entropy use explicit
  `std.sys.Random` services. `ae-wasm`'s JIT leaf path uses a deterministic
  fallback blinding key because the Blood `Instance` API has no `Random`
  service; this is a compile-time constant blinding measure, not a security
  boundary.

## Sandboxing and process isolation

- **macOS:** `ae-sandbox` applies a real strict Seatbelt profile through
  `sandbox_init` (`(version 1) (deny default) (allow sysctl-read)`), and
  `ae-renderer` verifies that `/etc/hosts` reads are denied. The profile limits
  filesystem, network, Mach lookup, and exec access. It is only as strong as
  Seatbelt and the audited FFI symbols in `ae-sandbox/package.blood`.
- **Linux:** only `prctl(PR_SET_NO_NEW_PRIVS)` is enforced. **seccomp-BPF and
  Landlock are policy models, not kernel-enforced filters.** `ae-renderer`'s
  forbidden-read check returns true on non-macOS without testing anything.
- **Descriptor inheritance:** Blood has no `pre_exec` hook, so
  `ae-sandbox.spawn_sandboxed_child` temporarily binds the child socket end to
  fd 3 in the parent around the spawn and restores any prior descriptor. This
  window is process-wide rather than confined to the forked child; avoid
  concurrent spawns and do not assume concurrent operations cannot observe the
  temporary descriptor layout.
- **In-process backend:** `ae-kernel.KernelSandbox.InProcess` is a
  socket-only test backend without OS sandboxing; it must not be used as a
  security boundary.
- **Renderer entry point:** `ae-renderer` applies the sandbox before reading
  IPC bytes and validates handshake/wire messages, but its coverage and the
  kernel's process model have not been audited in the Blood port. Wayland/Linux
  native window support is not provided by `ae-shell`.

## FFI bridges and native code

Blood source has no `unsafe`, but native calls and C code exist:

- **`ae-appkit`:** a 486-line C/Objective-C shim (`appkit_bridge.c`) makes
  monomorphic `objc_msgSend` calls into AppKit/Foundation/CoreGraphics/
  CoreFoundation and uploads CPU RGBA frames as `CGImage`. It is not memory-safe
  Rust-style code; bugs in the C shim or AppKit interactions are native risks.
  The window requires the main thread; misuse of `Window` handles or omitted
  `Window.release` can leak native resources.
- **`ae-gpu` native Metal:** the portable `Device` Metal backend and the
  explicit `MetalDevice` API use a 1,724-line C shim (`metal_bridge.c`) behind
  the safe `MetalFfi` service to call Metal/Foundation on macOS arm64.
  Workspace manifests grant `Dep { allow_ffi: true }` on `ae-gpu` in
  `ae-raster`, `ae-compositor`, `ae-webgpu`, and `ae-paint`, and `ae-shell`
  grants `allow_ffi: true` on `ae-gpu`, `ae-raster`, `ae-compositor`, and
  `ae-paint`; their tests/`main` roots provide `ae.gpu.MetalFfi`. Off Apple
  platforms the shim compiles to stubs and `BackendKind.Metal` returns
  `BackendUnavailable`. When enabled it adds native driver/buffer lifetime risk
  (explicit release required), and its live tests run on this macOS arm64 host
  only. The pure-Blood `software.blood` core remains the no-FFI path for the
  Vulkan portability surface and helper tests; native Vulkan is absent and
  `vulkan/mod.blood` preserves typed-error/software behavior.
- **`ae-sandbox`:** imports `sandbox_init`, `sandbox_free_error`, `prctl`,
  `strlen`, `memcpy`, `dup2`, `fcntl`, and `close` through the safe
  `OsSandbox` extern service. Wrong profile strings/arguments, fd races, or
  caller misuse can weaken or break isolation; treat it as a minimal audited
  surface, not a hardened sandbox stack.
- **`ae-embed-ffi`:** exports `aux_engine_abi_version` and `aux_engine_eval` as
  C ABI. Every call checks pointers, UTF-8, and lengths and reports failures as
  status codes; each eval builds a fresh realm (no handle survives across
  calls). Callers must still pass valid buffers/capacities; the ABI is not
  hardened against side channels or resource exhaustion, and `out_len` is
  `*mut u64` (binary-compatible with `size_t *` on 64-bit hosts, header spelling
  differs from `size_t *`).
- **`bindings`:** the Blood package models the binding contract (`Native`
  service); it is not a compiled FFI binding library. `ae-embed-ffi` holds the
  exported symbols.
- **`ae-a11y`:** the macOS accessibility adapter is a pure-Blood data model
  with no AppKit link; any future native bridge must validate before crossing
  FFI.

## JavaScript VM and resource limits

- `ae-js-vm` is still a **partial** arena interpreter (166 tests). It now
  implements generators/async (including async-generator `yield*` awaiting),
  Promise species, Proxy/Reflect with common trap invariants, module linking/
  TLA/dynamic import/deferred and source-phase modules/data maps,
  `import.meta.resolve`, a WebAssembly JS API, broad WebCrypto (including
  AES-GCM/CBC/CTR/RSA-OAEP and AES-KW wrapping), Intl/Temporal, `Blob`/`File`,
  streams, `Headers`/`Request`/`Response`/`fetch` objects, Web Animations
  basics, `EventTarget`, `window`/`self`/`frames` aliases, explicit WeakRef/
  FinalizationRegistry sweeps, and ShadowRealm, but retains the gaps in
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate): native DOM/window/document
  wrappers and CSSOM/selection/shadow DOM/canvas/forms/navigation are absent
  (with no CSS animation sampling), exotic Proxy invariants remain partial,
  WebAssembly rejects imported JS functions and replays instances per call,
  crypto defaults to deterministic per-realm randomness with omitted
  public/private JWK export metadata, Intl/Temporal is a deterministic
  English/Western subset, host trait objects are not retained, weak sweeps do
  not reclaim arena cells, and there is no moving-GC/JIT deopt security model.
  Do not rely on incomplete features for isolation or correctness.
- The arena VM is not a hardened JavaScript sandbox. `Realm.eval` should be
  treated as executing trusted/controlled test scripts. There is no moving-GC/
  JIT deopt security model, and missing host retention is not a security
  isolation feature.
- Blood has compile/runtime budget traps (`step_budget_exceeded`,
  `heap_budget_exceeded`, `buffer_copy_budget_exceeded`) and the crate uses
  bounds checks, but resource-exhaustion resistance under adversarial pages is
  not established.
- Native DOM/CSSOM web platform globals (`document`, native DOM wrappers, DOM
  events, CSSOM) remain absent from the arena VM, as does renderer-driven CSS
  animation sampling; streams, fetch objects, `EventTarget`, Web Animations
  basics, and `window`/`self`/`frames` aliases exist. Host surfaces
  (`RuntimeDomHost`, `ae-embed`, `ae-devtools`) are driven directly in tests.

## Graphics, codecs, and parsers

- `ae-gpu` routes its portable `Device` Metal backend to the native Metal
  driver on macOS arm64 when the `MetalFfi` capability is provided by an
  `allow_ffi: true` root; the pure-Blood software core over `ae-shader` IR backs
  the Vulkan portability path and helper tests. No native Vulkan driver is
  linked.
- Clean-room parsers/codecs (`ae-html`, `ae-css`, `ae-xml`, `ae-url`,
  `ae-encoding`, `ae-codec`, `ae-pdf`, `ae-shader`, `ae-wasm`, `ae-js-vm`) are
  written to be total and bounds-checked with explicit size limits (for example
  `MAX_IMAGE_BYTES` 64 MiB, `MAX_PDF_BYTES` 8 MiB, decompressed stream caps,
  HTML/XML nesting limits), and `fuzz` mirrors totality/invariant checks for
  several decoders. They have not been independently audited and the Blood
  `fuzz` package is not a coverage-guided fuzzing campaign. Malformed input is
  processed at your own risk.
- `ae-codegen`/`ae-jit`/`ae-wasm` do not map executable pages in Blood; leaves
  execute through safe byte-stream emulators. This avoids native W^X risks but
  is not equivalent to the Rust JIT's performance or verified execution model.

## Reporting a vulnerability

Follow the Rust reference [security policy](../../SECURITY.md):

- Keep reports out of public issues, pull requests, and CI logs.
- Use GitHub **Security → Report a vulnerability** if available; otherwise
  contact the maintainer privately through the contact information on
  [the maintainer's profile](https://github.com/robzilla1738). If no private
  channel is available, request one in an issue without disclosing details.
- Include the affected revision (Blood Engine commit, release **0.1.0**, Blood
  toolchain version **0.0.26**, OS/architecture), expected versus actual
  behavior, impact, and a minimal reproduction with credentials and personal
  data removed.
- There are no supported release branches; development targets `main`.

## Related documents

- [PARITY.md](PARITY.md) — full gap and adaptation detail.
- [STATUS.md](STATUS.md) — verification snapshot and coverage.
- [ARCHITECTURE.md](ARCHITECTURE.md) — arena VM, GPU/native Metal, FFI bridges.
- [`../../SECURITY.md`](../../SECURITY.md) — Rust reference security policy.
- [`../../docs/STATUS.md`](../../docs/STATUS.md) — Rust reference status.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release verification flow.
