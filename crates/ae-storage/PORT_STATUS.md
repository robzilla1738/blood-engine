# ae-storage Blood port — status against Rust `80d9660b`

Blood 0.0.26 edition of the Rust crate `crates/ae-storage` (namespace
`ae.storage`) rebased from the Dec 14 `47e5ce48` surface to the feasible
`80d9660b` storage changes. No files outside `crates/ae-storage/**` were
changed for this task; the new `ae-storage-kv` durable engine merged in
`sg/T158` is consumed as-is.

## Module map and what was ported

| Rust source at `80d9660b` | Blood source | Status |
|---|---|---|
| `src/cache.rs` | `cache.blood` | Ported `CacheKey`, `cache_put_with_quota`, `cache_usage`, `cache_keys`, `cache_clear`, snapshot usage/keys, and the upstream exact-quota test. Cache `Vary` and `ignoreSearch` remain unimplemented upstream too (match is still exact). |
| `src/clone.rs` | `clone.blood` | Ported `ValueNode::Utf16` (lone surrogates), `Expando`, `Blob`/`File`, `Graph::base`, serialization tags `BLOB`/`UTF16`/`EXPANDO`, view checks through `Expando`, and explicit depth guards on both write and read (Blood has no stack-exhaustion query; bound is `CLONE_MAX_DEPTH = 256`). Ported both upstream tests. |
| `src/error.rs` | `error.blood` | Added `InvalidAdvance` and `UnknownOrigin` variants and show text; `KvError::NotFound`/`AlreadyExists`/`Locked` mappings already present from `sg/T158`. |
| `src/idb_key.rs` | `idb_key.blood` (new) | Ported `IdbKey`, `IdbKeyPath`, canonical order-preserving encode/decode, generator validation/advance, value-to-key conversion with cycle/hole/depth/shared-node bounds, multi-entry dedup, key-path evaluation, injection with `Expando`, key-path metadata encode/decode, and `split_encoded`. Ported all 4 upstream tests. |
| `src/idb_range.rs` | `idb_range.blood` | Added `only_key`, `lower_bound_key`, `upper_bound_key`, `bound_keys`, `single`, plus coverage test. |
| `src/opfs.rs` | `opfs.blood` | Ported `OpfsEntry`, `OpfsStat`, `size_sync`, `truncate_sync`, `flush_sync`, `list_dir`, `stat` on transaction and snapshot, and upstream test. |
| `src/web_storage.rs` | `web_storage.blood` | Ported cached usage metadata (`usage_key`) with exact set/remove/clear/copy-area accounting so quota checks and `web_storage_usage` stay equal to encoded area bytes. Ported upstream test. |
| `src/lib.rs` | `lib.blood`, `durable.blood` | Added `Partition.evict`, `StorageTx.base_revision`/`is_dirty`; rewrote `DurablePartition` over `ae.storage.kv.DurableStore` with 16-byte little-endian `(id, quota)` user metadata, `commit_with_durability`, `sync`, `compact`, `evict`, and Blob reclaim; added `close`/`close_quiet` for Blood's linear lock. Kept the existing durable reopen/torn-file test adapted to the new meta format and added the upstream blob-reclaim `evict` test. |
| `src/quota.rs` | `quota.blood` (new) | Ported `StorageEstimate`, `StorageManager` (shared quota, logical LRU clock, persisted exemption, conflict-before-eviction, clear/estimate), and all 3 upstream tests. |
| `src/service.rs` | `service.blood` (new) | Ported the pure/durable bucket layer: `StorageBucketKey` (SHA-256 directory naming, validation), profile registry and per-bucket `DurablePartition` stores, fail-closed missing registry data/directory and orphan/missing bucket data checks, shared-quota LRU eviction excluding persisted buckets, explicit clear, sync, and 6 of the 7 upstream service tests (all non-IndexedDB tests). Bucket stores are opened on demand and closed before return (Blood linear locks); metadata caching still persists `cached_usage` in the registry. |
| `src/durable.rs` | removed upstream | Consolidated into `DurablePartition` over `ae.storage.kv` as above. |
| `src/idb.rs`, `src/idb_cursor.rs`, `src/idb_tx.rs` | `idb.blood`, `idb_cursor.blood`, `idb_tx.blood`, `idb_tx_tests.blood` | Existing Blood IndexedDB catalog/transaction/cursor implementation is preserved unchanged for API and test compatibility (upstream replaced it with the server/proto layer below). New `IdbKey`/`IdbKeyPath` are additive and available for future wiring. |
| `src/idb_server/**` | not ported | See gaps. |
| `src/service.rs` IndexedDB methods | not ported | See gaps. |

## Blood adaptations

- **No stubs, `todo`, or unsafe.** All new behavior uses local Blood
  implementations and the merged `ae-storage-kv` engine.
- **Linear stores.** `DurableStore`/`DurablePartition`/`StorageService` retain
  linear locks; `close`/`close_quiet` are explicit and tests use `defer`.
  `StorageService` does not cache bucket store handles between calls, so each
  bucket operation acquires and releases its own store lock and commits are
  still atomic through the shared WAL.
- **Explicit recursion bounds.** `clone.blood` enforces `CLONE_MAX_DEPTH = 256`
  instead of querying the native stack; `idb_key.blood` enforces the upstream
  `MAX_KEY_DEPTH = 64` constant (as `u64`) and `MAX_KEY_NODES`.
- **Small API-shape differences.** `IdbKeyPath.decode` returns the remaining
  tail as an owned `Vec<u8>` (no borrowed slice return); `split_encoded`
  returns `(key_bytes, consumed)`; `StorageManager.partition`/`partition_mut`
  return the copyable `Partition` handle; `StorageService` exposes
  `close`/`close_quiet`.

## Verification

- `blood check` — ok
- `blood check crates/ae-storage` — ok
- `blood test crates/ae-storage` — 68 passed, 0 failed, 0 skipped
- `blood lint crates/ae-storage` — 0 warnings / 0 errors (advisory lints only)

Test counts: Rust at `80d9660b` has 78 tests (58 unit + 20 integration in
`tests/idb_server.rs`); Blood now has 68 active tests (all 48 prior tests
preserved plus 20 added). Ported upstream tests in changed modules: cache +1,
clone +2, idb_key +4, opfs +1, web_storage +1, lib/durable +2, quota +3,
service 6/7. Extra Blood test: idb_range key-constructor/single coverage.

## Remaining gaps (honest)

- **`IndexedDB` server layer (`src/idb_server/**`) not ported.** This is the
  large upstream replacement (~3.5k lines: `proto`, `wire`, `server`,
  `records`, `read`, `transaction`, `view`, `bounds`, `catalog`, `limits`) and
  the 20 integration tests in `tests/idb_server.rs`. Consequently these
  upstream behaviors are still absent in Blood: numeric store/index catalog
  IDs (rename-without-rewrite), connection queues/versionchange blocking,
  request batching/result backlogs and per-account `IdbLimits` bounds,
  key-generator/auto-increment server logic, store/index key paths wired into
  writes, multi-entry index maintenance, and the `StorageService` IndexedDB
  bridge (`idb`, `idb_step`, `idb_submit`, `idb_has_events`, `set_idb_limits`,
  `idb_snapshot`, `idb_commit`, `idb_compact`, `idb_bucket`, and strict
  registry sync test).
- **In-use bucket pinning.** Upstream `StorageService` skips eviction for
  buckets with a live IndexedDB connection/transaction (`bucket_in_use`).
  Because the IndexedDB server is not ported, `service.blood` currently has
  no live-connection state to pin; LRU eviction still excludes the target,
  persisted buckets, and the upstream tests that do not use IndexedDB pass.
- **Old Blood IndexedDB API retained.** `IdbKey`/`IdbKeyPath` conversion and
  injection are available, but `idb.blood`/`idb_tx.blood`/`idb_cursor.blood`
  still use the pre-`80d9660b` raw-byte catalog API; wiring the new key type
  into those legacy APIs or replacing them with `IdbServer` is follow-up work
  (and the server bridge depends on the IPC/schema-v6 and embed-v2 work
  tracked by `T162` and adjacent tasks).
- **`DurablePartition`/`StorageService` bucket store caching.** Upstream keeps
  open bucket handles in memory; Blood's linear descriptor model reopens per
  operation. Observable durability, quota, and isolation semantics are tested;
  performance differs for many operations on one bucket.
- **Service test coverage.** The upstream `a_strict_database_transaction_syncs_the_registry`
  test (and its `registry_syncs` counter) requires the IndexedDB server and is
  therefore not ported; explicit `sync_all` is covered.
- **Cache `Vary`/`ignoreSearch`.** Still not implemented upstream at
  `80d9660b`, so nothing was added.
