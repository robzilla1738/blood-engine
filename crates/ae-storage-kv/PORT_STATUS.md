# ae-storage-kv Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-storage-kv` at Aux Engine
commit `80d9660b` (namespace `ae.storage.kv`). It implements the pure in-memory
MVCC B+ tree and the durable storage engine v2: paged copy-on-write B+ tree
(`data.db`) with double-buffered CRC32C-sealed meta pages, bounded Clock page
cache, deferred freelist, segmented checksummed WAL with torn-tail recovery,
checksummed external blob files, per-store locking, incremental checkpoints,
blob reclamation, ranked/ordered scans, and fail-closed corruption handling.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Complete: `Store`, `Snapshot`, `Transaction`, `Scan`, `Bound`, `KeyRange`, `WriteOp`, `KvError` (including `NotFound`/`AlreadyExists`/`Locked`), `WriteOp` write sets, `try_get`, `last`, `Scan.error`, memory + materialized durable snapshot reads; 7 tests (6 upstream + existing `restore` test). |
| `src/tree.rs` | `tree.blood` | Complete: immutable CoW B+ tree plus reverse `tree_last`; unchanged existing behavior. |
| `src/checksum.rs` | `checksum.blood` | Complete: CRC32C (Castagnoli) single-slice and multi-part checksum; 1 test ported (RFC 3720 check value). |
| `src/pager.rs` | `pager.blood` | Complete: 16 KiB pages, double-buffered meta encode/decode, 24-byte page header + 4-byte CRC32C trailer, Clock page cache with hit/miss stats, freelist allocation with safe reuse, stale-meta lookup. |
| `src/blob.rs` | `blob.blood` | Complete: bucketed checksummed blob files, atomic `.tmp` rename, strict sync, verification, temp cleanup, dead-blob deletion. |
| `src/btree_file.rs` | `btree_file.blood` | Complete: slotted leaf/branch pages, inline ≤4 KiB values and ≤1 KiB keys, external blob refs, CoW batch apply, splits, batch coalescing, point/range/reverse lookup, blob-id collection, entry collection with per-key error capture. |
| `src/wal.rs` | `wal.blood` | Complete: segmented `wal-{id:016x}.log` frames, CRC32C, rotation, torn-tail detection/truncation, non-final damage fail-closed, blob verification during replay. |
| `src/durable.rs` | `durable.blood` | Complete engine surface: `DurableStore`, `DurableOptions`, `Durability`, `StoreStats`, `SharedDurableStore` with real leader-based concurrent group commit (`GroupCommitStats`, multi-thread coalescing, per-ticket conflict/clean/failure isolation), `PinnedSnapshot` lazy pinned CoW view with shared pin registry, create/open/replay, full-base `transaction` and zero-disk `blind_transaction`, commit/commit_batch, sync, incremental `checkpoint_step`, `compact`, lazy exact `bytes`, stats, blob sweep, lock handling; 19 upstream durable tests ported plus 6 new tests. |
| `tests/commit_scaling.rs` | `commit_scaling_tests.blood` | Ported: active 1 MiB vs 32 MiB median gate passes; 1 GiB gate marked `@skip` mirroring upstream `#[ignore]`. |
| `tests/crash_recovery.rs` | `crash_recovery_tests.blood` | Ported: meta/blob crash points and 200-point WAL crash sweep active and passing; 100k gate marked `@skip` mirroring upstream `#[ignore]`. |
| `tests/ordered_reads.rs` | `ordered_reads_tests.blood` | Ported: paged model through checkpoints/reopen and memory model, both passing. |
| `src/blob.rs` etc. helpers | `io_util.blood` | Blood-only shared filesystem/binary helpers (descriptor-per-operation, bounded decode, checked arithmetic). |

## Blood adaptations

- **No `unsafe`, no external crates, no stubs.** Filesystem access uses
  `std.sys.Fs`; checksums, WAL framing, paging, and the paged B+ tree are pure
  Blood implementations matching the Rust on-disk format constants.
- **Linear descriptors and locks are explicit.** Blood has no `Drop`, so
  `DurableStore` owns the linear `std.sys.Fs.Lock` and exposes `close` /
  `close_quiet`; page, WAL, and blob I/O open and close descriptors per
  operation with `defer`. Tests close handles on every path.
- **Pure `Snapshot`/`Transaction` reads.** `ae-storage` and `ae-agent` call
  `Snapshot.get/scan`, `Transaction.get/scan/insert/remove/bytes` without the
  `std.sys.Fs` effect, so `DurableStore.snapshot()` materializes the visible
  committed key/value set (including uncheckpointed overlay values and blob
  bodies) into an immutable sorted item list plus per-key read errors. This
  preserves snapshot isolation without effect-polymorphic methods, at O(db)
  snapshot creation instead of upstream O(1) CoW view acquisition. The new
  effect-carrying `DurableStore.pinned_snapshot()` provides the O(1) lazy
  pinned CoW path: it shares a `std.sync.Shared<Mutex<PinRegistry>>` with the
  store, captures only materialized overlay layers, and reads base pages/blobs
  on demand while pinning tree pages and blobs against reuse/reclamation until
  `PinnedSnapshot.close`. Snapshot materialization now avoids cloning whole
  overlay layers and moves final entries out of the map instead of deep-cloning
  them again.
- **Concurrent group commit.** `SharedDurableStore` keeps its store and
  leader-based commit queue in `std.sync.Shared<std.sync.Mutex<_>>` handles plus
  a shared wake semaphore. Any caller that finds the queue idle becomes the
  leader, drains every queued writer into one `commit_batch` (one WAL flush and
  at most one strict sync), records per-ticket results, and wakes waiters;
  `SharedDurableStore.share` adds owners for threads. Conflict, clean, and
  batch-failure outcomes are isolated per ticket and observable through
  `GroupCommitStats`.
- **Transactions.** `DurableStore.transaction()` materializes the full
  committed base plus overlay so `Transaction.get/scan/remove` read committed
  checkpointed keys and `Transaction.bytes()` is exact. The additive
  `DurableStore.blind_transaction()` is the zero-disk blind-write overlay
  (used by the commit-scaling benchmark path, partition eviction, and registry
  writes): it sees only uncheckpointed overlay values and its `bytes()` remains
  the cached base hint until commit.
- **API shape.** Paths are `str`; `DurableOptions` fields are `u64` byte
  counts; `Transaction.write_set()` returns `Vec<(Vec<u8>, WriteOp)>` (sorted)
  instead of a borrowed `&BTreeMap`; `Transaction.take_write_set()` consumes
  for durable commits; `StoreStats` and `GroupCommitStats` counters are `u64`;
  `SharedDurableStore` is a linear shared handle requiring `close`; a
  `PinnedSnapshot` is linear and requires `close` to release its pin.
- **Locks.** `std.sys.Fs.try_lock_path` locks a persistent sibling sentinel
  (`.<leaf>.lock`) with `Locked` on contention, replacing Rust `File::try_lock`;
  released by `DurableStore.close`/`SharedDurableStore.close`.
- **Snapshot retry/reclaim.** Pure materialized snapshots do not pin CoW
  pages or blob files; freed pages stay reusable once past the alternate meta
  generation (`safe_tx = tx_id - 1`). Pinned snapshots register their tree
  `tx_id` in the shared pin registry; page reuse and dead-blob/superseded-blob
  reclamation cap `safe_tx` at the oldest pinned transaction id, and
  `PinnedSnapshot.close` releases the pin. Overlay-superseded blobs wait until
  no older pinned snapshot exists.

## Compatibility touch outside the crate

`crates/ae-storage/error.blood` gained three exhaustive-match arms in
`storage_error_from_kv` for the new upstream `KvError` variants:
`NotFound -> StorageError.NotFound`, `AlreadyExists -> StorageError.AlreadyExists`,
`Locked -> StorageError.Busy`. `crates/ae-storage/durable.blood` and
`service.blood` switched their write-only blind transactions to
`DurableStore.blind_transaction()`. No files outside
`crates/ae-storage-kv/` and `crates/ae-storage/` were changed.

## Verification

- `blood check crates/ae-storage-kv` — ok
- `blood check` (workspace) — ok
- `blood lint crates/ae-storage-kv` — `ok: 0 lint findings`
- `blood test crates/ae-storage-kv` — 38 active picked/executed/passed,
  0 failed, 2 skipped (the two upstream `#[ignore]` heavy gates)
- `blood test crates/ae-storage` — 93 passed, 0 failed

Combined verification `blood test crates/ae-storage-kv crates/ae-storage --timeout 180`:
131 active passed, 0 failed, 2 skipped. Test count: Blood has 40 local
`ae-storage-kv` tests (38 active + 2 skipped) versus Rust's 33 compiled tests
(31 active + 2 ignored): lib 7 vs 6 (extra existing `restore` test), checksum
1, durable 25 (19 upstream + 6 new concurrency/pinned/transaction/blob tests),
crash 3, ordered 2, scaling 2.

## Remaining gaps

- **Default materialized `Snapshot`.** The effect-free `Snapshot` API required
  by `ae-storage`/`ae-agent` still materializes the visible key/value set
  (including blob bodies) and pays O(db) creation cost; the new
  `PinnedSnapshot` provides an O(1) lazy pinned CoW view with explicit
  `close`, but callers that need pure reads still use the materialized form.
  The 1 GiB scaling gate is skipped like upstream.
- **Blind transaction byte hint.** `DurableStore.blind_transaction()` keeps
  `Transaction.bytes()` as its cached base hint until commit because it holds
  no base-tree lengths; `DurableStore.transaction()` and snapshot transactions
  are exact.
- **Persistent descriptors (Track D-04).** `Pager` (for `DurableStore` and
  `PinnedSnapshot`) and `WalWriter` now hold open `std.os.Fd` handles across
  operations and close them cleanly on `rotate`, `DurableStore.close`, and
  `PinnedSnapshot.close` (`PagedCursor.close` closes cursor descriptors),
  eliminating per-operation open/close overhead and the redundant double clone
  on `PageCache.get` hits. `commit_scaling` (1 MiB vs 32 MiB medium gate)
  dropped from `real 122.36s` (`sys 1.20s`, timed out at 30s default) to
  `real 17.67s` (`sys 0.56s`, **6.9x faster** wall-clock, passing inside the
  default 30s timeout).
- **Benchmarks.** `benches/sqlite_compare.rs` is Rust-only harness code
  (compiles a C SQLite oracle with `cc -lsqlite3`) not ported; Blood has no
  Cargo bench equivalent.
- **Base-page corruption granularity.** Value-blob failures are per key in
  materialized snapshots (`try_get` errors, `get` returns `None`, `scan`/`last`
  surface the error, overlay errors stay key-local) and `PinnedSnapshot.try_get`
  is per key; a malformed base page or key-spanning blob aborts materialization
  and is surfaced as a snapshot-level scan error because the failing key cannot
  be attributed without reading the key.
