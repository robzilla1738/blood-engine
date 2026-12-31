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
| `src/memory.rs` | `memory.blood`, `memory_tests.blood` | Lab helpers ported: fixture page/grow hook, loopback fixture server, pure `smaps_rollup`/`smaps` PSS parsers, pure process-tree PSS aggregation, host probes, settle band, host-room refusal, marginal/gate evaluation, monkey-patch-free fixture client; real `AuxTabsSession` protocol over `ae-shell perf-lab --hold` and live `measure_aux_tabs`; deterministic `MultiTabMeasurementModel` for in-process multi-tab accounting; `ChromeConfig`, `locate_workspace_binary`, and the real `ChromeTabsSession`/`measure_chrome_tabs` W3C WebDriver Classic protocol over `webdriver_http` (`/status`, `/session`, `/window/new`, `/window/handles`, `/window`, `/url`, `/execute/sync`) with `ChromeTabsSession.connect` for loopback mock endpoints; 22 tests (all 16 upstream tests represented, including the 4 browser/Chrome integration tests plus a real loopback WebDriver protocol test). |
| `src/oracle.rs` | `oracle.blood`, `oracle_tests.blood` | Complete; 5 tests (JS differential outcome helpers, audited explanations, ddmin statement minimizer). |
| `src/startup.rs` | `startup.blood`, `startup_tests.blood` | Launch-series policy complete and real `ae-shell perf-lab --url ...` streaming launch protocol implemented (`measure_launch_within`, `drop_page_cache`, running-browser refusal for cold series); 14 tests (all 11 upstream classes including the two fake-browser real-launch tests, plus preserved legacy cold-start/spare tests; `real_launches_*` skips only when workspace binaries are absent). |
| `src/ipc_fuzz.rs` | `ipc_fuzz.blood`, `ipc_fuzz_tests.blood` | Complete; 5 tests. |
| `src/html5lib.rs` | `html5lib.blood`, `html5lib_tests.blood` | Complete; 11 tests. |
| `src/html5lib_reconciliation.rs` | `html5lib_reconciliation.blood` | Complete reconciliation tables/matchers (owned `Vec` tables in Blood). |
| `src/test262.rs` | `test262.blood`, `test262_tests.blood` | Complete; 14 tests. Includes `Test262TierAccounting`, `completion_passed`, `compiled_coverage`, `tier_cell_state`, per-tier accounting JSON, and upstream tier-accounting tests. |
| `src/test262_vm.rs` | `test262_vm.blood`, `test262_vm_tests.blood` | Arena VM/JIT adaptations; 37 tests (35 Rust tests plus two added adaptation tests). Module graphs preload through `set_module_*_data`; bytes/text/JSON module data covered. `install_test262_host` API installs the `__auxCreateRealm` hook and `$262` prelude; async completions map through compiled Tier 1/3 variants, module execution per tier via `execute_module_for_tier`, and `tier1_runs_modules_honestly_and_runs_async` plus `module_loop_osr_evidence_stays_consistent` assert honest evidence. T261 installs the real `NumericLoopCompiler`/`PeakLoopCompiler` hooks and guarded-region runtime, so Tier 1/2/3 execute compiled cases; the module-loop tests now assert real Tier 1 and Tier 3 compiled entries/iterations (Tier 2 modules stay Unavailable, matching upstream Rust). |
| `src/wpt.rs` | `wpt.blood`, `wpt_tests.blood` | Complete; 4 tests. |
| `src/url_suite.rs` | `url_suite.blood`, `url_suite_tests.blood` | Complete; 3 tests. |
| `src/wpt_dom.rs` | `wpt_dom.blood`, `wpt_dom_prelude.blood`, `wpt_dom_tests.blood` | Complete over the arena DOM platform; 69 tests. Pre-Upload prelude updated to the 80d9660b engine-owned testharness.js subset. `RunOptions.fuel`, `run_file_with_fuel`, one-shot fuel escalation, inferred corpus root, document-markup placeholder preservation, frame attachment/decoration, named frame intrinsics publishing, and 14 upstream tests ported. Added `WptServeRunOptions`, typed `WptDomError.Unsupported`, live `run_wptserve` document/include/runtime-fetch/test_driver execution through the `ae-runtime` script-fetch queue bridged to `WptServeClient`, and a loopback live-server test. |
| `src/wpt_server.rs` | `wpt_server.blood`, `wpt_server_tests.blood` | Implemented over `ae.net` TLS/HTTP1/H2 and `CookieStore`; 5 tests (including empty/clearable cookie query JSON). Consumed by the live `run_wptserve` document/include/fetch/test_driver bridge. |
| `src/wpt_wasm.rs` | `wpt_wasm.blood`, `wpt_wasm_tests.blood` | Complete; 4 tests. |
| `src/wasm_suite.rs` | `wasm_suite.blood`, `wasm_suite_tests.blood` | Complete; 12 tests. |
| `src/wasm_suite/wat.rs` | `wasm_suite/wat.blood`, `wasm_suite/wat_tests.blood` | Complete; 8 tests. |
| `src/wasm_suite/ae_wasm_executor.rs` | `wasm_suite/ae_wasm_executor.blood` | Complete real `ae.wasm` adapter. |
| `src/perf.rs` | `perf.blood`, `perf_tests.blood` | Complete; 13 tests. |
| `src/repeatability.rs` | `repeatability.blood`, `repeatability_tests.blood` | Complete; 7 tests. |
| `src/receipt.rs` | `receipt.blood`, `receipt_tests.blood` | Complete receipt v2 schema, canonical serialization/parsing, validation, golden fixture round-trip/refusal, RFC-3339 timestamp validation, git/host/binary probes, sidecar emission, receipt path mapping; 6 tests. |
| `src/replay.rs` | `replay.blood`, `replay_tests.blood` | Complete recorded corpus parser, base64 decode, loopback replay HTTP/1.1 server with persistent connections and deterministic 404; 4 tests. |
| `src/idlharness.rs` | `idlharness.blood` | Schema/2 + `fuel` + `run_file_with_fuel`; upstream `AstCache` (`PARSER_LIBRARY`, `JSON_CHUNK`, per-run cached `WebIDL2.parse` AST JSON, sorted chunked JSON suffix with `toJSON`/`subtype` revival and `WebIDL2.parse` shadowing) ported and tested. |
| `src/bin/*.rs` | `bin/*.blood` + `bin/*_tests.blood` | `html5lib_runner` (+2 tests, receipt emission, `.test` filtering), `wast_runner` (+2), `test262_runner` (receipt emission + corpus revision probe), `jit_diff` (+1), `wpt_dom_runner` (`--fuel`, `--wptserve-*` flags parse/validation, `wptserve_options` mapping, typed `run_wptserve` path, receipt emission, +2 tests), `wpt_wasm_runner`/`perf_harness`/`repeatability_runner` (receipt emission), `wpt_idlharness_runner` (3 tests), `perf_lab` (schema/2 gates, negative controls, Chrome config/flags, lab receipt/JSON, all 7 upstream tests + legacy scaling test), `js_micro` (manifest loader, Aux Realm samples, Chrome JIT/JITless invocation, stats/scaling/checksums, receipt JSON and summary; 4 tests), `wpt_reftest_runner` (mismatch inequality/mixed references, Chrome oracle capture/eval/columns, URL encoding/pin parsing, 800x600 viewport clipping, v2 sidecar receipt with columns; 30 tests matching Rust), `replay_bench` (measure/serve runner over ReplayCorpus/ReplayServer/render_url with phase trace and receipt), `raster_bench` (full oracle + fast config sweep over `FastCpuRasterizer`: thread counts, `rgba8`/`rgba-f16`/`rgba-f32`, scalar/SIMD, analytic/ss8; per-config child subprocess isolation with macOS `/usr/bin/time -l` peak-RSS parsing; `--single-config` and `--check-oracle` fast diffs; 4 tests). |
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
   helpers, Linux `smaps_rollup`/`smaps` PSS parsers, process-tree PSS
   aggregation, the startup streaming launch protocol, and the real
   `AuxTabsSession` line protocol over `ae-shell perf-lab --hold` are ported;
   `measure_aux_tabs` launches, grows, settles, checks renderer liveness, and
   shuts down a live session. For deterministic tests, `MultiTabMeasurementModel`
   exercises the same tree accounting, growth, leak, liveness, and measurement
   semantics in-process. `ChromeTabsSession.connect` attaches to a real loopback
   WebDriver endpoint (exercised by a mock HTTP server in tests through the
   `ae-devtools` HTTP request parser/response renderer), and
   `ChromeTabsSession.launch` spawns the configured `chromedriver`, waits for
   `/status`, opens the session, discovers the Chrome root pid by its unique
   profile command-line marker, and shuts the driver down. When the configured
   driver binary is unavailable, launch/measure return an honest
   `MemoryError.Harness` error naming Chrome WebDriver; `perf_lab` records the
   Chrome lab unmeasured rather than fabricating a figure. Chrome reference
   screenshots in `wpt_reftest_runner` spawn Chrome via `std.sys.Process` when
   configured and report per-case `error` when Chrome is unavailable.
10. **IDL harness.** `idlharness` uses `ae.webidl` for classification and the
    `wpt_dom` file executor with `run_file_with_fuel`; schema is `/2` with
    `fuel`. The per-run `AstCache` parses each named `.idl` once in a dedicated
    realm with the vendored `webidl2.js`, caches `toJSON` text per interface,
    and appends a sorted chunked suffix that revives `toJSON`/`subtype` and
    shadows `WebIDL2.parse` with cached `JSON.parse`. `--wptserve-*` flags are
    parsed/validated by `wpt_dom_runner` and mapped to `WptServeRunOptions`;
    `run_wptserve` validates the URL scheme and CA bundle, fetches the document
    and external includes through `WptServeClient`, installs the `ae-runtime`
    script-fetch queue bridge, drains queued `fetch()`/`test_driver` calls
    through the stateful client (cookies, redirects, credentials), and settles
    their promises in the realm. The `test_driver` cookie hook script installs
    the nonce-scoped browser-side delegates over that bridge.
11. **Raster benchmark backend.** Blood `ae-raster` exposes both the exact 8x8
    `CpuRasterizer` oracle and `FastCpuRasterizer` with `FastRasterOptions`
    (`tile_size`, threads, `PixelFormat`, `SimdBackend`, analytic AA).
    `raster_bench` runs the full upstream config list (`oracle`, per-thread
    `fast:rgba-f16:simd:analytic:N`, scalar, ss8, `rgba8`, `rgba-f32`), isolates
    each config in a child subprocess via `--single-config` (macOS peak RSS is
    parsed from `/usr/bin/time -l`; Linux leaves `peakRssBytes` null as upstream
    does), and implements `--check-oracle` diffs for every fast config.

## Exact remaining gaps vs upstream `80d9660b`

Test count: upstream Rust reference 363 `#[test]` functions; Blood 387 picked /
387 passed / 0 failed / 0 skipped / 0 refused (T274). Every upstream test
function is represented; Blood keeps 24 adaptation/legacy tests beyond the
upstream list (memory legacy/smaps parser/protocol/model tests and the loopback
Chrome WebDriver protocol test, raster_bench config and subprocess tests,
test262_vm host-install and module-loop evidence tests, wpt_dom run_wptserve
validation/live/cookie-hook tests, wpt_dom_runner option mapping, wpt_server
cookie-query test, plus the existing startup legacy, perf_lab legacy,
idlharness suffix, and module-source tests).

Remaining unported or skipped **Rust test functions**: 0.

Remaining honest behavioral gaps:

1. **`src/memory.rs` live Chrome binary not present in CI:** the four upstream
   browser/Chrome tests are ported with their assertions:
   `two_tab_browser_content_is_visible_in_tree_pss`,
   `a_renderer_that_died_fails_the_measurement`,
   `a_leaked_document_per_tab_moves_the_per_tab_figure`, and
   `chrome_two_tab_session_measures_its_tree`. The first three run over
   `MultiTabMeasurementModel` (real tree accounting/leak/liveness semantics),
   and `AuxTabsSession` is additionally exercised over a real fake-browser child
   process speaking the `perf-lab --hold` protocol. The Chrome contract is now
   implemented over the real WebDriver HTTP protocol: `ChromeTabsSession.launch`
   spawns `chromedriver`, waits for `/status`, opens the session, creates tabs,
   navigates each with the deterministic seed, checks `document.readyState` and
   grows/lays out content via `/execute/sync`, and discovers the Chrome pid;
   `ChromeTabsSession.connect` attaches to an existing driver endpoint and a
   loopback mock WebDriver server test exercises `/status`, `/session`,
   `/window/new`, `/window/handles`, `/window`, `/url`, `/execute/sync`, and
   `DELETE /session`, plus Linux PSS settlement through `measure_chrome_session`.
   A host with no Chrome/chromedriver binary still returns an honest
   `MemoryError.Harness` "Chrome WebDriver chromedriver unavailable" capability
   error instead of fabricating a figure.
2. **`tests/r03_renderer.rs` and `tests/sandbox_renderer.rs`:** all active and
   passing (golden byte parity, CSSOM/adopted sheets plus `srcdoc` iframe,
   >256 KiB HTML with brokered fonts, cross-site font parity, element
   `scrollTop`, spare-pool launch, cross-site frame/process topology,
   5120x2880 first frame, decoder SHM/crash recovery).
3. **`src/wpt_dom.rs` live `run_wptserve` execution:** implemented and tested
   against a loopback HTTP server: document fetch, external include fetch,
   runtime `fetch()`, `Set-Cookie` storage, and nonce-scoped `test_driver`
   `get_all_cookies`/`get_named_cookie`/`delete_all_cookies` hooks execute
   through the `ae-runtime` script-fetch queue and `WptServeClient`. HTTPS/H2
   paths use the same `WptServeClient` TLS/H2 transport with CA verification;
   the loopback test exercises HTTP/1.1. A transport failure is reported as a
   `<file>` ERROR with `wptserve-fetch-error`, never a fabricated pass.
4. **`src/test262_vm.rs` tier and module JIT evidence:** `install_test262_host`
   is a public ae-testing API installing the realm hook and `$262` prelude
   (tested, including `$262.createRealm`). T261 wired the executable VM
   loop-OSR and guarded-region hooks: the tier runner installs
   `NumericLoopCompiler` after the harness for Tier 1 and `PeakLoopCompiler`
   for Tier 3, and `eval_tier1_programs_report` executes the planned regions.
   Module tests with hot loops now earn real compiled entries/iterations and the
   tests assert Tier 1 (992 entries/iterations) and Tier 3 Osr evidence; Tier 2
   module tests stay Unavailable with the upstream Rust reason
   ("module tests need per-module guarded region planning"). Tier 0 remains the
   exact interpreter oracle and keeps 1328/1328 on the nine-suite scope. T261
   nine-suite runner evidence (`--tier all --jobs 3`, JSON reports written under
   the session parity-runs directory; receipt emission refused only because the
   task worktree is uncommitted/dirty): Tier 0 1328/1328; Tier 1 337/1328 passed
   (337 emitted, 974 deoptimized, 17 unavailable); Tier 2 1281/1328 passed
   (1281 emitted, 30 deoptimized, 17 unavailable); Tier 3 883/1328 passed
   (883 emitted, 272 deoptimized, 173 unavailable); no wrong/failed/harness-error
   accounting; Tier 2 matches Rust on less-than 45/45, modulus 40/40, while
   22/38, array-map 216/216, array-filter 242/242 (remaining deltas are planner
   guard/refusal subset differences, not fabricated passes).
5. **`src/bin/wpt_reftest_runner.rs` Chrome availability:** Chrome oracle
   evaluation, capture, columns, receipt enrichment, pin parsing, and viewport
   clipping are ported and unit-tested; a host without Chrome reports per-case
   `chrome.status = "error"` instead of fabricating oracle evidence.
6. **`src/startup.rs` `real_launches_measure_to_first_frame_and_see_the_control_delay`:**
   the test runs the real streaming launch protocol when `ae-shell` and
   `ae-renderer` binaries are present and skips honestly when no built workspace
   binaries exist; the fake-browser silent-timeout and cold-series refusal tests
   run unconditionally.
7. **Raster benchmark peak RSS on Linux:** matches upstream, which records
   `peakRssBytes = null` on non-macOS hosts (macOS parses `/usr/bin/time -l`).

## Verification

- `export PATH="$HOME/.blood/bin:$PATH"`
- `cd worktrees/T274/blood-engine`
- `blood check` — ok (workspace)
- `blood check crates/ae-testing` — ok
- `blood test crates/ae-testing --timeout 180` — 387 picked / 387 passed /
  0 failed / 0 skipped / 0 refused (upstream Rust reference: 363 test
  functions; 24 Blood adaptation/legacy extras; 0 upstream test functions
  unported)
- `blood test crates/ae-devtools --timeout 180` — 20 picked / 20 passed /
  0 failed / 0 skipped / 0 refused
- WPT reftest runner (`rel=mismatch` support) on the pinned css-color corpus:
  Blood 321/321 pass (including `t31-color-text-a.xht`, comparison kind
  `mismatch`, 1570 differing pixels / max channel delta 128 against its
  mismatch reference); Rust evidence at `80d9660b` recorded 318/321 with
  `t31-color-text-a.xht` skipped. Targeted and full-suite receipts are saved
  under `parity-runs/blood-wpt-t214/`.
- `blood lint crates/ae-testing` — no lint errors; new code only retains the
  existing `unwired_export` baseline warnings for tested public helpers
