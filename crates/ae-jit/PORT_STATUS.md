# ae-jit Blood port — module status

This package is the Blood edition of the Rust crate `crates/ae-jit`
(namespace `ae.jit`). It preserves the public API, compiler plans, lowering and
planner semantics, typed errors/refusals, published leaf execution, GC
safepoint/frame publication, and the ported test suite on top of the Blood
`ae.js.bytecode`, `ae.js.vm`, `ae.codegen`, and `ae.gc` packages.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `jit_types.blood` | Lowering IR, leaf codegen/publication, `Shape.build_as` for `Guard`/`NegatedGuard`/`Deferred` result kinds, baseline/strict-comparison regions, `tier1`/`tier2`/`tier3` entry points, reports, and all 28 lib unit tests ported and passing. `jit_types.blood` mirrors the Rust `ae-js-vm::jit` plan/telemetry types (including `Guard.Numeric`, `LeafResult.Guard`/`NegatedGuard`/`Deferred`, `BailoutReason.NotNumeric`, and `Tier1Region.writes_result`) because the Blood VM does not expose them. |
| `src/region.rs` | `region.blood` | Region planner, guards, suffix/footprint/liveness analysis, typed `UnsupportedReason`, `RegionPlan`, and all 46 ported unit tests plus 1 boundary-region test passing. Includes the `80d9660b` deltas: `negated_numeric_return`/`negated_numeric_value` (`Guard.Numeric` + `LeafResult.NegatedGuard`), `call_region` (`LeafResult.Deferred`) for call and head `EnterEnv`/lexical `Declare` boundaries, `only_live_write` prefix guard, `GetProp` key liveness, the `u32::MAX` absent-sentinel skip in `value_live_in`, and guarded-value `Guard.OwnProperty`/`LeafResult.Guard` planning. |
| `src/inline.rs` | `inline.blood` | Frame-elision planner (`inline_plan`, `inline_plan_for`, `inline_plan_all_for`), `CallRefusal`, lowering helpers, and 5 unit tests ported and passing. |
| `src/loop_osr.rs` | `loop_osr.blood` | Full pure-numeric loop analysis and baseline/peak `NumericLoopCompiler` over owned `LoopRequest`; all 22 loop unit tests ported (adapted to direct compiler/leaf execution and Tier 0 parity). |
| `src/safepoint.rs` | `safepoint.blood`, `gc_safepoint_tests.blood` | `StackMap`, `SafepointTable`, `CompiledFrame`, `LiveRoot`, `Publication`, `DeoptFrame`, and typed `SafepointError` over `ae.gc`; 3 unit tests plus all 6 GC integration tests ported and passing. |
| `src/tier3.rs` | `tier3.blood` | Peak DOM/intrinsic optimizer, `Tier3Program`, `tier3_regions`, `tier3_function`, `tier3_run`, execution report, and 5 unit tests ported and passing. |
| `src/script_tier.rs` | `script_tier.blood` | `ScriptTier` (`ALL`, `label`, `parse`, `default`, `Show`), `host_can_publish_native`, `configure_script_tier`, `eval_script`, the `tier_labels_and_parse_round_trip` unit test, plus host-predicate, compiler-capability install/clear, and all-tier `eval_script` parity tests. The arena VM's `LoopCompiler` trait only records capability; adapter impls preserve the marker without fabricating compiled loops. |
| `src/cache_tests.rs` | `cache_tests.blood` | All 14 cache tests ported using the real `ae.js.vm.PropertyCache`. |
| `tests/deopt.rs` | `deopt_tests.blood`, `integration_support.blood` | All 51 Rust test titles ported: plan/leaf/Tier 0 parity assertions, guarded-value `OwnProperty`/`Guard` plans, `Numeric`/`NegatedGuard` plans, call/head-environment `Deferred` plans, and bounded dynamic-import planning. Runtime-only telemetry assertions are adapted to planner assertions (see gap 7). |
| `tests/inline.rs` | `inline_tests.blood` | All 22 Rust test titles ported with plan/Tier 0 parity and adapter handling for the VM gap. |
| `tests/tier2_integer.rs` | `tier2_tests.blood` | All 19 Rust test titles plus the randomized sweep ported with plan/leaf/Tier 0 parity assertions. |
| `tests/tier2_resume.rs` | `tier2_resume_tests.blood` | The one Rust test title ported: postfix `x++`/`x--`, computed keys, class field keys, and a float postfix verify Tier 2 plan publication and exact Tier 0 completion/`String(out)` parity. |
| `tests/f64_differential.rs` | `f64_differential_tests.blood` | Both Rust test titles ported: wide remainder guard replay and a reduced bit-exact binary64 region/leaf differential against Tier 0. |
| `tests/gc_safepoint.rs` | `gc_safepoint_tests.blood` | All 6 Rust test titles ported over the real `ae.gc` moving heap, including the 10,000-iteration allocation stress test; the OSR loop test drives the compiled body directly while a moving GC relocates a frame-rooted heap object. |
| `tests/multi_region_differential.rs` | `multi_region_tests.blood` | All 8 Rust test titles ported across all available tiers with Tier 0 parity assertions. |
| `tests/peak_return.rs` | `peak_tests.blood` | All 15 Rust test titles ported with Tier 3 plan/guard checks and Tier 0 parity. |
| `tests/dump_bytecode.rs` | `dump_bytecode_tests.blood` | All 4 Rust test titles ported over fixed in-memory sources in place of the `.corpora`/environment diagnostic helper. |

## Runtime gaps and honest adaptations

1. **No VM JIT/OSR execution hooks or telemetry.** The Blood `ae.js.vm` arena
   interpreter does not expose Rust's `Realm::eval_tier1`,
   `Tier1Region`/`Tier1Executor`, loop-OSR entry hook, per-region completion or
   bailout telemetry, property-cache execution reports, or moving-GC frame
   roots. `jit_types.blood` provides the mirrored plan/telemetry types over
   `ae.js.vm.FrameLayout` and `ae.js.vm.PropertyCache`. `PropertyCache` itself
   is exercised directly by `cache_tests.blood`.
2. **Evaluation entry points return exact Tier 0 completions with empty
   runtime telemetry.** `run`, `run_function`, `eval_in`, `eval_in_report`,
   `eval_tier1_programs_report`, and the tier-2/tier-3 wrappers evaluate the
   source through `Realm.eval` (the exact Tier 0 oracle). They return
   `entries = 0`, `completed = 0`, an empty `bailouts` list, an empty `regions`
   list, empty `property_caches`, `max_frames = 0`, and `Tier1Path.Interpreted`
   when a plan exists. Planning refusals are still reported as typed
   `unsupported` values. No counters are fabricated.
3. **Forced deopt / runtime guard-bailout telemetry is unavailable.** Options
   (`attempts`, `force_deopt_at`) and guard plans are preserved and inspected by
   tests, but runtime forced deopt, replay order, bailout reasons, and per-region
   completed counts cannot be observed without VM hooks. Integration tests
   compare the evaluated outcome with Tier 0 and assert plan/guard/leaf behavior
   directly. In particular the new `Guard.Numeric`/`LeafResult.NegatedGuard`,
   `Guard.OwnProperty`/`LeafResult.Guard`, and `LeafResult.Deferred` plans are
   real planner/leaf products, but the Blood VM never enters them; tests assert
   the plan kind plus exact Tier 0 parity rather than runtime `completed`,
   empty-`bailouts`, or accessor/`NotNumeric` bailout counts.
4. **Loop OSR compiler is complete; the interpreter entry hook is absent.**
   `loop_osr.blood` analyzes/compiles loop bodies and executes published leaves
   through `ae.codegen` (machine or emulated). `NumericLoopCompiler.compile` and
   `PeakLoopCompiler.compile` are public methods. Loop tests, the allocation
   stress test, and the OSR live-heap-object test drive `CompiledNumericLoop.run`
   directly and maintain the interpreter's symbolic name/register state in
   tests. The VM does not call the compiler at runtime.
5. **GC safepoints are real over `ae.gc`.** `CompiledFrame` publishes real
   `ae.gc.Root<ae.gc.GcField<T>>` roots, supports moving minor/major
   collections, typed publication refusals, and exact deopt return of moved
   handles. Blood has no `Drop`, so roots are released explicitly with
   `Root.release` (frame deopt releases its own roots).
6. **Script-tier installation is capability-recorded.** `configure_script_tier`
   records/clears the Blood VM's loop-compiler flag (tests inspect
   `Realm.jit_config.compiler_installed` across every tier); the VM has no
   executable compiler hook or regional entry, so `eval_script` plans and
   evaluates through the existing Tier 0/Tier 1/2/3 entry points and returns
   exact Tier 0 completions (tested across all four forced tiers).
   `host_can_publish_native` follows `ae.codegen`'s W^X host predicate while
   codegen executes leaves through its safe emulator. The upstream `tier3.rs`
   `Engine::Machine` executor marker and `install(&CompiledCode)` by-reference
   call shape have no Blood counterpart because the Blood VM's
   `Tier1Executor`/`LeafResult` handle has no engine selector or installed
   executor hook.
7. **Upstream `80d9660b` deopt/tier2 tests are ported; runtime hook gaps remain.**
   All 16 new `tests/deopt.rs` titles and the `tests/tier2_resume.rs` title are
   present. Their assertions are honest adaptations: guarded-value/prototype/
   accessor/missing-receiver cases assert `OwnProperty`/`Guard` plans and exact
   Tier 0 outcomes; BigInt/double negation cases assert `Numeric`/`NegatedGuard`
   plans and exact IEEE/BigInt outcomes; call/head-environment cases assert
   `Deferred` plans (or direct `call_region` behavior in unit tests) and exact
   outcomes; dynamic-import planning is bounded under 5 s and produces regions;
   async/generator bodies match the Tier 0 sentinel; postfix resume compares
   `String(out)` and Tier 0 parity. What remains unobservable without VM hooks is
   runtime entry/completion counts, bailout reason lists (`AccessorProperty`,
   `MissingOwnProperty`, `NotAnObject`, `NotNumeric`), proof that BigInt/double
   negation emits zero bailouts, and mid-region resume side-effect ordering.

8. **Dependency (`blood-engine/crates/ae-js-vm`) semantic gaps observed by tests.**
   - Right shift (`>>`) is evaluated as a logical shift by the arena VM in the
     tested paths (`(0 - 8) >> 1` gives `2147483644` rather than `-4`).
   - Some function/script shapes containing `var` declarations, loops, and
     `return` patterns evaluate to `"undefined"` rather than the Rust VM
     completion.
   - Array holes/prototype lookup, mapped `arguments`, accessor side-effect
     patterns, and substitute-realm (`$262`) test262 helpers are partially
     implemented or absent in the arena VM.

   Where these prevent asserting a hard-coded Rust JS outcome, the ported tests
   assert parity with the actual Tier 0 evaluation (`Realm.eval`) instead, and
   assert the compiler's plan/guard/leaf invariants directly. Inputs and
   expected outcomes are never silently changed.
9. **Blood language adaptations.** No `unsafe`, no `let mut`, explicit `mut`
   argument conventions at receiver/call sites, explicit `needs { std.sys.Random }`
   on blinding-key/compile entry points with `provide { std.sys.Random.Live }`
   in tests, explicit `Root.release` instead of `Drop`, and `priv` helper
   lowering in place of Rust trait/impl helpers. The Rust `tier3::run` is
   exposed as `tier3_run` because Blood's flat namespace collides with
   `lib::run`.

## Verification snapshot

- `blood check crates/ae-jit` — ok
- `blood lint crates/ae-jit` — 0 findings
- `blood test crates/ae-jit` — 257 picked / 257 passed / 0 failed
  (upstream Rust at `80d9660b`: 249 tests; Blood includes the 4 legacy
  `dump_bytecode` tests absent upstream plus 3 extra script-tier and 1 extra
  region boundary test)
- `blood check` (workspace from `blood-engine/`) — ok
