# ae-testing Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-testing`.
The crate root lives in namespace `ae.testing`; each Rust module mirrors to a
Blood namespace `ae.testing.<module>` so its public module path is preserved
(for example `ae.testing.wpt_dom.RunOptions` / `ae.testing.test262.Test262Tier`).
Binary entry points live under `ae.testing.bin.<runner>`.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `lib_tests.blood` | ConformanceSnapshot, DirectoryScore, RatchetRegression, evaluate_ratchet; test ported. |
| `src/energy.rs` | `energy.blood`, `energy_tests.blood` | Complete; 2 tests. |
| `src/frame.rs` | `frame.blood`, `frame_tests.blood` | Complete; 3 tests. |
| `src/memory.rs` | `memory.blood`, `memory_tests.blood` | Complete; 3 tests. |
| `src/oracle.rs` | `oracle.blood`, `oracle_tests.blood` | Complete; 3 tests. |
| `src/startup.rs` | `startup.blood`, `startup_tests.blood` | Complete (kernel/runtime adaptations); 3 tests. |
| `src/ipc_fuzz.rs` | `ipc_fuzz.blood`, `ipc_fuzz_tests.blood` | Complete; 5 tests. |
| `src/html5lib.rs` | `html5lib.blood`, `html5lib_tests.blood` | Complete; 11 tests. |
| `src/html5lib_reconciliation.rs` | `html5lib_reconciliation.blood` | Complete reconciliation tables/matchers. Blood cannot store borrowed slices in const struct arrays, so `tree_count()`/`tree_canonical()` return owned `Vec` tables (27 and 8 entries) with the same content. |
| `src/test262.rs` | `test262.blood`, `test262_tests.blood` | Complete; 12 tests. |
| `src/test262_vm.rs` | `test262_vm.blood`, `test262_vm_tests.blood` | Complete (arena VM/JIT adaptations); 35 tests (34 Rust tests plus one added module-source text/JSON test). Module graphs are preloaded into an executor cache and injected through `Realm.set_module_source_data`/`set_module_text_data`/`set_module_json_data`/`set_module_byte_data`, closing the bytes/text/JSON module loader gap (the bytes test loads raw file bytes through the host loader and asserts the source-phase value); the Test262 host prelude installs `$262` and supplies cooperative `Atomics.wait`/`notify`/`waitAsync` fallbacks while the agent runner compiles rewritten generator callbacks through `eval` (the arena `Function` constructor now parses/compiles dynamic bodies since T134, but `Function('import.meta')` and `eval('import.meta')` correctly reject with `SyntaxError`). |
| `src/wpt.rs` | `wpt.blood`, `wpt_tests.blood` | Complete; 4 tests. |
| `src/url_suite.rs` | `url_suite.blood`, `url_suite_tests.blood` | Complete; 3 tests. |
| `src/wpt_dom.rs` | `wpt_dom.blood`, `wpt_dom_prelude.blood`, `wpt_dom_tests.blood` | Complete over the arena DOM platform; 52 tests (49 unit tests plus the 3 `tests/wpt_dom_smoke.rs` integration cases adapted there). Curated WPT DOM fixtures report 20 pass / 3 fail / 0 unsupported: the 3 failures are deliberate rows in `reported-failures.html` (rejected promise_test, failing assertion, assert_unreached) that prove the harness reports failures, and `unsupported-globals.html` now exercises real `Worker`/`WebSocket` EventTarget constructors instead of unsupported bridge rows; corpus `fetch()` installs the lexical `CorpusFetchHost`, which validates origin/boundaries and refuses file reads because the pure `FetchHost::fetch` cannot require `std.sys.Fs`. |
| `src/wpt_wasm.rs` | `wpt_wasm.blood`, `wpt_wasm_tests.blood` | Complete (arena VM JS API gap); 4 tests. |
| `src/wasm_suite.rs` | `wasm_suite.blood`, `wasm_suite_tests.blood` | Complete; 12 tests. |
| `src/wasm_suite/wat.rs` | `wasm_suite/wat.blood`, `wasm_suite/wat_tests.blood` | Complete; 8 tests. |
| `src/wasm_suite/ae_wasm_executor.rs` | `wasm_suite/ae_wasm_executor.blood` | Complete real `ae.wasm` adapter. |
| `src/perf.rs` | `perf.blood`, `perf_tests.blood` | Complete; 13 tests. |
| `src/repeatability.rs` | `repeatability.blood`, `repeatability_tests.blood` | Complete; 7 tests. |
| `src/idlharness.rs` | `idlharness.blood` | Complete main-checkout addition (untracked in the reference checkout); fixtures under `testdata/idlharness/`. |
| `src/bin/*.rs` | `bin/*.blood` + `bin/*_tests.blood` | CLI runners + ported unit tests (72 tests across `jit_bench` 9, `jit_diff` 13, `perf_harness` 5, `perf_lab` 2, `repeatability_runner` 4, `test262_runner` 6, `wpt_dom_runner` 4, `wpt_idlharness_runner` 3, `wpt_reftest_runner` 26). |
| `tests/*.rs` | `*_tests.blood` | Integration tests ported/adapted: `wpt_dom_smoke` 3 (counted in `wpt_dom` above), `wpt_wasm_smoke` 2, `wasm_ae_executor` 27, `sandbox_renderer` 2, `selectors_live` 1. |

## Fixtures

Committed fixture slices live under `testdata/` so the package never depends
on an untracked `.corpora` checkout:

- `testdata/wpt-dom/` — curated WPT-shaped DOM fixtures.
- `testdata/wpt-dom-external/` — external include resolution fixtures.
- `testdata/wpt-wasm/` — curated WPT-shaped WebAssembly JS API fixtures.
- `testdata/wpt/css/selectors/` — selector fixtures using `test_matches`.
- `testdata/idlharness/` — committed `.idlharness.*.js` selection.

## Blood adaptations and dependency gaps

The Rust crate is written against a `std`-style runtime with trait objects,
`Rc<RefCell<...>>`, `std::thread` scopes, `catch_unwind`, and a V8-compatible
JavaScript engine with full DOM/WebAssembly bindings. The Blood 0.0.26 port
keeps the observable harness/report behavior and test intent while adapting
these surfaces:

1. **No trait objects (`&dyn Trait`).** `HtmlTreeBuilderExecutor`,
   `HtmlTokenizerExecutor`, `Test262Executor`, `UrlParserExecutor`,
   `WasmExecutor`, and the process adapter traits are preserved as `pub trait` definitions,
   but runner APIs are generic over the executor (`<E: Trait>`) instead of
   taking `&dyn Trait`. Blood trait receivers use explicit `r#self: Self` /
   `mut r#self: Self`.
2. **No `Rc<RefCell<...>>` / interior mutability in application code.**
   Owned executors (`AeWasmExecutor`, `AeJsVmTest262Executor`) carry their state
   directly and expose mutable methods; shared tables/instances use ordinary
   `Vec`/`Map` indexes. `UnavailableProbe` keeps a concrete
   `Option<WindowProxy>` cache.
3. **Paths, strings, counters.** `String` -> `str`, `usize` -> `u64`,
   `Path`/`PathBuf` -> `str`, `BTreeMap`/`BTreeSet` -> insertion-ordered
   `Map`/`Set` (sorted explicitly where Rust iteration order is observable);
   JSON objects are emitted through `ae.specgen` (which sorts keys).
4. **Filesystem and services.** `std::fs`/`std::path` canonicalization map to
   `std.sys.Fs` / `std.path` with explicit `needs { std.sys.Fs }` rows; tests
   wrap service-using bodies in `provide { std.sys.Host } { ... }`.
5. **No `catch_unwind`.** Blood decoders are total (return structured errors);
   `ipc_fuzz` classifies structured errors as `Rejected` and retains the
   `Panicked` enum/report variants for API compatibility. Panics are never
   expected.
6. **No OS thread pools / thread scopes.** Parallel Test262/WPT runners execute
   deterministically in input order with the same `jobs` selection/clamping
   semantics; no report ordering changes. The WAT/Wasmer executor reports
   honest `Unsupported` for cross-agent shared-memory thread spawning when the
   Blood arena cannot share mutable state across OS threads.
7. **Timing and CLI.** `std::time::Instant`/`Duration` map to
   `std.perf.now_ns()` / `std.time.Duration`; CLI runners use
   `std.os.args()` (which excludes argv[0]) and return the process status from
   `main() -> u8`. `std::thread::available_parallelism` defaults to 1.
8. **JavaScript arena VM gaps.** The `ae.js.vm` Blood port is an arena
   interpreter with the DOM platform globals installed (`document`, `Element`,
   events, `DOMParser`, `MutationObserver`, `FileReader`, CSSOM, canvas 2D,
   Selection/Range, shadow roots, `customElements` registry/lifecycle) plus
   async/module/Atomics execution, while real machine-code JIT compilation
   still reports unavailable tiers. Remaining limits relevant to the
   conformance harnesses:
   - `wpt_dom` / `wpt_wasm` / `idlharness` execute real scripts through
     `WindowProxy`/`Realm`, classify honest `ERROR`/`FAIL`/`UNSUPPORTED` rows,
     and never fabricate `PASS` rows for missing surfaces. The curated WPT DOM
     fixtures exercise real DOM wrappers plus Worker/WebSocket constructors
     (20 pass / 3 fail / 0 unsupported). The stateful WPT corpus `fetch()` transport
     cannot carry `std.sys.Fs` through the arena trait-object boundary.
   - `test262_vm` drives real Tier 0 realms and real `ae.jit` baseline/peak
     compilation where available; unavailable tiers/capabilities report
     honest `Unavailable`/harness outcomes.
   - `wpt_dom` evaluates a runtime `var `->`let ` copy of the engine-owned
     prelude to work around the arena VM's function-local `var` binding
     behavior (the exported `HARNESS_PRELUDE` stays verbatim), and collects
     harness rows field-by-field from the VM because JSON enumeration drops the
     `name` key and an inline result loop hangs. Timer/async/driver harness
     tests assert the real DOM/harness behavior.
   - `perf.run_workload` installs a deterministic in-VM DOM model for the
     Speedometer-like workloads; scenario JavaScript still computes/reports its
     own operation count and timings cover the actual VM execution.
   - `wasm_suite`/`wast` integration tests use the real `ae.wasm` executor
     surface available in the ported dependency.
9. **Kernel spare pool.** `RendererPool` is a linear Blood value without a
   public shutdown; `startup.sample_spare_assign` drives the equivalent
   pre-warmed/assigned cycle through `IsolatedSession`, which consumes and
   shuts down the pool.
10. **IDL harness addition.** The reference main checkout carries untracked
    `idlharness.rs`, `bin/wpt_idlharness_runner.rs`, and
    `idlharness/*.idlharness.any.js` additions plus `wpt_dom` support
    (`pub run_file`, `corpus_server_rewrite`, `idl` content type). Those are
    included in this package with committed fixtures under `testdata/idlharness/`.

## Verification

- `blood check crates/ae-testing` — ok
- `blood test crates/ae-testing` — 285 picked / 285 passed / 0 failed / 0
  skipped / 0 refused (all 284 Rust reference test functions are represented
  plus one added `test262_vm` module-source test)
- `blood check` (workspace) — ok
- `blood lint crates/ae-testing` — warnings/advice only (mostly needless clones;
  no lint errors)
