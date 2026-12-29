# Porting Guide

This guide describes how the Rust reference crates were ported into Blood
Engine and how to continue a partial crate or fix a gap. Read
[CONVENTIONS.md](CONVENTIONS.md) first for Blood 0.0.26 idioms and FFI rules,
and use the installed toolchain's `blood guide` topics as the language
reference.

## Ground rules

1. **The Rust tree is the reference.** Read
   `crates/<crate>/src/**`, its unit/integration tests, and `Cargo.toml`
   features before porting. Do not edit Rust files as part of a Blood port.
2. **Mirror package and namespace.** Create or extend
   `blood-engine/crates/<crate>/` with `package.blood` (name = crate name,
   version `0.1.0`) and `namespace <dotted>` files matching the Rust module
   tree. Add dependencies (and `test_deps`) to `package.blood`; add
   `allow_ffi: true` only when the FFI design justifies it (see
   [CONVENTIONS.md](CONVENTIONS.md#ffi-and-c-abi-conventions)).
3. **Preserve public API and semantics.** Keep public type, constant, error
   variant, and function names. Map Rust constructs to Blood equivalents
   (`std.Show` for `Display`, `Result`/`fails` for errors/panics, `u64` for
   `usize`, `str` for `String`). Rename only for real flat-namespace collisions
   and document the rename.
4. **No stubs, no panics, no `unsafe`.** Do not add `todo!`, `unimplemented!`,
   `dbg!`, `.unwrap()`-style panic paths, silent fallbacks, or `unsafe`. When a
   dependency surface is missing, implement host-level behavior where possible
   and report typed errors/honest test outcomes; document the gap in
   `PORT_STATUS.md` or module comments.
5. **Port tests with the code.** Keep test inputs and intent. Record every
   adaptation and omission. Do not fabricate passes for missing bridge surfaces.
6. **Status must remain honest.** Update `PORT_STATUS.md`, [STATUS.md](STATUS.md),
   [PARITY.md](PARITY.md), [CRATE_MAP.md](CRATE_MAP.md), `README.md` counts, and
   [CHANGELOG.md](../CHANGELOG.md) when behavior or gaps change.

## Step-by-step: porting a Rust module

### 1. Inventory the Rust module

- Read the Rust source and its `#[cfg(test)]` tests (and `tests/*.rs`).
- List public items, constants, error enums, trait bounds, and services used
  (`std::fs`, threads, `Rc<RefCell<_>>`, `Box<dyn ...>`, `Drop`, panics).
- Check the Blood dependencies already ported under `blood-engine/crates/` and
  their namespaces. Check `package.blood` for how sibling packages declare deps.

### 2. Choose the Blood shape

- **Types/enums/constants:** direct port, with `@derive(...)` as needed.
  Implement `std.Show` for user-facing errors; use `std.Default` where Rust had
  `Default`.
- **Errors and panics:** convert `Result` returns directly; convert panic/unwrap
  paths into `Result` or `fails { E }`; ensure array/index access uses bounds-
  checked forms (`v.get(i)?`, `v[i]` only when in range).
- **String/counter types:** `String` → `str`, `&str` → `str`/`view str`,
  `usize` → `u64`, paths → `str` with `std.path` and `std.sys.Fs` (declared in
  `needs`).
- **Shared state / trait objects:**
  - `Box<dyn Trait>` → generic bounds on functions/types, a concrete enum of
    cases, or a service with layers.
  - `Rc<RefCell<T>>` / `Arc<T>` → owned value, copyable index/handle token with
    callback accessors, or `std.hot` shared box for `Storable` state.
  - Stored closures → bare `fn(...) -> ...` pointers or service callbacks.
- **Resources / `Drop`:** identify linear values (`std.os.Fd`, `Shared<T>`,
  `TempDir`, etc.) and release them explicitly (`defer close(move fd)`,
  `close`, `release`). Blood has no destructors.
- **Services:** any new side effect (`Fs`, `Net`, `Clock`, `Dns`, `Random`,
  `Env`, `Process`, `Unix`, `Stdio`) must appear in the function's
  `needs { ... }` row. Pure traits cannot carry services; pass data in or move
  the service-using operation to a free function/layer (see
  `ae-shell-headless` `collect_stylesheets_file` and `ae-kernel.KernelSandbox`).
- **Unsafe FFI:** only through `package.blood`'s `ffi: Ffi` block, `extern
  service`, `@export`, and `allow_ffi` edges; see the FFI section in
  [CONVENTIONS.md](CONVENTIONS.md#ffi-and-c-abi-conventions). Prefer a C shim
  (like `ae-appkit/appkit_bridge.c`) over complex Blood ABI declarations.

### 3. Port the code and tests

- Keep Rust test titles/intent where practical; use unique titles.
- Replace Rust `#[ignore]` with `@skip("reason")` only for manual measurement or
  genuinely ignored upstream cases; otherwise omit the test and record why.
- Provide host services in tests:

  ```blood
  test "reads a record" {
      provide { std.sys.MemFs } {
          // write fixture, call code with needs { std.sys.Fs }, assert
      }
  }
  ```

- For filesystem/network tests, use `std.test.TempDir` (linear; close with
  `defer std.test.TempDir.close_quiet(move dir)`), `stdio`/memory providers, or
  loopback scripted servers (`ae.net.ScriptedServer`, `ae.net.ScriptedResponse`)
  rather than external processes or the internet.
- **Fixtures:** vendor a small slice under `crates/<crate>/testdata/` or embed
  it as generated `.blood` constants. Paths are relative to `blood-engine/`
  (for example `crates/ae-style/testdata/...`). Never depend on untracked
  `.corpora/`.

### 4. Adapting tests to Blood limits

When Rust behavior depends on a missing Blood surface, choose the strongest
honest assertion:

- **Host-level equivalent:** drive `Embed.document`, `Embed.with_document_mut`,
  `RuntimeDomHost`, or a snapshot directly instead of `document.*` in JS.
- **Tier 0 parity:** where the arena VM behaves differently from Rust for a
  JavaScript snippet, assert that the engine result equals the current Tier 0
  `Realm.eval` result (inputs unchanged), and add plan/guard/leaf assertions for
  compiler tests.
- **Honest classification:** `ae-testing` runners should emit `ERROR` or
  `UNSUPPORTED` rows for missing globals/APIs, never synthetic `PASS`.
- **Unported tests:** list them explicitly in `PORT_STATUS.md` with the reason
  (missing dependency surface, untracked corpus, external network, etc.).
- **Adaptation documentation:** explain why in a comment near the adapted test
  or in the package `PORT_STATUS.md`. Keep `PORT_STATUS.md` module maps current.

### 5. Verify incrementally

From `blood-engine/`:

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood check crates/<crate>
blood test crates/<crate>
blood lint crates/<crate>
blood check
blood test
```

- Fix type/ownership errors before running full tests.
- Run the **whole** workspace `blood test` before hand-off, especially after
  `ae-js-vm` or shared crate changes.
- `blood lint crates/<crate>` should have no errors; warnings/advice are
  tracked debt, but avoid adding new ones in non-test code where practical.
- If a test fails only under a warm cache, verify with `blood test crates/<crate>`
  and check fixture paths/working directory; cache counts are expected.

## Updating adapted tests

Adapted tests are intentionally coupled to current dependency behavior. When
`ae-js-vm` improves (a new builtin, fixed semantics, or host retention), tests
that asserted an old failure/`UNSUPPORTED` row can start failing:

1. Re-run the **whole** `blood test` after merging/integrating VM changes.
2. For each failure, determine whether the new behavior is correct (closer to
   Rust) or a regression.
3. If improved, update the expectation to the new observed correct behavior and
   update the associated `PORT_STATUS.md` and [PARITY.md](PARITY.md) gap notes.
   Do not weaken assertions or delete coverage.
4. Re-run `blood check`, scoped tests, and the whole suite.

This happened during the port when array-accessor property lookup, Promise job
dispatch, and other `ae-js-vm` fixes changed previously adapted expectations in
`ae-testing` and `ae-jit`.

## Common compiler diagnostics and fixes

| Diagnostic | Typical cause | Fix |
| --- | --- | --- |
| `untyped_literal` | Numeric literal lacks context | Annotate or suffix: `let x: u64 = 5`, `5u64` |
| `syntax_error` | `/* */` comment, missing newline between statements, missing `;`? (no semicolons), keyword used as identifier | Use `//`; one statement per line; escape keywords with `r#` (for example `r#region`) |
| `unbound_name`, `dot_call` | Wrong path/name; option variant written without dot | Use full paths; `.Some(x)` / `.None` |
| `cannot_mutate_immutable_borrow` | Mutating a read-borrow parameter | Declare `mut x: T` and pass `mut` at the call site |
| `moved_read_param` | Moving out of a read parameter | Use `move x: T` parameter/call or `.clone()` |
| `use_after_move` | Value used after `move` | Reorder, clone, or use `std.mem.take`/`replace` |
| `live_view` | Writing a place while a view exists | End the view's last use first; clone where needed |
| `linear_not_consumed` | A linear value was not consumed on some path | Consume with `close(move x)`, `release`, or return it; use `defer`/`errdefer` |
| `service_wiring` / `missing_provider` | Missing `needs` or `provide` | Add service to `needs`; `provide` at root or a layer |
| `unhandled_failure` | `?`/`fail` not covered by `fails` or `catch` | Add error type to `fails` or catch all arms |
| `totality_violation` | A `requires`/`ensures` or `K: Ord` proof issue on concrete build | Check bounds/signature; run `blood guide` |
| `bounds_check` / `utf8_boundary` traps | Unchecked index or non-char-boundary string slice | Guard indices; use `get`/`get_view`; slice via UTF-8-aware helpers |

See `blood guide traps`, `blood guide ownership`, and `blood guide effects` for
the full current diagnostic list.

## Porting checklist

- [ ] Read Rust module, tests, and `Cargo.toml` features.
- [ ] Create/extend `package.blood` (name, version, deps/test_deps, ffi if any).
- [ ] Add/match `namespace` and file layout; include `CRATE_NAME`.
- [ ] Port public API, constants, errors; map types/errors/services/ownership.
- [ ] Replace panics/unsafe/trait objects/Drop with Blood idioms.
- [ ] Port tests; adapt with documented honest assertions; vendor fixtures.
- [ ] `blood check crates/<crate>` and `blood test crates/<crate>` pass.
- [ ] `blood lint crates/<crate>` has 0 errors and no obvious new debt.
- [ ] Whole-workspace `blood check` and `blood test` pass.
- [ ] Update `PORT_STATUS.md` (if present or needed), [STATUS.md](STATUS.md),
      [PARITY.md](PARITY.md), [CRATE_MAP.md](CRATE_MAP.md), `README.md`
      numbers, and [CHANGELOG.md](../CHANGELOG.md).
