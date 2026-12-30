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
- `blood test crates/ae-appkit` — 15 picked / 15 passed / 0 failed / 0 skipped
  on macOS after T179 (on Linux the `@target(os: "macos")` main-thread test is
  skipped and 14 run); the earlier 9-test baseline is preserved

## T179 upstream deltas (80d9660b)

Ported from the Rust `ae-appkit` changes at `80d9660b`:

- **Pure input and appearance models** in `lib.blood`:
  `SurfaceView` (`new`/`raw`), `Visibility` (`should_paint`) and
  `classify_window_visibility` with `NS_WINDOW_OCCLUSION_STATE_VISIBLE`,
  `compute_wait_duration` and `PumpWake`, `Appearance.from_name`,
  `Modifiers` flag decoding (`shift`/`control`/`option`/`command`),
  `MouseButton`, `KeyCode`, `classify_key_code`, `RichEvent`,
  `EventDisposition`, `RichRawEvent`, `classify_rich_raw_event`, and the
  pure macOS `DeadKeyComposer` (Option+e/u/n/i/grave dead-key preedit,
  commit, cancel) with the full composition table.
- **Timestamped raw events**: `RawEvent.timestamp` and `WindowEvent`'s
  `at: Option<f64>` follow upstream; `classify_raw_event` yields `.None`
  for non-positive stamps and the platform pump extracts
  `NSEvent.timestamp`.
- **Patch validation and Retina helpers**: `validate_patch_rect` (bounds
  and pixel length checks), `main_display_scale` (`NSScreen
  mainScreen/backingScaleFactor`), and `Window.appearance`
  (`effectiveAppearance/name` through the shield string decoder).
- **Native window operations** in `platform.blood` / `lib.blood`:
  `Window.visibility` (`isVisible/isMiniaturized/occlusionState`),
  `Window.set_title`, `Window.open_about_panel`,
  `Window.miniaturize`/`deminiaturize`, `Window.hide_app`,
  `Window.request_close`, and first-open `NSMenu` installation (application
  menu with About/Hide/Hide Others/Show All/Quit, Window menu with
  Minimize/Zoom/Close Window) using the existing `AppKitFfi` bridge.
- **Tests**: the six new upstream tests for `validate_patch_rect`, per-view
  surface key scoping, appearance/modifiers, key-code/rich-event mapping,
  visibility/wait scheduling, and dead-key composition are ported. Total
  is now **15 tests**, matching the Rust crate's 15 test attributes.

### Remaining gaps after T179

- Surface lifecycle (`SurfaceDescriptor`/`SurfaceGeneration`
  install/resize/suspend/reattach/detach and surface frame/patch presents)
  is not ported because Blood `ae-embed` does not expose the surface
  descriptor/generation API yet; only `SurfaceView` identity exists.
- `present_bgra_opaque` / `present_bgra_opaque_patch` and the dirty-rect
  sublayer upload path remain unported; `validate_patch_rect` is available
  for when the bridge path lands. Frames still present as CPU RGBA via one
  full-window `CFImage`.
- The rich-event pump (`run_rich_with_idle`/`run_rich_with_schedule` and
  `RichEvent` delivery) is not wired into `platform.blood`; the crate
  classifies and tests rich events and dead-key composition, while the
  live pump still drives `WindowEvent` v2. Appearance/visibility change
  events and `EventDisposition` start-drag/zoom actions therefore remain
  gaps.
- No live WindowServer test is committed; the upstream ignored smoke tests
  remain out of band. `validate_patch_rect` accepts RGBA8 sizes while the
  upstream doc mentions BGRA8 for the future patch path; byte-length
  validation is identical.
