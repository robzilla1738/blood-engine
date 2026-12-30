# Crate Map

Blood Engine 0.1.0 mirrors the Rust reference workspace one-for-one. There are
**54 Blood crate packages** under `blood-engine/crates/`, one for each crate
under `crates/` in the Rust tree, plus four ancillary packages (`xtask`,
`bindings`, `devtools-ui`, and `fuzz`).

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
| `fuzz/fuzz_targets/<target>.rs` | `fuzz/<target>.blood` in the flat `fuzz` namespace (`fuzz/lib.blood` helpers) |
| Crate root `pub use` | Not used; callers name defining types directly (Blood has no crate-root re-exports) |

Not every package splits tests into `*_tests.blood`: small crates and many
modules place `test "..."` blocks directly in the source file, matching the
Rust `#[cfg(test)]` module. All package `version` fields are `0.1.0`; package
dependencies and FFI declarations are in `package.blood`.

`PORT_STATUS.md` files with detailed adaptation notes exist in eleven packages:
`ae-devtools`, `ae-embed`, `ae-embed-ffi`, `ae-gpu`, `ae-jit`, `ae-js-vm`,
`ae-net`, `ae-runtime`, `ae-shell`, `ae-shell-headless`, and `ae-testing`.
Other packages record limits in module comments and [PARITY.md](PARITY.md).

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
| `ae-codec` | `ae-codec` → `ae.codec` | Complete | Clean-room bounded inflate; non-interlaced PNG (8-bit and 1/2/4-bit indexed); baseline/progressive 8/12-bit JPEG plus lossless Huffman (SOF3 predictors 1–7, point transforms, 12-bit tested), Exif orientation and ICC APP2; GIF first frame; WebP lossless/lossy/extended with VP8 loop filter, bilinear chroma, ALPH filtering and first-frame animation; ICC validation. Rejects interlaced/unsupported PNG, CMYK/YCCK, arithmetic-coded, and hierarchical JPEG; WebP extended color profiles/Exif orientation are not applied; GIF/WebP animation returns only the first frame. |
| `ae-codegen` | `ae-codegen` → `ae.codegen` | Complete | IR, equality saturation, ISLE lowering, arm64/x86-64 encoders/emulators, regalloc, constant blinding, Spectre masking. `PublishedLeaves` validates strict W^X batches and executes leaves through the safe ISA emulator (no native executable pages). |
| `ae-compositor` | `ae-compositor` → `ae.compositor` | Complete | Tile grid, scroll/pinch transform, animation clock, frame deadlines, offscreen present through the `ae-gpu` software HAL. |
| `ae-css` | `ae-css` → `ae.css` | Complete | CSS Syntax tokenizer/parser, values/units, colors/color-mix, animations, selectors, media, containers, counters, timelines, view transitions; WPT fixture slices under `testdata/`. |
| `ae-devtools` | `ae-devtools` → `ae.devtools` | Complete | CDP/BiDi session over snapshots and `ae-js-vm` (`Session<B>` carries optional `DocumentBridge`). Host mouse-event dispatch reports explicit errors; unbound bare identifiers guarded on eval; WebDriver Classic, Perfetto, and the rest of CDP are absent as in the reference scope. See `crates/ae-devtools/PORT_STATUS.md`. |
| `ae-dom` | `ae-dom` → `ae.dom` | Complete | Structure-of-arrays DOM, events, mutation observers, shadow/slots (flattened slot traversal without reentrant box lease), forms, editing, IME model, canvas, custom elements, HTML steps. Documented absences: `document.all`, manual slot assignment, declarative shadow adoption, focus delegation, node iterators, `Attr` wrappers, `AbortSignal` listeners, legacy trusted-event aliases, JS custom-element `this` construction; no `EditContext`/`execCommand`/`designMode`/`NSTextInputClient`. |
| `ae-embed` | `ae-embed` → `ae.embed` | Complete | `Embed`, live-document CDP DOM bridge, SDK (`Engine`, `WebView`, partitions, delegates), JSON helpers. Owns `RuntimeDomHost`; scripts touching `document.*` and host mouse events are limited by the arena VM host-retention gap (`PORT_STATUS.md`). |
| `ae-embed-ffi` | `ae-embed-ffi` → `ae.embed.ffi` | Complete | C ABI exports `aux_engine_abi_version` and `aux_engine_eval` with pointer/UTF-8/length validation, truncation reporting, fresh realm per eval. `out_len` is `*mut u64` (64-bit ABI match to `size_t *`); test-only `malloc`/`free` symbols are declared. |
| `ae-encoding` | `ae-encoding` → `ae.encoding` | Complete | Full WHATWG encoder/decoder set: labels, BOM sniffing, HTML meta prescan, encoding-change algorithm, streaming decoders/encoders for UTF-8/UTF-16, all single-byte encodings, Shift_JIS, EUC-JP, Big5, GBK, gb18030 (two/four-byte ranges, GB18030-2022 overrides), EUC-KR, and ISO-2022-JP. Tables and vectors regenerated from `encoding_rs` 0.8.44; html5lib fixture slices under `testdata/`. |
| `ae-extensions` | `ae-extensions` → `ae.extensions` | Complete | Manifest V3 declarative request rules, Manifest V2 blocking `webRequest`, isolated extension host realm over `ae-js-vm`, length-prefixed native messaging. Does not claim third-party extensions load. |
| `ae-gc` | `ae-gc` → `ae.gc` | Complete | Compressed-pointer heap cage, Immix old space, nursery, synchronous SATB coordinator/queues, weak clearing, trusted/external tables, snapshots, traces. Explicit `Root.release`/`close` (no `Drop`); `GcScope` callbacks replace borrows; Kani/Verus obligations mirrored as tests (full-domain sweep bounded to a 1,000,000-offset window). |
| `ae-gpu` | `ae-gpu` → `ae.gpu` | Complete | Safe HAL plus portable `Device` executing over the pure-Blood `software.blood` core and `ae-shader` IR. Native macOS arm64 Metal backend lives behind `MetalFfi` + `metal_bridge.c` in the opt-in `MetalDevice`/library/pipeline/buffer/texture API (`needs { MetalFfi }`, live-verified in a standalone FFI-root workspace; package tests 19). Portable `Device.new(BackendKind.Metal)` is not wired to native Metal because downstream `allow_ffi: true` propagation is outside this package; native Vulkan is not implemented (`vulkan/mod.blood` keeps typed errors/software behavior). See `crates/ae-gpu/PORT_STATUS.md`. |
| `ae-html` | `ae-html` → `ae.html` | Complete | Spec-driven HTML5 tokenizer, tree builder, serializer, speculation/preload scanner, fast fragment parser; html5lib fixtures. |
| `ae-ipc` | `ae-ipc` → `ae.ipc` | Complete | Length-framed Unix-socket IPC channels using `std.os.Fd` with explicit close, inherited-fd environment handling, typed `IpcError`. |
| `ae-ipc-schema` | `ae-ipc-schema` → `ae.ipc.schema` | Complete | Versioned, bounds-checked binary wire protocol for kernel↔renderer messages and validation. |
| `ae-jit` | `ae-jit` → `ae.jit` | Complete | Region/inline/loop-OSR/safepoint/Tier 3 planners, lowered leaf execution, and ported tests. Runtime entry points return exact Tier 0 completions with empty VM telemetry; the arena VM has no JIT/OSR/deopt hooks. GC safepoints are real over `ae-gc`. See `crates/ae-jit/PORT_STATUS.md`. |
| `ae-jit-masm` | `ae-jit-masm` → `ae.jit.masm` | Complete | arm64 threaded-interpreter dispatch skeleton assembler; no x86-64 backend and never maps or executes bytes (same scope as the Rust crate). |
| `ae-js-bytecode` | `ae-js-bytecode` → `ae.js.bytecode` | Complete | Register bytecode, compiler from AST, serialization/decoding, typed compile errors. |
| `ae-js-syntax` | `ae-js-syntax` → `ae.js.syntax` | Complete | ECMAScript lexer, parser, AST, UTF-16-aware string/regex literal handling. |
| `ae-js-vm` | `ae-js-vm` → `ae.js.vm` | **Partial** | Arena `JsValue`/`Vec`-arena interpreter (no `unsafe`, no NaN boxing, no moving GC), 152 tests. Implemented: values/symbols, classes/private fields/super, collections, typed arrays/ArrayBuffer/DataView/Atomics, RegExp extensions and prototype symbol methods, `TextEncoder`/`TextDecoder`, `structuredClone`, `URL`/`URLSearchParams`, `AbortController`/`AbortSignal`, `Event`/`DOMException`, in-memory Web Storage, console capture, timers/rAF, Promises, generators/async/async generators, Proxy/Reflect, module graph linking/live bindings/TLA/dynamic `import()`/import attributes/JSON-text-bytes modules, WebAssembly JS API, broad `crypto.subtle`, Intl constructors and Temporal basics, `Array[Symbol.species]`, `WeakRef`/`FinalizationRegistry`, `Blob`/`File`, and `ShadowRealm`, plus pure DOM helper modules. Remaining gaps: async-generator `yield*` awaiting, Promise species, deferred/source-phase module edge cases/`import.meta.resolve`, partial Proxy invariants, WebAssembly imported JS functions/per-call replay/no non-null `externref`/tag bridge, deterministic per-realm CSPRNG and AES-KW-only wrap/unwrap, deterministic English/Western Intl/Temporal subset, no retained storage/console host callbacks, no-op weak GC, absent streams/fetch and DOM/window/document wrappers/Web Animations, simplified array edges, metadata-only JIT/GC hooks, and shared-intrinsics ShadowRealm. Full list in `crates/ae-js-vm/PORT_STATUS.md` and [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate). |
| `ae-kernel` | `ae-kernel` → `ae.kernel` | Complete | Browser kernel broker, pre-warmed renderer pool, site-per-process assignment, OOPIFs, site-scoped storage, capability minting, fail-closed IPC. `KernelSandbox` service separates live OS sandbox spawn from in-process socket worker. |
| `ae-layout` | `ae-layout` → `ae.layout` | Complete | Fragment-tree layout for block, inline, float, flex, grid, table, multicol, ruby, basic MathML Core, inline SVG, anchors. `ruby_*` names avoid collisions with `layout`. |
| `ae-net` | `ae-net` → `ae.net` | Complete | HTTP/1.1, clean-room HTTP/2/HPACK, HTTP/3/QPACK static-table mode, DNS wire codec (plaintext resolver only), cache, cookies, HSTS, proxy, reputation, client budgets, 240 tests. TLS 1.3: standard RFC 8446 wire messages/state machine, record protection (AES-128/256-GCM, ChaCha20-Poly1305), X.509 PEM/DER validation with roots/name constraints/EKU/CRL/OCSP material, client auth, P-521, live PSK resumption/0-RTT early-data state machine. QUIC: protected packets/state/retry/stateless reset/UDP transport; `h3_protected.blood` adapts HTTP/3 request/response over protected QUIC. Honest gaps: crypto/TLS/QUIC unaudited and not interop-tested; default `client_config` structural-only; no keychain; OCSP responder signatures unverified; no automatic key zeroization; no QUIC 0-RTT packets/server-side migration/outgoing ECN/full CID rotation/full per-path anti-amplification; protected HTTP/3 has no server push/GOAWAY/cancellation/dynamic QPACK/`HttpClient` integration; encrypted DNS absent. |
| `ae-paint` | `ae-paint` → `ae.paint` | Complete | Paint property trees, cached display lists, hit testing, box decoration/effects/text lowering to `ae-raster` scenes. GPU paths go through the `ae-gpu` HAL. |
| `ae-pdf` | `ae-pdf` → `ae.pdf` | Complete | Clean-room classic-xref PDF reader and bounded content-stream text extraction (`MAX_PDF_BYTES`, `MAX_DECOMPRESSED_BYTES`). No rendering, forms, remote files, or xref streams. |
| `ae-raster` | `ae-raster` → `ae.raster` | Complete | Deterministic CPU scanline/sample rasterizer plus hybrid GPU pipelines built on `ae-gpu` and `ae-shader`. Flat rectangle edges snap to whole pixels; matches CPU within test bounds. |
| `ae-regex` | `ae-regex` → `ae.regex` | Complete | ECMA-262 parser, prioritized NFA with failure memoization, explicit-stack backtracker, class sets, `v`-mode Unicode sets, Unicode 17 property tables, emoji sequences. |
| `ae-render-tree` | `ae-render-tree` → `ae.render.tree` | Complete | Projects `ae-dom` elements onto `ae-style`, builds `StyleMap` and scoped trees, flattened slot/projection helpers. Two manual timing tests carry `@skip`. |
| `ae-renderer` | `ae-renderer` → `ae.renderer` | Complete | Sandboxed child renderer protocol loop and handshake. Sandbox check verifies `/etc/hosts` denial on macOS; non-macOS relies on `PR_SET_NO_NEW_PRIVS` without seccomp/Landlock. |
| `ae-runtime` | `ae-runtime` → `ae.runtime` | Complete | Event loop, `WindowProxy`, storage runtime, script preparation, `RuntimeDomHost` (all `DomHost` methods), document views/hit testing, layout-tree projection, replaced content, stylesheets/imports, SVG text/effects. Arena VM does not retain hosts or expose DOM globals; `DocumentRef`/callback accessors replace `Rc<RefCell<_>>`; `:has-slotted` query guard projection documented. See `crates/ae-runtime/PORT_STATUS.md`. |
| `ae-sandbox` | `ae-sandbox` → `ae.sandbox` | Complete | Per-OS sandbox profiles and sandboxed child spawn over the `OsSandbox` FFI service. macOS strict Seatbelt profile; Linux `PR_SET_NO_NEW_PRIVS` only (seccomp/Landlock are policy models); child fd inheritance uses temporary fd-3 binding around spawn. |
| `ae-shader` | `ae-shader` → `ae.shader` | Complete | WGSL/GLSL ES 3.00 parsers, semantic/type validator, MSL 3.x and SPIR-V 1.5 emitters. Does not execute shaders; `ae-gpu`/`ae-raster` run them on the software core (or `ae-gpu` native Metal when opted in). |
| `ae-shell` | `ae-shell` → `ae.shell` | Complete | Window chrome, live replay, interactive browser, geometry/a11y bounds, CLI, native window UI pump using `ae-appkit` bridge. Arena VM lacks DOM event listeners/cancellation; adapted tests and omitted ignored WindowServer smoke tests documented in `crates/ae-shell/PORT_STATUS.md`. |
| `ae-shell-headless` | `ae-shell-headless` → `ae.shell.headless` | Complete | CLI eval/render/serve, file/network loaders, render pipeline, deterministic PNG encoder, 131 tests including 52 static integration tests and 3 shadow-render tests; `:has-slotted` flattened-slot matcher fixed. Documented gaps: no DOM platform JS, nested `iframe`/`object` loading/painting not ported, sequential network prefetch, no `@color-profile`, raster edge snapping changes one golden probe; remaining scripted integration tests listed in `crates/ae-shell-headless/PORT_STATUS.md`. |
| `ae-specgen` | `ae-specgen` → `ae.specgen` | Complete | JSON, WebIDL, SHA-256, spec snapshot tables, HTML/CSS/WebIDL/AAM emitters, deterministic manifest. Emitted outputs validated byte-identical to the Rust reference. |
| `ae-storage` | `ae-storage` → `ae.storage` (sub-namespaces `ae.storage.crypto`, `.webauthn`, `.fedcm`) | Complete | IndexedDB-shaped stores, OPFS file map, Web Storage, Cache API, durable partition images, structured clone, WebCrypto primitives (SHA/HMAC/HKDF/PBKDF2/AES/Ed25519/X25519/ECDSA P-256/384/521/RSA), WebAuthn software authenticator, FedCM mediation, gated device APIs. JS `crypto.subtle` in `ae-js-vm` now bridges the broad surface (with deterministic default CSPRNG caveat); crypto is unaudited. |
| `ae-storage-kv` | `ae-storage-kv` → `ae.storage.kv` | Complete | Pure-Blood MVCC B+ tree with snapshots, copy-on-write transactions, conflict detection, forks. Snapshots/forks own tree copies with identical observable semantics to Rust `Arc` sharing. |
| `ae-style` | `ae-style` → `ae.style` | Complete | Cascade, computed values, selector matching (including fixed flattened `:has-slotted` semantics), bloom filters, invalidation, container queries, scroll timelines, view transitions, marker counters, UA stylesheet. One upstream WPT relative-scope case is `@skip`; selector WPT/cascade fixtures under `testdata/`. |
| `ae-testing` | `ae-testing` → `ae.testing` (sub-namespaces per module and `ae.testing.bin.*`) | Complete | Conformance ratchet, Test262/WPT DOM/WASM/HTML5lib/URL/selector/perf/repeatability/oracle/IPC-fuzz/startup/idlharness harnesses and CLI runners. Fixture slices under `testdata/`; deterministic single-thread runners; arena VM host-DOM/WASM replay gaps reported as honest ERROR/UNSUPPORTED; WAT thread spawning reports Unsupported. See `crates/ae-testing/PORT_STATUS.md`. |
| `ae-text` | `ae-text` → `ae.text` | Complete | Face parser (cmap 4/12/14, metrics, simple and composite `glyf` outlines, `gvar` outline interpolation and phantom advance deltas, `fvar`/`hvar`/`mvar` deltas, CFF/CFF2 charstrings with INDEX/DICT/FDSelect/subroutines/blends), bidi UAX #9, line breaking UAX #14 (Unicode 16 default LB rules with CSS `line-break`/`word-break`), grapheme clusters, GSUB types 1–6/8 + extension 7, GPOS types 1–8 + extension 9 (reverse chaining, cursive, mark-to-ligature, contextual/chaining, feature variations, VariationIndex/device adjustments, lookup flags), builtin fonts, filesystem font discovery. No AAT/color-font tables; macOS discovery scans font directories by filename rather than CoreText; 163 tests. |
| `ae-url` | `ae-url` → `ae.url` | Complete | WHATWG URL parser/setters, host/IPv4/IPv6, IDNA/UTS46, Punycode, PSL, origins, `URLSearchParams`. Embedded Unicode 18.0 IDNA/NFC tables and latest PSL (10,637 rules); full embedded corpora: 2,675 IdnaTestV2 rows, 976 urltestdata rows, percent-encoding rows, and 93 toascii rows; 68 tests. |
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
| `fuzz` | `fuzz/` → `fuzz` | Complete | Port of the Rust fuzz targets: `css_parse`, `html_parse`, `ipc_schema_decode`, `js_parse`, `url_parse`, `wasm_decode`, and `jit_diff` differential harness. 31 tests including 7 seed-parameterized property/fuzz targets; `blood test fuzz --fuzz 8` runs those 7 targets for 8 cases each (24 non-seeded tests skip in fuzz mode). Mirrors invariants/totality locally; the Rust libFuzzer workspace remains authoritative. See [`../fuzz/README.md`](../fuzz/README.md). |

## Layout notes

- `workspace.blood` lists members `["crates/*", "devtools-ui", "xtask", "bindings", "fuzz"]` and pins toolchain `"0.0.26"`.
- Each crate's public API is flat within its package namespace. Blood has no
  per-file module paths, so Rust module-private helpers carry module prefixes
  (for example `block_layout_block` in `ae.layout`) and crate-root re-exports
  are replaced by direct qualified names.
- Eleven packages carry `PORT_STATUS.md`: `ae-devtools`, `ae-embed`,
  `ae-embed-ffi`, `ae-gpu`, `ae-jit`, `ae-js-vm`, `ae-net`, `ae-runtime`,
  `ae-shell`, `ae-shell-headless`, `ae-testing`.
- `ae-gpu` documents its native-driver FFI boundary in
  `crates/ae-gpu/metal/ffi.blood`, `crates/ae-gpu/metal/native.blood`,
  `crates/ae-gpu/metal_bridge.c`, and `crates/ae-gpu/vulkan/mod.blood`.
- Total Blood source in this tree: 887 `.blood` files, 674,898 lines including
  tests, generated tables, embedded corpora, and fixture data.
