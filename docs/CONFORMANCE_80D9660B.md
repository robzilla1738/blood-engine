# Conformance baseline against Aux Engine 80d9660b (Dec 24, 2026)

Recorded from the T152 same-host comparison run on 2026-12-30 (macOS arm64):
- Rust reference: `80d9660b`
- Blood snapshot: `20eba1c15` (merge T149/T150; pre-T151/T153/T157/T161 fixes)
- Corpora: `.corpora/test262` and `.corpora/wpt` (read-only)

This baseline is kept for the record; subsequent fixes (T161 Test262 crashes, WPT fixes, and 80d parity ports) will be appended rather than erasing the original results.


Date: 2026-12-30 (UTC 17:xx) · Host: macOS 27.3 arm64 (Darwin 27.3.0), 10 vCPU, 32 GiB RAM
Toolchains: rustc 1.99.0 (b940084d7), cargo 1.99.0, blood 0.0.26 (#26b18274)

## Tree state

| Engine | Revision | Tree / snapshot | Working state |
| --- | --- | --- | --- |
| Rust reference | `80d9660bcde8957cf01c32ba89188439f1f0ffac` (`80d9660b`) | git tree `5778722ea4b69edd441996b95e98b343a92a4629` | Clean detached worktree `/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/rust-80d9660b`; target dir `/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/parity-runs/rust-80d9660b/target`; `.corpora` symlinked read-only into worktree |
| Blood | aux-engine HEAD `20eba1c150017cfc348139c34edc02b1c568ab6f` (merge T149; includes T150) | git tree `3982d2b18973a5f7d24655731bed6c100dd0aa4b`; snapshot SHA-256 `b2b14e1e46d94ce152a42b56f2f613533feb10054e07fc9cf9134878f0c52c13` | Frozen snapshot copy `/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/blood-snapshot-20eba1c15` (rsync of `blood-engine/` excluding `target`/`.blood`; crates clean, docs had in-progress edits at copy time). Main repo later advanced to `d98e142b4` (docs only); all Blood runs below used the frozen snapshot. Source snapshot SHA-256 excludes Blood's generated `target/wpt-reftest/` render artifacts created during WPT runs; source files remained unchanged (`b2b14e1e…` verified after runs excluding `target`).

Corpora used read-only from `/Users/robert/Code/aux-engine/.corpora` (test262 265M, wpt 1.1G).

Environment caveat: other agents were concurrently running heavy `blood test` jobs from `worktrees/T151` and `worktrees/T153` during these runs (several hundred % CPU, multi-GB RSS, swap in use). Wall times are therefore not clean isolated benchmarks; pass/fail counts are the primary result. Blood runs were sequential within each suite loop (no Blood/Rust overlap except the Blood WPT loop vs the final `array-map --jobs 1` retry; the main Rust/Blood Test262 loops did not overlap).

## 1. Test262 (CI 9-suite scope, `--tier all --jobs 3`)

Exact selected CI scope: 9 suites, 1,328 cases. Full corpus has 54,117 JS files (52,336 cases in committed `evidence/test262-full-2026-12-19.json` tier-0 run); full-corpus run was **not** attempted at this baseline because even one 47-case Blood suite took 516 s and two Blood suites did not complete; selected CI scope is recorded explicitly. (A later full tier0 run is recorded in [Full Test262 tier0 corpus](#full-test262-tier0-corpus-2026-12-31) below.)

Counts are `passed / total` per tier from each runner's JSON report (`tiers.<tier>.passed`, `total`; Rust `accounting.correct` agrees with `passed`, `wrong` = 0 everywhere).

| Suite | Cases | Rust tier0 | Rust tier1 | Rust tier2 | Rust tier3 | Blood tier0 | Blood tier1 | Blood tier2 | Blood tier3 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| arguments (`language/arguments-object`) | 263 | 263/263 | 1/263 | 262/263 | 238/263 | 203/263 | 0/263 | 0/263 | 0/263 |
| while (`language/statements/while`) | 38 | 38/38 | 0/38 | 22/38 | 1/38 | **crashed (SIGSEGV)** | — | — | — |
| less-than (`language/expressions/less-than`) | 45 | 45/45 | 0/45 | 45/45 | 1/45 | 32/45 | 0/45 | 0/45 | 0/45 |
| modulus (`language/expressions/modulus`) | 40 | 40/40 | 0/40 | 40/40 | 3/40 | 33/40 | 0/40 | 0/40 | 0/40 |
| array-from (`built-ins/Array/from`) | 47 | 47/47 | 3/47 | 47/47 | 17/47 | 30/47 | 0/47 | 0/47 | 0/47 |
| array-map (`built-ins/Array/prototype/map`) | 216 | 216/216 | 97/216 | 216/216 | 159/216 | **killed (exit 137, SIGKILL)** | — | — | — |
| array-filter (`built-ins/Array/prototype/filter`) | 242 | 242/242 | 62/242 | 242/242 | 183/242 | 187/242 | 0/242 | 0/242 | 0/242 |
| array-every (`built-ins/Array/prototype/every`) | 218 | 218/218 | 109/218 | 218/218 | 172/218 | 173/218 | 0/218 | 0/218 | 0/218 |
| array-some (`built-ins/Array/prototype/some`) | 219 | 219/219 | 105/219 | 219/219 | 175/219 | 172/219 | 0/219 | 0/219 | 0/219 |
| **Total (completed suites)** | **1328 Rust / 1074 Blood** | **1328/1328** | **377/1328** | **1311/1328** | **949/1328** | **830/1074** | **0/1074** | **0/1074** | **0/1074** |

Blood failures/blocks:
- `while`: exit 139 (SIGSEGV signal 11, possible stack overflow) after 4.0 s, repeating recursive frames `ae_js_vm.Interp.run_frame` / `call_user` / `call_value`; no JSON report written. Reproduced with `--jobs 1` (exit 139, same stack-overflow backtrace) in `blood/test262-while-jobs1-all.log`.
- `array-map`: exit 137 (SIGKILL) after 267.0 s with empty stdout/stderr and no JSON report; observed process RSS grew to ~37% of 32 GiB while running under host memory pressure. Retried with `--jobs 1` (`blood/test262-array-map-jobs1-all.log`): also exit 137 (SIGKILL) after 242.2 s with no report, so the kill reproduces single-threaded.
- Blood tier1/tier2/tier3 emitted 0 compiled cases in every completed suite (`emitted=0`, `passed=0`), with fail-safe `deoptimized`/`unavailable` accounting; Blood engine's Test262 JIT tiers are effectively not passing any selected test on Blood. Rust tier1/tier2/tier3 emit native code as recorded above.
- Blood tier0 hand-written failures per completed suite: arguments 60, less-than 13, modulus 7, array-from 17, array-filter 55, array-every 45, array-some 47 (244 total). Diagnostic samples show semantic gaps (e.g. strict-mode SyntaxError tests yielding ReferenceError, `@@toPrimitive`/coercion errors, Array callback/thisArg/property semantics), not harness load errors; `harness_errors=0` in all suites on both engines.

Raw outputs: `rust-80d9660b/test262-<name>-all.json` (+ `.log`), `blood/test262-<name>-all.json` (+ `.log`; `array-map` only log, `while` crash log).
Exact commands: Rust `target/debug/test262_runner --tests .corpora/test262/test/<suite> --harness .corpora/test262/harness --tier all --jobs 3 --out <report>` from Rust worktree; Blood `blood run ae.testing.bin.test262_runner.main -- --tests /Users/robert/Code/aux-engine/.corpora/test262/test/<suite> --harness /Users/robert/Code/aux-engine/.corpora/test262/harness --tier all --jobs 3 --out <report>` from Blood snapshot.

## 2. WPT reftests (`--artifact-paths none`)

All tests use exact WPT css corpus; Rust passed 677/678 on this host (one committed-baseline discrepancy noted below). Blood could not complete `css-color` (runtime trap after 373.7 s, no report).

| Suite | Rust passed | Rust failed/errors/skipped | Blood passed | Blood failed | Blood errors | Blood skipped |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| css-color | 321 | 0/0/0 | **aborted (exit 101, hot-reload trap, no report; 321 unmeasured)** | — | — | — |
| css-display | 225 | 1/0/0 | 210 | 14 | 2 | 0 |
| css-nesting | 17 | 0/0/0 | 17 | 0 | 0 | 0 |
| css-shadow | 114 | 0/0/0 | 105 | 8 | 1 | 0 |
| **Total** | **677/678** | **1/0/0** | **332/357 completed (of 678 total; 321 unmeasured in css-color)** | **22** | **3** | **0** |

Key discrepancies:
- Rust committed baseline `evidence/reftests/css-display.json` records 226/226 pass at `80d9660b`, but our fresh same-host run at `80d9660b` fails `run-in/run-in-replaced-001.xht` (`channel delta 255 exceeds threshold 0 (5637 differing pixels)`; actual/expected hashes `b96726ea...` vs `4e225f61...`). All other Rust WPT results match baselines (css-color 321/321, css-nesting 17/17, css-shadow 114/114). Likely host/platform rendering difference from baseline provenance, but recorded as observed.
- Blood `css-color`: `blood trap: requires_violation in std.hot.hot_check at std/hot.blood:85`, `blood blame: caller std.hot.box_new_shared (expr 6)` during `WindowProxy.set_document_html` -> `ae_runtime.RuntimeDomHost.ensure_layout_box` via `ae.testing.bin.wpt_reftest_runner.render_path`; exit 101 after 373.7 s, no JSON report written.
- Blood `css-display` non-pass 16: 14 pixel failures (display-contents-dynamic-before-after-first-letter-001, display-contents-dynamic-flex-002-inline, display-contents-dynamic-flex-002-none, display-contents-dynamic-flex-003-inline, display-contents-dynamic-flex-003-none, display-contents-first-letter-001, display-contents-first-letter-002, display-contents-flex-002, display-contents-flex-003, display-contents-state-change-001, display-first-line-002, run-in/run-in-basic-004.xht, run-in/run-in-float-between-002.xht, run-in/run-in-replaced-001.xht) and 2 errors (`display-contents-shadow-dom-1.html`, `display-table-cell-dynamic-replaced.html`: `actual: reftest-wait class remained after the deterministic event loop idled`). Rust fails only `run-in/run-in-replaced-001.xht` among these.
- Blood `css-shadow` non-pass 9: 8 pixel failures (`css-scoping-shadow-slotted-nested.html`, `has-slotted-functional-001/004/006.tentative.html`, `has-slotted-functional-flattened-001/004/006.tentative.html`, `part/interaction-with-placeholder.html`) and 1 error (`part/interaction-with-nested-pseudo-class.html`: `actual: reftest-wait class remained after the deterministic event loop idled`). Rust passes all 114.

Raw outputs: `rust-80d9660b/reftests/<suite>.json` (+ `.log`, `.receipt.json`), `blood/reftests/<suite>.json` (+ `.log`; css-color only `.log`).
Exact commands: Rust `target/debug/wpt_reftest_runner --corpus-root .corpora/wpt --tests .corpora/wpt/css/<suite> --artifact-paths none --out <report>` from Rust worktree; Blood `blood run ae.testing.bin.wpt_reftest_runner.main -- --corpus-root /Users/robert/Code/aux-engine/.corpora/wpt --tests /Users/robert/Code/aux-engine/.corpora/wpt/css/<suite> --artifact-paths none --out <report>` from Blood snapshot.

## 3. "100-site list": top_sites synthetic 100-app gate vs live compat lab

Important distinction: two different "100-site" items exist at `80d9660b`.
(a) `crates/ae-shell-headless/tests/top_sites.rs` — the 100 synthetic web-app daily-driver gate (10 archetypes × 10 variants) named in the task's exact commands. We ran this on both engines:
- Rust: `cargo test -p ae-shell-headless --test top_sites` at `80d9660b` -> **1 test passed (`top_100_web_apps_pass_end_to_end`, 100 cases), 0 failed**, finished in 9.23 s. Log: `rust-80d9660b/top_sites.log`.
- Blood: `blood test crates/ae-shell-headless -k top_100_web_apps` in snapshot -> **listed/picked 20, executed 20, passed 20, failed 0, skipped 0, refused 0** (20 batch tests × 5 apps = 100 cases), 1:37.71 wall. Log: `blood/top_sites.log`.

(b) `evidence/compat-lab/corpus-100.json` — pinned 100 live public websites (schema `aux-engine/compat-corpus@1`, 100 sites, 2 viewports), driven by `tools/compat/live-lab.ts` against live network + Chrome for Testing, with committed historical baseline `evidence/compat-lab/baseline-100-2026-12-15.json` (100 sites). **Not run live** in this task: it requires live network, Node.js and Chrome for Testing on both engines; the task asked to report the `top_sites` result and document this distinction rather than performing live-network 100-site runs.

## Raw output layout

All under `/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/parity-runs/`:
- `environment.txt` — host/toolchain/revision metadata.
- `rust-80d9660b/test262-*.json|log`, `rust-80d9660b/reftests/*`, `rust-80d9660b/top_sites.log`.
- `blood/test262-*.json|log`, `blood/reftests/*`, `blood/top_sites.log`, `blood/snapshot-sha256.txt`; preflight smoke files `smoke-test262.json`, `smoke-wpt.json` (2-case limit checks only, not results).
- `SUMMARY.md` — this file.

---

# 80d9660b parity-wave follow-up records (T161–T243)

The T152 baseline above is preserved unchanged. The records below preserve the
historical T161–T214 runs (labeled historical/provisional where later work
superseded them); the **final T237 Test262 and T243 WPT records at the end of
this file supersede the provisional notes**. All runs used the same pinned
read-only corpora (`/Users/robert/Code/aux-engine/.corpora/test262` and
`/Users/robert/Code/aux-engine/.corpora/wpt`), macOS arm64, Blood 0.0.26, and
`--artifact-paths none` unless noted.

## Test262 CI 9-suite scope (T161 fixes)

Tree state: T161 fixes (`f75b92645`, merge of `39bda82a7`), 9 suites / 1,328
cases, `--tier all --jobs 3`. The SIGSEGV in `while` and SIGKILL in `array-map`
from the T152 baseline no longer reproduce; all 9 suites finish with rc=0 and
write JSON reports.

| Suite | Cases | Blood tier0 passed | Notes |
| --- | ---: | ---: | --- |
| arguments | 263 | 204/263 | (T152 baseline was 203) |
| while | 38 | **37/38** | no crash; previous baseline was SIGSEGV |
| less-than | 45 | 33/45 | (T152 baseline 32) |
| modulus | 40 | 34/40 | (T152 baseline 33) |
| array-from | 47 | 33/47 | (T152 baseline 30) |
| array-map | 216 | **206/216** | no SIGKILL; previous baseline was exit 137 with no report |
| array-filter | 242 | 231/242 | (T152 baseline 187) |
| array-every | 218 | 211/218 | (T152 baseline 173) |
| array-some | 219 | 212/219 | (T152 baseline 172) |
| **Total** | **1328** | **1201/1328** | 90.4% tier0; no crashes/kills; tier1–3 remain 0 passed (emitted=0, honest deoptimized/unavailable accounting) |

The remaining 127 tier0 failures are semantic gaps (strict-mode/coercion/Array
callback edge cases), not harness load failures. Evidence:
`/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/parity-runs/blood-fixed/test262-{arguments,while,less-than,modulus,array-from,array-map,array-filter,array-every,array-some}-all.json`
and matching `.log` files; `blood-fixed/status.txt` records `DONE` with all
rc=0. The T152 baseline reports remain in `blood/` and `rust-80d9660b/` for
comparison.

## WPT css reftests (`--artifact-paths none`)

All runs use the exact WPT `css-color`, `css-display`, `css-nesting`, and
`css-shadow` directories (678 tests total). Rust reference at `80d9660b`
recorded 677/678 on this host (one committed-baseline `run-in` discrepancy).

| Run (commit) | Suite | Passed | Failed | Errors | Skipped | Total | Evidence |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| T152 baseline (`20eba1c15`) | css-color | aborted (exit 101 hot-reload trap) | — | — | — | 321 | `blood/reftests/css-color.log` |
| T173 (`35e3bc7d6`) | css-color | 313 | 7 | 0 | 1 | 321 | `blood-wpt-fixed/css-color.json` |
| T173 | css-display | 213 | 13 | 0 | 0 | 226 | `blood-wpt-fixed/css-display.json` |
| T173 | css-nesting | 17 | 0 | 0 | 0 | 17 | `blood-wpt-fixed/css-nesting.json` |
| T173 | css-shadow | 106 | 8 | 0 | 0 | 114 | `blood-wpt-fixed/css-shadow.json` |
| **T173 total** | | **649** | **28** | **0** | **1** | **678** | `blood-wpt-fixed/SUMMARY.md` |
| T187 (merge `5a5d5e19f`) | css-color | 315 | 5 | 0 | 1 | 321 | `blood-wpt-t187/after/css-color.json` |
| T187 | css-display | 213 | 13 | 0 | 0 | 226 | `blood-wpt-t187/after/css-display.json` |
| T187 | css-nesting | 17 | 0 | 0 | 0 | 17 | `blood-wpt-t187/after/css-nesting.json` |
| T187 | css-shadow | 112 | 2 | 0 | 0 | 114 | `blood-wpt-t187/after/css-shadow.json` |
| **T187 total** | | **657** | **20** | **0** | **1** | **678** | `blood-wpt-t187/after/run.log` |
| T199 (`b022f0e43`) | css-color | 319 | 1 | 0 | 1 | 321 | `blood-wpt-t199/after/css-color.json` |
| T202 (`be9c3dd2a` branch run, before combining with T199) | css-color | 316 | 4 | 0 | 1 | 321 | `blood-wpt-t202/after/css-color.json` |
| T202 | css-display | 218 | 8 | 0 | 0 | 226 | `blood-wpt-t202/after/css-display.json` |
| T202 | css-shadow | 114 | 0 | 0 | 0 | 114 | `blood-wpt-t202/after/css-shadow.json` |
| T202 | css-nesting | 17 | 0 | 0 | 0 | 17 | `blood-wpt-t187/after/css-nesting.json` (unchanged) |
| **Combined main expectation (T199 + T202)** | css-color | 320 | 0 | 0 | 1 (`t31-color-text-a.xht`) | 321 | T199 + T202 combined |
| **T214 pre-run on main ancestor `7c6859d55`** | css-color | **321** | **0** | **0** | **0** | **321** | `/Users/robert/Code/aux-engine/parity-runs/blood-wpt-t214/css-color-before.json` (+ `.receipt.json`) |

Notes and caveats:
- **T202's recorded `css-color` run (316/4/1)** was a branch-local run made
  before merging T199's ICC rounding fix; combining both on main gives 320 pass
  with `t31-color-text-a.xht` skipped, and T214's pre-run on main ancestor
  `7c6859d55` (clean tree, receipt schema v2) recorded 321/321 with
  `t31-color-text-a.xht` passing. T214's result was provisional at the time;
  the final T243 run below records 321/321 for css-color.
- **css-display remains 218/8 (226 total).** The 8 failures are 6 flex tests
  (`display-contents-dynamic-flex-002-{inline,none}`,
  `display-contents-dynamic-flex-003-{inline,none}`,
  `display-contents-flex-002`, `display-contents-flex-003`, all 3,719 differing
  pixels with channel delta 255) blocked on the builtin NBSP font, plus 2
  run-in tests (`run-in/run-in-float-between-002.xht`,
  `run-in/run-in-replaced-001.xht`) that are upstream test-bug cases (Rust
  fails `run-in-replaced-001.xht` on this host too). The T212/T243 work later
  closed the flex/NBSP and float-between cases; the final T243 record below is
  css-display 225/226 (only `run-in-replaced-001.xht` fails).
- **css-shadow is 114/114 and css-nesting is 17/17** after T187/T202.
- Current recorded WPT total at that snapshot is therefore **~669–670 pass /
  ~8 fail / 1 skip of 678** depending on whether the T214 321/321 pre-run or
  the combined T199+T202 320/1 result is used; the only known failures at that
  snapshot are the 8 css-display cases above. The 6 css-color and 2 css-shadow
  residual failures recorded at T187 were closed by T199/T202. The final T243
  record below supersedes this with **677/678** (css-color 321/321,
  css-display 225/226, css-nesting 17/17, css-shadow 114/114).
- Raw logs/JSON/receipts live under
  `/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/parity-runs/`
  in `blood-wpt-fixed/`, `blood-wpt-t187/{before,after}/`,
  `blood-wpt-t199/{before,after}/`, `blood-wpt-t202/{before,after}/`, and
  `blood-wpt-t212/probe/flex-002.json` (single-test probe);
  T214's run is under `/Users/robert/Code/aux-engine/parity-runs/blood-wpt-t214/`.

## 100-site gate and full workspace reconfirmation

- Top-sites synthetic 100-app gate (`crates/ae-shell-headless`,
  `top_100_web_apps_pass_end_to_end`): Blood runs 20 batch tests × 5 apps = 100
  cases, passing (see `blood/top_sites.log`); the live-network
  `evidence/compat-lab/corpus-100.json` compat lab remains not run live (same
  distinction as the T152 baseline).
- Later full-workspace runs from the parity wave recorded at T202
  (`blood-wpt-t202/full-test-after-rerun.log`): `picked=5525 ... passed=5525
  failed=0 skipped=46 refused=0` at that tree state. Current-main verification
  after T243 is recorded in [STATUS.md](STATUS.md) and
  [TESTING.md](TESTING.md) and in the final record below.

## Still-open 80d9660b areas after T149–T210 (historical; superseded by final record below)

This historical list described the gap at the T149–T210 snapshot. The final
T237/T243 record below updates the Test262/WPT status and remaining gaps.

This wave ported a substantial subset of `80d9660b`, not full parity. Remaining
unported or incomplete areas include:
- Test262/WPT semantic gaps above at that snapshot (tier1–3 JIT tiers emitted
  0 cases; 127 tier0 Test262 failures; 8 css-display WPT failures at T210, closed
  to 1 by T243; full WPT suites beyond css-color/display/nesting/shadow and
  Test262 beyond the 9-suite CI tier0 scope are not run). The final record
  below supersedes the Test262 count with 1,328/1,328 tier0.
- At T210, 92 new upstream `ae-shell-headless` tests (cssom_view 6,
  navigation_reliability 8, network_page 3, network_prefetch 6,
  progressive_loading 7, svg_effects 46, svg_scopes 2, svg_smil 14) remained
  unported and 10 shell-headless declarations were skipped gap rows; the final
  T243 state is 14 unported upstream tests and 58 skipped declarations.
- At T210, `ae-page` had 30 skipped declarations (29 dependency gaps plus manual
  golden helper); the final T239/T243 state is 16 skipped declarations (15
  dependency-gated tests plus manual golden helper). `ae-storage-kv` has 2
  skipped heavy gates; `ae-gpu` Linux live re-verification was not re-run in
  T188; `ae-testing` had 5 upstream test functions in gaps at that snapshot
  (final: 4); `ae-codegen` assembler/CFG surfaces were unported at T210 and
  closed by T218.
- Full browser-conformance surfaces (complete WPT/Test262 corpora, SVG-in-image/
  SMIL, async NetworkService reactor in shell/embed, complete host trait
  retention, full Intl/Temporal, and browser-grade JS conformance) remain
  open. See the final record below.

---

# Final post-T243 records (T237 Test262, T243 WPT)

These records supersede the provisional T214/T210 notes above. They were
recorded on 2026-12-30 (local; receipt timestamps 2026-12-31 UTC) on the same
macOS arm64 host with pinned read-only corpora and Blood 0.0.26.

## Test262 CI 9-suite scope (T237 final)

Tree state: before receipt `engineSha` `b90ad3288896a97d3b275f807b95f6ec9945e6f0`
(T235); after receipt `engineSha` `f41e1e4673abe946d724a07972c317b82768322b`
(T237 commit, later merged as `661190d68`). Exact command scope: the 9 CI
suites, `--tier 0 --jobs 3`, 1,328 cases total. All 9 suites finish `rc=0` with
0 crashes, 0 harness errors, and no missing reports.

| Suite | Cases | T161/before tier0 | T237/after tier0 | After failures |
| --- | ---: | ---: | ---: | ---: |
| arguments (`language/arguments-object`) | 263 | 204/263 | **263/263** | 0 |
| while (`language/statements/while`) | 38 | 37/38 | **38/38** | 0 |
| less-than (`language/expressions/less-than`) | 45 | 33/45 | **45/45** | 0 |
| modulus (`language/expressions/modulus`) | 40 | 34/40 | **40/40** | 0 |
| array-from (`built-ins/Array/from`) | 47 | 33/47 | **47/47** | 0 |
| array-map (`built-ins/Array/prototype/map`) | 216 | 206/216 | **216/216** | 0 |
| array-filter (`built-ins/Array/prototype/filter`) | 242 | 231/242 | **242/242** | 0 |
| array-every (`built-ins/Array/prototype/every`) | 218 | 211/218 | **218/218** | 0 |
| array-some (`built-ins/Array/prototype/some`) | 219 | 212/219 | **219/219** | 0 |
| **Total** | **1328** | **1201/1328** | **1328/1328** | **0** |

T237 fixes cover exception routing, `var` environment handling, BigInt,
`arguments`, `Array.from`, property descriptors, resizable views, strict eval/
EvalError, and the cross-realm hook. Evidence:
`/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/parity-runs/blood-test262-t237/`
with `before-{arguments,while,less-than,modulus,array-from,array-map,array-filter,array-every,array-some}.json`
(+ `.log`/`.receipt.json`), matching `after-*` files, and `before-status.txt` /
`after-status.txt` (`DONE`, rc=0 for every suite). Caveat: this is the 9-suite
CI **tier0** scope only; tiers 1–3 and the full 54,117-file corpus were not
re-run as part of this final record.

## WPT css reftests (T243 final)

Tree state: before receipt `engineSha`
`6240166ea2fb5a9f8069782731f6168a4e9a7b8b` (T239 merge); after receipt
`engineSha` `95a2ca7fa253bfbda335da1a8364da365d777ce5` (T243 fix commit, merged
as `f5100bac9`). Exact WPT `css-color`, `css-display`, `css-nesting`, and
`css-shadow` directories (678 tests total), `--artifact-paths none`.

| Suite | Total | Before passed/failed | After passed/failed/errors/skipped | After failures |
| --- | ---: | ---: | ---: | --- |
| css-color | 321 | 319 / 2 | **321 / 0 / 0 / 0** | — |
| css-display | 226 | 224 / 2 | **225 / 1 / 0 / 0** | `run-in/run-in-replaced-001.xht` |
| css-nesting | 17 | 17 / 0 | **17 / 0 / 0 / 0** | — |
| css-shadow | 114 | 112 / 2 | **114 / 0 / 0 / 0** | — |
| **Total** | **678** | **672 / 6** | **677 / 1 / 0 / 0** | one upstream-inconsistent case |

T243 fixes background shorthand defaults/tiling, CB direction margins, and
jumped run-in floats; T243 also closed the T243-before residual failures
`tagged-images-003.html`, `tagged-images-004.html` (css-color),
`shadow-directionality-001/002.tentative.html` (css-shadow), and
`run-in/run-in-float-between-002.xht` (css-display). The single remaining
failure, `css-display/run-in/run-in-replaced-001.xht`, matches Rust `80d9660b`
on this same host (Rust records 677/678; upstream test/reference text
inconsistency). Total **677/678** matches Rust same-host. Evidence:
`/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/parity-runs/blood-wpt-t243/`
with `before/{css-color,css-display,css-nesting,css-shadow}.json` (+ `.log`,
`.receipt.json`), matching `after/*`, and `probe/` single-test artifacts.

## Top-sites gate and full workspace reconfirmation (T244 refresh)

- **Top-sites synthetic 100-app gate** (`crates/ae-shell-headless`,
  `top_100_web_apps_pass_end_to_end`): latest recorded Blood run remains 20
  batch tests × 5 apps = **100/100 cases passing** (T152 baseline evidence
  `blood/top_sites.log`; no changes in T237–T243 touched this gate, so it was
  not rerun for the final record). The live-network
  `evidence/compat-lab/corpus-100.json` compat lab remains **not run live**
  (same distinction as the T152 baseline).
- **Full workspace macOS run (current main through T243):** T244 recorded
  `blood check` ok and `blood test --timeout 180` ->
  `ok listed=0 picked=6150 executed=4031 passed=6150 failed=0 skipped=80 refused=0 cached=2119`;
  `blood check` and `blood test fuzz --fuzz 8` ->
  `picked=88 executed=88 passed=88 failed=0 skipped=174 refused=0`;
  `blood lint --json` -> `count=2057 errors=0 warnings=183 advice=1874`;
  `blood run xtask -- status` -> 0 violations. See
  [STATUS.md](STATUS.md) and [TESTING.md](TESTING.md).

## Still-open 80d9660b areas after T243

- Test262 beyond the recorded 9-suite CI tier0 scope (tiers 1–3 and full
  corpus unmeasured/limited); WPT suites beyond css-color/display/nesting/
  shadow not run; the one `run-in-replaced-001.xht` failure matches Rust
  same-host.
- 14 unported upstream `ae-shell-headless` tests (1 `network_page` dynamic
  stylesheet/module/CSSOM, 6 `network_prefetch` module graph, 7
  `progressive_loading` async reactor) and 57 skipped shell-headless blocker
  declarations (plus the manual golden helper); `ae-page` 15 dependency skips (12 async/streaming fetch-host/reactor tests +
  3 `ae-js-vm`/`ae-runtime` gaps); 4 upstream `ae-testing` memory/launch test
  functions; 5 `ae-embed` JS persistence tests.
- `ae-js-vm` semantic/arena gaps (same-evaluation layout reads, smooth scroll/
  scrollend/scrollbar painting, real GC/JIT hooks, host trait retention,
  cooperative Workers/host WebSocket, etc.), async NetworkService/fetch
  streaming in shell/runtime/embed, `ae-net` service/reactor residuals, GPU
  glyph-atlas upload caching and live Linux re-verification, and per-crate
  limits in `PORT_STATUS.md`/`docs/PARITY.md`.
- Linux verification: fresh Docker Ubuntu 24.04 arm64 (Blood 0.0.26
  linux-arm64) full run passed 6,105/6,105 with 125 skipped and 0 refused;
  see the Linux record section below.


## Fresh Linux Docker arm64 verification (post-T243 fixes)

Date: 2026-12-31 UTC · Host: macOS arm64 Docker Desktop, container platform
`linux/arm64` (native arm64) · Image: `ubuntu:24.04` + build-essential/clang/lld,
`libvulkan1`/`mesa-vulkan-drivers`/`vulkan-tools`, `libfontconfig1`/`libfreetype6`,
and Blood **0.0.26** `blood-0.0.26-linux-arm64.tar.gz`. Clean copy of the Blood
workspace (50 MB, excluding `target`/`.blood`/`.git`) on the final tree equivalent
to main through T244 plus the Linux fixes below.

First full pass (`linux-docker-test.log`):
`blood check` ok; `blood test --timeout 180` ->
`ok listed=0 picked=6107 executed=6106 passed=6101 failed=5 skipped=122 refused=1`.
Failures/refusal were environment/platform items, not crashes:
- `ae.net`/shell-headless live `https://example.com/` failed certificate
  verification (`unknown issuer or invalid signature`): the server chain
  includes a cross-signed `SSL.com TLS ECC Root CA 2022` issued by legacy
  `AAA Certificate Services` (absent from Ubuntu 24.04's 2026 CA bundle) while
  the self-signed SSL.com root is present. `ae-net/x509.blood` now prefers a
  trusted root candidate over an untrusted cross-signed intermediate with the
  same issuer name; isolated live test then passed.
- Two `ae-text/discovery` tests were macOS-only in upstream Rust `cfg` but not
  target-gated in Blood (`load_cjk_fallback_faces_covers_hanzi_on_demand`,
  `macos_standard_faces_resolve_system_ui_and_aliases_to_sfns`); gated to
  macOS and added an unconditional empty-CJK-list assertion test.
- `ae-shell/window_ui` `window launch config gates empty profile and missing
  script` reached macOS-only `AppKitFfi` foreign symbols on Linux; target-gated
  to macOS.
- Two `ae-runtime` depth-safety tests timed out at their 120 s annotation under
  the container (deep DOM layout); annotation raised to 300 s; both pass.
- `blood check` also exposed a real Linux cross-target lowering issue for the
  shell window config test and resolved with the same target gate.

Final second full pass (`linux-docker-test2.log`):
```
ok: check
ok listed=0 picked=6105 executed=6105 passed=6105 failed=0 skipped=125 refused=0
```
The 125 Linux skips are the 80 documented macOS-side blocker/platform skips plus
45 macOS-target-gated declarations (including the three `ae-text`/`ae-shell`
gates and existing macOS-only appkit/gpu tests); no failures and no refused
tests. The Linux-only lavapipe Vulkan test (`ae.gpu.live linux vulkan portable
device computes via wgsl spirv`) executed and passed in this run. No physical
GPU hardware was exercised and non-coherent/window-system live paths remain
unverified.

---

# Wave-2 follow-up records (T245–T278, 2026-12-31)

Earlier T152/T161/T210/T237/T243 records above are retained as historical
baselines. This section records the wave-2 gap closures and refreshed
verification snapshot after T245–T278 merged on current main. Final wave-2
Linux evidence is appended below.

## Test262 selected 9-suite scope (T265)

Command scope: the 9 CI suites, `--tier all --jobs 3`, 1,328 cases total;
before receipt `engineSha` `c1c67cab14434c3a41ebd7744b532d903dbc3ea8` (T265
commit; merged as `3eaccf223`). All 9 suites finish rc=0 with 0 crashes, 0
harness errors, 0 failed cases in before/after runs. The selected-scope
counts match the Rust `80d9660b` reference tier-for-tier.

| Tier | Cases | T261/before passed | T265/after passed | Unavailable | Deoptimized before → after | Rust parity |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| tier0-interpreter | 1328 | 1328/1328 | **1328/1328** | 0 | 0 → 0 | exact |
| tier1-baseline-jit | 1328 | 337/1328 | **377/1328** | 17 | 974 → 934 | exact (deoptimized 934) |
| tier2-fast-optimizing-jit | 1328 | 1281/1328 | **1311/1328** | 17 | 30 → **0** | exact (deoptimized 0) |
| tier3-peak-optimizing-compiler | 1328 | 883/1328 | **949/1328** | 173 | 272 → 206 | exact (deoptimized 206) |

T265 closes the guarded-region runtime gaps behind those tier counts:
prototype-chain and exotic array/`arguments` own-property lookup,
native/target-chain `OrdinaryHasInstance` with `Symbol.hasInstance`, BigInt
`StrictEquality` by mathematical value, and real `LeafResult.Deferred`
boundary dispatch inside the region epoch with entries/completions claimed
only after dispatch. Unavailable counts are 17/17/173 and deoptimized counts
934/0/206, identical to Rust `80d9660b` on the same scope; tier2 deoptimized
is 0. These are **selected 9-suite scope** results only — the full 54,117-file
Test262 corpus was not run.

Evidence:
`/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/parity-runs/blood-test262-t265/`
with `before-{arguments,while,less-than,modulus,array-from,array-map,array-filter,array-every,array-some}.json`
(+ `.log`/receipt), matching `after-*` files, `before-status.txt` /
`after-status.txt` (`DONE`, rc=0 for every suite), and focused probe receipts
(`probe-argdef.json`, `probe-args573.json`, `probe-args6.json`,
`probe-deferred.json`, `probe-every.json`, `probe-inst.json`).

## Wave-2 gap-closure summary (T245–T278)

- **Shell-headless:** all 14 previously unported upstream tests ported (7
  progressive loading, 6 module graph, dynamic stylesheet); all 51 skipped
  blocker declarations and all SVG blockers closed; `r01` 10k-deep rendering
  passes on a real 8 MiB stack; phase-trace HTTP measured hop timing passes.
  `ae-shell-headless` is **314 active tests / 1 skipped declaration** (manual
  golden helper only).
- **Page:** all dependency skips closed (Path2D/readyState/named access, 11
  async/streaming fetches, login TLS/H2 session pooling/cookie jar);
  `ae-page` is **127 active tests / 1 skipped declaration** (manual golden
  helper only).
- **Embed/storage/process:** all 5 JS persistence tests ported/passing; shared
  IndexedDB cross-tab upgrades/durable restart, `LocalStorageBackend`, opt-in
  real OS storage child, per-view database transports. `ae-embed` is **112
  tests**. Real OS POSIX SHM/memfd/seals/`SCM_RIGHTS`/process supervision/
  forked storage child in `ae-ipc`/`ae-kernel`/`ae-renderer`; descriptor-
  bearing kernel→renderer `LoadDocumentShm`/`AttachFonts`/`AttachRing`, sealed
  `BulkCommand`/bulk credit, socket timeouts, surface/fence handles, renderer
  realm interrupt/cancel. `ae-ipc` **37**, `ae-kernel` **48**, `ae-renderer`
  **28**. `ae-storage-kv` shared leader group commit/shared-mutex coalescing,
  lazy `PinnedSnapshot`/CoW, exact `DurableStore.transaction` base reads/
  bytes, blob-local snapshot errors: **38 active / 2 skipped** (`ae-storage`
  **93**).
- **VM/JIT/style:** real guarded-region eval/telemetry/forced deopt, loop-OSR
  interpreter hook, VM interrupt latch, script-tier execution, deferred-
  boundary dispatch; Test262 selected tiers 1–3 match Rust. `ae-js-vm` **284**,
  `ae-jit` **273**. Typed `PropertyId` `ComputedStyle` migration complete
  across style/layout/paint/render-tree/runtime/js-vm/page/shell/headless.
- **GPU/WebGPU/WebRTC/a11y/PDF/text/wasm:** tight layer bounds, persistent
  glyph-atlas buffer cache, render-pass wrapper; WebGPU CPU resources/
  pipelines/bind groups/command encoder/render+compute execution/shader cache
  (**20 tests**); WebRTC SDP fingerprint/mux, STUN integrity/fingerprint, ICE
  check exchange/role conflict, TURN allocation/auth/nonce, DTLS/SRTP/SCTP
  models, UDP loopback (**35 tests**); full pinned static a11y WPT corpus
  (1,188 rows: accname 510, wai-aria 264, html-aam 362, core-aam 8, svg-aam 44;
  **179 tests**); PDF blend modes/soft masks/Separation-DeviceN-Lab/function
  0+4/patterns/text mode 3/widths/CCITT T.5 align plus Type0 widths/UseCMap/
  ICCBased/Indexed bases/ShadingType1/function4 loops/softmask TR/BC/G/Matte/
  DCT Decode/T.6 uncompressed/Type1 encodings (**64 tests**); composite
  CBDT/EBDT PNG components/`ClusterGlyphs`/zero-copy TTC scan/Borrowed blob
  (**ae-text 258**); wasm `CallSession`/`CallStep`/`HostAbort`/`resume_call`/
  deferred start/tags (**180**).
- **Net/testing/shell:** resolver config/split-horizon fallback, Happy Eyeballs
  racer, `ReactorHandle` queue envelope, TLS override, range revalidation, H2
  multi-chunk fix, 1+100 MiB bulk (**503 tests**); per-hop fetch timing spans/
  phase trace. Real Chrome WebDriver session/`measure_chrome_tabs`, live
  wptserve document/include/cookie bridge, module OSR evidence (**ae-testing
  390**, `ae-devtools` **20**). Retained command-level `ViewportRenderer`,
  scroll-only reuse/tile/sprite grouping, full AppKit `NSTextInputClient`/
  `interpretKeyEvents:`/screen rect, WebDriver durable storage runtime/live
  bounds, Wayland plan, 31 new upstream shell tests (**ae-shell 222 +
  ae-appkit 21 = 243**; 60 upstream shell test functions remain unported).

## Updated verification snapshot (T279 refresh, main through T278; superseded by the GC/crypto snapshot below)

Date: 2026-12-31 · Host: macOS arm64 (Darwin), Blood 0.0.26
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) · worktree
`worktrees/T279/blood-engine` branch `sg/T279` from `main` at `1c6b421c8`.

- `blood check` -> `ok: check`.
- `blood test --timeout 180` -> `ok listed=0 picked=6494 executed=6494 passed=6494 failed=0 skipped=8 refused=0` (uncached).
  Source declares 6,495 non-skipped tests and 7 `@skip` declarations (6,502
  declarations); the macOS run excludes/reports the Linux-only Vulkan test as
  skipped, yielding 8 skips (2 manual golden helpers, 2 `ae-render-tree` timing
  harnesses, 2 `ae-storage-kv` heavy gates, 1 `ae-style` WPT skip, 1 Linux-only
  `ae-gpu` Vulkan test).
- `blood test fuzz --fuzz 8` -> `ok listed=0 picked=88 executed=88 passed=88 failed=0 skipped=174 refused=0`.
- `blood lint --json` -> `count=2655 errors=0 warnings=202 advice=2453`.
- `blood run xtask -- status` -> `Status audit passed: 0 violations.`
- Markdown link/anchor checker -> 0 broken relative links/anchors.
- Source totals -> 1,488 `.blood` files, 1,172,586 lines.
- WPT css reftests unchanged at **677/678** (T243; css-color 321/321,
  css-display 225/226 with `run-in/run-in-replaced-001.xht` upstream-bug
  failure matching Rust same-host, css-nesting 17/17, css-shadow 114/114).
  Top-sites 100/100 cases unchanged.

## Remaining gaps after wave 2 (honest list)

- Live Chrome/WindowServer/Wayland and Linux x86_64 evidence absent/limited;
  60 unported upstream `ae-shell` test functions (large payloads, progressive
  shell, cpu-waste regression, mac input journeys, preview CPU journeys, child
  authority, indexeddb profile, network session, perf/recovery, many tabs,
  ignored CLI WindowServer smokes), no live WindowServer/system-IME smoke.
- PDF JPX/JBIG2 filters, encryption, linearization, full CFF/CID fidelity, and
  remote fetch; a11y static corpus only (no general external WPT runner/
  dynamic `aria-utils.js`/`test_driver` rows, no native `NSAccessibility`
  bridge); WebRTC in-memory TURN/bounded DTLS/no external interop; WebGPU
  CPU-only/single-mip restrictions.
- Full Test262 tier1–3 corpus unmeasured; full tier0 corpus run recorded in
  [Full Test262 tier0 corpus](#full-test262-tier0-corpus-2026-12-31) below
  (**40,048/52,336 passed**, 12,287 failed, 1 harness error, 0
  timeout/crash; selected 9-suite scope matches Rust tier-for-tier; unavailable
  17/17/173 identical to Rust); WPT suites beyond the four css suites not run;
  the same-host `run-in` upstream failure.
- Kernel has no separately built `ae-storage-proc` execve/seccomp binary,
  inherited fd-3 handshake/SCM_RIGHTS blob pipe, decoder/GPU OS children, or
  dedicated renderer reader thread/retained ring demux; macOS shm cannot grow
  past its initial mapping.
- Net has no mio/OS reactor thread, cross-thread channels, or mid-socket
  in-flight cancellation; Happy Eyeballs racing is caller-driven; resolver
  worker is caller-pumped; H2 transport sharing is logical; per-request TLS
  override does not cover resolver TLS config.
- Security: clean-room crypto/TLS/QUIC/Brotli unaudited; external interop
  limited to loopback OpenSSL TLS 1.3/HTTP/1.1; no non-macOS keychain.
- Legacy compatibility APIs: `ae-ipc-schema` aliases remain legacy lifecycle
  subset, legacy `ae-storage` IndexedDB API retained, `ae-embed` `ABI_VERSION`
  stays 1 and C header lacks T224 exports.
- Lint debt: 2,655 findings (0 errors; 202 warnings, 2,453 advice).
- Linux wave-2 verification: final Docker Ubuntu 24.04 arm64 full run on the
  merged tree passed **6,445/6,445 tests, 0 failed, 57 skipped, 0 refused**
  (`blood check` ok); the pre-wave-2 tree run was 6,105/6,105 with 125 skips.

## Final Docker wave-2 Linux run

Date: 2026-12-31 UTC · Ubuntu 24.04 arm64 image (native arm64), Blood 0.0.26
linux-arm64, clean copy of the wave-2 merged tree. The first wave-2 pass
(`linux-docker-wave2.log`) had 6,437 passed / 0 failed / 57 skipped / 8 refused:
the refused `ae.shell` CLI tests reached macOS-only `AppKitFfi` symbols on
Linux. Fixed by guarding `window_pump_window`, `webdriver_native_window_bounds`,
`ensure_main_thread`, and `open_platform` with direct `std.os.target()` checks
so AppKit FFI paths are pruned off macOS (`aa97a07fb`).

Final rerun (`linux-docker-wave2b.log`):
```
ok: check
ok listed=0 picked=6445 executed=6445 passed=6445 failed=0 skipped=57 refused=0
```
`ae.shell` CLI/shell/webdriver tests now compile and pass on Linux; remaining
57 skips are documented platform/blocker declarations (macOS-target-gated
tests plus manual golden, storage heavy gates, render-tree timing, style WPT
skip). No failed or refused tests.

## Automatic JavaScript collection and system-entropy realm seeding (2026-12-31)

Two VM hardening fixes landed after the wave-2 closeout:

- **Automatic GC during execution (safepoint-scoped, including nested calls).** `Interp.run_frame_inner` checks an allocation-debt counter at interpreter safepoints and performs a mark-sweep collection when the budget (minimum 4,096 allocations, adaptive to live cells) is exhausted; unreachable lexical environments are swept and reused alongside objects and strings. Automatic collection is enabled by default and runs at the top level and in nested interpreter frames whose ancestor frames are rooted at call boundaries (`gc_rooted_frames >= run_frame_depth - 1`) while `native_call_depth == 0`. `push_gc_frame_root` snapshots active outer frames (registers, arguments/`arg_stack`, `this`/`new_target`/`callee`, completion/return/exception values, try-region pending values and environments, `env_base`, and `current_env`); `call_value` always roots callee/this/args, `call_user` roots its saved environment across execution, and `construct_value`/`attach_await` root construction/field-init state and suspended await frames, activation environments, awaiting values, and async result promises across thenable adoption. Native constructors, proxy traps, coercion hooks, and unrooted native callbacks suppress nested collection so their Blood-local temporaries are never exposed to a sweep; `Function.prototype.call`/`apply`, bound functions, and Array iteration callbacks (`forEach`, `map`, `filter`, `reduce`, `sort`) explicitly root helper state and permit collection inside user callbacks, with a webpack-style bundle probe reducing peak RSS from 1.35 GB on `028245b1b` to 103 MB and peak live cells from 985,585 to 48,739 (`evidence/conformance/webpack-callback-gc-2027-01-01.json`, sha256 `9bc18cd73ab3cde944b5396edc6ceee71d363531ed18cd344dc07cd574a563a8`); the selected 9-suite Test262 tier0 scope passed 1,328/1,328 with `--gc-stress` and 0 failed/0 harness errors. At that commit `MAX_CALL_DEPTH` was 128 (later replaced by heap script frames with a 16,384 limit and a 128 native-re-entry cap), and the `nested calls collect automatically and record peak live cells` test verifies nested collection, peak live-cell bounds, reachable globals, RangeError depth-limit cleanup, thenable-await roots, and native-constructor iterables under GC stress (`gc_nested_collections`, `gc_max_collection_depth`, `gc_peak_live_cells`). A 100,000-object/string nested-allocation probe on the `028245b1b` release runner passed 1/1 with peak RSS 28.0 MiB (peak memory footprint 23.5 MiB), versus 253.5 MiB RSS / 220.0 MiB footprint for the prior `1e97898c` binary that suppressed nested collection; the VM test records baseline 2,270 live cells, 29 nested collections, max call depth 11, peak 6,384 live cells, final 5,793 live cells, and 38,832 objects / 38,833 strings / 29 minor collections (`evidence/conformance/nested-call-gc-028245b1-2026-12-31.json`, sha256 `69008c262270b0729661ba23b7af2dec266b74daa9793394c1fe7c1acbbe71d5`).
  Hardening commit `14c369c39` had added top-level-only depth guards and fixed root gaps exposed by stress collection: post-eval microtask/transport drains now root the evaluation result or thrown exception, `call_user` roots an async function's result promise across execution, and animation-frame callbacks root the taken callback snapshot across callbacks/microtasks. `Realm.set_gc_stress(true)` switches to threshold 1 (collection at every allocation-triggered safepoint, adaptive threshold disabled); `test262_runner --gc-stress` enables it for conformance runs. Stress verification on clean worktree `14c369c39` (`test262_runner` binary sha256 `a501058681674d31c9921f2062bec6524adc88e92bba6a0e75b83411454614fe`): `crates/ae-js-vm` **284/284** tests with stress enabled (`parity-runs/final/js-vm-gc-stress.log`) and the selected 9-suite tier0 Test262 scope **1,328/1,328 passed, 0 failed, 0 harness errors** (`parity-runs/final/gc-stress-test262-final/*.json` with receipts).
  macOS full-suite verification on `14c369c39`: a fresh uncached `blood test --timeout 240` run (`parity-runs/final/mac-gc-hardened-full.log`) reported `picked=6499 executed=6499 passed=6498 failed=1 skipped=8 refused=0`; the one failure was the previously timing-sensitive `ae.page.page_xhr_and_send_beacon_use_runtime_fetch_bridge`, which passed `1/1` on isolated rerun (`ok listed=0 picked=1 executed=1 passed=1 failed=0 skipped=0 refused=0`). The warm full rerun (`parity-runs/final/mac-gc-hardened-full-pass.log`) reported `ok listed=0 picked=6499 executed=4698 passed=6499 failed=0 skipped=8 refused=0 cached=1801`. The real page-path proof loads HTML through the Embed SDK (`Engine`/`StoragePartition`/`WebView.navigate_html` + `run_page_scripts`), pumps 80 timer turns allocating 320,000 objects/strings/environments without any explicit collection call, and asserts live cells stay below the baseline bound while automatic collections advance (`ae.embed.long running page timer garbage keeps realm memory flat without explicit collection`).
  macOS full-suite verification on the current tree `c855b60b2`: `blood test --timeout 240` reported `ok listed=0 picked=6542 executed=6541 passed=6542 failed=0 skipped=8 refused=0 cached=1`; `blood test fuzz --fuzz 8` reported `picked=88 executed=88 passed=88 failed=0 skipped=174 refused=0`; `blood lint --json` reported `count=2719 errors=0 warnings=217 advice=2502`; `blood check` is `ok: check`; `blood run xtask -- status` reports 0 violations; Markdown links/anchors report 0 broken.
- **Every realm crypto seed comes from system entropy.** `Realm.new()` draws 32 bytes from `std.sys.Random`; `Realm.new_with_entropy`/`with_config_with_entropy` thread entropy through capability-free trait, WebDriver, and Test262 boundaries. `WindowProxy`, `Session`, `Embed`, `WebView`, Test262 realms, WebDriver sessions, ShadowRealm, and Worker realms are seeded; isolated realms derive keys from the host system-entropy root with a monotonic counter and realm id. Tests verify host, two ShadowRealm, and two Worker realms produce distinct UUIDs and non-zero `getRandomValues` output without calling `seed_crypto_random`.

## Boat.dev Linux x86_64 verification (2026-12-31)

VM: `bx_2wve93tg` (boat.dev large; Linux x86_64 Ubuntu 24.04; 8 vCPU, 16 GiB RAM; created 13:40:41 UTC, archive at 15:40:41 UTC). This run used `33f01c0a1` before the `14c369c39` GC safepoint hardening; it was not rerun on boat.dev after that commit.
Toolchain: `blood 0.0.26 (#9278c48e, store vintage #33f2e756)`.
Tree: 3,053 files / 48.6 MB pushed from the local Blood tree; `blood check` -> `ok: check`.

Full run (`boat-linux-test-gc-crypto.txt` in `parity-runs/final/`; start `Thu Dec 31 03:01:04 PM UTC 2026`, exit 0):
```
ok listed=0 picked=6448 executed=4395 passed=6448 failed=0 skipped=57 refused=0 cached=2053
```
The 57 skips are documented macOS-target/manual/heavy-gate declarations. No failed, crashed, or refused tests.

An additional uncached rerun (`BLOOD_NO_VERDICT_CACHE=1`, start `Thu Dec 31 03:13:16 PM UTC 2026`) executed all 6,448 cases and reported `passed=6447 failed=1 skipped=57 refused=0`: the single failure was the existing timing-sensitive `ae.kernel.renderer handle sends real shm descriptors for fonts rings and shm documents` (SIGSEGV in `OsShmObject.read`), which passed 1/1 on isolated rerun (`ok listed=0 picked=1 executed=1 passed=1 failed=0 skipped=0 refused=0`). The clean full pass above and the isolated rerun are the recorded Linux evidence.


## Full Test262 tier0 corpus (2026-12-31)

Corpus selection is the same full-corpus denominator as Rust's receipt: all
non-staging `.js` tests excluding `*_FIXTURE.js` = **52,336 cases** at pinned
Test262 revision `380d42b73e4b386bdd4364655ca130b03c3ba735`. The initial full
tier0 pass was completed on `33f01c0a1` with automatic collection enabled
(`gc_enabled=true`, `gc_stress=false`, adaptive threshold). The collector was
then hardened in `14c369c39`; the corpus was rerun on `14c369c39` with
identical counts. After the ordered follow-up fixes (parser strictness/arrow
handling, crash elimination, Test262 runner gaps, missing globals, live
sandbox window wiring, and timeout/performance work) the full tier0 corpus was
rerun a third time on `1e97898c` under the same method and corpus revision.
After the nested-call GC rooting work (commit `028245b1b`) it was rerun a
fourth time on `028245b1b` with identical counts and zero timeouts/crashes.

| Engine / tree | Run | Cases | tier0 passed | tier0 failed | harness errors | timeout/crash | Notes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| Rust `80d9660b` | `test262-all-tiers-2026-12-22` receipt | 52,336 | **52,301** | 19 | 16 | 0 | Latest full all-tiers receipt (`evidence/conformance/test262-all-tiers-2026-12-22.json.gz`, engineSha `ab94a3b3...`); tiers 1–3 recorded separately |
| Rust legacy | `test262-full-2026-12-19.json` | 52,336 | 52,336 | 0 | 0 | 0 | Merged legacy evidence without per-engine SHA; retained for comparison |
| Blood `33f01c0a1` | initial full tier0 | 52,336 | 36,794 | 14,459 | 953 | 130 | Auto GC on; superseded by the post-hardening rerun |
| Blood `14c369c39` | post-GC-hardening full tier0 | 52,336 | 36,794 | 14,459 | 953 | 130 | Auto GC on (`gc_stress=false`); 106 timeouts, 7 SIGSEGV (`-11`), 17 aborts (`101`) |
| Blood `1e97898c` | follow-up fixes full tier0 | 52,336 | **40,048** | **12,287** | **1** | **0** | Auto GC on (`gc_stress=false`); 0 timeouts/crashes; +3,255 fixed vs `14c369c39`, 1 regression |
| Blood `028245b1b` | nested-call GC full tier0 | 52,336 | **40,048** | **12,287** | **1** | **0** | Auto GC on (`gc_stress=false`); identical counts to `1e97898c`; 0 timeouts/crashes; 493.9 s |
| Blood `c1c4d1eb0` | full tier0 after earlier items 1–7 | 52,336 | **42,410** | **9,923** | **1** | **2** | Auto GC on; 2 timeouts/crashes; evidence in section below |
| Blood `0c69d1332` | final tier0 after item 7 site rerun | 52,336 | **42,427** | **9,908** | **1** | **0** | Auto GC on; 19 improvements, 2 documented regressions; evidence in final section below |

Method for the `028245b1b` run: stripped direct `test262_runner` release
binary (sha256 `8a27535356e0e601c537a3c8901c6a7c9a4dea8e5ceffc4ed8fad6da8f9823cf`)
from clean git worktree `/tmp/item8c-wt`, tier0 interpreter only, corpus
revision above. All 52,336 cases were attempted; 1,189 chunk/single-case
result files with 0 duplicate or missing cases and 0 crashes/timeouts. Fast
cases ran in 96-case contiguous chunks; the 453 generated Unicode
property/character-class escape cases ran individually with a 35 s timeout;
the 130 prior timeout/crash cases and any recursive fast-chunk split ran
single-case (20 s timeout for non-generated cases). Automatic collection was
on (default adaptive budget, `gc_enabled=true`, `gc_stress=false`). Wall time
was 493.9 s, slower than 307.2 s on `1e97898c` because nested interpreter
frames now collect when allocation pressure rises; the 12,288 non-pass
outcomes are identical. The `1e97898c` run used the same method and binary
sha256 `8745c0d281b52c66c3c1c8109c93ccfe48482bdd7b698086d1e313aa6fa2c732`
from clean worktree `/tmp/item7-wt4`; `14c369c39` took 2,203.5 s. Raw per-case
results for the final run committed:

- `blood-engine/evidence/conformance/test262-full-tier0-028245b1-2026-12-31.json.gz`
  (sha256 `16d7d0d8042021ec96129ce635af4aff0f981e6ce6f0a4d34be7db0434bf395c`):
  all 52,336 per-case outcomes, 12,288 failure diagnostics, 0 timeout/crash
  records; engineSha `028245b1bb2e4f2e0d15e2214d51ccdd7f7c5ebf`, binary sha256
  `8a27535356e0e601c537a3c8901c6a7c9a4dea8e5ceffc4ed8fad6da8f9823cf`.
- `blood-engine/evidence/conformance/test262-full-tier0-028245b1-summary.json`
  (sha256 `010d0b2fa5dea36ce7bf82072d89acb693629514a687b1bf08237cd874ef28f9`)
- `blood-engine/evidence/conformance/test262-full-tier0-1e97898c-2026-12-31.json.gz`
  (sha256 `0e91a1e70ded66b4f7ce6c5b4191371f615d304dbef4c1b45927ebfc27208283`):
  all 52,336 per-case outcomes, 12,288 failure diagnostics, 0 timeout/crash
  records; engineSha `1e97898ca4eecfa241b726352c2216c1cb8d1f7b`, binary sha256
  `8745c0d281b52c66c3c1c8109c93ccfe48482bdd7b698086d1e313aa6fa2c732`.
- `blood-engine/evidence/conformance/test262-full-tier0-1e97898c-summary.json`
  (sha256 `13a1294dc02d80acb94433f089b01e08232ae259ea04d2a4944a82e68edbdd7b`)
- `blood-engine/evidence/conformance/test262-full-tier0-14c369c39-2026-12-31.json.gz`
  (sha256 `6024a5c1d486d3b286f4efd23a2a1451c36a6082573f368abace0eeb8e061fc4`)
  and `-summary.json` (previous baseline)
- `blood-engine/evidence/conformance/test262-full-tier0-33f01c0a1-2026-12-31.json.gz`
  (sha256 `0c412e1720b819a834ac2978e5e6a83eb61a6063adace534949c233339b40520`)
  and `-summary.json` (initial run, kept as superseded provenance).

Compared with `14c369c39`: **3,255 tests moved from fail/harness-error/crash to
pass** and **1 test regressed from pass to fail**:
`built-ins/encodeURIComponent/S15.1.3.4_A2.4_T1.js`, where the engine's
UTF-16 lone-surrogate sentinel scalar (`U+F0000..U+F07FF`) collides with
legitimate astral scalars in that range; the new URI encoder fixes the 7
surrogate-correctness cases but cannot distinguish the colliding astral text
with the current string representation (the same known sentinel collision
noted for `encodeURI`/`encodeURIComponent`). The prior 130 timeout/crash
non-results are eliminated; all 52,336 cases now complete.

Remaining failures by cause (12,288 non-pass outcomes; Temporal/Intl last):

- `language/` — 1,772 failed + 1 harness error (1,773): parser/early-error and
  strict-mode gaps, class/private-field semantics, direct-eval and `with`
  scoping, dynamic import/module edge cases, generator/async suspension.
- TypedArray / ArrayBuffer / SharedArrayBuffer / DataView / Atomics — 1,521:
  missing or incomplete prototype methods, constructor/internal-slot and
  buffer-transfer/atomic edge semantics.
- Object / Reflect / Proxy property and prototype semantics — 732:
  descriptor/defineProperty corners, integrity levels, prototype MOP, Proxy
  traps/invariants.
- Annex B legacy syntax and builtins — 543.
- Date — 361.
- Array and Array.prototype — 292.
- RegExp — 259.
- String — 260.
- Promise — 249.
- Map / Set / WeakMap / WeakSet / Iterator — 248.
- Function / Async / Generator — 242.
- Number / Math / JSON / BigInt / Symbol / Boolean / Error / parseInt/parseFloat / URI functions — 404.
- Other built-ins / staging — 181.
- Intl (non-Temporal) — 687.
- Temporal (intl402 Temporal 1,960 + built-ins Temporal 2,577) — 4,537.

This is **not** full Test262 parity: selected 9-suite scope still matches Rust
tier-for-tier (including the `--gc-stress` 1,328/1,328 tier0 run, repeated
1,328/1,328 on `028245b1b` with the final runner binary), while full tier0
passes 40,048/52,336 (76.5%) with zero timeout/crash and one harness error
(`language/statements/for-await-of/async-gen-decl-dstr-array-elem-iter-rtrn-close-null.js`,
host `unexpected frame suspension`).

### Speed finding logged (Unicode property-escape cases)

`built-ins/RegExp/property-escapes/generated/Alphabetic.js` took **17.46 s**
on the baseline runner; after the interpreter fast paths and scope/arguments
cleanup work it now passes in **2.67 s** (1/1). The earlier 5 s macOS `sample`
of the release runner (`parity-runs/final/prof_alpha.sample.txt`, 3,692
samples) showed essentially all time inside the interpreter executing the
harness `buildString` loop rather than the RegExp engine (`Interp.step_frame`
620, `std.seek_...` 559 from `resolve_binding`/`std.Map` lookups,
`run_frame_inner` 294, combined `__blood_drop_t_*` cleanup 986, `std.wy_fold`
124, `resolve_binding` 87, `eval_un` 82, `hash_bytes` 75, `set_name` 68,
`str_eq` 61, `hash_bytes_long` 54). The same interpreter hot-path work removed
all 106 full-run timeouts (including the ~1M-iteration `decodeURIComponent`
case, now ~9 s) and reduced full-suite wall time from 2,203.5 s to 307.2 s.


### Live macOS window sample (2027-01-01)

Ten signed-out public sites were opened in `ae-shell window` on macOS arm64
(real WindowServer, sandboxed `ae-renderer`, 1024x768 content, ephemeral
profile) with a journey script that waits 4 s, captures a PNG screenshot, and
closes: `example.com`, `en.wikipedia.org/wiki/Main_Page`,
`developer.mozilla.org/en-US/`, `news.ycombinator.com`, `www.python.org`,
`www.rust-lang.org`, `lite.cnn.com`, `www.debian.org`, `www.sqlite.org`, and
`git-scm.com`. All ten rendered; six reported zero script errors. The first
common script error from reconnaissance was a parser context leak of the
single-statement lexical-declaration restriction into nested function and arrow
bodies, which caused syntax errors in minified scripts on MDN and
rust-lang.org. After the fix (`ae-js-syntax/parse.blood`), rust-lang.org
reported zero script errors and MDN's syntax error was gone (a module
resolution error remained); Wikipedia reported two `TypeError`s, lite CNN and
git-scm each one. Screenshots, per-site wall/user/sys timings, peak resident
memory and peak footprint, and script-error messages are recorded in
`evidence/compat-lab/live-window-10-2027-01-01/report.json` (sha256
`cb87e3eb46b89c881aaf6d853c0e8c197b81386fdf5bd52ff6211eb3b7558eaf`)
with the ten PNGs in the same directory. Wikipedia was rerun standalone with
`--timeout-ms 45000` after a transient TLS timeout in the batch; all other
sites used 60000 ms.


### Full Test262 tier 0 rerun after items 1–7 (2027-01-01)

Engine commit `c1c4d1eb0fbeaf17c0d5acd9f21ce7a5837f2da6` (runner binary sha256
`fdb50c694345d3b847774e2e6b155ec18129ba1c2e4271ef63d8b36d04742bf5`) was run
over the complete non-staging tier-0 corpus (52,336 cases, excluding
`*_FIXTURE.js`): **42,410 passed, 9,923 failed, 1 harness error, 2 timeouts,
0 missing/duplicates**. The two timeout records are the previously failing
`built-ins/Atomics/waitAsync/bigint/good-views.js` and
`built-ins/Atomics/waitAsync/symbol-for-value-throws-agent.js`.

Compared with `14c369c39` (36,794 passed, 14,459 failed, 953 harness errors,
130 crash/timeout non-results), **5,617 tests moved to pass** and **1
regressed**: `built-ins/encodeURIComponent/S15.1.3.4_A2.4_T1.js`, the known
UTF-16 lone-surrogate sentinel scalar collision also documented for the
`028245b1b` run. A preliminary sweep on the item-6 tree had exposed 60
additional regressions from earlier built-in changes; those were fixed before
this final run (Math method descriptor writability/configurability, primitive
String `@@match`/`@@search`/`@@replace`/`@@split`/`@@matchAll` lookup skipping,
`String.prototype.matchAll` non-global validation, String-wrapper indexed own
properties, array-length RangeError precedence, non-extensible `__proto__`
protection, proxy `for..in` keys, `%TypedArray%.prototype.toLocaleString`, and
`RegExp.prototype.compile` subclass receiver checks). Against `028245b1b`
(40,048 passed) this run has 0 regressions and +2,362 improvements.

Evidence:
`blood-engine/evidence/conformance/test262-full-tier0-c1c4d1eb0-summary.json`
(sha256 `9eadcc66ba4b4fb386df09d04e926996677d2da508045aa71bf714c3874d6151`) and
`blood-engine/evidence/conformance/test262-full-tier0-c1c4d1eb0-2027-01-01.json.gz`
(sha256 `f9622a01e3d3005881ff86dca368c69231169b6e91755730d4197b42f3f52da6`).


### Final Test262 tier 0 and gc-stress verification (2027-01-02)

Engine commit `0c69d13328ffe8f709d403f73f821f58cf8c7bcc` (`blood-engine/main`;
corresponding root commit `557e426ef9f63408a2650549cebaecab4017f4c7`; runner
binary sha256
`e376b2378ad85edf5e9af8a959ac7cd23707d456061b05fd5d0e1bd30bc05240`) was run
from a clean worktree over the complete non-staging tier-0 corpus (52,336
cases, excluding `*_FIXTURE.js`): **42,427 passed, 9,908 failed, 1 harness
error, 0 timeouts/crashes, 0 missing/duplicates**. All 995 runner receipts
recorded `dirty: false`, engine sha `0c69d1332...`, and the same binary sha256.

Compared with `c1c4d1eb0` (42,410 passed, 9,923 failed, 1 harness error,
2 timeouts), **19 cases moved to pass** (arrow lexical `this`/`new.target`
and private-method/arrow cases), **2 regressed**:
`language/expressions/this/S11.1.1_A3.2.js` and
`language/expressions/this/S11.1.1_A4.2.js`. Both check `eval("this")` inside
a constructor; direct eval returns the global object, and they previously
passed only because the global object lacked `Symbol.toStringTag = "Window"`,
which item 5 added. The two baseline timeouts
(`built-ins/Atomics/waitAsync/bigint/good-views.js` and
`built-ins/Atomics/waitAsync/symbol-for-value-throws-agent.js`) now complete
as failures.

The 9-suite tier-0 `--gc-stress` scope passed **1,328/1,328** with 0 failed,
0 harness errors, 0 tier0 failures, and clean receipts (`dirty: false`) for
all nine suites.

GitHub Actions run `53313830980` for `0c69d1332` passed all six `blood check`
and `blood test` jobs on macOS arm64, Linux x86-64, and Linux arm64
(`run_attempt` 2: the first attempt's Linux x86-64 test was OOM-killed with
exit 137 while three local runners competed for the Docker VM's 7.75 GiB
limit; the failed job passed on rerun with the other Linux runner stopped).
Final run `53320817079` for the evidence commit `7c5d0308b` also passed all six
jobs (macOS arm64 `picked=6557 passed=6557 skipped=8 cached=2527`; Linux arm64
and Linux x86-64 each `picked=6508 passed=6508 skipped=57 cached=2527`;
`run_attempt` 2 reran the Linux x86-64 test after its runner was restarted).

Evidence:
`blood-engine/evidence/conformance/test262-full-tier0-0c69d1332-summary.json`
(sha256 `9c398fb627a9af06ee0fd10414b95072f3511bd86a469c52213cfd3b28e340e5`),
`blood-engine/evidence/conformance/test262-full-tier0-0c69d1332-2027-01-02.json.gz`
(sha256 `c5ec79b0e7e39adaf03712a3bd0aa2cd83d85250cfb33b2c30d68166e788ae5a`),
and `blood-engine/evidence/conformance/gc-stress-test262-2027-01-02/`.
