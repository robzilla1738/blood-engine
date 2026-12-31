# ae-wasm Blood port — delta status (upstream 80d9660b)

This package is the Blood edition of the Rust crate `crates/ae-wasm`
(namespace `ae.wasm`). The existing interpreter, types, validation, SIMD,
GC, memory64, exception, table, thread, and host-callback tests are preserved;
this delta ports the JS-02 thread/memory64 changes.

## Ported in this delta

| Upstream source | Blood source | Ported behavior |
|---|---|---|
| `src/threads.rs` | `threads.blood`, `threads_tests.blood` | `AtomicInstruction.requires_shared_memory` now returns true only for `Wait32`/`Wait64`; `check_memory` traps `UnsharedMemory` only for waits; atomic loads/stores/RMW/CAS/notify execute on unshared memories; `AtomicMemory.execute` implements wait32/64 not-equal (1), finite timeout (2), and matching-infinity unsupported paths; `range`/alignment split. Both unit tests renamed/updated to upstream semantics and the unshared-memory integration assertions added. |
| `src/memory64.rs`, `src/exec/api.rs` | `exec.blood`, `memory64_tests.blood` | `Store.new_shared_memory` and `Store.new_shared_memory64` constructors with maximum/page-bound validation; both new upstream tests (`shared_memory64_atomics_use_64_bit_addresses_and_wait_semantics`, `host_shared_memory_constructors_link_with_shared_declarations`) ported and passing. |
| `src/exec/api.rs`, `src/exec/mod.rs`, `src/exec/dispatch.rs` | `exec.blood`, `exec_vm.blood`, `exec_init.blood`, `call_tests.blood` | Upstream stepped host-call compatibility surface added over the existing Blood `HostStep`/`SuspendedRun` machinery: `ImportValue.HostSlot(u64)`, `HostAbort` (`Trap`/`Exception`), `CallSession`, `CallStep` (`Done`/`Uncaught`/`HostCall`), `Instance.start_call`/`start_call_addr`, `Store.resume_call` with result-signature validation, host trap abort, and catchable host-exception unwinding (`CallStep.Uncaught` when unhandled). Existing `HostFunc.suspend`/`Instance.invoke_step`/`resume_step`/`cancel_step` remain unchanged. Also added the diff's `Instance.instantiate_in_store_deferred_start`, `Module.tag_type`/`imported_tag_type`/`exported_tag_type`, and `Store.new_tag`. 7 focused tests cover host-slot round trips, multi-call sessions, signature/trap aborts, caught and uncaught host exceptions, shared-function addressing, deferred start, tag types, and the preserved native host-step API. |

## Exact remaining gaps

1. **Structural split only.** Upstream moved `exec.rs` into
   `exec/{api,dispatch,memory,mod,numeric,simd,tables}.rs`; Blood already has
   equivalent `exec*.blood` modules, so no file split was needed.
2. **`CallStep.Uncaught.exn_id` detail.** The host-abort path preserves the
   exception id when a `catch_ref`/`catch_all_ref` handler allocates one before
   the exception unwinds, but Blood's uncaught-exception slot records only
   `(tag, args)`, so an uncaught exception originating from a guest `throw_ref`
   after a resumed call reports `exn_id: .None`. The exception type, tag, and
   payload match upstream.
3. **Shared backing store / host callbacks / tags / exceptions / start** were
   already merged in earlier Blood tasks (T134/T145/T149/T161) and are covered
   by the existing tests; the exec split adds no other upstream behavioral
   delta beyond the memory64/thread changes and compatibility API ported above.

## Verification snapshot

- `blood check crates/ae-wasm` — ok
- `blood test crates/ae-wasm` — 180 picked / 180 passed / 0 failed
  (upstream Rust at `80d9660b`: 173 tests; 7 added compatibility/API tests)
- `blood check` (workspace from `blood-engine/`) — ok
- `blood lint crates/ae-wasm` — no warnings/errors in edited lines (baseline advice only)
