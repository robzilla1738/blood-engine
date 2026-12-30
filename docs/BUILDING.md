# Building and Running

Blood Engine 0.1.0 is a standalone Blood workspace (`blood-engine/`). You do
**not** need Cargo, rustc, or a Rust build to check, test, or inspect the Blood
tree. The Rust workspace in the upstream Aux Engine repository is only the
reference implementation and is not modified by Blood Engine; its
[`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) links to this Blood Engine edition and keeps the
Rust build instructions separate.

## Requirements

- **Blood 0.0.26** (pinned in [`../workspace.blood`](../workspace.blood) as
  `toolchain: "0.0.26"`).
- A POSIX shell and macOS or Linux host. The recorded verification snapshot is
  from **macOS arm64** (Darwin); Linux native verification of Blood Engine is
  not claimed by that snapshot. The `ae-appkit` live window path and the native
  `ae-gpu` Metal backend are macOS-only.
- No network access or corpus provisioning is needed for the Blood workspace:
  test fixtures are committed under package `testdata/` directories or embedded
  in `.blood` files (including the full embedded URL/IDNA corpora).
- The Rust reference tools (Cargo/Node/pnpm/cargo-deny and `.corpora`) are only
  needed if you deliberately run `xtask verify` against the Rust workspace; see
  the upstream Aux Engine repository's [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md#verify-changes). They are
  not used by `blood check`, `blood test`, or `blood lint`.

## Install and pin Blood 0.0.26

Install Blood following the instructions at <https://blood-lang.org>, then
ensure the `0.0.26` toolchain is selected and on `PATH`:

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood toolchain install 0.0.26   # if not already installed
blood toolchain list             # inspect installed toolchains
blood toolchain default 0.0.26   # optional: make 0.0.26 the default
blood --version
```

The expected version line starts with:

```text
blood 0.0.26
```

The workspace manifest [`../workspace.blood`](../workspace.blood) pins the same
version for all package commands:

```text
Workspace {
    members: ["crates/*", "devtools-ui", "xtask", "bindings", "fuzz"]
    toolchain: "0.0.26"
}
```

Use `blood toolchain use 0.0.26` inside the workspace if another toolchain is
active. Upgrade only by updating the pin and re-running the full checks. Blood
Engine release identity is tracked in
[RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md): version **0.1.0** for every Blood
package, built with Blood **0.0.26**.

## Quick start

Run all commands from `blood-engine/` (the directory containing
`workspace.blood`):

```sh
export PATH="$HOME/.blood/bin:$PATH"
cd blood-engine
blood check
blood test
blood test fuzz --fuzz 8
blood lint
```

Expected results for the recorded 0.0.26 snapshot:

| Command | Result |
| --- | --- |
| `blood check` | `ok: check` |
| `blood test` | `4,409 passed, 0 failed, 0 refused, 3 skipped` (`picked=4409 executed=4409 passed=4409 failed=0 skipped=3 refused=0`) |
| `blood test fuzz --fuzz 8` | picked=20 executed=20 passed=20 failed=0 skipped=56 refused=0 — 20 seeded targets × 8 cases; 56 non-seeded tests skipped in fuzz mode |
| `blood lint` | Exit 1 with 0 errors, 1,000 warnings, 992 advice (1,992 findings; deferred debt with T115/T116 cleanup in progress, not a build failure) |

See [TESTING.md](TESTING.md) for scoped commands, fuzz details, and the lint
policy, and [STATUS.md](STATUS.md) for the full snapshot.

## Workspace and package layout

```text
blood-engine/
├── workspace.blood
├── crates/<ae-*>/package.blood
├── crates/<ae-*>/*.blood
├── crates/<ae-*>/testdata/       # where a package vendors fixtures
├── crates/<ae-*>/PORT_STATUS.md  # 18 packages with adaptation notes
├── fuzz/package.blood            # 20 seeded targets, 76 tests
├── xtask/package.blood
├── bindings/package.blood
└── devtools-ui/package.blood
```

- **`workspace.blood`** lists members with globs: `crates/*`, `devtools-ui`,
  `xtask`, `bindings`, `fuzz`. It is the only workspace manifest; do not look
  for `Cargo.toml` files in this tree.
- **`package.blood`** declares each package's `name`, `version`, `deps` (and
  `test_deps`), optional `entry` (for `xtask`), optional batches (used by
  `fuzz`), and optional `ffi: Ffi` blocks. Examples:
  - `ae-base`: no dependencies.
  - `ae-jit`: depends on `ae-codegen`, `ae-gc`, `ae-js-bytecode`,
    `ae-js-syntax`, `ae-js-vm`.
  - `ae-shell`: includes `Dep { name: "ae-appkit", allow_ffi: true }` and
    `allow_ffi: true` GPU edges.
  - `ae-gpu`: declares the Metal and Vulkan bridge symbols,
    `c_sources: ["metal_bridge.c", "vulkan_bridge.c"]`, macOS `libs`/`frameworks`,
    and Linux `libs: ["dl"]`. Portable `Device` and the explicit native
    `MetalDevice` APIs carry `needs { MetalFfi }`, so consuming packages grant
    `Dep { name: "ae-gpu", allow_ffi: true }` and test/`main` roots provide
    `ae.gpu.MetalFfi`; the pure-Blood `software.blood` core remains for the
    portable Vulkan path and helper tests. The opt-in Linux Vulkan 1.3 bridge
    (`VulkanFfi`/`VulkanDevice`) is cross-compiled and stub-tested, not wired
    into portable `Device`, and not live-verified on Linux. `ae-raster`,
    `ae-compositor`, `ae-webgpu`, and `ae-paint` grant `allow_ffi: true` on
    `ae-gpu`; `ae-shell` grants it on `ae-gpu`, `ae-raster`, `ae-compositor`,
    and `ae-paint`.
  - `ae-sandbox`: keeps `OsSandbox` and adds opt-in `LinuxSandboxFfi` over
    `sandbox_bridge.c` for seccomp-BPF/Landlock (requires caller
    `allow_ffi: true`, bridge symbols, and `provide { LinuxSandboxFfi }`).
  - `ae-net`: adds opt-in macOS `KeychainFfi` over `keychain_bridge.c`
    (`Security`/`CoreFoundation` frameworks; no workspace `allow_ffi` grant on
    `ae-net` edges).
  - `ae-text`: adds opt-in macOS `CoreTextFfi` over `coretext_bridge.c`
    (`CoreFoundation`/`CoreText` frameworks; pure record codec tests).
  - `ae-appkit`: declares FFI symbols, `c_sources: ["appkit_bridge.c"]`, and
    macOS `libs`/`frameworks`.
  - `ae-embed-ffi`: declares exported `aux_engine_abi_version`,
    `aux_engine_eval` (and test-only `malloc`/`free`).
  - `fuzz`: workspace member with `test_deps` on `ae-testing` and `fuzz`/`tests`
    batches; see [`../fuzz/README.md`](../fuzz/README.md).
  - `xtask`: declares `entry: "xtask.main"`.
- **Package names equal Rust crate names** (hyphens allowed), while namespaces
  use dots (for example package `ae-render-tree`, namespace `ae.render.tree`).
  Ancillary namespaces are `xtask`, `bindings`, `devtools.ui`, and `fuzz`.
- **No build step for generated data.** Unicode tables, CLDR 49 data, spec
  snapshots, embedded corpora, fixtures, and goldens are committed in the tree.
  The Blood toolchain loads them directly during check/test.
- **Ignored paths** in `blood-engine/.gitignore`: `/target`, `/.blood/`, `*.swp`,
  `.DS_Store`.

Useful inspection verbs from `blood --help`:

```sh
blood map                 # workspace tree, module dependencies, outline
blood show <symbol>       # source/signature/callers for one symbol
blood guide packages      # Blood's package/workspace manifest reference
blood guide testing       # test block and blood test flags reference
```

## Verification commands and target forms

From `blood-engine/`:

```sh
blood check                               # whole workspace
blood check crates/ae-js-vm               # one package/path
blood check fuzz                          # fuzz package
blood test                                # whole workspace
blood test crates/ae-runtime              # one package
blood test fuzz                           # fuzz package tests
blood test fuzz --fuzz 8                  # fuzz tests + VM fuzz search
blood test -k "idna"                      # filter test titles by text
blood test --list                         # list selected tests without running
blood lint                                # whole workspace (exit 1 with warnings)
blood lint crates/ae-net                  # one package
blood lint --json                         # machine-readable findings
```

`blood test` accepts `TARGET...` paths and `-k TEXT` (repeatable), `--exact`,
`--list`, `--failed`, `--last`, `--seed`/`--seeds`/`--fuzz`, and other flags from
`blood test --help`. `blood lint` accepts package/file names and `--json`/`--fix`.
Treat paths as relative to `blood-engine/`: tests open fixtures with
workspace-relative paths such as `crates/ae-style/testdata/...`, so running from
outside `blood-engine/` will break fixture lookups.

### What about `xtask`?

`blood-engine/xtask/` is a port of the upstream Aux Engine Rust `xtask` crate and
its unit tests run as part of `blood test`. Its `verify`/`perf` commands invoke
Cargo and Node on the **Rust** workspace (locating the root by walking up to
`security/unsafe-ledger.toml`), and `ledger` scans Rust crate sources. It is not
the Blood Engine verification runner and does not build Blood packages. Use
`blood check`/`blood test`/`blood lint` for Blood Engine.

## Notes and troubleshooting

- **`blood: command not found`** — export `PATH="$HOME/.blood/bin:$PATH"` or add
  it to your shell profile.
- **Wrong toolchain / manifest error** — run `blood --version` and
  `blood toolchain list`; select 0.0.26 with `blood toolchain use 0.0.26`.
- **Fixture-not-found test failures** — ensure the working directory is
  `blood-engine/`, not a parent directory.
- **`blood lint` exits 1** — the workspace currently has 0 lint errors but
  1,992 warnings/advice findings (1,000 warnings, 992 advice) measured on
  current main; focused lint cleanup (T115/T116) is in progress and totals will
  change. Exit 1 on findings is Blood's lint behavior; see
  [TESTING.md](TESTING.md#lint-status). Tests and checks are not blocked by
  this.
- **`blood test` cache counts** — a clean store executes all tests; a warm store
  may report fewer executed and a `cached` count. Passed/failed/skipped totals
  are consistent.
- **Native window on macOS** — `ae-appkit` FFI is enabled only for packages with
  the `allow_ffi: true` edge (`ae-shell` in this workspace) and on macOS builds;
  other hosts return typed unavailable errors rather than pretending a window
  exists.
- **Native Metal on macOS** — `ae-gpu`'s portable `Device` routes its Metal
  backend through the native `MetalDevice` driver in-tree on macOS arm64 when
  `ae.gpu.MetalFfi` is provided. To call it directly, depend on `ae-gpu` with
  `allow_ffi: true` and provide `ae.gpu.MetalFfi` (the workspace does this for
  `ae-raster`/`ae-compositor`/`ae-webgpu`/`ae-paint`/`ae-shell` test and `main`
  roots); other hosts return `BackendUnavailable`.
- **Opt-in native Vulkan on Linux** — `ae-gpu` ships `VulkanDevice`/`VulkanFfi`
  over `vulkan_bridge.c` (`libvulkan.so.1` dlopen/dlsym). It is cross-compiled
  for Linux x86_64/aarch64 but not live-verified; callers provide
  `ae.gpu.VulkanFfi` at the root and grant `allow_ffi: true`. Portable `Device`
  on Vulkan still uses the pure-Blood `software.blood` core.
- **Opt-in sandbox/keychain/CoreText bridges** — `ae-sandbox`
  (`LinuxSandboxFfi`, seccomp/Landlock), `ae-net` (`KeychainFfi`, macOS), and
  `ae-text` (`CoreTextFfi`, macOS) require caller capability/provide rows and
  FFI symbol lists; only the stub/pure paths run in the committed workspace
  tests. See [SECURITY.md](SECURITY.md).
- **Do not add `Cargo.toml`/Rust code to this tree.** Rust files belong to the
  reference workspace in the upstream Aux Engine repository; Blood Engine changes stay in
  `.blood`, `package.blood`, `workspace.blood`, or docs/fixtures.

## Related documents

- [STATUS.md](STATUS.md) — verification results and coverage.
- [TESTING.md](TESTING.md) — testing workflow, fuzz commands, skips, fixtures,
  lint debt.
- [CONVENTIONS.md](CONVENTIONS.md) — Blood 0.0.26 language and package idioms.
- [ARCHITECTURE.md](ARCHITECTURE.md) — engine structure and adaptations.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release identity and checks.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target mapping.
- [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) — upstream Rust reference build instructions.
