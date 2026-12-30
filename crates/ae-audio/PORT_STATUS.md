# ae-audio Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-audio`
(namespace `ae.audio`). It matches the Rust reference at commit `80d9660b`.

## Implemented

- CPU gain-and-sum `AudioGraph` with rate/channel/frame validation, sample and
  gain finiteness checks, `MAX_SAMPLES` bound, and `AudioError` display strings
  (preserved from the existing port).
- `AudioParam` automation timeline: `set_value_at_time`,
  `linear_ramp_to_value_at_time`, `exponential_ramp_to_value_at_time`,
  `set_target_at_time`, `set_value_curve_at_time` (interpolated value curve
  with hold-last-value and overlap rejection), `cancel_scheduled_values`,
  `value_at`, `with_range` clamping, `set_value`, `min_value`/`max_value`,
  `AutomationRate` a-rate/k-rate selection and `render_block` (k-rate samples
  once per render quantum).
- `OfflineAudioContext` offline graph renderer (new `offline.blood`) with
  `AudioBuffer`, `AudioRender`, `NodeId`, `Waveform`, 128-frame quantum
  rendering, cycle detection, topological ordering, channel up/down-mix
  (mono↔stereo per Web Audio §1.4), and node kinds: `AudioBufferSourceNode`
  (resampling, offset, loop, stop), `OscillatorNode` (sine/square/sawtooth/
  triangle), `GainNode`, `DelayNode` (fractional interpolation), 
  `StereoPannerNode` (equal-power), and `ConstantSourceNode`.
- `AudioError` extension variants/display strings (`Time`, `Param`, `Overlap`,
  `Cycle`, `Node`, `Connection`, `State`) and `AudioParamError` extension
  variants (`Overlap`, `Param`, `Range`).

## Test comparison

- Rust reference at `80d9660b`: 20 tests (2 mixing, 6 `AudioParam`, 12
  `OfflineAudioContext`).
- Blood: 30 test declarations — 12 offline graph tests, 4 additional param
  tests (curve, clamping/cancel, k-rate, invalid schedules), and the 14
  existing Blood tests preserved.
- `blood test crates/ae-audio` — passed; `blood lint crates/ae-audio` — 0
  findings.

## Deliberate Blood adaptations / remaining gaps

- **Param API shape:** Blood has no mutable reference returns, so
  `OfflineAudioContext` exposes `param`/`set_param` snapshots plus
  `param_set_value`, `param_set_value_at_time`,
  `param_linear_ramp_to_value_at_time`,
  `param_exponential_ramp_to_value_at_time`, `param_set_target_at_time`,
  `param_set_value_curve_at_time`, `param_cancel_scheduled_values`, and
  `set_param_rate` instead of Rust's `param_mut(&mut self) -> &mut AudioParam`.
- **Same-time event replacement:** preserving the existing Blood tests,
  `set_value_at_time` at an existing non-curve event time replaces the event
  instead of returning Rust's `AudioError::Overlap`; scheduling inside an
  existing value curve is rejected with `Overlap`.
- **Scope limits preserved:** no audio device output, no `AudioWorklet`,
  `BiquadFilterNode`, `ConvolverNode`, `ChannelSplitterNode`,
  `ChannelMergerNode`, or `DynamicsCompressorNode`; only the Rust reference's
  node set is implemented. `AudioParam` automation is scalar per node param
  (no audio-rate param connection graph).
