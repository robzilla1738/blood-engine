# Security Posture

> **Experimental, pre-alpha software — not for production use.**
> Blood Engine is a research port of Aux Engine to the pre-alpha Blood 0.0.26
> language. Use controlled test pages and inputs in an isolated development
> environment. Do not expose it to untrusted web content, use it with sensitive
> accounts or credentials, or rely on it for confidentiality, integrity, or
> isolation guarantees.

The Rust reference's policy is in [`../../SECURITY.md`](../../SECURITY.md);
this page records the additional and changed risks specific to Blood Engine.
Report vulnerabilities privately as described in the Rust reference policy
(below). For engine-wide reference limits also see
[`../../docs/STATUS.md`](../../docs/STATUS.md) and
[`../../SPEC.md`](../../SPEC.md); the specification describes a target
architecture, not a certified implementation.

## What "passes" does and does not mean

- `blood check` and `blood test` (3,815 passed, 0 failed, 3 skips at the
  recorded snapshot) verify the ported API surface and ported test suite. They
  are **not** a security audit or full conformance run. Test fixtures are
  curated slices, not complete WPT/Test262 corpora.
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

- **TLS is not an encrypted channel in this port.** `ae-net`'s TLS module
  implements a clean-room control plane (ALPN negotiation, SNI/server-name
  validation, certificate decision policy, root store, verifier hook) with an
  **unencrypted in-band handshake**. Record encryption, key exchange, and
  X.509 chain validation are absent (see
  `crates/ae-net/tls.blood` and [PARITY.md](PARITY.md#networking-ae-net)).
  Never send secrets over an `https://` fetch in Blood Engine; the scheme does
  not provide transport security here.
- **QUIC and HTTP/3 are in-memory models.** There is no UDP socket, TLS 1.3
  record protection, or dynamic QPACK table; encrypted DNS transports
  (DoH/DoT/DoQ) are absent and only plaintext DNS resolution exists.
- **HTTP/2 and HTTP/3 wire codecs are clean-room ports** with validation and
  limits, but have not been fuzzed or audited in Blood Engine. Client timeouts
  exist to bound blocking fetches, not to make hostile servers safe.
- **Test servers are loopback/scripted.** `ScriptedServer` and TLS loopback
  tests bind loopback sockets; they do not exercise live internet peers.

## Cryptography

- **Unaudited clean-room crypto.** `ae-storage.crypto` implements SHA digests,
  HMAC, HKDF, PBKDF2, AES-GCM/CBC/CTR/KW, Ed25519, X25519, ECDSA P-256/384/521,
  and RSA-OAEP/PSS/PKCS1-v1_5 in pure Blood. These implementations are not
  externally audited, have not been checked for constant-time behavior or
  side-channel resistance, and have no FIPS or hardware-backed key storage
  claims. Assume no production-grade security.
- **JS WebCrypto coverage is partial.** The `ae-js-vm` `crypto.subtle` bridge
  wires only `digest` (SHA-1/256/384/512) and HMAC; AES/ECC/RSA/derive/
  `getRandomValues`/`randomUUID` are not wired into JS.
- **WebAuthn is a software test authenticator.** It is an in-process ceremony
  state machine with P-256 ES256 signatures; it does not open a platform
  dialog, speak CTAP, or emit a CBOR attestation object, and must not be treated
  as a security key.
- **FedCM and device APIs are mediation models.** FedCM returns credentials
  only after embedder mediation; device reads remain hidden until the embedder
  grants them.
- **Randomness.** Tests/tools that need entropy use explicit `std.sys.Random`
  services. `ae-wasm`'s JIT leaf path uses a deterministic fallback blinding key
  because the Blood `Instance` API has no `Random` service; this is a
  compile-time constant blinding measure, not a security boundary.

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

- `ae-js-vm` is a **partial** arena interpreter. Missing language/runtime
  features (generators/async, Proxy/Reflect, modules, WebAssembly JS API, full
  WebCrypto, DOM/fetch/streams, etc.) mean scripts can fail, behave differently
  from the Rust reference, or observe incomplete semantics. Do not rely on
  incomplete features for isolation or correctness.
- The arena VM is not a hardened JavaScript sandbox. It has no moving GC or JIT
  hook parity, limited host integration, and no moving-GC/JIT deopt security
  model. `Realm.eval` should be treated as executing trusted/controlled test
  scripts.
- Blood has compile/runtime budget traps (`step_budget_exceeded`,
  `heap_budget_exceeded`, `buffer_copy_budget_exceeded`) and the crate uses
  bounds checks, but resource-exhaustion resistance under adversarial pages is
  not established.
- Web platform globals (`document`, DOM events, fetch/streams, Web Animations,
  CSSOM) are absent from the arena VM; host surfaces (`RuntimeDomHost`,
  `ae-embed`, `ae-devtools`) are driven directly in tests. Missing host
  retention is not a security isolation feature.

## Graphics, codecs, and parsers

- `ae-gpu` executes shaders on a pure-Blood software core over `ae-shader` IR.
  Native Metal/Vulkan drivers are not linked (no GPU driver attack surface in
  this port, and no native GPU acceleration). Hardware/process isolation
  assumptions from the Rust reference do not carry over.
- Clean-room parsers/codecs (`ae-html`, `ae-css`, `ae-xml`, `ae-url`,
  `ae-encoding`, `ae-codec`, `ae-pdf`, `ae-shader`, `ae-wasm`, `ae-js-vm`) are
  written to be total and bounds-checked with explicit size limits (for
  example `MAX_IMAGE_BYTES` 64 MiB, `MAX_PDF_BYTES` 8 MiB, decompressed stream
  caps, HTML/XML nesting limits), but they have not been fuzzed or audited in
  Blood Engine. Malformed input is processed at your own risk.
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
- Include the affected revision (Blood Engine commit, Blood toolchain version
  0.0.26, OS/architecture), expected versus actual behavior, impact, and a
  minimal reproduction with credentials and personal data removed.
- There are no supported release branches; development targets `main`.

## Related documents

- [PARITY.md](PARITY.md) — full gap and adaptation detail.
- [STATUS.md](STATUS.md) — verification snapshot and coverage.
- [ARCHITECTURE.md](ARCHITECTURE.md) — arena VM, software GPU, FFI bridges.
- [`../../SECURITY.md`](../../SECURITY.md) — Rust reference security policy.
- [`../../docs/STATUS.md`](../../docs/STATUS.md) — Rust reference status.
