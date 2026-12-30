# ae-workers Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-workers`
(namespace `ae.workers`).

- Dedicated channels, shared broadcast mailboxes, service worker
  install/activate/claim/intercept flow, worklet frame-clock deadlines and
  skipped-frame accounting, and `WorkerError` display text match the Rust
  reference.
- 6 Rust-reference tests: all 4 reference tests plus error formatting and
  shared-worker direct posting/default-isolation coverage.
- Blood extension beyond the Rust reference: `SharedWorker.disconnect`,
  `client_count`, and `has_client`; `ServiceWorker.remove_client`,
  `remove_route`, `client_count`, `route_count`, and exposed `in_scope`;
  2 added tests (8 tests total).
- Scope limit preserved: in-process queues and frame clock only (no OS threads,
  JS realms, or display).
