# Status

This page records the current state of **Blood Engine 0.1.0** (`blood-engine/`),
the standalone Blood 0.0.26 edition of Aux Engine. For the detailed list of
per-crate gaps and adaptations see [PARITY.md](PARITY.md); for the
crate-by-crate mapping see [CRATE_MAP.md](CRATE_MAP.md). The Rust reference's
own status is a separate document: [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md);
the upstream Aux Engine repository's [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) links to this Blood
Engine edition.

## Verification snapshot

Taken on **2026-12-29** on **Darwin arm64 (macOS)** with Blood **0.0.26**
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) in a fresh `blood-engine/`
worktree at `sg/T117` (tree includes T87, T92–T114 with T97/T109/T112/T114
merged; the T115/T116 lint cleanup branches are still pending). No Rust files
were modified or built for these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test` | `ok listed=0 picked=4409 executed=4409 passed=4409 failed=0 skipped=3 refused=0` |
| `blood test fuzz --fuzz 8` | picked=20 executed=20 passed=20 failed=0 skipped=56 refused=0 — 20 seeded targets × 8 cases; 56 non-seeded tests skipped in fuzz mode |
| `blood lint --json` | Exit 1 because findings exist: `count=1992 errors=0 warnings=1000 advice=992` |

A warm test cache can report fewer executed tests and a cache count; picked,
passed, failed, and skipped counts are the meaningful ones. Representative
local per-package counts from the full run (each equals non-skipped source
`test "..."` declarations; the full workspace run executes 4,409 tests):
`ae-js-vm` 197, `ae-net` 322, `ae-gpu` 34, `ae-testing` 285,
`ae-runtime` 232, `ae-shell-headless` 172, `ae-css` 322, `ae-layout` 522,
`ae-wasm` 171, `ae-jit` 235, `ae-a11y` 150, `ae-dom` 163, `ae-style` 285
(+1 skip), `ae-render-tree` 32 (+2 skip), `ae-paint` 109, `ae-raster` 51,
`ae-encoding` 67, `ae-url` 68, `ae-codec` 57, `ae-text` 193, `ae-pdf` 19,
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

`blood lint` reports **0 errors** and **1,992 findings** (1,000 warnings and
992 advice entries; perf 1,654, correctness 183, style 155) on current main
before the in-progress T115/T116 lint cleanup merges. T110/T111/T112
behavior-neutral cleanup passes reduced earlier debt and cleared `ae-pdf` to 0,
while T97/T109/T114 added new code and findings; totals will be refreshed after
T115/T116 land. The remaining findings are concentrated in `ae-js-vm` (1,749),
`ae-testing` (87), `ae-shell-headless` (54), `ae-runtime` (42), `fuzz` (21),
`ae-shell` (14), and `ae-net` (12 advice-only), with smaller counts in
`ae-js-bytecode` (3), `ae-embed` (2), `ae-layout` (2), and single findings in
`ae-css`, `ae-dom`, `ae-js-syntax`, `ae-paint`, `ae-storage`, and `ae-wasm`.
Leading categories are `needless_clone` (1,563), `clone_in_loop` (80),
`silent_catch` (68), `shadowed_param` (52), `empty_catch_swallow` (41),
`unwired_export` (41), `unmarked_copy` (37), `bool_param_flag` (28),
`unused_fails` (18), `silent_try_discard` (17), `manual_for_else` (10),
`swappable_str_params` (9), and `unused_local` (8), plus smaller
style/adaptation counts. These remaining items are deferred style/performance
suggestions in behavior-sensitive VM/TLS/QUIC code, adapted test/fuzz harnesses,
and deliberate API-shape signatures rather than correctness errors. See
[TESTING.md](TESTING.md#lint-status) for the cleanup policy.

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 54 | 54/54 Blood packages exist |
| Complete crates | 53 | Public API/module coverage and ported tests pass |
| Partial crates | 1 | `ae-js-vm` — arena interpreter, T87/T109 arena DOM platform and T96 gap closure implemented (197 tests); remaining gaps listed below and in `crates/ae-js-vm/PORT_STATUS.md` |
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

- **`ae-js-vm` (partial, 197 tests):** the arena runtime implements core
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
  deferred namespaces, source-phase imports and `import.source` for
  `<module source>` plus JSON/text/bytes module source objects, WebAssembly JS
  API (including `WebAssembly.Tag` tag imports/exports, externref globals/values
  through a per-realm intern table, and externref `Table` JS `get`/`set`/`grow`
  with imported table bridging), broad `crypto.subtle` (including
  AES-GCM/CBC/CTR/RSA-OAEP wrapping, AES-KW wrap/unwrap, JWK metadata
  validation, and secret/public/private JWK export metadata), Intl constructors
  and Temporal basics with named-zone DST rules, `DurationFormat`/
  `RelativeTimeFormat` `formatToParts`, extended `Segmenter` rules, and
  Temporal `since`/`until` rounding, `Array[Symbol.species]` and array copy-with
  methods, `WeakRef`/`FinalizationRegistry` with explicit weak-sweep
  collection, `Blob`/`File`, pure-arena streams with byte/BYOB readers and
  writable backpressure, `Headers`/`Request`/`Response`/`fetch` objects, Web
  Animations basics, `EventTarget`, `window`/`self`/`frames` aliases,
  `ShadowRealm` with a separate intrinsic set and realm switching, and the T87
  arena DOM platform (tree wrappers, selectors, `innerHTML`/`outerHTML`,
  `DOMParser`/`XMLSerializer`, events with
  capture/bubble/once/stop/preventDefault/trusted dispatch, MutationObserver
  microtasks, forms/validation/reset, CSSOM inline styles and stylesheet/rule
  objects, Range/Selection, canvas 2D, FileReader shell, customElements
  registry/lifecycle including customized built-in elements (`extends`, parser
  `is`, upgrades) and form-associated `ElementInternals` basics, shadow roots,
  `NodeFilter`/`TreeWalker`/`NodeIterator`, `DOMRect`/`DOMRectReadOnly`,
  `Element.animate` style sampling, named window props and extras). Remaining
  gaps: layout-backed synchronous reads inside script
  (`getBoundingClientRect` returns a zero `DOMRect`, `getClientRects`/`offset*`/
  `client*` are empty/zero, `getComputedStyle` covers inline/UA declarations
  only, `elementFromPoint` returns `null`, `document.fonts` resolves
  immediately), shell animation cascade and transition/animation event
  dispatch into JS, full form submission/state callbacks, `ElementInternals`
  ARIA reflection, scoped registries and full custom-element reaction timing,
  stateful `DomHost`/`ConsoleHost`/`WebStorageHost` trait delivery (snapshot
  sync is used instead), a stateless function-pointer-only `fetch()` handler,
  some exotic byte-stream/tee/pipe edge cases, WebAssembly imported JS
  callbacks rejected, per-call instance replay without persistent unexported
  state (start functions re-run, module-defined tag identities regenerate on
  replay, `WebAssembly.Exception` construction/trapping absent, exported-only
  externref table writes cannot be injected), deterministic per-realm CSPRNG
  and storage-limited RSA key parameters, deterministic English/Western
  Intl/Temporal subset with simplified named-zone DST gap/overlap
  disambiguation and legacy bound-accessor leniency, explicit weak sweeps that
  clear targets/run cleanup callbacks but do not reclaim arena cells,
  simplified metadata-only JIT/GC hooks, `eval('import.meta')` parser
  SyntaxError, and limited ShadowRealm `importValue` breadth (JSON/text/bytes
  source-phase modules and host `$262` module source hooks outside it). See
  `crates/ae-js-vm/PORT_STATUS.md` and
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate).
- **`ae-net` (322 tests):** clean-room standard TLS 1.3 RFC 8446 wire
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
  resolver transports: DoH (HTTP/1.1 POST/GET, gzip/deflate body decoding with
  dedicated loopback test, opt-in HTTP/2 via `HttpClient`, and T114 opt-in
  HTTP/3 over protected QUIC with loopback GET and pinned-config POST), DoT
  (with connection reuse helper), DoQ (address failover over protected QUIC),
  EDNS(0) OPT encode/parse helpers, and an opt-in bounded retry policy. X.509
  adds explicit loopback OCSP/CRL fetch helpers, T114 `_with_config` fetch and
  plan helpers accepting a caller `ClientConfig` (pinned verifier or explicit
  trust roots, HTTPS accept/reject loopback tested), an OCSP request nonce
  extension encoding, and bound `ServerConfig` refresh helpers. An opt-in macOS
  `KeychainFfi` bridge (`keychain_bridge.c`) with `KeychainProvider` adapters
  was live-verified only on an isolated temporary keychain. Remaining gaps:
  crypto/TLS/QUIC are unaudited and lack external interop tests; default
  `client_config` is structural-only; no non-macOS keychain and the default
  login-keychain path is unverified; revocation remains snapshot-based with
  explicit fetch/refresh helpers (no in-handshake fetch, background scheduler,
  arbitrary function-pointer callbacks, `requestorName`, or OCSP response nonce
  verification; `ServerConfig` refresh plan lacks a per-plan TLS config field;
  default fetch helpers still use structural TLS checks); HTTP/2 0-RTT is not
  attempted; QUIC remains a compact state machine without full RFC 9002 frame
  packing or an enforced pacing scheduler and 0-RTT uses conservative
  pre-peer-parameter defaults; automatic key rotation is count-based; HTTP/3
  dynamic QPACK encoder acknowledgment heuristics remain compact and pushed
  `:path` extraction decodes static-QPACK PUSH_PROMISE blocks only; no DNS
  system-resolver integration, DNSSEC, TSIG, EDNS COOKIE/ECS policy, or proxy
  (EDNS(0) OPT helpers remain manual);
  HTTP/1.1 DoH and default DoT open a new connection per query; DoT reuse is
  opt-in and has no session-resumption test; DoQ has no 0-RTT/resumption/retry
  tokens; retry is same-transport only with no cross-transport fallback; only
  loopback tests exist (no external endpoints). `ae-net` currently carries 12
  advice-only lint findings.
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
- **`ae-shell-headless` (172 tests):** CLI eval/render/serve, file/network
  loaders, render pipeline, deterministic PNG encoder, and static/scripted/
  shadow/golden/host-adapted integration tests. T87 unblocked 10 script-driven
  tests via the `RuntimeDomHost`↔realm snapshot bridge; T97 ported the
  serve-stdin/binary CLI cases, wired script `fetch()` through
  `OpenedLoader`/`NetLoader`, added dynamic external classic script loading,
  nested static `iframe`/`object` child viewport rasterization, shadow
  closed-root paint (with host-side `elementFromPoint` adaptation), vendored
  WPT selection/filters fixtures, network page/fetch/redirect/external-resource
  tests, 100 top-sites cases in 20 batches plus the daily-driver smoke test,
  and restored byte-exact goldens (`inline.png`, `block.png`, `flex-grid.png`).
  The production workspace loader was fixed and
  `web_animation_paint.blood` renamed `web_animation_paint_tests.blood`, so
  `blood run xtask -- status` now runs. Remaining gaps: layout-backed
  `getComputedStyle`/`Element.animate` cascade (`font_ready`, `list_image`),
  live external network `example_domain_renders_a_png`, sequential prefetch
  (concurrent prefetch test omitted), parent-to-child
  `contentWindow`/`contentDocument` mutation and nested-frame `onload` crossing
  realms, in-script closed-root `elementFromPoint`, the scripted
  `web_animation` variant, the ignored golden-regenerate helper, and
  `@color-profile` resolution listed in
  `crates/ae-shell-headless/PORT_STATUS.md`.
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
  CoreText FFI. `ae-pdf` (19 tests, 0 lint findings) adds xref/object streams,
  hybrid `XRefStm`, incremental `/Prev`, indirect xref `/Length`, safe inline
  image (`BI`/`ID`/`EI`) skipping, Flate/LZW/ASCIIHex/ASCII85/RunLength filters
  with TIFF/PNG predictors, StandardEncoding/MacRomanEncoding tables with
  indirect `/Encoding` dictionaries, `ToUnicode`/`Differences` fonts, direct
  `/ActualText` replacement, and Form XObjects (matrix accepted but not
  applied). Remaining limits: WebP ANIM background fill is opt-in; APNG frames
  and non-tag Exif payloads are not decoded; GIF/WebP `decode_image` returns
  only the first frame while animation APIs expose all frames; JPEG rejects
  CMYK/YCCK, arithmetic-coded, and hierarchical frames; text has no
  AAT/color-font tables, curated SA dictionaries, GDEF CaretValue format 2
  skipped, and `shape_text*` defaults to `ppem = 0`; PDF inline-image pixels
  and DCT/JPX/CCITTFax/JBIG2/Crypt filters are unsupported, named `/Properties`
  `/ActualText` is not resolved, Type0 without `ToUnicode` lacks CID/CFF maps,
  simple fonts without `/Encoding` use WinAnsi fallback, and encryption/
  rendering are out of scope; regex tables remain Unicode 17.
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
  `preventDefault` are covered by scripted tests. T97 added selection export
  sync, bare-identifier `ReferenceError`, body `onload`, the host-driven
  script `fetch()` queue via `OpenedLoader`/`NetLoader`, dynamic external
  classic script loading, nested static `iframe`/`object` child viewport
  rasterization, and test262 module data-map wiring with cooperative
  agent/Atomics fallbacks. `ae-runtime` (232 tests), `ae-embed` (20 tests),
  `ae-shell` (46 tests), `ae-shell-headless` (172 tests), `ae-testing` (285
  tests), and `ae-devtools` (11 tests) implement the host-side
  DOM/storage/snapshot APIs; the arena VM still lacks synchronous
  layout/cascade-backed geometry and font settlement, stateful host trait
  retention, and frame `contentWindow` mutation/`onload` crossing realms.
  Curated WPT DOM fixtures report 18 PASS / 3 FAIL / 2 UNSUPPORTED (only
  Worker/WebSocket absent). See each package's `PORT_STATUS.md`; where a
  package snapshot lags, this page's measured snapshot and passing tests are
  authoritative.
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
   [PARITY.md](PARITY.md). Where a package snapshot lags, current tree behavior
   and this page's measured snapshot are authoritative, while package module
   maps and gap lists remain the primary adaptation record.
3. **Docs mirror those files.** [CRATE_MAP.md](CRATE_MAP.md) maps each crate and
   status; [PARITY.md](PARITY.md) details gaps by area; this page records the
   latest verification snapshot and coverage totals; [CHANGELOG.md](../CHANGELOG.md)
   records releases; [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) defines the
   release verification flow; [`../fuzz/README.md`](../fuzz/README.md) maps the
   fuzz targets. The upstream Aux Engine repository's [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md)
   links to this Blood Engine edition.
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
   test-count claims against source declarations; re-run it after documentation
   edits. The production workspace loader was fixed in T97, so `xtask status`
   runs cleanly from the workspace root. The T115/T116 focused lint cleanup is
   pending; refresh lint counts after those lint merges land.

## Related documents

- [ARCHITECTURE.md](ARCHITECTURE.md) — pipeline and Blood adaptations.
- [PARITY.md](PARITY.md) — honest gap detail per crate/area.
- [CRATE_MAP.md](CRATE_MAP.md) — all 54 crates and ancillary packages.
- [TESTING.md](TESTING.md) — commands, fuzz runs, skips, fixtures, lint status.
- [SECURITY.md](SECURITY.md) — experimental security posture.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release identity and checks.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target mapping and invariants.
- [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) — Rust reference status.
- [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) — upstream Rust reference overview (links to this
  Blood Engine edition).
