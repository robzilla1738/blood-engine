# Architecture

Blood Engine 0.1.0 (`blood-engine/`) is a source-level Blood 0.0.26 port of Aux
Engine. It keeps the reference engine's crate boundaries and pipeline, but
replaces Rust-only mechanisms (`unsafe`, trait objects, `Rc<RefCell<_>>`,
`Drop`, threads, external codec and crypto crates) with Blood equivalents. This
document describes the pipeline, the package layers, and the main adaptations.
For crate-by-crate coverage see [CRATE_MAP.md](CRATE_MAP.md); for known gaps see
[PARITY.md](PARITY.md).

## Engine pipeline

The browser pipeline follows the Rust reference:

```text
navigation / URL
  ae-url ──► ae-net (HTTP/1.1, HTTP/2, HTTP/3 over protected QUIC with static/dynamic
               QPACK; TLS 1.3 wire handshake/records, protected QUIC, X.509;
               cache, cookies, partitions)
               │
               ▼
  ae-encoding / ae-codec ──► ae-html / ae-xml ──► ae-dom (+ ae-gc, ae-webidl)
                                                      │
                    ┌─────────────────────────────────┼────────────────────────┐
                    ▼                                 ▼                        ▼
  ae-css ──► ae-style ──► ae-render-tree ──► ae-layout ──► ae-paint ──► ae-raster
                    │                                                      │
                    └──► ae-runtime (event loop, WindowProxy, host DOM)    ▼
                                                              ae-compositor / ae-gpu (HAL + native Metal)
                                                              ae-shell-headless (render/PNG)
                                                              ae-shell + ae-appkit (native window)

JavaScript
  source ──► ae-js-syntax ──► ae-js-bytecode ──► ae-js-vm (arena Tier 0 interpreter)
                                                      ▲
                    ae-jit (region/inline/tier3/loop planners) ──► ae-codegen (ISLE, arm64/x86-64)
                    ae-jit-masm (arm64 threaded-interpreter skeleton)
                    ae-wasm (WebAssembly interpreter, SIMD/GC storage, JIT leaves over ae-codegen)

Host / system
  ae-kernel + ae-ipc + ae-ipc-schema + ae-sandbox + ae-renderer
  ae-storage + ae-storage-kv (IDB/OPFS/Web Storage/Cache, durable partitions, WebCrypto)
  ae-embed + ae-embed-ffi + ae-devtools + ae-agent + ae-extensions
  ae-a11y, ae-workers, ae-audio, ae-webnn, ae-webrtc, ae-pdf
  ae-specgen, ae-shader, ae-testing, ae-base, fuzz
```

`ae-webgpu` validates compute WGSL through `ae-shader` and submits one optional
compute dispatch through the `ae-gpu` portable `Device` (native Metal on macOS
when `MetalFfi` is available, `ValidatedOnly` otherwise). `ae-specgen` and
`ae-webidl` generate and validate spec-derived tables and IDL descriptors at the
library level. The `fuzz` package mirrors the Rust fuzz harnesses
(`css_parse`, `html_parse`, `ipc_schema_decode`, `js_parse`, `url_parse`,
`wasm_decode`, `jit_diff`) for local totality/invariant/differential checks.

## Package dependency layers

All dependency edges live in each package's `package.blood`; the graph is a
direct translation of `crates/<crate>/Cargo.toml` with deliberate Blood-specific
edges noted in the package files. The main layers are:

| Layer | Packages | Notes |
| --- | --- | --- |
| Foundation | `ae-base`, `ae-ipc-schema`, `ae-ipc` | Generational slots, interned atoms, site/partition IDs, framed IPC wire protocol and Unix-socket channels |
| Data and parsing | `ae-encoding`, `ae-url`, `ae-regex`, `ae-text`, `ae-codec`, `ae-pdf`, `ae-xml`, `ae-xslt`, `ae-css`, `ae-html`, `ae-specgen`, `ae-webidl` | Clean-room decoders and parsers; generated Unicode/spec tables and embedded corpora |
| JS and execution | `ae-gc`, `ae-js-syntax`, `ae-js-bytecode`, `ae-js-vm`, `ae-jit-masm`, `ae-codegen`, `ae-jit`, `ae-wasm`, `ae-shader` | Arena JavaScript VM, bytecode, plans/compilers, safe code generation and emulation, Wasm interpreter, shader compilers |
| Graphics and rendering | `ae-gpu`, `ae-raster`, `ae-paint`, `ae-compositor`, `ae-webgpu`, `ae-style`, `ae-render-tree`, `ae-layout`, `ae-a11y` | Safe GPU HAL with pure-Blood software core for Vulkan portability and native Metal driver routing on macOS arm64; CPU rasterizer; style/layout/paint; accessibility tree |
| Runtime and platform | `ae-dom`, `ae-storage-kv`, `ae-storage`, `ae-net`, `ae-sandbox`, `ae-kernel`, `ae-renderer`, `ae-runtime`, `ae-extensions`, `ae-workers`, `ae-audio`, `ae-webnn`, `ae-webrtc` | DOM host, event loop, storage, TLS 1.3/X.509/protected QUIC/HTTP/3 networking, sandbox/IPC, child renderer, extension/worker/media models |
| Shell and embedding | `ae-appkit`, `ae-shell-headless`, `ae-shell`, `ae-embed`, `ae-embed-ffi`, `ae-devtools`, `ae-agent` | Headless renderer CLI, interactive shell, native macOS window bridge, embedding API/C ABI, CDP/BiDi devtools, agent primitives |
| Verification | `ae-testing`, `xtask`, `bindings`, `devtools-ui`, `fuzz` | Conformance runners and fixtures, workspace tooling, binding contract model, accessibility panel renderer, fuzz harnesses |

Some Blood dependency edges differ in shape from the Rust build because Blood
has no conditional features or trait-object sinks. For example, `ae-gpu`
depends on `ae-shader` (shader IR for both software execution and native MSL
lowering), `ae-raster` and `ae-compositor` depend on `ae-gpu`, and `ae-shell`
enables `ae-appkit` with `allow_ffi: true`. Because portable `Device` now routes
its Metal backend through `ae.gpu.MetalFfi`, `ae-raster`, `ae-compositor`,
`ae-webgpu`, and `ae-paint` declare `Dep { name: "ae-gpu", allow_ffi: true }`;
`ae-shell` grants `allow_ffi: true` on `ae-gpu`, `ae-raster`, `ae-compositor`,
and `ae-paint`, and its `main`/tests provide `ae.gpu.MetalFfi` alongside
`AppKitFfi`/`KernelSandbox`. `ae-net` declares `ae-specgen` as a dependency
(its MIME-type tests use `ae.specgen.parse_json`). Always treat `package.blood`
as authoritative.

## Blood adaptations

### Arena JavaScript VM (`ae-js-vm`)

The Rust VM uses NaN-boxed values, GC cells, trait-object host sinks, and a
four-tier JIT pipeline. The Blood port (`ae.js.vm`, 166 tests) uses a safe arena
and has grown well beyond the initial core:

- Values are a typed `JsValue` enum; objects, strings, environments, and
  functions live in `Vec` arenas addressed by IDs. No `unsafe`, no NaN boxing,
  and no moving collector. Arena IDs replace `Gc<T>` handles; `Realm.collect_*`
  do not reclaim arena cells, and collection counters are zero. `collect_minor`/
  `collect_major` do run an explicit mark/sweep pass that clears unreachable
  `WeakRef` targets and invokes `FinalizationRegistry` cleanup callbacks.
- Implemented language/runtime surfaces include real Symbols and symbol-keyed
  properties, `Map`/`Set`/`WeakMap`/`WeakSet` and live iterators, typed arrays/
  `ArrayBuffer`/`SharedArrayBuffer`/`DataView`/`Atomics`, classes/private fields/
  `super`, generators and async functions/async generators (async-generator
  `yield*` awaits delegated results; `IterClose`/finally unwinding), Promise
  `@@species` and subclass construction, `Proxy`/`Reflect` with common trap
  invariants, module graph linking with live bindings, TLA, dynamic `import()`,
  import attributes, JSON/text/bytes modules, module data maps,
  `import.meta.resolve`, deferred namespaces, `<module source>` source-phase
  imports, the WebAssembly JS API, broad `crypto.subtle` (including
  AES-GCM/CBC/CTR/RSA-OAEP wrapping and JWK metadata validation), Intl
  constructors and Temporal basics with bound accessor getters,
  `Array[Symbol.species]` and array copy-with methods, `WeakRef`/
  `FinalizationRegistry`, `Blob`/`File`, pure-arena streams,
  `Headers`/`Request`/`Response`/`fetch` objects, Web Animations basics,
  `EventTarget`, `window`/`self`/`frames` aliases, `ShadowRealm`, and many pure
  DOM helper modules.
- Remaining gaps are honest: native DOM/window/document wrappers (DOM events,
  ranges, observers, custom-element upgrade, forms, canvas, CSSOM, selection,
  shadow DOM, navigation) and CSS animation sampling/interpolation are absent;
  async-iterator `return()` promise disposal on abrupt completion is not
  awaited; exotic proxy-of-proxy revocation/descriptor edges are simplified;
  `eval('import.meta')` is a parser SyntaxError; WebAssembly rejects imported
  JS functions, replays instances per call without persistent internal state,
  and does not bridge non-null `externref` or tags; default crypto CSPRNG is
  deterministic per realm and public/private JWK export metadata is omitted;
  Intl/Temporal is a deterministic English/Western subset with legacy
  bound-accessor prototype leniency; host storage/console callbacks are not
  retained and `fetch` uses a function-pointer handler because trait objects
  cannot be stored; stream byte/BYOB and backpressure semantics are simplified;
  WeakRef sweeps do not reclaim arena cells or run automatically; JIT/GC tiering
  hooks are metadata-only; ShadowRealm shares caller intrinsics.
- Blood cannot store capturing trait objects. Host installers accept generic
  `H: Host` bounds and record capability installation or use in-memory arena
  state. `Realm` does not retain a `DomHost`, `FetchHost`, `ConsoleHost`, or
  `WebStorageHost`; console records and in-memory storage live on the realm and
  `Realm.set_fetch_handler(fn(...))` supplies the fetch adapter.
- Thrown values cross frames as `Fail.Throw(JsValue)` and host failures as
  `Fail.Host(str)`. Strings are UTF-8 `str`; lone UTF-16 surrogates render as
  U+FFFD except in tests that use sentinel scalar storage. Symbol-keyed
  properties use a NUL-prefixed internal key in the string-keyed property map.
- Tiering metadata (`JitState`, plan/report types, property cache) is ported,
  but the VM exposes no region-entry, OSR, deopt, or telemetry hooks. See
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate) and
  [`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md) for
  the complete gap list; that file's verification line still records the
  earlier 152-test checkpoint while the current tree runs 166.

### Safe code generation and execution (`ae-codegen`, `ae-jit`, `ae-wasm`)

- `ae-codegen` implements the IR, equality-saturation optimizer, ISLE lowering,
  arm64 and x86-64 encoders, register allocation, constant blinding, Spectre
  masking, and safe byte-stream emulators for both ISAs. `PublishedLeaves`
  validates strict W^X publication preconditions (empty/misaligned/foreign-ISA
  and arity checks) and runs each leaf through the safe emulator for its ISA;
  it never maps or jumps to executable pages. This preserves observable
  semantics without `unsafe` or raw executable pointers.
- `ae-jit` ports the region, inline, loop-OSR, safepoint, and Tier 3 planners
  and compiled leaf execution. Evaluation entry points (`run`, `eval_in`, tier
  wrappers) evaluate through the exact Tier 0 interpreter and return empty
  runtime telemetry. GC safepoints and frame roots are real over `ae-gc`
  (explicit `Root.release`). The arena VM does not invoke planners or loop
  compilers at runtime.
- `ae-wasm` ports the numeric WebAssembly interpreter, validation, SIMD,
  reference types, exceptions, stack switching, memory64, threads atomics, and
  Wasm GC struct/i31 storage. GC opcodes are not executed; arrays are decoded
  and rejected. JIT leaves reuse `ae-codegen`'s safe emulation path. Because
  the Blood `Instance` API has no `std.sys.Random` service, compiled leaves use
  a deterministic fallback blinding key.
- `ae-jit-masm` keeps the Rust crate's scope: an arm64 threaded-interpreter
  dispatch skeleton assembler that never maps or executes bytes; there is no
  x86-64 backend.

### GPU HAL and native Metal (`ae-gpu`, `ae-raster`, `ae-paint`, `ae-compositor`, `ae-webgpu`)

- `ae-gpu` preserves the safe HAL: backend kinds, formats, extents, usage
  bitsets, validation, buffers, textures, pipelines, command encoding, errors,
  and limits. The portable `Device` validates every request and, on macOS
  arm64, routes `BackendKind.Metal` to the real native Metal driver in
  `metal/native.blood` (`MetalDevice`) through the safe `MetalFfi` extern
  service and `metal_bridge.c`. `Device.new`, `new_preferred`, shader
  compilation, pipeline/resource creation, transfers, compute dispatch,
  render-pass execution, and release carry `needs { MetalFfi }`; off macOS
  `BackendKind.Metal` returns `BackendUnavailable` with no silent software
  fallback.
- The pure-Blood `software.blood` core over the clean-room `ae-shader` IR
  remains for the Vulkan portability path (SPIR-V validation, host-visible
  buffer state, compute dispatch over `software.blood`, and typed milestone
  errors for incomplete Vulkan graphics/texture operations) and pure helper
  tests. It has no FFI. `Device(BackendKind.Vulkan)` on Linux uses that
  software path; native Vulkan (`libvulkan.so.1` dlopen/dlsym) is not
  implemented, and `ae-shader` supplies WGSL/GLSL parsing, validation, and
  MSL 3.x / SPIR-V 1.5 emission.
- Native macOS arm64 Metal is also exposed directly: `metal_bridge.c`
  (1,724 lines of C calling the Objective-C runtime without Objective-C
  source; compiles to stubs off Apple platforms) is wrapped by the safe
  `MetalFfi` extern service (`metal/ffi.blood`) and `metal/native.blood`
  (`MetalDevice`, `MetalShaderLibrary`, `MetalComputePipeline`,
  `MetalRenderPipeline`, `MetalBuffer`, `MetalTexture`, dispatch/render
  descriptors). Every native entry point carries `needs { MetalFfi }` and
  preserves HAL validation/error variants. Off macOS `MetalDevice.new` returns
  `BackendUnavailable`.
- Blood 0.0.26 computes `.Ffi` capability from workspace-root reachability
  along `allow_ffi: true` edges. The workspace grants `allow_ffi: true` on its
  `ae-gpu` dependency in `ae-raster`, `ae-compositor`, `ae-webgpu`, and
  `ae-paint`; `ae-shell` grants `allow_ffi: true` on `ae-gpu`, `ae-raster`,
  `ae-compositor`, and `ae-paint`, and its `main`/test roots provide
  `ae.gpu.MetalFfi` alongside `AppKitFfi`/`KernelSandbox`. Package tests also
  provide `MetalFfi` after the manifest grants. The live native path (device
  lifecycle, compute/buffer roundtrip, triangle render/texture roundtrip,
  stage-in draw, typed error paths, WGSL differential corpus) is verified in
  tree on this macOS arm64 host.
- `ae-raster` has the CPU scanline/sample rasterizer and a hybrid GPU pipeline
  (`HybridRasterizer`) that builds WGSL shaders and submits through the
  preferred `ae-gpu` backend (native Metal on macOS with `MetalFfi`; Vulkan
  execution is Linux-only and untested here), matching the CPU reference
  within test bounds. Flat rectangle edges snap to whole pixels;
  `ae-shell-headless/PORT_STATUS.md` records the one-row antialiasing
  difference on `inline.png` instead of overclaiming byte equality for that
  case.
- `ae-compositor` implements tiling, transforms, animation clock, frame
  schedule, and `present_one_frame` over the `ae-gpu` Metal render path (needs
  `MetalFfi`; returns typed errors when Metal is unavailable). `ae-webgpu`
  validates compute WGSL and dispatches one increment shader through the
  portable `ae-gpu` `Device(BackendKind.Metal)` when available, returning
  `ValidatedOnly` otherwise; it is not a W3C WebGPU implementation.

### FFI bridges and platform bindings

Blood has no `unsafe` keyword. Safe FFI is declared through package `ffi: Ffi`
blocks, `extern service` declarations, and `allow_ffi: true` dependency edges.

| Package | FFI mechanism | Scope and limits |
| --- | --- | --- |
| `ae-appkit` | `appkit_bridge.c` (486-line C shim) reached through the safe `AppKitFfi` service; links `objc`, `AppKit`, `Foundation`, `CoreGraphics`, `CoreFoundation` on macOS | Live macOS window display/events (CPU RGBA frames uploaded as `CGImage`), main-thread checks, explicit `Window.release`. `CAMetalLayer`, `IOSurface`, and `CVDisplayLink` pacing are out of scope. |
| `ae-sandbox` | `OsSandbox` extern service: `sandbox_init`/`sandbox_free_error` (macOS), `prctl` (Linux), `strlen`, `memcpy`, `dup2`, `fcntl`, `close` | macOS applies a strict Seatbelt profile (`(deny default) (allow sysctl-read)`). Linux applies `PR_SET_NO_NEW_PRIVS` only; seccomp-BPF/Landlock are policy models, not enforced. Child fd inheritance binds fd 3 around spawn (no `pre_exec` hook). |
| `ae-embed-ffi` | Package exports `aux_engine_abi_version` and `aux_engine_eval`; tests add `malloc`/`free` | Validates null pointers, UTF-8, and lengths; reports truncation; each eval creates a fresh realm. `out_len` is `*mut u64` (ABI-compatible with `size_t *` on 64-bit targets; header spells `uint64_t *`). |
| `ae-gpu` | `metal_bridge.c` (1,724-line C shim) behind the safe `MetalFfi` service; `ffi.symbols` lists bridge symbols; links `objc`, `Metal`, `Foundation` on macOS; off-Apple builds stubs | Native macOS arm64 Metal device/queue, MSL library compilation, compute/render pipelines with stage-in reflection, shared buffers/textures, CPU transfer, compute dispatch, one-draw render pass, explicit release. Portable `Device`'s Metal backend routes here; requires `Dep { allow_ffi: true }` + `provide { MetalFfi }` at roots (granted by `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, `ae-shell`). Pure-Blood software core remains the Vulkan portability/helper path; native Vulkan absent. |
| `ae-kernel` | `KernelSandbox` service with `KernelSandbox.Live` and `KernelSandbox.InProcess` layers | Isolates the FFI-bearing child launcher from the kernel package. `ae-kernel` and `ae-renderer` declare `ae-sandbox` with `allow_ffi: true`; `ae-shell` enables `ae-appkit` with `allow_ffi: true` and grants `allow_ffi: true` to `ae-gpu`/`ae-raster`/`ae-compositor`/`ae-paint`. |
| `bindings` | `Native` service with `Native.CAbi` layer and deterministic test providers | Models the C ABI contract (status codes, truncation retry, UTF-8 validation, error formatting) from the repository-root bindings. |

`ae-a11y`'s `NSAccessibility` adapter is a pure-Blood, owned data model
(`MacNode`, `MacRole`, attributes, actions) and links no AppKit; a native bridge
would project it into `AXUIElement` values.

### Clean-room data and codecs

External Rust crates are replaced by generated tables and pure-Blood
implementations:

| Area | Replacement | Known limits |
| --- | --- | --- |
| Encoding (`ae-encoding`) | Full WHATWG label resolution, BOM sniffing, HTML meta prescan, encoding-change algorithm, streaming encoders/decoders; UTF-8/UTF-16, all single-byte encodings, Shift_JIS, EUC-JP, Big5, GBK, gb18030 (two/four-byte ranges, GB18030-2022 overrides), EUC-KR, and ISO-2022-JP; tables and vectors from `encoding_rs` 0.8.44 | No known WHATWG encoding decoder gap; clean-room implementation is not externally audited |
| URL (`ae-url`) | WHATWG parser/setters, host/IP/IPv6, IDNA/UTS46, Punycode, PSL, origins, `URLSearchParams`; Unicode 18.0 IDNA/NFC tables and latest PSL (10,637 rules); embedded full WPT corpora (2,675 IdnaTestV2 rows, 976 urltestdata rows, percent-encoding rows, 93 toascii rows) | Corpus slices are embedded snapshots; URL test suite is not a live WPT corpus run |
| Regex (`ae-regex`) | ECMA-262 parser, prioritized NFA, backtracker, class sets, Unicode 17 property tables | Unicode 17 deltas over ICU4X 2.4 data |
| Text (`ae-text`) | Face parser (cmap 4/12/14, metrics, simple and composite `glyf`, `gvar` outline interpolation and phantom metrics, `fvar`/`hvar`/`mvar` deltas, CFF/CFF2 charstrings with INDEX/DICT/FDSelect/subroutines/CFF2 blends), bidi UAX #9, line breaking UAX #14 (Unicode 16 default LB rules with CSS `line-break`/`word-break`), grapheme clusters, GSUB types 1–6/8 + extension 7, GPOS types 1–8 + extension 9 (reverse chaining, cursive, mark-to-ligature/mark, contextual/chaining, feature variations, VariationIndex/device adjustments, lookup flags), builtin fonts, filesystem font discovery | No AAT/color-font tables (COLR/CPAL/SVG, `morx`/`kerx`); complex-script shaping is bounded by the ported GSUB/GPOS/bidi paths; macOS font discovery scans system directories by filename rather than CoreText |
| Codecs (`ae-codec`) | Bounded inflate; non-interlaced PNG (8-bit plus 1/2/4-bit indexed); baseline/progressive 8/12-bit JPEG plus lossless Huffman (predictors 1–7, point transforms), Exif orientation and ICC APP2; GIF first frame; WebP VP8 lossy with loop filter and bilinear chroma upsampling, VP8L lossless, extended/ALPH filtering, first animation frame; ICC validation | PNG rejects interlaced/unsupported bit depths; JPEG rejects CMYK/YCCK, arithmetic-coded, and hierarchical frames; WebP extended color profiles/Exif orientation are not applied; GIF/WebP animation decodes only the first frame; ICC only supports matrix RGB display profiles |
| Storage crypto (`ae-storage`) | Pure-Blood SHA/HMAC/HKDF/PBKDF2, AES-GCM/CBC/CTR/KW, Ed25519, X25519, ECDSA P-256/P-384/P-521, RSA-OAEP/PSS/PKCS1; WebAuthn software authenticator; FedCM mediation | Crypto primitives are unaudited; JS `crypto.subtle` in `ae-js-vm` bridges the broad surface (including AES-GCM/CBC/CTR/RSA-OAEP and AES-KW wrapping) but defaults to a deterministic per-realm CSPRNG and omits public/private JWK export metadata; service-level algorithm normalization/JWK/JS exception mapping stays outside `ae.storage.crypto` |
| PDF (`ae-pdf`) | Classic-xref reader, content-stream text extraction, bounded Flate | No rendering, forms, remote files, or xref streams |
| Shaders (`ae-shader`) | WGSL/GLSL parser, validator, MSL 3.x and SPIR-V 1.5 emitters | Compilation/validation only; execution runs through the `ae-gpu` portable Device (native Metal on macOS when `MetalFfi` is provided; pure-Blood software core for the Vulkan portability path and helper tests) |

### Ownership, resources, and services

- **No destructors (`Drop`).** Linear resources are released explicitly:
  `std.os.Fd` values are closed (`defer close(move fd)` where appropriate),
  `ae-gc` roots use `Root.release`/`GcHeap.close`, AppKit windows use
  `Window.release`, native GPU objects have explicit release calls, and
  `PublishedLeaves` owns its batch. Tests and callers must not assume Rust drop
  semantics.
- **No `Rc<RefCell<_>>`/`Arc` sharing in application code.** Blood has no stored
  mutable references. Shared mutable state uses `std.hot` generation-tagged
  boxes (for example storage partitions, style invalidation flags) or copyable
  index tokens and callback accessors (`ae-runtime`'s `DocumentRef` and
  `RuntimeDomHost.with_primary_document`). `ae-testing` uses owned executors and
  deterministic single-threaded runners.
- **Host services.** Side effects are explicit `needs { ... }` service rows:
  `std.sys.Fs`, `Net`, `Clock`, `Dns`, `Random`, `Env`, `Process`, `Unix`,
  `Stdio`, `Host`, plus the package-defined services (`OsSandbox`, `AppKitFfi`,
  `KernelSandbox`, `MetalFfi`, `Native`). Tests provide service implementations
  (for example `std.sys.Host` or `std.sys.MemFs`).
- **Errors, not panics.** Fallible operations return `Result` and use `fails`
  for failure sets. The codebase contains no `todo!`, `unimplemented!`, or
  `dbg!`; the only occurrences are strings in `xtask/ledger_tests.blood` that
  test the anti-slop scanner.
- **Configuration and version.** `workspace.blood` pins toolchain `0.0.26` and
  members `crates/*`, `devtools-ui`, `xtask`, `bindings`, and `fuzz`. Blood
  Engine 0.1.0 is the standalone workspace identity; every Blood package is
  version `0.1.0`. The Rust reference workspace at the repository root is
  separate and untouched; its [`README.md`](../../README.md) links to this
  Blood Engine edition.

### Host integration boundary

The arena VM has broad ECMAScript support but still does not retain installed
host traits or install native DOM/CSSOM platform globals. It does provide
pure-arena streams, `Headers`/`Request`/`Response`/`fetch` objects,
`EventTarget`, Web Animations basics, and `window`/`self`/`frames` aliases; see
[PARITY.md](PARITY.md#ae-js-vm-the-partial-crate). The runtime layer implements
the complete host APIs:

- `ae-runtime` owns the live `ae.dom.Document` through `RuntimeDomHost` and
  drives style, layout, storage, timers, animation frames, and script
  preparation from `WindowProxy`. `DomHost` is implemented in full, but
  `Realm.eval` scripts cannot see native DOM wrappers (`document`, `Element`,
  DOM events, `MutationObserver`, CSSOM objects, selection, shadow DOM, forms,
  canvas) or CSS animation sampling/interpolation until `ae-js-vm` retains
  platform bindings.
- `ae-embed` owns `RuntimeDomHost` directly and answers CDP `DOM.*` commands
  from the live tree; `ae-devtools` carries the optional `DocumentBridge` as a
  type parameter (`Session<NoDocument>` or `Session<C>`).
- `ae-shell-headless` renders static and host-driven pages (131 tests,
  including 52 static integration and 3 shadow-render tests); `ae-shell` runs
  interactive flows with host-side focus/toggling/navigation and the AppKit
  window pump. Scripts that require DOM globals are adapted or documented as
  unported in the relevant `PORT_STATUS.md` and
  [`../crates/ae-shell-headless/PORT_STATUS.md`](../crates/ae-shell-headless/PORT_STATUS.md).
- `ae-testing` runners execute real scripts against the arena VM and report
  honest `ERROR`/`UNSUPPORTED` rows instead of fabricating passes.
- The `fuzz` package exercises parser/decoder totality and the JIT differential
  harness locally; it complements, not replaces, the Rust libFuzzer workspace.

The Rust reference's [SPEC.md](../../SPEC.md) and
[docs/STATUS.md](../../docs/STATUS.md) describe the reference architecture and
its conformance measurements. Blood Engine's port-specific status is tracked in
[STATUS.md](STATUS.md), [PARITY.md](PARITY.md), and package `PORT_STATUS.md`
files.
