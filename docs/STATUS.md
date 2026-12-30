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
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) in a fresh `blood-engine/`
worktree at `sg/T113` (tree includes T87, T92–T96, T99–T108, and T110/T111).
No Rust files were modified or built for these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test` | `ok listed=0 picked=4361 executed=4361 passed=4361 failed=0 skipped=3 refused=0` |
| `blood test fuzz --fuzz 8` | picked=20 executed=20 passed=20 failed=0 skipped=56 refused=0 — 20 seeded targets × 8 cases; 56 non-seeded tests skipped in fuzz mode |
| `blood lint --json` | Exit 1 because findings exist: `count=1925 errors=0 warnings=978 advice=947` |

A warm test cache can report fewer executed tests and a cache count; picked,
passed, failed, and skipped counts are the meaningful ones. Representative
local per-package counts from the full run (each equals non-skipped source
`test "..."` declarations; the full workspace run executes 4,361 tests):
`ae-js-vm` 190, `ae-net` 317, `ae-gpu` 34, `ae-testing` 284,
`ae-runtime` 232, `ae-shell-headless` 141, `ae-css` 322, `ae-layout` 522,
`ae-wasm` 171, `ae-jit` 235, `ae-a11y` 150, `ae-dom` 163, `ae-style` 285
(+1 skip), `ae-render-tree` 32 (+2 skip), `ae-paint` 109, `ae-raster` 51,
`ae-encoding` 67, `ae-url` 68, `ae-codec` 57, `ae-text` 193, `ae-pdf` 15,
`ae-sandbox` 16, `ae-shell` 46, `ae-devtools` 11, `ae-embed` 20, `fuzz` 76,
`xtask` 22, `bindings` 19, and `devtools-ui` 7; every other package also
passes its ported suite. A scoped `blood test crates/ae-raster` reports 127
picked because the scoped query includes transitive dependency tests
(`ae.paint`, `ae.shell`, `ae.testing`) alongside the package's 51 local tests.
The fuzz command runs the `fuzz` package tests plus VM candidate/timed search
over its seed-parameterized targets; see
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

`blood lint` reports **0 errors** and **1,925 findings** (978 warnings and 947
advice entries; perf 1,595, correctness 179, style 151), down from the earlier
2,099 snapshot after T110/T111 behavior-neutral cleanup passes (T111 reduced
`ae-net` to 12 advice-only findings). The remaining findings are concentrated in
`ae-js-vm` (1,732), `ae-testing` (72), `ae-runtime` (31), `fuzz` (21), and
`ae-shell-headless` (17), with `ae-shell` (14), `ae-pdf` (13), and `ae-net`
(12) next. Leading categories are `needless_clone` (1,504), `clone_in_loop`
(78), `silent_catch` (64), `shadowed_param` (49), `empty_catch_swallow` (41),
`unwired_export` (41), `unmarked_copy` (36), `bool_param_flag` (28),
`unused_fails` (19), `silent_try_discard` (17), `manual_for_else` (10), and
`swappable_str_params` (9), plus smaller style/adaptation counts. These
remaining items are deferred style/performance suggestions in behavior-sensitive
VM/TLS/QUIC code, adapted test/fuzz harnesses, and deliberate API-shape
signatures rather than correctness errors. See
[TESTING.md](TESTING.md#lint-status) for the cleanup policy.

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 54 | 54/54 Blood packages exist |
| Complete crates | 53 | Public API/module coverage and ported tests pass |
| Partial crates | 1 | `ae-js-vm` — arena interpreter, T87 arena DOM platform, and T96 gap closure implemented (190 tests); remaining gaps listed below and in `crates/ae-js-vm/PORT_STATUS.md` |
| Ancillary packages | 4 | `xtask` (22 tests), `bindings` (19 tests), `devtools-ui` (7 tests), and `fuzz` (76 tests; 20 seeded targets) |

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

- **`ae-js-vm` (partial, 190 tests):** the arena runtime implements core
  values/symbols/collections, typed arrays/`ArrayBuffer`/`DataView`/`Atomics`,
  classes/private fields/super, RegExp extensions and prototype symbol methods,
  `TextEncoder`/`TextDecoder`, `structuredClone`, `URL`/`URLSearchParams`,
  `Event`/`DOMException`, `AbortController`/`AbortSignal`, in-memory Web
  Storage, console capture, timers/rAF, Promises with `@@species` and subclass
  construction, generators/async functions/async generators (async-iterator
  `return()` promises awaited; async-generator `yield*` awaits delegated
  results), `Proxy`/`Reflect` with proxy-of-proxy forwarding and revoked-proxy
  paths, module graph linking/live bindings/TLA/dynamic `import()`/import
  attributes/JSON-text-bytes modules/module data maps/`import.meta.resolve`,
  deferred and `<module source>` namespaces, WebAssembly JS API (including
  externref globals/values through a per-realm intern table), broad
  `crypto.subtle` (including AES-GCM/CBC/CTR/RSA-OAEP wrapping, AES-KW
  wrap/unwrap, JWK metadata validation, and secret/public/private JWK export
  metadata), Intl constructors and Temporal basics with named-zone DST rules,
  `DurationFormat`/`RelativeTimeFormat` `formatToParts`, extended `Segmenter`
  rules, and Temporal `since`/`until` rounding, `Array[Symbol.species]` and
  array copy-with methods, `WeakRef`/`FinalizationRegistry` with explicit
  weak-sweep collection, `Blob`/`File`, pure-arena streams with byte/BYOB
  readers and writable backpressure, `Headers`/`Request`/`Response`/`fetch`
  objects, Web Animations basics, `EventTarget`, `window`/`self`/`frames`
  aliases, `ShadowRealm`, and the T87 arena DOM platform (tree wrappers,
  selectors, `innerHTML`/`outerHTML`, `DOMParser`/`XMLSerializer`, events with
  capture/bubble/once/stop/preventDefault/trusted dispatch, MutationObserver
  microtasks, forms/validation/reset, CSSOM inline styles and stylesheet/rule
  objects, Range/Selection, canvas 2D, FileReader shell, customElements
  registry/lifecycle, shadow roots, `NodeFilter`/`TreeWalker`/`NodeIterator`,
  `DOMRect`/`DOMRectReadOnly`, `Element.animate` style sampling, named window
  props and extras). Remaining gaps: layout-backed synchronous reads inside
  script (`getBoundingClientRect` returns a zero `DOMRect`, `getClientRects`/
  `offset*`/`client*` are empty/zero, `getComputedStyle` covers inline/UA
  declarations only, `elementFromPoint` returns `null`, `document.fonts`
  resolves immediately), shell animation cascade and transition/animation
  event dispatch into JS, customized built-in elements (`extends`), stateful
  `DomHost`/`ConsoleHost`/`WebStorageHost` trait delivery (snapshot sync is
  used instead), a stateless function-pointer-only `fetch()` handler, some
  exotic byte-stream/tee/pipe edge cases, WebAssembly imported JS callbacks
  rejected, per-call instance replay without persistent unexported state, and
  tag imports/exports not bridged (externref table values not bridged either),
  deterministic per-realm CSPRNG, deterministic English/Western Intl/Temporal
  subset with simplified named-zone DST gap/overlap disambiguation and legacy
  bound-accessor leniency, explicit weak sweeps that clear targets/run cleanup
  callbacks but do not reclaim arena cells, simplified metadata-only JIT/GC
  hooks, source-phase imports beyond `<module source>`, and shared-intrinsics
  `ShadowRealm`. The Rust `ae-testing` test262 executor has not yet been rewired
  to the module data-map APIs (active T97). See
  `crates/ae-js-vm/PORT_STATUS.md` and
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate).
- **`ae-net` (317 tests):** clean-room standard TLS 1.3 RFC 8446 wire
  messages/handshake and record protection, X.509 PEM/DER parsing/validation
  with roots, name constraints, EKU, CRL/OCSP material and revocation hooks,
  OCSP responder signature verification, IDNA/punycode host matching, exact
  civil-time validity bounds, RSA-PSS inference/SPKI restrictions, P-521,
  client authentication (Ed25519, RSA-PSS, and seeded deterministic ECDSA
  P-256/P-384/P-521), live PSK resumption/session-ticket storage and 0-RTT
  early-data key schedule with TCP ticket APIs, HTTP/1.1 0-RTT early request
  data with rejection resend fallback (multi-record, configurable server skip
  bounds), protected QUIC packet/state/retry/stateless-reset/UDP layers with
  0-RTT packets and rejection fallback, automatic TLS transport-parameter
  extension 0x0039 exchange and negotiated limits, connection
  close/draining/idle-timeout states, ECN marking/ACK_ECN response,
  PATH_CHALLENGE migration and per-path anti-amplification, NEW_TOKEN,
  active-limit CID rotation, key-phase updates, NewReno congestion plus
  advisory pacing, and a frame-metadata retransmission ledger, plus HTTP/3
  over protected QUIC (control streams, GOAWAY, server push/push-cache, push
  cancellation, stream state table, dynamic QPACK sessions with
  blocked-stream/capacity backpressure, RFC 7838 Alt-Svc auto-upgrade/fallback,
  and `HttpClient.with_http3(true)` UDP loopback with reconnect). Encrypted DNS
  resolver transports: DoH (HTTP/1.1 POST/GET, gzip/deflate body decoding, opt-in
  HTTP/2 via `HttpClient`), DoT (with connection reuse helper), DoQ (address
  failover over protected QUIC), EDNS(0) OPT encode/parse helpers, and an
  opt-in bounded retry policy. X.509 adds explicit loopback OCSP/CRL fetch
  helpers and bound `ServerConfig` refresh helpers. An opt-in macOS
  `KeychainFfi` bridge (`keychain_bridge.c`) with `KeychainProvider` adapters
  was live-verified only on an isolated temporary keychain. Remaining gaps:
  crypto/TLS/QUIC are unaudited and lack external interop tests; default
  `client_config` is structural-only; no non-macOS keychain and the default
  login-keychain path is unverified; revocation remains snapshot-based with
  explicit fetch/refresh helpers (no in-handshake fetch, background scheduler,
  OCSP nonce/requestorName, or arbitrary function-pointer callbacks); HTTP/2
  0-RTT is not attempted; QUIC remains a compact state machine without full
  RFC 9002 frame packing or an enforced pacing scheduler and 0-RTT uses
  conservative pre-peer-parameter defaults; automatic key rotation is
  count-based; HTTP/3 dynamic QPACK encoder acknowledgment heuristics remain
  compact and pushed `:path` extraction decodes static-QPACK PUSH_PROMISE
  blocks only; no DNS system-resolver integration, DNSSEC, TSIG, EDNS
  COOKIE/ECS policy, HTTP/3 DoH, or proxy; DoH HTTP/1.1 and default DoT open a
  new connection per query; DoQ has no 0-RTT/resumption/retry tokens; retry is
  opt-in and has no cross-transport fallback; only loopback tests exist (no
  external endpoints). `ae-net` currently carries 12 advice-only lint findings.
- **`ae-gpu` (34 tests):** safe HAL plus portable `Device`, which on macOS arm64
  routes `BackendKind.Metal` through the native driver in `metal/native.blood`
  via `MetalFfi` and the 1,724-line `metal_bridge.c` C shim. Live in-tree tests
  cover device lifecycle, compute/buffer roundtrip, triangle render/texture
  roundtrip, stage-in draw, typed error paths, and WGSL differential semantics.
  T93 adds an opt-in native Linux Vulkan 1.3 bridge (`vulkan_bridge.c`,
  `VulkanFfi`, `VulkanDevice`): `libvulkan.so.1` dlopen/dlsym, device/queue,
  SPIR-V shader module, compute pipeline/layout, host-visible buffer
  create/write/read, compute dispatch, explicit release, and the Rust typed
  milestone errors for graphics pipeline/texture/render-pass. The bridge
  cross-compiles cleanly for Linux x86_64/aarch64 and macOS stubs link/test in
  tree, but no live Linux Vulkan runtime was exercised. Portable `Device` on
  Vulkan remains on the pure-Blood `software.blood` core; the workspace roots
  do not yet provide `VulkanFfi` for it, and native Vulkan is opt-in only.
  `allow_ffi: true` and `needs { ae.gpu.MetalFfi }` are propagated through
  `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`.
- **`ae-shell-headless` (141 tests):** CLI eval/render/serve, file/network
  loaders, render pipeline, deterministic PNG encoder, and static/scripted/
  shadow/golden/host-adapted integration tests. T87 unblocked 10 script-driven
  tests via the `RuntimeDomHost`↔realm snapshot bridge (trusted
  `DOMContentLoaded`/`load`, canvas pixels/forms/shadow roots/stylesheets,
  `window.onload`, named-window publication). T95's `ae-raster` fractional-edge
  parity made `inline.png`, `block.png`, and `flex-grid.png` byte-exact.
  Remaining gaps: layout-backed script geometry and cascade-aware
  `getComputedStyle`, `document.fonts` settlement, shell `Element.animate`
  cascade integration, script `fetch()` bridge, dynamic external script
  loader, nested `iframe`/`object` loading/painting, sequential prefetch,
  `@color-profile`, and corpus-dependent tests listed in
  `crates/ae-shell-headless/PORT_STATUS.md` (which carries a stale raster
  snapping note). Active T97 will change these counts.
- **Clean-room encoding, URL, codecs, PDF, and text:** `ae-encoding` (67 tests)
  implements the full WHATWG decoder/encoder set including GBK, gb18030
  (two/four-byte and GB18030-2022 overrides), EUC-KR, and ISO-2022-JP with
  streaming state. `ae-url` (68 tests) carries Unicode 18.0 IDNA/NFC tables,
  the latest PSL (10,637 rules), and full embedded WPT corpora (2,675
  IdnaTestV2 rows, 976 urltestdata rows, percent-encoding rows, 93 toascii
  rows). `ae-codec` (57 tests) handles WebP VP8 loop filter, bilinear chroma
  upsampling, ALPH, ICC/Exif orientation, animated WebP/GIF APIs, JPEG
  lossless/12-bit, PNG 16-bit/Adam7/eXIf/iCCP, and ICC. `ae-text` (193 tests)
  covers composite `glyf`/`gvar` outlines and metrics, CFF/CFF2 charstrings with
  fixed-point Type 2 arithmetic/`seac`/encodings, broad GSUB/GPOS lookup
  coverage (including FeatureVariations 1.1, ppem GPOS/GDEF caret devices,
  VariationIndex/device adjustments, lookup flags), bidi, UAX #14 line breaking,
  grapheme clusters, and Thai/Lao/Khmer/Burmese dictionaries, with opt-in
  CoreText FFI. `ae-pdf` (15 tests) adds xref/object streams, hybrid `XRefStm`,
  incremental `/Prev`, Flate/LZW/ASCIIHex/ASCII85/RunLength filters with
  TIFF/PNG predictors, `ToUnicode`/`Differences` fonts, and Form XObjects.
  Remaining limits: WebP ANIM background fill is opt-in; APNG frames and
  non-tag Exif payloads are not decoded; GIF/WebP `decode_image` returns only
  the first frame while animation APIs expose all frames; JPEG rejects
  CMYK/YCCK, arithmetic-coded, and hierarchical frames; text has no
  AAT/color-font tables, curated SA dictionaries, GDEF CaretValue format 2
  skipped, and `shape_text*` defaults to `ppem = 0`; PDF inline images/
  `/ActualText` are skipped and some encodings fall back to WinAnsi; regex
  tables remain Unicode 17.
- **`ae-codegen` / `ae-jit` / `ae-wasm`:** compilers, planners, and safe
  byte-stream emulators are ported; no native executable pages or machine-code
  execution. `ae-jit` runtime entry points evaluate at Tier 0 with empty
  telemetry; `ae-wasm` GC opcodes are not executed and JIT leaves use a
  deterministic fallback blinding key.
- **`ae-appkit` / `ae-sandbox` / `ae-embed-ffi` / native `ae-gpu` / `ae-net` /
  `ae-text`:** opt-in FFI bridges. macOS AppKit calls go through
  `appkit_bridge.c`; `ae-sandbox` keeps macOS Seatbelt on `OsSandbox` and adds
  an opt-in Linux `LinuxSandboxFfi` bridge (`sandbox_bridge.c`) implementing
  seccomp-BPF deny-lists and Landlock rulesets (cross-compiled for Linux
  x86_64/aarch64, live Linux kernel verification not performed; existing
  `apply_current_process_sandbox` still enforces only `PR_SET_NO_NEW_PRIVS` on
  Linux, and namespace isolation remains a policy model); the C ABI's `out_len`
  is `*mut u64` (ABI-compatible on 64-bit hosts, differs from `size_t *` in
  generated header spelling); `ae-gpu` exposes Metal FFI behind `MetalFfi` and
  opt-in Vulkan FFI behind `VulkanFfi`; `ae-net` exposes opt-in macOS
  `KeychainFfi`; `ae-text` exposes opt-in macOS `CoreTextFfi`.
- **Host/VM integration:** T87's snapshot bridge (`ae.runtime.dom_sync`) feeds
  the live `RuntimeDomHost` tree into the realm's arena DOM before evaluation/
  scripts/events and exports mutations back, wired through `WindowProxy`,
  `Embed`, `ae.devtools.Session`, `ae-shell`, and `ae-shell-headless`. Trusted
  `DOMContentLoaded`/`window load` dispatch, canvas pixel transfer, forms,
  shadow roots, stylesheet sync, and trusted mouse events with
  `preventDefault` are covered by scripted tests. `ae-runtime` (232 tests),
  `ae-embed` (20 tests), `ae-shell` (46 tests), `ae-shell-headless` (141
  tests), `ae-testing` (284 tests), and `ae-devtools` (11 tests) implement the
  host-side DOM/storage/snapshot APIs; the arena VM still lacks synchronous
  layout/cascade-backed geometry, stateful host trait retention, and a dynamic
  external loader/fetch bridge. Curated WPT DOM fixtures now report 18 PASS /
  3 FAIL / 2 UNSUPPORTED (only Worker/WebSocket absent). Active T97 will
  rewire `ae-testing` module-data APIs and change counts. See each package's
  `PORT_STATUS.md` (some snapshots predate the latest merges).
- **Fuzz package:** 76 tests across 20 seeded targets (7 original Rust-mirrored
  targets including `jit_diff`, plus 13 extended parser/codec/network targets)
  and 56 deterministic non-seeded tests. `blood test fuzz --fuzz 8` runs the 20
  seeded targets for 8 cases each and skips the 56 non-seeded tests.

## How status is tracked

1. **Code, tests, and manifests are authoritative.** `package.blood` records
   package membership, dependencies, and FFI; `*.blood` files hold source and
   tests. A status claim must be backed by a passing scoped or workspace test.
2. **Eighteen packages carry `PORT_STATUS.md`** with module maps, deliberate
   adaptations, and dependency gaps: `ae-audio`, `ae-codec`, `ae-devtools`,
   `ae-embed`, `ae-embed-ffi`, `ae-gpu`, `ae-jit`, `ae-js-vm`, `ae-net`,
   `ae-pdf`, `ae-raster`, `ae-runtime`, `ae-sandbox`, `ae-shell`,
   `ae-shell-headless`, `ae-testing`, `ae-text`, and `ae-workers`. Packages
   without one record limits in module comments and this documentation set; see
   [PARITY.md](PARITY.md). Some package `PORT_STATUS.md` snapshots carry stale
   details (for example `ae-shell-headless` still describes the old raster
   snapping difference and older package test counts can reflect scoped
   transitive runs rather than local declarations); current tree behavior and
   this page's snapshot are authoritative, while package module maps and gap
   lists remain the primary adaptation record.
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
   VM/JIT behavior. `blood run xtask -- status` audits workspace members,
   relative links in `docs/STATUS.md`/`README.md`, and package-attached numeric
   test-count claims against source declarations; re-run it (or its
   `audit_blood_status` helpers) after documentation edits. Note that running
   `xtask status` through the workspace loader may still be affected by the
   active T97 shell-headless loader work, and the active T109/T112 branches
   (JS VM gaps and PDF additions) are not part of this snapshot.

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
