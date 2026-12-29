# Blood Engine

Blood Engine is the Blood-language edition of Aux Engine.

A parallel, from-scratch Blood-language edition of Aux Engine. The Rust
workspace at the repository root remains the reference implementation and is
not modified by this tree.

## Layout

- `crates/<rust-crate-name>/package.blood` mirrors each of the 54 Rust workspace
  crates (package name = Rust crate name, namespace = crate name with `-` → `.`).
- Rust file `crates/<crate>/src/<file>.rs` maps to
  `blood-engine/crates/<crate>/<file>.blood` (or a folder when a module has children).
- `xtask/`, `bindings/`, and `devtools-ui/` mirror the non-crate workspace assets.
- Public API names, constants, error variants and unit tests are ported with the
  same semantics, using Blood 0.0.26 idioms (no `unsafe`, no `usize`, no GC,
  `std.Show` for Rust `Display`, `Result`/`fails` in place of panics).

## Commands

```sh
export PATH="$HOME/.blood/bin:$PATH"
cd blood-engine
blood check
blood test
blood lint
```

Toolchain: Blood **0.0.26** (latest release; pinned in `workspace.blood`).

## Port status

All 54 Rust workspace crates plus `xtask`, `bindings`, and `devtools-ui` have
Blood packages. 53 crates and all three ancillary packages are complete; the
`ae-js-vm` port is partial (core arena interpreter and major pure modules done,
advanced DOM/Intl/Temporal/WebCrypto/JS-semantics gaps documented in
`crates/ae-js-vm/PORT_STATUS.md`). `ae-shell`, `ae-runtime`, `ae-embed`,
`ae-shell-headless`, `ae-testing`, and `ae-devtools` carry explicit
`PORT_STATUS.md` files recording their Blood/arena-VM adaptations.

Verified in the integrated workspace:
- `blood check`: clean
- `blood test`: 3,815 picked / **3,815 passed**, 0 failed, 0 refused,
  3 intentional skips (manual timing/ignored upstream tests)
- `blood lint`: 0 errors, 2,522 warnings, 2,469 advice findings (deferred debt
  pass; see the swarmgoal final report)

Known internal adaptations documented in packages:
- `ae-gpu` runs a pure-Blood software execution core over `ae-shader` IR; native
  Metal/Vulkan driver FFI is an explicit gap.
- `ae-appkit` provides a C/Objective-C FFI bridge (`appkit_bridge.c`) for live
  AppKit window calls.
- `ae-text`, `ae-regex`, `ae-url`, `ae-encoding`, `ae-storage` include generated
  Unicode/data tables and clean-room codec/crypto implementations instead of
  external Rust crates.
- `ae-js-vm` uses a safe arena representation instead of Rust's NaN-boxed GC
  cells; removed functions cannot be stored as capturing trait objects.
- `ae-webgpu`, `ae-compositor`, `ae-raster`, `ae-paint`, `ae-shell` submit
  through the safe `ae-gpu` HAL and match the CPU reference within test bounds.
