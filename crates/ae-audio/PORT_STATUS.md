# ae-audio Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-audio`
(namespace `ae.audio`).

- CPU gain-and-sum `AudioGraph` with rate/channel/frame validation, sample and
  gain finiteness checks, `MAX_SAMPLES` bound, and `AudioError` display strings
  matches the Rust reference.
- 6 tests: both Rust reference tests plus parameter bounds, render overflow,
  error formatting, and multi-channel interleaved determinism/idempotence.
- Scope limit preserved: no automation curves and no device output.
