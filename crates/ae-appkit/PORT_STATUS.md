# ae-appkit Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-appkit`
(namespace `ae.appkit`).

- Native macOS window via `appkit_bridge.c` and the safe `AppKitFfi` service:
  content-view `CGImage` upload of CPU RGBA frames, input v1/v2 event
  classification and delivery, resize polling, main-thread checks, shareable
  window handles with explicit `Window.release` (Blood has no destructors), and
  typed `AppKitError` values.
- 9 tests (all 9 Rust reference tests ported): error display and validation,
  raw-event classification, content-point CSS conversion/containment, event
  tallies, and the main-thread open check.

## T142 target gating

- `open off main thread is a typed error` now carries `@target(os: "macos")`
  because it exercises real `NSThread.isMainThread` via `AppKitFfi`; Linux runs
  skip it (8 runnable tests there) instead of attempting macOS-only AppKit
  behavior.

## Blood adaptations and remaining gaps

- AppKit FFI is macOS-only; off macOS `Window.open` returns typed
  `AppKitError.UnsupportedPlatform`. The bridge C source compiles as stubs on
  non-Apple targets.
- Handles are shared by explicit clone/`Window.share` and released exactly once
  with `Window.release` (no `Drop`); frames are CPU RGBA uploaded as `CGImage`.
- Out of scope (matches the Rust crate): `CAMetalLayer`/Metal texture path,
  `IOSurface` zero-copy, and `CVDisplayLink` pacing.
- No live Objective-C WindowServer test is committed in the package; the
  upstream shell WindowServer smoke tests remain `#[ignore]` and are omitted
  like their Rust counterparts.
- Input limits (event classification/counting) are the caller's to state
  honestly; this crate only classifies and counts.

## Verification

- `blood check crates/ae-appkit` — ok
- `blood test crates/ae-appkit` — 9 picked / 9 passed / 0 failed / 0 skipped on
  macOS (on Linux the `@target(os: "macos")` main-thread test is skipped and 8
  run)
