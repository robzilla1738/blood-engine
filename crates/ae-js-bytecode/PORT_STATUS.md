# ae-js-bytecode Blood port — delta status (upstream 80d9660b)

This package is the Blood edition of the Rust crate `crates/ae-js-bytecode`
(namespace `ae.js.bytecode`). Existing round-trip, direct-eval, BigInt, and
source-text tests are preserved; this delta ports the JS-09 hot-file changes.

## Ported in this delta

| Upstream source | Blood source | Ported behavior |
|---|---|---|
| `src/op.rs` WTF-16 decode | `op.blood` | Bounded `Vec` capacity in `Program.from_bytes` for `Constant.Wtf16` so a hostile length is rejected as `truncated bytecode` instead of preallocating billions of units. |
| `src/op.rs` `AEJSBC03` | `op.blood` | Program image format v3 with a deduplicated private-name chain table; `AEJSBC01`/`AEJSBC02` images still decode. Blood keeps `ByteFunc.private_names: Vec<(str, str)>` for cross-crate compatibility, so sharing is structural (one chain serialized once), not an `Arc` pointer. |
| `src/compile/*` binary lowering | `compile.blood` | `compile_binary` now walks left-associative chains iteratively and applies operators from the left via `compile_operator`, so long sums do not recurse per operand. |
| `src/compile/*` arguments object | `compile.blood` | `arguments` is created only when `func_mentions_arguments` sees an identifier/binding/eval reference; scanners thread an `include_eval` mode and detect declaration names such as `var arguments` / `function arguments`. |
| `src/lib.rs` tests | `lib.blood` | 8 upstream tests ported: WTF-16 truncation, WTF-16 round-trip, private-chain sharing (adapted to chain-content equality + round-trip), linear image growth, redeclaration at any depth, long sum/left association, arguments-object reachability, and `a_tree_too_tall_for_the_stack_is_a_compile_error`. |

## Exact remaining gaps

~~1. `a_tree_too_tall_for_the_stack_is_a_compile_error` (1 Rust test) remains unported.~~ — closed: `Script.height` (`ae-js-syntax`) and `WALK_BYTES_PER_LEVEL` / `compile_script_with_stack_budget` / `CompileError.is_stack_exhausted` (`ae-js-bytecode`) are now wired, using an explicit stack budget because Blood has no mutable thread-local or public stack-address probe.
1. **No `Arc` in `ByteFunc.private_names`.** The image is linear in private
   field count via the chain table, but in-memory vectors are still copied per
   function because other Blood crates construct and read the existing field
   type directly.
~~2. `Op` remains movable rather than `@derive(Copy)`~~ — closed: `Op` now
   derives `Copy, Eq`; the redundant compiler-side `op.clone()` was removed.

## Verification snapshot

- `blood check crates/ae-js-bytecode` — ok
- `blood test crates/ae-js-bytecode` — 13 crate tests / 13 passed / 0 failed
  (upstream Rust at `80d9660b`: 13 tests)
- `blood check` (workspace from `blood-engine/`) — ok
- `blood lint crates/ae-js-bytecode` — no warnings/errors
