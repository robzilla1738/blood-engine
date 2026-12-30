# ae-gc Blood port — delta status (upstream 80d9660b)

This package is the Blood edition of the Rust crate `crates/ae-gc`
(namespace `ae.gc`). It keeps the existing dual-region heap, Trusted Space,
SATB marking, snapshots, weakness, DOM slot reclamation, and tests while
porting the externally-feasible JS-05 deltas from upstream `80d9660b`.

## Ported in this delta

| Upstream source | Blood source | Ported behavior |
|---|---|---|
| `external_table.rs` | `external_table.blood` | `insert_sized`, `update_bytes`, `total_bytes`; automatic heap-byte charge for `Vec<u8>` payloads; slot byte charge inherited/released across free and close. |
| `rooting.rs`, `ops.rs`, `trusted_space.rs` | `rooting.blood`, `ops.blood`, `trusted_space.blood` | `Trace.external_bytes` default hook; `TypeOps.external_bytes_fn` / `OpsCatalog.external_bytes`; per-cell `external_bytes` metadata with total and nursery totals maintained on insert, sweep, relocation, and snapshot refresh. |
| `heap.rs` external budgeting | `heap.blood` | `DEFAULT_NURSERY_EXTERNAL_TRIGGER_BYTES`; `GcHeap.insert_external_sized`, `update_external_bytes`, `set_host_external_bytes`, `external_bytes`, `nursery_external_bytes`; nursery external trigger ratchet; `GcScope` sized/update wrappers. |
| `heap.rs` lazy sweep / marking | `heap.blood` | Incremental `sweep_major_step(max_cells)` with a pending-sweep cursor; `process_main_thread_marking_budget(max_cells)` preserving leftover mutator-gray work; `begin_major_collection_incremental`; `is_satb_worker_spawned`, `is_concurrent_marking_idle`, `relocation_epoch`; truthful `is_compaction_pending` / `compact_old_space` because this port compacts synchronously inside sweep. |
| `satb.rs` pause telemetry | `satb.blood` | `PauseStats` is now a bounded 4096-sample ring buffer with `total_count` and retained `max_ns`. |
| `tests/external_and_lazy_sweep.rs` | `external_and_lazy_sweep_tests.blood` | All 7 test titles ported and passing, with `GcHeap.external_bytes()` / `nursery_external_bytes()` in place of the new `GcHeapStats` fields and `ExternalPayload` using `bytes.len()`. |

## Exact remaining gaps

1. **`GcHeapStats` layout is unchanged.** Other crates (notably `ae-js-vm`)
   construct `GcHeapStats` literals; adding upstream `external_bytes` /
   `nursery_external_bytes` fields would require editing active crates. The
   values are exposed through `GcHeap.external_bytes()` and
   `GcHeap.nursery_external_bytes()` instead.
2. **`GcConfig` layout is unchanged.** The external trigger is the upstream
   default `min(2 MiB, nursery_semi_space_bytes)` rather than a new config
   field, so existing config literals stay compatible.
3. **Moving-collection and remembered-set tests are not ported**
   (`tests/moving_collections.rs`: 2 tests, `tests/remembered_set.rs`: 6
   tests). Blood's minor discovery scans every old-space record and
   `rebuild_remembered_set` recomputes the complete old-to-young owner set, so
   a missing write barrier cannot lose a young object; upstream's
   `BARRIERED_EDGES` trait const, exhaustive `MissedWriteBarrier` audit/error,
   and `set_remembered_set_verification` toggle are not modeled.
4. **Deferred compaction is not modeled.** Sweep performs the bounded Immix
   evacuation inline, so `is_compaction_pending()` is always false and
   `compact_old_space()` returns empty statistics rather than deferring
   compaction across a scope boundary.
5. **Upstream `cell_starts.rs` / `forwarding.rs` are internal optimizations.**
   Blood keeps direct `TrustedSpace` cell lookup and `Map` forwarding; the three
   `cell_starts` unit tests and the `forwarding` unit test are not ported.
6. **Three newer `tests/smoke.rs` cases are not ported**
   (`repeated_minor_scavenges_preserve_old_to_young_and_promoted_chains`,
   `lazy_concurrent_directory_survives_interleaved_major_and_minor_cycles`,
   `snapshot_restore_rejects_reverse_order_overlapping_nursery_cells`).

## Verification snapshot

- `blood check crates/ae-gc` — ok
- `blood test crates/ae-gc` — 67 picked / 67 passed / 0 failed
  (upstream Rust at `80d9660b`: 78 tests)
- `blood check` (workspace from `blood-engine/`) — ok
- `blood lint crates/ae-gc` — no warnings/errors
