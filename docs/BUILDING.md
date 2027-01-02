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
- A POSIX shell and macOS or Linux host. The primary recorded verification
  snapshot is from **macOS arm64** (Darwin) on the code tree at `0c69d1332`. The
  final GitHub Actions run `53320817079` passed all six check/test jobs:
  macOS arm64 6,557/6,557 passed (8 skipped), Linux arm64 and Linux x86-64
  each 6,508/6,508 passed (57 skipped). Historical Linux Docker evidence: the
  last recorded Docker **Ubuntu 24.04 arm64** (native arm64, Blood 0.0.26
  linux-arm64) wave-2 run on the merged tree passed **6,445/6,445,
  0 failed, 57 skipped, 0 refused** (see
  [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md)); the pre-wave-2 tree
  passed **6,105/6,105, 0 failed, 125 skipped, 0 refused** (`blood check` ok),
  and earlier live x86_64 Ubuntu 24.04 evidence (pre-wave) was 4,542 passed /
  0 failed / 37 macOS-only skips / 0 refused, with live lavapipe Vulkan
  compute and aarch64 seccomp/Landlock probes. Many live Linux features remain
  unverified. The `ae-appkit` live window path and the native `ae-gpu` Metal
  backend are macOS-only.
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
    members: ["crates/*", "devtools-ui", "xtask", "bindings", "fuzz", "cli"]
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

Expected results for the recorded 0.0.26 snapshot (code tree at
`0c69d1332`):

| Command | Result |
| --- | --- |
| `blood check` | `ok: check` |
| `blood test --timeout 300` | `ok listed=0 picked=6557 executed=4827 passed=6557 failed=0 skipped=8 refused=0 cached=1730` (7 `@skip` declarations plus the Linux-only Vulkan test skipped on macOS) |
| `blood test fuzz --fuzz 8` | picked=88 executed=88 passed=88 failed=0 skipped=174 refused=0 — 88 seeded targets × 8 cases; 174 non-seeded tests skipped in fuzz mode |
| `blood lint` | Exit 1 with 0 errors, 259 warnings, 2,637 advice (2,896 findings; not a build failure) |

The 8 macOS skips are documented platform/upstream `@skip` declarations: the
manual golden helpers in `ae-page` and `ae-shell-headless` (1 each), 2
`ae-storage-kv` upstream heavy gates, 2 `ae-render-tree` timing harnesses, 1
`ae-style` WPT relative-specificity residual, and the Linux-only live Vulkan
test (`ae.gpu.live linux vulkan portable device computes via wgsl spirv`)
skipped on macOS because it requires Linux (and the macOS-only
`@target(os: "macos")` tests skipped on Linux). See [TESTING.md](TESTING.md)
for scoped commands, fuzz details, skip list, and lint policy, and
[STATUS.md](STATUS.md) for the full snapshot.

## Workspace and package layout

```text
blood-engine/
├── workspace.blood
├── crates/<ae-*>/package.blood
├── crates/<ae-*>/*.blood
├── crates/<ae-*>/testdata/       # where a package vendors fixtures
├── crates/<ae-*>/PORT_STATUS.md  # 53 packages with adaptation notes
├── fuzz/package.blood            # 88 seeded targets, 262 tests, 82 seed files
├── xtask/package.blood
├── bindings/package.blood
├── devtools-ui/package.blood
└── cli/package.blood             # root CLI entry (cli.headless.main)
    └── headless.blood            # wrapper calling ae.shell.headless.run(args)
```

- **`workspace.blood`** lists members with globs: `crates/*`, `devtools-ui`,
  `xtask`, `bindings`, `fuzz`, and `cli`. It is the only workspace manifest; do
  not look for `Cargo.toml` files in this tree.
- **`package.blood`** declares each package's `name`, `version`, `deps` (and
  `test_deps`), optional `entry` (for `xtask`, `ae-shell`, and `cli`), optional
  batches (used by `fuzz`), and optional `ffi: Ffi` blocks. Examples:
  - `ae-base`: no dependencies.
  - `ae-jit`: depends on `ae-codegen`, `ae-gc`, `ae-js-bytecode`,
    `ae-js-syntax`, `ae-js-vm`.
  - `ae-shell`: includes `Dep { name: "ae-appkit", allow_ffi: true }` and
    `allow_ffi: true` GPU edges, and declares `entry: "ae.shell.main"`.
  - `ae-gpu`: declares the Metal and Vulkan bridge symbols,
    `c_sources: ["metal_bridge.c", "vulkan_bridge.c"]`, macOS `libs`/`frameworks`,
    and Linux `libs: ["dl"]`. Portable `Device` and the explicit native
    `MetalDevice`/`VulkanDevice` APIs carry `needs { MetalFfi, VulkanFfi }`,
    so consuming packages grant
    `Dep { name: "ae-gpu", allow_ffi: true }` and test/`main` roots provide
    `ae.gpu.MetalFfi` and `ae.gpu.VulkanFfi`. Portable `Device` Vulkan routes to
    native `VulkanDevice` on every host with no silent software fallback (typed
    `BackendUnavailable` off Linux/missing `libvulkan.so.1`); the native
    Vulkan bridge is cross-compiled and stub-tested, with live lavapipe compute
    verified on Linux x86_64/aarch64 (no physical GPU; non-coherent paths untested).
    `ae-raster`,
    `ae-compositor`, `ae-webgpu`, and `ae-paint` grant `allow_ffi: true` on
    `ae-gpu`; `ae-shell` grants it on `ae-gpu`, `ae-raster`, `ae-compositor`,
    and `ae-paint`. Portable `Device` Vulkan now routes to native
    `VulkanDevice`/`VulkanFfi` on every host with no silent software fallback
    (typed `BackendUnavailable` off Linux or when `libvulkan.so.1` is missing),
    so `VulkanFfi` is propagated alongside `MetalFfi` through `ae-raster`,
    `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`; their test/`main`
    roots provide both services. The pure-Blood `software.blood` core is
    retained only as a helper module. Native Vulkan graphics/texture/render-pass
    entries remain typed milestone errors matching Rust. T141 live Linux
    verification passed on x86_64 Ubuntu 24.04 lavapipe (in-tree test returns
    `[7, 11, 17, 27]`) and native aarch64 Docker lavapipe compute (returns 42);
    no physical GPU was exercised and non-coherent paths were not forced.
  - `ae-sandbox`: keeps `OsSandbox` and adds opt-in `LinuxSandboxFfi` over
    `sandbox_bridge.c` for seccomp-BPF/Landlock (requires caller
    `allow_ffi: true`, bridge symbols, and `provide { LinuxSandboxFfi }`;
    T138 live aarch64 Docker probes verified seccomp `EPERM` and Landlock
    apply, while x86_64 seccomp was only exercised under qemu emulation).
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
  - `cli`: declares `entry: "cli.headless.main"` and depends on
    `ae-shell-headless`. Blood 0.0.26 rejects a non-root package's `main` as a
    binary entry when it carries `needs` (`ae-shell-headless` is a dependency of
    both `ae-shell` and `ae-testing`, so it cannot be a root entry package).
    `cli/headless.blood` is a thin root wrapper that calls the public
    `ae.shell.headless.run(args)` helper and preserves the stdout/stderr and
    exit-status contract; its `needs` row includes `std.sys.Random` and
    `std.sys.Threads` (the public render entry points require
    `std.sys.Threads` for bounded worker-thread prefetch, with callers
    providing `std.sys.Threads.Live`).
- **Package names equal Rust crate names** (hyphens allowed), while namespaces
  use dots (for example package `ae-render-tree`, namespace `ae.render.tree`).
  Ancillary namespaces are `xtask`, `bindings`, `devtools.ui`, `fuzz`, and
  `cli.headless`.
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

## Buildable entry points and FFI artifacts

Verified on 2026-12-30 under Blood 0.0.26 from `blood-engine/`:

```sh
# Headless renderer/serve CLI (supported entry; ae-shell-headless main is non-root)
blood build cli.headless.main -o ae-shell-headless
./ae-shell-headless "1+2"                    # prints 3
./ae-shell-headless render crates/ae-shell-headless/testdata/pages/inline.html out.png
printf '%s\n' '{"id":1,"expression":"1+2"}' | ./ae-shell-headless serve
# -> {"id":1,"result":"3"} / served 1 requests

# Interactive shell (ae-shell declares entry: "ae.shell.main")
blood build ae.renderer.main -o ae-renderer   # live window renderer child
blood build ae.shell.main -o ae-shell
./ae-shell eval "1+2"                        # prints 3
./ae-shell replay --surface headless --ipc-worker
./ae-shell window page.html --timeout-ms 5000  # real macOS window + sandboxed renderer
./scripts/build-macos-app.sh                 # packages dist/Blood Engine.app with BloodEngine.icns

# C ABI library artifacts (exported aux_engine_abi_version and aux_engine_eval;
# T224 also exports aux_engine_contract_version/aux_engine_host_roundtrip)
blood build ae.embed.ffi --emit cdylib --emit-header aux_engine.h -o libaux_engine.dylib
blood build ae.embed.ffi --emit staticlib -o libaux_engine.a
```

- **`ae.shell.headless.main` is not a buildable binary entry in Blood 0.0.26.**
  `ae-shell-headless` is a dependency of `ae-shell` and `ae-testing`, and a
  non-root package's `main` cannot carry `needs` as a binary entry; `blood build
  ae.shell.headless.main` fails with `service_wiring` ("a non-root package's
  `main` cannot carry `needs` as a binary entry"). Use the root `cli` package's
  `cli.headless.main` entry, which calls public `ae.shell.headless.run(args)`,
  instead.
- **`ae-shell`** now declares `entry: "ae.shell.main"` and can be built directly;
  its `main`/tests provide `AppKitFfi`, `KernelSandbox`, `MetalFfi`, and
  `VulkanFfi` as required.
- **`ae.embed.ffi`** exposes `aux_engine_abi_version` and `aux_engine_eval`
  (plus T224 `aux_engine_contract_version`/`aux_engine_host_roundtrip`) in
  both `cdylib` and `staticlib` outputs; the generated header spells the
  `out_len` pointer as `uint64_t *` and does not yet declare the T224 exports
  (see [PARITY.md](PARITY.md#platform-ffi-and-process-isolation)).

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
  2,896 findings (259 warnings, 2,637 advice) measured on current main at
  `0c69d1332`; exit 1 on findings is Blood's lint behavior; see
  [TESTING.md](TESTING.md#lint-status). Tests and checks are not blocked by
  this. Mechanical `needless_clone`/`unmarked_copy`/`shadowed_param` debt grew
  with the parity wave and is deferred for focused cleanup.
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
  roots, alongside `ae.gpu.VulkanFfi`); other hosts return
  `BackendUnavailable`.
- **Native Vulkan on Linux** — `ae-gpu` ships `VulkanDevice`/`VulkanFfi`
  over `vulkan_bridge.c` (`libvulkan.so.1` dlopen/dlsym; 2,302 lines). It is
  cross-compiled for Linux x86_64/aarch64 and was live-verified for compute on
  lavapipe in T138/T141 (x86_64 Ubuntu 24.04 in-tree test returning
  `[7, 11, 17, 27]`; native aarch64 Docker probe returning 42); Linux was not
  re-run after T207/T188/T235/T238/T255; the wave-2 Linux Docker run passed
  6,445/6,445, including lavapipe; a prior cloud Linux x86_64 VM run later
  passed 6,448/6,448, and final GitHub Actions Linux arm64 and x86-64 runs
  each passed 6,508/6,508 (57 skipped; active Linux verification now uses
  GitHub-hosted CI and E2B Linux). T188 added live macOS Metal IOSurface
  shared surfaces and `MTLSharedEvent` timeline fences (`metal_bridge.c`, 2,462
  lines); T235/T238 added the R20a GPU raster core and `ae-raster` wiring with
  live macOS Metal parity tests. No
  physical GPU was exercised, non-coherent memory paths were not forced, many
  live Linux features remain unverified, and HAL graphics/texture/render-pass
  entries remain typed milestone errors. Callers
  provide `ae.gpu.VulkanFfi` at the root and grant `allow_ffi: true`. Portable
  `Device` on Vulkan routes to native `VulkanDevice` on every host with no
  silent software fallback: Linux creates the native device (missing
  `libvulkan.so.1` maps to typed `BackendUnavailable`) and non-Linux hosts
  return typed `BackendUnavailable`. `Metal` and `Device.new_preferred()` remain
  on the native Metal path. The pure-Blood `software.blood` core is retained
  only as a helper module. Cross-target Blood builds for x86_64/aarch64 Linux
  via zig `BLOOD_CC` wrappers were verified in T138 for `cli`, `ae-shell` with
  C bridges, and a sandbox probe.
- **Opt-in sandbox/keychain/CoreText bridges** — `ae-sandbox`
  (`LinuxSandboxFfi`, seccomp/Landlock; live aarch64 Docker probes verified
  seccomp `EPERM` and Landlock apply in T138), `ae-net` (`KeychainFfi`, macOS),
  and `ae-text` (`CoreTextFfi`, macOS) require caller capability/provide rows
  and FFI symbol lists; only the stub/pure paths run in the committed workspace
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
