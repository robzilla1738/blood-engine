# ae-audio Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-audio`
(namespace `ae.audio`).

- CPU gain-and-sum `AudioGraph` with rate/channel/frame validation, sample and
  gain finiteness checks, `MAX_SAMPLES` bound, and `AudioError` display strings
  matches the Rust reference.
- 6 Rust-reference tests: both reference tests plus parameter bounds, render
  overflow, error formatting, and multi-channel interleaved determinism.
- Blood extension beyond the Rust reference: `AudioParam` automation timeline
  (`set_value_at_time`, `linear_ramp_to_value_at_time`,
  `exponential_ramp_to_value_at_time`, `set_target_at_time`,
  `cancel_scheduled_values`, `value_at`) and `AudioGraph.mix_buffer_automated`
  evaluating the curve per frame in the gain/sum graph; 8 added tests
  (14 tests total).
- Scope limit preserved: no device output; automation is scalar per source
  (no AudioNode graph, clock, or `cancelAndHoldAtTime`).
