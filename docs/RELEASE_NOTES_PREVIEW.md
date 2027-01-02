# Blood Engine 0.1.0 — Preview Release Notes

**Draft preview notes** · Toolchain: **Blood 0.0.30** · Parity target: Aux
Engine `80d9660b` (Dec 24, 2026).

> **Experimental, pre-alpha software.** Blood Engine's TLS and cryptography
> implementations are **unaudited**. Do not enter real passwords, accounts, or
> payment information, and do not expose it to untrusted sites with sensitive
> data. Read [SECURITY.md](SECURITY.md) before use.

## Highlights

- **100% pure Blood engine, browser, build, fuzz, and tests:** Zero owned C,
  C++, Objective-C, Rust, Python, or shell sources anywhere in the repository
  (enforced in CI by `xtask purity-check`; `bindings/c/aux_engine.h` is the
  sole documented external C ABI header). Operating system native libraries
  (AppKit, Metal, CoreText, CoreFoundation, Security, libc, and `libvulkan`)
  are called directly through Blood FFI.
- **Native strict W^X JIT (`ae-codegen`, `ae-jit`, `ae-jit-masm`):** Pure-Blood
  executable code allocation, publication, and invocation via `CFn`/`@indirect`
  — `MAP_JIT` + `pthread_jit_write_protect_np` + `sys_icache_invalidate` on
  macOS arm64, and `mprotect` RW→RX on Linux x86-64 and arm64 (never writable
  and executable simultaneously). Live native execution verified on macOS arm64
  and Linux x86-64.
- **Pure-Blood media and PDF decoders:**
  - `ae-codec`: AVIF/AV1 (`ISO/IEC 23008-12`) and JPEG XL Modular & VarDCT
    (`ISO/IEC 18181-1` Annexes D–K), alongside PNG/APNG, JPEG, GIF, BMP, ICO,
    WebP, Exif, and RFC 7932 Brotli.
  - `ae-pdf`: JPXDecode (`ISO/IEC 15444-1`), JBIG2Decode (`ISO/IEC 14492`), and
    Standard Security Handler R2–R6 encryption (`ISO 32000-1/2`).
- **Desktop shell and packaging:** macOS AppKit single-row light/dark window
  chrome, Retina rendering, `NSTextInputClient`, and sandboxed renderer IPC.
  `xtask package macos|linux --release` builds distributable bundles and emits
  a sibling `sha256sum -c`-compatible `.sha256` manifest generated in pure
  Blood (`std.crypto.sha256`).
- **Updated C ABI header (`bindings/c/aux_engine.h`):** Regenerated against
  `blood build ae.embed.ffi --emit cdylib --emit-header` — adds
  `aux_engine_contract_version` (`3`), `aux_engine_host_roundtrip`,
  `AUX_ENGINE_CONTRACT_ERROR` (`6`), `uint64_t *out_len` alignment, pointer
  aliasing contract notes, and embedding runtime symbols while keeping
  `AUX_ENGINE_ABI_VERSION` at `1`.
- **CI gates (`xtask`):**
  - `xtask purity-check` — enforces zero owned non-Blood sources and zero
    `c_sources`.
  - `xtask fuzz-coverage` — enforces full fuzz registry coverage across
    workspace parser crates.
  - `xtask perf-gate --enforce` — measures median release render, JS eval, and
    raster latency plus peak RSS against explicit ceilings (`blood-engine/perf-gate/1`).
  - `xtask results-table` — generates Markdown result tables directly from JSON
    receipts with commit SHA and UTC date.

## Known limitations and open gaps

- **Security:** TLS 1.3, QUIC, and cryptographic primitives are unaudited; no
  external interop testing exists yet for QUIC/HTTP-3/DNS.
- **Conformance:** Full Test262 tier 0 on the last full sweep (`0c69d1332`)
  recorded `42,427/52,336` passed (`9,908` failed, `1` harness error, `0`
  timeouts/crashes); full tiers 1–3 are not yet run outside the 9-suite scope.
  WPT suites outside `css-color`/`css-display`/`css-nesting`/`css-shadow` are
  partial, and `css-display/run-in/run-in-replaced-001.xht` matches upstream's
  failure.
- **JS VM and native JIT integration:** `ae-js-vm` still defaults to tier-0
  interpretation; full tier 1–3 native JIT wiring is in progress. Workers are
  in-process cooperative; WebSocket lacks bundled TCP.
- **Platform coverage:** The live window (`ae-appkit`) and Keychain bridge are
  macOS-only. Linux Vulkan has only been exercised on software lavapipe (no
  physical GPU tested). Linux seccomp/Landlock sandboxing is opt-in.
  Packaging on Linux is covered by unit tests; live Linux release bundle
  testing remains to be executed on a Linux runner.
- **Bindings model:** `bindings/lib.blood` still models the original 2-symbol
  C ABI (`aux_engine_abi_version`, `aux_engine_eval`); `bindings/c/aux_engine.h`
  reflects all 4 exported symbols.
- **Lint cleanup:** Workspace-wide lint reduction is still in progress; see
  [STATUS.md](STATUS.md) and the generated table in [`../README.md`](../README.md).

## Packaging and verification

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --timeout 240
blood run xtask -- purity-check
blood run xtask -- fuzz-coverage
blood run xtask -- perf-gate --enforce
blood run xtask -- package macos --release   # outputs dist/Blood Engine.app + .sha256
blood run xtask -- package linux --release   # outputs dist/blood-engine-linux + .sha256
```

Third-party data and test-fixture notices are listed in
[`../THIRD_PARTY.md`](../THIRD_PARTY.md). Blood Engine itself is licensed under
the [MIT License](../LICENSE).
