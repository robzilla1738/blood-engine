# Architecture

Blood Engine is a source-level Blood port of Aux Engine. It keeps the reference
engine's crate boundaries and pipeline, but replaces Rust-only mechanisms
(`unsafe`, trait objects, `Rc<RefCell<_>>`, `Drop`, threads, external codec and
crypto crates) with Blood 0.0.26 equivalents. This document describes the
pipeline, the package layers, and the main adaptations. For crate-by-crate
coverage see [CRATE_MAP.md](CRATE_MAP.md); for known gaps see
[PARITY.md](PARITY.md).

## Engine pipeline

The browser pipeline follows the Rust reference:

```text
navigation / URL
  ae-url ──► ae-net (HTTP/1.1, HTTP/2, HTTP/3 codecs; TLS control plane; cache, cookies, partitions)
               │
               ▼
  ae-encoding / ae-codec ──► ae-html / ae-xml ──► ae-dom (+ ae-gc, ae-webidl)
                                                      │
                    ┌─────────────────────────────────┼────────────────────────┐
                    ▼                                 ▼                        ▼
  ae-css ──► ae-style ──► ae-render-tree ──► ae-layout ──► ae-paint ──► ae-raster
                    │                                                      │
                    └──► ae-runtime (event loop, WindowProxy, host DOM)    ▼
                                                              ae-compositor / ae-gpu (HAL)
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
  ae-specgen, ae-shader, ae-testing, ae-base
```

`ae-webgpu` validates compute WGSL through `ae-shader` and submits one optional
compute dispatch through the `ae-gpu` HAL. `ae-specgen` and `ae-webidl` generate
and validate spec-derived tables and IDL descriptors at the library level.

## Package dependency layers

All dependency edges live in each package's `package.blood`; the graph is a
direct translation of `crates/<crate>/Cargo.toml` with deliberate Blood-specific
edges noted in the package files. The main layers are:

| Layer | Packages | Notes |
| --- | --- | --- |
| Foundation | `ae-base`, `ae-ipc-schema`, `ae-ipc` | Generational slots, interned atoms, site/partition IDs, framed IPC wire protocol and Unix-socket channels |
| Data and parsing | `ae-encoding`, `ae-url`, `ae-regex`, `ae-text`, `ae-codec`, `ae-pdf`, `ae-xml`, `ae-xslt`, `ae-css`, `ae-html`, `ae-specgen`, `ae-webidl` | Clean-room decoders and parsers; generated Unicode/spec tables |
| JS and execution | `ae-gc`, `ae-js-syntax`, `ae-js-bytecode`, `ae-js-vm`, `ae-jit-masm`, `ae-codegen`, `ae-jit`, `ae-wasm`, `ae-shader` | Arena JavaScript VM, bytecode, plans/compilers, safe code generation and emulation, Wasm interpreter, shader compilers |
| Graphics and rendering | `ae-gpu`, `ae-raster`, `ae-paint`, `ae-compositor`, `ae-webgpu`, `ae-style`, `ae-render-tree`, `ae-layout`, `ae-a11y` | Safe GPU HAL with software backend; CPU rasterizer; style/layout/paint; accessibility tree |
| Runtime and platform | `ae-dom`, `ae-storage-kv`, `ae-storage`, `ae-net`, `ae-sandbox`, `ae-kernel`, `ae-renderer`, `ae-runtime`, `ae-extensions`, `ae-workers`, `ae-audio`, `ae-webnn`, `ae-webrtc` | DOM host, event loop, storage, networking, sandbox/IPC, child renderer, extension/worker/media models |
| Shell and embedding | `ae-appkit`, `ae-shell-headless`, `ae-shell`, `ae-embed`, `ae-embed-ffi`, `ae-devtools`, `ae-agent` | Headless renderer CLI, interactive shell, native macOS window bridge, embedding API/C ABI, CDP/BiDi devtools, agent primitives |
| Verification | `ae-testing`, `xtask`, `bindings`, `devtools-ui` | Conformance runners and fixtures, workspace tooling, binding contract model, accessibility panel renderer |

Some Blood dependency edges differ in shape from the Rust build because Blood
has no conditional features or trait-object sinks. For example, `ae-gpu`
depends on `ae-shader` (software execution over shader IR), `ae-raster` and
`ae-compositor` depend on `ae-gpu`, and `ae-shell` enables `ae-appkit` with
`allow_ffi: true`. `ae-net` declares `ae-specgen` as a dependency (its MIME-type
tests use `ae.specgen.parse_json`). Always treat `package.blood` as
authoritative.

## Blood adaptations

### Arena JavaScript VM (`ae-js-vm`)

The Rust VM uses NaN-boxed values, GC cells, trait-object host sinks, and a
four-tier JIT pipeline. The Blood port (`ae.js.vm`) uses a safe arena:

- Values are a typed `JsValue` enum; objects, strings, environments, and
  functions live in `Vec` arenas addressed by IDs. No `unsafe`, no NaN boxing,
  and no moving collector.
- Arena IDs replace `Gc<T>` handles. `Realm.heap_stats` reports the fixed 32 GiB
  reservation with zero collection counters; `Realm.collect_*` are no-ops.
- Blood cannot store capturing trait objects. Host installers accept generic
  `H: Host` bounds and record capability installation or use in-memory arena
  state. `Realm` does not retain a `DomHost`, `FetchHost`, `ConsoleHost`, or
  `WebStorageHost`; console records and in-memory storage live on the realm.
- Thrown values cross frames as `Fail.Throw(JsValue)` and host failures as
  `Fail.Host(str)`. Strings are UTF-8 `str`; lone UTF-16 surrogates render as
  U+FFFD except in tests that use sentinel scalar storage. Symbol-keyed
  properties use a NUL-prefixed internal key in the string-keyed property map.
- Tiering metadata (`JitState`, plan/report types, property cache) is ported,
  but the VM exposes no region-entry, OSR, deopt, or telemetry hooks. See
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate) for the partial status.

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

### Software GPU HAL (`ae-gpu`, `ae-raster`, `ae-paint`, `ae-compositor`, `ae-webgpu`)

- `ae-gpu` preserves the safe HAL: backend kinds, formats, extents, usage
  bitsets, validation, buffers, textures, pipelines, command encoding, errors,
  and limits. `metal/mod.blood`, `metal/ffi.blood`, and `vulkan/mod.blood`
  retain the Metal/Vulkan validation behavior and ABI value shapes, but both
  backends execute over `software.blood`: a pure-Blood execution core over the
  clean-room `ae-shader` IR. No Metal or Vulkan driver is loaded in Blood.
- `ae-shader` supplies WGSL/GLSL parsing, validation, and MSL 3.x / SPIR-V 1.5
  emission.
- `ae-raster` has the CPU scanline/sample rasterizer and a hybrid GPU pipeline
  that builds WGSL shaders and submits through `ae-gpu`, matching the CPU
  reference within test bounds. Flat rectangle edges snap to whole pixels;
  `ae-shell-headless/PORT_STATUS.md` records the one-row antialiasing difference
  on `inline.png` instead of overclaiming byte equality for that case.
- `ae-compositor` implements tiling, transforms, animation clock, frame
  schedule, and offscreen present via `ae-gpu`. `ae-webgpu` validates compute
  WGSL and dispatches one increment shader when the HAL device is available;
  it is not a W3C WebGPU implementation.

### FFI bridges and platform bindings

Blood has no `unsafe` keyword. Safe FFI is declared through package `ffi: Ffi`
blocks, `extern service` declarations, and `allow_ffi: true` dependency edges.

| Package | FFI mechanism | Scope and limits |
| --- | --- | --- |
| `ae-appkit` | `appkit_bridge.c` (486-line C shim) reached through the safe `AppKitFfi` service; links `objc`, `AppKit`, `Foundation`, `CoreGraphics`, `CoreFoundation` on macOS | Live macOS window display/events (CPU RGBA frames uploaded as `CGImage`), main-thread checks, explicit `Window.release`. `CAMetalLayer`, `IOSurface`, and `CVDisplayLink` pacing are out of scope. |
| `ae-sandbox` | `OsSandbox` extern service: `sandbox_init`/`sandbox_free_error` (macOS), `prctl` (Linux), `strlen`, `memcpy`, `dup2`, `fcntl`, `close` | macOS applies a strict Seatbelt profile (`(deny default) (allow sysctl-read)`). Linux applies `PR_SET_NO_NEW_PRIVS` only; seccomp-BPF/Landlock are policy models, not enforced. Child fd inheritance binds fd 3 around spawn (no `pre_exec` hook). |
| `ae-embed-ffi` | Package exports `aux_engine_abi_version` and `aux_engine_eval`; tests add `malloc`/`free` | Validates null pointers, UTF-8, and lengths; reports truncation; each eval creates a fresh realm. `out_len` is `*mut u64` (ABI-compatible with `size_t *` on 64-bit targets; header spells `uint64_t *`). |
| `ae-kernel` | `KernelSandbox` service with `KernelSandbox.Live` and `KernelSandbox.InProcess` layers | Isolates the FFI-bearing child launcher from the kernel package. `ae-kernel` and `ae-renderer` declare `ae-sandbox` with `allow_ffi: true`; `ae-shell` enables `ae-appkit` with `allow_ffi: true`. |
| `bindings` | `Native` service with `Native.CAbi` layer and deterministic test providers | Models the C ABI contract (status codes, truncation retry, UTF-8 validation, error formatting) from the repository-root bindings. |

`ae-a11y`'s `NSAccessibility` adapter is a pure-Blood, owned data model
(`MacNode`, `MacRole`, attributes, actions) and links no AppKit; a native bridge
would project it into `AXUIElement` values.

### Clean-room data and codecs

External Rust crates are replaced by generated tables and pure-Blood
implementations:

| Area | Replacement | Known limits |
| --- | --- | --- |
| Encoding (`ae-encoding`) | Label resolution, BOM sniff, HTML meta prescan, streaming decoders; UTF-8/UTF-16, single-byte, Shift_JIS, EUC-JP, Big5 | GBK, GB18030, EUC-KR, and ISO-2022-JP labels resolve, but non-ASCII decoding emits U+FFFD |
| URL (`ae-url`) | WHATWG parser/setters, host/IP, IDNA/UTS46, Punycode, PSL, origins, `URLSearchParams`; generated Unicode 16.0 IDNA/NFC tables and embedded PSL rules | IDNA/NFC tables are Unicode 16.0; corpus validation matched 2,671/2,675 IdnaTestV2 rows (4 mismatches from the Unicode 16 vs. 17 table version) and 976 urltestdata cases |
| Regex (`ae-regex`) | ECMA-262 parser, prioritized NFA, backtracker, class sets, Unicode 17 property tables | Unicode 17 deltas over ICU4X 2.4 data |
| Text (`ae-text`) | Face parser (cmap, metrics, `glyf`, `fvar`/`hvar`/`mvar` deltas), bidi UAX #9, line breaking UAX #14, grapheme clusters, GSUB single/ligature, GPOS mark-to-base, builtin fonts, filesystem font discovery | Composite glyph outlines, `gvar` outline interpolation, CFF, and many GSUB/GPOS lookup types are not implemented; macOS font discovery scans system font directories by filename rather than using CoreText |
| Codecs (`ae-codec`) | Bounded inflate; non-interlaced PNG; baseline/progressive JPEG (Exif orientation); GIF first frame; WebP lossless/lossy + first animation frame; ICC validation | PNG rejects interlaced/unsupported bit depths; JPEG rejects CMYK/YCCK and 16-bit; WebP lossy omits loop filtering and uses nearest chroma upsampling, and WebP color profiles/Exif orientation are not applied; animated GIF/WebP return only the first frame |
| Storage crypto (`ae-storage`) | Pure-Blood SHA/HMAC/HKDF/PBKDF2, AES-GCM/CBC/CTR/KW, Ed25519, X25519, ECDSA P-256/P-384/P-521, RSA-OAEP/PSS/PKCS1; WebAuthn software authenticator; FedCM mediation | Service-level primitives are present, but the JS `crypto.subtle` bridge in `ae-js-vm` wires only digest and HMAC; crypto is unaudited |
| PDF (`ae-pdf`) | Classic-xref reader, content-stream text extraction, bounded Flate | No rendering, forms, remote files, or xref streams |
| Shaders (`ae-shader`) | WGSL/GLSL parser, validator, MSL 3.x and SPIR-V 1.5 emitters | Compilation/validation only; execution runs through `ae-gpu` software core |

### Ownership, resources, and services

- **No destructors (`Drop`).** Linear resources are released explicitly:
  `std.os.Fd` values are closed (`defer close(move fd)` where appropriate),
  `ae-gc` roots use `Root.release`/`GcHeap.close`, AppKit windows use
  `Window.release`, and `PublishedLeaves` owns its batch. Tests and callers must
  not assume Rust drop semantics.
- **No `Rc<RefCell<_>>`/`Arc` sharing in application code.** Blood has no stored
  mutable references. Shared mutable state uses `std.hot` generation-tagged
  boxes (for example storage partitions, style invalidation flags) or copyable
  index tokens and callback accessors (`ae-runtime`'s `DocumentRef` and
  `RuntimeDomHost.with_primary_document`). `ae-testing` uses owned executors and
  deterministic single-threaded runners.
- **Host services.** Side effects are explicit `needs { ... }` service rows:
  `std.sys.Fs`, `Net`, `Clock`, `Dns`, `Random`, `Env`, `Process`, `Unix`,
  `Stdio`, `Host`, plus the package-defined services (`OsSandbox`, `AppKitFfi`,
  `KernelSandbox`, `Native`). Tests provide service implementations (for
  example `std.sys.Host` or `std.sys.MemFs`).
- **Errors, not panics.** Fallible operations return `Result` and use `fails`
  for failure sets. The codebase contains no `todo!`, `unimplemented!`, or
  `dbg!`; the only occurrences are strings in `xtask/ledger_tests.blood` that
  test the anti-slop scanner.
- **Configuration.** `workspace.blood` pins toolchain `0.0.26` and members
  `crates/*`, `devtools-ui`, `xtask`, and `bindings`.

### Host integration boundary

The arena VM does not retain installed host traits or install DOM/platform
globals. The runtime layer still implements the complete host APIs:

- `ae-runtime` owns the live `ae.dom.Document` through `RuntimeDomHost` and
  drives style, layout, storage, timers, animation frames, and script
  preparation from `WindowProxy`. `DomHost` is implemented in full, but
  `Realm.eval` scripts cannot see `document`, `Element`, DOM events,
  `MutationObserver`, CSSOM objects, or Web Animations until `ae-js-vm` wires
  hosts.
- `ae-embed` owns `RuntimeDomHost` directly and answers CDP `DOM.*` commands
  from the live tree; `ae-devtools` carries the optional `DocumentBridge` as a
  type parameter (`Session<NoDocument>` or `Session<C>`).
- `ae-shell-headless` renders static and host-driven pages; `ae-shell` runs
  interactive flows with host-side focus/toggling/navigation and the AppKit
  window pump. Scripts that require DOM globals are adapted or documented as
  unported in the relevant `PORT_STATUS.md` and `crates/ae-shell-headless/`.
- `ae-testing` runners execute real scripts against the arena VM and report
  honest `ERROR`/`UNSUPPORTED` rows instead of fabricating passes.

The Rust reference's [SPEC.md](../../SPEC.md) and
[docs/STATUS.md](../../docs/STATUS.md) describe the reference architecture and
its conformance measurements. Blood Engine's port-specific status is tracked in
[STATUS.md](STATUS.md), [PARITY.md](PARITY.md), and package `PORT_STATUS.md`
files.
