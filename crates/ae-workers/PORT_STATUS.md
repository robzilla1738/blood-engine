# ae-workers Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-workers`
(namespace `ae.workers`).

- Dedicated channels, shared broadcast mailboxes, service worker
  install/activate/claim/intercept flow, worklet frame-clock deadlines and
  skipped-frame accounting, and `WorkerError` display text match the Rust
  reference.
- 6 tests: all 4 Rust reference tests plus error formatting and shared-worker
  direct posting/default-isolation coverage.
- Scope limit preserved: in-process queues and frame clock only (no OS threads,
  JS realms, or display).
