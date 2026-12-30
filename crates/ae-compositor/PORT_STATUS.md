# ae-compositor Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-compositor`
(namespace `ae.compositor`). It matches the Rust reference at commit
`80d9660b`.

## Implemented

- Existing surface retained: `AnimationClock`/`ScalarAnimation`,
  `TileGrid`/`ContentRect`/`ScrollVelocity`/`TileCoord`,
  `ScrollPinch` transform, `FrameSchedule`/`FrameTicket`, and the Metal
  offscreen `present_one_frame` path.
- New `pacer.blood` (port of `pacer.rs`): `PresentationVisibility`
  (visible/hidden/minimized/occluded), `MotionPreference`
  (full/reduced), `DamageKind` merge, `PacerStats`, and `FramePacer`
  (`new`, `set_target_hz`, visibility restore-frame scheduling,
  `mark_damage`, `set_active_animation`, `complete_frame`,
  `next_wake_ns` with zero idle wakeups and hidden animation-end wake,
  `poll_frame` returning `SkipIdle`/`SkipHidden`/`DeferInFlight`/
  `CompositeOnly`/`FullFrame` with in-flight bound `1..=2`).
- New `layer.blood` (port of `layer.rs`): `LayerId`, `LayerClip`
  viewport-clamped intersection, `LayerSurface` RGBA8 validation/byte
  budget, `LayerProps` defaults, `LayerFallbackReason`/`LayerEligibility`,
  `LayerAnimation`/`CompletedLayerAnimation`, `RetainedLayer`,
  `CompositeOutput`, and `LayerTree` supporting bounded memory eviction
  (`upsert_layer`/`update_props`/`retain_layers`/`clear`), compositor-driven
  translate/opacity animations with reduced-motion snap and completion
  notifications, fast-path eligibility with honest fallback reasons,
  front-to-back clip/scroll/offset/translate/scale hit testing, and
  deterministic CPU composition with scene-signature caching
  (`skipped_unchanged_upload`).

## Test comparison

- Rust reference at `80d9660b`: 15 tests (4 pacer, 4 layer, 7 prior).
- Blood: 15 test declarations — the 7 prior Blood tests (clock, tiles,
  scroll/pinch, schedule, Metal present) plus 4 pacer tests and 4 layer
  tests ported from the Rust delta.
- `blood test crates/ae-compositor` — passed; `blood lint
  crates/ae-compositor` — 0 findings.

## Deliberate Blood adaptations / remaining gaps

- **CPU-only layer composition:** retained-layer composition renders pixels
  on the CPU (`composite_cpu`); there is no GPU layer surface upload/texture
  path or partial-damage recomposition (unchanged cache hit returns the full
  cached frame). `present_one_frame` remains the single offscreen Metal
  triangle present path.
- **No automatic effect detection:** `LayerFallbackReason.BackdropFilter`,
  `NonAxisClip`, and `ComplexBlendMode` are honored when set by the caller
  in `LayerProps.fallback_reason`; properties carry axis-aligned transforms,
  clip, and opacity only, so there are no rounded/path clips, complex blend
  modes, or 3D/rotation fields to auto-detect.
- **Blending:** straight-alpha Porter-Duff source-over in sRGB8 only
  (CSS Compositing §5.1), matching the Rust reference.
- **Ownership adaptation:** surfaces own `Vec<u8>` instead of `Arc<[u8]>`
  (no reference-counted sharing), and animations/compositing clone small
  layer records instead of using `HashMap` for layer lookup.
