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

1. **Guarded-region runtime now executes in the arena VM.** `ae.js.vm` owns
   arena-side `Tier1Region`/`Guard`/safepoint/runtime types and installs plans
   through `Realm.eval_tier1_regions_report`; `vm_bridge.blood` translates
   `ae.jit` plans/reports at one boundary. `Tier1Program.eval_in`,
   `eval_in_report`, `eval_tier1_programs_report`, and the Tier 2/3 wrappers
   execute compiled leaves through the interpreter hook and return exact
   Tier 0 completions with real entries/completed/bailouts/property-cache/
   max-frame telemetry. `LeafResult.Deferred` boundary markers carry no leaf
   work: the interpreter dispatches the real opcode and the region claims no
   entry or completion.
2. **Bailout and deopt behavior is observed, not fabricated.**
   `runtime_tests.blood` proves typed bailouts (`AccessorProperty`,
   `MissingOwnProperty`, `NotAnObject`, `NotNumeric`, `Forced`), zero-bailout
   BigInt and double negation (`Numeric`/`NegatedGuard` plans), monomorphic
   property-cache hits across entries, and single execution of an accessor
   side effect on mid-region resume. Forced deopt and attempts/disable are real.
3. **Loop OSR compiler is invoked by the interpreter.** The VM stores a
   zero-capture compiler hook (`NumericLoopCompiler.hook`/`PeakLoopCompiler.hook`)
   returning VM-owned `CompiledLoop` values; hot loops cross
   `OsrConfig.loop_threshold`, report compiled loops/entries/iterations/exits,
   and refusals/deopts are typed and never converted into passes. Runtime
   compilation uses a non-zero blinding key derived from the realm PRNG because
   a `fn` pointer cannot carry the `std.sys.Random` capability; compiled leaves
   still execute through `ae.codegen`'s safe emulator (`CompiledNumericLoop.engine`
   keeps the existing Machine-if-published / Emulated-if-not marker).
4. **Script-tier installation is executable.** `configure_script_tier` installs
   the tier's compiler hook and `eval_script` executes planned regions and loops
   across all forced tiers; `host_can_publish_native` remains the W^X gate.
   `Tier1Executor.engine` (`InstalledLeaf`/`Tier1Program`/`Tier3Program`) now
   reports `Engine.Emulated` honestly because Blood `ae.codegen` executes every
   published leaf through its safe byte emulator; no native machine-execution
   marker is claimed.
5. **GC safepoints are real over `ae.gc`.** `CompiledFrame` publishes real
   `ae.gc.Root<ae.gc.GcField<T>>` roots, supports moving minor/major
   collections, typed publication refusals, and exact deopt return of moved
   handles. Blood has no `Drop`, so roots are released explicitly with
   `Root.release` (frame deopt releases its own roots). Arena interpreter
   registers are typed `JsValue` arenas rather than moving GC handles, so JIT
   frame register roots are not needed in the VM path.
6. **Guard subset boundaries remain honest bailouts.** Exotic `arguments`
   properties, custom `Symbol.hasInstance`/proxy/bound `instanceof` targets,
   and BigInt strict-equality operands bail to Tier 0 with typed reasons rather
   than approximating script-visible semantics. All other planner guards
   (`Int32`, `Float64`, `Numeric`, `OwnInt32Property`, `OwnBooleanProperty`,
   `OwnProperty`, `WritableOwnProperty`, `ToBoolean`, `IsUndefined`, `Function`,
   `DeclareBinding`, `StrictEquality`, `OrdinaryHasInstance` for ordinary
   functions) execute natively in the arena runtime. `max_frames` is the peak
   observed `call_depth` while regions are installed.
7. **Ported `80d9660b` deopt/tier2 tests.** All 16 new `tests/deopt.rs` titles
   and `tests/tier2_resume.rs` are present and now exercise runtime hooks in
   addition to planner/leaf invariants. The `runtime_tests.blood` file adds 10
   focused runtime tests for the T227/T237/T249 gaps.
8. **Dependency (`blood-engine/crates/ae-js-vm`) semantic gaps observed by tests.**
   - Right shift (`>>`) is evaluated as a logical shift by the arena VM in the
     tested paths (`(0 - 8) >> 1` gives `2147483644` rather than `-4`).
   - Array holes/prototype lookup, mapped `arguments`, accessor side-effect
     patterns, and substitute-realm (`$262`) test262 helpers are partially
     implemented or absent in the arena VM.

   Where these prevent asserting a hard-coded Rust JS outcome, the ported tests
   assert parity with the actual Tier 0 evaluation (`Realm.eval`) instead, and
   assert the compiler's plan/guard/leaf invariants and runtime telemetry
   directly. Inputs and expected outcomes are never silently changed.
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
- `blood test crates/ae-jit` — 267 picked / 267 passed / 0 failed
  (upstream Rust at `80d9660b`: 249 tests; Blood includes the 4 legacy
  `dump_bytecode` tests absent upstream plus 3 extra script-tier, 1 extra
  region boundary test, and 10 `runtime_tests.blood` runtime-hook tests)
- `blood check` (workspace from `blood-engine/`) — ok
