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
`blood test crates/ae-raster` picks 127 tests (51 local `ae.raster.*` plus
transitive `ae.paint`, `ae.shell`, and `ae.testing` tests), while the full
`blood test` runs each local declaration once. Package-attached test counts in
the documentation are local non-skipped source declarations, which is also what
the `xtask status` numeric-claim audit checks.

### Recorded verification snapshot (2026-12-30)

Taken in a fresh `blood-engine/` worktree (`sg/T147`, from current `main`
including T134–T146) on macOS arm64 with Blood 0.0.26:

```text
$ blood check
ok: check

$ blood test
...
ok listed=0 picked=4587 executed=4587 passed=4587 failed=0 skipped=5 refused=0

$ blood test fuzz --fuzz 8   # abridged
fuzz.codec_image_decode taped totality ...
  pass cases=8 corpus=4 edges=371 milestones=0
... 25 more seeded targets pass cases=8 ...
ok listed=0 picked=26 executed=26 passed=26 failed=0 skipped=75 refused=0

$ blood lint --json
{"schema_version":1,"count":76,"errors":0,"warnings":46,"advice":30,...}
(exit status 1 because warnings/advice exist)
```

A separate live x86_64 Ubuntu 24.04 full `blood test` on the latest merged tree
(before the final lint-only T146 and layout `for-else` commits) reported
4,542 passed / 0 failed / 37 macOS-only skips / 0 refused. The Linux-only
`ae.gpu.live linux vulkan portable device computes via wgsl spirv` test passed
there on lavapipe. T138 cross-target Blood builds for x86_64/aarch64 Linux via
zig `BLOOD_CC` wrappers succeeded (`cli`, `ae-shell` with C bridges, sandbox
probe), with live aarch64 Docker lavapipe Vulkan compute and seccomp/Landlock
probes. T142's associated Linux verification recorded 96 passed / 1 skipped,
with the macOS-only `ae-appkit` test gated.

If the test verdict store is warm, `executed` is smaller and a `cached` count is
reported; picked/passed/failed/skipped are the tracked numbers. The current
snapshot numbers are also in [STATUS.md](STATUS.md).

### Intentional skips (5)

| Fully qualified test | Reason |
| --- | --- |
| `ae.render.tree.tests paired cached versus uncached timing` | `manual measurement: paired cached vs uncached build timing` |
| `ae.render.tree.timing resolve cost grid full` | `full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node` |
| `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` | `relative scoped selectors gain :scope specificity in ae-css desugaring` |
| `ae.shell.headless.golden_pages regenerate_goldens` | `writes testdata/golden; run manually to regenerate` |
| `ae.gpu.live linux vulkan portable device computes via wgsl spirv` | `target os mismatch (requires linux)` |

The first two mirror Rust `#[ignore]` manual timing harnesses. The third keeps
a known upstream residual visible as a skipped row instead of deleting the
expectation. The fourth preserves the upstream `#[ignore]` golden-regeneration
maintenance helper as an explicit skipped row. The fifth is the Linux-only live
Vulkan compute test, skipped on macOS by its `@target(os: "linux")` gate and
passed on the x86_64 Linux run. `ae-shell` omits the two Rust `#[ignore]`
macOS WindowServer CLI smoke tests entirely (see `crates/ae-shell/PORT_STATUS.md`),
so they do not appear in the skip count. All five skips are excluded from the
picked/passed counts.

## Fuzz targets

The `fuzz` package (`blood-engine/fuzz/`, workspace member `fuzz`) ports the
seven original Rust-mirrored targets (`css_parse`, `html_parse`,
`ipc_schema_decode`, `js_parse`, `url_parse`, `wasm_decode`, and the `jit_diff`
differential harness) and adds 19 extended Blood-only parser/codec/network
targets: `codec_image_decode`, `text_font_linebreak`, `encoding_decode`,
`xml_parse`, `regex_parse`, `shader_parse`, `net_tls_x509_decode`,
`net_quic_h3_decode`, `css_selector_match`, `net_http1_h2_decode`,
`net_mime_cookie_decode`, `pdf_extract`, `webidl_parse`, plus T140's
`codec_exif_meta`, `text_color_tables`, `net_proxy_decode`, `net_dns_decode`,
`net_ocsp_crl_decode`, and `pdf_filter_chain`. It contains 101 tests total: 26
seed-parameterized/fuzz targets (25 `(seed: u64, mut t: std.Tape)` total-decoder
targets plus `jit_diff`'s tape-driven expression generator) and 75
deterministic non-seeded tests. See
[`../fuzz/README.md`](../fuzz/README.md) for the target-to-entry-point table
and URL structural invariants.

```sh
blood check fuzz
blood test fuzz
blood test fuzz --fuzz 8
blood test fuzz -k "css_parse taped totality" --fuzz 8
```

`--fuzz N|Ns` runs a VM candidate search (`N`) or timed search (`Ns`) over tests
that take a seed/tape; it requires the VM engine (the default). The workspace
suite (`blood test`) includes the deterministic `fuzz` tests; the explicit
`--fuzz` run exercises all 26 seeded targets for 8 cases each and skips the 75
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
| `ae-testing` | `testdata/wpt-dom/`, `testdata/wpt-dom-external/`, `testdata/wpt-wasm/`, `testdata/wpt/css/selectors/`, `testdata/idlharness/` (curated DOM/WASM/selector/idlharness fixtures) |
| `ae-shell-headless` | `testdata/pages/` HTML fixtures, `testdata/golden/` PNG goldens, `testdata/codec/` image samples, `testdata/fonts/` Ahem-metric face + CSS, `testdata/color-profile/swap.icc` synthetic ICC fixture, and `testdata/wpt/` vendored selection/filters reftest fixtures and common scripts |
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

`blood lint` currently reports **0 errors** and **76 findings**: 46 warnings
and 30 advice entries on current main at this snapshot. Behavior-neutral
cleanup passes T110/T111/T112/T115/T116/T126/T132/T146 removed all mechanical
debt (`needless_clone`, `clone_in_loop`, `shadowed_param`, `unused_needs`,
`unused_fails`, `silent_catch`, `while_push_grow`, etc.; `ae-pdf` is at 0,
`ae-net` at 12 advice-only, `ae-js-vm` at 6 advice). T146 reduced 95 findings
to 76 (`Interp.transport_tasks` as a `VecDeque`, private
`dom_make_event_instance`) with no lint config disables. All 76 remaining
findings are intentional and left to avoid API/interface churn:
`unwired_export` (46: 27 public fuzz target entry points, 17 `ae-testing`
public harness/utility exports, 2 `ae-shell-headless` public wrappers) and
public-API advice (`bool_param_flag` 19, `swappable_str_params` 5,
`unmarked_copy` 3, `large_copy_struct` 3). By tier: correctness 46, style 27,
perf 3. By package: `fuzz` 27, `ae-testing` 17, `ae-net` 12, `ae-js-vm` 6,
`ae-js-bytecode` 3, `ae-layout` 2, `ae-shell-headless` 2, with single advice
findings in `ae-css`, `ae-dom`, `ae-js-syntax`, `ae-paint`, `ae-runtime`,
`ae-storage`, and `ae-wasm`; `ae-pdf`, `ae-gpu`, `ae-text`, `ae-codec`, and
most others are at 0. Exit status is 1 because findings exist.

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
current tree has 207 Markdown links (including 28 anchor links, relative
links, and absolute links to the upstream Aux Engine repository) and all local
relative links and anchors resolve.
The link checker is a small local/temporary script and is not committed; run
it before hand-off and fix any broken path or renamed heading (for example
anchor links into [TESTING.md](#lint-status) or [PARITY.md](PARITY.md)). The
`xtask status` audit also checks relative paths in `docs/STATUS.md` and
`README.md`, workspace membership, and package-attached numeric test-count
claims against non-skipped source `test "..."` declarations (currently 4,587
local declarations). Also confirm [CRATE_MAP.md](CRATE_MAP.md) lists all 59
entries: 54 crates plus `xtask`, `bindings`, `devtools-ui`, `fuzz`, and `cli`. The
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
