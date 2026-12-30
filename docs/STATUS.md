# Status

This page records the current state of **Blood Engine 0.1.0** (`blood-engine/`),
the standalone Blood 0.0.26 edition of Aux Engine. For the detailed list of
per-crate gaps and adaptations see [PARITY.md](PARITY.md); for the
crate-by-crate mapping see [CRATE_MAP.md](CRATE_MAP.md). The Rust reference's
own status is a separate document: [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md);
the upstream Aux Engine repository's [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) links to this Blood
Engine edition.

## Verification snapshot

Taken on **2026-12-30** on **Darwin arm64 (macOS)** with Blood **0.0.26**
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) in a fresh `blood-engine/`
worktree at `sg/T133` from current `main` (tree includes T118, T119, T121–T131,
including T129 headless-shell parity and T130 HTTPS proxy transport). No Rust
files were modified or built for these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test` | `ok listed=0 picked=4470 executed=4470 passed=4470 failed=0 skipped=4 refused=0` |
| `blood test fuzz --fuzz 8` | picked=20 executed=20 passed=20 failed=0 skipped=56 refused=0 — 20 seeded targets × 8 cases; 56 non-seeded tests skipped in fuzz mode |
| `blood lint --json` | Exit 1 because findings exist: `count=106 errors=0 warnings=43 advice=63` |
| `blood run xtask -- status` | Status audit passed: 0 violations (after docs count refresh) |

A warm test cache can report fewer executed tests and a cache count; picked,
passed, failed, and skipped counts are the meaningful ones. Representative
local per-package counts from the full run (each equals non-skipped source
`test "..."` declarations; the full workspace run executes 4,470 tests):
`ae-js-vm` 203, `ae-net` 358, `ae-gpu` 37, `ae-testing` 285,
`ae-runtime` 232, `ae-shell-headless` 183 (+1 skip), `ae-css` 322, `ae-layout` 522,
`ae-wasm` 171, `ae-jit` 235, `ae-a11y` 150, `ae-dom` 163, `ae-style` 285
(+1 skip), `ae-render-tree` 32 (+2 skip), `ae-paint` 109, `ae-raster` 51,
`ae-encoding` 67, `ae-url` 68, `ae-codec` 61, `ae-text` 194, `ae-pdf` 19,
`ae-sandbox` 16, `ae-shell` 46, `ae-devtools` 11, `ae-embed` 20, `fuzz` 76,
`xtask` 22, `bindings` 19, `devtools-ui` 7, and `cli` 0 (thin CLI wrapper);
every other package also passes its ported suite. A scoped
`blood test crates/ae-raster` reports 127 picked because the scoped query
includes transitive dependency tests (`ae.paint`, `ae.shell`, `ae.testing`)
alongside the package's 51 local tests. The fuzz command runs the `fuzz`
package tests plus VM candidate/timed search over its seed-parameterized
targets; see [`../fuzz/README.md`](../fuzz/README.md).

### Intentional skips (4)

`blood test` reports four `@skip` tests:

1. `ae.render.tree.tests paired cached versus uncached timing` — `"manual measurement: paired cached vs uncached build timing"`
2. `ae.render.tree.timing resolve cost grid full` — `"full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node"`
3. `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` — `"relative scoped selectors gain :scope specificity in ae-css desugaring"`
4. `ae.shell.headless.golden_pages regenerate_goldens` — `"writes testdata/golden; run manually to regenerate"`

The first two correspond to Rust `#[ignore]` manual timing harnesses; the third
is an upstream WPT relative-scope specificity residual; the fourth is the
upstream `#[ignore]` golden-regeneration maintenance helper, kept as an
explicit skipped row. They are recorded skips, not failures, and are excluded
from the picked/passed totals.

### Lint status

`blood lint` reports **0 errors** and **106 findings** (43 warnings and 63
advice entries; correctness 40, style 41, perf 25) on current main at this
snapshot. Earlier T110/T111/T112/T115/T116/T126 cleanup passes reduced debt and
cleared `ae-pdf` to 0; T116 cleaned `ae-js-vm` to 9 advice findings; T126
removed `ae-net` needless clones/unused needs, leaving `ae-net` at 12
advice-only. T129's VM/runtime/headless-worker additions and `std.sys.Threads`
service propagation account for the current total. Findings are concentrated
in `ae-js-vm` (22 advice), `fuzz` (21 warnings), `ae-testing` (20: 17 warnings,
3 advice), `ae-shell-headless` (15: 5 warnings, 10 advice), `ae-net` (12
advice), `ae-runtime` (5 advice), `ae-js-bytecode` (3 advice), `ae-layout` (2
advice), and single advice findings in `ae-css`, `ae-dom`, `ae-js-syntax`,
`ae-paint`, `ae-storage`, and `ae-wasm`; `ae-pdf` and `ae-gpu` are at 0.
Categories are `unwired_export` 40, `needless_clone` 21, `bool_param_flag` 19,
`swappable_str_params` 9, `unused_needs` 6, `shadowed_param` 4,
`unmarked_copy` 3, `large_copy_struct` 3, and `clone_in_loop` 1. These
remaining items are deferred style/performance suggestions in behavior-sensitive
VM/TLS/QUIC code, adapted test/fuzz harnesses, and deliberate API-shape
signatures rather than correctness errors. A follow-up lint-cleanup pass is
pending; refresh the counts after it lands. See
[TESTING.md](TESTING.md#lint-status) for the cleanup policy.

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 54 | 54/54 Blood packages exist |
| Complete crates | 53 | Public API/module coverage and ported tests pass |
| Partial crates | 1 | `ae-js-vm` — arena interpreter, T87/T109/T124 arena DOM platform and T96 gap closure implemented (203 tests); remaining gaps listed below and in `crates/ae-js-vm/PORT_STATUS.md` |
| Ancillary packages | 5 | `xtask` (22 tests), `bindings` (19 tests), `devtools-ui` (7 tests), `fuzz` (76 tests; 20 seeded targets), and `cli` (0 tests; thin root CLI wrapper for `ae-shell-headless`) |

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

- **`ae-js-vm` (partial, 203 tests):** the arena runtime implements core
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
  API (including `WebAssembly.Tag` tag imports/exports with stable linked
  identities, `WebAssembly.Exception` construction/`is`/`getArg`/`stack` and
  uncaught exception materialization, imported JavaScript function callbacks
  bridged through resumable host-call steps, persistent live instances with
  start-once/unexported state, externref globals/values through a per-realm
  intern table, and externref `Table` JS `get`/`set`/`grow` including
  exported-only table writes), broad `crypto.subtle` (including
  AES-GCM/CBC/CTR/RSA-OAEP wrapping, AES-KW wrap/unwrap, JWK metadata
  validation, and secret/public/private JWK export metadata), Intl constructors
  and Temporal basics with named-zone DST rules, `DurationFormat`/
  `RelativeTimeFormat` `formatToParts`, extended `Segmenter` rules, and
  Temporal `since`/`until` rounding, `Array[Symbol.species]` and array copy-with
  methods, `WeakRef`/`FinalizationRegistry` with explicit weak-sweep
  collection, `Blob`/`File`, pure-arena streams with byte/BYOB readers and
  writable backpressure, `Headers`/`Request`/`Response`/`fetch` objects, Web
  Animations basics, `EventTarget`, `window`/`self`/`frames` aliases,
  `ShadowRealm` with a separate intrinsic set, realm switching, and
  JSON/text/bytes `importValue` module data, and the T87/T109/T124 arena DOM
  platform (tree wrappers, selectors, `innerHTML`/`outerHTML`,
  `DOMParser`/`XMLSerializer`, events with
  capture/bubble/once/stop/preventDefault/trusted dispatch, MutationObserver
  microtasks, forms/validation/reset, CSSOM inline styles and stylesheet/rule
  objects, Range/Selection, canvas 2D, FileReader shell, customElements
  registry/lifecycle including customized built-in elements (`extends`, parser
  `is`, upgrades), form-associated `ElementInternals` with ARIA reflection and
  `formAssociatedCallback`/`formDisabledCallback`, shadow roots,
  `NodeFilter`/`TreeWalker`/`NodeIterator`, `DOMRect`/`DOMRectReadOnly`,
  `Element.animate` style sampling, named window props and extras). Remaining
  gaps: layout-backed synchronous reads inside script
  (`getBoundingClientRect` and `offset*` reflect host-bound geometry only
  during font settlement, `getClientRects` returns empty, `client*`/`scroll*`
  reflect only bound metrics, `getComputedStyle` covers inline/UA declarations
  plus the `listStyleImage` author/animation cascade, `elementFromPoint`
  returns `null`), full shell animation cascade and transition/animation event
  dispatch into JS (animation keyframe/easing sampling for
  `listStyleImage`/`display` and CSS transition/`transitionend` dispatch are
  implemented; `document.fonts` keeps one stable `FontFaceSet` per document
  whose `ready` settles after layout), full form submission encodings/`formStateRestoreCallback`
  settlement, scoped registries and full custom-element reaction timing,
  stateful `DomHost`/`ConsoleHost`/`WebStorageHost` trait delivery (snapshot
  sync is used instead), a stateless function-pointer-only `fetch()` handler,
  some exotic byte-stream/tee/pipe edge cases, WebAssembly start functions that
  call an imported JavaScript function during instantiation (unsupported),
  multi-value host-callback results read as indexed object properties rather
  than full `CreateListFromArrayLike`, and externref intern tables not GC
  traced/swept, deterministic per-realm CSPRNG and storage-limited RSA key
  parameters, deterministic English/Western Intl/Temporal subset with
  simplified named-zone DST gap/overlap disambiguation and legacy
  bound-accessor leniency, explicit weak sweeps that clear targets/run cleanup
  callbacks but do not reclaim arena cells, simplified metadata-only JIT/GC
  hooks, `eval('import.meta')` parser SyntaxError, and limited ShadowRealm
  `importValue` breadth (host `$262` module source hooks outside it). See
  `crates/ae-js-vm/PORT_STATUS.md` and
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate).
- **`ae-net` (358 tests):** clean-room standard TLS 1.3 RFC 8446 wire
  messages/handshake and record protection, X.509 PEM/DER parsing/validation
  with roots, name constraints, EKU, CRL/OCSP material and revocation hooks,
  OCSP responder signature verification plus requestorName, response nonce
  echo and freshness verification, IDNA/punycode host matching, exact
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
  (with connection reuse and T119 PSK resumption), DoH PSK resumption, DoQ
  (address failover over protected QUIC), EDNS(0) OPT encode/parse helpers with
  automatic `ResolverOptions.edns`/`edns_do_bit` OPT attachment, and an opt-in
  bounded retry policy. X.509 adds explicit loopback OCSP/CRL fetch helpers,
  T114 `_with_config` fetch/plan helpers accepting a caller `ClientConfig`,
  T119 per-plan TLS configuration (`X509RevocationRefreshPlan.with_client_config`)
  and verified fetch/refresh helpers, and bound `ServerConfig` refresh helpers.
  HTTP proxy support adds `ProxySettings`, absolute-form HTTP requests,
  HTTPS CONNECT tunnels, Basic auth, bypass rules (including IPv4 CIDR and
  port wildcards), pool isolation, per-hop redirects, and DoH-over-proxy;
  SOCKS5 adds no-auth/userpass, CONNECT host/IP/HTTPS tunnels,
  `socks5://`/`socks5h://`, and DoH-over-SOCKS5; HTTPS proxy URLs run TLS to
  the proxy, CONNECT, and a nested TLS 1.3 handshake to the target. An opt-in
  macOS `KeychainFfi` bridge (`keychain_bridge.c`) with `KeychainProvider`
  adapters was live-verified only on an isolated temporary keychain. Remaining
  gaps: crypto/TLS/QUIC are unaudited and lack external interop tests; default
  `client_config` is structural-only; no non-macOS keychain and the default
  login-keychain path is unverified; revocation remains snapshot-based with
  explicit fetch/refresh helpers (no in-handshake fetch or background
  scheduler; default fetch helpers still use structural TLS checks); HTTP/2
  0-RTT is not attempted; QUIC remains a compact state machine without full
  RFC 9002 frame packing or an enforced pacing scheduler and 0-RTT uses
  conservative pre-peer-parameter defaults; automatic key rotation is
  count-based; HTTP/3 dynamic QPACK encoder acknowledgment heuristics remain
  compact and pushed `:path` extraction decodes static-QPACK PUSH_PROMISE
  blocks only; no PAC fetching or in-client PAC evaluation (only
  `from_pac_result` parsing), no Digest/NTLM/Negotiate proxy auth, no IPv6
  CIDR bypass, no proxy option for DoT/DoQ/plaintext resolvers, no MASQUE/
  CONNECT-UDP or HTTP/3-over-proxy, no separate proxy TLS trust config, and no
  DNS system-resolver integration, DNSSEC, TSIG, or EDNS COOKIE/ECS policy;
  HTTP/1.1 DoH and default DoT open a new connection per query; DoQ has no
  0-RTT/resumption/retry tokens; retry is same-transport only with no
  cross-transport fallback; only loopback tests exist (no external endpoints).
  `ae-net` currently carries 12 advice-only lint findings.
- **`ae-gpu` (37 tests):** safe HAL plus portable `Device`, which routes
  `BackendKind.Metal` through the native macOS arm64 driver in
  `metal/native.blood` via `MetalFfi` and the 1,724-line `metal_bridge.c` C
  shim, and routes `BackendKind.Vulkan` through native `VulkanDevice` via
  `VulkanFfi` and `vulkan_bridge.c`. Live in-tree tests cover device lifecycle,
  compute/buffer roundtrip, triangle render/texture roundtrip, stage-in draw,
  typed error paths, and WGSL differential semantics. T118 wires portable
  `Device.new(BackendKind.Vulkan)` to the native `VulkanDevice` on every host
  with no silent software fallback: Linux creates the native device (missing
  `libvulkan.so.1` maps to typed `BackendUnavailable`), and non-Linux hosts
  including macOS return typed `BackendUnavailable`. `Metal` and
  `Device.new_preferred()` remain on the native Metal path unchanged. Native
  Vulkan provides `libvulkan.so.1` dlopen/dlsym, device/queue, SPIR-V shader
  module, compute pipeline/layout, host-visible buffer create/write/read,
  compute dispatch, explicit release, and the Rust typed milestone errors for
  graphics pipeline/texture/render-pass. The bridge cross-compiles cleanly for
  Linux x86_64/aarch64 and macOS stubs link/test in tree, but no live Linux
  Vulkan runtime was exercised. `allow_ffi: true` and both
  `needs { ae.gpu.MetalFfi }` and `VulkanFfi` are propagated through
  `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`, whose
  test/`main` roots provide both services. The pure-Blood `software.blood` core
  is retained only as a standalone helper module.
- **`ae-shell-headless` (183 tests plus 1 skipped manual helper; 162/162
  active Rust test functions represented):** CLI eval/render/serve,
  file/network loaders, render pipeline, deterministic PNG encoder, and
  static/scripted/shadow/golden/host-adapted integration tests. T87 unblocked
  10 script-driven tests via the `RuntimeDomHost`↔realm snapshot bridge; T97
  ported the serve-stdin/binary CLI cases, wired script `fetch()` through
  `OpenedLoader`/`NetLoader`, added dynamic external classic script loading,
  nested static `iframe`/`object` child viewport rasterization, shadow
  closed-root paint (with host-side `elementFromPoint` adaptation), vendored
  WPT selection/filters fixtures, network page/fetch/redirect/external-resource
  tests, 100 top-sites cases in 20 batches plus the daily-driver smoke test, and
  restored byte-exact goldens (`inline.png`, `block.png`, `flex-grid.png`).
  T125 ported the six remaining `render.rs` tests and the live
  `https://example.com/` render case, added CSS transition/`transitionend`
  dispatch into the realm, linear DOM reconciliation, and OS-TLS entropy
  seeding for document fetch. T129 closed the remaining active test cases:
  `font_ready::ready_drives_paint_for_loaded_and_missing_faces` via stable
  per-document `document.fonts` `FontFaceSet`/pending `ready` settlement, host
  layout metric binding, and host font injection; both `list_image` Web
  Animations tests via easing/keyframes/`currentColor`/`listStyleImage`
  cascade sampling and cascade-aware `getComputedStyle.listStyleImage`; and
  `network_prefetch::independent_images_are_fetched_concurrently_and_stay_bounded`
  via a bounded worker-thread prefetch bucket pool with per-worker HTTP clients,
  shared cache merge, and `std.sys.Threads` propagation through the public
  render entry points and callers. The production workspace loader was fixed
  and `web_animation_paint.blood` renamed
  `web_animation_paint_tests.blood`, so `blood run xtask -- status` now runs.
  Remaining gaps: scripted `contentWindow`/`contentDocument` mutation and
  parent frame `onload` dispatch crossing realms in nested replaced elements;
  synchronous layout-backed `document.elementFromPoint` and arbitrary
  script-time geometry/cascade reads (the realm cannot call host layout
  synchronously); unseeded HTTPS subresource loads in `net_loader` until
  callers provide `std.sys.Random`; the skipped golden-regenerate maintenance
  helper; and `@color-profile` resolution, listed in
  `crates/ae-shell-headless/PORT_STATUS.md`.
- **Clean-room encoding, URL, codecs, PDF, and text:** `ae-encoding` (67 tests)
  implements the full WHATWG decoder/encoder set including GBK, gb18030
  (two/four-byte and GB18030-2022 overrides), EUC-KR, and ISO-2022-JP with
  streaming state. `ae-url` (68 tests) carries Unicode 18.0 IDNA/NFC tables,
  the latest PSL (10,637 rules), and full embedded WPT corpora (2,675
  IdnaTestV2 rows, 976 urltestdata rows, percent-encoding rows, 93 toascii
  rows). `ae-codec` (61 tests) handles WebP VP8 loop filter, bilinear chroma
  upsampling, ALPH, ICC/Exif orientation, animated WebP/GIF APIs, and APNG
  multi-frame animation (`png_decode_animation`, `acTL`/`fcTL`/`fdAT`, dispose/
  blend/delays/loops/orientation), JPEG lossless/12-bit, PNG
  16-bit/Adam7/eXIf/iCCP, and ICC. `ae-text` (194 tests)
  covers composite `glyf`/`gvar` outlines and metrics, CFF/CFF2 charstrings with
  fixed-point Type 2 arithmetic/`seac`/encodings, broad GSUB/GPOS lookup
  coverage (including FeatureVariations 1.1, ppem GPOS/GDEF caret devices,
  CaretValue format 2 `glyf` outline point indices, VariationIndex/device
  adjustments, lookup flags), bidi, UAX #14 line breaking,
  grapheme clusters, and Thai/Lao/Khmer/Burmese dictionaries, with opt-in
  CoreText FFI. `ae-pdf` (19 tests, 0 lint findings) adds xref/object streams,
  hybrid `XRefStm`, incremental `/Prev`, indirect xref `/Length`, safe inline
  image (`BI`/`ID`/`EI`) skipping, Flate/LZW/ASCIIHex/ASCII85/RunLength filters
  with TIFF/PNG predictors, StandardEncoding/MacRomanEncoding tables with
  indirect `/Encoding` dictionaries, `ToUnicode`/`Differences` fonts, direct
  `/ActualText` replacement, and Form XObjects (matrix accepted but not
  applied). Remaining limits: WebP ANIM background fill is opt-in; non-tag
  Exif payloads are not decoded; default `decode_image` returns only the
  default/first frame while animation APIs expose all frames; JPEG rejects
  CMYK/YCCK, arithmetic-coded, and hierarchical frames; text has no
  AAT/color-font tables, curated SA dictionaries, CFF outlines have no
  CaretValue format 2 point numbering, and `shape_text*` defaults to
  `ppem = 0`; PDF inline-image pixels
  and DCT/JPX/CCITTFax/JBIG2/Crypt filters are unsupported, named `/Properties`
  `/ActualText` is not resolved, Type0 without `ToUnicode` lacks CID/CFF maps,
  simple fonts without `/Encoding` use WinAnsi fallback, and encryption/
  rendering are out of scope; regex tables remain Unicode 17.
- **`ae-codegen` / `ae-jit` / `ae-wasm`:** compilers, planners, and safe
  byte-stream emulators are ported; no native executable pages or machine-code
  execution. `ae-jit` runtime entry points evaluate at Tier 0 with empty
  telemetry; `ae-wasm` GC opcodes are not executed and JIT leaves use a
  deterministic fallback blinding key. T124 added resumable host-call
  suspension/resume (`HostStep`/`HostFunc.suspend`/`invoke_step`/`resume_step`/
  `cancel_step`) and persistent live instance support in `ae-wasm` for
  `ae-js-vm` WebAssembly imported JavaScript callbacks and start-once state.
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
  Vulkan FFI behind `VulkanFfi` (both propagated through portable `Device`
  consumers); `ae-net` exposes opt-in macOS `KeychainFfi`; `ae-text` exposes
  opt-in macOS `CoreTextFfi`.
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
  agent/Atomics fallbacks. T129 added stable `document.fonts` settlement,
  animation keyframe/easing and `listStyleImage` cascade sampling, host layout
  metric binding during settlement, hit-testing/dom-sync exports, and
  `std.sys.Threads` propagation through the public render entry points and
  `cli.headless.main` (which also needs `std.sys.Random`). `ae-runtime` (232
  tests), `ae-embed` (20 tests), `ae-shell` (46 tests), `ae-shell-headless`
  (183 tests), `ae-testing` (285 tests), and `ae-devtools` (11 tests) implement
  the host-side DOM/storage/snapshot APIs; the arena VM still lacks arbitrary
  synchronous layout/cascade-backed geometry, full shell animation/timeline
  event dispatch, stateful host trait retention, and frame
  `contentWindow` mutation/`onload` crossing realms.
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
2. **Twenty packages carry `PORT_STATUS.md`** with module maps, deliberate
   adaptations, and dependency gaps: `ae-a11y`, `ae-agent`, `ae-audio`,
   `ae-codec`, `ae-devtools`, `ae-embed`, `ae-embed-ffi`, `ae-gpu`, `ae-jit`,
   `ae-js-vm`, `ae-net`, `ae-pdf`, `ae-raster`, `ae-runtime`, `ae-sandbox`,
   `ae-shell`, `ae-shell-headless`, `ae-testing`, `ae-text`, and `ae-workers`.
   Packages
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
   runs cleanly from the workspace root. T115/T116/T126/T129 lint and service
   changes have merged; refresh lint counts after any further lint-cleanup pass
   (a follow-up pass is pending).

## Related documents

- [ARCHITECTURE.md](ARCHITECTURE.md) — pipeline and Blood adaptations.
- [PARITY.md](PARITY.md) — honest gap detail per crate/area.
- [CRATE_MAP.md](CRATE_MAP.md) — all 54 crates and five ancillary packages (59 entries).
- [TESTING.md](TESTING.md) — commands, fuzz runs, skips, fixtures, lint status.
- [SECURITY.md](SECURITY.md) — experimental security posture.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release identity and checks.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target mapping and invariants.
- [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) — Rust reference status.
- [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) — upstream Rust reference overview (links to this
  Blood Engine edition).
