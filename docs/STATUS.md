# Status

This page records the current state of **Blood Engine** (`blood-engine/`). For
the detailed list of per-crate gaps and adaptations see [PARITY.md](PARITY.md);
for the crate-by-crate mapping see [CRATE_MAP.md](CRATE_MAP.md). The Rust
reference's own status is a separate document:
[`../../docs/STATUS.md`](../../docs/STATUS.md).

## Verification snapshot

Taken on **2026-12-29** on **Darwin arm64 (macOS)** with Blood **0.0.26**
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) in a clean `blood-engine/`
checkout. No Rust files were modified or built for these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test` | `ok listed=0 picked=3815 executed=3815 passed=3815 failed=0 skipped=3 refused=0` |
| `blood lint --json` | Exit 1 because findings exist: `count=4991 errors=0 warnings=2522 advice=2469` |

A warm test cache can report fewer executed tests and a cache count (an earlier
snapshot recorded `executed=2381 cached=1434` with the same 3,815 passed);
picked/passed/failed/skipped counts are the meaningful ones.

### Intentional skips (3)

`blood test` reports three `@skip` tests:

1. `ae.render.tree.tests paired cached versus uncached timing` — `"manual measurement: paired cached vs uncached build timing"`
2. `ae.render.tree.timing resolve cost grid full` — `"full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node"`
3. `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` — `"relative scoped selectors gain :scope specificity in ae-css desugaring"`

The first two correspond to Rust `#[ignore]` manual timing harnesses; the third
is an upstream WPT relative-scope specificity residual. They are recorded skips,
not failures, and are excluded from the 3,815 passed count.

### Lint status

`blood lint` reports **0 errors**. The 4,991 warnings/advice findings are style
and performance suggestions (primarily `needless_clone`, `clone_in_loop`,
`manual_for_else`, `shadowed_param`, `unmarked_copy`, `large_copy_struct`,
`silent_catch`, and intentional adapted test patterns). A mechanical bulk fix
across ~585k lines was deliberately deferred to avoid semantic changes. See
[TESTING.md](TESTING.md#lint-status) for the cleanup recommendation.

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 54 | 54/54 Blood packages exist |
| Complete crates | 53 | Public API/module coverage and ported tests pass |
| Partial crates | 1 | `ae-js-vm` — arena interpreter and major pure modules implemented; gaps listed below and in `crates/ae-js-vm/PORT_STATUS.md` |
| Ancillary packages | 3 | `xtask`, `bindings`, `devtools-ui` — complete (14, 14, and 2 tests respectively) |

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

- **`ae-js-vm` (partial):** core arena runtime, values/symbols, collections,
  typed arrays/`ArrayBuffer`/`DataView`/`Atomics`, classes/private fields/super,
  RegExp extensions, `TextEncoder`/`TextDecoder`, `structuredClone`,
  `URL`/`URLSearchParams`, `AbortController`/`AbortSignal`, `Event`/
  `DOMException`, in-memory Web Storage, console capture, timers/rAF, basic
  Promises, `Intl.Locale`/`Intl.PluralRules`, and `crypto.subtle` digest/HMAC
  exist. Missing: generators/async continuations, `Proxy`/`Reflect`, module live
  bindings/dynamic import, WebAssembly JS API, full WebCrypto, full
  Intl/Temporal, DOM/window/document wrappers and event dispatch,
  fetch/streams/Blob, Web Animations, moving-GC/JIT semantics, and miscellaneous
  edge semantics. This is the main engine-level parity gap.
- **`ae-net`:** TLS is control-plane only (no record encryption/X.509 chain
  validation); QUIC is an in-memory driver; only plaintext DNS resolution exists;
  HTTP/3 QPACK uses static-table mode with capacity zero.
- **`ae-gpu`:** pure-Blood software backend over `ae-shader` IR; native
  Metal/Vulkan driver FFI is not linked (documented in
  `crates/ae-gpu/metal/ffi.blood`). `ae-raster`, `ae-paint`, `ae-compositor`,
  and `ae-webgpu` submit through this HAL.
- **`ae-codegen` / `ae-jit` / `ae-wasm`:** compilers, planners, and safe
  byte-stream emulators are ported; no native executable pages or machine-code
  execution. `ae-jit` runtime entry points evaluate at Tier 0 with empty
  telemetry; `ae-wasm` GC opcodes are not executed and JIT leaves use a
  deterministic fallback blinding key.
- **`ae-appkit` / `ae-sandbox` / `ae-embed-ffi`:** safe FFI bridges. macOS
  AppKit calls go through `appkit_bridge.c`; sandboxing on Linux enforces
  `PR_SET_NO_NEW_PRIVS` only (seccomp/Landlock are policy models); the C ABI's
  `out_len` is `*mut u64` (ABI-compatible on 64-bit hosts, differs from
  `size_t *` in generated header spelling).
- **Clean-room parsers/codecs:** partial GBK/GB18030/EUC-KR/ISO-2022-JP
  decoding; Unicode 16.0 URL tables (2,671/2,675 IdnaTestV2 rows) vs. Unicode 17
  regex tables; text shaping lacks composite glyphs, `gvar` outline
  interpolation, CFF, and many OpenType lookups; WebP lossy omits loop filtering
  and uses nearest chroma upsampling; animated WebP/GIF return only the first
  frame.
- **Host/VM integration:** the arena VM does not retain installed host traits or
  install DOM/platform globals, so `ae-runtime`/`ae-embed`/`ae-shell`/
  `ae-shell-headless`/`ae-testing`/`ae-devtools` drive host DOM and snapshot
  APIs directly and report honest errors/unsupported rows where scripts need
  missing globals. See each package's `PORT_STATUS.md`.

## How status is tracked

1. **Code, tests, and manifests are authoritative.** `package.blood` records
   package membership, dependencies, and FFI; `*.blood` files hold source and
   tests. A status claim must be backed by a passing scoped or workspace test.
2. **Nine packages carry `PORT_STATUS.md`** with module maps, deliberate
   adaptations, and dependency gaps: `ae-devtools`, `ae-embed`, `ae-embed-ffi`,
   `ae-jit`, `ae-js-vm`, `ae-runtime`, `ae-shell`, `ae-shell-headless`,
   `ae-testing`. Packages without a `PORT_STATUS.md` record limits in module
   comments and this documentation set.
3. **Docs mirror those files.** [CRATE_MAP.md](CRATE_MAP.md) maps each crate and
   status; [PARITY.md](PARITY.md) details gaps by area; this page records the
   latest verification snapshot and coverage totals; [CHANGELOG.md](../CHANGELOG.md)
   records releases.
4. **Status vocabulary:** *Complete* (ported API/module/test scope with notes),
   *Partial* (material unimplemented portion: currently only `ae-js-vm`), and
   the ancillary packages (complete). Reference-scope limits (things the Rust
   crate itself also documents, such as `ae-pdf` not rendering) are kept as
   notes rather than hidden.
5. **Updating status:** when a gap closes or a port changes behavior, update the
   relevant `PORT_STATUS.md`/source comment, then this page's snapshot, the
   affected rows in [CRATE_MAP.md](CRATE_MAP.md) and [PARITY.md](PARITY.md), and
   [CHANGELOG.md](../CHANGELOG.md). Re-run `blood check` and the **whole**
   workspace `blood test` after `ae-js-vm` changes, because adapted tests in
   `ae-testing`, `ae-jit`, `ae-runtime`, and the shells assert the observed
   arena-VM behavior and can become stale.

## Related documents

- [ARCHITECTURE.md](ARCHITECTURE.md) — pipeline and Blood adaptations.
- [PARITY.md](PARITY.md) — honest gap detail per crate/area.
- [CRATE_MAP.md](CRATE_MAP.md) — all 54 crates and ancillary packages.
- [TESTING.md](TESTING.md) — commands, skips, fixtures, lint status.
- [SECURITY.md](SECURITY.md) — experimental security posture.
- [`../../docs/STATUS.md`](../../docs/STATUS.md) — Rust reference status.
