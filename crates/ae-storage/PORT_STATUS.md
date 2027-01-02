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
| `src/idb_key.rs` | `idb_key.blood` | Ported `IdbKey`, `IdbKeyPath`, canonical order-preserving encode/decode, generator validation/advance, value-to-key conversion with cycle/hole/depth/shared-node bounds, multi-entry dedup, key-path evaluation, injection with `Expando`, key-path metadata encode/decode, and `split_encoded`. Ported all 4 upstream tests. |
| `src/idb_range.rs` | `idb_range.blood` | Added `only_key`, `lower_bound_key`, `upper_bound_key`, `bound_keys`, `single`, plus coverage test. |
| `src/opfs.rs` | `opfs.blood` | Ported `OpfsEntry`, `OpfsStat`, `size_sync`, `truncate_sync`, `flush_sync`, `list_dir`, `stat` on transaction and snapshot, and upstream test. |
| `src/web_storage.rs` | `web_storage.blood` | Ported cached usage metadata (`usage_key`) with exact set/remove/clear/copy-area accounting so quota checks and `web_storage_usage` stay equal to encoded area bytes. Ported upstream test. |
| `src/lib.rs` | `lib.blood`, `durable.blood` | Added `Partition.evict`, `StorageTx.base_revision`/`is_dirty`; rewrote `DurablePartition` over `ae.storage.kv.DurableStore` with 16-byte little-endian `(id, quota)` user metadata, `commit_with_durability`, `sync`, `compact`, `evict`, and Blob reclaim; added `close`/`close_quiet` for Blood's linear lock. Kept the existing durable reopen/torn-file test adapted to the new meta format and added the upstream blob-reclaim `evict` test. |
| `src/quota.rs` | `quota.blood` | Ported `StorageEstimate`, `StorageManager` (shared quota, logical LRU clock, persisted exemption, conflict-before-eviction, clear/estimate), and all 3 upstream tests. |
| `src/service.rs` | `service.blood` | Ported the full bucket layer **and** the IndexedDB bridge: `StorageBucketKey` (SHA-256 directory naming, validation), profile registry and per-bucket `DurablePartition` stores cached in `StorageService.durable` for the service lifetime, fail-closed missing registry data/directory and orphan/missing bucket data checks, shared-quota LRU eviction excluding persisted and in-use buckets, explicit clear (including its `\x01idb` database bucket), estimate including database usage, persisted propagation to database buckets, `idb`/`idb_step`/`idb_has_events`/`idb_submit`/`set_idb_limits`, internal `idb_snapshot`/`idb_commit` (strict durability + registry sync counter)/`idb_compact`, and `protect_databases`. All 7 upstream service tests are covered (6 bucket tests plus the strict database-transaction registry sync test), plus a cache-ownership test, direct `idb_submit`/`idb_has_events` queue tests, and a direct `service.idb` all-drain wrapper test. Registry writes use `DurableStore.blind_transaction()`. |
| `src/idb_server/**` | `idb_proto.blood`, `idb_wire.blood`, `idb_server_core.blood`, `idb_server.blood` | Ported the complete server/proto/wire layer: `Command`/`Event`/`Op`/`Output`/`ErrorKind`/`Mode`/`Durability`/`Direction`/`Want`/`Source`/`Seek`/`Record`/`Schema` types, `IdbLimits`, exact Rust wire layout for command/event batches and `DatabaseMeta`, metadata catalog with numeric store/index IDs (rename without rewriting records), per-transaction copy-on-write overlay view, key-generator and auto-increment logic, unique/index maintenance and index population/drop, multi-entry indexes, cursor seek/continue/advance across all four directions, connection queues, `versionchange` blocking and `blocked` reporting, transaction scheduling by scope/creation order, bounded request/handle/backlog accounting per process/page account, result backlogs and stalled-page resume, disconnect cleanup, database deletion and blob reclaim, and `StorageService` bridge integration. |
| `src/durable.rs` | removed upstream | Consolidated into `DurablePartition` over `ae.storage.kv` as above. |
| `src/idb.rs`, `src/idb_cursor.rs`, `src/idb_tx.rs` | `idb.blood`, `idb_cursor.blood`, `idb_tx.blood`, `idb_tx_tests.blood` | Existing Blood IndexedDB catalog/transaction/cursor implementation is preserved unchanged for API and test compatibility (upstream replaced it with the server/proto layer below). New `IdbKey`/`IdbKeyPath` are additive; the new server layer is additive alongside the legacy partition API. |

## Blood adaptations

- **No stubs, `todo`, or unsafe.** All new behavior uses local Blood
  implementations and the merged `ae-storage-kv` engine.
- **Linear stores.** `DurableStore`/`DurablePartition`/`StorageService` retain
  linear locks; `close`/`close_quiet` are explicit and tests use `defer`.
  `StorageService` caches the open linear `DurablePartition` per durable bucket
  in `StorageService.durable` and closes them all on `close`/`close_quiet`, so
  repeated bucket operations reuse the open handle and lock until service
  close. The IndexedDB server keeps its live connection/transaction state in
  `StorageService.idb`; during an `idb_step`/`idb_submit` the server is
  replaced by an empty placeholder while the bridge runs, and the pre-step
  `in_use` key set pins buckets for quota eviction (matching upstream's
  `idb_in_use` snapshot).
- **Explicit recursion bounds.** `clone.blood` enforces `CLONE_MAX_DEPTH = 256`
  instead of querying the native stack; `idb_key.blood` enforces the upstream
  `MAX_KEY_DEPTH = 64` constant (as `u64`) and `MAX_KEY_NODES`.
- **API-shape differences.** Blood has no generic type aliases with rules, so
  the upstream `Name = Vec<u16>` alias is written as `Vec<u16>` directly. The
  server types keep the upstream names (`Command`, `Event`, `Op`, `Output`,
  `ErrorKind`, `Mode`, `Durability`, `Direction`, `Want`, `Source`, `Seek`,
  `Record`, `Schema`, `IndexSchema`, `StoreSchema`, `IdbLimits`, `IdbServer`)
  and the wire functions keep the upstream names (`encode_commands`,
  `decode_commands`, `encode_events`, `encode_events_within`, `decode_events`).
  `IdbLimits.result_backlog` is `u64` (upstream `usize`). `IdbKeyPath.decode`
  returns the remaining tail as an owned `Vec<u8>`; `split_encoded` returns
  `(key_bytes, consumed)`. `StorageManager.partition`/`partition_mut` return
  the copyable `Partition` handle; `StorageService` exposes `close`/
  `close_quiet`.
- **Ownership adaptation inside the server.** Blood has no stored mutable
  references, so the server's per-database maps are removed from the owning
  `BTreeMap`, edited, and reinserted; transactions are similarly removed,
  driven, and restored before abort/commit. Windowed reads materialize the
  merged committed+overlay slice (correct ordering and same visibility
  semantics, different performance class from Rust's streaming iterator).
- **Wire layout.** `idb_wire.blood` follows Rust `wire.rs` field order and
  little-endian integer/length encoding (including `DatabaseMeta`), so batches
  encoded here are byte-identical to the Rust encoder; the ported wire test
  checks round-trip, prefix truncation, `u32::MAX` length rejection, and
  `encode_events_within` shrink-to-`UnknownError` behavior.

## Verification

- `blood check` — ok (workspace)
- `blood check crates/ae-storage` — ok
- `blood test crates/ae-storage` — **93 passed, 0 failed, 0 skipped** (fresh run with `BLOOD_NO_VERDICT_CACHE=1`)
- `blood lint crates/ae-storage` — exit 0, 0 warnings / 0 errors (advisory lints only)

Test counts: Rust at `80d9660b` has 78 tests (58 unit + 20 integration in
`tests/idb_server.rs`). Blood now has 93 active tests: all 68 tests from the
prior `ae-storage` port are preserved, plus the ported `wire.rs` unit test,
all 20 `tests/idb_server.rs` integration-test equivalents in
`idb_server_tests.blood`, the upstream service test
`a_strict_database_transaction_syncs_the_registry`, a new
`idb_submit`/`idb_has_events` queue/drain test, a direct `service.idb`
all-drain wrapper test, and a durable-handle cache ownership test. Upstream
integration count: 20/20 ported.

## Track C-05 additions (events, quota hardening, pinned snapshot wrapper)

- Added `storage_events.blood` (`StorageEvent`, `StorageEventBus`,
  `StorageTx.web_storage_{set,remove,clear}_with_event`) implementing WHATWG
  HTML §12.2.1 cross-client FIFO `storage` event queues (source client excluded,
  zero ghost events on `.Unchanged`, missing remove, empty clear, or failed
  quota/commit checks).
- Wired `StorageService.storage_{subscribe,unsubscribe,unsubscribe_client,has_events,take_events,set,remove,clear}`
  (commit-then-emit) and hardened `service_commit_quota_check` with saturating
  subtractions.
- Added `DurablePartition.pinned_snapshot()` forwarding to `ae-storage-kv`'s
  O(overlay) lazy `PinnedSnapshot`.
- Added `storage_events_tests.blood` (3 tests: sibling FIFO broadcast, quota
  rollback with zero ghost events, durable persistence + `pinned_snapshot`);
  `blood test crates/ae-storage-kv crates/ae-storage --timeout 180` ->
  `134 passed, 0 failed, 2 skipped`.

## Remaining gaps (honest)

- **Legacy raw-byte IndexedDB API retained.** `idb.blood`/`idb_tx.blood`/
  `idb_cursor.blood` still expose the pre-`80d9660b` raw-byte catalog API and
  its tests; `ae-storage/durable.blood` tests and some embedders still use it.
  The new `IdbServer`/proto/wire layer coexists with it; removing the old API
  is an API break across `ae-storage`/`ae-embed`, not a literal port gap.
- **Server transaction-view read class.** Windowed server reads materialize
  merged committed+overlay slices instead of streaming; observable ordering and
  visibility match upstream.
- **`IdbLimits` result-backlog type.** `result_backlog` is `u64` rather than
  Rust's `usize`; Blood has no `usize` scalar type, and behavior/default are
  identical on 64-bit targets.
- **Cache `Vary`/`ignoreSearch`.** Still not implemented upstream at
  `80d9660b`, so nothing was added.
