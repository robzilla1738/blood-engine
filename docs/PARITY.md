# Parity and Known Gaps

Blood Engine is a source-level port of Aux Engine. It preserves the Rust
reference's crate boundaries, public API naming, constants, error variants, and
ported unit/integration tests, but it is **not** binary-compatible with Rust
and it is **not** full browser conformance. This page gives the honest detail
behind the status labels in [STATUS.md](STATUS.md) and [CRATE_MAP.md](CRATE_MAP.md).

The Rust reference also documents engine-wide limits in
[`../../docs/STATUS.md`](../../docs/STATUS.md) (for example, no native Linux
ARM64 verification, pending conformance runs, and open roadmap nodes). Those
reference limits carry over unless noted here.

## ae-js-vm: the partial crate

`ae-js-vm` (`ae.js.vm`) is the only crate marked **Partial**. It replaces Rust's
NaN-boxed values and moving GC cells with a typed `JsValue` enum and `Vec`
arenas, and uses explicit `fails` values instead of panics. The full module map
is in [`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md).

### Implemented (arena interpreter and extensions)

- Arena values and symbols: real Symbol primitives, descriptions, `Symbol.for` /
  `Symbol.keyFor`, well-known symbols, symbol-keyed properties via internal
  encoded keys, `Object.getOwnPropertySymbols`, symbol-skipping `Object.keys`/
  JSON, boxed Symbol unwrapping.
- Objects, functions, scopes, closures, classes (fields, private names/methods,
  brand checks, `super()` and `super.prop`, computed static keys,
  `RunInitializers`), local `var` bindings, exception unwinding, BigInt equality.
- Builtins and collections: `Map`/`Set`/`WeakMap`/`WeakSet` with live iterators,
  `getOrInsert`/`getOrInsertComputed`, `forEach`; array iterators and
  `Array.from`; `ArrayBuffer`, `SharedArrayBuffer`, 11 typed arrays, `DataView`,
  basic `Atomics`, endianness, BigInt elements, resize/transfer,
  `Uint8Clamped` rounding, sort/map/filter/reduce/find/copy/iterators.
- Strings/RegExp: `TextEncoder`/`TextDecoder` over `ae-encoding` with BOM/fatal/
  streaming/`encodeInto`; RegExp `exec`/`test`/`match`/`matchAll`/`search`/
  `replace`/`split`, named groups, duplicate-name collapsing, `/d` indices,
  replacement patterns and callbacks, global/sticky `lastIndex`, escaped source,
  RegExp constructor from RegExp-like objects.
- Browser-adjacent helpers: `structuredClone` (including Date, RegExp, boxed
  primitives, Error, Map/Set, ArrayBuffer/typed arrays/DataView cloning and
  ArrayBuffer transfer), `URL`/`URLSearchParams` over `ae.url`,
  `Event`/`DOMException`, `AbortController`/`AbortSignal` (`abort`/`any`/
  `timeout`, listener options, `onabort`), in-memory `localStorage`/
  `sessionStorage` and `Storage`, console record capture (drainable via
  `Realm.take_console_records`), timers (`run_due_timers`,
  `next_timer_deadline`), `performance.now`/`timeOrigin`, `queueMicrotask`,
  `requestAnimationFrame`/`cancelAnimationFrame`, basic Promise
  constructor/resolve/reject/then/catch/finally/all/race/allSettled/any and
  microtask drain.
- Intl: `Intl.getCanonicalLocales`, `Intl.Locale` (BCP 47 options/keywords),
  `Intl.PluralRules` over generated CLDR 49 data (English cardinal/ordinal
  basics), `intl/digits`, `intl/tag`, `intl/cldr49` tables and lookups.
- Crypto: `crypto`/`crypto.subtle` brand checks, `digest` (SHA-1/256/384/512),
  HMAC `importKey`/`sign`/`verify`/`exportKey` over `ae-storage.crypto`.
- Pure DOM helper modules ported over the `DomHost` interface and tables:
  host data types, `resolve_module_specifier`, 200-method `DomHost` trait with
  default bodies, DOM event/options/target-key helpers, traversal filter,
  node namespace/equality helpers, parser dispatch, range/text helpers, CSS
  style declaration helpers, custom-element name grammar, `HTML_INTERFACES`
  table, `MutationObserverInit` conversion, window-event brand checks,
  property cache, JIT metadata types.

### Missing or simplified (documented gaps)

- **Generators and async functions:** `GeneratorStart`, `Yield`, `Yield*`,
  `Await`, async-frame continuations, and async-from-sync iteration are not
  implemented. `run_frame` reports an unsupported-opcode host failure. Promise
  machinery exists but async functions/generators do not use it; thenable
  adoption, species, and async continuation internals are simplified.
- **Proxy and Reflect:** `Proxy` constructor/traps and the `Reflect` namespace
  are absent; `structuredClone(new Proxy(...))` is rejected as a platform
  object.
- **Modules:** `Realm.eval_module`/`eval_modules` evaluate only the entry
  module source. No live bindings, linking/namespace objects, dynamic
  `import()`, real `import.meta` (placeholder), import attributes, top-level
  await, or `import defer`/source-phase modules.
- **WebAssembly JS API:** `WebAssembly.validate`/`Module`/`Instance`/`Memory`/
  `Table`/`Global`/`compile`/`instantiate` are not wired. `ae.wasm` is present
  as a dependency for follow-up work.
- **WebCrypto remainder:** AES-GCM/CBC/CTR/KW, HKDF/PBKDF2, ECDSA/RSA/Ed25519/
  X25519 keys and JWK wrapping, `getRandomValues`, and `randomUUID` are not
  wired into JS. The service-level primitives in `ae-storage.crypto` exist;
  only digest and HMAC are bridged here.
- **Storage host:** `install_web_storage` installs in-memory arena-backed
  `localStorage`/`sessionStorage`; the generic `WebStorageHost` callback table
  is not retained (no trait objects), so embedder persistence, quota,
  transactions, and storage events are not delivered. Host persistence has to
  be driven through the `ae-storage` package directly.
- **Console host:** records are captured on the realm; `ConsoleHost`
  trait-object delivery is impossible, and `console.dir`/`table`/`group`/preview
  cycle formatting is partial.
- **Intl/Temporal:** only canonical locales, `Locale`, and basic `PluralRules`
  are wired. `Collator`, `DateTimeFormat`, `DisplayNames`, `DurationFormat`,
  `ListFormat`, `NumberFormat`, `RelativeTimeFormat`, `Segmenter`, and all
  `Temporal.*` objects are absent; plural ordinal rules are basic English.
- **DOM/platform:** no native DOM wrappers (`Document`/`Node`/`Element`),
  event dispatch to JS, ranges, observers, custom-element upgrade, forms,
  canvas, CSSOM, selection, shadow DOM, navigation, fetch/streams/Blob, Web
  Animations, or full `window`/`document` globals. `Event`/`DOMException` exist
  for `AbortSignal` without a DOM host. `Realm` does not retain an installed
  `DomHost`, `FetchHost`, `ConsoleHost`, or `WebStorageHost`.
- **JIT/GC:** tiering hooks are metadata only; `Realm.collect_*` are no-ops;
  `heap_stats` reports the fixed 32 GiB reservation with zero collection
  counters; moving-GC/safepoint/deopt tests are not ported.
- **Smaller semantics:** `Symbol.prototype` symbol-method installation on
  `RegExp.prototype`, array species/length edge cases, async iterators,
  `WeakRef`/`FinalizationRegistry`, `ShadowRealm`, and some WebIDL/Intl locale
  data edge cases are simplified. Strings are UTF-8 `str`; lone UTF-16
  surrogates render as U+FFFD outside sentinel-storage tests.

### Downstream effects

The arena VM's missing host retention and DOM globals explain most adaptations
in `ae-runtime`, `ae-embed`, `ae-devtools`, `ae-shell`, `ae-shell-headless`, and
`ae-testing`:

- Scripts that touch `document.*`, CSSOM, Web Animations, canvas 2D,
  `getComputedStyle`, dynamic DOM insertion, or `window.onload` cannot observe
  or mutate the document. Host-side tests exercise DOM operations through
  `Embed.with_document_mut`, `Embed.document`, and `RuntimeDomHost` directly.
- `ae-devtools` guards bare unbound identifiers on `evaluate`/`run_script`
  (arena `get_prop_by_key` otherwise returns `undefined`); compound expressions
  reading missing globals still follow arena behavior.
- `ae-devtools.Session.fire_mouse_event` and `Embed.fire_mouse_event` return an
  explicit host error instead of silently dropping events.
- `ae-shell` treats the VM mouse-event gap as a non-canceled event so host-side
  focus/toggling/link/form handling still runs; JS listener cancellation is not
  observable and is documented in adapted tests.
- `ae-shell-headless` `serve` reads stdin to EOF before replying, uses
  `WindowProxy.eval` instead of the Rust CDP `Embed` session (the Blood
  `ae-embed` package itself is complete), and resolves unbound identifiers as
  `undefined`; its CLI rejection test uses a syntax error.
- `ae-testing` runners execute real scripts and publish honest
  `ERROR`/`UNSUPPORTED` rows for missing DOM/WebAssembly/async surfaces rather
  than fabricating passes. Its WPT DOM prelude evaluates a `var`→`let` copy as a
  workaround for the arena VM's function-local `var` behavior.

## JavaScript pipeline beyond the VM

- **`ae-js-syntax`, `ae-js-bytecode`, `ae-js-syntax`:** complete parsers and
  bytecode compiler; no known port-specific gap beyond the VM mismatch below.
- **`ae-jit`:** all planners and lowering ports are present (region, inline,
  loop OSR, safepoint, Tier 3, cache tests, deopt/integer/f64/multi-region/peak
  return tests). However, the Blood `ae-js-vm` exposes no region-entry, OSR,
  forced-deopt, or telemetry hooks:
  - `run`, `run_function`, `eval_in`, `eval_in_report`,
    `eval_tier1_programs_report`, and tier-2/tier-3 wrappers evaluate through
    `Realm.eval` (the exact Tier 0 oracle) and return empty runtime telemetry
    (`entries = 0`, `completed = 0`, empty bailouts/regions/property caches,
    `max_frames = 0`). Plans and typed refusals are still reported honestly.
  - Loop OSR compilers are public and tested by driving compiled leaves
    directly; the interpreter does not invoke them at runtime.
  - GC safepoints are real over `ae-gc`, with explicit `Root.release`.
  - Tests that would assert Rust-specific JS outcomes compare against actual
    Tier 0 `Realm.eval` behavior where the arena VM differs (for example logical
    right shift on negative values in tested paths, `var`/loop completion
    differences, array holes/mapped `arguments`, `$262` helpers).
  - `tier3::run` is exposed as `tier3_run` to avoid a flat-namespace collision;
    plan/telemetry types live in `jit_types.blood`; randomization uses explicit
    `needs { std.sys.Random }`.
- **`ae-codegen`:** IR, equality saturation, ISLE lowering, arm64 and x86-64
  encoders, register allocation, constant blinding, and Spectre masking are
  ported. `emulate` runs the safe byte interpreter. `PublishedLeaves` performs
  strict W^X batch validation (empty, misaligned, foreign ISA, inconsistent
  arity) and then executes each leaf through the safe emulator for its ISA; no
  native executable page is mapped or called. `wx_execute` returns
  `JitUnavailable` for foreign ISA or unsupported host.
- **`ae-wasm`:** numeric interpreter covers WebAssembly 3.0 types, validation,
  execution, integer/float operations, fixed-width SIMD, reference types,
  exceptions, stack switching, memory64, threads atomics, and Wasm GC
  struct/i31 storage. Limits:
  - Wasm GC opcodes are not executed; structs/i31 are allocated for host/tests
    and arrays are decoded but rejected.
  - JIT leaves and loop OSR reuse `ae-codegen` safe emulation. Native execution
    is recorded separately from emulation/interpretation.
  - `Instance` has no `std.sys.Random` service, so compiled leaves use a
    deterministic fallback blinding key instead of OS entropy.
  - Shared-memory wait/notify is decoded and modeled in the shared store; a
    single-agent view has no other agent to notify. `ae-testing`'s WAT runner
    reports `Unsupported` for cross-agent shared-memory thread spawning.
- **`ae-jit-masm`:** same scope as the Rust crate — an arm64 threaded-interpreter
  dispatch skeleton assembler. No x86-64 backend; bytes are never mapped or
  executed.

## Networking (`ae-net`)

The HTTP stack is largely clean-room Blood:

- **HTTP/1.1:** message model, incremental parser, chunked coding, header/body
  limits, partitioned pooling.
- **HTTP/2:** clean-room frame codec, HPACK integration, flow control, RFC 9218
  priority, RFC 8441 Extended CONNECT; synchronous embedder-driven state machine.
- **HTTP/3:** QUIC varints, HTTP/3 frame codec, QPACK static-table mode.
  Dynamic table capacity is negotiated as zero; peers that require a dynamic
  table are rejected (`DynamicTableForbidden`).
- **DNS:** clean-room wire codec (A/AAAA queries, compression-pointer loop and
  depth limits, TCP fallback) with a plaintext resolver only. `ResolverTransport`
  deliberately omits DoH/DoT/DoQ variants because their transports are not
  implemented.
- **Client helpers:** cache, cookies, HSTS, proxy, reputation, user agent,
  partitions, redirect modes, per-stage wall-clock `Timeouts`, H2 header
  filtering, loopback tests with scripted servers and WPT fetch rows.

Documented transport gaps:

- **TLS is a control plane, not an encrypted channel.** `tls.blood` preserves
  ALPN negotiation, server-name validation, certificate decision policy, root
  store, pinning verifier hook, and configuration errors, using an unencrypted
  in-band ALPN handshake over the transport descriptor. **Record encryption and
  X.509 chain validation are absent** until a Blood TLS package exists. Do not
  use it to protect real traffic.
- **QUIC is an in-memory driver model.** Endpoint driving, handshake events,
  stream I/O plumbing, and a loopback pair exist; there is no UDP socket and no
  TLS 1.3 record protection.
- **Live network tests are loopback/scripted.** `ScriptedServer` and
  `tls_loopback_tests.blood` use real loopback TCP sockets but no external
  processes, real DNS, or external servers. This is a port-testing scope limit,
  not a claim of live-internet conformance.
- `ae-net` declares `ae-specgen` as a dependency; its MIME-type tests use
  `ae.specgen.parse_json`.

## Graphics and shaders

- **`ae-gpu`:** the safe HAL is complete (types, validation, resources,
  pipelines, command encoding, error variants, tests). The native `Metal` and
  `Vulkan` driver paths are **not linked**. `metal/mod.blood`,
  `metal/ffi.blood`, and `vulkan/mod.blood` preserve ABI value shapes, validation,
  stage-in packing, resource state, and typed errors, but execution uses
  `software.blood` over `ae-shader` IR. `vulkan_api_load_probe` returns
  `BackendUnavailable` as the native loader is absent. The FFI boundary and the
  `allow_ffi` authority rationale are documented in `metal/ffi.blood`.
- **`ae-shader`:** WGSL/GLSL parsers, validator, MSL 3.x and SPIR-V 1.5 emitters
  are complete; no GPU execution.
- **`ae-raster`:** CPU and hybrid GPU pipelines match within test bounds. Flat
  rectangle edges snap to whole pixels; the shell-headless inline golden shows a
  one-row antialiasing difference on 0.8px auto text decorations relative to the
  Rust fractional-edge rasterizer. `ae-raster` does not parse font bytes; glyph
  outlines are supplied by `ae-text`.
- **`ae-compositor`:** tile grid, transforms, clock, frame schedule, and
  offscreen present through `ae-gpu`'s software HAL.
- **`ae-webgpu`:** validates compute WGSL and may dispatch a single increment
  shader via `ae-gpu`; it is not a W3C WebGPU implementation.

## Platform, FFI, and process isolation

- **`ae-appkit`:** live macOS window through a dedicated C/Objective-C shim
  (`appkit_bridge.c`, 486 lines) and the safe `AppKitFfi` service. Requires the
  main thread; CPU RGBA frames are uploaded as `CGImage` into a `CALayer`.
  `CAMetalLayer`/Metal textures, `IOSurface` zero-copy, and `CVDisplayLink`
  pacing are out of scope. Blood has no destructors: callers must use
  `Window.release`. The native window path is macOS-only; `ae-shell` adds
  `Dep { name: "ae-appkit", allow_ffi: true }`.
- **`ae-sandbox`:**
  - macOS applies a real strict Seatbelt profile via `sandbox_init`
    (`(version 1) (deny default) (allow sysctl-read)`), with `sandbox_free_error`
    for errors.
  - Linux enforces `prctl(PR_SET_NO_NEW_PRIVS)` only. seccomp-BPF and Landlock
    are **policy models, not kernel-enforced filters**.
  - Blood has no `pre_exec`: child-side inheritance of the IPC fd is reproduced
    by temporarily binding the child socket end to fd 3 in the parent around
    spawn and restoring any previous descriptor afterwards; this window is
    process-wide rather than isolated in the forked child.
  - FFI symbols are declared in `package.blood` (`sandbox_init`,
    `sandbox_free_error`, `prctl`, `strlen`, `memcpy`, `dup2`, `fcntl`,
    `close`).
- **`ae-kernel`:** complete broker logic; `KernelSandbox` service has a `Live`
  layer (delegates to `ae.sandbox`) and an `InProcess` layer used by
  `IsolatedSession.in_process_ipc` tests so the kernel package does not need FFI
  capability in-process.
- **`ae-renderer`:** applies `SandboxProfile.Renderer` and runs the handshake
  loop. `verify_sandbox_blocks_forbidden_read` checks `/etc/hosts` denial on
  macOS only; elsewhere it returns true because only `PR_SET_NO_NEW_PRIVS` is
  applied.
- **`ae-embed-ffi`:** exports `aux_engine_abi_version` and `aux_engine_eval`;
  every call validates pointers, UTF-8, and lengths and creates a fresh realm
  (no handle survives across calls). `out_len` uses `MutPtr<u64>` because Blood
  rejects `MutPtr<std.ffi.CSize>` in `@export`; on 64-bit hosts the binary ABI
  matches `size_t *`, while the generated header spells `uint64_t *`. The
  Python cdylib smoke test is represented by direct exported-symbol tests; the
  extracted ABI was additionally probed with the Rust smoke script in a
  standalone probe package (see `crates/ae-embed-ffi/PORT_STATUS.md`).
- **`bindings`:** models the C ABI contract and binding error/retry behavior
  through a `Native` service (`Native.CAbi` layer using `CSymbols`, plus
  deterministic test providers). It is not a compiled Swift/Kotlin/Python/TS
  binding package in Blood; `ae-embed-ffi` holds the actual exported C symbols.
- **`ae-ipc` / `ae-ipc-schema`:** complete framed Unix-socket channels and
  binary wire validation; file descriptors are linear and closed explicitly.
- **`ae-a11y`:** the macOS `NSAccessibility` adapter is a pure-Blood model
  (role/attribute/action data), with no AppKit link.

## Host runtime, shells, embedding, and testing

- **`ae-runtime`:** full host-side DOM host (`RuntimeDomHost` implements every
  `DomHost` method), event loop, `WindowProxy`, Web Storage runtime, script
  preparation, document views/hit testing, layout-tree projection, replaced
  content, stylesheets/imports, SVG text/effects. Adaptations:
  - `Document` is affine (`GcHeap` with function-pointer type ops); it lives in
    `RuntimeDomHost.shared.documents` and is reached through a copyable
    `DocumentRef` token plus callback/view accessors instead of
    `Rc<RefCell<Document>>`. Views use a concrete `RuntimeView` enum instead of
    `Box<dyn DocumentView>`.
  - `WindowProxy.fire_*` transition/load hooks maintain host state without
    invoking JS callbacks; the VM has no host retention or console hook.
  - Selector queries mentioning `:has-slotted` use a guarded projection
    (`StyleElement.new_guarded`) to work around a matcher edge; the underlying
    style-sheet matcher bug remains for cascade resolution.
  - Shared mutable state that is `Storable` uses `std.hot` cells.
- **`ae-embed`:** complete embedding API and live-document CDP DOM bridge.
  `Embed` owns `RuntimeDomHost`; CDP `DOM.*` commands are answered directly and
  other commands delegate to `ae.devtools.Session<NoDocument>`. `ViewDelegate`
  is a generic bound (no trait objects); `WebView.embed_mut` becomes
  `with_embed_mut(body)` because Blood has no mutable-reference return type.
  Scripts touching `document.*` are limited by the VM gap; `run_document_scripts`
  still scans the live tree, executes classic scripts, and reports the missing
  `document` realm error for the window load helper. `fire_mouse_event` reports
  an explicit error. `heap_stats` reports the arena fixed reservation/zero
  collection counters. Rust crate-root re-exports are absent; callers use
  `ae.agent.*` and `ae.gc.*`.
- **`ae-devtools`:** `Session<B>` carries `DocumentBridge` as a type parameter
  with `NoDocument` default; `attach_document` consumes and returns
  `Session<C>`. Complete CDP/BiDi command coverage in crate scope; WebDriver
  Classic, Perfetto, and the rest of CDP are absent as in the Rust crate.
  Host mouse dispatch reports explicit `SessionError.Realm(...)`;
  unbound-identifier guards are applied on eval (compound missing-global reads
  still follow arena behavior).
- **`ae-shell`:** interactive browser, chrome, replay, geometry, CLI, and native
  window pump are ported. Adaptations: no `Arc`/`Rc<RefCell<_>>`/trait objects
  (concrete `RecordingDelegate`, `std.hot` boxes, `Vec` frame map); native pump
  drives AppKit per-slice via the documented bridge selectors; the stretchy
  re-present fallback when a handler does not present after resize is omitted
  (handlers always present); JS listener `preventDefault` and observation are
  not observable through the arena VM; realm-isolation probes use
  `globalThis.*`; CLI tests call `shell_run` in-process; the two Rust
  `#[ignore]` WindowServer smoke tests are omitted.
- **`ae-shell-headless`:** complete CLI/render pipeline and deterministic PNG
  encoder with documented gaps:
  - `ae-embed` is used as marker-only here; CLI eval/serve use
    `WindowProxy.eval` over the arena VM instead of the Rust CDP session; serve
    reads stdin to EOF before replying.
  - No DOM platform JS; classic scripts run through `WindowProxy` with a
    preloaded source map and cannot mutate the document. `window.onload`/named
    element publication are not executed against a DOM bridge; XHTML is imported
    then walked rather than streamed.
  - Nested `iframe`/`object` loading, `sync_nested_frames`/`LoadedFrame` glue,
    and child-viewport rasterization are not ported (no mutable borrow seam for
    recursive rendering); the static nested-frame test is not ported.
  - Network prefetch is sequential; the host Fetch bridge in
    `NetLoader.fetch_for_script` is not wired; script header filtering is ported
    and tested.
  - `@color-profile` resolution is not invoked; sheets keep authored colors.
  - Flat rectangle edge snapping differs from the Rust fractional-edge
    rasterizer on `inline.png` (dimensions/semantic ink match; one-row
    antialiasing difference on 0.8px auto text decorations). Block and flex-grid
    goldens match byte-for-byte.
  - Unported integration tests: JS DOM/script-page cases (`canvas_fill` script
    cases, `control_render` editing, `css_animation_timeline`, `cssom_view`,
    `daily_driver`, `dynamic_scripts`, `focus_ring`, `font_ready`, `list_image`,
    `shadow_stylesheets`, `top_sites`), corpora-dependent tests
    (`filters_under_will_change_opacity`, `selection_highlight`, `svg_text` Ahem
    face, `system_fonts` host enumeration, `authored_font_face`), external
    network tests (`network_page`, `network_prefetch`), `image_formats` external
    fixtures, `marker_text`, the `replaced_elements` nested-frame case, and
    JS-driven `shadow_render` cases. Render/DOM unit tests needing scripts share
    these gaps. Details in
    [`../crates/ae-shell-headless/PORT_STATUS.md`](../crates/ae-shell-headless/PORT_STATUS.md).
- **`ae-testing`:** complete harness surface (ratchet, Test262, WPT DOM/WASM,
  HTML5lib, URL suite, wasm suite/WAT, perf, repeatability, oracle, IPC fuzz,
  startup, idlharness, CLI bins) with adaptations:
  - Trait objects become generic executor bounds; owned executors replace
    `Rc<RefCell<_>>`; maps/sets are explicitly sorted where Rust iteration order
    was observable.
  - Single-threaded deterministic runners replace OS thread scopes/pools; `jobs`
    selection/clamping semantics preserved; available parallelism defaults to 1.
  - `ipc_fuzz` classifies structured errors as `Rejected`; panic paths are
    retained as enum variants for API compatibility but never expected.
  - Committed fixture slices under `testdata/` replace untracked `.corpora`:
    `wpt-dom/`, `wpt-dom-external/`, `wpt-wasm/`, `wpt/css/selectors/`, and
    `idlharness/`. Other crates also vendor slices under `testdata/` (`ae-css`,
    `ae-encoding`, `ae-net`, `ae-shell-headless`, `ae-style`).
  - Arena VM gaps are reported as honest `ERROR`/`UNSUPPORTED` rows. WAT runner
    reports `Unsupported` for cross-agent shared-memory threads; `perf` uses an
    in-VM DOM model when no host DOM bridge exists; `startup.sample_spare_assign`
    drives `IsolatedSession` because the Blood `RendererPool` is linear and has
    no public shutdown.
  - The main-checkout `idlharness` additions are included with committed
    fixtures under `testdata/idlharness/`.

## Clean-room code, data, and codecs

| Crate | What is ported | Honest limits |
| --- | --- | --- |
| `ae-encoding` | WHATWG labels, BOM, 1024-byte HTML meta prescan, encoding-change algorithm, streaming decoders for UTF-8/UTF-16, all single-byte encodings, Shift_JIS, EUC-JP, Big5; `TextEncoder` | GBK, GB18030, EUC-KR, and ISO-2022-JP labels resolve but non-ASCII decoding emits U+FFFD (`decode_other_multibyte`); no full multi-byte tables |
| `ae-url` | WHATWG URL parser/setters, IPv4/IPv6, IDNA/UTS46, Punycode, PSL, origins, `URLSearchParams`; 976 urltestdata and 93 toascii rows embedded; Verus/Kani models mirrored as tests | Embedded IDNA/NFC tables are Unicode 16.0; PSL rules are embedded in `psl_data.blood`. Corpus validation passed 2,671/2,675 IdnaTestV2 rows; the 4 differences are Unicode 16 vs. 17 table deltas |
| `ae-regex` | ECMA-262 16th edition parser, prioritized NFA with memoization, explicit-stack backtracker, class sets, Unicode 17 tables (ICU4X 2.4 + Unicode 17 deltas), emoji sequences, `v`-mode sets | Unicode data version is 17.0.0; no known parse/regex gap beyond the reference's own scope |
| `ae-text` | Face parser: cmap (format 4/12/14), metrics (`hhea`/`OS/2`/`post`/`hmtx`), simple `glyf` outlines, `fvar`/`hvar`/`mvar` variation deltas, GSUB single/ligature and GPOS mark-to-base, UAX #9 bidi, UAX #14 line breaking, grapheme clusters, builtin fonts, font matching, filesystem font discovery | Composite glyph outlines and `gvar` outline interpolation are not applied; CFF is absent; many GSUB/GPOS lookup types are not implemented; vertical forms/emoji behavior follows ported subset; macOS font discovery scans font directories and derives family names from filenames (pure-FS, no CoreText unsafe) |
| `ae-codec` | Bounded zlib/gzip inflate; PNG non-interlaced 8-bit (plus 1/2/4-bit indexed); JPEG baseline/progressive 8-bit (ICC APP2, Exif orientation 1–8); GIF first frame; WebP lossless/lossy/extended/first animation frame; ICC parsing/matrix/curve application | PNG rejects interlaced, 16-bit, and unsupported depths/chunks; JPEG rejects CMYK/YCCK, 16-bit, and unsupported coding features; WebP lossy omits loop-filter application and uses nearest-neighbor chroma upsampling, and WebP does not apply color profiles or Exif orientation; animated GIF/WebP return only the first frame; ICC profile classes/tag encodings unsupported return typed errors |
| `ae-storage` | IndexedDB-shaped stores/indexes/ranges/cursors/transactions; OPFS file map; Web Storage; Cache API; durable partition images with fsync/rename/checksum; WebCrypto service primitives (SHA digests, HMAC, HKDF, PBKDF2, AES-GCM/CBC/CTR/KW, Ed25519, X25519, ECDSA P-256/P-384/P-521, RSA-OAEP/PSS/PKCS1-v1_5); WebAuthn software authenticator (P-256 ES256, no CTAP/CBOR attestation); FedCM mediation; gated devices | Service-level crypto is present, but the JS `crypto.subtle` binding uses only digest/HMAC; crypto primitives are unaudited (see [SECURITY.md](SECURITY.md)); WebAuthn is a test authenticator, not a platform dialog; FedCM requires embedder mediation; service-level algorithm normalization/JWK/Javascript exception mapping are outside `ae.storage.crypto` |
| `ae-storage-kv` | MVCC B+ tree, snapshots, copy-on-write transactions, conflict detection, forks | Rust `Arc` sharing replaced by owned tree copies with identical observable semantics; memory/perf characteristics may differ |
| `ae-pdf` | Classic-xref PDF reader, minimal page-tree content-stream text extraction, bounded `FlateDecode` | No rendering, forms, remote fetching, cross-reference streams; caps `MAX_PDF_BYTES` 8 MiB and decompressed streams 1 MiB |
| `ae-xml` / `ae-xslt` | Streaming namespace-aware XML 1.0/XHTML parser; XPath 1.0 and XSLT 1.0 over the strict tree (paths, predicates, functions, templates, modes, vars, AVTs, copy, sort, keys) | XSLT recursion backstop 16,384 and cycle detection; no XSLT 2.0/XPath 2.0 features (matches reference crate scope) |
| `ae-shader` | WGSL/GLSL ES 3.00 parsing, semantic/type validation, MSL 3.x and SPIR-V 1.5 emission | Compiler/validator only; code executes on `ae-gpu` software core, not native drivers |
| `ae-specgen` | JSON, WebIDL parser, SHA-256, embedded spec snapshots, deterministic HTML/CSS/WebIDL/AAM emitters and manifest | Emitted tables/manifest validated byte-identical to the Rust reference during the port; outputs are Rust-shaped source text because the crate's contract is spec-table generation |
| `ae-paint` / `ae-raster` / `ae-compositor` | Property trees, display list lowering, CPU rasterizer, hybrid GPU paths, tiling/schedule/present | GPU paths use software HAL; flat rectangle edge snapping; output matches CPU within test bounds, not byte-identical for every fractional-edge fixture |

## Other reference-scope limits

These are not Blood-port regressions; they are limits of the corresponding Rust
crate that the port preserves deliberately:

- **`ae-dom`:** not implemented and not stubbed — `document.all`, manual slot
  assignment, declarative shadow adoption, focus delegation, node iterators,
  `Attr` wrappers (`createAttribute(NS)` returns data not nodes), `AbortSignal`
  listeners, trusted-event legacy aliases, running a custom element constructor
  as JavaScript `this`; `EditContext`, `execCommand`, `designMode`, and the
  AppKit `NSTextInputClient` binding are absent.
- **`ae-extensions`:** does not claim uBlock Origin, 1Password, React DevTools,
  or Vimium load or pass; no declarative-rule count cap.
- **`ae-audio`:** CPU gain-and-sum graph, no automation curve and no device
  output.
- **`ae-webnn`:** CPU element-wise `add`/`relu` only, up to 4,096 elements and
  32 nodes; no CoreML/BNNS/Metal.
- **`ae-webrtc`:** in-process SDP/ICE/loopback data message only; no DTLS,
  SRTP, SCTP, STUN, TURN, or sockets.
- **`ae-workers`:** in-process queues/frame clock, not OS threads, JS realms, or
  a display; service worker claims only existing clients after activation.
- **`ae-devtools`:** CDP subset plus BiDi `script.evaluate`; no WebDriver
  Classic, Perfetto, or full CDP.
- **`ae-shell`:** Wayland adapter does not provide a native Linux window; only
  macOS arm64 has a native window path.
- **`ae-renderer` / `ae-sandbox`:** Linux kernel enforcement is
  `PR_SET_NO_NEW_PRIVS` only; Linux arm64 native verification is not claimed.
- **`xtask`:** the Blood package is a port of the Rust xtask CLI; its
  `verify`/`perf` commands shell out to Cargo/Node for the **Rust** workspace
  gates. It is not the Blood Engine verification runner; use `blood check`,
  `blood test`, and `blood lint` for Blood Engine.

## Recommended follow-up order

1. Continue `ae-js-vm` in focused increments: generators/async continuations →
   `Proxy`/`Reflect` → module linking/live bindings/dynamic import →
   WebAssembly JS API → full WebCrypto wiring → Intl/Temporal → DOM/window
   wrappers and event dispatch → fetch/streams/Blob → Web Animations → GC/JIT
   hooks. Re-run the full `blood check && blood test` after each increment
   because adapted tests assert current arena behavior.
2. Optional native FFI for `ae-gpu` Metal/Vulkan and `ae-net` TLS record
   protection under the workspace `allow_ffi` authority model, if those
   backends become required for Blood Engine use.
3. Per-package `blood lint` cleanup batches on non-test source first (see
   [TESTING.md](TESTING.md#lint-status)).
4. Re-validate clean-room parsers/codecs against the pinned Rust corpora where
   feasible (url/IdnaTestV2, WPT CSS syntax/selectors/cascade, html5lib, MIME
   types, encoding) and record results in package `PORT_STATUS.md` files.

## See also

- [STATUS.md](STATUS.md) — verification snapshot and coverage.
- [CRATE_MAP.md](CRATE_MAP.md) — crate-by-crate mapping and status.
- [ARCHITECTURE.md](ARCHITECTURE.md) — how the adaptations fit together.
- [SECURITY.md](SECURITY.md) — security implications of the gaps above.
- [`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md) and the
  other eight package `PORT_STATUS.md` files — primary package-level records.
