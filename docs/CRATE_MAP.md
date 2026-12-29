# Crate Map

Blood Engine mirrors the Rust reference workspace one-for-one. There are **54
Blood crate packages** under `blood-engine/crates/`, one for each crate under
`crates/` in the Rust tree, plus three ancillary packages (`xtask`, `bindings`,
`devtools-ui`).

## Mapping rules

| Rust | Blood Engine |
| --- | --- |
| `crates/<name>/Cargo.toml` | `blood-engine/crates/<name>/package.blood` |
| Package name | Same as the Rust crate name (hyphens allowed) |
| Namespace | Crate name with `-` → `.` (for example `ae-js-vm` → `ae.js.vm`) |
| `src/foo.rs` | `foo.blood` in the same package namespace (or `foo/` when the module has children) |
| `src/foo/bar.rs` | `foo/bar.blood` |
| `tests/foo.rs` | `foo_tests.blood` (or module test files) |
| `src/lib.rs` | `lib.blood`; every package also exports a `CRATE_NAME` `str` constant |
| `src/bin/<runner>.rs` | `bin/<runner>.blood` in a sub-namespace (for example `ae.testing.bin.wpt_dom_runner`) |
| Crate root `pub use` | Not used; callers name defining types directly (Blood has no crate-root re-exports) |

Not every package splits tests into `*_tests.blood`: small crates and many
modules place `test "..."` blocks directly in the source file, matching the
Rust `#[cfg(test)]` module. All package `version` fields are `0.1.0`; package
dependencies and FFI declarations are in `package.blood`.

`PORT_STATUS.md` files with detailed adaptation notes exist in nine packages:
`ae-devtools`, `ae-embed`, `ae-embed-ffi`, `ae-jit`, `ae-js-vm`, `ae-runtime`,
`ae-shell`, `ae-shell-headless`, and `ae-testing`.

## Crate status table

Status values:

- **Complete** — the package exposes the Rust crate's public API surface and
  module coverage with ported tests passing. Notes list known reference-level or
  Blood-specific limits; "complete" is port scope, not browser conformance.
- **Partial** — a material part of the Rust crate is not ported yet.

| Rust crate | Blood package → namespace | Status | Completeness / notes |
| --- | --- | --- | --- |
| `ae-a11y` | `ae-a11y` → `ae.a11y` | Complete | Snapshot/forest validation, role mapping, AccName 1.2, accessibility tree and panel JSON. macOS `NSAccessibility` adapter is a pure-Blood data model with no AppKit FFI. |
| `ae-agent` | `ae-agent` → `ae.agent` | Complete | Semantic tree/outline/diffs, `read_page`, quiescence, atomic/SoM snapshots, copy-on-write store fork and cold snapshot, provenance defense, WebMCP registry, deterministic session replay. |
| `ae-appkit` | `ae-appkit` → `ae.appkit` | Complete | Native macOS window via `appkit_bridge.c` and safe `AppKitFfi` service; main-thread checks; explicit `Window.release`. Live AppKit FFI bridge is macOS-only. |
| `ae-audio` | `ae-audio` → `ae.audio` | Complete | Graph validation and gain-and-sum PCM mixer. CPU destination bus only; no device output or automation curves. |
| `ae-base` | `ae-base` → `ae.base` | Complete | Generational `NodeSlot`/slot allocator, interned atoms, site/partition/process IDs, capability tokens. |
| `ae-codec` | `ae-codec` → `ae.codec` | Complete | Clean-room bounded inflate, non-interlaced PNG (8-bit and 1/2/4-bit indexed), baseline/progressive JPEG (Exif orientation), GIF first frame, WebP lossless/lossy and first animation frame, ICC validation. Rejects unsupported bit depths/interlace and CMYK/16-bit JPEG; WebP lossy omits loop filtering and uses nearest chroma upsampling, and WebP color profiles/Exif orientation are not applied. |
| `ae-codegen` | `ae-codegen` → `ae.codegen` | Complete | IR, equality saturation, ISLE lowering, arm64/x86-64 encoders/emulators, regalloc, constant blinding, Spectre masking. `PublishedLeaves` validates strict W^X batches and executes leaves through the safe ISA emulator (no native executable pages). |
| `ae-compositor` | `ae-compositor` → `ae.compositor` | Complete | Tile grid, scroll/pinch transform, animation clock, frame deadlines, offscreen present through the `ae-gpu` software HAL. |
| `ae-css` | `ae-css` → `ae.css` | Complete | CSS Syntax tokenizer/parser, values/units, colors/color-mix, animations, selectors, media, containers, counters, timelines, view transitions; WPT fixture slices under `testdata/`. |
| `ae-devtools` | `ae-devtools` → `ae.devtools` | Complete | CDP/BiDi session over snapshots and `ae-js-vm` (`Session<B>` carries optional `DocumentBridge`). Host mouse-event dispatch reports explicit errors; unbound bare identifiers guarded on eval; WebDriver Classic, Perfetto, and the rest of CDP are absent as in the reference scope. See `crates/ae-devtools/PORT_STATUS.md`. |
| `ae-dom` | `ae-dom` → `ae.dom` | Complete | Structure-of-arrays DOM, events, mutation observers, shadow/slots, forms, editing, IME model, canvas, custom elements, HTML steps. Documented absences: `document.all`, manual slot assignment, declarative shadow adoption, focus delegation, node iterators, `Attr` wrappers, `AbortSignal` listeners, legacy trusted-event aliases, JS custom-element `this` construction; no `EditContext`/`execCommand`/`designMode`/`NSTextInputClient`. |
| `ae-embed` | `ae-embed` → `ae.embed` | Complete | `Embed`, live-document CDP DOM bridge, SDK (`Engine`, `WebView`, partitions, delegates), JSON helpers. Owns `RuntimeDomHost`; scripts touching `document.*` and host mouse events are limited by the arena VM gap (`PORT_STATUS.md`). |
| `ae-embed-ffi` | `ae-embed-ffi` → `ae.embed.ffi` | Complete | C ABI exports `aux_engine_abi_version` and `aux_engine_eval` with pointer/UTF-8/length validation, truncation reporting, fresh realm per eval. `out_len` is `*mut u64` (64-bit ABI match to `size_t *`); test-only `malloc`/`free` symbols are declared. |
| `ae-encoding` | `ae-encoding` → `ae.encoding` | Complete | WHATWG labels, BOM sniffing, HTML meta prescan, streaming decoders; UTF-8/UTF-16, single-byte, Shift_JIS, EUC-JP, and Big5 implemented. GBK/GB18030/EUC-KR/ISO-2022-JP labels resolve but non-ASCII decoding emits U+FFFD. Corpus slices under `testdata/`. |
| `ae-extensions` | `ae-extensions` → `ae.extensions` | Complete | Manifest V3 declarative request rules, Manifest V2 blocking `webRequest`, isolated extension host realm over `ae-js-vm`, length-prefixed native messaging. Does not claim third-party extensions load. |
| `ae-gc` | `ae-gc` → `ae.gc` | Complete | Compressed-pointer heap cage, Immix old space, nursery, synchronous SATB coordinator/queues, weak clearing, trusted/external tables, snapshots, traces. Explicit `Root.release`/`close` (no `Drop`); `GcScope` callbacks replace borrows; Kani/Verus obligations mirrored as tests (full-domain sweep bounded to a 1,000,000-offset window). |
| `ae-gpu` | `ae-gpu` → `ae.gpu` | Complete | Safe HAL: backend/format enums, ranges, bindings, pipelines, validation, buffers/textures, commands, typed errors. Metal/Vulkan modules preserve validation/state and execute over pure-Blood `software.blood` over `ae-shader` IR; native Metal/Vulkan driver FFI is an explicit gap. |
| `ae-html` | `ae-html` → `ae.html` | Complete | Spec-driven HTML5 tokenizer, tree builder, serializer, speculation/preload scanner, fast fragment parser; html5lib fixtures. |
| `ae-ipc` | `ae-ipc` → `ae.ipc` | Complete | Length-framed Unix-socket IPC channels using `std.os.Fd` with explicit close, inherited-fd environment handling, typed `IpcError`. |
| `ae-ipc-schema` | `ae-ipc-schema` → `ae.ipc.schema` | Complete | Versioned, bounds-checked binary wire protocol for kernel↔renderer messages and validation. |
| `ae-jit` | `ae-jit` → `ae.jit` | Complete | Region/inline/loop-OSR/safepoint/Tier 3 planners, lowered leaf execution, and ported tests. Runtime entry points return exact Tier 0 completions with empty VM telemetry; the arena VM has no JIT/OSR/deopt hooks. GC safepoints are real over `ae-gc`. See `crates/ae-jit/PORT_STATUS.md`. |
| `ae-jit-masm` | `ae-jit-masm` → `ae.jit.masm` | Complete | arm64 threaded-interpreter dispatch skeleton assembler; no x86-64 backend and never maps or executes bytes (same scope as the Rust crate). |
| `ae-js-bytecode` | `ae-js-bytecode` → `ae.js.bytecode` | Complete | Register bytecode, compiler from AST, serialization/decoding, typed compile errors. |
| `ae-js-syntax` | `ae-js-syntax` → `ae.js.syntax` | Complete | ECMAScript lexer, parser, AST, UTF-16-aware string/regex literal handling. |
| `ae-js-vm` | `ae-js-vm` → `ae.js.vm` | **Partial** | Arena `JsValue`/`Vec`-arena interpreter (no `unsafe`, no NaN boxing, no moving GC). Implemented: values/symbols, classes/private fields/super, collections, typed arrays/ArrayBuffer/DataView/Atomics, RegExp extensions, `TextEncoder`/`TextDecoder`, `structuredClone`, `URL`/`URLSearchParams`, `AbortController`/`AbortSignal`, `Event`/`DOMException`, in-memory Web Storage, console capture, timers/rAF, basic Promises, `Intl.Locale`/`Intl.PluralRules`, `crypto.subtle` digest/HMAC, many pure DOM helper modules. Gaps: generators/async, Proxy/Reflect, modules/live bindings/dynamic import, WebAssembly JS API, full WebCrypto, full Intl/Temporal, DOM/window/document wrappers and event dispatch, fetch/streams/Blob, Web Animations, JIT/GC-tier semantics, `WeakRef`/`FinalizationRegistry`/`ShadowRealm`, and array/typed-array edge semantics. Full list in `crates/ae-js-vm/PORT_STATUS.md`. |
| `ae-kernel` | `ae-kernel` → `ae.kernel` | Complete | Browser kernel broker, pre-warmed renderer pool, site-per-process assignment, OOPIFs, site-scoped storage, capability minting, fail-closed IPC. `KernelSandbox` service separates live OS sandbox spawn from in-process socket worker. |
| `ae-layout` | `ae-layout` → `ae.layout` | Complete | Fragment-tree layout for block, inline, float, flex, grid, table, multicol, ruby, basic MathML Core, inline SVG, anchors. `ruby_*` names avoid collisions with `layout`. |
| `ae-net` | `ae-net` → `ae.net` | Complete | HTTP/1.1, clean-room HTTP/2/HPACK, HTTP/3/QPACK static-table mode, DNS wire codec (plaintext resolver only), cache, cookies, HSTS, proxy, reputation, client budgets. TLS is a control-plane handshake only (no record encryption/X.509 chain validation); QUIC is an in-memory driver; encrypted DNS transports absent. Live tests use loopback scripted servers. |
| `ae-paint` | `ae-paint` → `ae.paint` | Complete | Paint property trees, cached display lists, hit testing, box decoration/effects/text lowering to `ae-raster` scenes. GPU paths go through the `ae-gpu` HAL. |
| `ae-pdf` | `ae-pdf` → `ae.pdf` | Complete | Clean-room classic-xref PDF reader and bounded content-stream text extraction (`MAX_PDF_BYTES`, `MAX_DECOMPRESSED_BYTES`). No rendering, forms, remote files, or xref streams. |
| `ae-raster` | `ae-raster` → `ae.raster` | Complete | Deterministic CPU scanline/sample rasterizer plus hybrid GPU pipelines built on `ae-gpu` and `ae-shader`. Flat rectangle edges snap to whole pixels; matches CPU within test bounds. |
| `ae-regex` | `ae-regex` → `ae.regex` | Complete | ECMA-262 parser, prioritized NFA with failure memoization, explicit-stack backtracker, class sets, `v`-mode Unicode sets, Unicode 17 property tables, emoji sequences. |
| `ae-render-tree` | `ae-render-tree` → `ae.render.tree` | Complete | Projects `ae-dom` elements onto `ae-style`, builds `StyleMap` and scoped trees. Two manual timing tests carry `@skip`. |
| `ae-renderer` | `ae-renderer` → `ae.renderer` | Complete | Sandboxed child renderer protocol loop and handshake. Sandbox check verifies `/etc/hosts` denial on macOS; non-macOS relies on `PR_SET_NO_NEW_PRIVS` without seccomp/Landlock. |
| `ae-runtime` | `ae-runtime` → `ae.runtime` | Complete | Event loop, `WindowProxy`, storage runtime, script preparation, `RuntimeDomHost` (all `DomHost` methods), document views/hit testing, layout-tree projection, replaced content, stylesheets/imports, SVG text/effects. Arena VM does not retain hosts or expose DOM globals; `DocumentRef`/callback accessors replace `Rc<RefCell<_>>`; `:has-slotted` query workaround documented. See `crates/ae-runtime/PORT_STATUS.md`. |
| `ae-sandbox` | `ae-sandbox` → `ae.sandbox` | Complete | Per-OS sandbox profiles and sandboxed child spawn over the `OsSandbox` FFI service. macOS strict Seatbelt profile; Linux `PR_SET_NO_NEW_PRIVS` only (seccomp/Landlock are policy models); child fd inheritance uses temporary fd-3 binding around spawn. |
| `ae-shader` | `ae-shader` → `ae.shader` | Complete | WGSL/GLSL ES 3.00 parsers, semantic/type validator, MSL 3.x and SPIR-V 1.5 emitters. Does not execute shaders; `ae-gpu`/`ae-raster` run them on the software core. |
| `ae-shell` | `ae-shell` → `ae.shell` | Complete | Window chrome, live replay, interactive browser, geometry/a11y bounds, CLI, native window UI pump using `ae-appkit` bridge. Arena VM lacks DOM event listeners/cancellation; adapted tests and omitted ignored WindowServer smoke tests documented in `crates/ae-shell/PORT_STATUS.md`. |
| `ae-shell-headless` | `ae-shell-headless` → `ae.shell.headless` | Complete | CLI eval/render/serve, file/network loaders, render pipeline, deterministic PNG encoder, fixture tests. Documented gaps: no DOM platform JS, nested `iframe`/`object` loading/painting not ported, sequential network prefetch, no `@color-profile`, raster edge snapping changes one golden probe; unported integration tests listed in `crates/ae-shell-headless/PORT_STATUS.md`. |
| `ae-specgen` | `ae-specgen` → `ae.specgen` | Complete | JSON, WebIDL, SHA-256, spec snapshot tables, HTML/CSS/WebIDL/AAM emitters, deterministic manifest. Emitted outputs validated byte-identical to the Rust reference. |
| `ae-storage` | `ae-storage` → `ae.storage` (sub-namespaces `ae.storage.crypto`, `.webauthn`, `.fedcm`) | Complete | IndexedDB-shaped stores, OPFS file map, Web Storage, Cache API, durable partition images, structured clone, WebCrypto primitives (SHA/HMAC/HKDF/PBKDF2/AES/Ed25519/X25519/ECDSA P-256/384/521/RSA), WebAuthn software authenticator, FedCM mediation, gated device APIs. JS `crypto.subtle` wiring in `ae-js-vm` covers only digest/HMAC. |
| `ae-storage-kv` | `ae-storage-kv` → `ae.storage.kv` | Complete | Pure-Blood MVCC B+ tree with snapshots, copy-on-write transactions, conflict detection, forks. Snapshots/forks own tree copies with identical observable semantics to Rust `Arc` sharing. |
| `ae-style` | `ae-style` → `ae.style` | Complete | Cascade, computed values, selector matching, bloom filters, invalidation, container queries, scroll timelines, view transitions, marker counters, UA stylesheet. One upstream WPT relative-scope case is `@skip`; selector WPT/cascade fixtures under `testdata/`. |
| `ae-testing` | `ae-testing` → `ae.testing` (sub-namespaces per module and `ae.testing.bin.*`) | Complete | Conformance ratchet, Test262/WPT DOM/WASM/HTML5lib/URL/selector/perf/repeatability/oracle/IPC-fuzz/startup/idlharness harnesses and CLI runners. Fixture slices under `testdata/`; deterministic single-thread runners; arena VM gaps reported as honest ERROR/UNSUPPORTED; WAT thread spawning reports Unsupported. See `crates/ae-testing/PORT_STATUS.md`. |
| `ae-text` | `ae-text` → `ae.text` | Complete | Face parser (cmap, metrics, `glyf` simple outlines, `fvar`/`hvar`/`mvar` deltas), bidi UAX #9, line breaking UAX #14, grapheme clusters, GSUB single/ligature, GPOS mark-to-base, builtin fonts, filesystem font discovery. Composite glyphs, `gvar` outline interpolation, CFF, and many OpenType lookups are absent; macOS discovery scans font directories by filename. |
| `ae-url` | `ae-url` → `ae.url` | Complete | WHATWG URL parser/setters, host/IPv4/IPv6, IDNA/UTS46, Punycode, PSL, origins, `URLSearchParams`. Embedded Unicode 16.0 IDNA/NFC tables and PSL rules; validation matched 976 urltestdata cases and 2,671/2,675 IdnaTestV2 rows (4 Unicode 16-vs-17 table differences). |
| `ae-wasm` | `ae-wasm` → `ae.wasm` | Complete | Numeric WebAssembly interpreter (3.0 types/validation/execution, integer/float, fixed SIMD, reference types, exceptions, stack switching, memory64, threads atomics, Wasm GC struct/i31 storage) and JIT leaf/OSR lowering over `ae-codegen`. GC opcodes not executed (arrays decoded/rejected); JIT leaves execute via safe emulator with a deterministic fallback blinding key. |
| `ae-webgpu` | `ae-webgpu` → `ae.webgpu` | Complete | WGSL compute validation through `ae-shader` and one optional increment compute dispatch through the `ae-gpu` software HAL. Not a W3C WebGPU implementation. |
| `ae-webidl` | `ae-webidl` → `ae.webidl` | Complete | WebIDL binding descriptors and parser integration over `ae-specgen`, DOMJIT field offsets and SOA descriptors, default core DOM snapshot. |
| `ae-webnn` | `ae-webnn` → `ae.webnn` | Complete | CPU rank-1 `f32` tensor graph with element-wise add and relu (limits 4,096 elements/32 nodes). No CoreML/BNNS/Metal. |
| `ae-webrtc` | `ae-webrtc` → `ae.webrtc` | Complete | In-process SDP offer/answer, ICE candidate state, loopback data message. No DTLS, SRTP, SCTP, STUN, TURN, or sockets. |
| `ae-workers` | `ae-workers` → `ae.workers` | Complete | In-process dedicated/shared/service worker mailboxes and worklet port/frame clock. Queues only; not OS threads, JS realms, or a display. |
| `ae-xml` | `ae-xml` → `ae.xml` | Complete | Streaming namespace-aware XML 1.0 and XHTML parsing with byte-positioned well-formedness errors. |
| `ae-xslt` | `ae-xslt` → `ae.xslt` | Complete | XPath 1.0 and XSLT 1.0 over the strict `ae.xml` tree: paths, predicates, functions, templates, modes, variables, AVTs, copy/sort/keys; recursion backstop and cycle detection. |

## Ancillary packages

| Package | Directory → namespace | Status | Notes |
| --- | --- | --- | --- |
| `xtask` | `xtask/` → `xtask` | Complete | Port of the Rust `xtask` CLI and unsafe-ledger/anti-slop scanner (14 tests). Finds the Rust workspace root via `security/unsafe-ledger.toml`; `verify`/`perf` drive the Rust cargo/node gates and `ledger` scans Rust crate sources. It is not a Blood-native verifier. |
| `bindings` | `bindings/` → `bindings` | Complete | Port of the root language-binding contract (`aux_engine.h`, Python/Swift/Kotlin/TS): ABI version, status codes, UTF-8 validation, truncation retry, error formatting, `Native` service with `Native.CAbi` and test providers (14 tests). |
| `devtools-ui` | `devtools-ui/` → `devtools.ui` | Complete | Pure-Blood port of `devtools-ui/accessibility-panel.ts`: JSON parser/validator and role/name/level/children renderer validated against `panel_json` output (2 tests). |

## Layout notes

- `workspace.blood` lists members `["crates/*", "devtools-ui", "xtask", "bindings"]` and pins toolchain `"0.0.26"`.
- Each crate's public API is flat within its package namespace. Blood has no
  per-file module paths, so Rust module-private helpers carry module prefixes
  (for example `block_layout_block` in `ae.layout`) and crate-root re-exports
  are replaced by direct qualified names.
- Nine packages carry `PORT_STATUS.md`: `ae-devtools`, `ae-embed`,
  `ae-embed-ffi`, `ae-jit`, `ae-js-vm`, `ae-runtime`, `ae-shell`,
  `ae-shell-headless`, `ae-testing`.
- `ae-gpu` also documents its native-driver FFI boundary in
  `crates/ae-gpu/metal/ffi.blood` and `crates/ae-gpu/vulkan/mod.blood`.
- Total Blood source in this tree: 820 `.blood` files, 584,983 lines including
  tests, generated tables, and fixture data.
