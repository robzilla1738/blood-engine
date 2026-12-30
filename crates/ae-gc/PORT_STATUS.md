# ae-gc Blood port — delta status (upstream 80d9660b)

This package is the Blood edition of the Rust crate `crates/ae-gc`
(namespace `ae.gc`). It keeps the existing dual-region heap, Trusted Space,
SATB marking, snapshots, weakness, DOM slot reclamation, and tests while
porting the upstream `80d9660b` deltas.

## Ported in this delta

| Upstream source | Blood source | Ported behavior |
|---|---|---|
| `external_table.rs` | `external_table.blood` | `insert_sized`, `update_bytes`, `total_bytes`; automatic heap-byte charge for `Vec<u8>` payloads; slot byte charge inherited/released across free and close. |
| `rooting.rs`, `ops.rs`, `trusted_space.rs` | `rooting.blood`, `ops.blood`, `trusted_space.blood` | `Trace.external_bytes` default hook; `TypeOps.external_bytes_fn` / `OpsCatalog.external_bytes`; per-cell `external_bytes` metadata with total and nursery totals maintained on insert, sweep, relocation, and snapshot refresh. `Trace.BARRIERED_EDGES()` default method (Blood has no associated constants); `TypeDescriptor.barriered_edges` / `TypeOps.barriered_edges`; `DescriptorFlags` registration; built-in `GcField`, leaf, and `DomNodeCell` implementations advertise barriered edges. |
| `heap.rs` external budgeting | `heap.blood` | `DEFAULT_NURSERY_EXTERNAL_TRIGGER_BYTES`; `GcHeap.insert_external_sized`, `update_external_bytes`, `set_host_external_bytes`, `external_bytes`, `nursery_external_bytes`; nursery external trigger ratchet; `GcScope` sized/update wrappers. |
| `heap.rs`, `heap/minor.rs`, `nursery.rs` remembered set / barriers | `heap.blood`, `nursery.blood` | Opened and unbarriered owner sets with one-entry `latest` fast path; `open_for_mutation` barrier before `GcHeap.write_cell` and every `GcScope` mutation entry point; allocation/promotion/snapshot recording of unbarriered owners; minor discovery reads only remembered owners; exhaustive `find_unremembered_owner` check; `GcError.MissedWriteBarrier(CompressedPtr)` returned before anything moves; `GcHeap.set_remembered_set_verification` toggle; invariant audit reports unremembered old-space edges. |
| `heap.rs` lazy sweep / deferred compaction | `heap.blood` | `sweep_major_step` now frees dead cells without moving live objects (`free_dead_cells_impl`), queues bounded Immix evacuation candidates in `pending_compaction`, and compacts them in `compact_old_space`; `sweep_major`/`sweep_major_step` finish by compacting; a scavenge inside a scope frees dead cells only and leaves `is_compaction_pending()` true; `is_compaction_pending` and failure to start a major cycle while compaction is pending are modeled truthfully; `begin_major_collection_incremental`, `process_main_thread_marking_budget`, `relocation_epoch`, bounded pause stats, and truthful `is_satb_worker_spawned` / `is_concurrent_marking_idle`. |
| `satb.rs` pause telemetry | `satb.blood` | `PauseStats` is a bounded 4096-sample ring buffer with `total_count` and retained `max_ns`. |
| `tests/external_and_lazy_sweep.rs` | `external_and_lazy_sweep_tests.blood` | All 7 test titles ported and passing, with `GcHeap.external_bytes()` / `nursery_external_bytes()` in place of new `GcHeapStats` fields. |
| `tests/moving_collections.rs` | `moving_collections_tests.blood` | All 3 test titles ported: stack-rooted scavenge inside a scope, sweep finished in scope leaves only compaction pending, and randomized graph model (`MovingWorld`). Compaction really moves old cells and updates roots/edges/remembered sets. Blood's `Root` handles are affine, so removed roots are released explicitly; the randomized loop uses 12 seeds × 150 rounds (upstream 48 × 300) to stay inside the default Blood test timeout while still exercising both compaction and scavenge-with-sweep-pending. |
| `tests/remembered_set.rs` | `remembered_set_tests.blood` | All 6 test titles ported: every mutation entry point remembers old owners, payload-only mutation coverage, promoted owner of younger survivor, untouched old owners stay out, missed barrier audit + `MissedWriteBarrier` before movement, and randomized shadow-copy agreement across minor/major collections. |
| `tests/smoke.rs` (3 new cases) | `smoke_tests.blood` | `repeated_minor_scavenges_preserve_old_to_young_and_promoted_chains`, `lazy_concurrent_directory_survives_interleaved_major_and_minor_cycles`, and `snapshot_restore_rejects_reverse_order_overlapping_nursery_cells` ported and passing. |

## Exact remaining gaps

1. **`GcHeapStats` layout is unchanged.** Other crates (notably `ae-js-vm`)
   construct `GcHeapStats` literals; adding upstream `external_bytes` /
   `nursery_external_bytes` fields would require editing active crates. The
   values are exposed through `GcHeap.external_bytes()` and
   `GcHeap.nursery_external_bytes()` instead.
2. **`GcConfig` layout is unchanged.** The external trigger is the upstream
   default `min(2 MiB, nursery_semi_space_bytes)` rather than a new config
   field, so existing config literals stay compatible.
3. **`Trace::BARRIERED_EDGES` is a defaulted trait method**, not an associated
   `const`: Blood has no associated constants. Type implementations return
   `true`/`false` from `fn BARRIERED_EDGES() -> bool`; default remains `false`.
   The remembered-set verification toggle defaults to `true` in Blood (Rust
   uses `cfg!(debug_assertions)`).
4. **Upstream internal optimization unit tests are not ported.**
   `src/cell_starts.rs` (3 unit tests) and `src/forwarding.rs` (1 unit test)
   back internal structures Blood does not have; Blood keeps direct
   `TrustedSpace` cell lookup and `Map` forwarding.
5. **`tests/remembered_set.rs` `FalsePromise` interior mutability** is modeled
   with an inline `GcField` raw store outside a barrier (Blood has no `unsafe`
   or `Mutex<GcField>` guard type in the crate); the behavior under test
   (barrier promise violated behind the collector's back) is identical.
6. **Randomized moving stress is runtime-scaled** as noted above (12 × 150).
   Full upstream 48 × 300 is functionally supported but exceeds the default
   Blood test timeout under the interpreter. The deterministic sparse-block
   tests run at upstream sizes (8,192 tenured links).

## Verification snapshot

- `blood check crates/ae-gc` — ok
- `blood test crates/ae-gc` — 79 picked / 79 passed / 0 failed
  (all 74 upstream integration test titles are ported; upstream Rust also has
  4 internal unit tests in `cell_starts.rs`/`forwarding.rs` not ported. Blood
  additionally keeps 5 local `kani_proofs.blood` tests, so 67 + 12 new = 79.)
- `blood check` (workspace from `blood-engine/`) — ok
- `blood lint crates/ae-gc` — 0 lint findings
