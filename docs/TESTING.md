# Testing

Blood Engine uses Blood's built-in test runner (`test "..."` blocks) and
workspace-wide `blood check` / `blood test` / `blood lint` commands. Run all
commands from `blood-engine/` so workspace-relative fixture paths resolve.

## Commands

```sh
export PATH="$HOME/.blood/bin:$PATH"
cd blood-engine

blood check                        # typecheck & ownership for whole workspace
blood test                         # whole workspace test suite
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
property tests, and other flags shown by `blood test --help`. `blood check`
accepts `PATH|SYM...` targets. `blood lint` accepts `NAME|FILE...` targets and
`--json`, `--fix [--dry-run]`, and `--dead`.

### Recorded verification snapshot (2026-12-29)

Taken in a clean `blood-engine/` checkout on macOS arm64 with Blood 0.0.26:

```text
$ blood check
ok: check

$ blood test
...
ok listed=0 picked=3815 executed=3815 passed=3815 failed=0 skipped=3 refused=0

$ blood lint --json
{"schema_version":1,"count":4991,"errors":0,"warnings":2522,"advice":2469,...}
(exit status 1 because warnings/advice exist)
```

If the test verdict store is warm, `executed` is smaller and a `cached` count is
reported; picked/passed/failed/skipped are the tracked numbers. A previous warm
snapshot recorded `executed=2381 passed=3815 failed=0 skipped=3 refused=0
cached=1434`. The current snapshot numbers are also in [STATUS.md](STATUS.md).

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
appear in the skip count.

## Test conventions

- **Placement.** Small crates and modules put `test "..."` blocks directly in
  the `.blood` source file (mirroring Rust `#[cfg(test)]`); larger suites use
  `*_tests.blood` siblings. Test-only shared helpers live in `test_support.blood`
  (for example `ae-a11y`, `ae-layout`) or at the bottom of the test file.
- **Namespace.** Every `.blood` file starts with `namespace <package namespace>`
  (for `ae-testing` submodules use `ae.testing.<module>`). Tests inherit the
  file's namespace; the runner reports qualified names such as
  `ae.render.tree.tests ...`.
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
  and `std.sys.Threads` as needed.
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

| Package | Vendored fixtures |
| --- | --- |
| `ae-style` | `crates/ae-style/testdata/wpt/css/css-cascade/` and `crates/ae-style/testdata/wpt/css/selectors/` (WPT cascade and selector cases) |
| `ae-testing` | `testdata/wpt-dom/`, `testdata/wpt-dom-external/`, `testdata/wpt-wasm/`, `testdata/wpt/css/selectors/`, `testdata/idlharness/` (curated DOM/WASM/selector/idlharness fixtures) |
| `ae-shell-headless` | `testdata/pages/` HTML fixtures and `testdata/golden/` PNG goldens |
| `ae-css` | `testdata/css-syntax/` WPT CSS Syntax slices |
| `ae-encoding` | `testdata/encoding/` html5lib encoding slices |
| `ae-net` | `testdata/wpt/mimesniff/mime-types/` MIME type slice |

Other large data sets are embedded directly as generated `.blood` constants:

- `ae-url`: `idna_data.blood`, `nfc_data.blood`, `psl_data.blood`,
  `toascii_corpus_tests.blood` (93 embedded rows), setter/whatwg edge corpora.
- `ae-regex`: `unicode_data.blood`, `unicode17.blood`, emoji sequences.
- `ae-text`: `unicode_data.blood`, builtin font tables.
- `ae-encoding`: `encoding_data.blood`.
- `ae-js-vm`: `intl/cldr49/data.blood`, `native.blood`/`native_stdlib.blood`.
- `ae-a11y`: `accname_wpt_data.blood`.
- `ae-net`: `hpack_huffman_table.blood`, `hpack_static_table.blood`,
  `h3_qpack_static.blood`, `wpt_fetch_rows.blood`.

Guidelines for fixtures:

- Keep fixtures committed inside the package that uses them; path constants
  should be relative to `blood-engine/` (for example
  `crates/ae-style/testdata/...`).
- Prefer small, curated slices that exercise the ported behavior; do not make
  tests depend on external downloads, `/tmp` state, or `.corpora`.
- Keep upstream notices/licenses with copied fixtures; the root
  [`THIRD_PARTY.md`](../../THIRD_PARTY.md) records third-party data and WPT/
  html5lib terms.
- Goldens are byte comparisons where behavior matches; where a documented
  Blood adaptation changes pixels (for example `ae-shell-headless` `inline.png`
  raster edge snapping), the test asserts dimensions and semantic ink bands and
  the difference is recorded in `PORT_STATUS.md`.

## Lint status

`blood lint` currently reports **0 errors** and **4,991 findings**:
2,522 warnings and 2,469 advice entries. Exit status is 1 because warnings
exist. This debt is deliberately deferred rather than mechanically rewritten
across ~585k lines of ported code.

Observed categories include:

- `needless_clone`, `clone_in_loop`, `clone_then_clear`: copies passed to
  read-borrow parameters or inside loops, widespread in ported code.
- `manual_for_else`, `shadowed_param`, `unmarked_copy`, `large_copy_struct`:
  style/ownership suggestions.
- `silent_catch`, `conditional_assert`, `redundant_overflow_wrap`: deliberate
  patterns, some in adapted tests.

Notes:

- There is no `blood-lint.json` configuration in the workspace. Blood supports
  an optional `blood-lint.json` (at the manifest root or cwd) with `allow`,
  `affine`, `lexicon`, and `cache_keys` settings; adding one is a policy change,
  not part of routine porting.
- `blood lint --fix` exists but was not applied. A focused cleanup should work
  per package, non-test source first, leaving generated data tables, adapted
  test harnesses, and test blocks alone unless a change is behavior-neutral.
- `blood lint` findings do not fail `blood check` or `blood test`. Still re-run
  `blood lint <changed package>` after edits and avoid introducing new errors.

## Verification checklist

Before handing off a change:

1. `blood check` from `blood-engine/` (whole workspace).
2. `blood check crates/<changed-crate>` and `blood test crates/<changed-crate>`
   for fast iteration.
3. `blood test` for the whole workspace — required after `ae-js-vm` or shared
   package changes because adapted tests are sensitive to VM behavior.
4. `blood lint` (or scoped `blood lint crates/<changed-crate>`): confirm 0
   errors and no unexpected new violations.
5. Update the relevant `PORT_STATUS.md`, `docs/STATUS.md`, `docs/PARITY.md`,
   `docs/CRATE_MAP.md`, `README.md` numbers, and `CHANGELOG.md` as needed.

The Rust reference verification (`cargo xtask verify`) is separate and is not
part of Blood Engine's check/test commands. The Blood `xtask` package mirrors the
Rust CLI/tests but shells out to Cargo/Node for Rust gates; see
[BUILDING.md](BUILDING.md#what-about-xtask).

## Related documents

- [STATUS.md](STATUS.md) — recorded results and coverage.
- [PARITY.md](PARITY.md) — known gaps and why some tests are adapted/omitted.
- [PORTING.md](PORTING.md) — adding/adapting tests while porting.
- [BUILDING.md](BUILDING.md) — toolchain setup and commands.
