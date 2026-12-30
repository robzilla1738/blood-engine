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
| `src/durable.rs` | `durable.blood` | Complete engine surface: `DurableStore`, `DurableOptions`, `Durability`, `StoreStats`, `SharedDurableStore`, create/open/replay, commit/commit_batch, group-style staged batch, sync, incremental `checkpoint_step`, `compact`, lazy exact `bytes`, stats, blob sweep, lock handling; 19 upstream tests ported. |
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
  snapshot creation instead of upstream O(1) CoW view acquisition.
- **`DurableStore.transaction()` is a disk-free write overlay.** It starts
  from the current uncheckpointed overlay values only (blind put/remove/commit
  needs no tree read, matching upstream's blind-insert commit scaling). Use
  `store.snapshot().transaction()` when full base-tree reads are needed; its
  transaction is `paged_complete` and reads/merges the full materialized base.
- **API shape.** Paths are `str`; `DurableOptions` fields are `u64` byte
  counts; `Transaction.write_set()` returns `Vec<(Vec<u8>, WriteOp)>` (sorted)
  instead of a borrowed `&BTreeMap`; `Transaction.take_write_set()` consumes
  for durable commits; `StoreStats` counters are `u64`; `SharedDurableStore`
  owns one linear store handle and serializes commits through it.
- **Locks.** `std.sys.Fs.try_lock_path` locks a persistent sibling sentinel
  (`.<leaf>.lock`) with `Locked` on contention, replacing Rust `File::try_lock`;
  released by `DurableStore.close`/`SharedDurableStore.close`.
- **Snapshot retry/reclaim.** Materialized snapshots do not pin CoW pages or
  blob files; freed pages are reusable once past the alternate meta generation
  (`safe_tx = tx_id - 1`), and dead blobs are reclaimed with the same safe
  transaction rule while overlay-superseded blobs reclaim immediately.

## Compatibility touch outside the crate

`crates/ae-storage/error.blood` gained three exhaustive-match arms in
`storage_error_from_kv` for the new upstream `KvError` variants:
`NotFound -> StorageError.NotFound`, `AlreadyExists -> StorageError.AlreadyExists`,
`Locked -> StorageError.Busy`. This is the only file changed outside
`crates/ae-storage-kv/`.

## Verification

- `blood check crates/ae-storage-kv` — ok
- `blood check` (workspace) — ok
- `blood lint crates/ae-storage-kv` — `ok: 0 lint findings`
- `blood test crates/ae-storage-kv` — 32 active picked/executed/passed,
  0 failed, 2 skipped (the two upstream `#[ignore]` heavy gates)
- `blood test crates/ae-storage` — 48 passed, 0 failed (covers the new
  `KvError` match arms and memory-store compatibility)

Test count: Blood has 34 local tests (32 active + 2 skipped) versus Rust's 33
compiled tests (31 active + 2 ignored): lib 7 vs 6 (extra existing `restore`
test), checksum 1, durable 19, crash 3, ordered 2, scaling 2.

## Remaining gaps

- **Concurrent shared group commit.** Rust `SharedDurableStore` is `Clone`
  with `Arc<Mutex<_>>` + `Condvar` coalescing concurrent threads. Blood's
  linear lock/descriptors are not `Portable`/`Shareable`, so the port exposes
  a serialized single-owner handle (`snapshot`, `commit`, `close`); the group
  commit test is ported sequentially and `commit_batch` remains available.
- **Materialized durable snapshots.** `DurableStore.snapshot()` copies the
  visible key/value set (including blob bytes) instead of an O(1) pinned CoW
  view; large databases pay snapshot memory/time. The 1 GiB scaling gate is
  skipped like upstream.
- **`DurableStore.transaction()` base reads.** Without `std.sys.Fs` in the
  pure `Transaction` API, a store transaction reads its uncheckpointed
  overlay and write set only; checkpointed base-tree reads require
  `store.snapshot().transaction()` or `Snapshot.get`/`scan`.
- **Paged `Transaction.bytes()` approximation.** Full snapshot transactions
  compute exact pending bytes; a lightweight `DurableStore.transaction()`
  reports its cached/base byte hint until committed (store-level
  `DurableStore.bytes()` remains exact and lazy).
- **Operation-level I/O model.** `Pager`/`WalWriter` re-open files per
  operation instead of holding one long-lived descriptor; the bounded Clock
  cache still lives in the store's `Pager`.
- **Benchmarks.** `benches/sqlite_compare.rs` is Rust-only harness code not
  ported (Blood has no Cargo bench equivalent).
- **Blob failure granularity in snapshots.** Snapshot materialization records
  value-blob read failures per key (`try_get` returns the error, `get` returns
  `None`); a malformed page/key aborts materialization and is surfaced on
  reads as a snapshot-level error rather than lazily at the specific key.
