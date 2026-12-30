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

blood check crates/ae-net          # one package
blood test crates/ae-net           # one package's tests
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

### Recorded verification snapshot (2026-12-29)

Taken in a clean `blood-engine/` checkout on macOS arm64 with Blood 0.0.26:

```text
$ blood check
ok: check

$ blood test
...
ok listed=0 picked=4118 executed=4118 passed=4118 failed=0 skipped=3 refused=0

$ blood test fuzz --fuzz 8   # abridged
fuzz.css_parse taped totality (depth 0, Direct) vm
  pass cases=8 corpus=4 edges=2248 milestones=0
... 6 more seeded targets pass cases=8 ...
ok listed=0 picked=7 executed=7 passed=7 failed=0 skipped=24 refused=0

$ blood lint --json
{"schema_version":1,"count":2099,"errors":0,"warnings":881,"advice":1218,...}
(exit status 1 because warnings/advice exist)
```

If the test verdict store is warm, `executed` is smaller and a `cached` count is
reported; picked/passed/failed/skipped are the tracked numbers. The current
snapshot numbers are also in [STATUS.md](STATUS.md).

### Intentional skips (3)

| Fully qualified test | Reason |
| --- | --- |
| `ae.render.tree.tests paired cached versus uncached timing` | `manual measurement: paired cached vs uncached build timing` |
| `ae.render.tree.timing resolve cost grid full` | `full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node` |
| `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` | `relative scoped selectors gain :scope specificity in ae-css desugaring` |

The first two mirror Rust `#[ignore]` manual timing harnesses. The third keeps
a known upstream residual visible as a skipped row instead of deleting the
expectation. `ae-shell` omits the two Rust `#[ignore]` macOS WindowServer CLI
smoke tests entirely (see `crates/ae-shell/PORT_STATUS.md`), so they do not
appear in the skip count. All three skips are excluded from the picked/passed
counts.

## Fuzz targets

The `fuzz` package (`blood-engine/fuzz/`, workspace member `fuzz`) ports the
Rust fuzz targets: `css_parse`, `html_parse`, `ipc_schema_decode`, `js_parse`,
`url_parse`, `wasm_decode`, and the `jit_diff` differential harness. It contains
31 tests, including 7 seed-parameterized property/fuzz tests: six
`(seed: u64, mut t: std.Tape)` total-decoder tests plus the JIT expression
generator test. See [`../fuzz/README.md`](../fuzz/README.md) for the
target-to-entry-point table and URL structural invariants.

```sh
blood check fuzz
blood test fuzz
blood test fuzz --fuzz 8
blood test fuzz -k "css_parse taped totality" --fuzz 8
```

`--fuzz N|Ns` runs a VM candidate search (`N`) or timed search (`Ns`) over tests
that take a seed/tape; it requires the VM engine (the default). The workspace
suite (`blood test`) includes the deterministic `fuzz` tests; the explicit
`--fuzz` run exercises the seeded search path as well. The `fuzz` manifest keeps
`ae-testing` in `test_deps` and places `ipc_schema_decode.blood` in its `Test`
batch so `ae-testing`'s program-root capability rules stay satisfied while the
IPC target still calls `ae.testing.ipc_fuzz.mutate_valid_frame_structured`.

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
  and `std.sys.Threads` as needed. Native `ae-gpu` tests/programs require an
  `allow_ffi: true` root and `provide { ae.gpu.MetalFfi }`; workspace manifests
  grant `allow_ffi: true` on `ae-gpu` in `ae-raster`, `ae-compositor`,
  `ae-webgpu`, and `ae-paint`, and on `ae-gpu`/`ae-raster`/`ae-compositor`/
  `ae-paint` in `ae-shell`, whose test/`main` roots provide `MetalFfi`.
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
| `ae-testing` | `testdata/wpt-dom/`, `testdata/wpt-dom-external/`, `testdata/wpt-wasm/`, `testdata/wpt/css/selectors/`, `testdata/idlharness/` (curated DOM/WASM/selector/idlharness fixtures) |
| `ae-shell-headless` | `testdata/pages/` HTML fixtures, `testdata/golden/` PNG goldens, `testdata/codec/` image samples, and `testdata/fonts/` Ahem-metric face + CSS |
| `ae-css` | `testdata/css-syntax/` WPT CSS Syntax slices |
| `ae-encoding` | `testdata/encoding/` html5lib encoding slices; regenerated tables and vectors from `encoding_rs` 0.8.44 |
| `ae-net` | `testdata/wpt/mimesniff/mime-types/` MIME type slice |
| `ae-text` | `testdata/fonts/` generated OpenType/CFF/CFF2/GSUB/GPOS/Variation fixture fonts plus inline outline bytes |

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
- `ae-a11y`: `accname_wpt_data.blood`.
- `ae-net`: `hpack_huffman_table.blood`, `hpack_static_table.blood`,
  `h3_qpack_static.blood`, `wpt_fetch_rows.blood`, and
  `test_tls_fixture_ext.blood` X.509/TLS test fixtures.

Guidelines for fixtures:

- Keep fixtures committed inside the package that uses them; path constants
  should be relative to `blood-engine/` (for example
  `crates/ae-style/testdata/...`).
- Prefer small, curated slices that exercise the ported behavior; do not make
  tests depend on external downloads, `/tmp` state, or `.corpora`. Full
  embedded corpora (URL/IDNA) are committed as `.blood` data.
- Keep upstream notices/licenses with copied fixtures; the root
  [`THIRD_PARTY.md`](../../THIRD_PARTY.md) records third-party data and WPT/
  html5lib terms.
- Goldens are byte comparisons where behavior matches; where a documented
  Blood adaptation changes pixels (for example `ae-shell-headless` `inline.png`
  raster edge snapping), the test asserts dimensions and semantic ink bands and
  the difference is recorded in `PORT_STATUS.md`.

## Lint status

`blood lint` currently reports **0 errors** and **2,099 findings**:
881 warnings and 1,218 advice entries (down from the earlier 4,991 snapshot
before cleanup passes; T74/T80/T86-style work cleared `clone_in_loop` copies,
`shadowed_param`/`manual_for_else` findings, and mechanical clones across safe
non-network crates, while recent `ae-js-vm` and `ae-net` feature code added
new suggestions). Exit status is 1 because findings exist. The remaining debt
is deliberately deferred rather than mechanically rewritten across the tree.

Observed categories include: `needless_clone` (1,587), `clone_in_loop` (83),
`unused_local` (79), `unmarked_copy` (69), `silent_catch` (61),
`shadowed_param` (44), `empty_catch_swallow` (37), `unwired_export` (27),
`bool_param_flag` (20), `silent_try_discard` (17), `unused_fails` (15),
`large_copy_struct` (12), `redundant_self_copy` (12), plus smaller counts of
other style/adaptation findings. By tier: perf 1,708, correctness 231, style
160. Most remaining findings live in `ae-js-vm` (1,345) and `ae-net` (587),
followed by `ae-testing` (72), `ae-shell-headless` (17), `ae-gpu` (14), and
`ae-shell` (14). These are intentional/justified behavior, fuzz/adapted-test,
and API-shape items (for example `bool_param_flag` and `unwired_export`) or
deferred clone/style debt, not correctness errors.

Notes:

- There is no `blood-lint.json` configuration in the workspace. Blood supports
  an optional `blood-lint.json` (at the manifest root or cwd) with `allow`,
  `affine`, `lexicon`, and `cache_keys` settings; adding one is a policy change,
  not part of routine porting.
- `blood lint --fix` exists but was not applied wholesale. Cleanup remains a
  focused per-package effort, non-test source first, leaving generated data
  tables, adapted test harnesses, and test blocks alone unless a change is
  behavior-neutral.
- `blood lint` findings do not fail `blood check` or `blood test`. Still re-run
  `blood lint <changed package>` after edits and avoid introducing new errors
  or findings in non-test source.

## Documentation links

Release checks verify that every relative Markdown link and heading anchor in
`blood-engine/README.md`, `blood-engine/CHANGELOG.md`,
`blood-engine/fuzz/README.md`, and `blood-engine/docs/*.md` resolves; the
current tree has 190+ relative links (including anchor links) and all resolve.
The link checker is a small local/temporary script and is not committed; run
it before hand-off and fix any broken path or renamed heading (for example
anchor links into [TESTING.md](#lint-status) or [PARITY.md](PARITY.md)). Also
confirm [CRATE_MAP.md](CRATE_MAP.md) lists all 58 entries: 54 crates plus
`xtask`, `bindings`, `devtools-ui`, and `fuzz`. The repository-root
[`../../README.md`](../../README.md) links to this Blood Engine edition.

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
   the Markdown link/anchor check; follow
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
