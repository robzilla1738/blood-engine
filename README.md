# Blood Engine

Blood Engine is the [Blood](https://blood-lang.org) edition of **Aux Engine**:
a parallel, from-scratch port of the 54-crate Aux Engine workspace into Blood
**0.0.26**. `blood-engine/` is the standalone workspace root for **Blood Engine
0.1.0** (all Blood packages carry version `0.1.0`), pinned by
[`workspace.blood`](workspace.blood) to Blood `0.0.26`. The Rust workspace at
the repository root remains the reference implementation and is not modified by
this tree.

> **Experimental, pre-alpha.** Blood Engine is a source-level port intended for
> development and conformance work. It is not production software. Read
> [docs/SECURITY.md](docs/SECURITY.md) before running untrusted input.

## At a glance

- **Crates:** 54 of 54 Rust workspace crates have Blood packages under
  `crates/<crate-name>/`; **53 are complete** and **`ae-js-vm` is partial**
  (core arena interpreter with generators/async, Proxy/Reflect, module
  linking/TLA/dynamic import, WebAssembly JS API, broad WebCrypto,
  Intl/Temporal, and platform objects; remaining gaps are documented in
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md)).
- **Ancillary packages:** `xtask` (14 tests), `bindings` (14 tests),
  `devtools-ui` (2 tests), and `fuzz` (31 tests, including 7
  seed-parameterized property/fuzz targets) are ported and tested.
- **Toolchain and version:** Blood **0.0.26**, pinned in
  [`workspace.blood`](workspace.blood); workspace members are `crates/*`,
  `devtools-ui`, `xtask`, `bindings`, and `fuzz`. All packages are version
  `0.1.0`.
- **Verification snapshot (2026-12-29, macOS arm64):**
  - `blood check` — clean (`ok: check`)
  - `blood test` — **4,077 picked / 4,077 passed**,
    0 failed, 0 refused, 3 intentional skips
    (`picked=4077 executed=4077 passed=4077 failed=0 skipped=3 refused=0`)
  - `blood test fuzz --fuzz 8` — 7 seeded fuzz targets pass (8 cases each);
    24 non-seeded tests skip in fuzz mode (`picked=7 executed=7 passed=7
    failed=0 skipped=24 refused=0`)
  - `blood lint --json` — 0 errors, 885 warnings,
    1,058 advice findings (deferred style debt; see
    [docs/TESTING.md](docs/TESTING.md#lint-status))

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
[docs/BUILDING.md](docs/BUILDING.md) for installing the toolchain,
[docs/TESTING.md](docs/TESTING.md) for scoped commands, and
[`fuzz/README.md`](fuzz/README.md) for the fuzz target mapping.

## Relationship to the Rust reference

- The Rust tree (`../crates/`, `../xtask/`, `../bindings/`, `../devtools-ui/`,
  `../fuzz/`) is the behavioural reference. It is unchanged by Blood Engine.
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
├── crates/<ae-*>/           # 54 Blood packages mirroring ../crates/
│   ├── package.blood        # Package name, version, deps, optional ffi block
│   ├── *.blood              # Source and tests mirroring the Rust module tree
│   ├── testdata/            # Vendored fixture slices where needed
│   └── PORT_STATUS.md       # Adaptation and gap notes where non-trivial
├── fuzz/                    # Blood port of ../fuzz (7 targets, 31 tests)
├── xtask/                   # Blood port of the Rust xtask crate
├── bindings/                # Blood model of the root language bindings
├── devtools-ui/             # Blood port of devtools-ui/accessibility-panel.ts
├── docs/                    # This documentation set
├── CHANGELOG.md
└── LICENSE                  # MIT (copy of the repository-root LICENSE)
```

There are 887 `.blood` files totalling 674,898 lines (source, tests, and
generated data tables), plus vendored fixture slices under package
`testdata/` directories. The `.gitignore` excludes `/target`, `/.blood`, `*.swp`,
and `.DS_Store`.

## Documentation

| Document | Contents |
| --- | --- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Engine pipeline, crate layers, Blood adaptations (arena VM, software/native Metal GPU HAL, FFI bridges, clean-room codecs), fuzz package |
| [docs/CRATE_MAP.md](docs/CRATE_MAP.md) | All 54 crates and ancillary packages (`xtask`, `bindings`, `devtools-ui`, `fuzz`): Rust crate → Blood package/namespace → status and notes |
| [docs/STATUS.md](docs/STATUS.md) | Current verification snapshot, complete vs. partial coverage, how status is tracked |
| [docs/PARITY.md](docs/PARITY.md) | Detailed parity and gap report per area, including `ae-js-vm` gaps, TLS/QUIC limits, native Metal/Vulkan status, and clean-room implementations |
| [docs/BUILDING.md](docs/BUILDING.md) | Installing Blood 0.0.26, PATH, package layout, commands |
| [docs/TESTING.md](docs/TESTING.md) | Test commands, scoped runs, fuzz commands, skips, conventions, fixtures, lint status |
| [docs/PORTING.md](docs/PORTING.md) | Workflow for porting Rust modules and tests into Blood, fuzz/corpus guidance |
| [docs/CONVENTIONS.md](docs/CONVENTIONS.md) | Blood 0.0.26 idioms and traps, ownership, services, FFI, namespace mapping |
| [docs/SECURITY.md](docs/SECURITY.md) | Experimental security posture, crypto/TLS/QUIC and sandbox caveats, native FFI notes |
| [docs/RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md) | Release identity (Blood Engine 0.1.0 / Blood 0.0.26) and verification checklist |
| [fuzz/README.md](fuzz/README.md) | Rust fuzz target → Blood entry point mapping, URL invariants, JIT differential harness, fuzz commands |
| [CHANGELOG.md](CHANGELOG.md) | Release history (initial 0.1.0) |
| [`../SPEC.md`](../SPEC.md), [`../README.md`](../README.md), [`../docs/STATUS.md`](../docs/STATUS.md) | Rust reference specification, overview, and status |
| [`../SECURITY.md`](../SECURITY.md) | Rust reference security policy |

## Status summary and documented gaps

53 crates and all four ancillary packages are classed **complete**: their
public APIs, module coverage, and ported test suites exist and pass. "Complete"
describes port scope relative to the Rust reference crate, not conformance of
the overall engine against browsers. The port keeps the reference's own
documented limits. Key differences and gaps are:

- **`ae-js-vm` is partial (152 tests).** The arena interpreter implements core
  values, symbols, collections, typed arrays/`ArrayBuffer`/`DataView`/`Atomics`,
  classes/private fields/`super`, RegExp extensions and prototype symbol
  methods, `TextEncoder`/`TextDecoder`, `structuredClone`,
  `URL`/`URLSearchParams`, `AbortController`/`AbortSignal`, in-memory Web
  Storage, console capture, timers/rAF, generators and async functions/async
  generators, `Proxy`/`Reflect`, module linking/TLA/dynamic `import()` with
  import attributes and JSON/text/bytes modules, the WebAssembly JS API, broad
  `crypto.subtle` (digest/HMAC, AES-GCM/CBC/CTR/KW, HKDF/PBKDF2, ECDSA/ECDH,
  RSA-OAEP/PSS/PKCS1-v1_5, Ed25519, X25519, key import/export, wrap/unwrap),
  Intl constructors and Temporal basics, `WeakRef`/`FinalizationRegistry`,
  `Blob`/`File`, and `ShadowRealm`. Remaining gaps include async-generator
  `yield*` awaiting, Promise species, deferred/source-phase module edge cases
  and `import.meta.resolve`, partial Proxy invariants, WebAssembly replay
  limits (imported JS functions rejected, per-call instance replay, no
  non-null `externref`/tag bridge), deterministic per-realm CSPRNG and AES-KW-only
  wrap/unwrap, a deterministic English/Western Intl/Temporal subset, no
  retained storage/console host callbacks, no-op GC for weak references,
  absent streams/fetch and DOM/window globals, simplified array edges,
  metadata-only JIT/GC hooks, and shared-intrinsics `ShadowRealm`. See
  [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate) and
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md) for the
  full list.
- **`ae-net` (240 tests) has real TLS 1.3 and protected QUIC/HTTP/3, but is
  unaudited.** Standard RFC 8446 handshake messages and state machine
  (ClientHello/ServerHello/HelloRetryRequest/EncryptedExtensions/Certificate/
  CertificateVerify/Finished), record protection with AES-128/256-GCM and
  ChaCha20-Poly1305, X.509 PEM/DER parsing and validation with roots, name
  constraints, EKU, CRL/OCSP material, client auth, live resumption/PSK and
  0-RTT early-data primitives, and P-521 are implemented in clean-room Blood.
  QUIC has protected packet/state/retry/stateless-reset/UDP layers, and
  `h3_protected` adapts HTTP/3 request/response over protected QUIC. Remaining
  gaps: crypto/TLS/QUIC are unaudited and not interop-tested against external
  stacks; default `client_config` is structural-only; no native keychain; OCSP
  responder signatures are not verified; keys are not automatically zeroized;
  no QUIC 0-RTT packets, server-side migration, ECN marking, complete CID
  rotation, or full anti-amplification per-path accounting; HTTP/3 protected
  adapter has no server push/GOAWAY/cancellation/dynamic QPACK/`HttpClient`
  integration; encrypted DNS transports are absent and only plaintext DNS
  resolution exists.
- **`ae-gpu` (19 tests) has an opt-in native Metal backend.** The portable
  `Device` and safe HAL execute over the pure-Blood `software.blood` core and
  `ae-shader` IR. `metal_bridge.c` (C shim) plus `MetalFfi` expose an opt-in
  `MetalDevice`/native pipeline/buffer/texture API whose live path was verified
  in a standalone FFI-root workspace on macOS arm64 (Metal 4, Apple M1 Pro).
  Portable `Device` is not wired to native Metal because downstream
  `ae-raster`/`ae-compositor`/`ae-webgpu` edges would need `allow_ffi: true`
  propagation; native Vulkan is absent.
- **`ae-shell-headless` (131 tests).** The CLI/render pipeline, deterministic
  PNG encoder, loaders, and static/golden/host-adapted integration tests are
  ported, including 52 static integration tests and 3 shadow-render tests; the
  `:has-slotted` matcher bug is fixed. The remaining scripted/DOM-dependent
  integration tests and reasons are listed in
  [`crates/ae-shell-headless/PORT_STATUS.md`](crates/ae-shell-headless/PORT_STATUS.md).
- **`ae-appkit` uses a C/Objective-C FFI bridge.** `appkit_bridge.c` is the safe
  FFI shim for live AppKit window calls on macOS; `ae-sandbox` uses a small
  audited FFI surface (`sandbox_init`, `prctl`, descriptor inheritance) whose
  Linux enforcement is limited to `PR_SET_NO_NEW_PRIVS`. `ae-gpu`'s
  `metal_bridge.c` is only active through the opt-in `MetalFfi` capability. See
  [docs/SECURITY.md](docs/SECURITY.md).
- **Clean-room data and codecs.** `ae-encoding` implements the full WHATWG
  decoder/encoder set including GBK, gb18030, EUC-KR, and ISO-2022-JP;
  `ae-url` carries Unicode 18.0 IDNA/NFC tables, the latest PSL (10,637 rules),
  and embedded full WPT corpora (2,675 IdnaTestV2 rows, 976 urltestdata rows,
  and percent-encoding rows); `ae-text` covers composite `glyf`/`gvar`, CFF/CFF2
  outlines, broad GSUB/GPOS lookups, bidi/line breaking (Unicode 16 default LB
  rules)/grapheme clusters; `ae-codec` covers WebP VP8 loop filter, bilinear
  chroma, ALPH and first-frame animation, JPEG lossless/12-bit, PNG, GIF, and
  ICC, plus PDF/XML/XSLT/regex/storage/shader replacements. Known limits remain
  (WebP extended profiles/Exif orientation not applied, GIF/WebP animation
  only decodes the first frame, PNG rejects interlacing/unsupported depths,
  JPEG rejects CMYK/YCCK and arithmetic/hierarchical frames, text has no
  AAT/color-font tables and macOS discovery scans font directories, and regex
  tables stay on Unicode 17). Details are in
  [docs/PARITY.md](docs/PARITY.md#clean-room-code-data-and-codecs).
- **Host/VM integration.** `ae-runtime`, `ae-embed`, `ae-shell`,
  `ae-shell-headless`, `ae-testing`, and `ae-devtools` implement host-side DOM,
  storage, and snapshot APIs, but the arena VM still does not retain installed
  host traits or install DOM/platform globals. Their `PORT_STATUS.md` files
  (11 packages carry one) record the exact adaptations and unported script-driven
  tests.
- **Fuzz package.** The `fuzz` workspace member mirrors all seven Rust targets
  (`css_parse`, `html_parse`, `ipc_schema_decode`, `js_parse`, `url_parse`,
  `wasm_decode`, `jit_diff`) with deterministic tests and tape-based fuzz
  entries (`blood test fuzz --fuzz 8`). It is a parity tool, not a replacement
  for the Rust libFuzzer workspace.
- **Lint debt.** `blood lint` reports 0 errors but 1,943
  warnings/advice findings after cleanup passes (previously 4,991); the
  remaining style debt is deferred.

## License

Blood Engine is licensed under the [MIT License](LICENSE), copied from the
repository-root [`LICENSE`](../LICENSE). Bundled data tables and fixtures retain
their upstream terms; see the root
[`THIRD_PARTY.md`](../THIRD_PARTY.md), including the Unicode license and the
html5lib/WPT notices.

The Rust reference implementation is also MIT licensed; its security policy is
in [`../SECURITY.md`](../SECURITY.md).
