# Changelog

All notable changes to **Blood Engine** (the Blood edition of Aux Engine under
`blood-engine/`). The Rust workspace at the repository root is versioned and
documented separately.

## [0.1.0] — 2026-12-29

Initial Blood Engine release: a full-workspace Blood 0.0.26 port of Aux Engine,
renamed from the temporary `blood/` directory to `blood-engine/`.

### Added

- Blood workspace (`workspace.blood`) with members `crates/*`, `devtools-ui`,
  `xtask`, and `bindings`, pinned to Blood toolchain **0.0.26**.
- **54 Blood crate packages** under `crates/`, one per Rust workspace crate,
  with matching package names and dotted namespaces (for example `ae-net` →
  `ae.net`, `ae-js-vm` → `ae.js.vm`). 53 crates are complete; `ae-js-vm` is
  partial.
- **Ancillary packages:** `xtask` (14 tests), `bindings` (14 tests), and
  `devtools-ui` (2 tests).
- Ported unit and integration test suites across the workspace, with vendored
  fixtures under package `testdata/` directories and generated data tables
  embedded in `.blood` files.
- Documentation set under `docs/`:
  [ARCHITECTURE.md](docs/ARCHITECTURE.md), [CRATE_MAP.md](docs/CRATE_MAP.md),
  [STATUS.md](docs/STATUS.md), [PARITY.md](docs/PARITY.md),
  [BUILDING.md](docs/BUILDING.md), [TESTING.md](docs/TESTING.md),
  [PORTING.md](docs/PORTING.md), [CONVENTIONS.md](docs/CONVENTIONS.md), and
  [SECURITY.md](docs/SECURITY.md).
- MIT [`LICENSE`](LICENSE) copied from the repository-root license.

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
- Partial crate (1): **`ae-js-vm`** — arena interpreter implements core values,
  symbols, collections, typed arrays/`ArrayBuffer`/`DataView`/`Atomics`,
  classes/private fields/`super`, RegExp extensions,
  `TextEncoder`/`TextDecoder`, `structuredClone`, `URL`/`URLSearchParams`,
  `Event`/`DOMException`, `AbortController`/`AbortSignal`, in-memory Web
  Storage, console capture, timers/rAF, basic Promises,
  `Intl.Locale`/`Intl.PluralRules`, and `crypto.subtle` digest/HMAC. Missing:
  generators/async continuations, `Proxy`/`Reflect`, module live bindings and
  dynamic import, WebAssembly JS API, full WebCrypto, full Intl/Temporal,
  DOM/window/document wrappers and event dispatch, fetch/streams/Blob, Web
  Animations, moving-GC/JIT semantics, and miscellaneous edge semantics. Full
  detail in `crates/ae-js-vm/PORT_STATUS.md`.

### Notable Blood adaptations

- **Arena JavaScript VM:** typed `JsValue` enum and `Vec` arenas replace
  NaN-boxed GC cells and moving GC; no `unsafe`; host installers use generic
  bounds because Blood has no stored trait objects. `Realm` does not retain
  `DomHost`/`ConsoleHost`/`WebStorageHost`/`FetchHost`; `heap_stats` reports the
  fixed reservation with zero collection counters.
- **Software GPU HAL:** `ae-gpu` implements a pure-Blood execution core over
  `ae-shader` IR for both Metal and Vulkan HAL paths; native driver FFI is not
  linked and documented in `crates/ae-gpu/metal/ffi.blood`. `ae-raster`,
  `ae-paint`, `ae-compositor`, and `ae-webgpu` submit through this HAL.
- **Safe codegen and JIT planners:** `ae-codegen` emits arm64/x86-64 and runs
  leaves through safe byte-stream emulators (no native executable pages);
  `ae-jit` ports planners/safepoints/loop compilers but runtime entry points
  evaluate at Tier 0 with empty telemetry; `ae-wasm` JIT leaves use the safe
  emulator and a deterministic fallback blinding key.
- **FFI bridges:** `ae-appkit` uses `appkit_bridge.c` and the safe `AppKitFfi`
  service for live macOS windows; `ae-sandbox` uses the `OsSandbox` extern
  service with macOS Seatbelt and Linux `PR_SET_NO_NEW_PRIVS` only;
  `ae-embed-ffi` exports the C ABI with `out_len: *mut u64`; `ae-kernel`
  isolates sandbox spawn behind the `KernelSandbox` service; `bindings` models
  the binding contract with a `Native` service.
- **Clean-room data and codecs:** pure-Blood implementations replace external
  Rust crates for encoding (`ae-encoding`), URL/IDNA/PSL (`ae-url`, Unicode 16
  tables), regex (Unicode 17 tables), text/OpenType shaping (`ae-text`),
  PNG/JPEG/GIF/WebP/ICC (`ae-codec`), PDF (`ae-pdf`), XML/XSLT, shaders, and
  WebCrypto primitives (`ae-storage.crypto`).
- **Ownership and services:** no `Drop` (explicit `close`/`release`/`defer`),
  no `Rc<RefCell<_>>`/`Arc` in application code (owned values, `std.hot` boxes,
  index tokens/callbacks), and explicit `needs`/`provide` service rows for host
  I/O and randomness.
- **Honest host/VM integration:** `ae-runtime`, `ae-embed`, `ae-devtools`,
  `ae-shell`, `ae-shell-headless`, and `ae-testing` drive host DOM and snapshot
  APIs directly, adapt script-dependent tests, and report ERROR/UNSUPPORTED
  rows rather than fabricating passes; nine packages carry `PORT_STATUS.md`
  files recording adaptations and gaps.
- **Transport and platform gaps documented:** `ae-net` TLS is control-plane
  only (no record encryption/X.509), QUIC is an in-memory model, encrypted DNS
  is absent, and HTTP/3 QPACK uses static-table mode; Linux sandbox enforcement
  is `PR_SET_NO_NEW_PRIVS` only; `ae-js-vm` partial gaps are itemized in
  [docs/PARITY.md](docs/PARITY.md).

### Verification

- `blood check` — `ok: check` (whole workspace).
- `blood test` — `ok listed=0 picked=3815 executed=3815 passed=3815 failed=0
  skipped=3 refused=0` (3 intentional skips: two `ae.render.tree` manual timing
  harnesses and one `ae.style` WPT relative-scope cascade residual).
- `blood lint --json` — 0 errors, 2,522 warnings, 2,469 advice findings
  (4,991 total, exit 1); deferred style debt documented in
  [docs/TESTING.md](docs/TESTING.md#lint-status).
- Blood toolchain: 0.0.26 (`blood 0.0.26`), pinned in `workspace.blood`.
- Rust reference tree untouched; existing Rust working-tree state was left as-is.

### Known limitations

- Experimental, pre-alpha; not production software. See
  [docs/SECURITY.md](docs/SECURITY.md).
- The port is not full browser conformance; the test suite is the ported
  unit/integration suite with curated fixture slices, not complete WPT/Test262
  runs.
- Lint debt (4,991 findings, 0 errors) deferred to a focused per-package pass.
- Native Linux verification of Blood Engine is not recorded for this release.

[0.1.0]: https://github.com/robzilla1738/aux-engine
