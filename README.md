# Blood Engine

Blood Engine is the [Blood](https://blood-lang.org) edition of **Aux Engine**:
a parallel, from-scratch port of the 54-crate Aux Engine workspace into Blood
0.0.26. The Rust workspace at the repository root remains the reference
implementation and is not modified by this tree.

> **Experimental, pre-alpha.** Blood Engine is a source-level port intended for
> development and conformance work. It is not production software. Read
> [docs/SECURITY.md](docs/SECURITY.md) before running untrusted input.

## At a glance

- **Crates:** 54 of 54 Rust workspace crates have Blood packages under
  `crates/<crate-name>/`; **53 are complete** and **`ae-js-vm` is partial**
  (core arena interpreter and major pure modules implemented; remaining gaps
  are documented in
  [`crates/ae-js-vm/PORT_STATUS.md`](crates/ae-js-vm/PORT_STATUS.md)).
- **Ancillary packages:** `xtask`, `bindings`, and `devtools-ui` are ported and
  tested.
- **Toolchain:** Blood **0.0.26**, pinned in [`workspace.blood`](workspace.blood).
- **Verification snapshot (2026-12-29, macOS arm64):**
  - `blood check` — clean (`ok: check`)
  - `blood test` — **3,815 picked / 3,815 passed**, 0 failed, 0 refused,
    3 intentional skips
  - `blood lint` — 0 errors, 2,522 warnings, 2,469 advice findings (deferred
    style debt; see [docs/TESTING.md](docs/TESTING.md#lint-status))

Exact counts for a local run may differ with caching; see
[docs/STATUS.md](docs/STATUS.md) for how the snapshot was taken.

## Quick start

```sh
export PATH="$HOME/.blood/bin:$PATH"
cd blood-engine
blood check
blood test
blood lint
```

`blood check`, `blood test`, and `blood lint` operate on the Blood workspace in
`blood-engine/`; no Rust build is required for the Blood tree. See
[docs/BUILDING.md](docs/BUILDING.md) for installing the toolchain and
[docs/TESTING.md](docs/TESTING.md) for scoped commands.

## Relationship to the Rust reference

- The Rust tree (`../crates/`, `../xtask/`, `../bindings/`, `../devtools-ui/`)
  is the behavioural reference. It is unchanged by Blood Engine.
- Each Blood package mirrors one Rust crate: package name = Rust crate name,
  namespace = crate name with `-` replaced by `.` (for example `ae-net` → package
  `ae-net`, namespace `ae.net`). A few packages add sub-namespaces that mirror
  Rust modules (for example `ae.testing.wpt_dom`).
- Rust source files map to same-named `.blood` files (or directories when a
  module has children). Public API names, constants, error variants, and unit
  tests are ported with the same semantics where Blood 0.0.26 allows it.
- Blood has no `unsafe`, no `usize`-as-index convention, no destructors, and no
  trait objects. Ports use Blood idioms: `std.Show` for `Display`, `Result` and
  `fails` for errors and panics, explicit `Root.release`/`close` for linear
  resources, and service rows for host I/O. See
  [docs/CONVENTIONS.md](docs/CONVENTIONS.md).

## Layout

```text
blood-engine/
├── workspace.blood          # Workspace members and toolchain pin (0.0.26)
├── crates/<ae-*>/           # 54 Blood packages mirroring ../crates/
│   ├── package.blood        # Package name, version, deps, optional ffi block
│   ├── *.blood              # Source and tests mirroring the Rust module tree
│   ├── testdata/            # Vendored fixture slices where needed
│   └── PORT_STATUS.md       # Adaptation and gap notes where non-trivial
├── xtask/                   # Blood port of the Rust xtask crate
├── bindings/                # Blood model of the root language bindings
├── devtools-ui/             # Blood port of devtools-ui/accessibility-panel.ts
├── docs/                    # This documentation set
├── CHANGELOG.md
└── LICENSE                  # MIT (copy of the repository-root LICENSE)
```

There are 820 `.blood` files totalling roughly 585,000 lines (source, tests,
and generated data tables), plus vendored fixture slices under package
`testdata/` directories. The `.gitignore` excludes `/target`, `/.blood`,
`*.swp`, and `.DS_Store`.

## Documentation

| Document | Contents |
| --- | --- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Engine pipeline, crate layers, Blood adaptations (arena VM, software GPU HAL, FFI bridges, clean-room codecs) |
| [docs/CRATE_MAP.md](docs/CRATE_MAP.md) | All 54 crates and ancillary packages: Rust crate → Blood package/namespace → status and notes |
| [docs/STATUS.md](docs/STATUS.md) | Current verification snapshot, complete vs. partial coverage, how status is tracked |
| [docs/PARITY.md](docs/PARITY.md) | Detailed parity and gap report per area, including `ae-js-vm` gaps, transport limits, and clean-room implementations |
| [docs/BUILDING.md](docs/BUILDING.md) | Installing Blood 0.0.26, PATH, package layout, commands |
| [docs/TESTING.md](docs/TESTING.md) | Test commands, scoped runs, skips, conventions, fixtures, lint status |
| [docs/PORTING.md](docs/PORTING.md) | Workflow for porting Rust modules and tests into Blood |
| [docs/CONVENTIONS.md](docs/CONVENTIONS.md) | Blood 0.0.26 idioms and traps, ownership, services, FFI, namespace mapping |
| [docs/SECURITY.md](docs/SECURITY.md) | Experimental security posture, crypto and sandbox caveats, FFI notes |
| [CHANGELOG.md](CHANGELOG.md) | Release history (initial 0.1.0) |
| [`../SPEC.md`](../SPEC.md), [`../README.md`](../README.md), [`../docs/STATUS.md`](../docs/STATUS.md) | Rust reference specification, overview, and status |
| [`../SECURITY.md`](../SECURITY.md) | Rust reference security policy |

## Status summary and documented gaps

53 crates and all three ancillary packages are classed **complete**: their
public APIs, module coverage, and ported test suites exist and pass. "Complete"
describes port scope relative to the Rust reference crate, not conformance of
the overall engine against browsers. The port keeps the reference's own
documented limits. Key differences and gaps are:

- **`ae-js-vm` is partial.** The arena interpreter implements core values,
  symbols, collections, typed arrays/`ArrayBuffer`/`DataView`/`Atomics`,
  classes, RegExp extensions, `TextEncoder`/`TextDecoder`, `structuredClone`,
  `URL`/`URLSearchParams`, `AbortController`/`AbortSignal`, in-memory Web
  Storage, console capture, basic Promises, `Intl.Locale`/`Intl.PluralRules`,
  and `crypto.subtle` digest + HMAC. It lacks generators/async continuations,
  `Proxy`/`Reflect`, full modules/dynamic import, the WebAssembly JS API, full
  WebCrypto, full Intl/Temporal, DOM/window/document wrappers and event
  dispatch, fetch/streams/Blob, Web Animations, and moving-GC/JIT semantics.
  See [docs/PARITY.md](docs/PARITY.md#ae-js-vm-the-partial-crate) for the full
  list.
- **`ae-gpu` is a software backend.** The safe HAL and validation are complete,
  but the `Metal` and `Vulkan` modules execute over the pure-Blood software
  core in `software.blood` over `ae-shader` IR. Native Metal/Vulkan driver FFI
  is an explicit gap (documented in `crates/ae-gpu/metal/ffi.blood`).
- **`ae-net` transport gaps.** TLS is a clean-room control-plane handshake
  (ALPN/SNI/certificate decision policy) with no record encryption or X.509
  chain validation; QUIC is an in-memory driver model; encrypted DNS
  transports are absent and only plaintext DNS resolution exists.
- **`ae-appkit` uses a C/Objective-C FFI bridge.** `appkit_bridge.c` is the safe
  FFI shim for live AppKit window calls on macOS; `ae-sandbox` uses a small
  audited FFI surface (`sandbox_init`, `prctl`, descriptor inheritance) whose
  Linux enforcement is limited to `PR_SET_NO_NEW_PRIVS`. See
  [docs/SECURITY.md](docs/SECURITY.md).
- **Clean-room data and codecs.** `ae-text`, `ae-regex`, `ae-url`,
  `ae-encoding`, `ae-codec`, `ae-storage`, `ae-pdf`, and `ae-shader` replace
  external Rust crates with generated tables and pure-Blood implementations.
  Known limits include partial multibyte decoders, Unicode 16 IDNA/NFC tables vs.
  Unicode 17 regex tables, HTML5 outline/shaping subset limits, and WebP lossy
  approximations. Details are in [docs/PARITY.md](docs/PARITY.md).
- **Host/VM integration.** `ae-runtime`, `ae-embed`, `ae-shell`,
  `ae-shell-headless`, `ae-testing`, and `ae-devtools` implement host-side DOM,
  storage, and snapshot APIs, but the arena VM does not retain installed host
  traits or install DOM/platform globals. Their `PORT_STATUS.md` files record
  the exact adaptations and unported script-driven tests.
- **Lint debt.** `blood lint` reports 0 errors but 4,991 warnings/advice
  findings, mostly `needless_clone`, `clone_in_loop`, `manual_for_else`, and
  adapted test code. The cleanup pass is deferred.

## License

Blood Engine is licensed under the [MIT License](LICENSE), copied from the
repository-root [`LICENSE`](../LICENSE). Bundled data tables and fixtures retain
their upstream terms; see the root
[`THIRD_PARTY.md`](../THIRD_PARTY.md), including the Unicode license and the
html5lib/WPT notices.

The Rust reference implementation is also MIT licensed; its security policy is
in [`../SECURITY.md`](../SECURITY.md).
