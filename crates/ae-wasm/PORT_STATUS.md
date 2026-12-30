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

## Exact remaining gaps

1. **`CallSession` / `CallStep` / `HostAbort` public names.** Blood already
   exposes the cooperative host-call mechanism as `HostStep`, `SuspendedRun`,
   `PendingHostCall`, and `Instance.invoke_step` / `resume_step` /
   `cancel_step`; the upstream renamed types and `Store.resume_call` API are
   not duplicated because `ae-js-vm` and embedders currently consume the Blood
   spellings.
2. **Shared backing store / host callbacks / tags / exceptions / start** were
   already merged in earlier Blood tasks (T134/T145/T149/T161) and are covered
   by the existing 171 tests; no additional upstream behavioral delta was found
   in the exec split beyond the memory64/thread changes ported above.
3. **Structural split only.** Upstream moved `exec.rs` into
   `exec/{api,dispatch,memory,mod,numeric,simd,tables}.rs`; Blood already has
   equivalent `exec*.blood` modules, so no file split was needed.

## Verification snapshot

- `blood check crates/ae-wasm` — ok
- `blood test crates/ae-wasm` — 173 picked / 173 passed / 0 failed
  (upstream Rust at `80d9660b`: 173 tests)
- `blood check` (workspace from `blood-engine/`) — ok
- `blood lint crates/ae-wasm` — no warnings/errors
