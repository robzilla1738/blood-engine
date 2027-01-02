# Blood Engine

Blood Engine is an experimental web browser engine written in
[Blood](https://blood-lang.org) **0.0.30** — a clean-room port of
**Aux Engine** (targeting upstream commit `80d9660b`, Dec 24, 2026).

Every line of engine, browser, build, fuzz, and test code we own is written in
Blood (zero owned C, C++, Objective-C, Rust, Python, or shell sources, enforced
in CI by `xtask purity-check`; `bindings/c/aux_engine.h` is the sole documented
external C ABI header). Blood Engine still calls **operating system native
libraries** directly through Blood FFI: AppKit, Metal, CoreText,
CoreFoundation, Security, libc, and `libvulkan`.

> **Security warning:** Blood Engine's TLS and cryptography implementations are
> **unaudited**. Do not enter real passwords, accounts, or payment information
> in this browser, and do not expose it to untrusted sites with sensitive data.
> Read [docs/SECURITY.md](docs/SECURITY.md) before browsing untrusted input.

> **Experimental pre-alpha:** Blood Engine is built for research, development,
> and conformance work. It is not production software.

## Screenshots

Local fixture renders from the macOS release app (`1000×700` content points,
2× Retina capture; see [`evidence/window-design/README.md`](evidence/window-design/README.md)):

| Light theme | Dark theme |
| --- | --- |
| ![Blood Engine light theme window](evidence/window-design/light.png) | ![Blood Engine dark theme window](evidence/window-design/dark.png) |

## What works today

- **HTML, CSS, layout, and paint:** HTML5/XML parsing, CSS cascade/selectors/
  `@scope`/custom properties, flex/grid/inline/block layout, stacking contexts,
  SVG rendering, XPath/XSLT, and accessibility tree computation (static WPT
  corpus).
- **JavaScript and WebAssembly:** Arena VM (`ae-js-vm`) with automatic
  mark-and-sweep GC, promises/async/generators, modules, typed arrays, classes,
  `Proxy`/`Reflect`, streams/`Headers`/`Request`/`Response`, Canvas2D,
  WebAssembly, and guarded-region/OSR interpreter hooks. Strict W^X native JIT
  publication and execution (`ae-codegen`/`ae-jit`) are verified on macOS
  arm64 (`MAP_JIT` + `pthread_jit_write_protect_np`) and Linux x86-64
  (`mprotect` RW→RX).
- **Networking and storage:** HTTP/1.1, HTTP/2, clean-room TLS 1.3, QUIC/HTTP-3
  models, DNS/SVCB/Happy Eyeballs v3, disk cache, cookie jar, Brotli
  `Content-Encoding: br`, and IndexedDB/localStorage with an optional forked OS
  storage child process.
- **Graphics, text, codecs, and PDF:** Native Metal on macOS arm64 and native
  Vulkan 1.3 on Linux (verified on lavapipe software Vulkan), CPU rasterizer
  with analytic AA, WOFF1/WOFF2+Brotli, COLRv1/CBDT/EBDT fonts, PNG/APNG, JPEG,
  GIF, BMP, ICO, WebP, **AVIF/AV1**, **JPEG XL**, and PDF rendering with
  **JPXDecode**, **JBIG2Decode**, and **R2–R6 encryption**.
- **Desktop shell, headless CLI, and embedding:** macOS AppKit window with
  tab strip, light/dark chrome, Retina backing scale, `NSTextInputClient`, and
  sandboxed renderer IPC; headless CLI (`cli.headless.main`) for eval, PNG
  rendering, JSON-RPC `serve`, and WebDriver; C ABI library (`ae.embed.ffi`
  with [`bindings/c/aux_engine.h`](bindings/c/aux_engine.h)).

## What does not work yet (or has limits)

- **Unaudited TLS/crypto:** Clean-room TLS 1.3, QUIC, and crypto have not been
  externally audited; QUIC/HTTP-3/DNS have no external interop testing yet.
- **No full browser or `80d9660b` parity:** Full Test262 tier 0 currently has
  known failures (see results below); tiers 1–3 are only measured on the
  selected 9-suite scope. WPT coverage outside `css-color`/`css-display`/
  `css-nesting`/`css-shadow` is partial.
- **Interpreter-default JS execution:** `ae-js-vm` defaults to the tier-0
  interpreter while full tier 1–3 native JIT integration is still landing.
  Workers are cooperative in-process; WebSocket lacks bundled TCP; same-eval
  mutation-then-layout reads and some Intl/Temporal/DOM corners remain open.
- **Platform and GPU limits:** The live window (`ae-appkit`) is macOS-only
  (Linux Wayland windowing is planned/unverified on live hardware). Linux
  Vulkan is only tested on software lavapipe; no physical GPU has been
  exercised. Linux seccomp/Landlock sandboxing is opt-in and not enabled by
  default. Keychain integration is macOS-only.
- **Networking and rendering gaps:** No `mio`/OS reactor thread or mid-socket
  in-flight cancellation; Basic-only HTTP proxy auth; no PAC evaluation; no
  DNSSEC/system resolver integration. 60 upstream `ae-shell` test functions
  remain unported.

See [docs/PARITY.md](docs/PARITY.md) and each crate's `PORT_STATUS.md` for
per-crate details.

## Build and test

Prerequisites: **Blood 0.0.30** (pinned in [`workspace.blood`](workspace.blood))
on macOS arm64 or Linux (x86-64 or arm64). On Linux, install `clang`,
`libvulkan1`, `mesa-vulkan-drivers`, and `time` (used by `xtask perf-gate` for
peak RSS measurement).

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood --version          # expect blood 0.0.30

# Check, test, and lint the workspace
blood check
blood test --timeout 240
blood test fuzz --fuzz 8
blood lint

# Pure-Blood verification gates
blood run xtask -- purity-check
blood run xtask -- fuzz-coverage
blood run xtask -- perf-gate --enforce
blood run xtask -- status

# Build headless CLI and renderer binaries
blood build cli.headless.main --release -o target/release/ae-shell-headless
blood build ae.renderer.main --release -o target/release/ae-renderer

# Package a release bundle + sibling SHA-256 manifest (.sha256)
blood run xtask -- package macos --release   # -> dist/Blood Engine.app (+ .sha256)
blood run xtask -- package linux --release   # -> dist/blood-engine-linux (+ .sha256)
```

No Cargo, rustc, Node.js, or pnpm toolchain is required to build, test, or
package Blood Engine.

## Latest results

<!-- RESULTS_TABLE_START -->
Generated by `xtask results-table` · Commit: `c3ae449` · Date: 2027-01-02

| Check | Result | Details |
| --- | --- | --- |
| Test262 (tier 0) | 42427/52336 passed | failed=9908, harness_errors=1, timeouts=0, crashes=0 (`0c69d1332`, 2027-01-02) |

| Perf Gate Metric (macos) | Median / Peak |
| --- | --- |
| Render (1280×720 HTML→PNG) | 200.178958 ms |
| JS eval (50k loop + object) | 82.766292 ms |
| Raster (1280×720 gradients + SVG) | 91.689375 ms |
| Peak RSS | 52936704 bytes |
<!-- RESULTS_TABLE_END -->

## Documentation

| Document | Purpose |
| --- | --- |
| [docs/BUILDING.md](docs/BUILDING.md) | Toolchain install, buildable entry points, C ABI artifacts |
| [docs/TESTING.md](docs/TESTING.md) | Scoped tests, fuzz commands, skips, lint details |
| [docs/SECURITY.md](docs/SECURITY.md) | Security posture, unaudited TLS/crypto caveats, sandbox notes |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Engine pipeline, crate layers, Blood adaptations |
| [docs/PARITY.md](docs/PARITY.md) | Detailed parity and gap report against `80d9660b` |
| [docs/STATUS.md](docs/STATUS.md) | Verification snapshots and test counts |
| [docs/CONFORMANCE_80D9660B.md](docs/CONFORMANCE_80D9660B.md) | Test262 and WPT conformance records and evidence |
| [docs/CRATE_MAP.md](docs/CRATE_MAP.md) | Rust crate → Blood package map (61 packages) |
| [docs/CONVENTIONS.md](docs/CONVENTIONS.md) | Blood idioms, ownership, services, and FFI rules |
| [docs/PORTING.md](docs/PORTING.md) | How to port modules and tests from the Rust reference |
| [docs/PORT_NOTES.md](docs/PORT_NOTES.md) | Parity-wave history, repo layout, and archival notes |
| [docs/RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md) | Release verification checklist |
| [docs/RELEASE_NOTES_PREVIEW.md](docs/RELEASE_NOTES_PREVIEW.md) | Preview release notes (`0.1.0` on Blood `0.0.30`) |
| [`fuzz/README.md`](fuzz/README.md) | Pure-Blood fuzz targets and corpus mapping |
| [CHANGELOG.md](CHANGELOG.md) | Release history |

## License

Blood Engine is licensed under the [MIT License](LICENSE). Bundled standards
tables and test fixtures retain their upstream licenses; see
[THIRD_PARTY.md](THIRD_PARTY.md) (Unicode License v3, WPT BSD-3-Clause,
`encoding_rs` Apache-2.0 OR MIT, Mozilla Public Suffix List MPL-2.0, Brotli
RFC 7932 MIT, Test262 BSD, html5lib MIT, and `crates/objc/block.blood` MIT).
