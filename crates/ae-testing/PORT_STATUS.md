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
| `src/memory.rs` | `memory.blood`, `memory_tests.blood` | Lab helpers ported: fixture page/grow hook, loopback fixture server, process-tree PSS/footprint parsing, host probes, settle band, host-room refusal, marginal/gate evaluation, monkey-patch-free fixture client; added `ChromeConfig`, `locate_workspace_binary`, and honest `measure_aux_tabs`/`measure_chrome_tabs` capability responses; 15 tests (4 browser/Chrome integration tests remain unported, see gaps). |
| `src/oracle.rs` | `oracle.blood`, `oracle_tests.blood` | Complete; 5 tests (JS differential outcome helpers, audited explanations, ddmin statement minimizer). |
| `src/startup.rs` | `startup.blood`, `startup_tests.blood` | Launch-series policy complete and real `ae-shell perf-lab --url ...` streaming launch protocol implemented (`measure_launch_within`, `drop_page_cache`, running-browser refusal for cold series); 14 tests (all 11 upstream classes including the two fake-browser real-launch tests, plus preserved legacy cold-start/spare tests; `real_launches_*` skips only when workspace binaries are absent). |
| `src/ipc_fuzz.rs` | `ipc_fuzz.blood`, `ipc_fuzz_tests.blood` | Complete; 5 tests. |
| `src/html5lib.rs` | `html5lib.blood`, `html5lib_tests.blood` | Complete; 11 tests. |
| `src/html5lib_reconciliation.rs` | `html5lib_reconciliation.blood` | Complete reconciliation tables/matchers (owned `Vec` tables in Blood). |
| `src/test262.rs` | `test262.blood`, `test262_tests.blood` | Complete; 14 tests. Includes `Test262TierAccounting`, `completion_passed`, `compiled_coverage`, `tier_cell_state`, per-tier accounting JSON, and upstream tier-accounting tests. |
| `src/test262_vm.rs` | `test262_vm.blood`, `test262_vm_tests.blood` | Arena VM/JIT adaptations; 35 tests (34 Rust tests plus one added module-source test). Module graphs preload through `set_module_*_data`; bytes/text/JSON module data covered. Async completions now map through compiled Tier 1/3 variants, module execution per tier via `execute_module_for_tier`, and `tier1_runs_modules_honestly_and_runs_async` updated; loop-OSR compiled entries remain honestly unavailable because the arena interpreter has no loop-compiler hook. |
| `src/wpt.rs` | `wpt.blood`, `wpt_tests.blood` | Complete; 4 tests. |
| `src/url_suite.rs` | `url_suite.blood`, `url_suite_tests.blood` | Complete; 3 tests. |
| `src/wpt_dom.rs` | `wpt_dom.blood`, `wpt_dom_prelude.blood`, `wpt_dom_tests.blood` | Complete over the arena DOM platform; 66 tests. Pre-Upload prelude updated to the 80d9660b engine-owned testharness.js subset. `RunOptions.fuel`, `run_file_with_fuel`, one-shot fuel escalation, inferred corpus root, document-markup placeholder preservation, frame attachment/decoration, named frame intrinsics publishing, and 14 upstream tests ported. `run_wptserve` live execution is not wired (gap below). |
| `src/wpt_server.rs` | `wpt_server.blood`, `wpt_server_tests.blood` | Implemented over `ae.net` TLS/HTTP1/H2 and `CookieStore`; 4 tests. Live wpt_dom bridge remains unportable (below). |
| `src/wpt_wasm.rs` | `wpt_wasm.blood`, `wpt_wasm_tests.blood` | Complete; 4 tests. |
| `src/wasm_suite.rs` | `wasm_suite.blood`, `wasm_suite_tests.blood` | Complete; 12 tests. |
| `src/wasm_suite/wat.rs` | `wasm_suite/wat.blood`, `wasm_suite/wat_tests.blood` | Complete; 8 tests. |
| `src/wasm_suite/ae_wasm_executor.rs` | `wasm_suite/ae_wasm_executor.blood` | Complete real `ae.wasm` adapter. |
| `src/perf.rs` | `perf.blood`, `perf_tests.blood` | Complete; 13 tests. |
| `src/repeatability.rs` | `repeatability.blood`, `repeatability_tests.blood` | Complete; 7 tests. |
| `src/receipt.rs` | `receipt.blood`, `receipt_tests.blood` | Complete receipt v2 schema, canonical serialization/parsing, validation, golden fixture round-trip/refusal, RFC-3339 timestamp validation, git/host/binary probes, sidecar emission, receipt path mapping; 6 tests. |
| `src/replay.rs` | `replay.blood`, `replay_tests.blood` | Complete recorded corpus parser, base64 decode, loopback replay HTTP/1.1 server with persistent connections and deterministic 404; 4 tests. |
| `src/idlharness.rs` | `idlharness.blood` | Schema/2 + `fuel` + `run_file_with_fuel`; upstream `AstCache` (`PARSER_LIBRARY`, `JSON_CHUNK`, per-run cached `WebIDL2.parse` AST JSON, sorted chunked JSON suffix with `toJSON`/`subtype` revival and `WebIDL2.parse` shadowing) ported and tested. |
| `src/bin/*.rs` | `bin/*.blood` + `bin/*_tests.blood` | `html5lib_runner` (+2 tests, receipt emission, `.test` filtering), `wast_runner` (+2), `test262_runner` (receipt emission + corpus revision probe), `jit_diff` (+1), `wpt_dom_runner` (`--fuel`, `--wptserve-*` flags parse/validation, receipt emission, +1 flag test), `wpt_wasm_runner`/`perf_harness`/`repeatability_runner` (receipt emission), `wpt_idlharness_runner` (3 tests), `perf_lab` (schema/2 gates, negative controls, Chrome config/flags, lab receipt/JSON, all 7 upstream tests + legacy scaling test), `js_micro` (manifest loader, Aux Realm samples, Chrome JIT/JITless invocation, stats/scaling/checksums, receipt JSON and summary; 4 tests), `wpt_reftest_runner` (mismatch inequality/mixed references, Chrome oracle capture/eval/columns, URL encoding/pin parsing, 800x600 viewport clipping, v2 sidecar receipt with columns; 30 tests matching Rust), `replay_bench` (measure/serve runner over ReplayCorpus/ReplayServer/render_url with phase trace and receipt), `raster_bench` (oracle-only real benchmark; fast/SIMD configs remain a gap). |
| `tests/*.rs` | `*_tests.blood` | Integration tests ported/adapted: `wpt_dom_smoke` 3 (counted in `wpt_dom`), `wpt_wasm_smoke` 2, `wasm_ae_executor` 27, `sandbox_renderer` 4 (all four upstream tests: spare-pool launch, cross-site frame/process topology, 5120x2880 first frame, and decoder SHM/crash recovery via `DecoderService`), `r03_renderer` 5 (all 5 pass: golden byte parity, CSSOM/adopted sheets plus `srcdoc` iframe, >256 KiB HTML with brokered fonts, cross-site font parity, and element `scrollTop` repaint through js-vm scroll state, canonical host document scroll storage plus filtered carrier attributes for cloned render docs, layout fragment scroll offset, and paint translation), `selectors_live` 1, `replay_render` 1 (adapted to the phases the arena HTTP client traces). |

## Fixtures

Committed fixture slices live under `testdata/` so the package never depends
on an untracked `.corpora` checkout:

- `testdata/wpt-dom/` — curated WPT-shaped DOM fixtures.
- `testdata/wpt-dom-external/` — external include resolution fixtures.
- `testdata/wpt-wasm/` — curated WPT-shaped WebAssembly JS API fixtures.
- `testdata/wpt/css/selectors/` — selector fixtures using `test_matches`.
- `testdata/idlharness/` — committed `.idlharness.*.js` selection.
- `testdata/receipt-v2/` — upstream golden valid/invalid receipt fixtures.
- `testdata/replay-corpus/300-pages.tsv` — pinned 300-page recorded replay corpus slice used by `replay_render` and `replay_bench`.

## Blood adaptations and intents

1. **No trait objects (`&dyn Trait`).** Executor traits remain `pub trait`, but
   runner APIs are generic over `<E: Trait>`. Blood trait receivers use explicit
   `r#self: Self` / `mut r#self: Self`.
2. **No `Rc<RefCell<...>>` / interior mutability in application code.** Owned
   executors carry state directly; shared counters/flags use `std.sync.Shared`
   + `Atomic`.
3. **Paths, strings, counters.** `String` -> `str`, `usize` -> `u64`,
   `Path`/`PathBuf` -> `str`, `BTreeMap`/`BTreeSet` -> `Map`/`Set` sorted
   explicitly where iteration order is observable; JSON goes through
   `ae.specgen`.
4. **Filesystem/services.** `std::fs` maps to `std.sys.Fs`; sockets/threads use
   `std.sys.Net`/`std.sys.Threads`; processes use `std.sys.Process`/`spawn_io`;
   tests wrap service bodies in `provide { std.sys.Host, std.sys.Threads.Live }`.
5. **Linear server handles.** Blood has no `Drop`; `ReplayServer`,
   `FixtureServer`, and `IoChild` handles are closed/aborted explicitly or via
   `defer`.
6. **No OS thread pools / thread scopes.** Parallel Test262/WPT runners execute
   deterministically in input order with the same `jobs` clamping semantics.
7. **Timing and CLI.** Durations use `std.time.Duration { ns }`; CLI runners use
   `std.os.args()` (excluding argv[0]) and return the status from `main() -> u8`.
8. **JavaScript arena VM gaps.** `wpt_dom`/`wpt_wasm`/`idlharness` execute real
   scripts through `WindowProxy`/`Realm`, classify honest
   `ERROR`/`FAIL`/`UNSUPPORTED` rows, and never fabricate `PASS`. The arena VM
   does not honor computed property assignment on the global for named frames;
   `publish_named_elements` installs nested-context intrinsics onto the frame
   element and a literal-assignment view object. `wpt_dom` evaluates a runtime
   `var `->`let ` copy of the exported prelude. Stateful `FetchHost` cannot
   carry `std.sys.Fs` through the arena trait boundary, so offline corpus
   `fetch()` remains lexical.
9. **Memory/startup lab capability boundaries.** Pure policy/sampling/gate
   helpers and the startup streaming launch protocol are ported. The memory
   browser session (`ae-shell perf-lab --hold`) and Chrome WebDriver tabs
   session are not available in the Blood kernel/shell port; `measure_aux_tabs`
   and `measure_chrome_tabs` return honest `MemoryError.Harness` capability
   errors so `perf_lab` records unmeasured/failed labs rather than fabricating
   figures. Chrome reference screenshots in `wpt_reftest_runner` spawn Chrome
   via `std.sys.Process` when configured and report per-case `error` when Chrome
   is unavailable.
10. **IDL harness.** `idlharness` uses `ae.webidl` for classification and the
    `wpt_dom` file executor with `run_file_with_fuel`; schema is `/2` with
    `fuel`. The per-run `AstCache` parses each named `.idl` once in a dedicated
    realm with the vendored `webidl2.js`, caches `toJSON` text per interface,
    and appends a sorted chunked suffix that revives `toJSON`/`subtype` and
    shadows `WebIDL2.parse` with cached `JSON.parse`. `--wptserve-*` flags are
    parsed/validated by `wpt_dom_runner`, but the live `run_wptserve` fetch
    bridge cannot cross the pure `FetchHost` trait and returns an honest error
    when selected.
11. **Raster benchmark backend.** Blood `ae-raster` currently exposes the
    deterministic 8x8 `CpuRasterizer` oracle only; there is no
    `FastCpuRasterizer`, SIMD backend, pixel-format option, or thread sweep in
    the public API. `raster_bench` is a real oracle benchmark with the same
    scenes and receipt schema boundaries, while fast/SIMD configuration rows,
    per-config subprocess peak-RSS isolation, and `--single-config fast:*` /
    `--check-oracle fast:*` remain gaps.

## Exact remaining gaps vs upstream `80d9660b`

Test count: upstream Rust reference 363 `#[test]` functions; Blood 369 picked /
369 passed (`r03_renderer` element `scrollTop` active after T229's
scroll-storage change). Blood keeps 10
adaptation/legacy tests beyond the upstream list (memory legacy tests, perf_lab
legacy scaling test, test262_vm module-source test, wpt_dom_runner wptserve flag
test, idlharness AST-cache suffix test, startup legacy cold/spare tests).
Remaining unported or skipped Rust test functions (4):

1. **`src/memory.rs` browser/Chrome tests (4 of 16):**
   `two_tab_browser_content_is_visible_in_tree_pss`,
   `a_renderer_that_died_fails_the_measurement`,
   `a_leaked_document_per_tab_moves_the_per_tab_figure`,
   `chrome_two_tab_session_measures_its_tree` require `AuxTabsSession`
   (`ae-shell perf-lab --hold` protocol), `ChromeTabsSession` (WebDriver), and
   live browser launches; the pure/sampling/fixture-server/gate/host-probe
   tests pass (15 Blood tests with preserved legacy tests). `ChromeConfig`,
   `locate_workspace_binary`, `measure_aux_tabs`, and `measure_chrome_tabs` are
   present as honest helpers.
2. **`tests/r03_renderer.rs`:** all 5 tests are active and passing, including
   `element_scroll_top_changes_pixels_in_child_renderer` (Blood `Element.scrollTop`
   clamps/sets scroll state, the runtime mirrors offsets onto the cloned render
   document, layout attaches the offset to `Fragment.scrollport`, and paint emits the
   scrollport translation). `tests/sandbox_renderer.rs` 5120x2880 first frame and
   decoder-role crash recovery are active and passing.
3. **`src/bin/raster_bench.rs` fast-config parity:** `raster_bench` runs the
   oracle scene benchmark and writes real evidence, but fast/SIMD/format/thread
   configurations, per-config peak-RSS subprocess isolation, and fast
   `--check-oracle` diffs await `FastCpuRasterizer`/`SimdBackend`/`PixelFormat`
   in Blood `ae-raster`.
4. **`src/wpt_dom.rs` `run_wptserve`/test_driver cookie hooks:** depend on a
   live stateful fetch bridge that cannot cross Blood's pure `FetchHost` trait;
   `wpt_dom_runner` parses/validates the `--wptserve-*` flags and errors
   honestly when the bridge is selected. `wpt_server::WptServeClient` itself is
   implemented and tested (4 tests).
5. **`src/test262_vm.rs` minor parity:** async compiled completions and module
   execution per Tier 1/3 are ported; the upstream `install_test262_host` VM API
   is absent (Blood realm setup uses its existing `HOST_262_PRELUDE`), and module
   loop-OSR compiled entries stay honestly unavailable because the arena
   interpreter keeps loops interpreted. The `80d9660b` deferred-boundary and
   refusal-or-region expectations are ported to Blood's honest observation: the
   Tier 2 bare `foo();` call plans a deferred boundary region and completes as
   `Deoptimized` with an `Ok(Throw)` completion, while the variant trace shows
   Tier 2's `refused` helper as a deferred boundary (no refusal trace) and keeps
   Tier 3's typed refusal; guarded-region/bailout telemetry remains honestly
   empty. `tier1_runs_modules_honestly_and_runs_async` passes with the honest OSR
   fallback.
6. **`src/bin/wpt_reftest_runner.rs` Chrome availability:** Chrome oracle
   evaluation, capture, columns, receipt enrichment, pin parsing, and viewport
   clipping are ported and unit-tested; a host without Chrome reports per-case
   `chrome.status = "error"` instead of fabricating oracle evidence.
7. **`src/startup.rs` `real_launches_measure_to_first_frame_and_see_the_control_delay`:**
   the test runs the real streaming launch protocol when `ae-shell` and
   `ae-renderer` binaries are present and skips honestly when no built workspace
   binaries exist; the fake-browser silent-timeout and cold-series refusal tests
   run unconditionally.

## Verification

- `export PATH="$HOME/.blood/bin:$PATH"`
- `cd worktrees/T207/blood-engine`
- `blood check` — ok (workspace)
- `blood check crates/ae-testing` — ok
- `blood test crates/ae-testing` — 369 picked / 369 passed / 0 failed /
  0 skipped / 0 refused (upstream Rust reference: 363 test functions; 10 Blood
  adaptation/legacy extras; 4 upstream test functions remain in gaps above)
- WPT reftest runner (`rel=mismatch` support) on the pinned css-color corpus:
  Blood 321/321 pass (including `t31-color-text-a.xht`, comparison kind
  `mismatch`, 1570 differing pixels / max channel delta 128 against its
  mismatch reference); Rust evidence at `80d9660b` recorded 318/321 with
  `t31-color-text-a.xht` skipped. Targeted and full-suite receipts are saved
  under `parity-runs/blood-wpt-t214/`.
- `blood lint crates/ae-testing` — no lint errors; new code only retains the
  existing `unwired_export` baseline warnings for tested public helpers
