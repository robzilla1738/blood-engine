# Status

This page records the current state of **Blood Engine 0.1.0** (`blood-engine/`),
the standalone Blood 0.0.26 edition of Aux Engine. For the detailed list of
per-crate gaps and adaptations see [PARITY.md](PARITY.md); for the
crate-by-crate mapping see [CRATE_MAP.md](CRATE_MAP.md). The Rust reference's
own status is a separate document: [`../../docs/STATUS.md`](../../docs/STATUS.md).

## Verification snapshot

Taken on **2026-12-29** on **Darwin arm64 (macOS)** with Blood **0.0.26**
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) in a clean `blood-engine/`
checkout. No Rust files were modified or built for these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test` | `ok listed=0 picked=4077 executed=4077 passed=4077 failed=0 skipped=3 refused=0` |
| `blood test fuzz --fuzz 8` | picked=7 executed=7 passed=7 failed=0 skipped=24 refused=0 — 7 seeded targets × 8 cases; 24 non-seeded tests skipped in fuzz mode |
| `blood lint --json` | Exit 1 because findings exist: `count=1943 errors=0 warnings=885 advice=1058` |

A warm test cache can report fewer executed tests and a cache count; picked,
passed, failed, and skipped counts are the meaningful ones. The fuzz command
runs the `fuzz` package tests plus VM candidate/timed search over its
seed-parameterized targets; see
[`../fuzz/README.md`](../fuzz/README.md).

### Intentional skips (3)

`blood test` reports three `@skip` tests:

1. `ae.render.tree.tests paired cached versus uncached timing` — `"manual measurement: paired cached vs uncached build timing"`
2. `ae.render.tree.timing resolve cost grid full` — `"full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node"`
3. `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` — `"relative scoped selectors gain :scope specificity in ae-css desugaring"`

The first two correspond to Rust `#[ignore]` manual timing harnesses; the third
is an upstream WPT relative-scope specificity residual. They are recorded skips,
not failures, and are excluded from the picked/passed totals.

### Lint status

`blood lint` reports **0 errors**. After the workspace lint cleanup passes, the
current snapshot is 1,943 findings (885
warnings and 1,058 advice entries), down from the earlier
4,991-finding snapshot. The remaining findings are style and performance
suggestions (leading categories: `needless_clone` (1,306), `unmarked_copy` (135), `silent_catch` (101), `unused_local` (70), `clone_in_loop` (68), `conditional_assert` (47), `large_copy_struct` (30), `unwired_export` (28), plus smaller counts of `empty_catch_swallow`, `shadowed_param`, and other style/adaptation findings). See
[TESTING.md](TESTING.md#lint-status) for the cleanup policy.

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 54 | 54/54 Blood packages exist |
| Complete crates | 53 | Public API/module coverage and ported tests pass |
| Partial crates | 1 | `ae-js-vm` — arena interpreter and major JS/platform APIs implemented (152 tests); remaining gaps listed below and in `crates/ae-js-vm/PORT_STATUS.md` |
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

- **`ae-js-vm` (partial, 152 tests):** the arena runtime implements core
  values/symbols/collections, typed arrays/`ArrayBuffer`/`DataView`/`Atomics`,
  classes/private fields/super, RegExp extensions and prototype symbol methods,
  `TextEncoder`/`TextDecoder`, `structuredClone`, `URL`/`URLSearchParams`,
  `Event`/`DOMException`, `AbortController`/`AbortSignal`, in-memory Web
  Storage, console capture, timers/rAF, Promises, generators/async
  functions/async generators, `Proxy`/`Reflect`, module graph linking/live
  bindings/TLA/dynamic `import()`/import attributes/JSON-text-bytes modules,
  WebAssembly JS API, broad `crypto.subtle`, Intl constructors and Temporal
  basics, `Array[Symbol.species]`, `WeakRef`/`FinalizationRegistry`,
  `Blob`/`File`, and `ShadowRealm`. Remaining gaps: async-generator `yield*`
  awaiting delegated promises; Promise `@@species`; deferred/source-phase
  module edge cases, `import.meta.resolve`, and `eval('import.meta')`; partial
  Proxy invariants; WebAssembly imported JS functions rejected, per-call
  instance replay without persistent internal state, and no non-null
  `externref`/tag bridge; deterministic per-realm CSPRNG and AES-KW-only
  wrap/unwrap; deterministic English/Western Intl/Temporal subset; no retained
  storage/console host callbacks; no-op GC for weak references; absent
  streams/fetch and DOM/window/document wrappers/event dispatch; Web
  Animations; simplified array-species/toSpliced edges; metadata-only JIT/GC
  tiering; and shared-intrinsics `ShadowRealm`. See
  `crates/ae-js-vm/PORT_STATUS.md` and
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate).
- **`ae-net` (240 tests):** real clean-room TLS 1.3 wire messages/handshake and
  record protection, X.509 PEM/DER parsing/validation with roots, name
  constraints, EKU, CRL/OCSP material, client auth, resumption/PSK and 0-RTT
  early-data primitives, P-521, protected QUIC packet/state/retry/stateless
  reset/UDP layers, and an HTTP/3-over-protected-QUIC request/response adapter.
  Remaining gaps: crypto/TLS/QUIC are unaudited and have no external interop
  tests; default `client_config` is structural-only; no native keychain; OCSP
  responder signatures are not verified; keys are not automatically zeroized;
  no QUIC 0-RTT packets, server-side address migration, outgoing ECN marking,
  complete CID rotation, or full per-path anti-amplification accounting;
  protected HTTP/3 has no server push/GOAWAY/cancellation/dynamic QPACK/
  `HttpClient` integration; encrypted DNS transports are absent (plaintext DNS
  resolver only).
- **`ae-gpu` (19 tests):** safe HAL plus a pure-Blood `software.blood` core over
  `ae-shader` IR for the portable `Device` API, and an opt-in native macOS
  Metal backend (`metal_bridge.c` + `MetalFfi`, `MetalDevice`/pipeline/buffer/
  texture API) verified live in a standalone FFI-root workspace. Portable
  `Device` is not wired to native Metal because `ae-raster`/`ae-compositor`/
  `ae-webgpu` lack `allow_ffi: true` propagation; native Vulkan is absent.
- **`ae-shell-headless` (131 tests):** CLI eval/render/serve, file/network
  loaders, render pipeline, deterministic PNG encoder, 52 added static
  integration tests, and 3 added shadow-render tests. The `:has-slotted`
  matcher gap is fixed (`ae-style`/`ae-render-tree`). Remaining scripted/
  DOM-dependent integration tests are listed in
  `crates/ae-shell-headless/PORT_STATUS.md`.
- **Clean-room encoding, URL, codecs, and text:** `ae-encoding` now implements
  the full WHATWG decoder/encoder set including GBK, gb18030 (two/four-byte and
  GB18030-2022 overrides), EUC-KR, and ISO-2022-JP with streaming state.
  `ae-url` carries Unicode 18.0 IDNA/NFC tables, the latest PSL (10,637 rules),
  and full embedded WPT corpora (2,675 IdnaTestV2 rows, 976 urltestdata rows,
  percent-encoding rows, 93 toascii rows). `ae-codec` handles WebP VP8 loop
  filter, bilinear chroma upsampling, ALPH and first-frame animation, JPEG
  lossless/12-bit, PNG, GIF, and ICC. `ae-text` covers composite `glyf`/`gvar`
  outlines and metrics, CFF/CFF2 charstrings, broad GSUB/GPOS lookup coverage
  (including reverse chaining, cursive, mark-to-ligature, contextual/chaining
  positioning, feature variations, VariationIndex/device adjustments, lookup
  flags), bidi, UAX #14 line breaking, and grapheme clusters. Remaining limits:
  WebP extended profiles/Exif orientation are not applied; GIF/WebP animation
  only decodes the first frame; PNG rejects interlacing and unsupported depths;
  JPEG rejects CMYK/YCCK, arithmetic-coded, and hierarchical frames; text has
  no AAT/color-font tables and macOS discovery scans font directories; regex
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
  `size_t *` in generated header spelling); Metal FFI is opt-in behind
  `MetalFfi` with an `allow_ffi: true` consumer root.
- **Host/VM integration:** the arena VM still does not retain installed host
  traits or install DOM/platform globals, so `ae-runtime`/`ae-embed`/`ae-shell`/
  `ae-shell-headless`/`ae-testing`/`ae-devtools` drive host DOM and snapshot
  APIs directly and report honest errors/unsupported rows where scripts need
  missing globals. See each package's `PORT_STATUS.md`.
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
   [PARITY.md](PARITY.md).
3. **Docs mirror those files.** [CRATE_MAP.md](CRATE_MAP.md) maps each crate and
   status; [PARITY.md](PARITY.md) details gaps by area; this page records the
   latest verification snapshot and coverage totals; [CHANGELOG.md](../CHANGELOG.md)
   records releases; [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) defines the
   release verification flow; [`../fuzz/README.md`](../fuzz/README.md) maps the
   fuzz targets.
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
