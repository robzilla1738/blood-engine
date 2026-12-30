# Status

This page records the current state of **Blood Engine 0.1.0** (`blood-engine/`),
the standalone Blood 0.0.26 edition of Aux Engine. **Status: complete against
the Dec 14 commit (`47e5ce48`).** Upstream Aux Engine has since advanced
(730+ commits at the Dec 24 commit `80d9660b`); parity work against that newer
target is tracked separately. For the detailed list of
per-crate gaps and adaptations see [PARITY.md](PARITY.md); for the
crate-by-crate mapping see [CRATE_MAP.md](CRATE_MAP.md). The Rust reference's
own status is a separate document: [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md);
the upstream Aux Engine repository's [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) links to this Blood
Engine edition.

## Verification snapshot

Taken on **2026-12-30** on **Darwin arm64 (macOS)** with Blood **0.0.26**
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) in a fresh `blood-engine/`
worktree at `sg/T147` from current `main` (tree includes T134–T146: layout-query
handler, Worker/WebSocket, proxy TLS trust/DoT proxy, Exif/COLR-CPAL, PDF
ActualText/DCT, live Linux Vulkan and sandbox probes, seeded HTTPS/shell
navigation, fuzz round 3, and lint cleanup). No Rust files were modified or
built for these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test` | `ok listed=0 picked=4574 executed=4574 passed=4574 failed=0 skipped=5 refused=0` |
| `blood test fuzz --fuzz 8` | picked=26 executed=26 passed=26 failed=0 skipped=75 refused=0 — 26 seeded targets × 8 cases; 75 non-seeded tests skipped in fuzz mode |
| `blood lint --json` | Exit 1 because findings exist: `count=76 errors=0 warnings=46 advice=30` |
| `blood run xtask -- status` | Status audit passed: 0 violations (after docs count refresh) |

A warm test cache can report fewer executed tests and a cache count; picked,
passed, failed, and skipped counts are the meaningful ones. Representative
local per-package counts from the full run (each equals non-skipped source
`test "..."` declarations; the full workspace run executes 4,574 tests):
`ae-js-vm` 220, `ae-net` 366, `ae-gpu` 38 (37 macOS + 1 Linux-only),
`ae-testing` 285, `ae-runtime` 239, `ae-shell-headless` 189 (+1 skip),
`ae-css` 322, `ae-layout` 522, `ae-wasm` 171, `ae-jit` 235, `ae-a11y` 150,
`ae-dom` 163, `ae-style` 285 (+1 skip), `ae-render-tree` 32 (+2 skip),
`ae-paint` 109, `ae-raster` 51, `ae-encoding` 67, `ae-url` 68, `ae-codec` 66,
`ae-text` 199, `ae-pdf` 22, `ae-sandbox` 16, `ae-shell` 46, `ae-devtools` 11,
`ae-embed` 21 (26 picked scoped including transitive tests), `ae-audio` 14,
`ae-webnn` 7, `ae-webrtc` 10, `ae-workers` 8, `fuzz` 101, `xtask` 22,
`bindings` 19, `devtools-ui` 7, and `cli` 0 (thin CLI wrapper); every other
package also passes its ported suite. A scoped
`blood test crates/ae-raster` reports 127 picked because the scoped query
includes transitive dependency tests (`ae.paint`, `ae.shell`, `ae.testing`)
alongside the package's 51 local tests. The fuzz command runs the `fuzz`
package tests plus VM candidate/timed search over its seed-parameterized
targets; see [`../fuzz/README.md`](../fuzz/README.md).

A separate live **x86_64 Ubuntu 24.04** run of the full `blood test` on the
latest merged tree (before the final lint-only T146 and layout `for-else`
commits) reported **4,542 passed / 0 failed / 37 macOS-only skips / 0 refused**.
The Linux-only `ae.gpu.live linux vulkan portable device computes via wgsl
spirv` test passed on x86_64 lavapipe, and T138 cross-target Blood builds for
x86_64/aarch64 Linux via zig `BLOOD_CC` wrappers succeeded (`cli`, `ae-shell`
with C bridges, sandbox probe) alongside native aarch64 Docker lavapipe Vulkan
compute and seccomp/Landlock probes. T142's associated Linux verification
recorded 96 passed / 1 skipped with the macOS-only `ae-appkit` test gated. No
physical GPU was exercised, non-coherent memory paths were not forced, and
many live Linux features remain unverified.

### Intentional skips (5)

`blood test` reports five skipped tests on macOS arm64:

1. `ae.render.tree.tests paired cached versus uncached timing` — `"manual measurement: paired cached vs uncached build timing"`
2. `ae.render.tree.timing resolve cost grid full` — `"full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node"`
3. `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` — `"relative scoped selectors gain :scope specificity in ae-css desugaring"`
4. `ae.shell.headless.golden_pages regenerate_goldens` — `"writes testdata/golden; run manually to regenerate"`
5. `ae.gpu.live linux vulkan portable device computes via wgsl spirv` — `"target os mismatch (requires linux)"`

The first two correspond to Rust `#[ignore]` manual timing harnesses; the third
is an upstream WPT relative-scope specificity residual; the fourth is the
upstream `#[ignore]` golden-regeneration maintenance helper, kept as an
explicit skipped row; the fifth is the Linux-only live Vulkan compute test,
skipped on macOS by its `@target(os: "linux")` gate and passed on the x86_64
Linux run. They are recorded skips, not failures, and are excluded from the
picked/passed totals.

### Lint status

`blood lint` reports **0 errors** and **76 findings** (46 warnings and 30
advice entries; correctness 46, style 27, perf 3) on current main at this
snapshot. Behavior-neutral cleanup passes T110/T111/T112/T115/T116/T126/T132/T146
removed all mechanical debt (`ae-pdf` is at 0, `ae-net` at 12 advice-only,
`ae-js-vm` at 6 advice); T146 reduced 95 findings to 76 with
`Interp.transport_tasks` as a `VecDeque` and a private
`dom_make_event_instance`, with no lint config disables. All 76 remaining
findings are intentional: `unwired_export` 46 (27 public fuzz target entry
points, 17 `ae-testing` public harness/utility exports, 2 `ae-shell-headless`
public wrappers) and public-API advice (`bool_param_flag` 19,
`swappable_str_params` 5, `unmarked_copy` 3, `large_copy_struct` 3) left to
avoid API churn. Per package: `fuzz` 27, `ae-testing` 17, `ae-net` 12,
`ae-js-vm` 6, `ae-js-bytecode` 3, `ae-layout` 2, `ae-shell-headless` 2, and
single advice findings in `ae-css`, `ae-dom`, `ae-js-syntax`, `ae-paint`,
`ae-runtime`, `ae-storage`, and `ae-wasm`; `ae-pdf`, `ae-gpu`, `ae-text`,
`ae-codec`, and most others are at 0. See [TESTING.md](TESTING.md#lint-status)
for policy.

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 54 | 54/54 Blood packages exist |
| Complete crates | 53 | Public API/module coverage and ported tests pass |
| Partial crates | 1 | `ae-js-vm` — arena interpreter, T87/T109/T124 arena DOM platform, T134 layout handler/Function/wasm/ARIA, and T145 Worker/WebSocket implemented (220 tests); remaining gaps listed below and in `crates/ae-js-vm/PORT_STATUS.md` |
| Ancillary packages | 5 | `xtask` (22 tests), `bindings` (19 tests), `devtools-ui` (7 tests), `fuzz` (101 tests; 26 seeded targets), and `cli` (0 tests; thin root CLI wrapper for `ae-shell-headless`) |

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

- **`ae-js-vm` (partial, 220 tests):** the arena runtime implements core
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
  `Element.animate` style sampling, named window props and extras). T134 adds
  the `LayoutQuery`/`Realm.set_layout_handler` protocol
  (`getBoundingClientRect`/`getClientRects`/`offset*`/`client*`/`scroll*`,
  `elementFromPoint`/`elementsFromPoint`, viewport, `getComputedStyle`, and
  font availability/ready gating), a real `Function` constructor with
  Script-goal `import.meta` `SyntaxError`, WebAssembly start functions that
  call imported JS through a hidden resumable export, multi-value
  `CreateListFromArrayLike` arity checks, ShadowRealm `importValue`
  source-phase/non-source dependencies, `FormData`/`requestSubmit`/`formdata`
  events, and ARIA string/element-reference reflection. T145 adds real Worker
  and WebSocket interfaces: Workers run classic scripts in isolated in-process
  arena realms with script-loader/handler hooks, structured-clone messages,
  async error/terminate, and Blob URLs; WebSockets implement the state machine,
  constants, events, host transport hooks, and `MessageEvent`/`CloseEvent`/
  `ErrorEvent`; weak-GC root tracing covers transport payloads, WebSocket and
  Blob URL registries, and wasm externref intern seeds. Curated WPT DOM
  fixtures report 20 PASS / 3 deliberate FAIL / 0 UNSUPPORTED (the three FAIL
  rows are deliberate failure-reporting fixtures in `reported-failures.html`).
  Remaining gaps: without a handler, layout-backed reads keep host-bound
  samples or empty defaults; same-evaluation mutation-then-layout reads observe
  the pre-evaluation snapshot (no re-entrant host callback);
  `Element.animate`/`listStyleImage` animated computed styles keep the VM
  fallback; `document.fonts.check` is a family/generic availability check
  without glyph-coverage shaping; pseudo-element CSSOM covers only
  `::before`/`::after`; Workers are single-threaded cooperative in-process
  realms (no module worker scripts, `importScripts`, or `WorkerLocation`);
  WebSocket transport is host-driven with no bundled TCP client; externref
  tracing is not sweeping; full form submission encodings/
  `formStateRestoreCallback`/scoped registries and full custom-element reaction
  timing remain partial; XHTML is not streamed; stateful
  `DomHost`/`ConsoleHost`/`WebStorageHost` trait delivery (snapshot sync is
  used instead), a stateless function-pointer-only `fetch()` handler, some
  exotic byte-stream/tee/pipe edge cases, deterministic per-realm CSPRNG and
  storage-limited RSA key parameters, deterministic English/Western
  Intl/Temporal subset with simplified named-zone DST gap/overlap
  disambiguation and legacy bound-accessor leniency, explicit weak sweeps that
  clear targets/run cleanup callbacks but do not reclaim arena cells,
  metadata-only JIT/GC hooks, and ShadowRealm host `$262` source-phase hooks
  outside `importValue`. See `crates/ae-js-vm/PORT_STATUS.md` and
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate).
- **`ae-net` (366 tests):** clean-room standard TLS 1.3 RFC 8446 wire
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
  HTTPS CONNECT tunnels, Basic auth, bypass rules (including IPv4 and T135
  IPv6 CIDR and port wildcards), pool isolation, per-hop redirects, and
  DoH-over-proxy; SOCKS5 adds no-auth/userpass, CONNECT host/IP/HTTPS tunnels,
  `socks5://`/`socks5h://`, and DoH-over-SOCKS5; HTTPS proxy URLs run TLS to
  the proxy, CONNECT, and a nested TLS 1.3 handshake to the target. T135 adds
  dedicated proxy TLS trust configuration
  (`ProxySettings.tls_config`/`HttpClient.with_proxy_tls_config`, isolated from
  target trust with wrong-pin tests), IPv6 CIDR bypass, and DoT resolver proxy
  over HTTP/HTTPS/SOCKS5 CONNECT including connection reuse. External loopback
  interoperability was exercised against OpenSSL 3.6.3: Blood client ↔
  `openssl s_server` TLS 1.3 with ALPN `http/1.1`, pinned-certificate TLS GET,
  wrong-pin rejection, and TLS 1.2 fail-closed; `openssl s_client` ↔ Blood
  `ServerConnection` `Verification: OK`, TLS 1.3, AES-128-GCM,
  `rsa_pss_rsae_sha256`, ALPN `http/1.1`, and HTTP 200. An opt-in macOS
  `KeychainFfi` bridge (`keychain_bridge.c`) with `KeychainProvider` adapters
  was live-verified only on an isolated temporary keychain. Remaining gaps:
  crypto/TLS/QUIC are unaudited; external interop evidence is limited to
  loopback TLS 1.3/HTTP/1.1 against the local OpenSSL 3.6.3 CLI (no external
  QUIC/HTTP/3/DNS interop); default `client_config` is structural-only; no
  non-macOS keychain and the default login-keychain path is unverified;
  revocation remains snapshot-based with explicit fetch/refresh helpers (no
  in-handshake fetch or background scheduler; default fetch helpers still use
  structural TLS checks); HTTP/2 0-RTT is not attempted; QUIC remains a compact
  state machine without full RFC 9002 frame packing or an enforced pacing
  scheduler and 0-RTT uses conservative pre-peer-parameter defaults; automatic
  key rotation is count-based; HTTP/3 dynamic QPACK encoder acknowledgment
  heuristics remain compact and pushed `:path` extraction decodes static-QPACK
  PUSH_PROMISE blocks only; no PAC fetching or in-client PAC evaluation (only
  `from_pac_result` parsing), proxy auth is Basic only for HTTP/HTTPS proxies
  and SOCKS5 supports no-auth/userpass only, no Digest/NTLM/Negotiate proxy
  auth, no DoQ/plaintext resolver proxy, no MASQUE/CONNECT-UDP or
  HTTP/3-over-proxy, no proxy TLS resumption/0-RTT, and no DNS system-resolver
  integration, DNSSEC, TSIG, or EDNS COOKIE/ECS policy; HTTP/1.1 DoH and default
  DoT open a new connection per query; DoQ has no 0-RTT/resumption/retry
  tokens; retry is same-transport only with no cross-transport fallback; only
  loopback tests exist (no external endpoints). `ae-net` currently carries 12
  advice-only lint findings.
- **`ae-gpu` (38 tests: 37 macOS + 1 Linux-only):** safe HAL plus portable
  `Device`, which routes `BackendKind.Metal` through the native macOS arm64
  driver in `metal/native.blood` via `MetalFfi` and the 1,724-line
  `metal_bridge.c` C shim, and routes `BackendKind.Vulkan` through native
  `VulkanDevice` via `VulkanFfi` and `vulkan_bridge.c`. Live in-tree tests
  cover device lifecycle, compute/buffer roundtrip, triangle render/texture
  roundtrip, stage-in draw, typed error paths, and WGSL differential
  semantics. T118 wires portable `Device.new(BackendKind.Vulkan)` to the
  native `VulkanDevice` on every host with no silent software fallback: Linux
  creates the native device (missing `libvulkan.so.1` maps to typed
  `BackendUnavailable`), and non-Linux hosts including macOS return typed
  `BackendUnavailable`. `Metal` and `Device.new_preferred()` remain on the
  native Metal path unchanged. Native Vulkan provides `libvulkan.so.1`
  dlopen/dlsym, device/queue, SPIR-V shader module, compute pipeline/layout,
  host-visible buffer create/write/read, compute dispatch, explicit release,
  and the Rust typed milestone errors for graphics pipeline/texture/render-pass.
  T141 emits valid SPIR-V 1.5 interface variables (all statically-used globals
  including helper-call closure), rejects missing interface variables and
  misplaced merge instructions, fixes `FragCoord`, matrix decorations, and
  scalar `mix`, and contains the Vulkan loader probe. The Linux-only in-tree
  test `ae.gpu.live linux vulkan portable device computes via wgsl spirv`
  passes on x86_64 Ubuntu 24.04 lavapipe (returning `[7, 11, 17, 27]`), with
  `spirv-val --target-env vulkan1.2` clean for sample shaders; live lavapipe
  probes also passed on native aarch64 Docker (native compute returns 42). The
  bridge cross-compiles cleanly for Linux x86_64/aarch64 and macOS stubs
  link/test in tree. No physical GPU was exercised, non-coherent memory paths
  were not forced, many live Linux features remain unverified, and
  graphics/texture/render-pass entries remain typed milestone errors matching
  Rust. `allow_ffi: true` and both `needs { ae.gpu.MetalFfi }` and
  `VulkanFfi` are propagated through `ae-raster`, `ae-compositor`, `ae-webgpu`,
  `ae-paint`, and `ae-shell`, whose test/`main` roots provide both services.
  The pure-Blood `software.blood` core is retained only as a standalone helper
  module.
- **`ae-shell-headless` (189 tests plus 1 skipped manual helper; 162/162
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
  T137/T144 port seeded HTTPS subresources/prefetch/script/document fetches and
  wire the synchronous layout-query handler into runtime/headless with host
  layout snapshots (geometry/offsets/client/scroll/CSSOM styles/hit testing/
  closed-shadow retargeting/viewport/font checks/font-ready), add 6 runtime
  layout-host tests, and un-adapt static scripted hit-test/fieldset/CSSOM-view/
  closed-shadow/generated-text cases; T137 adds nested frame
  `contentWindow`/`contentDocument` mutation and parent frame `onload`
  bridging plus `@color-profile` ICC prefetch/parse/application; T143 adds
  seeded shell interactive HTTPS GET/POST and script loading and ae-embed
  script fetch bridge hooks. Remaining gaps: same-evaluation
  mutation-then-layout-read observes the pre-evaluation snapshot (no
  re-entrant host callback); nested-frame `contentWindow` exposes only
  `{document}` (no full child Window realm, navigator/location/events, or
  cross-origin isolation); XHTML is imported and walked rather than streamed;
  scripts using `Element.animate`/`listStyleImage` keep the VM animation
  fallback; FontCheck is a family/generic check without glyph-coverage
  shaping; pseudo-element CSSOM covers only `::before`/`::after`; the skipped
  golden-regenerate maintenance helper; and `ae-embed` remains
  transport-agnostic, listed in `crates/ae-shell-headless/PORT_STATUS.md`.
- **Clean-room encoding, URL, codecs, PDF, and text:** `ae-encoding` (67 tests)
  implements the full WHATWG decoder/encoder set including GBK, gb18030
  (two/four-byte and GB18030-2022 overrides), EUC-KR, and ISO-2022-JP with
  streaming state. `ae-url` (68 tests) carries Unicode 18.0 IDNA/NFC tables,
  the latest PSL (10,637 rules), and full embedded WPT corpora (2,675
  IdnaTestV2 rows, 976 urltestdata rows, percent-encoding rows, 93 toascii
  rows). `ae-codec` (66 tests) handles WebP VP8 loop filter, bilinear chroma
  upsampling, ALPH, ICC/Exif orientation, animated WebP/GIF APIs, APNG
  multi-frame animation (`png_decode_animation`, `acTL`/`fcTL`/`fdAT`, dispose/
  blend/delays/loops/orientation), full Exif/TIFF metadata extraction
  (JPEG/PNG `eXIf`/WebP EXIF; IFD0/Exif/GPS/Interop; all standard TIFF value
  types; caps/loop protection), JPEG lossless/12-bit, PNG
  16-bit/Adam7/eXIf/iCCP, and ICC. `ae-text` (199 tests)
  covers composite `glyf`/`gvar` outlines and metrics, CFF/CFF2 charstrings with
  fixed-point Type 2 arithmetic/`seac`/encodings, broad GSUB/GPOS lookup
  coverage (including FeatureVariations 1.1, ppem GPOS/GDEF caret devices,
  CaretValue format 2 `glyf` outline point indices, VariationIndex/device
  adjustments, lookup flags), bidi, UAX #14 line breaking,
  grapheme clusters, Thai/Lao/Khmer/Burmese dictionaries, and COLR v0 layers +
  CPAL v0/v1 palette APIs with malformed-table fail-closed behavior, with
  opt-in CoreText FFI. `ae-pdf` (22 tests, 0 lint findings) adds xref/object
  streams, hybrid `XRefStm`, incremental `/Prev`, indirect xref `/Length`, safe
  inline image (`BI`/`ID`/`EI`) skipping, Flate/LZW/ASCIIHex/ASCII85/RunLength
  filters with TIFF/PNG predictors, StandardEncoding/MacRomanEncoding tables
  with indirect `/Encoding` dictionaries, `ToUnicode`/`Differences` fonts,
  direct and named `/Properties` `/ActualText` replacement (page and Form),
  DCTDecode JPEG via `ae-codec` canonical RGBA8 with text extraction over DCT
  image XObjects, and Form XObjects (matrix accepted but not applied).
  Remaining limits: COLR v1 paint graphs/CPAL labels are not interpreted;
  IFD1/thumbnail Exif is not traversed and unknown TIFF types are skipped; WebP
  ANIM background fill is opt-in; default `decode_image` returns only the
  default/first frame while animation APIs expose all frames; JPEG rejects
  CMYK/YCCK, arithmetic-coded, and hierarchical frames; text has no AAT tables,
  curated SA dictionaries, CFF outlines have no CaretValue format 2 point
  numbering, and `shape_text*` defaults to `ppem = 0`; PDF inline-image pixels
  and JPX/CCITTFax/JBIG2/Crypt filters remain unsupported, DCT returns canonical
  straight RGBA8 rather than ColorSpace-specific samples, Type0 without
  `ToUnicode` lacks CID/CFF maps, simple fonts without `/Encoding` use WinAnsi
  fallback, and encryption/rendering are out of scope; regex tables remain
  Unicode 17.
- **Other port extensions and guards:** `ae-audio` (14 tests) adds an
  `AudioParam` automation timeline and automated graph mix (still scalar per
  source, no device output or `cancelAndHoldAtTime`); `ae-webnn` (7 tests) adds
  shaped/matrix tensors, `sub`/`mul`/`div`, `sigmoid`/`tanh`/`softmax`, and
  bounded `matmul` (no broadcasting/rank >2/quantization); `ae-webrtc`
  (10 tests) adds RFC 5389 STUN encode/decode with MAPPED/XOR-MAPPED and
  HMAC-SHA1 integrity plus RFC 8445 ICE candidate parse/format/host priority
  (still no sockets/DTLS/SRTP/SCTP/TURN/connectivity checks); `ae-workers`
  (8 tests) adds shared/service-worker client disconnect/remove/count/scope
  helpers (in-process queues only); `ae-xslt` bounds parser/evaluator recursion
  (`MAX_PARSE_DEPTH` 256, evaluator 1024) so deeply nested expressions return
  typed errors instead of overflowing the stack.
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
  `appkit_bridge.c` (macOS-only test gated in T142); `ae-sandbox` keeps macOS
  Seatbelt on `OsSandbox` and adds an opt-in Linux `LinuxSandboxFfi` bridge
  (`sandbox_bridge.c`) implementing seccomp-BPF deny-lists and Landlock
  rulesets (cross-compiled for Linux x86_64/aarch64; T138 live Linux probes on
  native aarch64 Docker confirmed seccomp `EPERM` and Landlock apply, while
  x86_64 seccomp was only exercised under Docker qemu emulation; existing
  `apply_current_process_sandbox` still enforces only `PR_SET_NO_NEW_PRIVS` on
  Linux, and namespace isolation remains a policy model); the C ABI's `out_len`
  is `*mut u64` (ABI-compatible on 64-bit hosts, differs from `size_t *` in
  generated header spelling); `ae-gpu` exposes Metal FFI behind `MetalFfi` and
  Vulkan FFI behind `VulkanFfi` (both propagated through portable `Device`
  consumers; live Linux lavapipe compute verified on x86_64/aarch64, no
  physical GPU, non-coherent paths untested); `ae-net` exposes opt-in macOS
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
  agent/Atomics fallbacks. T129 added stable `document.fonts` settlement,
  animation keyframe/easing and `listStyleImage` cascade sampling, host layout
  metric binding during settlement, hit-testing/dom-sync exports, and
  `std.sys.Threads` propagation through the public render entry points and
  `cli.headless.main` (which also needs `std.sys.Random`). T137/T143/T144 add
  seeded HTTPS subresources and shell interactive HTTPS GET/POST/script
  loading, nested frame `contentWindow`/`contentDocument` mutation and parent
  `onload` bridging, `@color-profile` ICC prefetch/parse/application, the
  synchronous layout-query handler wired to host layout snapshots (geometry/
  offsets/client/scroll/CSSOM styles/hit testing/closed-shadow retargeting/
  viewport/font checks/font-ready), and embed script fetch bridge hooks.
  `ae-runtime` (239 tests), `ae-embed` (21 tests; 26 picked including
  transitive tests), `ae-shell` (46 tests), `ae-shell-headless` (189 tests),
  `ae-testing` (285 tests), and `ae-devtools` (11 tests) implement the
  host-side DOM/storage/snapshot APIs; the arena VM still lacks same-evaluation
  mutation-then-layout reads, `Element.animate`/`listStyleImage` layout-handler
  sampling, full glyph-coverage font checks, pseudo-element CSSOM beyond
  `::before`/`::after`, full shell animation/timeline event dispatch, stateful
  host trait retention, full child Window realms/cross-origin isolation, and
  transport-agnostic embedding. Curated WPT DOM fixtures report 20 PASS / 3
  deliberate FAIL / 0 UNSUPPORTED (the three FAIL rows are deliberate
  failure-reporting fixtures). See each package's `PORT_STATUS.md`; where a
  package snapshot lags, this page's measured snapshot and passing tests are
  authoritative.
- **Fuzz package:** 101 tests across 26 seeded targets (7 original
  Rust-mirrored targets including `jit_diff`, plus 19 extended
  parser/codec/network targets including T140's Exif, COLR/CPAL, proxy, DNS,
  OCSP/CRL, and PDF filter-chain targets) and 75 deterministic non-seeded tests.
  `blood test fuzz --fuzz 8` runs the 26 seeded targets for 8 cases each and
  skips the 75 non-seeded tests.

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
   edits. The production workspace loader was fixed in T97 and `xtask status`
   resolves both Aux Engine and standalone Blood Engine roots, so `xtask status`
   runs cleanly from the workspace root. T146 completed the latest
   lint-cleanup pass (76 intentional findings, 0 errors); refresh lint counts
   after any further lint-cleanup pass.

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
