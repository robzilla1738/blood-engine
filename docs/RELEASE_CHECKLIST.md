# Release Checklist

Blood Engine is the standalone Blood edition of Aux Engine. The current
release identity is **Blood Engine 0.1.0**: every Blood package is version
`0.1.0`, and the workspace pins Blood toolchain **0.0.30** in
[`../workspace.blood`](../workspace.blood). The Rust workspace in the upstream Aux Engine
repository is the untouched reference implementation and has its own versioning.

Use this checklist before tagging or publishing a Blood Engine snapshot. All
commands run from `blood-engine/` with Blood 0.0.30 on `PATH`:

```sh
export PATH="$HOME/.blood/bin:$PATH"
cd blood-engine
```

## 1. Confirm tree identity and scope

- [ ] `blood --version` reports `blood 0.0.30`.
- [ ] [`workspace.blood`](../workspace.blood) lists members `crates/*`,
      `devtools-ui`, `xtask`, `bindings`, `fuzz`, and `cli`, and pins `0.0.30`.
- [ ] All Blood package manifests are version `0.1.0`:
      `crates/*/package.blood`, `xtask/package.blood`,
      `bindings/package.blood`, `devtools-ui/package.blood`,
      `fuzz/package.blood`, and `cli/package.blood`.
- [ ] The Rust reference tree in the upstream Aux Engine repository
      (`crates/`, `xtask/`, `bindings/`, `devtools-ui/`) is untouched by Blood
      Engine changes.
- [ ] `git status --short` contains only intended Blood Engine files; generated
      caches (`target/`, `.blood/`) are ignored.

## 2. Run verification

Run the full sequence and record exact outputs:

- [ ] `blood check` — must report `ok: check`.
- [ ] `blood test` — record `picked`, `executed`, `passed`, `failed`, `skipped`,
      and `refused`; expected failed/refused are 0 and the only skips are the
      documented platform/upstream `@skip` declarations listed in
      [TESTING.md](TESTING.md#intentionaldocument-gaps-skips)
      (current snapshot: 8 skips on macOS = 1 manual golden helper each in
      `ae-page` and `ae-shell-headless`, 2 upstream `ae-storage-kv` heavy
      gates, 2 `ae-render-tree` timing harnesses, 1 `ae-style` WPT skip, and
      the Linux-only `ae-gpu` Vulkan test).
- [ ] `blood test fuzz --fuzz 8` — 88 seeded targets × 8 cases with 174
      non-seeded tests skipped in fuzz mode; see
      [`../fuzz/README.md`](../fuzz/README.md) and
      [TESTING.md](TESTING.md#fuzz-targets).
- [ ] `blood lint --json` — record `count`, `errors`, `warnings`, and `advice`.
      Exit status 1 with `errors=0` is the current expected state (current
      snapshot: 2,896 findings — 259 warnings, 2,637 advice on code tree
      `0c69d1332`; no lint config disables); any lint error blocks release.
- [ ] Record the current Linux evidence: final GitHub Actions run
      `53320817079` passed both Linux architecture test jobs (Linux arm64 and
      Linux x86-64) at 6,508/6,508, 0 failed, 57 skipped, 0 refused each;
      historical Docker evidence: fresh Ubuntu 24.04 arm64 wave-2 run passed
      6,445/6,445, 0 failed, 57 skipped, 0 refused, and a prior cloud Linux
      x86_64 VM run passed 6,448/6,448, 0 failed, 57 skipped, 0 refused, as
      recorded in [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md) (active
      Linux verification now runs on GitHub-hosted CI and E2B Linux); the
      earlier pre-wave-2 run was 6,105/6,105 with 125 skips. Earlier x86_64
      Ubuntu 24.04 pre-wave run 4,542 passed
      / 37 macOS-only skips; T141 lavapipe compute and T138 aarch64
      seccomp/Landlock probes. Keep platform-specific skips explicit.
- [ ] For any changed package, also run the scoped check/test/lint commands in
      [TESTING.md](TESTING.md#verification-checklist).

### Buildable entry-point checks (verified/optional)

Verified on 2026-12-30 under Blood 0.0.26 (see
[BUILDING.md](BUILDING.md#buildable-entry-points-and-ffi-artifacts)); include
these when changing CLI/entry/FFI surfaces or publishing binaries:

- [ ] `blood build cli.headless.main -o ae-shell-headless` succeeds; running
      `./ae-shell-headless "1+2"` prints `3`, `render` produces a PNG, and
      `serve` answers JSON-RPC lines.
- [ ] `blood build ae.renderer.main -o ae-renderer` and
      `blood build ae.shell.main -o ae-shell` succeed; `./ae-shell eval "1+2"`
      prints `3`, `./ae-shell replay --surface headless --ipc-worker` runs, and
      `./ae-shell window page.html --timeout-ms 5000` starts a real macOS window
      with the sibling sandboxed renderer.
- [ ] `blood build ae.embed.ffi --emit cdylib --emit-header <header> -o <out>`
      and `blood build ae.embed.ffi --emit staticlib -o <out>` succeed and
      export `aux_engine_abi_version`, `aux_engine_contract_version`,
      `aux_engine_eval`, and `aux_engine_host_roundtrip`; confirm
      [`../bindings/c/aux_engine.h`](../bindings/c/aux_engine.h) matches the
      generated declarations and `AUX_ENGINE_ABI_VERSION` stays `1`.
- [ ] `blood run xtask -- purity-check`, `blood run xtask -- fuzz-coverage`,
      and `blood run xtask -- perf-gate --enforce` pass.
- [ ] `blood run xtask -- package macos --release` (or `linux --release`)
      produces the bundle and sibling `.sha256` manifest.
- [ ] Confirm `blood build ae.shell.headless.main` is still rejected by the
      Blood 0.0.30 non-root `needs` binary-entry restriction and that
      `cli.headless.main` remains the supported headless CLI path.
- [ ] Confirm the public headless render entry points (`render_html`,
      `render_xhtml`, `render_url`, `render_live_document*`) declare
      `std.sys.Threads`, callers/tests provide `std.sys.Threads.Live`, and
      `cli.headless.main` declares both `std.sys.Random` and
      `std.sys.Threads`.

## 3. Update documentation and status

- [ ] Refresh the verification snapshot in [`../README.md`](../README.md),
      [STATUS.md](STATUS.md), [BUILDING.md](BUILDING.md), [TESTING.md](TESTING.md),
      [SECURITY.md](SECURITY.md), and [`../CHANGELOG.md`](../CHANGELOG.md) with
      the counts from this run.
- [ ] Update the affected `PORT_STATUS.md` files and the per-crate rows in
      [CRATE_MAP.md](CRATE_MAP.md) and [PARITY.md](PARITY.md) when behavior or
      gaps changed.
- [ ] Confirm [CRATE_MAP.md](CRATE_MAP.md) lists all 56 crates plus `xtask`,
      `bindings`, `devtools-ui`, `fuzz`, and `cli` (61 entries), and that the
      `PORT_STATUS.md` count (53) and package test counts match source.
- [ ] Confirm no documentation links point at the retired directory name or old paths.
- [ ] Confirm no stale pending-worker notes remain (T149–T278 are merged;
      remaining gaps
      are documented per crate rather than as active workers).
- [ ] Run the markdown link/anchor checker described in
      [TESTING.md](TESTING.md#documentation-links); all relative links and
      anchors must resolve.
- [ ] Run the `xtask status` audits (workspace membership, relative links in
      `STATUS.md`/`README.md`, and package-attached numeric test-count claims
      against non-skipped source declarations).

## 4. Release notes

- [ ] Update the `[0.1.0]` section and 80d9660b parity-wave entry in
      [`../CHANGELOG.md`](../CHANGELOG.md) with added capabilities, changed
      gaps, and the verified snapshot, and refresh the Test262/WPT records
      (including the T265 tier table) in
      [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md).
- [ ] Keep the experimental pre-alpha warning and [SECURITY.md](SECURITY.md)
      caveats accurate; do not describe the release as production software or
      browser-conformant.
- [ ] Confirm [`../LICENSE`](../LICENSE) is present and matches the upstream
      Aux Engine license, and third-party fixture notices still point to
      [`../THIRD_PARTY.md`](../THIRD_PARTY.md).
