# Testing

Blood Engine 0.1.0 uses Blood's built-in test runner (`test "..."` blocks) and
workspace-wide `blood check` / `blood test` / `blood lint` commands. Run all
commands from `blood-engine/` so workspace-relative fixture paths resolve.

## Commands

```sh
export PATH="$HOME/.blood/bin:$PATH"
cd blood-engine

blood check                        # typecheck & ownership for whole workspace
blood test                         # whole workspace test suite
blood test fuzz                    # fuzz package tests
blood test fuzz --fuzz 8           # fuzz package tests + VM fuzz search
blood lint                         # style/soundness/dead-code lints

blood check crates/ae-net          # one package graph
blood test crates/ae-net           # one package graph (includes transitive tests)
blood test -k "idna"               # filter by test title text
blood test --list                  # list selected test names
blood lint crates/ae-net           # scoped lint
blood lint --json                  # machine-readable findings
```

`blood test` accepts multiple `TARGET...` paths, `-k TEXT` (repeatable),
`--exact`, `--list`, `--failed`, `--last`, `--seed`/`--seeds`/`--fuzz` for
property/fuzz tests, and other flags shown by `blood test --help`. `blood check`
accepts `PATH|SYM...` targets. `blood lint` accepts `NAME|FILE...` targets and
`--json`, `--fix [--dry-run]`, and `--dead`.

A scoped `blood test crates/<name>` query is graph-scoped: it picks the
package's local tests plus transitive tests from test dependencies (reported as
`omitted=...` for the rest of the workspace). For example
`blood test crates/ae-testing` picks 390 tests (390 passed / 0 skipped) while
its local non-skipped declarations are 390, and the full `blood test` runs each
local declaration once. Package-attached test counts in the documentation are
local non-skipped source declarations, which is also what the `xtask status`
numeric-claim audit checks.

### Recorded verification snapshot (2027-01-02, code tree at 0c69d1332)

Taken from `blood-engine/` at code tree `0c69d1332` (final verified tree;
docs/evidence commit `7c5d0308b`; includes T149–T278, window chrome redesign,
Retina rendering, nested-call automatic GC collection, arrow lexical capture,
DOM snapshot cleanup, and entropy-seeded realm fixes) on macOS arm64 with
Blood 0.0.26:

```text
$ blood check
ok: check

$ blood test --timeout 300
...
ok listed=0 picked=6557 executed=4827 passed=6557 failed=0 skipped=8 refused=0 cached=1730

$ blood test fuzz --fuzz 8   # abridged
... 88 seeded targets each pass cases=8 ...
ok listed=0 picked=88 executed=88 passed=88 failed=0 skipped=174 refused=0

$ blood lint --json
{"schema_version":1,"count":2896,"errors":0,"warnings":259,"advice":2637,...}
(exit status 1 because warnings/advice exist)
```

Source declarations total 6,565: 6,558 non-skipped plus 7 `@skip`. The macOS
run picks 6,557 (the Linux-only Vulkan test is not picked and is reported
skipped) and reports 8 runtime skips. Final GitHub Actions run `53320817079`
passed all six check/test jobs: macOS arm64 `picked=6557 passed=6557 skipped=8
cached=2527`; Linux arm64 and Linux x86-64 each `picked=6508 passed=6508
skipped=57 cached=2527`. Earlier Docker evidence: fresh Docker **Ubuntu 24.04
arm64** (native arm64, Blood 0.0.26 linux-arm64) wave-2 run on the merged tree
was 6,445 picked / 6,445 passed / 0 failed / 57 skipped / 0 refused (`blood
check` ok); a prior cloud Linux x86_64 Ubuntu 24.04 VM run on the GC/crypto
tree was 6,448 picked / 6,448 passed / 0 failed / 57 skipped / 0 refused (`blood
check` ok; see [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md); active
Linux verification now runs on GitHub-hosted CI and E2B Linux; the
pre-wave-2 tree passed 6,105/6,105 with 125 skips). Earlier live x86_64 Ubuntu
24.04 evidence (pre-wave) was 4,542 passed / 0 failed / 37 macOS-only skips /
0 refused with the Linux-only Vulkan test passed on lavapipe, and T138/T141
aarch64 Docker seccomp/Landlock probes succeeded. Details and the fixlog are in
[CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md).

There were no failures in the recorded macOS full run. If the test verdict
store is warm, `executed` is smaller and a `cached` count is reported;
picked/passed/failed/skipped are the tracked numbers. The current snapshot
numbers are also in [STATUS.md](STATUS.md). Conformance evidence for the T237
Test262 tier0, T243 WPT, and T265 Test262 selected-scope tier1–3 runs is
recorded in [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md).

### GC stress mode

`Realm.set_gc_stress(true)` forces automatic collection at every
allocation-triggered safepoint (threshold 1 instead of the adaptive budget).
`test262_runner --gc-stress` enables it for each Test262 realm.
`Realm.set_auto_gc(false)` still disables automatic collection; explicit
`collect_minor`/`collect_major` remain available. Automatic collection runs at
interpreter safepoints at the top level and in nested interpreter frames whose
ancestor frames are rooted at call boundaries (`gc_rooted_frames >=
run_frame_depth - 1`), while `native_call_depth == 0`. Suspended frames,
activation environments, awaiting values, and async result promises stay rooted
across `await` thenable adoption (`attach_await`); native constructors, proxy
traps, coercion hooks, and unrooted native callbacks suppress nested collection
so their Blood-local temporaries are never swept, while `Function.prototype.call`/
`apply`, bound functions, and Array iteration callbacks (`forEach`, `map`,
`filter`, `reduce`, `sort`) explicitly root helper state and permit collection
inside user callbacks. Plain script calls use heap frames up to `MAX_CALL_DEPTH` 16,384 (deeper recursion
throws `RangeError` and restores `call_depth`), while native re-entry stays
capped at 128; the `nested calls collect
automatically and record peak live cells` test covers nested collection, peak
live cells, reachable globals, and depth-limit cleanup after a nested call, the
`webpack-style bundle callbacks collect and preserve results` test covers the
webpack-style module allocation bundle, and the GC stress test covers
thenable-await frames, native constructor iterables, and callback GC stress.
Stress verification on `14c369c39`: the `ae-js-vm` package passed **284/284**
tests with stress collection forced on (`Interp.new` stress default in that
run; `parity-runs/final/js-vm-gc-stress.log`), and the selected 9-suite Test262
tier0 scope passed **1,328/1,328** with `--gc-stress` and 0 failed/0 harness
errors (`parity-runs/final/gc-stress-test262-final/`). On the final tree at
`028245b1b` (`test262_runner` binary sha256
`8a27535356e0e601c537a3c8901c6a7c9a4dea8e5ceffc4ed8fad6da8f9823cf`),
`crates/ae-js-vm` passed **288/288** tests including the GC-stress thenable,
spread, and native-constructor assertions, and the selected 9-suite tier0
scope again passed **1,328/1,328** with 0 failed / 0 harness errors
(`parity-runs/final/gc-stress-test262-item8/`). Final verification on
`0c69d1332` (`test262_runner` binary sha256
`e376b2378ad85edf5e9af8a959ac7cd23707d456061b05fd5d0e1bd30bc05240`) passed
**1,328/1,328** across all nine suites with clean receipts
(`evidence/conformance/gc-stress-test262-2027-01-02/`).

### Intentional/document gaps skips

`blood test` reports 8 skipped tests on macOS arm64 (7 `@skip` declarations
plus the Linux-only `ae-gpu` test skipped by target OS):

| Package | Test | Reason |
| --- | --- | --- |
| `ae.gpu` | `ae.gpu.live linux vulkan portable device computes via wgsl spirv` | target os mismatch (requires linux) |
| `ae.page` | `ae.page.golden_pages regenerate_goldens` | writes testdata/golden; run manually to regenerate |
| `ae.render` | `ae.render.tree.tests paired cached versus uncached timing` | manual measurement: paired cached vs uncached build timing |
| `ae.render` | `ae.render.tree.timing resolve cost grid full` | full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node |
| `ae.shell` | `ae.shell.headless.golden_pages regenerate_goldens` | writes testdata/golden; run manually to regenerate |
| `ae.storage` | `ae.storage.kv.crash wal crash recovery 100k points` | 100,000 crash points gate; run with --release -- --ignored |
| `ae.storage` | `ae.storage.kv.scaling commit cost 1mib vs 1gib within 10 percent` | writes a 1 GiB database; run with --release -- --ignored |
| `ae.style` | `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` | relative scoped selectors gain :scope specificity in ae-css desugaring |

All skips are excluded from picked/passed totals. `ae-page` and
`ae-shell-headless` each account for 1 skipped declaration (the manual golden
helper), `ae-storage-kv` for 2 upstream `#[ignore]` heavy gates,
`ae-render-tree` for 2 timing harnesses, `ae-style` for 1 WPT
relative-specificity skip, and `ae-gpu` for the Linux-only Vulkan test.

## Fuzz targets

The `fuzz` package (`blood-engine/fuzz/`, workspace member `fuzz`) ports all
62 upstream libFuzzer targets at `80d9660b` and adds 26 Blood-only targets:
`jit_diff` and 25 extended parser/codec/network targets (`codec_image_decode`,
`codec_exif_meta`, `codec_bmp_ico_cmyk_gainmap`, `css_selector_match`,
`css_shape_parse`, `extensions_manifest_match`, `idl_parse_validate_generate`,
`ipc_v6_codec`, `net_dns_decode`, `net_http1_h2_decode`,
`net_mime_cookie_decode`, `net_ocsp_crl_decode`, `net_proxy_decode`,
`net_quic_h3_decode`, `net_tls_ct_crlite_ech`, `net_tls_x509_decode`,
`pdf_extract`, `pdf_filter_chain`, `pdf_render_parse`, `regex_linear_heavy`,
`storage_idb_wire`, `text_color_tables`, `text_font_linebreak`,
`text_woff_colrv1`, and `webdriver_http_bidi_parse`). It contains **262 tests
total**: 88 seeded targets (one `(seed: u64, mut t: std.Tape)` test per target,
86 total-decoder targets plus `jit_diff`'s tape-driven expression generator)
and 174 deterministic non-seeded tests, with all 82 upstream seed files copied
under `fuzz/seeds/` across 42 target seed directories. `fuzz/registry.json`
and `fuzz/check_coverage.py` validate the 56 crates/88 targets mapping. See
[`../fuzz/README.md`](../fuzz/README.md) for the complete target-to-entry-point
table and URL structural invariants.

```sh
blood check fuzz
blood test fuzz
blood test fuzz --fuzz 8
blood test fuzz -k "css_parse taped totality" --fuzz 8
```

`--fuzz N|Ns` runs a VM candidate search (`N`) or timed search (`Ns`) over tests
that take a seed/tape; it requires the VM engine (the default). The workspace
suite (`blood test`) includes the deterministic `fuzz` tests; the explicit
`--fuzz` run exercises all 88 seeded targets for 8 cases each and skips the 174
non-seeded tests. The `fuzz` manifest keeps `ae-testing` in `test_deps` and
places `ipc_schema_decode.blood` in its `Test` batch so `ae-testing`'s
program-root capability rules stay satisfied while the IPC target still calls
`ae.testing.ipc_fuzz.mutate_valid_frame_structured`.

## Test conventions

- **Placement.** Small crates and modules put `test "..."` blocks directly in
  the `.blood` source file (mirroring Rust `#[cfg(test)]`); larger suites use
  `*_tests.blood` siblings. Test-only shared helpers live in `test_support.blood`
  (for example `ae-a11y`, `ae-layout`) or at the bottom of the test file.
- **Namespace.** Every `.blood` file starts with `namespace <package namespace>`
  (for `ae-testing` submodules use `ae.testing.<module>`; `fuzz` files share
  `namespace fuzz`). Tests inherit the file's namespace; the runner reports
  qualified names such as `ae.render.tree.tests ...`.
- **Titles.** Use a unique, descriptive `test "..."` title. Ported tests keep
  the Rust test's intent and, where practical, its name; adapted tests state
  why they differ in a comment or in the package `PORT_STATUS.md`.
- **Assertions and failures.** Use `assert` expressions and `?` to propagate
  `fails`/`Result` values inside test blocks. Blood tests report failures
  without panicking across FFI boundaries.
- **Skips.** Annotate with `@skip("reason")` immediately above the test. Do not
  use skips to hide missing functionality; record the gap in `PORT_STATUS.md`
  or the test comment. Unported tests are documented as gaps, not turned into
  no-op passing tests.
- **Services.** Tests that touch filesystem, network, clock, randomness, or
  environment wrap their body in a service provider, for example:

  ```blood
  test "workspace root walks up to the ledger marker" {
      provide { std.sys.MemFs } {
          // ...
      }
  }
  ```

  Filesystem tests use `std.sys.MemFs` or `provide { std.sys.Host } { ... }`;
  live loopback tests provide `std.sys.Net`, `std.sys.Clock`, `std.sys.Dns`,
  and `std.sys.Threads` as needed. The public headless render entry points
  (`render_html`, `render_xhtml`, `render_url`, `render_live_document*`) now
  require `std.sys.Threads` for bounded worker-thread prefetch; callers and
  tests provide `std.sys.Threads.Live` (and `cli.headless.main` needs both
  `std.sys.Random` and `std.sys.Threads`). Native `ae-gpu` tests/programs require an
  `allow_ffi: true` root and `provide { ae.gpu.MetalFfi, ae.gpu.VulkanFfi }`;
  workspace manifests grant `allow_ffi: true` on `ae-gpu` in `ae-raster`,
  `ae-compositor`, `ae-webgpu`, and `ae-paint`, and on `ae-gpu`/`ae-raster`/
  `ae-compositor`/`ae-paint` in `ae-shell`, whose test/`main` roots provide
  both `MetalFfi` and `VulkanFfi`. Opt-in `ae-sandbox` Linux enforcement
  (`LinuxSandboxFfi`),
  `ae-net` macOS Keychain (`KeychainFfi`), and `ae-text` CoreText
  (`CoreTextFfi`) require the caller to add the matching capability/provide
  row; the committed workspace tests exercise only the pure/stub paths for
  those opt-in bridges.
- **Seeded/tape tests.** `(seed: u64)` runs seeds 0–7; `(seed: u64, mut t:
  std.Tape)` draws from the tape and supports `--fuzz`/`--replay`/shrinking.
  Keep tape-based tests deterministic and bounded.
- **Adapted tests.** Where the arena VM, missing host retention, or trait-object
  limits prevent asserting Rust's exact JS result, tests assert host-level
  equivalents, direct compiler/leaf invariants, or parity with actual Tier 0
  `Realm.eval` behavior. Inputs are not silently changed. A test that asserts
  an old arena-VM gap can become stale when `ae-js-vm` improves; after any
  `ae-js-vm` change run the **whole** `blood test` suite and update the
  observed expectations (see [PORTING.md](PORTING.md#updating-adapted-tests)).
- **Determinism.** Tests avoid host-clock, scheduler, and thread-order
  dependence; `ae-testing` runners execute deterministically in input order
  with no OS thread pools. Timing-grid tests are `@skip` unless explicitly run
  for measurement.

## Fixtures and test data

Blood tests are self-contained. They never require an untracked `.corpora/`
checkout (which worktrees do not have); corpus slices are either embedded in
`.blood` data files or committed under package `testdata/` directories.

| Package | Vendored fixtures / embedded corpora |
| --- | --- |
| `ae-style` | `crates/ae-style/testdata/wpt/css/css-cascade/` and `crates/ae-style/testdata/wpt/css/selectors/` (WPT cascade and selector cases) |
| `ae-testing` | `testdata/wpt-dom/`, `testdata/wpt-dom-external/`, `testdata/wpt-wasm/`, `testdata/wpt/css/selectors/`, `testdata/idlharness/`, `testdata/receipt-v2/`, `testdata/replay-corpus/` (curated DOM/WASM/selector/idlharness/receipt/replay fixtures) |
| `ae-shell-headless` | `testdata/pages/` HTML fixtures, `testdata/golden/` PNG goldens, `testdata/codec/` image samples, `testdata/fonts/` Ahem-metric face + CSS, `testdata/color-profile/swap.icc` synthetic ICC fixture, and `testdata/wpt/` vendored selection/filters reftest fixtures and common scripts |
| `ae-css` | `testdata/css-syntax/` WPT CSS Syntax slices |
| `ae-encoding` | `testdata/encoding/` html5lib slices and `testdata/wpt_encoding/` (encodings.js/single-byte-decoder.js for the 3,889-row WPT runner); tables/vectors from `encoding_rs` 0.8.44 |
| `ae-a11y` | `accname_wpt_data.blood` and `wpt_a11y_corpus_data.blood` (full pinned static WPT a11y corpus: 1,188 rows across 75 embedded files) |
| `ae-net` | `testdata/wpt/mimesniff/mime-types/` MIME type slice |
| `ae-text` | `testdata/fonts/` generated OpenType/CFF/CFF2/GSUB/GPOS/Variation fixture fonts plus inline outline bytes |
| `ae-ipc-schema` | generated/v5/vest codec fixtures under `testdata/` |

Other large data sets are embedded directly as generated `.blood` constants or
inline test-corpora arrays:

- `ae-url`: `idna_data.blood` and `nfc_data.blood` (Unicode 18.0),
  `psl_data.blood` (latest PSL, 10,637 rules), full WPT corpora in
  `idna_corpus_tests.blood` (2,675 IdnaTestV2 rows),
  `urltestdata_corpus_tests.blood` (976 rows),
  `percent_encoding_corpus_tests.blood`, and `toascii_corpus_tests.blood` (93
  embedded rows).
- `ae-regex`: `unicode_data.blood`, `unicode17.blood`, emoji sequences
  (Unicode 17 property data).
- `ae-text`: `unicode_data.blood` (Unicode 18.0 case/grapheme tables), builtin
  font tables, and `testdata/fonts/`.
- `ae-encoding`: `encoding_data.blood` (encoding_rs 0.8.44 derived WHATWG
  tables for single-byte, Big5, Shift_JIS, EUC-JP, GBK/gb18030, EUC-KR, and
  ISO-2022-JP).
- `ae-js-vm`: `intl/cldr49/data.blood`, `native.blood`/`native_stdlib.blood`.
- `ae-a11y`: `accname_wpt_data.blood` and `wpt_a11y_corpus_data.blood`.
- `ae-net`: `hpack_huffman_table.blood`, `hpack_static_table.blood`,
  `h3_qpack_static.blood`, `wpt_fetch_rows.blood`, and
  `test_tls_fixture_ext.blood` X.509/TLS test fixtures.
- `ae-codec`: generated/embedded PNG/GIF/WebP/JPEG fixtures built in tests
  (including 16-bit/Adam7 PNG and animated WebP/GIF coverage); no external
  files are read.

Guidelines for fixtures:

- Keep fixtures committed inside the package that uses them; path constants
  should be relative to `blood-engine/` (for example
  `crates/ae-style/testdata/...`).
- Prefer small, curated slices that exercise the ported behavior; do not make
  tests depend on external downloads, `/tmp` state, or `.corpora`. Full
  embedded corpora (URL/IDNA) are committed as `.blood` data.
- Keep upstream notices/licenses with copied fixtures; the
  [`THIRD_PARTY.md`](../THIRD_PARTY.md) records third-party data and WPT/
  html5lib terms.
- Goldens are byte comparisons where behavior matches. T95 made `ae-raster`
  match Rust fractional-edge coverage, so the `ae-shell-headless`
  `inline.png`, `block.png`, and `flex-grid.png` goldens are byte-exact; the
  T97 golden tests assert exact byte equality.
- T97 vendored the WPT selection-highlight and filters-under-opacity reftest
  fixtures under `ae-shell-headless/testdata/wpt/` so those cases run without an
  untracked `.corpora` checkout.

## Lint status

`blood lint --json` currently reports **0 errors** and **2,896 findings**:
259 warnings and 2,637 advice entries on current main at this snapshot.
Exit status is 1 because findings exist. This is measurable debt from the
parity waves; check/test remain green and no lint config disables were added.

| Rule | Severity | Count | Notes |
| --- | --- | ---: | --- |
| `needless_clone` | advice (10 warnings) | 2,278 | Value-semantics clones in ports |
| `unwired_export` | warning | 138 | Public test/fuzz/harness/CLI exports |
| `shadowed_param` | advice | 99 | Nested parameter names |
| `unmarked_copy` | advice | 80 | Public copyable API shape |
| `clone_in_loop` | warning | 50 | Mechanical clone cleanup |
| `bool_param_flag` | advice | 40 | Public bool-parameter API shape |
| `unused_needs` | advice | 39 | Service rows |
| `unused_fails` | advice | 38 | Failure sets |
| `manual_for_else` | advice | 31 | Loop/else style |
| `redundant_self_copy` | warning | 27 | Mechanical self-copy |
| `large_copy_struct` | advice | 17 | Public API shape |
| `sleep_in_test` | warning | 15 | Test timing hygiene |
| `swappable_str_params` | advice | 9 | Public API shape |
| `unused_local` | warning | 7 | Dead local bindings |
| `silent_catch` | warning | 7 | Catch handling |
| `clone_then_clear` | advice | 6 | Mechanical clone cleanup |
| `empty_catch_swallow` | warning | 4 | Catch handling |
| `while_push_grow` | advice | 4 | Mechanical loop cleanup |
| `redundant_overflow_wrap` | advice | 2 | Wrapping arithmetic annotation |
| `conditional_assert` | warning | 1 | Test assertion shape |
| `map_double_probe` | advice | 1 | Logic simplification |
| `needless_get_cloned` | advice | 1 | Mechanical clone cleanup |
| `silent_try_discard` | advice | 1 | Failure handling |
| `reverse_pop_drain` | advice | 1 | Mechanical loop cleanup |

By tier: correctness 173, style 336, perf 2,387. By package: `ae-shell` 656,
`ae-page` 313, `ae-testing` 289, `ae-js-vm` 279, `ae-layout` 183,
`ae-storage` 181, `fuzz` 146, `ae-style` 129, `ae-paint` 98, `ae-embed` 95,
`ae-shell-headless` 91, `ae-ipc-schema` 85, `ae-text` 80, `ae-css` 64,
`ae-kernel` 52, `ae-runtime` 29, `ae-specgen` 19, `ae-net` 18, `ae-jit` 14,
`ae-renderer` 13, `ae-codegen` 12, `ae-render-tree` 11, `ae-ipc` 10,
`ae-js-syntax` 9, `ae-appkit` 6, `ae-raster` 3, 2 each in `ae-a11y`,
`ae-extensions`, `ae-js-bytecode`, `ae-sandbox`, and single findings in
`ae-dom`, `ae-embed-ffi`, `ae-wasm`. `ae-pdf` and many others are at 0.

Notes:

- There is no `blood-lint.json` configuration in the workspace. Blood supports
  an optional `blood-lint.json` with `allow`, `affine`, `lexicon`, and
  `cache_keys` settings; adding one is a policy change, not part of routine
  porting.
- `blood lint --fix` exists but was not applied wholesale. Cleanup remains a
  focused per-package effort, non-test source first, leaving generated data
  tables, adapted test harnesses, and test blocks alone unless a change is
  behavior-neutral.
- `blood lint` findings do not fail `blood check` or `blood test`. Still re-run
  `blood lint <changed package>` after edits and avoid introducing new errors
  in non-test source. This snapshot was refreshed in T279 after the wave-2 gap
  closures.

## Documentation links

Release checks verify that every relative Markdown link and heading anchor in
`blood-engine/README.md`, `blood-engine/CHANGELOG.md`,
`blood-engine/fuzz/README.md`, and `blood-engine/docs/*.md` resolves; the
current tree has 216 relative Markdown links, 149 heading anchors (30 anchor
references), and 29 external link occurrences (26 inline HTTP(S), one
reference-style shortcut/definition pair, and one autolink); the local checker
reports 0 broken relative links
or anchors (absolute upstream links are checked by format/shape, not fetched).
The link checker is a small local/temporary script and is not committed; run
it before hand-off and fix any broken path or renamed heading (for example
anchor links into [TESTING.md](#lint-status) or [PARITY.md](PARITY.md)). The
`xtask status` audit also checks relative paths in `docs/STATUS.md` and
`README.md`, workspace membership, and package-attached numeric test-count
claims against non-skipped source `test "..."` declarations (currently 6,558
non-skipped declarations; the macOS full run picks 6,557 because the
Linux-only Vulkan test is skipped on macOS). Also confirm
[CRATE_MAP.md](CRATE_MAP.md) lists all
61 entries: 56 crates plus `xtask`, `bindings`, `devtools-ui`, `fuzz`, and
`cli`. The
upstream Aux Engine repository's
[`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md)
links to this Blood Engine edition.

## Verification checklist

Before handing off a change:

1. `blood check` from `blood-engine/` (whole workspace).
2. `blood check crates/<changed-crate>` and `blood test crates/<changed-crate>`
   for fast iteration.
3. `blood test` for the whole workspace — required after `ae-js-vm` or shared
   package changes because adapted tests are sensitive to VM behavior.
4. `blood test fuzz --fuzz 8` when touching decoders/parsers, `fuzz`,
   `ae-js-vm`, or `ae-jit` behavior used by the JIT differential harness.
5. `blood lint` (or scoped `blood lint crates/<changed-crate>`): confirm 0
   errors and no unexpected new violations.
6. Update the relevant `PORT_STATUS.md`, `docs/STATUS.md`, `docs/PARITY.md`,
   `docs/CRATE_MAP.md`, `README.md` numbers, and `CHANGELOG.md` as needed; run
   the Markdown link/anchor check and the `xtask status` audits; follow
   [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) for a release snapshot.

The Rust reference verification (`cargo xtask verify`) is separate and is not
part of Blood Engine's check/test commands. The Blood `xtask` package mirrors the
Rust CLI/tests but shells out to Cargo/Node for Rust gates; see
[BUILDING.md](BUILDING.md#what-about-xtask).

## Related documents

- [STATUS.md](STATUS.md) — recorded results and coverage.
- [PARITY.md](PARITY.md) — known gaps and why some tests are adapted/omitted.
- [PORTING.md](PORTING.md) — adding/adapting tests while porting.
- [BUILDING.md](BUILDING.md) — toolchain setup and commands.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release verification flow.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target details.
