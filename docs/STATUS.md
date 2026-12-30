# Status

This page records the current state of **Blood Engine 0.1.0** (`blood-engine/`),
the standalone Blood 0.0.26 edition of Aux Engine. For the detailed list of
per-crate gaps and adaptations see [PARITY.md](PARITY.md); for the
crate-by-crate mapping see [CRATE_MAP.md](CRATE_MAP.md). The Rust reference's
own status is a separate document: [`../../docs/STATUS.md`](../../docs/STATUS.md);
the repository-root [`../../README.md`](../../README.md) links to this Blood
Engine edition.

## Verification snapshot

Taken on **2026-12-29** on **Darwin arm64 (macOS)** with Blood **0.0.26**
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) in a clean `blood-engine/`
checkout (current merge `sg/T86` tree). No Rust files were modified or built
for these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test` | `ok listed=0 picked=4118 executed=4118 passed=4118 failed=0 skipped=3 refused=0` |
| `blood test fuzz --fuzz 8` | picked=7 executed=7 passed=7 failed=0 skipped=24 refused=0 — 7 seeded targets × 8 cases; 24 non-seeded tests skipped in fuzz mode |
| `blood lint --json` | Exit 1 because findings exist: `count=2099 errors=0 warnings=881 advice=1218` |

A warm test cache can report fewer executed tests and a cache count; picked,
passed, failed, and skipped counts are the meaningful ones. Representative
per-package counts from the same run: `ae-js-vm` 166, `ae-net` 262, `ae-gpu`
24, `ae-testing` 284, `ae-runtime` 224, `ae-shell-headless` 131, `ae-css`
322, `ae-layout` 522, `ae-wasm` 171, `ae-jit` 235, `ae-a11y` 150, `ae-dom`
163, `ae-style` 285 (+1 skip), `ae-render-tree` 32 (+2 skip), `ae-paint`
109, `ae-raster` 121, `ae-encoding` 67, `ae-url` 68, `ae-codec` 41,
`ae-text` 163, `ae-shell` 46, `fuzz` 31, `xtask` 14, `bindings` 14, and
`devtools-ui` 2; every other package also passes its ported suite. The fuzz
command runs the `fuzz` package tests plus VM candidate/timed search over its
seed-parameterized targets; see [`../fuzz/README.md`](../fuzz/README.md).

### Intentional skips (3)

`blood test` reports three `@skip` tests:

1. `ae.render.tree.tests paired cached versus uncached timing` — `"manual measurement: paired cached vs uncached build timing"`
2. `ae.render.tree.timing resolve cost grid full` — `"full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node"`
3. `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` — `"relative scoped selectors gain :scope specificity in ae-css desugaring"`

The first two correspond to Rust `#[ignore]` manual timing harnesses; the third
is an upstream WPT relative-scope specificity residual. They are recorded skips,
not failures, and are excluded from the picked/passed totals.

### Lint status

`blood lint` reports **0 errors**. Workspace cleanup passes cleared
`clone_in_loop` copies, `shadowed_param`/`manual_for_else` findings, and
mechanical clone/style findings across safe non-network crates, while recent
`ae-js-vm` and `ae-net` feature work added new suggestions. The current
snapshot is 2,099 findings (881
warnings and 1,218 advice entries; perf 1,708, correctness 231, style 160),
down from the earlier 4,991-finding snapshot before the cleanup passes. The
remaining findings are concentrated in `ae-js-vm` (1,345) and `ae-net` (587),
with `ae-testing` (72), `ae-shell-headless` (17), `ae-gpu` (14), and
`ae-shell` (14) next. Leading categories are `needless_clone` (1,587),
`clone_in_loop` (83), `unused_local` (79), `unmarked_copy` (69),
`silent_catch` (61), `shadowed_param` (44), `empty_catch_swallow` (37),
`unwired_export` (27), `bool_param_flag` (20), `silent_try_discard` (17),
`unused_fails` (15), `large_copy_struct` (12), `redundant_self_copy` (12),
plus smaller style/adaptation counts. These remaining items are deferred
style/performance suggestions in behavior-sensitive VM/TLS/QUIC code, adapted
test/fuzz harnesses, and deliberate API-shape signatures rather than
correctness errors. See [TESTING.md](TESTING.md#lint-status) for the cleanup
policy.

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 54 | 54/54 Blood packages exist |
| Complete crates | 53 | Public API/module coverage and ported tests pass |
| Partial crates | 1 | `ae-js-vm` — arena interpreter and major JS/platform APIs implemented (166 tests); remaining gaps listed below and in `crates/ae-js-vm/PORT_STATUS.md` |
| Ancillary packages | 4 | `xtask`, `bindings`, `devtools-ui` (14, 14, 2 tests), and `fuzz` (31 tests incl. 7 seed-parameterized targets) |

"Complete" means the Blood package covers the Rust crate's modules, public API
shape, and ported test suite with the documented Blood adaptations. It does not
mean the whole engine matches browsers, and it does not erase reference-scope
limits (for example `ae-pdf` extracts text only, `ae-webrtc` is in-process, and
`ae-workers` uses in-process queues).

### Complete crates (53)

`ae-a11y`, `ae-agent`, `ae-appkit`, `ae-audio`, `ae-base`, `ae-codec`,
`ae-codegen`, `ae-compositor`, `ae-css`, `ae-devtools`, `ae-dom`, `ae-embed`,
`ae-embed-ffi`, `ae-encoding`, `ae-extensions`, `ae-gc`, `ae-gpu`, `ae-html`,
`ae-ipc`, `ae-ipc-schema`, `ae-jit`, `ae-jit-masm`, `ae-js-bytecode`,
`ae-js-syntax`, `ae-kernel`, `ae-layout`, `ae-net`, `ae-paint`, `ae-pdf`,
`ae-raster`, `ae-regex`, `ae-render-tree`, `ae-renderer`, `ae-runtime`,
`ae-sandbox`, `ae-shader`, `ae-shell`, `ae-shell-headless`, `ae-specgen`,
`ae-storage`, `ae-storage-kv`, `ae-style`, `ae-testing`, `ae-text`, `ae-url`,
`ae-wasm`, `ae-webgpu`, `ae-webidl`, `ae-webnn`, `ae-webrtc`, `ae-workers`,
`ae-xml`, `ae-xslt`.

Several of these have honest Blood-specific gaps that do not reduce port
coverage but matter for users:

- **`ae-js-vm` (partial, 166 tests):** the arena runtime implements core
  values/symbols/collections, typed arrays/`ArrayBuffer`/`DataView`/`Atomics`,
  classes/private fields/super, RegExp extensions and prototype symbol methods,
  `TextEncoder`/`TextDecoder`, `structuredClone`, `URL`/`URLSearchParams`,
  `Event`/`DOMException`, `AbortController`/`AbortSignal`, in-memory Web
  Storage, console capture, timers/rAF, Promises with `@@species` and subclass
  construction, generators/async functions/async generators (async-generator
  `yield*` awaits delegated results), `Proxy`/`Reflect` with common trap
  invariants, module graph linking/live bindings/TLA/dynamic `import()`/import
  attributes/JSON-text-bytes modules/module data maps/`import.meta.resolve`,
  deferred and `<module source>` namespaces, WebAssembly JS API, broad
  `crypto.subtle` (including AES-GCM/CBC/CTR/RSA-OAEP wrapping and JWK metadata
  validation), Intl constructors and Temporal basics, `Array[Symbol.species]`
  and array copy-with methods, `WeakRef`/`FinalizationRegistry` with explicit
  weak-sweep collection, `Blob`/`File`, pure-arena streams,
  `Headers`/`Request`/`Response`/`fetch` objects, Web Animations basics,
  `EventTarget`, `window`/`self`/`frames` aliases, and `ShadowRealm`. Remaining
  gaps: native DOM/window/document wrappers (events, ranges, observers,
  custom-element upgrade, forms, canvas, CSSOM, selection, shadow DOM,
  navigation) and CSS animation sampling/interpolation; async-iterator
  `return()` promise disposal not awaited; exotic Proxy revocation/descriptor
  edges; WebAssembly imported JS functions rejected, per-call instance replay
  without persistent internal state, and no non-null `externref`/tag bridge;
  deterministic per-realm CSPRNG and omitted public/private JWK export
  metadata; deterministic English/Western Intl/Temporal subset with legacy
  bound-accessor leniency; no retained storage/console/fetch host trait
  objects (fetch uses a function-pointer handler); explicit weak sweeps clear
  unreachable targets and run cleanup callbacks but do not reclaim arena cells;
  simplified byte/BYOB stream backpressure; metadata-only JIT/GC tiering;
  `eval('import.meta')` as a parser SyntaxError; and shared-intrinsics
  `ShadowRealm`. See `crates/ae-js-vm/PORT_STATUS.md` (its verification line
  still records the earlier 152-test checkpoint) and
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate).
- **`ae-net` (262 tests):** clean-room standard TLS 1.3 RFC 8446 wire
  messages/handshake and record protection, X.509 PEM/DER parsing/validation
  with roots, name constraints, EKU, CRL/OCSP material and revocation hooks,
  OCSP responder signature verification, IDNA host matching, exact civil-time
  validity bounds, RSA-PSS inference/SPKI, P-521, client authentication
  (Ed25519, RSA-PSS, and seeded deterministic ECDSA P-256/P-384), live PSK
  resumption/session ticket storage and 0-RTT early-data key schedule with TCP
  ticket APIs, protected QUIC packet/state/retry/stateless-reset/UDP layers
  with 0-RTT packets and rejection fallback, ECN marking/ACK_ECN response,
  PATH_CHALLENGE migration and per-path anti-amplification, NEW_TOKEN,
  active-limit CID rotation, and a frame-metadata retransmission ledger, plus
  HTTP/3 over protected QUIC (control streams, GOAWAY, server push, push
  cancellation, stream state table, dynamic QPACK sessions/backpressure, and
  `HttpClient.with_http3(true)` UDP loopback with reconnect). Remaining gaps:
  crypto/TLS/QUIC are unaudited and lack external interop tests; default
  `client_config` is structural-only; no native keychain, live OCSP/CRL fetch,
  or arbitrary revocation callbacks; keys are not automatically zeroized
  (explicit helpers only); seeded P-521 ECDSA signing still needs randomness;
  TCP wrappers do not emit 0-RTT application records before handshake
  completion; QUIC remains a compact state machine without full RFC 9002
  per-frame priority/in-flight epoch weighting or transport-parameter limit
  negotiation; HTTP/3 is opt-in (no Alt-Svc), and the `HttpClient` path lacks
  dynamic QPACK integration and server-push application consumption; encrypted
  DNS transports are absent (plaintext DNS resolver only).
- **`ae-gpu` (24 tests):** safe HAL plus portable `Device`, which on macOS arm64
  routes `BackendKind.Metal` through the native driver in `metal/native.blood`
  via `MetalFfi` and the 1,724-line `metal_bridge.c` C shim. Live in-tree tests
  cover device lifecycle, compute/buffer roundtrip, triangle render/texture
  roundtrip, stage-in draw, typed error paths, and WGSL differential semantics.
  `allow_ffi: true` and `needs { ae.gpu.MetalFfi }` are propagated through
  `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`.
  `MetalDevice`/shader library/pipeline/buffer/texture APIs remain available
  directly; the pure-Blood `software.blood` core over `ae-shader` IR is kept for
  the Vulkan portability path and pure helper tests. Off macOS,
  `BackendKind.Metal` returns `BackendUnavailable`; native Vulkan FFI is still
  absent (`vulkan/mod.blood` preserves typed milestone errors and software
  compute).
- **`ae-shell-headless` (131 tests):** CLI eval/render/serve, file/network
  loaders, render pipeline, deterministic PNG encoder, and static/shadow/
  golden/host-adapted integration tests. The `:has-slotted` matcher gap is
  fixed (`ae-style`/`ae-render-tree`); `ae-runtime` retains its guarded query
  projection helper for `:has-slotted` selector queries. Remaining scripted/
  DOM-dependent integration tests are listed in
  `crates/ae-shell-headless/PORT_STATUS.md`.
- **Clean-room encoding, URL, codecs, and text:** `ae-encoding` (67 tests)
  implements the full WHATWG decoder/encoder set including GBK, gb18030
  (two/four-byte and GB18030-2022 overrides), EUC-KR, and ISO-2022-JP with
  streaming state. `ae-url` (68 tests) carries Unicode 18.0 IDNA/NFC tables,
  the latest PSL (10,637 rules), and full embedded WPT corpora (2,675
  IdnaTestV2 rows, 976 urltestdata rows, percent-encoding rows, 93 toascii
  rows). `ae-codec` (41 tests) handles WebP VP8 loop filter, bilinear chroma
  upsampling, ALPH and first-frame animation, JPEG lossless/12-bit, PNG, GIF,
  and ICC. `ae-text` (163 tests) covers composite `glyf`/`gvar` outlines and
  metrics, CFF/CFF2 charstrings, broad GSUB/GPOS lookup coverage (including
  reverse chaining, cursive, mark-to-ligature, contextual/chaining positioning,
  feature variations, VariationIndex/device adjustments, lookup flags), bidi,
  UAX #14 line breaking, and grapheme clusters. Remaining limits: WebP extended
  profiles/Exif orientation are not applied; GIF/WebP animation only decodes
  the first frame; PNG rejects interlacing and unsupported depths; JPEG rejects
  CMYK/YCCK, arithmetic-coded, and hierarchical frames; text has no
  AAT/color-font tables and macOS discovery scans font directories; regex
  tables remain Unicode 17.
- **`ae-codegen` / `ae-jit` / `ae-wasm`:** compilers, planners, and safe
  byte-stream emulators are ported; no native executable pages or machine-code
  execution. `ae-jit` runtime entry points evaluate at Tier 0 with empty
  telemetry; `ae-wasm` GC opcodes are not executed and JIT leaves use a
  deterministic fallback blinding key.
- **`ae-appkit` / `ae-sandbox` / `ae-embed-ffi` / native `ae-gpu`:** safe FFI
  bridges. macOS AppKit calls go through `appkit_bridge.c`; sandboxing on Linux
  enforces `PR_SET_NO_NEW_PRIVS` only (seccomp/Landlock are policy models); the
  C ABI's `out_len` is `*mut u64` (ABI-compatible on 64-bit hosts, differs from
  `size_t *` in generated header spelling); Metal FFI is exposed behind
  `MetalFfi`, with workspace tests/`main` providing the service after
  `allow_ffi: true` grants on the `ae-gpu` (and `ae-raster`/`ae-compositor`/
  `ae-paint` for `ae-shell`) dependency edges.
- **Host/VM integration:** `ae-runtime` (224 tests), `ae-embed`, `ae-shell`,
  `ae-shell-headless`, `ae-testing` (284 tests), and `ae-devtools` drive host
  DOM and snapshot APIs directly because the arena VM still does not retain
  installed host traits or install native DOM/CSSOM platform globals (it does
  expose streams/fetch objects, `EventTarget`, Web Animations basics, and
  `window`/`self`/`frames` aliases). They report honest errors/unsupported rows
  where scripts need missing globals. See each package's `PORT_STATUS.md`.
- **Fuzz package:** 31 tests across 7 targets, including 7 seed-parameterized
  tests (6 `std.Tape` totality tests plus the JIT expression generator test);
  `blood test fuzz --fuzz 8` exercises the fuzz mode.

## How status is tracked

1. **Code, tests, and manifests are authoritative.** `package.blood` records
   package membership, dependencies, and FFI; `*.blood` files hold source and
   tests. A status claim must be backed by a passing scoped or workspace test.
2. **Eleven packages carry `PORT_STATUS.md`** with module maps, deliberate
   adaptations, and dependency gaps: `ae-devtools`, `ae-embed`,
   `ae-embed-ffi`, `ae-gpu`, `ae-jit`, `ae-js-vm`, `ae-net`, `ae-runtime`,
   `ae-shell`, `ae-shell-headless`, and `ae-testing`. Packages without a
   `PORT_STATUS.md` (`ae-codec`, `ae-text`, `ae-encoding`, `ae-url`, etc.)
   record limits in module comments and this documentation set; see
   [PARITY.md](PARITY.md). Some package `PORT_STATUS.md` snapshots predate this
   documentation refresh: `ae-js-vm` still shows 152 tests, `ae-gpu` records a
   4,082-test workspace run, and `ae-runtime` still warns about a
   `:has-slotted` matcher bug that is fixed in `ae-style`/`ae-render-tree`.
   Current tree behavior and this page's snapshot are authoritative; package
   module maps and gap lists remain the primary adaptation record.
3. **Docs mirror those files.** [CRATE_MAP.md](CRATE_MAP.md) maps each crate and
   status; [PARITY.md](PARITY.md) details gaps by area; this page records the
   latest verification snapshot and coverage totals; [CHANGELOG.md](../CHANGELOG.md)
   records releases; [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) defines the
   release verification flow; [`../fuzz/README.md`](../fuzz/README.md) maps the
   fuzz targets. The repository-root [`../../README.md`](../../README.md) links
   to this Blood Engine edition.
4. **Status vocabulary:** *Complete* (ported API/module/test scope with notes),
   *Partial* (material unimplemented portion: currently only `ae-js-vm`), and
   the ancillary packages (complete). Reference-scope limits (things the Rust
   crate itself also documents, such as `ae-pdf` not rendering) are kept as
   notes rather than hidden.
5. **Updating status:** when a gap closes or a port changes behavior, update the
   relevant `PORT_STATUS.md`/source comment, then this page's snapshot, the
   affected rows in [CRATE_MAP.md](CRATE_MAP.md) and [PARITY.md](PARITY.md),
   `README.md` numbers, and [CHANGELOG.md](../CHANGELOG.md). Re-run `blood check`
   and the **whole** workspace `blood test` after `ae-js-vm` changes, because
   adapted tests in `ae-testing`, `ae-jit`, `ae-runtime`, and the shells assert
   the observed arena-VM behavior and can become stale. Run
   `blood test fuzz --fuzz 8` after touching fuzz targets, decoders, or shared
   VM/JIT behavior.

## Related documents

- [ARCHITECTURE.md](ARCHITECTURE.md) — pipeline and Blood adaptations.
- [PARITY.md](PARITY.md) — honest gap detail per crate/area.
- [CRATE_MAP.md](CRATE_MAP.md) — all 54 crates and ancillary packages.
- [TESTING.md](TESTING.md) — commands, fuzz runs, skips, fixtures, lint status.
- [SECURITY.md](SECURITY.md) — experimental security posture.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release identity and checks.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target mapping and invariants.
- [`../../docs/STATUS.md`](../../docs/STATUS.md) — Rust reference status.
- [`../../README.md`](../../README.md) — Rust reference overview (links to this
  Blood Engine edition).
