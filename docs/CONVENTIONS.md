# Blood 0.0.26 Conventions and Traps

This page collects the Blood 0.0.26 idioms and traps used throughout Blood
Engine 0.1.0 (`blood-engine/`), plus the mapping decisions between Rust and
Blood. Blood Engine pins Blood 0.0.26 in `workspace.blood`; the Rust workspace
in the upstream Aux Engine repository is the reference implementation and is not modified by
Blood Engine changes. The installed
toolchain's own guides are authoritative and worth reading before a port:
`blood guide language`, `blood guide ownership`, `blood guide effects`,
`blood guide packages`, `blood guide testing`, `blood guide ffi`, and
`blood guide traps`.

## Package, file, and namespace mapping

- **One package per Rust crate.** Directory `crates/<crate>/`, manifest
  `package.blood` with `name: "<crate>"` (hyphens allowed) and version `0.1.0`.
- **Namespace = crate name with `-` → `.`.** Examples: `ae-net` → `ae.net`,
  `ae-js-vm` → `ae.js.vm`, `ae-ipc-schema` → `ae.ipc.schema`,
  `ae-render-tree` → `ae.render.tree`, `ae-jit-masm` → `ae.jit.masm`.
  `ae-testing` uses sub-namespaces that mirror Rust modules (`ae.testing.wpt_dom`,
  `ae.testing.bin.wpt_dom_runner`); `ae-storage` uses `ae.storage.crypto`,
  `ae.storage.webauthn`, `ae.storage.fedcm`; `devtools-ui` uses
  `devtools.ui`.
- **Flat namespaces, no imports.** Every file starts with `namespace a.b` and
  uses full paths (`ae.url.Host`, `std.text.eq_ignore_ascii_case`) or `@prelude`
  names (`Vec`, `Option`, `Result`, `Map`, `Eq`). There are no per-file module
  paths. Rust module-private helpers get a module prefix (for example
  `block_layout_block`, `inline_layout_lines`, `flex_layout` in `ae.layout`) to
  avoid collisions.
- **Name collisions.** When two Rust modules export the same flat name, prefix
  one: `ruby_layout`, `ruby_resolve_sides`, `ruby_distribute` (instead of
  `ruby::layout` etc.); `tier3_run` (instead of `tier3::run`); `json_parse` /
  `json_stringify` (free helpers replacing per-file `json::parse`).
- **No crate-root re-exports.** Rust `pub use` re-exports are dropped; callers
  name the defining type directly (for example `ae.gc.GcConfig` not
  `ae_devtools::GcConfig`).
- **Files mirror Rust modules.** `src/foo.rs` → `foo.blood` or `foo/` when the
  module has children; `src/foo/bar.rs` → `foo/bar.blood`; tests follow the
  same layout or use `*_tests.blood` siblings. Every package exposes
  `pub const CRATE_NAME: str = "<crate>"`.
- **Tests.** `test "unique descriptive title" { ... }` blocks; `@skip("reason")`
  above a skipped test; services wrapped with `provide { ... } { ... }`. Inline
  tests are common for small modules, matching Rust `#[cfg(test)]`; larger
  suites use `*_tests.blood`.

## Language idioms and traps

| Topic | Blood 0.0.26 rule | Evidence in this tree |
| --- | --- | --- |
| Bindings | `let` is mutable; there is **no `let mut`** | Nearly every module builds a `let out: Vec<u8> = []` and mutates it |
| Statements | One statement per line; omit `;`; only `//` and `///` comments (no `/* */`) | All `.blood` files; `///` must attach to the next definition |
| Keywords | `region`, `recur`, `test` are keywords | `CellRegion.region` renamed `cell_region` in `ae-gc` |
| Option/enums | Use `.Some(x)` / `.None`; type-qualified when unknown (`Option.Some(x)`); `.Variant` where type is known; no bare `Some(x)` | Throughout `match` and `is` patterns |
| `?` / `??` | `?` propagates `Result`/`fails` (and `Option` in Option-returning functions); `??` defaults a failure or `Option` (right-associative). The port predominantly uses Option-shaped `??` | `Result` returns and `fails` functions everywhere |
| Failures | `fails { E }` with `fail E { .. }`; `try f()`, `try { .. } catch { .. }`; `Result<T, E>` where a value is returned. Error types must satisfy `Discard` (usually a struct/enum) | `ae-devtools.SessionError`, `ae-net.TlsError`, etc. |
| `std.Show` / `std.Default` | Implement `impl std.Show for T { pub fn show(...) }` and `impl std.Default for T`; derive structural traits with `@derive(Copy, Eq, Hash, Ord, Show, Default)` | `TlsError`, `XtaskError`, `CloseReason` etc. |
| Integers | `u8..u64`, `i8..i64`; **no `usize`** — use `u64` for lengths/indices; **no `u128`** — use explicit `(hi, lo)` math where Rust used 128-bit | `ae-gc.satb` multiplies to `(hi, lo)` without `u128` |
| Conversions | No `as`: use `x.to_u64()`, `x.to_u8()`, `x.to_i32()`, `x.to_f64()`; integer conversions wrap on overflow; float conversions clamp (NaN → 0). Clamp/check first via `std.num.clamp`/`std.num.max` | `std.u64.saturating_add`, `to_u64()` throughout |
| Checked arithmetic | `+ - *`, unary `-`, shifts, and division trap on overflow/zero by default; annotate `@overflow(wrap)` when wrapping is intended | `ae-wasm` opcodes use wrapping helpers; `ae-codegen` uses `@overflow(wrap)` where needed |
| Strings | `str` is an owned UTF-8 string (24 bytes, inline for short text); `view str` is a borrowed slice. No `String`; use `str` or `std.bytes.Bytes`. `s.push(t)` appends (no `+`); interpolate with `"$name"` / `"${expr}"`; raw strings `r#"..."#` | `std.text.ascii_lower_str`, `push_bytes`, etc. |
| UTF-8 slicing | `s[a..b]` requires char boundaries; `push_byte` accepts ASCII only. For untrusted bytes collect in `std.bytes.Bytes` then `to_str()?` | `ae-encoding`, URL percent decoding |
| Ownership | Parameters are read borrows by default; `mut x: T` is an exclusive borrow; `move x: T` takes ownership. Repeat `mut`/`move` at call sites (dot receiver `mut` is automatic). `let` locals; move with `match move value`, `for x in move xs` | `fn show(err: T, mut out: str)`; `defer close(move fd)` |
| Views and clones | Prefer `view`, `view_of()`, `get_view`, `get_view_str`, slicing; `.to_owned()`/`.to_vec()` copy a view; `.clone()` duplicates an owner. `Vec.get`/`Map.get` clone; `get_view` borrows | Lint flags `needless_clone` where a copy was unnecessary |
| Struct fields | Struct literals use newline-separated `Field { a: 1, b }` (no commas required); defaults allowed (`x: u64 = 1`); `Row { ..old }` fills the rest | `Define` structs in every crate |
| `match` / `is` | `match` is exhaustive; `if x is .Some(v)`; `let .Some(v) = expr else { continue }`; guards are read-only; no range/slice patterns; `is` binds tighter than `??` | `let .Some(value) = map.shift_remove(key) else { continue }` |
| Loops | `for i in 0..n` / `1..=n`; `for x in vec` borrows, `for x in mut vec` edits, `for x in move vec` consumes. `loop (state...) { continue(...) }`. No guaranteed tail calls — use loops for deep recursion (XPath/XSLT use an explicit stack backstop) | `ae-xslt` uses `STACK_PROTECTION_LIMIT` and cycle detection |
| No `unsafe` | Blood code contains no `unsafe` blocks or raw executable pointers; safe FFI goes through `ffi: Ffi` + `extern service`/`@export` | All 1,491 `.blood` files |
| No `dyn` / trait objects | No `Box<dyn Trait>`, no associated types or generic trait methods. Use generics (`<E: Executor>`), enums of concrete cases (`OpenedLoader`, `RuntimeView`), type parameters with defaults (`Session<B = NoDocument>`), or services with layers | `ae-devtools.Session<B>`, `ae-testing` generic executors |
| No stored capturing closures | Capturing closures go directly into calls; stored callbacks are plain `fn(...) -> ...` pointers | `ae-gpu`/`ae-paint` image resolver is a bare function pointer; perf clock uses `fn() -> f64` |
| No `Rc`/`RefCell`/`Arc` in app code | Own values; `std.hot` generation-tagged boxes for shared mutable state; copyable index/handle tokens with callback accessors; explicit clones where a view cannot cross an API boundary | `RuntimeDomHost` + `DocumentRef`, storage `Partition` handle, style invalidation cells |
| No `Drop` | No destructors. Close/release explicitly: `close(move fd)`, `defer close(move fd)`, `Root.release`, `GcHeap.close`, `Window.release`, `TempDir.close_quiet`; linear types must be consumed | `ae-ipc` channels, `ae-gc` roots, `ae-appkit.Window` |
| Services | Side effects require `needs { ... }` (`std.sys.Fs`, `Net`, `Clock`, `Dns`, `Random`, `Threads`, `Env`, `Process`, `Unix`, `Stdio`, `Host`, plus `std.Unsafe` for raw pointer ops). Tests/roots wire `provide { std.sys.Host } { ... }` / `provide { std.sys.MemFs }`; render entry points needing bounded worker-thread prefetch require `std.sys.Threads` and callers provide `std.sys.Threads.Live`. Pure traits cannot declare services; wrap service-using work in free functions or layers | `ae-shell-headless` file stylesheets use `collect_stylesheets_file`; `ae-kernel.KernelSandbox.Live`/`.InProcess` |
| Entry points | `pub fn main() -> u8` returns process exit status; `std.os.args()` excludes `argv[0]`; `@target(os: "macos")` on OS-specific externs/items. A non-root package's `main` with `needs` cannot be a binary entry in Blood 0.0.26; put `entry` on a root package that calls a public helper | `xtask/main.blood`, `cli/headless.blood` (`cli.headless.main` wraps `ae.shell.headless.run(args)`), `crates/ae-shell/main.blood` (`entry: "ae.shell.main"`) |
| No panics / no `catch_unwind` | Decoders and parsers are total and return structured errors; no `todo!`, `unimplemented!`, or `dbg!`; no unwinding | `ae-testing.ipc_fuzz` classifies structured errors as `Rejected` |
| Collections | `Vec<T>`, `Map<K, V>`, `Set<T>`; Rust `BTreeMap`/`BTreeSet` insertion-order differences are handled by sorting keys explicitly where observable (`ae-specgen` `sorted_key_map`) | `ae-specgen`, `ae-testing` |
| Time and parallel | `Instant`/`Duration` → `std.perf.now_ns()` / `std.time.Duration`; no OS thread pools/scopes in test runners — deterministic input-order runners (`available_parallelism` defaults to 1). Bounded headless prefetch is the exception: it uses dedicated worker threads through an explicit `std.sys.Threads.Live` service and merges results deterministically into the page cache | `ae-testing` runners; `ae-shell-headless` worker-bucket prefetch; timing tests are `@skip` |

Additional traps encountered in this port:

- **`?` in tests**: test blocks can use `?`; errors surface as test failures.
- **`moved_read_param`**: read parameters must not be moved; use `move` on the
  parameter at the definition/call site when ownership transfer is intended, or
  clone explicitly.
- **Moved values and `match`**: use `match move value` before a value is consumed
  so borrowing rules are satisfied; `let r = rows[i]` produces a view.
- **`??` and failure types**: `??` defaults failures/Option; it does not convert
  between unrelated error types. Use `try { ... } catch { ... }` for mapping
  errors.
- **Integer conversion wrap**: `to_u64()` on a negative `i64` wraps; clamp or
  check first (`std.num.max(n, 0).to_u64()`).
- **String indexing**: byte indexing returns a byte; slicing a non-boundary
  traps. Use `std.bytes` / UTF-8-aware helpers on untrusted text.
- **No `Map.iter()`/`Vec.iter()`**: use `for_each`, `map`/`filter`/`fold`,
  `keys_view()`/`values_view()`, `get_view`, or `for x in vec`.
- **Budget traps**: `@budget(...)` exists for tests; default `max_steps`/
  `max_heap_allocs` are not hit by the suite, but self-recursive Rust code
  converted directly may need an explicit loop/backstop.

## FFI and C ABI conventions

Blood has no `unsafe`; native calls are declared, not written inline.

- **Declare symbols first.** `package.blood` carries `ffi: Ffi { symbols: [...] }`
  listing every imported/exported symbol. External FFI dependencies (even
  indirect) need `Dep { allow_ffi: true }` or a root `Grant`/`provide`:
  - `ae-shell` has `Dep { name: "ae-appkit", allow_ffi: true }` and grants
    `allow_ffi: true` to `ae-gpu`, `ae-raster`, `ae-compositor`, and
    `ae-paint`; `ae-raster`, `ae-compositor`, `ae-webgpu`, and `ae-paint` each
    declare `Dep { name: "ae-gpu", allow_ffi: true }` for `ae.gpu.MetalFfi`
    and `ae.gpu.VulkanFfi`.
  - `ae-kernel` has `Dep { name: "ae-sandbox", allow_ffi: true }`;
    `ae-renderer`/`ae-shell` carry the chain.
  - `ae-embed-ffi` lists exported `aux_engine_abi_version`, `aux_engine_eval`
    plus test-only `malloc`/`free`.
- **Declare C shims.** `ae-appkit` sets
  `common: Link { c_sources: ["appkit_bridge.c"] }` and
  `macos: Link { libs: ["objc"], frameworks: ["AppKit", "Foundation", "CoreGraphics", "CoreFoundation"] }`.
  The Blood side reaches it through the safe `AppKitFfi` extern service; the C
  shim keeps monomorphic `objc_msgSend` casts (the Rust crate's unsafe FFI
  surface becomes C-side). `ae-gpu` follows the same pattern for Metal:
  `common: Link { c_sources: ["metal_bridge.c"] }` plus macOS
  `libs: ["objc"]`, `frameworks: ["Metal", "Foundation"]`; off macOS the C shim
  compiles to stubs so the crate still links.
- **Propagate capabilities when a public API gains `needs`.** Portable
  `ae-gpu.Device` now carries `needs { ae.gpu.MetalFfi, ae.gpu.VulkanFfi }`
  for its macOS Metal and native Vulkan backends, so every workspace consumer
  that calls it grants `allow_ffi: true`
  on its `ae-gpu` edge and provides both services at test/`main` roots
  (`ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`, and `ae-shell`).
  The pure-Blood `software.blood` core is retained only as a helper module, not
  a no-capability fallback path; do not add a silent software fallback for a
  missing Metal/Vulkan capability (typed `BackendUnavailable` is expected off
  Linux / missing `libvulkan.so.1`).
- **Extern services.** `extern service OsSandbox { @target(os: "macos") fn sandbox_init(...) = "sandbox_init" ... }`;
  functions returning negative errno declare `fails { std.os.Errno }`. Use
  `Option<MutPtr<T>>` for nullable raw pointer parameters where needed.
- **Exports.** `@export` functions take slices `[u8]`/`mut [u8]` as
  `(ptr, size_t)`, have no `fails`, need no generics, and may call only extern
  services. Blood rejects `MutPtr<std.ffi.CSize>` as an `@export` parameter, so
  `ae-embed-ffi` uses `MutPtr<u64>` (`out_len`); on 64-bit hosts this is
  binary-compatible with `size_t *`, but the generated header spells
  `uint64_t *` rather than `size_t *` (documented in
  `crates/ae-embed-ffi/PORT_STATUS.md`).
- **Opt-in FFI capabilities added after the first port.** `ae-gpu` adds the
  native Vulkan 1.3 `VulkanFfi` bridge over `vulkan_bridge.c` (cross-compiled;
  live lavapipe compute verified on x86_64/aarch64 Linux, no physical GPU,
  non-coherent paths untested; portable `Device` Vulkan routes to it on every
  host with typed `BackendUnavailable` off Linux/missing `libvulkan.so.1`, and
  consumers provide `ae.gpu.VulkanFfi` alongside `MetalFfi`);
  `ae-sandbox` adds `LinuxSandboxFfi` over
  `sandbox_bridge.c` (seccomp-BPF/Landlock; caller needs `allow_ffi: true`,
  bridge symbols, and `provide { LinuxSandboxFfi }`; T138 live aarch64 Docker
  probes verified seccomp `EPERM` and Landlock apply); `ae-net` adds macOS
  `KeychainFfi` over `keychain_bridge.c`; `ae-text` adds macOS `CoreTextFfi`
  over `coretext_bridge.c`. Existing APIs/tests need no new grant unless a
  caller uses the opt-in entry points.
- **ABI shapes.** Use `@repr(C)` structs (`MTLSize`, `MTLRegion`, etc.) and
  `@repr(C)` enums for C layouts. `abi.C` derives and header helpers exist in
  std (`blood guide ffi`), though this port primarily declares shapes manually
  where needed.
- **Services for FFI boundaries.** Keep FFI out of core packages when possible:
  `KernelSandbox` (Live vs InProcess), `Native` (`Native.CAbi` vs test
  providers), `OsSandbox`, `AppKitFfi`. Tests can provide deterministic
  non-FFI layers.
- **Native FFI surfaces are explicit and opt-in.** `ae-appkit` (AppKit),
  `ae-sandbox` (`OsSandbox` plus opt-in `LinuxSandboxFfi`), `ae-embed-ffi`,
  `ae-gpu` (Metal `MetalFfi` plus native Vulkan `VulkanFfi`), `ae-net` (opt-in
  macOS `KeychainFfi`), and `ae-text` (opt-in macOS `CoreTextFfi`) are the
  native bridges. `ae-gpu` requires `allow_ffi: true` on consumer edges plus a
  root that provides `ae.gpu.MetalFfi` and `ae.gpu.VulkanFfi` for its portable
  `Device` backends and explicit `MetalDevice`/`VulkanDevice` APIs; the
  pure-Blood `software.blood` core is retained only as a helper module.
  `ae-net` keeps TLS 1.3, X.509, QUIC,
  HTTP/3, and encrypted DNS in pure Blood (the crypto/TLS stack is unaudited);
  its Keychain bridge is opt-in and macOS-only. See [PARITY.md](PARITY.md) and
  [SECURITY.md](SECURITY.md).

## Rust → Blood mapping summary

| Rust | Blood Engine |
| --- | --- |
| `String` / `&str` | `str` / `view str` |
| `usize` | `u64` (lengths, indices, counters) |
| `u128` | explicit `(hi, lo)` arithmetic helpers |
| `Vec<T>`, `BTreeMap`, `HashSet` | `Vec<T>`, `Map<K, V>`, `Set<T>` (sort keys explicitly where order matters) |
| `Result<T, E>`, `panic!` | `Result<T, E>` or `fails { E }`, `fail`, `?`/`catch`; total errors, no panics |
| `Display` / `Debug` | `std.Show` (and `@derive(Show)`); `Debug` has no direct trait equivalent |
| `From`/`TryFrom` | `T.from_*` constructors / validation functions returning `Result`/`Option` |
| `Box<dyn Trait>` | generics, concrete enums, type parameters, services/layers |
| `Rc<RefCell<T>>`/`Arc<T>` | owned values, `std.hot` shared boxes, handle/index tokens + callbacks, explicit clones |
| `Drop` | explicit `close`/`release`, `defer`/`errdefer`, linear type consumption |
| `impl Type { fn ... }` | companion functions `pub fn Type.method(receiver, ...)` |
| Trait method receiver | `mut r#self: Self` / `r#self: Self` (see trait definitions) |
| `std::thread` / scopes | deterministic single-thread runners in `ae-testing`; `std.sys.Threads` for scripted-server tests and the bounded worker-thread prefetch pool (callers provide `std.sys.Threads.Live`) | `ae-testing` runners; `ae-shell-headless` prefetch buckets |
| `std::time::Instant`/`Duration` | `std.perf.now_ns()`, `std.time.Duration` |
| `std::fs` / `PathBuf` | `std.sys.Fs` service (explicit `needs`), `str` paths, `std.path` helpers |
| `#[ignore]` | `@skip("reason")` (or omitted where the Rust test itself is ignored) |
| `#[cfg(test)] mod tests` | inline `test "..."` blocks or `*_tests.blood` siblings |

The [PORTING.md](PORTING.md) guide turns these conventions into a module/test
porting workflow.
