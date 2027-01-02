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
               QPACK, Alt-Svc upgrade/fallback, HTTP/SOCKS5/HTTPS proxy transports;
               TLS 1.3 handshake/records, protected QUIC, X.509, encrypted DNS
               DoH/DoT/DoQ, cache, cookies, partitions)
               │
               ▼
  ae-encoding / ae-codec ──► ae-html / ae-xml ──► ae-dom (+ ae-gc, ae-webidl)
                                                      │
                    ┌─────────────────────────────────┼────────────────────────┐
                    ▼                                 ▼                        ▼
  ae-css ──► ae-style ──► ae-render-tree ──► ae-layout ──► ae-paint ──► ae-raster
                    │                                                      │
                    └──► ae-runtime (event loop, WindowProxy, RuntimeDomHost,
                         dom_sync bridge)                                 ▼
                                                              ae-compositor / ae-gpu (HAL + native Metal,
                                                              native Vulkan bridge routed on every host)
                                                              ae-shell-headless / cli (render/PNG/CLI)
                                                              ae-shell + ae-appkit (native window)

JavaScript
  source ──► ae-js-syntax ──► ae-js-bytecode ──► ae-js-vm (arena Tier 0 interpreter
                                                      + arena DOM platform)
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
library level. The `fuzz` package mirrors all 62 upstream libFuzzer targets at
`80d9660b` and adds 26 Blood-only targets (88 targets total, 262 tests, 82 seed
files) for local totality/invariant/differential checks.

## Package dependency layers

All dependency edges live in each package's `package.blood`; the graph is a
direct translation of `crates/<crate>/Cargo.toml` with deliberate Blood-specific
edges noted in the package files. The main layers are:

| Layer | Packages | Notes |
| --- | --- | --- |
| Foundation | `ae-base`, `ae-ipc-schema`, `ae-ipc` | Generational slots, interned atoms, site/partition IDs, framed IPC wire protocol and Unix-socket channels |
| Data and parsing | `ae-encoding`, `ae-url`, `ae-regex`, `ae-text`, `ae-codec`, `ae-pdf`, `ae-xml`, `ae-xslt`, `ae-css`, `ae-html`, `ae-specgen`, `ae-webidl`, `ae-idl` | Clean-room decoders and parsers; generated Unicode/spec tables and embedded corpora; PDF xref/object streams/filters/font/Form extraction |
| JS and execution | `ae-gc`, `ae-js-syntax`, `ae-js-bytecode`, `ae-js-vm`, `ae-jit-masm`, `ae-codegen`, `ae-jit`, `ae-wasm`, `ae-shader` | Arena JavaScript VM with arena DOM platform, bytecode, plans/compilers, safe code generation and emulation, Wasm interpreter, shader compilers |
| Graphics and rendering | `ae-gpu`, `ae-raster`, `ae-paint`, `ae-compositor`, `ae-webgpu`, `ae-style`, `ae-render-tree`, `ae-layout`, `ae-a11y` | Safe GPU HAL with native Metal routing on macOS arm64 and native Vulkan 1.3 routing on every host via `VulkanFfi` (typed unavailable off Linux/missing libvulkan, no software fallback); CPU rasterizer with fractional-edge coverage; style/layout/paint; accessibility tree |
| Runtime and platform | `ae-dom`, `ae-storage-kv`, `ae-storage`, `ae-net`, `ae-sandbox`, `ae-kernel`, `ae-renderer`, `ae-runtime`, `ae-page`, `ae-extensions`, `ae-workers`, `ae-audio`, `ae-webnn`, `ae-webrtc` | DOM host, event loop, storage, TLS 1.3/X.509/protected QUIC/HTTP/3/encrypted DNS networking, sandbox/IPC, child renderer, extension/worker/media models |
| Shell and embedding | `ae-appkit`, `ae-shell-headless`, `ae-shell`, `ae-embed`, `ae-embed-ffi`, `ae-devtools`, `ae-agent` | Headless renderer CLI, interactive shell, native macOS window bridge, embedding API/C ABI, CDP/BiDi devtools, agent primitives |
| Verification | `ae-testing`, `xtask`, `bindings`, `devtools-ui`, `fuzz`, `cli` | Conformance runners and fixtures, workspace tooling + status/docs audit, binding contract model, accessibility panel renderer, fuzz harnesses, root CLI wrapper for `ae-shell-headless` (`cli.headless.main`) |

Some Blood dependency edges differ in shape from the Rust build because Blood
has no conditional features or trait-object sinks. For example, `ae-gpu`
depends on `ae-shader` (shader IR for both software execution and native MSL/
SPIR-V lowering), `ae-raster` and `ae-compositor` depend on `ae-gpu`, and
`ae-shell` enables `ae-appkit` with `allow_ffi: true`. Because portable `Device`
routes its Metal and Vulkan backends through `ae.gpu.MetalFfi` and
`ae.gpu.VulkanFfi`, `ae-raster`,
`ae-compositor`, `ae-webgpu`, and `ae-paint` declare
`Dep { name: "ae-gpu", allow_ffi: true }`; `ae-shell` grants `allow_ffi: true`
on `ae-gpu`, `ae-raster`, `ae-compositor`, and `ae-paint`, and its
`main`/tests provide `ae.gpu.MetalFfi`, `ae.gpu.VulkanFfi`, and
`AppKitFfi`/`KernelSandbox`.
`ae-gpu` ships the native Vulkan 1.3 bridge (`VulkanFfi`; live lavapipe
compute verified in T141 on x86_64 Ubuntu 24.04 and aarch64 Docker, not
re-run after the T207/T188 wave; wave-2 Linux Docker run passed 6,445/6,445;
final GitHub Actions Linux arm64 and x86-64 runs each passed 6,508/6,508)
and T188 native macOS Metal IOSurface shared surfaces/`MTLSharedEvent` timeline
fences; `ae-ipc`/`ae-kernel` T262/T277 add real POSIX SHM/memfd/seals/
`SCM_RIGHTS`/process supervision and sealed bulk commands; `ae-sandbox` ships
opt-in `LinuxSandboxFfi`;
`ae-net` ships opt-in `KeychainFfi`; `ae-text` ships opt-in `CoreTextFfi`.
`ae-net` declares `ae-specgen` as a dependency (its MIME-type tests use
`ae.specgen.parse_json`). Always treat `package.blood` as authoritative.

## Blood adaptations

### Arena JavaScript VM (`ae-js-vm`)

The Rust VM uses NaN-boxed values, GC cells, trait-object host sinks, and a
four-tier JIT pipeline. The Blood port (`ae.js.vm`, 301 tests) uses a safe arena
and has grown well beyond the initial core:

- Values are a typed `JsValue` enum; objects, strings, environments, and
  functions live in `Vec` arenas addressed by IDs. No `unsafe`, no NaN boxing,
  and no moving collector. Arena IDs replace `Gc<T>` handles; T153's
  mark-and-sweep pass on `Realm.collect_minor`/`collect_major` and the automatic
  allocation-debt collection at `Interp.run_frame` safepoints (including nested
  interpreter frames with rooted ancestor frames; native callbacks still
  suppress collection, while plain script-to-script calls use heap frames (16,384 depth limit) and native re-entry stays capped at 128; the nested-call test
  verifies nested collection and peak live cells) reclaim
  unreachable objects, interned strings, and lexical environments into reuse
  free lists, clear unreachable `WeakRef` targets, and invoke
  `FinalizationRegistry` cleanup callbacks. There is still no
  background/incremental GC or moving compaction.
- Implemented language/runtime surfaces include real Symbols and symbol-keyed
  properties, `Map`/`Set`/`WeakMap`/`WeakSet` and live iterators, typed arrays/
  `ArrayBuffer`/`SharedArrayBuffer`/`DataView`/`Atomics`, classes/private fields/
  `super`, generators and async functions/async generators (async-iterator
  `return()` promises are awaited; async-generator `yield*` awaits delegated
  results; `IterClose`/finally unwinding), Promise `@@species` and subclass
  construction, `Proxy`/`Reflect` with common trap invariants plus proxy-of-
  proxy forwarding and revoked-proxy paths, module graph linking with live
  bindings, TLA, dynamic `import()`, import attributes, JSON/text/bytes modules,
  module data maps, `import.meta.resolve`, deferred namespaces, source-phase
  imports and `import.source` for `<module source>` plus JSON/text/bytes module
  source objects, the WebAssembly JS API (including `WebAssembly.Tag` tag
  imports/exports with stable linked identities, `WebAssembly.Exception`,
  imported JavaScript function callbacks via resumable host-call steps,
  persistent live instances with start-once/unexported state, exported-only
  externref table writes, externref globals/values through a per-realm intern
  table, and externref `Table` JS `get`/`set`/`grow` with imported table
  bridging), broad `crypto.subtle` (including
  AES-GCM/CBC/CTR/RSA-OAEP wrapping, AES-KW, JWK metadata validation, and
  secret/public/private JWK export metadata), Intl constructors and Temporal
  basics with bound accessor getters,
  named-zone DST rules, DurationFormat/RelativeTimeFormat `formatToParts`,
  extended Segmenter rules, and Temporal `since`/`until` rounding,
  `Array[Symbol.species]` and array copy-with methods, `WeakRef`/
  `FinalizationRegistry`, `Blob`/`File`, pure-arena streams with byte/BYOB
  readers and writable backpressure, `Headers`/`Request`/`Response`/`fetch`
  objects, Web Animations basics with `Element.animate` style sampling,
  `EventTarget`, `window`/`self`/`frames` aliases, `ShadowRealm`, and many pure
  DOM helper modules.
- T87 added the arena DOM platform installed by `Interp.install_dom_platform`:
  Node/Document/Element/Text/Comment/DocumentFragment/DocumentType/Attr/
  ShadowRoot wrappers, selectors, `innerHTML`/`outerHTML`, `DOMParser`/
  `XMLSerializer`, `classList`, capture/bubble/once/stop/preventDefault/trusted
  events, MutationObserver microtasks, form controls/validation/reset, CSSOM
  inline styles and stylesheet/sheet-list/rule objects, Range/Selection, canvas
  2D pixels, FileReader shell, customElements registry with construction/
  upgrade/lifecycle callbacks, shadow roots, `NodeFilter`/`TreeWalker`/
  `NodeIterator`, `DOMRect`/`DOMRectReadOnly`, `Element.animate`/
  `getAnimations` style sampling, named window props, and window extras.
- T96 closed proxy-of-proxy/revoked proxy paths, public/private JWK export
  metadata, Intl named-zone DST/offset names + DurationFormat/
  RelativeTimeFormat `formatToParts` + Segmenter rules, Temporal `since`/
  `until` rounding and named-zone offsets, byte/BYOB streams and writable
  backpressure, DOM TreeWalker/NodeIterator/NodeFilter/DOMRect/custom-element
  lifecycle/Element.animate sampling, WASM externref globals/values, async
  iterator `return()` promise awaiting, and microtask exception continuation.
- T109 closed ShadowRealm separate intrinsic sets and realm switching,
  `WebAssembly.Tag` with tag imports/exports, externref `Table` JS `get`/`set`/
  `grow` with imported table bridging, customized built-in elements (`extends`,
  parser `is`, upgrades/lifecycle), form-associated custom element basics and
  `ElementInternals`, and source-phase imports/`import.source` for JSON/text/
  bytes module source objects. T124 added WebAssembly imported JS callbacks via
  resumable host-call steps, persistent live instances with start-once state,
  `WebAssembly.Exception`/tag identity, exported-only externref table writes,
  ShadowRealm `importValue` for JSON/text/bytes module data, and
  `ElementInternals` ARIA reflection with `formAssociatedCallback`/
  `formDisabledCallback`. T134 adds the `LayoutQuery`/`Realm.set_layout_handler`
  protocol (`getBoundingClientRect`/`getClientRects`/`offset*`/`client*`/
  `scroll*`, `elementFromPoint`/`elementsFromPoint`, viewport,
  `getComputedStyle`, font check/font-ready gating), a real `Function`
  constructor with Script-goal `import.meta` `SyntaxError`, WebAssembly start
  functions calling JS imports via a hidden resumable export, multi-value
  `CreateListFromArrayLike` arity, ShadowRealm source-phase/non-source
  dependency resolution, `FormData`/`requestSubmit`/`formdata` events, and ARIA
  string/element-reference reflection. T145 adds real Worker and WebSocket
  interfaces (isolated in-process arena-realm Workers with loader/handler hooks,
  structured-clone messages, async errors/terminate, Blob URLs; WebSocket state
  machine/constants/events/host transport hooks/`MessageEvent`/`CloseEvent`/
  `ErrorEvent`) and weak-GC root tracing for transport payloads, WebSocket and
  Blob URL registries, and wasm externref intern seeds.
- T149/T153/T161/T183/T192/T214/T229/T237 extended the arena runtime: classic
  and module Workers (module loader/data maps, `importScripts`, `WorkerLocation`,
  realm-switched timers), mark-and-sweep object/string reclamation with free
  lists, stack-safety hardening and Array `map` length/sparse fixes,
  XHR/Canvas 2D/OffscreenCanvas/PNG/DOMMatrix/Performance/MessageChannel/
  requestIdleCallback/FontFace, DOM XPath/XSLTProcessor/HTML
  extras/rejection events/IndexedDB JS bindings, clamped CSSOM View scroll
  state/methods/events/scrollIntoView/persisted offsets, and T237 exception
  routing/var env/BigInt/arguments/Array.from/descriptors/resizable views
  (Test262 9-suite CI tier0 1,328/1,328). Remaining gaps are honest: without a
  layout handler, layout-backed
  reads keep host-bound samples or empty defaults; a same-evaluation mutation
  then layout read observes the pre-evaluation host snapshot (no re-entrant
  host callback); smooth scroll/scrollend/scrollbar painting are absent;
  `Element.animate`/`listStyleImage` animated computed styles
  keep the VM fallback; `document.fonts.check` lacks glyph-coverage shaping;
  pseudo-element CSSOM covers only `::before`/`::after`; Workers remain
  single-threaded cooperative in-process realms (no OS threads); WebSocket
  transport is host-driven with no bundled TCP client; full custom-element
  reaction timing and some request race/abort corners remain partial; stateful
  `DomHost`/`ConsoleHost`/`WebStorageHost` trait delivery (snapshot sync is used
  instead); a stateless function-pointer `fetch()` handler; some exotic
  byte-stream/tee/pipe/autoAllocateChunkSize edges; XHTML non-streaming;
  realm crypto CSPRNGs are seeded from system entropy at creation (isolated
  ShadowRealm/Worker realms derive distinct keys) and deterministic signers
  are unaudited (RSA key sizes/exponents follow storage limits); Intl/Temporal
  is a deterministic English/Western subset with simplified DST gap/overlap
  disambiguation and legacy bound-accessor prototype leniency; ShadowRealm
  host `$262` source-phase hooks remain outside `importValue`; native
  machine-code JIT execution is absent (T261/T265 wire guarded-region
  eval/telemetry/forced deopt, loop-OSR interpreter hooks, the interrupt latch,
  and script-tier execution through the safe emulator); the selected 9-suite
  scope matches Rust tier-for-tier (tier0 1,328/1,328, tier1 377/1,328, tier2
  1,311/1,328, tier3 949/1,328), and a full tier0 corpus run recorded
  42,427/52,336 passed, 9,908 failed, 1 harness error, and 0 timeouts/crashes
  on `0c69d1332` (selected 9-suite `--gc-stress` passed 1,328/1,328; full
  tiers 1–3 remain unmeasured).
- Blood cannot store capturing trait objects. Host installers accept generic
  `H: Host` bounds and record capability installation or use in-memory arena
  state. `Realm` does not retain a `DomHost`, `FetchHost`, `ConsoleHost`, or
  `WebStorageHost`; console records and in-memory storage live on the realm and
  `Realm.set_fetch_handler(fn(...))` supplies the fetch adapter. The runtime
  bridges its live `ae.dom.Document` to the arena DOM with snapshot
  import/export (`ae.runtime.dom_sync`) around evaluation and events.
- Thrown values cross frames as `Fail.Throw(JsValue)` and host failures as
  `Fail.Host(str)`. Strings are UTF-8 `str`; lone UTF-16 surrogates render as
  U+FFFD except in tests that use sentinel scalar storage. Symbol-keyed
  properties use a NUL-prefixed internal key in the string-keyed property map.
- Tiering state (`JitState`, plan/report types, property cache) is ported and
  T261/T265 wire real guarded-region entries/completions/forced deopt,
  loop-OSR entries/iterations/refusals, and the VM interrupt latch at safe
  points. See
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate) and
  [`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md) for
  the complete gap list.

### Safe code generation and execution (`ae-codegen`, `ae-jit`, `ae-wasm`)

- `ae-codegen` (61 tests) implements the IR, equality-saturation optimizer,
  ISLE lowering, full T218 Arm64 and x86-64 assemblers/emulators, CFG IR and
  CFG compiler with stack maps/deopt points, register allocation, constant
  blinding, Spectre masking, and safe byte-stream emulators for both ISAs.
  `PublishedLeaves`
  validates strict W^X publication preconditions (empty/misaligned/foreign-ISA
  and arity checks) and runs each leaf through the safe emulator for its ISA;
  it never maps or jumps to executable pages. This preserves observable
  semantics without `unsafe` or raw executable pointers; native W^X mapping
  (`mprotect`/`MAP_JIT`/`VirtualAlloc`) remains the exact gap.
- `ae-jit` (273 tests) ports the region, inline, loop-OSR, safepoint, Tier 3
  planners and compiled leaf execution, plus T186 script-tier/private-chain
  deltas, T227 negated/deferred/guarded plans and deopt/tier2 tests, and
  T261/T265 runtime regression tests. The arena VM invokes guarded-region
  eval/telemetry/forced deopt, loop-OSR interpreter hooks, the interrupt latch,
  and script-tier execution; evaluation still uses the safe interpreter/
  emulator (no native machine-code execution). GC safepoints and frame roots
  are real over `ae-gc` (explicit `Root.release`).
- `ae-wasm` (180 tests) ports the numeric WebAssembly interpreter, validation,
  SIMD, reference types, exceptions, stack switching, memory64, threads
  atomics, Wasm GC struct/i31 storage, and T276 stepped call session/abort/
  deferred start/tag APIs. GC opcodes are not executed; arrays are decoded
  and rejected. JIT leaves reuse `ae-codegen`'s safe emulation path. Because
  the Blood `Instance` API has no `std.sys.Random` service, compiled leaves use
  a deterministic fallback blinding key. T124 added resumable host-call
  suspension (`HostStep`/`HostFunc.suspend`/`invoke_step`/`resume_step`/
  `cancel_step`) and persistent live instances for the JS WebAssembly bridge;
  T134 adds hidden resumable start-export handling so start functions calling
  imported JS suspend/resume correctly.
- `ae-jit-masm` keeps the Rust crate's scope: an arm64 threaded-interpreter
  dispatch skeleton assembler that never maps or executes bytes; there is no
  x86-64 backend.

### GPU HAL, native Metal, and native Vulkan (`ae-gpu`, `ae-raster`, `ae-paint`, `ae-compositor`, `ae-webgpu`)

- `ae-gpu` (56 tests) preserves the safe HAL: backend kinds, formats, extents,
  usage bitsets, validation, buffers, textures, pipelines, command encoding,
  errors, and limits. T235 adds the R20a GPU raster core over the owned HAL
  (`GpuTarget` retained framebuffer, 12 AOT pipelines on Metal / 10 compute on
  Vulkan, strip/quad render passes, glyph atlas, compute pass encoders, live
  Metal tests); T238 adds unsnapped quad payloads for the CPU analytic oracle;
  T255 adds tight layer bounds, persistent glyph-atlas buffer caching, and the
  render-pass wrapper.
  The portable `Device` validates every request and, on macOS
  arm64, routes `BackendKind.Metal` to the real native Metal driver in
  `metal/native.blood` (`MetalDevice`) through the safe `MetalFfi` extern
  service and `metal_bridge.c` (2,462 lines), and on Linux (every host routes
  the Vulkan backend to the native driver) routes `BackendKind.Vulkan` to
  `VulkanDevice` through `VulkanFfi` and `vulkan_bridge.c` (2,302 lines).
  `Device.new`, `new_preferred`, shader compilation, pipeline/resource
  creation, transfers, compute dispatch, render-pass execution, and release
  carry `needs { MetalFfi, VulkanFfi }`; off macOS `BackendKind.Metal` returns
  `BackendUnavailable`, and portable `Device` Vulkan routes to native
  `VulkanDevice` on every host with typed `BackendUnavailable` off Linux or
  when `libvulkan.so.1` is missing (no silent software fallback). `Metal` and
  `Device.new_preferred()` remain on the native Metal path unchanged.
- The native Linux Vulkan 1.3 backend in
  `vulkan/ffi.blood`/`vulkan/native.blood` behind `VulkanFfi` and
  `vulkan_bridge.c` (2,302 lines) implements `libvulkan.so.1` dlopen/dlsym,
  surfaceless instance/physical/logical device and queue, SPIR-V shader module,
  compute pipeline/layout with 32-slot storage-buffer descriptor set,
  host-visible buffer create/write/read, compute dispatch, explicit release,
  and the Rust typed milestone errors for graphics pipeline/texture/render-pass.
  The bridge compiles cleanly for Linux x86_64/aarch64 (`zig cc`) and macOS
  (stub symbols link and are tested). T141 emits valid SPIR-V 1.5 interface
  variables (all statically-used globals including helper-call closure),
  rejects missing interface variables/misplaced merge instructions, and fixes
  `FragCoord`/matrix decorations/scalar `mix`; the Linux-only in-tree test
  `ae.gpu.live linux vulkan portable device computes via wgsl spirv` passes on
  x86_64 Ubuntu 24.04 lavapipe (returns `[7, 11, 17, 27]`), and native aarch64
  Docker lavapipe compute probes pass (returns 42), with `spirv-val
  --target-env vulkan1.2` rc=0. No physical GPU was exercised, non-coherent
  paths were not forced, many live Linux features remain unverified, and
  graphics/texture/render-pass entries remain typed milestone errors. T118
  wired portable `Device` Vulkan to this bridge and propagated `VulkanFfi`
  alongside `MetalFfi` through `ae-raster`, `ae-compositor`, `ae-webgpu`,
  `ae-paint`, and `ae-shell`; their test/`main` roots provide both services.
- The pure-Blood `software.blood` core over the clean-room `ae-shader` IR is
  retained only as a standalone helper module (SPIR-V validation, host-visible
  buffer state, software compute dispatch, and typed milestone errors for
  incomplete Vulkan graphics/texture operations) and pure helper tests; portable
  `Device` no longer consults it. It has no FFI. `ae-shader` supplies WGSL/GLSL
  parsing, validation, and MSL 3.x / SPIR-V 1.5 emission; the Vulkan bridge no
  longer relies on `vulkan_api_load_probe` for the opt-in path.
- Native macOS arm64 Metal is also exposed directly: `metal_bridge.c`
  (2,462 lines of C calling the Objective-C runtime without Objective-C
  source; compiles to stubs off Apple platforms) is wrapped by the safe
  `MetalFfi` extern service (`metal/ffi.blood`) and `metal/native.blood`
  (`MetalDevice`, `MetalShaderLibrary`, `MetalComputePipeline`,
  `MetalRenderPipeline`, `MetalBuffer`, `MetalTexture`, dispatch/render
  descriptors). T188 adds `MetalSharedSurface`/`MetalSharedEvent` over
  IOSurface and `MTLSharedEvent` timeline fences (create/import/clear/CPU
  roundtrip/typed errors; live-tested on this macOS arm64 host). Every native
  entry point carries `needs { MetalFfi }` and preserves HAL validation/error
  variants. Off macOS `MetalDevice.new` returns `BackendUnavailable`.
- Blood 0.0.26 computes `.Ffi` capability from workspace-root reachability
  along `allow_ffi: true` edges. The workspace grants `allow_ffi: true` on its
  `ae-gpu` dependency in `ae-raster`, `ae-compositor`, `ae-webgpu`, and
  `ae-paint`; `ae-shell` grants `allow_ffi: true` on `ae-gpu`, `ae-raster`,
  `ae-compositor`, and `ae-paint`, and its `main`/test roots provide
  `ae.gpu.MetalFfi` and `ae.gpu.VulkanFfi` alongside
  `AppKitFfi`/`KernelSandbox`. Package tests also provide both after the
  manifest grants. The live native Metal path
  (device lifecycle, compute/buffer roundtrip, triangle render/texture
  roundtrip, stage-in draw, typed error paths, WGSL differential corpus) is
  verified in tree on this macOS arm64 host. `VulkanFfi` is propagated alongside
  `MetalFfi` through portable `Device` consumers; live Vulkan compute is
  verified on lavapipe x86_64/aarch64 (no physical GPU, non-coherent paths
  untested, many live features unverified).
- `ae-raster` (91 tests) has the CPU scanline/sample rasterizer, R19 compact
  formats/analytic AA/fast CPU rasterizer (T220), analytic SVG coverage helper
  (T231), and a hybrid GPU pipeline (`HybridRasterizer`) wired in T238 to
  `ae.gpu.GpuRasterCore` scene/target path (all R20a compute/render-pass
  primitives, live Metal parity tests, shader corpus owned by
  `ae-gpu/raster_shaders.blood`). T95 removed whole-pixel rectangle snapping so
  fractional rectangle/clip/gradient/path/glyph coverage matches Rust
  (`inline.png`, `block.png`, and `flex-grid.png` are byte-exact); T255 adds
  tight per-layer bounds, persistent glyph-atlas cache, and render-pass
  wrapper; T278 adds the sampled scene pipeline and sprite compositor grouping.
  Remaining gaps include tile-local culling/OS threads/CPUID SIMD and final
  live physical-GPU Linux Vulkan evidence (wave-2 lavapipe Docker compute passed).
- `ae-compositor` implements tiling, transforms, animation clock, frame
  schedule, and `present_one_frame` over the `ae-gpu` Metal render path (needs
  `MetalFfi`/`VulkanFfi`; returns typed errors when Metal is unavailable).
  `ae-webgpu`
  validates compute WGSL and dispatches one increment shader through the
  portable `ae-gpu` `Device(BackendKind.Metal)` when available, returning
  `ValidatedOnly` otherwise. T270 adds CPU resources/pipelines/bind groups/
  command encoder/render+compute execution and a shader cache (20 tests); it is
  not a W3C WebGPU implementation (CPU backend only, single-mip/
  single-sample/uncompressed textures, depth/stencil attachments/resolve
  targets rejected, one color attachment, no MSAA/non-triangle topologies/
  indirect dispatch/timestamp queries).

### FFI bridges and platform bindings

Blood has no `unsafe` keyword. Safe FFI is declared through package `ffi: Ffi`
blocks, `extern service` declarations, and `allow_ffi: true` dependency edges.

| Package | FFI mechanism | Scope and limits |
| --- | --- | --- |
| `ae-appkit` | `appkit_bridge.c` (1,175-line C shim) reached through the safe `AppKitFfi` service; links `objc`, `AppKit`, `Foundation`, `CoreGraphics`, `CoreFoundation` on macOS | Live macOS window display/events (CPU RGBA frames uploaded as `CGImage`), rich input/IME/patch state, full T263/T266/T273 `NSTextInputClient` protocol/`interpretKeyEvents:`/screen-rect helpers, `Window.set_frame`, main-thread checks, explicit `Window.release`. Marked-text-only substring, approximate caret x/width, direct `CAMetalLayer`/`IOSurface` presentation, and `CVDisplayLink` pacing remain out of scope. |
| `ae-ipc` / `ae-kernel` / `ae-embed` OS bridges | `posix_bridge.c` (1,300 lines, shared by `ae-ipc`, `ae-kernel`, and `ae-embed`) behind `PosixIpcFfi`/`KernelSandbox`/`StorageBridge` roots | T262/T277 real POSIX SHM/memfd/seals/`SCM_RIGHTS`/process supervision, sealed `BulkCommand`, socket timeouts, surface/fence handles, and forked OS storage child SIGKILL recovery. macOS shm cannot grow past initial mapping; no separately built execve/seccomp storage binary, inherited fd-3 handshake, or descriptor blob pipe yet. |
| `ae-sandbox` | `OsSandbox` extern service plus opt-in `LinuxSandboxFfi` over `sandbox_bridge.c` (1,219 lines): `sandbox_init`/`sandbox_free_error` (macOS), `prctl`, `strlen`, `memcpy`, `dup2`, `fcntl`, `close`; Linux `prctl`, `landlock_*` syscalls, libc socket/exec policy helpers | macOS applies a strict Seatbelt profile (`(deny default) (allow sysctl-read)`). Default Linux `apply_current_process_sandbox` still applies `PR_SET_NO_NEW_PRIVS` only; the opt-in `apply_linux_seccomp`/`apply_linux_landlock`/`apply_linux_kernel_sandbox` install real seccomp-BPF deny-lists and Landlock rulesets behind `LinuxSandboxFfi` (cross-compiled for Linux x86_64/aarch64; T138 live aarch64 Docker probes verified seccomp `EPERM` and Landlock apply; x86_64 seccomp only under qemu emulation; non-Linux stubs return `Unavailable`). Namespace isolation remains a policy model. Child fd inheritance passes `AE_IPC_SOURCE_FD` and calls `dup2` onto fd 3 inside the child (`adopt_inherited_ipc_fd` / `posix_bridge.c`), leaving parent fd 3 untouched. |
| `ae-embed-ffi` | Package exports `aux_engine_abi_version` and `aux_engine_eval`; tests add `malloc`/`free` | Validates null pointers, UTF-8, and lengths; reports truncation; each eval creates a fresh realm. `out_len` is `*mut u64` (ABI-compatible with `size_t *` on 64-bit targets; header spells `uint64_t *`). |
| `ae-gpu` | `metal_bridge.c` (2,462-line C shim) behind `MetalFfi`; `vulkan_bridge.c` (2,302-line C shim) behind `VulkanFfi`; `ffi.symbols` lists bridge symbols; links `objc`, `Metal`, `Foundation`, `CoreFoundation`, `IOSurface` on macOS and `dl` on Linux; off-target builds stubs | Native macOS arm64 Metal device/queue, MSL library compilation, compute/render pipelines with stage-in reflection, shared buffers/textures, CPU transfer, compute dispatch, one-draw render pass, `MetalSharedSurface` IOSurface create/import/CPU access and `MTLSharedEvent` timeline fences, explicit release. Portable `Device`'s Metal and Vulkan backends route here; requires `Dep { allow_ffi: true }` + `provide { MetalFfi, VulkanFfi }` at roots (granted by `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, `ae-shell`). Native Vulkan implements compute over real `libvulkan.so.1` dlopen/dlsym (cross-compiled; live lavapipe compute verified on x86_64/aarch64, no physical GPU, non-coherent paths untested) and preserves Rust typed milestone errors for graphics/texture/render-pass; portable `Device` Vulkan routes to it on every host with typed `BackendUnavailable` off Linux/missing library (no silent software fallback); `software.blood` is retained as a helper module only. |
| `ae-net` | Opt-in macOS `KeychainFfi` over `keychain_bridge.c` (683 lines): `SecItem*` and isolated `SecKeychain*` calls; links `Security`/`CoreFoundation` on macOS; stubs elsewhere | Safe `keychain_*` and `KeychainProvider`/PEM bundle adapters; `needs { KeychainFfi }` only on opt-in entry points. Existing tests need no `allow_ffi` grant; no in-tree test touches an OS keychain (7 pure validation/in-memory tests). Isolated-keychain live verification ran in a standalone fixture copy on macOS; default login-keychain path, ACL prompts, and non-macOS backends are unverified (`Unavailable`). |
| `ae-text` | Opt-in macOS `CoreTextFfi` over `coretext_bridge.c` (365 lines); links `CoreFoundation`/`CoreText` on macOS; non-Apple stubs | Font-descriptor enumeration through safe `CoreTextFfi`; `needs { CoreTextFfi }` only on opt-in entry points. Committed tests cover the pure record codec; live FFI tests require caller `allow_ffi`/`provide`. Existing filesystem discovery remains pure Blood. |
| `ae-kernel` | `KernelSandbox` service with `KernelSandbox.Live` and `KernelSandbox.InProcess` layers | Isolates the FFI-bearing child launcher from the kernel package. `ae-kernel` and `ae-renderer` declare `ae-sandbox` with `allow_ffi: true`; `ae-shell` enables `ae-appkit` with `allow_ffi: true` and grants `allow_ffi: true` to `ae-gpu`/`ae-raster`/`ae-compositor`/`ae-paint`. |
| `bindings` | `Native` service with `Native.CAbi` layer and deterministic test providers | Models the C ABI contract (status codes, truncation retry, UTF-8 validation, error formatting) from the upstream Aux Engine bindings. |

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
| Text (`ae-text`) | Face parser (cmap 4/12/14, metrics, simple and composite `glyf`, `gvar` outline interpolation and phantom metrics, `fvar`/`hvar`/`mvar` deltas, CFF/CFF2 charstrings, fixed-point Type 2 arithmetic, legacy `seac`, charsets/encodings), bidi UAX #9, line breaking UAX #14, grapheme clusters, GSUB/GPOS/GDEF, Thai/Lao/Khmer/Burmese dictionaries, builtin fonts, filesystem font discovery, COLR v0/v1 paint graphs with T209 variation deltas/clip2/PaintGlyph2, CPAL v0/v1 palettes, EBDT/CBDT bitmap formats, WOFF1/WOFF2 (T210 Brotli decoder; T228 Brotli-backed `decode_woff2`; T234 callback-free `decode_woff1` via zlib), T166 font matching/variation/synthetic-style/unicode-range/font-display/R14 helpers, opt-in macOS CoreText FFI (hidden UI fonts in T209) | No full AAT tables, SVG-in-OT color fonts, or complete color-v1 paint graph coverage; CFF `random` is deterministic per glyph; CFF/CFF2 outlines have no format 2 caret point numbering; SA dictionaries are small curated lexicons; `shape_text*` defaults `ppem = 0`; Device handling covers GPOS/GDEF carets, not every legacy table; TTC blobs copied per face; CoreText live FFI is opt-in and unverified in committed suite |
| Codecs (`ae-codec`) | Bounded inflate; PNG, JPEG, GIF, WebP, BMP/ICO/CUR, APNG/animated GIF/WebP unified animation API; full Exif/TIFF metadata extraction; gain maps and display-size scaling; ICC matrix RGB display profiles with T199 linear-to-sRGB rounding parity; full clean-room RFC 7932 Brotli decoder with static dictionary/transforms (T210, wired to HTTP br/WOFF2 in T228/T234); AVIF/JXL signature sniffing fail-closed | IFD1/thumbnail Exif not traversed and unknown TIFF types skipped; default `decode_image` decodes only the default/first frame while animation APIs expose all frames; arithmetic/hierarchical JPEG unsupported; AVIF/JXL/JBIG2 payloads not decoded; WebP ANIM background fill is opt-in; ICC supports only matrix RGB display profiles; PNG 16-bit scaling keeps high byte |
| Storage crypto (`ae-storage`) | Pure-Blood SHA/HMAC/HKDF/PBKDF2, AES-GCM/CBC/CTR/KW, Ed25519, X25519, ECDSA P-256/P-384/P-521, RSA-OAEP/PSS/PKCS1; WebAuthn software authenticator; FedCM mediation | Crypto primitives are unaudited; JS `crypto.subtle` in `ae-js-vm` bridges the broad surface (including AES-GCM/CBC/CTR/RSA-OAEP and AES-KW wrapping), emits JWK export metadata for secret/public/private RSA/EC/OKP keys, and seeds each realm CSPRNG from system entropy; service-level algorithm normalization/JWK/JS exception mapping stays outside `ae.storage.crypto` |
| PDF (`ae-pdf`) | Clean-room reader (xref/object/hybrid streams, filters incl. DCT/CCITT, CMaps/Type0/encodings, Form XObjects) plus T163 display-list/software vector renderer, T206 image XObjects/inline-image decoding, clipping enforcement, shadings/patterns | Encryption, linearization, JPX/JBIG2 filters, full CFF/CID fidelity, and remote fetch remain unsupported; caps `MAX_PDF_BYTES` 8 MiB and decompressed streams |
| Shaders (`ae-shader`) | WGSL/GLSL parser, validator, MSL 3.x and SPIR-V 1.5 emitters; T141 valid interface variables (statically-used globals incl. helper-call closure), merge placement/interface validation, `FragCoord`/matrix/scalar-`mix` fixes, `spirv-val vulkan1.2` clean samples; T220 fixes + T235 R20a shader corpus validation | Compilation/validation only; execution runs through the `ae-gpu` portable Device (native Metal on macOS when `MetalFfi` is provided; native Vulkan via `VulkanDevice`/`VulkanFfi`; `software.blood` retained only as a helper module); GLSL ES 3.00 vertex/fragment only; in-tree validator |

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
  `std.sys.Fs`, `Net`, `Clock`, `Dns`, `Random`, `Threads`, `Env`, `Process`, `Unix`,
  `Stdio`, `Host`, plus the package-defined services (`OsSandbox`, `AppKitFfi`,
  `KernelSandbox`, `MetalFfi`, `VulkanFfi`, `LinuxSandboxFfi`, `KeychainFfi`,
  `CoreTextFfi`, `Native`). Tests provide service implementations (for example
  `std.sys.Host` or `std.sys.MemFs`).
- **Errors, not panics.** Fallible operations return `Result` and use `fails`
  for failure sets. The codebase contains no `todo!`, `unimplemented!`, or
  `dbg!`; the only occurrences are strings in `xtask/ledger_tests.blood` that
  test the anti-slop scanner.
- **Configuration and version.** `workspace.blood` pins toolchain `0.0.26` and
  members `crates/*`, `devtools-ui`, `xtask`, `bindings`, `fuzz`, and `cli`.
  Blood
  Engine 0.1.0 is the standalone workspace identity; every Blood package is
  version `0.1.0`. The Rust reference workspace in the upstream Aux Engine
  repository is separate and untouched; its [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) links to
  this Blood Engine edition.

### Host integration boundary

The arena VM has broad ECMAScript and arena DOM support but still cannot retain
installed host traits or synchronously call host layout/cascade APIs during
evaluation. T87 added the `RuntimeDomHost`↔realm snapshot bridge
(`ae.runtime.dom_sync`): host trees are imported into the realm's arena DOM
before script/event execution and mutations are exported back afterward. This
is wired through `WindowProxy`, `Embed`, `ae.devtools.Session`, `ae-shell`, and
the headless shell, with trusted `DOMContentLoaded`/`load` dispatch, canvas
pixel/forms/shadow-root/stylesheet sync, and trusted mouse events. See
[PARITY.md](PARITY.md#ae-js-vm-the-partial-crate).

- `ae-runtime` (257 tests) owns the live `ae.dom.Document` through
  `RuntimeDomHost` and drives style, layout, storage, timers, animation frames,
  and script preparation from `WindowProxy`. `DomHost` is implemented in full.
  T97 added the host-driven `script_fetch.blood` queue wired through the
  headless `OpenedLoader`/`NetLoader`, dynamic external classic script sources,
  Selection export sync, the bare-identifier `ReferenceError` guard, and body
  `onload`. T125 adds CSS transition/`transitionend` dispatch into the realm,
  linear DOM reconciliation, and OS-TLS entropy seeding for document fetch.
  T129 adds stable `document.fonts` settlement with host font injection, host
  layout metric binding during settlement, animation keyframe/easing and
  `listStyleImage`/`display` cascade sampling exported onto the host document,
  hit-testing/dom-sync exports, and `std.sys.Threads` propagation through the
  public render entry points and their callers. T137/T144 add the synchronous
  layout-query handler (`layout_host.blood`, 6 tests) over one host layout
  snapshot per evaluation (scripted rects/client rects/offsets/styles/viewport/
  closed-shadow hit retargeting/font checks/font-ready), nested-frame
  `contentDocument`/`contentWindow.document` mutation helpers, and
  `@color-profile` ICC collection/application; T254 migrates `ComputedStyle`
  storage to typed `PropertyId` maps and T257 adds `LocalStorageBackend`/
  per-view database transports. T214/T229 add scroll offset
  persistence/events/carrier attributes, T231 the SVG vector collector/SMIL
  sampler, and T239 decoration carrier updates. Scripts can observe and mutate
  the DOM through the arena wrappers; remaining gaps are same-evaluation
  mutation-then-layout reads, `Element.animate`/`listStyleImage` VM fallback,
  FontCheck without glyph-coverage shaping, pseudo-element CSSOM only
  `::before`/`::after`, full shell animation timeline/cascade and animation-event
  dispatch, stateful `ConsoleHost`/`WebStorageHost` callbacks, SMIL
  syncbase/keyTimes/repeat/animateMotion/root box projection, and nested
  `contentWindow` exposing only `{document}` (no full child Window realm or
  cross-origin isolation; a stateless function-pointer fetch handler also
  remains available).
- `ae-embed` (112 local tests) owns `RuntimeDomHost` directly and answers CDP
  `DOM.*` commands from the live tree, with the T178/T189 host contract
  v2/v3/navigation/storage adapter surface, T224 tick_detailed/CSS animations/
  SPA/history/dynamic scripts/script tiers, T257 shared IndexedDB/final
  persistence tests/`LocalStorageBackend`, and T268 opt-in real OS storage
  child/per-view DB transport/external CSS invalidation/interrupt/
  LocationRequested parity; `ae-devtools` (20 tests)
  carries the
  optional `DocumentBridge` as a type parameter (`Session<NoDocument>` or
  `Session<C>`) and installs the arena DOM platform via `Session.install_dom`.
  `ae-embed` exposes T143 script fetch host-handler/queue bridge hooks and stays
  transport-agnostic; `ae-embed-ffi` (17 tests) adds contract-version/host-
  roundtrip C exports.
- `ae-shell-headless` renders static and host-driven pages (318 tests, 319
  declarations; 1 skipped declaration: the manual `regenerate_goldens` helper;
  T191/T204 add phase trace/tiers/probe/tolerant layout and WebDriver CLI/
  server; T236 unskips r14/bounded hydration and adds navigation/CSSOM/SVG
  tests; T240 adds 71 ported upstream tests/`SharedSubresourceCache`/stylesheet
  URL bases; T245–T260 port all 14 remaining upstream tests, close all SVG/
  CSSOM/phase-trace blockers, and add real 8 MiB-stack 10k-deep rendering). T87
  unblocked 10 scripted DOM tests and T97 wired script `fetch()` through
  `OpenedLoader`/`NetLoader`, dynamic external classic script loading, nested
  static `iframe`/`object` child viewport rasterization, Selection/network/WPT
  fixtures, top-sites/daily-driver tests, host-side closed-shadow
  `elementFromPoint` adaptation, serve-stdin/binary CLI cases, and exact
  goldens; T125 ported the six remaining `render.rs` cases, the live
  `https://example.com/` case, CSS transition/`transitionend` dispatch, linear
  DOM reconciliation, and OS-TLS entropy seeding for document fetch; T129
  closed `document.fonts` settlement with host font injection and layout
  metric binding, animation keyframe/easing and `listStyleImage` cascade
  sampling, and bounded worker-thread prefetch with `std.sys.Threads`
  propagation through the public render entry points and callers; T137/T143/
  T144 add seeded HTTPS subresources/prefetch/script/document fetches, shell
  interactive HTTPS GET/POST/script loading, nested-frame
  `contentWindow`/`contentDocument` mutation and parent `onload` bridging,
  `@color-profile` ICC prefetch/parse/application, the synchronous layout-query
  handler with host snapshots, and embed fetch bridge hooks). The root
  `cli` package exposes the buildable `cli.headless.main` entry that wraps
  `ae.shell.headless.run(args)` and needs `std.sys.Random` plus
  `std.sys.Threads`; `ae-shell` (230 tests) declares
  `entry: "ae.shell.main"` and runs interactive flows with host-side focus/
  toggling/navigation and the AppKit window pump, plus T213/T233/T241
  WebDriver/window/shared-kernel/retained-scene/HostPage-surface/IME work and
  T263/T266/T273/T278 retained command-level ViewportRenderer, scroll-only
  reuse/tile/sprite grouping, full AppKit `NSTextInputClient`/plain-key IME
  routing, WebDriver durable storage runtime/live bounds, Wayland plan, and 31
  new upstream tests (60 upstream shell test functions remain unported).
  Remaining scripted gaps (same-evaluation mutation-then-layout reads,
  `Element.animate`/`listStyleImage` VM fallback, FontCheck without
  glyph-coverage shaping, pseudo-element CSSOM only `::before`/`::after`,
  nested `contentWindow` exposing only `{document}` with no child Window
  realm/cross-origin isolation, XHTML non-streaming, the skipped
  golden-regenerate helper, and transport-agnostic embedding) are documented
  in the relevant `PORT_STATUS.md` and
  [`../crates/ae-shell-headless/PORT_STATUS.md`](../crates/ae-shell-headless/PORT_STATUS.md).
- `ae-testing` (390 tests) runners execute real scripts against the arena VM
  and report honest `ERROR`/`UNSUPPORTED` rows instead of fabricating passes.
  Curated WPT DOM fixtures report 20 PASS / 3 deliberate FAIL / 0 UNSUPPORTED
  (the three FAIL rows are deliberate failure-reporting fixtures); T97 closed
  the test262 module data-map wiring (bytes/text/JSON modules preload through
  the host loader) and added cooperative agent-execution/Atomics fallbacks;
  T242 aligns test262_vm tier2/variant expectations with 80d deferred-boundary
  planner semantics; T274 adds a real Chrome WebDriver session/
  `measure_chrome_tabs`, live wptserve document/include/cookie bridge, and
  Test262 module OSR evidence. All upstream test functions are represented.
- The `fuzz` package exercises parser/decoder totality across 88 seeded targets
  and 262 tests (82 seed files) and the JIT differential harness locally; it
  complements, not replaces, the Rust libFuzzer workspace.
- T242/T254–T278 also landed the typed `PropertyId` `ComputedStyle` migration
  across style/layout/paint/render-tree/runtime/js-vm/page/shell/headless,
  real WebRTC SDP/STUN/ICE/TURN/DTLS/SRTP/SCTP models, the full pinned static
  a11y WPT corpus (1,188 rows), PDF blend modes/soft masks/Type0/ICC/patterns,
  storage-kv shared group commit/CoW snapshots/exact transaction reads, and
  text composite PNG bitmaps/ClusterGlyphs/zero-copy TTC scanning.

The upstream Rust reference's [SPEC.md](https://github.com/robzilla1738/aux-engine/blob/main/SPEC.md) and
[docs/STATUS.md](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) describe the reference architecture and
its conformance measurements. Blood Engine's port-specific status is tracked in
[STATUS.md](STATUS.md), [PARITY.md](PARITY.md), and package `PORT_STATUS.md`
files.
