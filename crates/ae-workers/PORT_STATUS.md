# ae-workers Blood port — status against Rust `80d9660b`

Blood 0.0.26 edition of `crates/ae-workers` (namespace `ae.workers`),
rebased from the Dec 14 `47e5ce48` surface to `80d9660b` (the worker
lifecycle, messaging, and structured-clone transfer changes in `c9ea729c5`).

## Module map

| Rust source at `80d9660b` | Blood source | Status |
|---|---|---|
| `src/message.rs` | `message.blood` | Ported: `encode_clone`/`decode_clone` over `ae.storage.structured_clone`, `serialize`, and `deserialize`; both `CloneError` variants map to `WorkerError.DataClone`. |
| `src/error.rs` | `error.blood` | Ported new variants `Redundant`, `WrongState`, `DataClone` and their display text. |
| `src/dedicated.rs` | `dedicated.blood` | Ported `is_terminated`, `terminate` (closes and discards both queues), `post_clone_to_worker`, `post_clone_to_page`, `recv_clone_worker`, `recv_clone_page`, and the upstream clone/transfer/terminate test. |
| `src/shared.rs` | `shared.blood` | Ported `terminated` state, `is_terminated`, `terminate`, `disconnect` inbox cleanup (drops queued messages from the disconnected client), closed checks on `connect`/`post_from_client`/`post_to_client`/`broadcast`, clone post/receive methods `post_clone_from_client`/`post_clone_to_client`/`recv_clone_worker`/`recv_clone_client`, and the upstream clone/disconnect/terminate test. Existing Blood extensions (`client_count`, `has_client`, `disconnect`) preserved; the pre-existing disconnect test now expects inbox cleanup matching upstream. |
| `src/service.rs` | `service.blood` | Ported `ServiceState::Activating`/`Redundant`, `start_activating`, `finish_activate`, `skip_waiting`, `unregister`, redundant-aware `activate`/`claim`/`intercept`, `post_message_to_worker`, `recv_worker_message`, `post_message_to_client`, `recv_client_message`, and the upstream lifecycle/messaging/unregister test. Existing Blood extensions (`remove_client`, `remove_route`, `client_count`, `route_count`, `in_scope`) preserved. |
| `src/worklet.rs` | `worklet.blood` | Ported `closed` state, `is_closed`, `close`, `terminate`, closed-aware `post`/`poll`, `post_clone`, `WorkletFrame.decode_clone_message`, and the upstream clone/terminate test. |
| `src/lib.rs` | `lib.blood` | Module documentation updated for HTML §9.5 structured clone transfer. |
| `Cargo.toml` | `package.blood` | Added the internal `ae-storage` dependency edge (`ae.storage`), no external crates. |

## Blood adaptations

- **No stubs, `todo`, or unsafe.** All new behavior uses local Blood
  implementations and the existing `ae.storage` structured clone.
- **Linear ownership.** `Graph`/`NodeId` values pass to clone helpers as
  `mut source: ae.storage.Graph`; no `Rc`/`RefCell`.
- **Map/queue operations.** `SharedWorker.disconnect` rebuilds the inbox
  through a cloned `VecDeque` (no indexable queue), preserving order while
  dropping the disconnected client's queued messages.

## Verification

- Rust reference test count at `80d9660b`: **8 `#[test]`** attributes
  (up 4 from `47e5ce48`: one each in `dedicated.rs`, `shared.rs`, `service.rs`,
  `worklet.rs`).
- Blood: **12 test blocks, 12 passed, 0 failed, 0 skipped, 0 refused**.
  - All 4 new upstream tests ported (dedicated clone/terminate, shared
    clone/disconnect/terminate, service lifecycle/messaging/unregister, worklet
    clone/terminate).
  - 4 pre-existing Blood extension tests preserved (error display, shared
    direct posting/default isolation, shared disconnect, service route/client
    removal) plus the 4 original Rust-reference tests.
- `blood check crates/ae-workers` — ok
- `blood test crates/ae-workers` — 12 passed
- `blood check` (workspace) — ok

## Remaining gaps

- **None functional in this crate for `80d9660b`.** No other Rust crate
  consumes `ae-workers` at `80d9660b` (`git grep ae_workers` finds only this
  crate), so there is no cross-crate API migration outstanding.
- Scope limit preserved exactly as upstream documents: in-process queues and
  frame clock only (no OS threads, JS realms, or display).
