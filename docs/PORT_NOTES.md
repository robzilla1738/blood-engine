# Porting & Parity-Wave Notes

Internal historical notes moved out of the top-level [`README.md`](../README.md)
so the README stays focused on human readers and contributors.

## Relationship to the Rust reference

- The upstream Rust tree (`crates/`, `xtask/`, `bindings/`, `devtools-ui/`,
  `fuzz/`) is the behavioral reference at parity target **`80d9660b`
  (Dec 24, 2026)** (the port started from `47e5ce48` on Dec 14, 2026; 730
  upstream commits followed). It is untouched by Blood Engine changes.
- Each Blood package mirrors one Rust crate: package name equals the Rust crate
  name, and the Blood namespace replaces `-` with `.` (for example `ae-net` →
  package `ae-net`, namespace `ae.net`). `fuzz` uses one flat `fuzz` namespace.
- Blood has no `unsafe` in application code (only explicit `std.Unsafe` where
  required at narrow FFI/JIT boundaries), no `usize`-as-index convention, no
  destructors, and no trait objects. Ports use `std.Show` for `Display`,
  `Result`/`fails` for errors and panics, explicit `release`/`close` for linear
  resources, and service rows for host I/O. See
  [CONVENTIONS.md](CONVENTIONS.md) for idioms and traps.

## Parity waves summary (T149–T278)

Historical notes from the T149–T243 parity wave, wave-2 gap closures
(T245–T278), and subsequent Blood `0.0.30` tracks (exact per-crate state lives
in each package's `PORT_STATUS.md`, [PARITY.md](PARITY.md),
[STATUS.md](STATUS.md), and [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md)):

- **New crates:** `ae-idl` (interface compiler, parser, validator, codegens,
  CLI) and `ae-page` (render, load, paint, layout, frames, settle, progressive
  loading, color glyphs v0, phase trace).
- **JavaScript runtime and JIT:** `ae-js-vm` adds XHR, Canvas2D,
  OffscreenCanvas, DOMMatrix, Performance, MessageChannel, requestIdleCallback,
  FontFace, XPath/XSLTProcessor, IndexedDB JS bindings, module Workers,
  mark-and-sweep GC with automatic allocation-debt collection at safepoints
  (including nested heap-frame calls), system-entropy-seeded CSPRNGs, CSSOM
  View, and guarded-region/loop-OSR hooks. `ae-codegen`/`ae-jit`/`ae-jit-masm`
  implement arm64/x86-64 assemblers, CFG IR, stack maps, deopt points, safe
  emulator, and pure-Blood strict W^X native code publication and execution
  (`MAP_JIT` + `pthread_jit_write_protect_np` + `sys_icache_invalidate` on
  macOS arm64; `mprotect` RW→RX on Linux x86-64 and arm64).
- **Networking:** `ae-net` adds clean-room TLS 1.3, protected QUIC, HTTP/3,
  SVCB/HTTPS DNS, Happy Eyeballs v3, CT/CRLite, ECH/client-cert models,
  two-tier disk cache, cookie persistence, No-Vary-Search, stale-if-error/SWR,
  Brotli `Content-Encoding: br`, and per-hop fetch timing spans. All
  cryptography and TLS remain unaudited.
- **Graphics, text, codecs, and PDF:** `ae-gpu` routes portable `Device` to
  native Metal on macOS arm64 (IOSurface, `MTLSharedEvent`, R20a raster core)
  and native Vulkan 1.3 on Linux (verified on lavapipe software Vulkan).
  `ae-raster` adds compact formats, analytic AA, SVG coverage, and
  `HybridRasterizer`. `ae-text` adds COLRv1 variation deltas, EBDT/CBDT
  bitmaps, WOFF1/WOFF2+Brotli, composite PNG glyphs, and zero-copy TTC scan.
  `ae-codec` adds PNG/APNG, JPEG (baseline/progressive/lossless/CMYK), GIF,
  BMP, ICO, WebP, Exif, RFC 7932 Brotli, plus pure-Blood AVIF/AV1 and JPEG XL
  (`ISO/IEC 18181-1` Modular & VarDCT). `ae-pdf` adds software rendering,
  soft masks, shadings, patterns, CMaps/Type0, DCT/CCITT, plus pure-Blood
  JPXDecode (`ISO/IEC 15444-1`), JBIG2Decode (`ISO/IEC 14492`), and Standard
  Security Handler R2–R6 encryption (`ISO 32000-1/2`).
- **Rendering, IPC, sandbox, and shells:** Typed `PropertyId` storage across
  style/layout/paint/render-tree/runtime/js-vm/page/shell; POSIX SHM, `memfd`
  seals, `SCM_RIGHTS`, forked OS storage child, and opt-in seccomp/Landlock
  (`ae-ipc`, `ae-kernel`, `ae-sandbox`); macOS single-row light/dark window
  chrome, Retina rendering, `NSTextInputClient`, and address-bar search
  (`ae-shell`, `ae-appkit`); WebDriver Classic/BiDi (`ae-devtools`);
  `xtask package` pure-Blood macOS `.app` and Linux dist bundling with SHA-256
  manifests.
- **Purity and tooling:** Every engine, browser, build, test, and fuzz file we
  own is pure Blood (zero owned `.c`, `.cpp`, `.m`, `.rs`, `.py`, or `.sh`
  files; sole exempt header is `bindings/c/aux_engine.h`, enforced by
  `xtask purity-check`). `xtask fuzz-coverage`, `xtask perf-gate`, and
  `xtask results-table` replace earlier helper scripts.

## Repository layout

```text
blood-engine/
├── workspace.blood          # Workspace members and toolchain pin (0.0.30)
├── crates/<ae-*>/           # 56 Blood packages mirroring upstream crates/
│   ├── package.blood        # Package manifest (version 0.1.0, deps, allow_ffi)
│   ├── *.blood              # Source and tests mirroring the Rust module tree
│   ├── testdata/            # Vendored fixture slices where needed
│   └── PORT_STATUS.md       # Per-crate adaptation and gap notes
├── cli/                     # Root CLI wrapper for ae-shell-headless (cli.headless.main)
├── fuzz/                    # 88 seeded pure-Blood fuzz targets (registry-checked)
├── xtask/                   # Pure-Blood build/audit/package/perf-gate/results-table CLI
├── bindings/                # Language binding contract + bindings/c/aux_engine.h
├── devtools-ui/             # Accessibility panel model
├── packaging/macos/         # Info.plist and BloodEngine.icns
├── evidence/                # Dated screenshots and conformance receipts
├── docs/                    # Architecture, building, testing, security, parity docs
├── CHANGELOG.md
├── THIRD_PARTY.md
└── LICENSE                  # MIT
```

## Historical snapshot reference

For full dated snapshots (including `0c69d1332` Test262 `42,427/52,336`, WPT
`677/678`, GitHub Actions run `53320817079`, and earlier Blood `0.0.26` lint and
Linux Docker records), see [STATUS.md](STATUS.md),
[CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md), and
[TESTING.md](TESTING.md).
