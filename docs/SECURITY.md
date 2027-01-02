# Security Posture

> **Experimental, pre-alpha software — not for production use.**
> Blood Engine 0.1.0 is a research port of Aux Engine to the pre-alpha Blood
> 0.0.26 language. Use controlled test pages and inputs in an isolated
> development environment. Do not expose it to untrusted web content, use it
> with sensitive accounts or credentials, or rely on it for confidentiality,
> integrity, or isolation guarantees.

The Rust reference's policy is in [`SECURITY.md`](https://github.com/robzilla1738/aux-engine/blob/main/SECURITY.md);
this page records the additional and changed risks specific to Blood Engine.
Report vulnerabilities privately as described in the Rust reference policy
(below). For engine-wide reference limits also see
[`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) and
[`SPEC.md`](https://github.com/robzilla1738/aux-engine/blob/main/SPEC.md); the specification describes a target
architecture, not a certified implementation.

## What "passes" does and does not mean

- `blood check` and `blood test` (6,557 passed, 0 failed, 8 skipped at the
  final recorded macOS snapshot on code tree `0c69d1332`) verify the ported
  API surface and ported test suite. Final GitHub Actions run `53320817079`
  passed all six jobs: macOS arm64 6,557/6,557 passed (8 skipped), Linux
  arm64 and Linux x86-64 each 6,508/6,508 passed (57 skipped). Historical
  Docker evidence: the fresh Docker **Ubuntu 24.04 arm64** full `blood test`
  on the wave-2 merged tree passed **6,445/6,445, 0 failed, 57 skipped,
  0 refused** (`blood check` ok); a prior cloud Linux x86_64 Ubuntu 24.04 VM
  run on the GC/crypto tree passed **6,448/6,448, 0 failed, 57 skipped,
  0 refused** (see [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md); active
  Linux verification now uses GitHub-hosted CI and E2B Linux); the
  pre-wave-2 tree passed 6,105/6,105 with 125 skips. Earlier live x86_64
  evidence (pre-wave) was 4,542 passed / 37 skips.
  `blood test fuzz --fuzz 8` runs 88 seeded fuzz targets for 8 cases each and
  skips 174 non-seeded tests; it is a local determinism/totality check, not a
  coverage-guided fuzzing campaign. None of these are a security audit or full
  conformance run. Test262 selected 9-suite scope (tier0 1,328/1,328, tier1
  377/1,328, tier2 1,311/1,328, tier3 949/1,328 matching Rust tier-for-tier)
  and WPT 677/678 in the four css suites are recorded conformance evidence,
  not complete corpora; test fixtures are curated slices and embedded corpora,
  not complete WPT/Test262 runs. Live Chrome/WindowServer/Wayland/Linux x86_64
  evidence remains absent, 60 upstream shell test functions are unported, and
  PDF JPX/JBIG2/encryption, kernel execve/seccomp storage binary and renderer
  reader thread, net mio/OS reactor and in-flight cancellation, and legacy
  compatibility APIs remain gaps.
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
  deterministic ECDSA P-256/P-384/P-521; P-521), live PSK
  resumption/session-ticket storage and a 0-RTT early-data key schedule with
  TCP ticket APIs and HTTP/1.1 early request retry fallback, IDNA/punycode host
  matching, RSA-PSS inference/SPKI restrictions, and exact civil-time validity
  bounds. Explicit loopback OCSP/CRL fetch helpers, T114 `_with_config`
  fetch/plan helpers accepting a caller `ClientConfig` (pinned verifier or
  explicit trust roots, loopback accept/reject tested), an OCSP request nonce
  extension encoding, OCSP `requestorName` encoding plus response nonce echo/
  freshness verification, T119 per-plan TLS configuration and verified
  fetch/refresh helpers, explicit `ServerConfig` refresh helpers, and an opt-in
  macOS `KeychainFfi` bridge (`keychain_bridge.c`) providing keychain-backed
  PEM bundle adapters were added. T135 adds dedicated proxy TLS trust
  configuration, IPv6 CIDR bypass, and DoT resolver proxy over HTTP/HTTPS/
  SOCKS5 CONNECT, and ran standalone loopback interop probes against OpenSSL
  3.6.3 (Blood client ↔ `openssl s_server` TLS 1.3 ALPN `http/1.1`/pinned TLS
  GET/wrong-pin rejection/TLS 1.2 fail-closed; `openssl s_client` ↔ Blood
  server Verification OK/TLS 1.3/AES-128-GCM/rsa_pss/ALPN/HTTP 200). T151 made
  certificate issuer verification the default on every product TLS path; T172
  added typed certificate errors, strong-crypto chain checks, CT SCT
  verification, CRLite cascading Bloom filters, a partition-isolated session/
  KX-hint store, certificate exceptions/interstitials, ECH config/acceptance,
  and client-certificate import/selection; T185/T194/T203 added Clear-Site-
  Data, persistent HSTS/cookies, two-tier disk cache/memory LRU/SWR,
  No-Vary-Search, byte ranges/206 partial cache, 304 revalidation, and a
  polled `NetworkService`/H2 pool; T190 added SVCB/HTTPS DNS/Happy Eyeballs
  v3, H3 SETTINGS validation, 64 KiB HTTP/1.1 header lines, MIME/CSP/CORS
  fixes; T215 added stale-if-error fallback, bounded SWR drain/telemetry,
  disk index SHA-256 digests, and partial persistence; T228 added Brotli
  `Content-Encoding: br`. These remain **unaudited** and loopback-only. However
  the crypto/TLS stack is **unaudited**, external interop evidence is limited
  to those loopback TLS 1.3/HTTP/1.1 probes (no external QUIC/HTTP/3/DNS
  interop), and it has the specific gaps in
  [PARITY.md](PARITY.md#networking-ae-net): default `client_config` is
  structural-only (not trust-anchor authentication), the default login-keychain
  path is live-unverified and non-macOS keychains are stubs returning
  `Unavailable`, revocation remains snapshot-based with explicit refresh
  helpers (no in-handshake fetch, background scheduler, or arbitrary
  function-pointer callbacks; default fetch helpers still use structural TLS
  checks), HTTP/2 0-RTT is not attempted, and key material is not
  automatically zeroized (explicit helpers only). Do not send secrets over an
  `https://` fetch in Blood Engine or rely on its transport for confidentiality
  or integrity.
- **QUIC and HTTP/3 have protected, compact state machines.** `quic_protection`,
  `quic_state`, `quic_params`, `quic_udp`, `quic_recovery`, `h3_protected`,
  `h3_client`, and `qpack_dyn` provide packet/header protection, key update,
  Retry/version negotiation/coalescing, a protected connection state machine
  with 0-RTT packet transmission and rejection fallback, automatic TLS
  `quic_transport_parameters` extension 0x0039 exchange with negotiated flow/
  stream/CID/idle-timeout limits, connection close/draining and idle-timeout
  states, ECN marking/ACK_ECN response, PATH_CHALLENGE migration with per-path
  anti-amplification, NEW_TOKEN, stateless reset, active-limit CID rotation,
  key-phase update, NewReno congestion plus advisory pacing, a frame-metadata
  retransmission ledger, loopback UDP transport, and HTTP/3 over protected QUIC
  with control streams (SETTINGS/GOAWAY/MAX_PUSH_ID/CANCEL_PUSH), server push,
  push cancellation, push-to-cache (RFC 9111 storability), an explicit
  stream-state table, dynamic QPACK sessions with blocked-stream/capacity
  backpressure, RFC 7838 Alt-Svc auto-upgrade/fallback, and
  `HttpClient.with_http3(true)` persistent loopback sessions with GOAWAY drain
  and reconnect. They are not full RFC 9000/9001/9002/9114 implementations: the
  QUIC state machine is compact (no full RFC 9002 frame packing or enforced
  pacing scheduler; 0-RTT uses conservative pre-peer-parameter defaults;
  automatic key rotation is count-based; closing before 1-RTT keys omits a
  long-header close frame), HTTP/3 dynamic QPACK encoder acknowledgment
  heuristics remain compact, pushed `:path` extraction decodes static-QPACK
  PUSH_PROMISE blocks only, and there are no external interop tests. Treat them
  as unaudited experimental code.
- **Encrypted DNS transports and proxies are loopback-tested experimental code.**
  DoH (HTTP/1.1 POST/GET, gzip/deflate `Content-Encoding`, opt-in HTTP/2 via
  `HttpClient`, and opt-in HTTP/3 over protected QUIC with loopback GET and
  pinned-config POST, PSK resumption, and per-transport proxy routing), DoT
  (connection-reuse helper, PSK resumption, and T135 HTTP/HTTPS/SOCKS5 CONNECT
  proxy with reuse), and DoQ (protected QUIC with address failover) are
  implemented with EDNS(0) OPT helpers and automatic
  `ResolverOptions.edns`/`edns_do_bit` OPT attachment plus an opt-in retry
  policy. HTTP proxy (`CONNECT`/absolute-form, Basic auth, bypass rules
  including IPv4 and T135 IPv6 CIDR/port wildcards, pool isolation, redirects),
  SOCKS5 (`socks5://`/`socks5h://`, no-auth/userpass, CONNECT host/IP),
  HTTPS proxy URLs (TLS-to-proxy CONNECT with nested TLS target and T135
  dedicated proxy TLS trust config), and DoH-over-proxy are implemented and
  loopback-tested. Remaining gaps: no system-resolver integration, DNSSEC,
  TSIG, or EDNS COOKIE/ECS policy; default `resolve_with` remains
  single-attempt with a new connection per query for HTTP/1.1 DoH and default
  DoT; DoQ has no 0-RTT/resumption or retry tokens; retry is same-transport
  only; no PAC fetching or in-client PAC evaluation, proxy auth is Basic only
  for HTTP/HTTPS and SOCKS5 supports no-auth/userpass only, no
  Digest/NTLM/Negotiate proxy auth, no DoQ/plaintext resolver proxy, no
  MASQUE/CONNECT-UDP or HTTP/3-over-proxy (ALPN `h3` is filtered when a proxy
  is active), and no proxy TLS resumption/0-RTT; proxy tests are loopback
  only, with OpenSSL 3.6.3 TLS 1.3/HTTP/1.1 loopback probes as the only
  external-process interop evidence. No external DNS/TLS/QUIC endpoint was
  contacted.
- **HTTP/2 and HTTP/3 wire codecs are clean-room ports** with validation and
  limits, but have not been audited against hostile peers; the same applies to
  TLS, X.509, QUIC, and the encrypted DNS transports. Client timeouts exist to
  bound blocking fetches, not to make hostile servers safe; the in-crate TLS
  handshake after TCP connect still uses blocking record reads not individually
  bounded by the socket timeout.
- **Test servers are loopback/scripted.** `ScriptedServer`, TLS/QUIC loopback
  tests, and DNS/revocation loopback fixtures bind loopback sockets or use
  in-memory fixtures; T135's OpenSSL 3.6.3 probes were loopback local CLI
  processes outside the default suite and do not exercise live internet peers.

## Cryptography

- **Unaudited clean-room crypto.** `ae-storage.crypto` implements SHA digests,
  HMAC, HKDF, PBKDF2, AES-GCM/CBC/CTR/KW, Ed25519, X25519, ECDSA P-256/384/521,
  and RSA-OAEP/PSS/PKCS1-v1_5 in pure Blood. These implementations are not
  externally audited, have not been checked for constant-time behavior or
  side-channel resistance, have no automatic key zeroization, and have no FIPS
  or hardware-backed key storage claims. Assume no production-grade security.
- **JS WebCrypto is broad; CSPRNG seeding is not an audited security
  boundary.** The `ae-js-vm` `crypto.subtle` bridge covers digest/HMAC,
  AES-GCM/CBC/CTR/KW, HKDF/PBKDF2, ECDSA/ECDH, RSA-OAEP/PSS/PKCS1-v1_5,
  Ed25519, X25519, import/export (raw/JWK/SPKI/PKCS8), derive/sign/verify/
  encrypt/decrypt/wrap/unwrap (AES-KW, AES-GCM, AES-CBC, AES-CTR, RSA-OAEP),
  `getRandomValues`, and `randomUUID`, with JWK metadata validation (`kty`/
  `alg`/`use`/`key_ops`/`ext`), cross-algorithm mismatch rejection, and JWK
  export metadata (`alg`/`ext`/`key_ops`) for secret and public/private
  RSA/EC/OKP keys. Each realm's CSPRNG is seeded at creation from
  `std.sys.Random`; capability-free trait/WebDriver/Test262 boundaries pass
  entropy explicitly, and ShadowRealm/Worker realms derive distinct keys from
  the host system-entropy root. Tests that need reproducibility can still call
  `Interp.seed_crypto_random()`. The crypto and RNG implementations remain
  unaudited, so do not rely on `getRandomValues` or `randomUUID` for
  production secrecy in this port.
- **Deterministic signers are unaudited.** Seeded deterministic ECDSA
  P-256/P-384/P-521 (`tls_ecdsa_det.blood`, RFC 6979-style HMAC-DRBG nonces
  mixed with client entropy) and seeded RSA-PSS EMSA-PSS derivation are
  implemented for random-free client authentication/testing; their side-channel
  and edge-case behavior has not been audited.
- **Native Keychain access is opt-in and narrow.** `ae-net`'s
  `keychain_bridge.c`/`KeychainFfi` exposes macOS generic-password
  `SecItem*` calls and explicit-password isolated keychain helpers with no UI
  prompts. Only the isolated temporary-keychain fixture path was live-verified
  on macOS in a standalone copy outside the repository; the default
  login-keychain path is unverified, non-macOS builds are stubs, and the
  workspace does not grant `allow_ffi` on `ae-net` edges by default. SWR
  refreshes are deterministic and polled (no autonomous background thread;
  failed refreshes are counted but not automatically retried/backed off), and
  stale-if-error fallback does not cover range requests.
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
- **Linux default path:** `apply_current_process_sandbox`/`spawn_sandboxed_child`
  still enforce only `prctl(PR_SET_NO_NEW_PRIVS)`. `ae-renderer`'s
  forbidden-read check returns true on non-macOS without testing anything.
  seccomp-BPF and Landlock remain **policy models** on this default path.
  T159 adds per-role macOS Seatbelt profiles (renderer/decoder/network/storage/
  gpu/extension-host), scoped-profile validation/rejection, and scoped
  `SandboxScope` directory/environment validation on the spawn path; namespace
  isolation remains a policy model.
- **Opt-in Linux kernel enforcement (`LinuxSandboxFfi`):** T103 added
  `sandbox_bridge.c` (1,185 lines) behind the `LinuxSandboxFfi` extern service.
  `apply_linux_seccomp` installs a seccomp-BPF deny-list filter (audit
  architecture x86_64/aarch64, x32 range blocked, forbidden categories return
  `EPERM`, allow baseline); `apply_linux_landlock` probes Landlock ABI and
  applies `.NoFilesystem` or `.PartitionReadWrite` `PATH_BENEATH` rules via raw
  syscalls; `apply_linux_kernel_sandbox` runs Landlock then seccomp. The C shim
  was cross-compiled cleanly for Linux x86_64/aarch64 and its macOS stub path
  is linked/tested. T138 live probes on native aarch64 Docker (LinuxKit
  6.12.76) confirmed seccomp installation with a following `socket` returning
  `EPERM` and Landlock `.NoFilesystem`/`.PartitionReadWrite` apply; x86_64
  seccomp was only exercised under Docker qemu emulation, and kernel-side
  `ENOSYS`/`EOPNOTSUPP` handling remains verified by policy/error-mapping
  tests only. The seccomp
  filter is a documented deny-list (NetworkBroker does not filter socket
  domain/address by argument; DisplayBroker only restricts socket/socketpair to
  `AF_UNIX`); Landlock network/scoping rules (ABI 4+) are not installed;
  storage partition paths are caller-supplied; namespace isolation
  (`CLONE_NEW*`) remains a policy model only; callers must opt into
  `apply_linux_kernel_sandbox` to enforce it. Opt-in callers need
  `allow_ffi: true`, the two Linux bridge symbols in their root's
  `Ffi.symbols`, and `provide { LinuxSandboxFfi }`.
- **Descriptor inheritance:** `ae-sandbox.spawn_sandboxed_child` lifts both
  socket endpoints away from stdio (`F_DUPFD >= 3`), keeps the parent endpoint
  `FD_CLOEXEC`, and passes the child endpoint number in `AE_IPC_SOURCE_FD`; the
  child calls `adopt_inherited_ipc_fd()` to `dup2` it onto fd 3 before applying
  its sandbox (and `posix_bridge.c` likewise calls `dup2(inherit_fd, 3)` inside
  the forked child). Parent fd 3 is never modified.
- **In-process backend:** `ae-kernel.KernelSandbox.InProcess` is a
  socket-only test backend without OS sandboxing; it must not be used as a
  security boundary.
- **Renderer entry point:** `ae-renderer` applies the sandbox before reading
  IPC bytes and validates handshake/wire messages, but its coverage and the
  kernel's process model have not been audited in the Blood port. Wayland/Linux
  native window support is not provided by `ae-shell`.
- **POSIX descriptor and process bridges (T262/T277):** `ae-ipc`/`ae-kernel`
  now pass real shared-memory/sealed descriptors over `SCM_RIGHTS`, apply
  `SO_RCVTIMEO`/`SO_SNDTIMEO`, supervise a real forked OS storage child with
  SIGKILL/restart, and accept descriptor-bearing `LoadDocumentShm`/`AttachFonts`/
  `AttachRing`/sealed `BulkCommand` frames in the renderer; `ae-embed` adds an
  opt-in real OS child path. These C shims (`posix_bridge.c`, shared by
  `ae-ipc`, `ae-kernel`, and `ae-embed`; no separate `os_bridge.c` or
  `storage_bridge.c`) carry native fd/process-lifetime risk and are not
  independently audited: a leaked or reused descriptor, wrong ownership close,
  or fork-child failure is a native risk. The renderer protocol loop is still
  single-threaded (no dedicated reader thread), the storage child is fork-based
  without a separate execve/seccomp binary, macOS shm cannot grow past its
  initial mapping, and there is no retained kernel ring mapping/FrameReady
  demux yet.

## FFI bridges and native code

Blood source has no `unsafe`, but native calls and C code exist:

- **`ae-appkit`:** a 1,175-line C/Objective-C shim (`appkit_bridge.c`) makes
  monomorphic `objc_msgSend` calls into AppKit/Foundation/CoreGraphics/
  CoreFoundation and uploads CPU RGBA frames as `CGImage`. It is not memory-safe
  Rust-style code; bugs in the C shim or AppKit interactions are native risks.
  T179/T196 add rich input/IME/patch/surface state; T263/T266/T273 add the
  full `NSTextInputClient` protocol, `interpretKeyEvents:` routing, and
  `Window.set_frame`. The window requires the main thread; misuse of `Window`
  handles or omitted `Window.release` can leak native resources.
- **`ae-gpu` native Metal:** the portable `Device` Metal backend and the
  explicit `MetalDevice` API use a 2,462-line C shim (`metal_bridge.c`) behind
  the safe `MetalFfi` service to call Metal/Foundation/CoreFoundation/IOSurface
  on macOS arm64. T188 adds IOSurface shared surfaces and `MTLSharedEvent`
  timeline fences (live-tested same-process on macOS; cross-process handoff,
  asynchronous fence waits, and non-coherent paths are untested).
  Workspace manifests grant `Dep { allow_ffi: true }` on `ae-gpu` in
  `ae-raster`, `ae-compositor`, `ae-webgpu`, and `ae-paint`, and `ae-shell`
  grants `allow_ffi: true` on `ae-gpu`, `ae-raster`, `ae-compositor`, and
  `ae-paint`; their tests/`main` roots provide `ae.gpu.MetalFfi` and
  `ae.gpu.VulkanFfi`. Off Apple
  platforms the Metal shim compiles to stubs and `BackendKind.Metal` returns
  `BackendUnavailable`; portable Vulkan routes to native `VulkanDevice` on
  Linux and returns `BackendUnavailable` off Linux/missing `libvulkan.so.1`.
  When enabled these add native driver/buffer lifetime risk
  (explicit release required); Metal live tests run on this macOS arm64 host
  only, while T141 live Vulkan compute is verified on lavapipe (x86_64 Ubuntu
  24.04 in-tree test returning `[7, 11, 17, 27]`; native aarch64 Docker probe
  returning 42), with no physical GPU and non-coherent paths untested.
- **`ae-gpu` native Vulkan:** `vulkan_bridge.c` (2,302 lines) loads
  `libvulkan.so.1` via `dlopen`/`dlsym` and declares Vulkan 1.3 ABI structs/
  functions directly, behind the safe `VulkanFfi` service and `VulkanDevice`
  API. It was cross-compiled cleanly for Linux x86_64/aarch64 and its macOS
  stub symbols link and are tested; T141 exercised live lavapipe loader/device
  creation, SPIR-V module/pipeline compilation, buffer mapping, compute
  submission, and readback on x86_64/aarch64 Linux (no physical GPU,
  non-coherent paths untested, many live Linux features unverified). It adds
  native descriptor/buffer lifetime risk and requires
  explicit release; graphics pipeline/texture/render-pass operations return
  typed milestone errors. T118 wires portable `Device` Vulkan to native
  `VulkanDevice`/`VulkanFfi` on every host with no silent software fallback:
  off Linux or without `libvulkan.so.1`, native Vulkan entry points return
  typed `BackendUnavailable`; `Metal`/`Device.new_preferred()` remain on the
  native Metal path. `VulkanFfi` is propagated alongside `MetalFfi` through
  `ae-raster`/`ae-compositor`/`ae-webgpu`/`ae-paint`/`ae-shell` roots.
  `software.blood` is retained only as a helper module.
- **`ae-sandbox`:** imports `sandbox_init`, `sandbox_free_error`, `prctl`,
  `strlen`, `memcpy`, `dup2`, `fcntl`, and `close` through `OsSandbox`, plus
  opt-in Linux seccomp/Landlock helpers in `sandbox_bridge.c` (1,185 lines)
  through `LinuxSandboxFfi`. Wrong profile strings/arguments, fd races, or
  caller misuse can weaken or break isolation; treat both as minimal audited
  surfaces, not a hardened sandbox stack.
- **`ae-net` Keychain:** `keychain_bridge.c` (683 lines) calls
  `SecItemCopyMatching`/`SecItemAdd`/`SecItemUpdate`/`SecItemDelete` and
  isolated `SecKeychain*` helpers through `KeychainFfi`; raw buffers and
  explicit status codes (no heap returns or JSON). Only opt-in entry points
  carry `needs { KeychainFfi }`; non-Apple builds are stubs. Scope limitation:
  generic-password items and isolated keychains only, no ACL/biometric policy,
  no default trust-store auto-integration.
- **`ae-text` CoreText:** `coretext_bridge.c` (365 lines) enumerates font
  descriptors through `CoreTextFfi` (`scan` callback into caller buffers);
  non-Apple builds are stubs. Committed tests exercise the pure record codec,
  not a live CoreText call; callers must opt in with `allow_ffi`/`provide`.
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

- `ae-js-vm` is still a **partial** arena interpreter (302 tests). It now
  implements generators/async (including async-iterator `return()` awaiting and
  async-generator `yield*` awaiting), Promise species, Proxy/Reflect with
  proxy-of-proxy forwarding and revoked-proxy paths, module linking/TLA/dynamic
  import/deferred namespaces, source-phase imports and `import.source` for
  `<module source>` plus JSON/text/bytes module source objects, data maps,
  `import.meta.resolve`, a WebAssembly JS API with `WebAssembly.Tag` tag
  imports/exports and stable linked identities, `WebAssembly.Exception`
  construction/materialization, imported JavaScript function callbacks via
  resumable host-call steps, persistent live instances with start-once state,
  exported-only externref table writes, externref globals/values and `Table`
  JS `get`/`set`/`grow`, broad WebCrypto (including
  AES-GCM/CBC/CTR/RSA-OAEP and AES-KW wrapping and secret/public/private JWK
  export metadata), Intl/Temporal with named-zone DST rules and
  DurationFormat/RelativeTimeFormat `formatToParts` and extended Segmenter
  rules, the T87/T109/T124 arena DOM platform (nodes, selectors, events,
  observers, forms, canvas 2D, CSSOM inline/sheets, Range/Selection,
  DOMParser/XMLSerializer, FileReader shell, shadow roots, customElements
  lifecycle including customized built-in `extends`/parser `is` and
  form-associated `ElementInternals` with ARIA reflection and
  `formAssociatedCallback`/`formDisabledCallback`, TreeWalker/NodeIterator/
  NodeFilter/DOMRect, `Element.animate` style sampling, named window props),
  `Blob`/`File` and Blob URLs, streams
  with byte/BYOB readers and writable backpressure, `Headers`/`Request`/
  `Response`/`fetch` objects, Web Animations basics, `EventTarget`,
  `window`/`self`/`frames` aliases, explicit WeakRef/FinalizationRegistry
  sweeps, and ShadowRealm with a separate intrinsic set, realm switching, and
  JSON/text/bytes `importValue` module data. T134 adds the
  `LayoutQuery`/`Realm.set_layout_handler` protocol (rects/client rects/
  offsets/client/scroll/hit testing/viewport/computed styles/font check/
  font-ready gating), a real `Function` constructor with Script-goal
  `import.meta` `SyntaxError`, WebAssembly start functions calling imported JS
  through a hidden resumable export, multi-value `CreateListFromArrayLike`
  arity, ShadowRealm source-phase/non-source dependency resolution,
  `FormData`/`requestSubmit`/`formdata` events, form submission encodings/form
  state restoration, scoped custom-element registries, and ARIA string/element
  reference reflection. T145/T149 add Worker/WebSocket interfaces (isolated
  in-process arena-realm classic and module Workers with module graphs,
  `importScripts`, `WorkerLocation`, realm-switched timers, structured-clone
  messages/Blob URLs, WebSocket state machine/events/host transport hooks) and
  weak-GC root tracing for transport payloads/WebSocket/Blob URL registries/
  wasm externref intern seeds. T153 adds explicit mark-and-sweep reclamation of
  unreachable objects and interned strings into reuse free lists, plus
  automatic allocation-debt mark-sweep at interpreter safepoints, including
  nested interpreter frames with rooted ancestor frames (native callbacks still
  suppress collection; plain script calls use heap frames with a 16,384 `MAX_CALL_DEPTH` limit and native re-entry stays capped at 128; still no background/
  concurrent GC or moving compaction). T161 hardens stack safety and
  Array `map`; T183/T192 add XHR, Canvas2D/OffscreenCanvas/PNG/DOMMatrix/
  Performance/MessageChannel/requestIdleCallback/FontFace, DOM XPath/
  XSLTProcessor, HTML extras, rejection events, and in-memory IndexedDB JS
  bindings. T214/T229 add clamped scroll state, scroll methods/events/
  scrollIntoView and persisted offsets; T237 closes the 9-suite Test262 CI
  tier0 scope (1,328/1,328) via exception routing/var env/BigInt/arguments/
  Array.from/descriptors/resizable views. Curated WPT DOM fixtures report 20
  PASS / 3 deliberate FAIL / 0 UNSUPPORTED (deliberate failure-reporting
  fixtures).
  Remaining gaps include: without a handler, layout reads keep host-bound
  samples or empty defaults; same-evaluation mutation-then-layout reads observe
  the pre-evaluation snapshot; smooth scroll/scrollend/scrollbar painting are
  absent; `Element.animate`/`listStyleImage` animated
  computed styles keep the VM fallback; `document.fonts.check` lacks
  glyph-coverage shaping; pseudo-element CSSOM only `::before`/`::after`;
  Workers are single-threaded cooperative in-process realms (no OS threads);
  WebSocket transport is host-driven with no bundled TCP client; full
  custom-element reaction timing and IndexedDB host/race corners remain
  partial; XHTML non-streaming; stateful host trait objects not retained
  (snapshot sync used instead; fetch is a stateless function pointer), some
  exotic stream edges, system-entropy-seeded per-realm crypto randomness and
  storage-limited RSA key parameters, deterministic English/Western Intl/
  Temporal subset with legacy accessor leniency, ShadowRealm host `$262`
  source-phase hooks outside `importValue`, no native machine-code JIT
  execution (T261/T265 guarded-region/OSR/deopt/interrupt hooks run through the
  safe interpreter/emulator), and full Test262 tier1–3 corpus unmeasured
  (full tier0 corpus run recorded 42,427/52,336 passed, 9,908 failed, 1
  harness error, and 0 timeouts/crashes on `0c69d1332`; selected 9-suite
  `--gc-stress` passed 1,328/1,328; selected tiers match Rust
  tier-for-tier). Do not rely on incomplete features for
  isolation or correctness.
- The arena VM is not a hardened JavaScript sandbox. `Realm.eval` should be
  treated as executing trusted/controlled test scripts. There is no moving-GC/
  JIT deopt security model, and missing host retention is not a security
  isolation feature.
- Blood has compile/runtime budget traps (`step_budget_exceeded`,
  `heap_budget_exceeded`, `buffer_copy_budget_exceeded`) and the crate uses
  bounds checks, but resource-exhaustion resistance under adversarial pages is
  not established.
- Host surfaces (`RuntimeDomHost`, `ae-embed`, `ae-devtools`, `ae-shell`,
  `ae-shell-headless`) synchronize the live host document into/from the arena
  DOM via `ae.runtime.dom_sync`. Snapshot import/export is a functional
  adaptation, not an isolation boundary; scripts run with the host's full
  document tree and can mutate it; script-time layout reads use a host layout
  snapshot taken before each evaluation (no re-entrant host callback), and
  same-evaluation mutation-then-layout reads observe that earlier snapshot.
- T129's public render entry points (`render_html`, `render_xhtml`,
  `render_url`, `render_live_document*`) require `std.sys.Threads` because
  bounded prefetch spawns worker threads through `std.sys.Threads.Live`
  (callers and `cli.headless.main` provide it); worker threads share the page
  cache only by merging their own per-worker HTTP client results, so transport
  resource handling remains per-worker. `cli.headless.main` also requires
  `std.sys.Random` for OS-TLS entropy in document fetches.

## Graphics, codecs, and parsers

- `ae-gpu` routes its portable `Device` Metal backend to the native Metal
  driver on macOS arm64 when the `MetalFfi` capability is provided by an
  `allow_ffi: true` root, and routes portable `Device` Vulkan to the native
  Vulkan 1.3 driver through `VulkanFfi`/`VulkanDevice` on every host with no
  silent software fallback (typed `BackendUnavailable` off Linux/missing
  `libvulkan.so.1`). T141 live lavapipe compute probes passed on x86_64
  Ubuntu 24.04 and native aarch64 Docker (no physical GPU, non-coherent paths
  untested, many live Linux features unverified); T235/T238 add the R20a GPU
  raster core and `ae-raster` wiring with live macOS Metal tests (Linux not
  re-run after T207/T188/T235/T238/T255; the wave-2 Linux Docker run
  passed 6,445/6,445; a prior cloud Linux x86_64 VM run passed 6,448/6,448
  (active Linux verification now uses GitHub-hosted CI and E2B Linux); final
  GitHub Actions Linux arm64 and x86-64 runs each passed 6,508/6,508 with
  57 skipped). HAL graphics/texture/render-pass
  operations return typed milestone errors matching Rust. The pure-Blood
  `software.blood` core is retained only as a helper module.
- Clean-room parsers/codecs (`ae-html`, `ae-css`, `ae-xml`, `ae-url`,
  `ae-encoding`, `ae-codec`, `ae-pdf`, `ae-shader`, `ae-wasm`, `ae-js-vm`) are
  written to be total and bounds-checked with explicit size limits (for example
  `MAX_IMAGE_BYTES` 64 MiB, `MAX_PDF_BYTES` 8 MiB, decompressed stream caps,
  HTML/XML nesting limits), and `fuzz` mirrors totality/invariant checks across
  88 seeded targets and 262 tests (including codec/BMP-ICO-CMYK-gainmap/WOFF-
  COLRv1/encoding/XML/regex-linear/linear-engine/shader/TLS-X.509/TLS-CT-CRLite-
  ECH/QUIC-H3/selector/HTTP1-H2/MIME/PDF-extract-filter-render/WebIDL/IDL/Exif/
  COLR-CPAL/proxy/DNS/OCSP-CRL/IPC-v6/extensions/storage-IDB-wire/shape/
  WebDriver coverage). They
  have not been independently audited and the Blood `fuzz` package is not a
  coverage-guided fuzzing campaign. Malformed input is processed at your own
  risk. T210 added a full clean-room RFC 7932 Brotli decoder (unaudited; wired
  to HTTP br/WOFF2 in T228);
  `ae-pdf` now decodes image XObjects/inline images and renders display lists/
  vector shadings in software — these are additional untrusted-input parsers
  and are not independently audited.
- `ae-codegen`/`ae-jit`/`ae-wasm` do not map executable pages in Blood; leaves
  execute through safe byte-stream emulators. This avoids native W^X risks but
  is not equivalent to the Rust JIT's performance or verified execution model.

## Reporting a vulnerability

Follow the Rust reference [security policy](https://github.com/robzilla1738/aux-engine/blob/main/SECURITY.md):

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
- [ARCHITECTURE.md](ARCHITECTURE.md) — arena VM, GPU/native Metal/Vulkan, FFI bridges.
- [`SECURITY.md`](https://github.com/robzilla1738/aux-engine/blob/main/SECURITY.md) — Rust reference security policy.
- [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) — Rust reference status.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release verification flow.
