# ae-regex Blood port — status

Blood 0.0.26 edition of `crates/ae-regex` (namespace `ae.regex`), updated to
upstream Rust Aux Engine commit `80d9660b` (the regex changes in `046064a6d`,
`68c6dfa5d`, and `517caf679`).

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `engine_tests.blood` | Complete public API. Added `RegexError.is_stack_exhausted`, shared recursion guard (`ae.base.STACK_EXHAUSTED_MESSAGE`), and the new engine differential / public API / escaped-hyphen / nesting-limit tests. |
| `src/ast.rs` | `ast.blood` | Complete; unchanged by `80d9660b`. |
| `src/class.rs` | `class.blood` | New: compiled `ClassMatcher` with sorted/merged ranges, ASCII bitmap fast path, binary search for non-ASCII, complement shorthands, and ignore-case canonicalization. |
| `src/nfa.rs` | `nfa.blood` | New prioritized Thompson/Pike VM: deduplicated ordered thread lists, epsilon closure in DFS priority order, leftmost-first accept semantics, capture slots, direction-aware lookaround subprograms, step budget, and declined quantifiers falling back to the backtracker. |
| `src/backtrack.rs` | `backtrack.blood` | New compiled backtracker: explicit choice stack plus undo journal for captures/counters (no per-split thread clone), precompiled `ClassMatcher` predicates, single-code-unit fast paths, and recursion guard. |
| `src/classset.rs` | `classset.blood` | Complete; unchanged by `80d9660b`. |
| `src/parse.rs` | `parse.blood` | Complete. Added `ClassEscape[+UnicodeMode] :: -` (`\-` inside Unicode classes), recursion depth checks in `disjunction` and nested `v`-mode classes, and the `is_stack_exhausted` error path. |
| `src/text.rs` | `text.blood` | Complete. Removed the old linear `class_matches` scan superseded by `ClassMatcher`. |
| `src/unicode_data.rs`, `src/unicode17.rs`, `src/classset.rs`, `src/ast.rs`, `src/emoji_sequences.rs`, `src/props.rs` | matching `*.blood` | Complete; unchanged by `80d9660b`. |
| `tests/heavy_workloads.rs` | `heavy_workloads_tests.blood` | Ported all five guarding tests with the same <3 s time bounds (bounded so the suite cannot hang). Includes the 1,000,000-unit anchored `\p{Alphabetic}+` scan, 1,048,464-unit BMP `\s` negative scan, nested-quantifier no-match, modifier/class cases, and 2,000-unit backreference journal match. |
| `examples/regex_bench.rs` | — | Not ported: Blood has no example binary target in this package layout. The same workloads are exercised deterministically by `heavy_workloads_tests.blood`; no timing report CLI is claimed. |

## Adaptive notes

- **No `Rc`/`RefCell`.** Blood owns values directly. Capture slot vectors are
  cloned on thread split and left empty when a pattern has no capturing groups,
  which keeps the no-capture heavy scans allocation-free per character.
- **Stack budget.** Blood's runtime exposes the shared depth budget
  `ae.base.stack_depth_exhausted` rather than a native stack-address probe.
  `parse.blood`, `nfa.blood`, and `backtrack.blood` thread the parser/compiler
  depth into that budget and return `ae.base.STACK_EXHAUSTED_MESSAGE`, exposed
  through `RegexError.is_stack_exhausted()`.
- **Flat namespace.** All module helpers keep upstream names or module prefixes
  (`class_matcher_compile`, `class_matcher_accepts`,
  `class_matcher_matches_canonical`, `nfa_*`, `bt_*`).
- **Dependency.** `package.blood` adds the internal `ae-base` package edge for
  `ae.base.STACK_EXHAUSTED_MESSAGE` and the depth budget; no external crates.

## Verification

- Rust reference test count at `80d9660b`: **60 `#[test]`** attributes
  (`crates/ae-regex/src` + `tests/heavy_workloads.rs`), up 10 from
  `47e5ce48`.
- Blood: **60 test blocks, 60 passed, 0 failed, 0 skipped, 0 refused**.
  - 10 new upstream tests represented as 10 Blood tests
    (5 in `engine_tests.blood`, 5 in `heavy_workloads_tests.blood`).
  - Existing 50 Blood tests preserved and passing.
- Differential test compares the Pike VM against the compiled backtracker over
  the upstream 60-pattern, 21-text, 8-flag-set matrix (patterns the NFA
  declines are skipped, matching upstream's `exec_both`).
- `blood check crates/ae-regex` — ok
- `blood lint crates/ae-regex` — `ok: 0 lint findings`
- `blood check` (workspace) — ok

## Remaining gaps

- `examples/regex_bench.rs` has no Blood equivalent (no example target in this
  package); the workloads are covered by bounded tests instead of a benchmark
  binary.
- The JS-visible `RangeError` mapping lives in `ae-js-vm` (outside this task's
  allowed files). `ae-regex` now provides the upstream
  `RegexError.is_stack_exhausted()` predicate and the recursion guard; the
  existing `ae-js-vm` regex bridge still maps all compile errors to
  `SyntaxError` and must consult `is_stack_exhausted()` to surface
  `RangeError` exactly like upstream.
- Timing assertions are generous guards (<3 s) rather than hardware
  benchmarks, exactly as upstream documents for `heavy_workloads.rs`.
