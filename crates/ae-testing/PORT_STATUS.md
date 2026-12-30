# ae-testing Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-testing`.
The crate root lives in namespace `ae.testing`; each Rust module mirrors to a
Blood namespace `ae.testing.<module>` so its public module path is preserved
(for example `ae.testing.wpt_dom.RunOptions` / `ae.testing.test262.Test262Tier`).
Binary entry points live under `ae.testing.bin.<runner>`.

Ported against upstream Rust commit `80d9660b` (base parity commit `47e5ce48`):
all `ae-testing` source-root unit tests, binary tests, and small integration
suites are represented except the exact gaps listed below.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `lib_tests.blood` | ConformanceSnapshot, DirectoryScore, RatchetRegression, evaluate_ratchet; test ported. |
| `src/energy.rs` | `energy.blood`, `energy_tests.blood` | Complete; 2 tests. |
| `src/frame.rs` | `frame.blood`, `frame_tests.blood` | Complete; 3 tests. |
| `src/memory.rs` | `memory.blood`, `memory_tests.blood` | Lab helpers ported: fixture page/grow hook, loopback fixture server, process-tree PSS/footprint parsing, host probes, settle band, host-room refusal, marginal/gate evaluation, monkey-patch-free fixture client; 15 tests (4 browser/Chrome integration tests remain unported, see gaps). Legacy `tab_fixture_html`/`run_memory_corpus` retained for the preserved earlier tests. |
| `src/oracle.rs` | `oracle.blood`, `oracle_tests.blood` | Complete; 5 tests (JS differential outcome helpers, audited explanations, ddmin statement minimizer). |
| `src/startup.rs` | `startup.blood`, `startup_tests.blood` | Launch-series policy ported: percentile, host-steal probes, verdict, negative-control pages, empty-series rejection; 11 tests (3 legacy cold-start/spare tests preserved; streaming browser launch tests gap below). |
| `src/ipc_fuzz.rs` | `ipc_fuzz.blood`, `ipc_fuzz_tests.blood` | Complete; 5 tests. |
| `src/html5lib.rs` | `html5lib.blood`, `html5lib_tests.blood` | Complete; 11 tests. |
| `src/html5lib_reconciliation.rs` | `html5lib_reconciliation.blood` | Complete reconciliation tables/matchers (owned `Vec` tables in Blood). |
| `src/test262.rs` | `test262.blood`, `test262_tests.blood` | Complete; 14 tests. Includes `Test262TierAccounting`, `completion_passed`, `compiled_coverage`, `tier_cell_state`, per-tier accounting JSON, and upstream tier-accounting tests. |
| `src/test262_vm.rs` | `test262_vm.blood`, `test262_vm_tests.blood` | Arena VM/JIT adaptations; 35 tests (34 Rust tests plus one added module-source test). Module graphs preload through `set_module_*_data`; bytes/text/JSON module data covered. Upstream async-compiled-variant/module-tier execution updates are not ported (gap below). |
| `src/wpt.rs` | `wpt.blood`, `wpt_tests.blood` | Complete; 4 tests. |
| `src/url_suite.rs` | `url_suite.blood`, `url_suite_tests.blood` | Complete; 3 tests. |
| `src/wpt_dom.rs` | `wpt_dom.blood`, `wpt_dom_prelude.blood`, `wpt_dom_tests.blood` | Complete over the arena DOM platform; 66 tests (63 upstream test functions plus smoke/adaptation tests). Pre-Upload prelude updated to the 80d9660b engine-owned testharness.js subset (`step_func`/`this_obj`, EventWatcher, `generate_tests`, error `format_value`, frame views, test_driver cookie/bless hooks). `RunOptions.fuel`, `run_file_with_fuel`, one-shot fuel escalation, inferred corpus root, document-markup placeholder preservation, frame attachment/decoration, named frame intrinsics publishing, and 14 upstream tests ported. `run_wptserve` live execution is not wired (gap below). |
| `src/wpt_server.rs` | `wpt_server.blood`, `wpt_server_tests.blood` | Implemented over `ae.net` TLS/HTTP1/H2 and `CookieStore`: CA-only trust config, host allowlist, loopback port mapping, cookies, redirects, HTTP/1.1 close-delimited TLS compat, base64, request target; 4 tests. Live wpt_dom bridge remains unportable (below). |
| `src/wpt_wasm.rs` | `wpt_wasm.blood`, `wpt_wasm_tests.blood` | Complete; 4 tests. |
| `src/wasm_suite.rs` | `wasm_suite.blood`, `wasm_suite_tests.blood` | Complete; 12 tests. |
| `src/wasm_suite/wat.rs` | `wasm_suite/wat.blood`, `wasm_suite/wat_tests.blood` | Complete; 8 tests. |
| `src/wasm_suite/ae_wasm_executor.rs` | `wasm_suite/ae_wasm_executor.blood` | Complete real `ae.wasm` adapter. |
| `src/perf.rs` | `perf.blood`, `perf_tests.blood` | Complete; 13 tests. |
| `src/repeatability.rs` | `repeatability.blood`, `repeatability_tests.blood` | Complete; 7 tests (Test262 cell constructors updated with `completion_passed`). |
| `src/receipt.rs` | `receipt.blood`, `receipt_tests.blood` | Complete receipt v2 schema, canonical serialization/parsing, validation, golden fixture round-trip/refusal, RFC-3339 timestamp validation, git/host/binary probes, sidecar emission, receipt path mapping; 6 tests. |
| `src/replay.rs` | `replay.blood`, `replay_tests.blood` | Complete recorded corpus parser, base64 decode, loopback replay HTTP/1.1 server with persistent connections and deterministic 404; 4 tests. |
| `src/bin/*.rs` | `bin/*.blood` + `bin/*_tests.blood` | `html5lib_runner` (+2 tests, receipt emission, `.test` filtering), `wast_runner` (full args/corpus-dir/report JSON + receipt, +2 tests), `test262_runner` (receipt emission + corpus revision probe), `jit_diff` (completion-safe comparator, tier accounting JSON, receipt-free report; +1 test), `wpt_dom_runner` (`--fuel` + receipt emission), `wpt_wasm_runner`/`perf_harness`/`repeatability_runner` (receipt emission), `wpt_idlharness_runner` (`--fuel`, schema/2, receipt emission; 3 tests). `perf_lab`, `js_micro`, `wpt_reftest_runner` Chrome-oracle updates and new `raster_bench`/`replay_bench` remain gaps below. |
| `tests/*.rs` | `*_tests.blood` | Integration tests ported/adapted: `wpt_dom_smoke` 3 (counted in `wpt_dom`), `wpt_wasm_smoke` 2, `wasm_ae_executor` 27, `sandbox_renderer` 2, `selectors_live` 1. New upstream `r03_renderer` (5), `sandbox_renderer` (+2), `replay_render` (1) tests are gaps below. |

## Fixtures

Committed fixture slices live under `testdata/` so the package never depends
on an untracked `.corpora` checkout:

- `testdata/wpt-dom/` — curated WPT-shaped DOM fixtures.
- `testdata/wpt-dom-external/` — external include resolution fixtures.
- `testdata/wpt-wasm/` — curated WPT-shaped WebAssembly JS API fixtures (`unsupported.any.js` updated to upstream `WebAssembly.promising()` JSPI probe).
- `testdata/wpt/css/selectors/` — selector fixtures using `test_matches`.
- `testdata/idlharness/` — committed `.idlharness.*.js` selection.
- `testdata/receipt-v2/` — upstream `tools/testing/fixtures/evidence/receipt-v2` golden valid/invalid receipt fixtures (13 files, 21 KiB).
- `testdata/replay-corpus/300-pages.tsv` — pinned 300-page recorded replay corpus slice (479 KiB) used by the replay corpus test.

## Blood adaptations and intents

The Rust crate is written against a `std`-style runtime with trait objects,
`Rc<RefCell<...>>`, `std::thread` scopes, `catch_unwind`, and a V8-compatible
JavaScript engine with full DOM/WebAssembly bindings. The Blood 0.0.26 port
keeps the observable harness/report behavior and test intent while adapting
these surfaces:

1. **No trait objects (`&dyn Trait`).** Executor traits remain `pub trait`, but
   runner APIs are generic over `<E: Trait>`. Blood trait receivers use explicit
   `r#self: Self` / `mut r#self: Self`.
2. **No `Rc<RefCell<...>>` / interior mutability in application code.** Owned
   executors carry state directly; shared counters/flags use `std.sync.Shared`
   + `Atomic` (`ReplayServer`, `FixtureServer`).
3. **Paths, strings, counters.** `String` -> `str`, `usize` -> `u64`,
   `Path`/`PathBuf` -> `str`, `BTreeMap`/`BTreeSet` -> insertion-ordered
   `Map`/`Set` sorted explicitly where iteration order is observable; JSON goes
   through `ae.specgen`.
4. **Filesystem/services.** `std::fs` maps to `std.sys.Fs`; sockets/threads use
   `std.sys.Net`/`std.sys.Threads`; processes use `std.sys.Process`; tests wrap
   service bodies in `provide { std.sys.Host, std.sys.Threads.Live }`.
5. **Linear server handles.** Blood has no `Drop`; `ReplayServer` and
   `FixtureServer` expose explicit `close_quiet(move server)` and tests close
   them at the end. `WptTlsStream` exposes `observe`/`accepts_eof` for the TLS
   close-delimited compatibility policy.
6. **No OS thread pools / thread scopes.** Parallel Test262/WPT runners execute
   deterministically in input order with the same `jobs` clamping semantics.
7. **Timing and CLI.** Durations use `std.time.Duration { ns }`; CLI runners use
   `std.os.args()` (excluding argv[0]) and return the status from `main() -> u8`.
8. **JavaScript arena VM gaps.** `wpt_dom`/`wpt_wasm`/`idlharness` execute real
   scripts through `WindowProxy`/`Realm`, classify honest
   `ERROR`/`FAIL`/`UNSUPPORTED` rows, and never fabricate `PASS`. The arena VM
   does not honor computed property assignment on the global for named frames;
   `publish_named_elements` installs nested-context intrinsics onto the frame
   element and a literal-assignment view object, which preserves the upstream
   named-frame probe assertions. `wpt_dom` evaluates a runtime `var `->`let `
   copy of the exported prelude. Stateful `FetchHost` cannot carry `std.sys.Fs`
   through the arena trait boundary, so offline corpus `fetch()` remains
   lexical.
9. **Memory/startup lab gaps.** Pure policy/sampling/gate helpers are ported
   and tested. Browser launch protocols (`ae-shell perf-lab --hold`, streaming
   stdout/stdin, Chrome WebDriver tabs) and `DecoderService`/frame loading APIs
   are not available in the Blood kernel/shell port; see gaps below.
10. **IDL harness.** `idlharness` uses `ae.webidl` for classification and the
    `wpt_dom` file executor with `run_file_with_fuel`; schema is `/2` with
    `fuel`. The upstream per-run `WebIDL2.parse` AST JSON cache/suffix
    (`AstCache`, `PARSER_LIBRARY`) is not ported because the Blood
    `FetchHost` cannot serve corpus resources to the realm; this is a
    performance/offline-corpus gap, not fabricated conformance.

## Exact remaining gaps vs upstream `80d9660b`

Test count: upstream Rust reference 363 `#[test]` functions; Blood 342 picked /
342 passed (all new tests from the ported modules + 4 additional Blood
adaptation tests). Remaining unported test functions:

1. **`src/bin/perf_lab.rs` (+5 tests):** upstream browser-lab gates,
   `LabInputs`/`StartupLabOutcome`/`MemoryLabOutcome`, negative-control judging,
   Chrome reference config/flags, `--shell-bin`/`--renderer-bin`/`--chrome-*`/
   `--skip-browser-labs`/`--negative-control`/`--launches`, lab schema/2 receipt
   emission, and its 5 net-new tests (`parses_browser_lab_flags`,
   `the_leak_control_needs_the_leak_to_turn_the_gate_red`,
   `both_negative_controls_are_judged`,
   `report_and_receipt_name_the_memory_workarounds`,
   `a_browser_that_dies_in_the_memory_lab_fails_the_gate`,
   `a_gate_that_could_not_measure_blocks_enforcement`) remain on the older
   Blood `perf_lab` implementation.
2. **`src/bin/js_micro.rs` (+4 tests):** the new JavaScript micro-benchmark
   runner (manifest loader, Aux/Chrome samples, scaling/checksum/gate
   evaluation, summary/receipt JSON) is not ported.
3. **`src/bin/wpt_reftest_runner.rs` (+4 tests):** Chrome oracle / mismatch
   reference inequality evaluation, screenshot clipping, Chrome argument/pin
   parsing, and enriched sidecar receipt columns are not ported (the existing
   26 reftest tests remain green).
4. **`src/bin/raster_bench.rs`, `src/bin/replay_bench.rs`:** new benchmark
   binaries (no unit tests) are not ported.
5. **`tests/r03_renderer.rs` (+5 tests):** sandboxed renderer byte parity,
   scrollTop repaint, CSSOM adopted sheets/iframe, >256 KiB SHM HTML/fonts,
   cross-site font parity require `ae-renderer` binaries and
   `IsolatedSession::load_in_frame`/`eval_in_frame`/`attach_font_bundle` APIs
   absent from the Blood kernel/shell port.
6. **`tests/sandbox_renderer.rs` (+2 tests):** 5120x2880 sandboxed first frame
   and decoder-role SHM/crash recovery require `ae-kernel` frame-load APIs and
   `DecoderService`; the existing 2 in-process IPC tests remain green.
7. **`tests/replay_render.rs` (+1 test):** 300-page replay through `render_url`
   with phase trace requires `RenderedPage.phase_trace` / `ae_base::phase_trace`
   parity in the Blood headless renderer; the replay corpus parser/server
   itself is ported and tested.
8. **`src/memory.rs` browser/Chrome tests (4 of 16):**
   `two_tab_browser_content_is_visible_in_tree_pss`,
   `a_renderer_that_died_fails_the_measurement`,
   `a_leaked_document_per_tab_moves_the_per_tab_figure`,
   `chrome_two_tab_session_measures_its_tree` require `AuxTabsSession`
   (`ae-shell perf-lab --hold` protocol), `ChromeTabsSession` (WebDriver), and
   `AuxBrowserConfig` launch; the pure/sampling/fixture-server/gate/host-probe
   tests (12 new + preserved legacy tests, 15 Blood tests) pass. Net test
   count is 15 vs Rust 16 because Blood keeps two legacy ratio tests and the
   adapted legacy fixture test alongside the new ones.
9. **`src/startup.rs` real-launch tests (3 of 11 classes):**
   `real_launches_measure_to_first_frame_and_see_the_control_delay`,
   `a_browser_that_says_nothing_ends_the_launch`,
   `a_cold_series_refuses_while_a_browser_runs` are not ported because
   `run_startup_series` has no streaming `ae-shell perf-lab` launch in Blood;
   it returns an honest `Harness` error for `launches > 0` and rejects
   `launches == 0` as upstream does. The 8 policy/percentile/probe/control-page
   tests and preserved legacy cold-start/spare tests pass (11 Blood tests).
10. **`src/test262_vm.rs` upstream parity updates:** async completions in
    compiled Tier 1/3 variants, module execution per tier via
    `execute_module_for_tier`, `prepare_realm`/`install_test262_host`, and the
    renamed `tier1_runs_modules_honestly_and_runs_async` test are not ported;
    Blood retains its adapted `tier1_reports_module_and_async_cases_as_unavailable`
    test and 35 tests total (Rust has 34).
11. **`src/idlharness.rs` AST cache/parser library:** upstream `AstCache`
    (`PARSER_LIBRARY`, `JSON_CHUNK`, suffix injection) is not ported; Blood
    retains schema/2 + `fuel` + `run_file_with_fuel` but parses per-file
    without caching. Also `src/bin/wpt_dom_runner.rs` `--wptserve-url`/
    `--wptserve-*-port`/`--wptserve-ca` flags and `wpt_dom::run_wptserve`
    are not wired because Blood's stateful WPT fetch bridge cannot cross the
    pure `FetchHost` trait; `wpt_server::WptServeClient` itself is implemented
    and tested (4 tests).
12. **`src/wpt_dom.rs` `run_wptserve`/test_driver cookie hooks** depend on the
    same live fetch bridge and remain unported; all 14 upstream unit tests
    added in this update (corpus-root inference, named frame, harness prelude,
    frame navigation/postMessage/decoration, fuel escalation) are ported and
    pass.

## Verification

- `export PATH="$HOME/.blood/bin:$PATH"`
- `cd worktrees/T184/blood-engine`
- `blood check` — ok (workspace)
- `blood check crates/ae-testing` — ok
- `blood test crates/ae-testing` — 342 picked / 342 passed / 0 failed /
  0 skipped / 0 refused (upstream Rust reference: 363 test functions; see
  exact gaps above)
- `blood lint crates/ae-testing` — no lint errors; no non-`unwired_export`
  warnings in edited files (remaining warnings are the pre-existing/new
  public-export `unwired_export` baseline and style advice)
