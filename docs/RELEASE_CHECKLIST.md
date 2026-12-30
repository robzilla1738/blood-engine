# Release Checklist

Blood Engine is the standalone Blood edition of Aux Engine. The current
release identity is **Blood Engine 0.1.0**: every Blood package is version
`0.1.0`, and the workspace pins Blood toolchain **0.0.26** in
[`../workspace.blood`](../workspace.blood). The Rust workspace in the upstream Aux Engine
repository is the untouched reference implementation and has its own versioning.

Use this checklist before tagging or publishing a Blood Engine snapshot. All
commands run from `blood-engine/` with Blood 0.0.26 on `PATH`:

```sh
export PATH="$HOME/.blood/bin:$PATH"
cd blood-engine
```

## 1. Confirm tree identity and scope

- [ ] `blood --version` reports `blood 0.0.26`.
- [ ] [`workspace.blood`](../workspace.blood) lists members `crates/*`,
      `devtools-ui`, `xtask`, `bindings`, and `fuzz`, and pins `0.0.26`.
- [ ] All Blood package manifests are version `0.1.0`:
      `crates/*/package.blood`, `xtask/package.blood`,
      `bindings/package.blood`, `devtools-ui/package.blood`, and
      `fuzz/package.blood`.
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
      three intentional skips listed in [TESTING.md](TESTING.md#intentional-skips-3).
- [ ] `blood test fuzz --fuzz 8` — 20 seeded targets × 8 cases with 56
      non-seeded tests skipped in fuzz mode; see
      [`../fuzz/README.md`](../fuzz/README.md) and
      [TESTING.md](TESTING.md#fuzz-targets).
- [ ] `blood lint --json` — record `count`, `errors`, `warnings`, and `advice`.
      Exit status 1 with `errors=0` is the current expected state (deferred
      warning/advice debt); any lint error blocks release.
- [ ] For any changed package, also run the scoped check/test/lint commands in
      [TESTING.md](TESTING.md#verification-checklist).

## 3. Update documentation and status

- [ ] Refresh the verification snapshot in [`../README.md`](../README.md),
      [STATUS.md](STATUS.md), [BUILDING.md](BUILDING.md), [TESTING.md](TESTING.md),
      [SECURITY.md](SECURITY.md), and [`../CHANGELOG.md`](../CHANGELOG.md) with
      the counts from this run.
- [ ] Update the affected `PORT_STATUS.md` files and the per-crate rows in
      [CRATE_MAP.md](CRATE_MAP.md) and [PARITY.md](PARITY.md) when behavior or
      gaps changed.
- [ ] Confirm [CRATE_MAP.md](CRATE_MAP.md) lists all 54 crates plus `xtask`,
      `bindings`, `devtools-ui`, and `fuzz`.
- [ ] Confirm no documentation links point at the retired directory name or old paths.
- [ ] Run the markdown link/anchor checker described in
      [TESTING.md](TESTING.md#documentation-links); all relative links and
      anchors must resolve.
- [ ] Run the `xtask status` audits (workspace membership, relative links in
      `STATUS.md`/`README.md`, and package-attached numeric test-count claims
      against non-skipped source declarations).

## 4. Release notes

- [ ] Update the `[0.1.0]` section in [`../CHANGELOG.md`](../CHANGELOG.md) with
      added capabilities, changed gaps, and the verified snapshot.
- [ ] Keep the experimental pre-alpha warning and [SECURITY.md](SECURITY.md)
      caveats accurate; do not describe the release as production software or
      browser-conformant.
- [ ] Confirm [`../LICENSE`](../LICENSE) is present and matches the upstream
      Aux Engine license, and third-party fixture notices still point to
      [`../THIRD_PARTY.md`](../THIRD_PARTY.md).
