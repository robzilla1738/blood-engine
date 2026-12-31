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

## T196 upstream deltas (80d9660b)

Ported the remaining AppKit window surface and rich pump surfaces from Rust
`80d9660b` into Blood:

- **Dependency**: `ae-appkit/package.blood` now depends on `ae-embed` and uses
  `ae.embed.host` `ColourSpace`, `ViewportPoints`, `PixelExtent`,
  `SurfaceDescriptor`, and `SurfaceGeneration` directly, matching upstream's
  `ae_embed::host` types.
- **Surface lifecycle** in `lib.blood` / `platform.blood`:
  `Window.surface_descriptor`, `install_surface`, `resize_surface`,
  `suspend_surface`, `reattach_surface`, `detach_view`, `detach_surface`,
  `present_surface_frame`, `present_surface_patch`, `surface_counters`,
  `surface_descriptor_for`, and `set_content_size`. Layers are keyed by
  `(SurfaceView, SurfaceGeneration)` (so two views can both bind generation 1),
  descriptor validation maps `SurfaceReject` into typed
  `AppKitError.Surface(str)`, stale-generation frames are counted and presented
  against the content layer, and descriptor geometry is validated against live
  bounds/scale.
- **Native presentation** in `platform.blood` / `appkit_bridge.c`:
  `Window.present_bgra_opaque` and `Window.present_bgra_opaque_patch` use the
  opaque BGRA bitmap info (`0x2006`) and the window/display color space, with a
  retained `CALayer` sublayer translated/scaled for dirty-rect patches and
  `CATransaction` disabled actions for atomic commits. Added the
  `ae_appkit_send_void1_rect` C bridge/FFI shape for `setFrame:` and
  `setContentSize:` on both Apple and non-Apple builds.
- **Rich event pump** in `platform.blood` / `lib.blood`:
  `extract_rich_raw_event` (modifier flags, click count, timestamp, key
  characters/unmodified, scroll deltas, mouse-moved/dragged), MOD-16 burst
  draining, dead-key composition before handler delivery, appearance and
  visibility change events, window resize polling, `EventDisposition`
  dispatch (`Handled`, `ForwardToAppKit`, `StartWindowDrag`, `PerformZoom`), and
  `Window.run_rich_with_schedule` / `Window.run_rich_with_idle` with
  `PumpWake`/`compute_wait_duration` demand-driven sleeps.
- **Window setup** now matches upstream: full-size content view style mask,
  transparent titlebar/hidden title, mouse-moved events enabled, and optional
  patch sublayer cleanup on full-frame/resize fallback.
- **Tests**: 15 upstream tests preserved plus 1 Blood test for typed
  `AppKitError.Surface` display and `Window.surface_descriptor_for` geometry
  (16 total passing on macOS).

### Remaining gaps after T196

- The new rich pump and surface lifecycle compile and are unit-tested at the
  model level, but the shell's live `window_ui` pump still uses the older
  `WindowEvent`/RGBA present path; no live WindowServer smoke test is committed.
- Metal `CAMetalLayer`/`IOSurface` zero-copy presentation remains out of scope
  as in Rust; CPU BGRA opaque full/patch uploads are now available.
- The non-macOS bridge remains typed stubs returning `UnsupportedPlatform`.

## T251 upstream deltas (80d9660b)

- Added the stepwise rich-event pump model requested by the shell live-window
  wiring: `RichPump` (persistent `DeadKeyComposer` + `EventCounts` + last
  appearance/visibility), `RichPumpOutcome`, `RichPumpStep`, `RichPump.new`,
  `RichPump.counts`, and `Window.rich_pump_step`. Each step checks visibility/
  appearance changes, drains one event burst through the existing rich
  extractor/composer/disposition path, applies `ForwardToAppKit`/`Handled`/
  drag/zoom dispositions, polls resize, and returns `Continue`/`TimedOut`/
  `Closed`; the shell keeps its linear `WindowSession` on its own stack and
  queues events through a Copy hot-box handle.
- Added 1 test (`rich pump state starts idle with zero event tallies`); Blood
  `ae-appkit` now has **17** active tests, all passing. Rust reference remains
  **15** test attributes.
- Remaining: no `NSTextInputClient` protocol conformance for macOS system IME
  marked-text callbacks (the rich composer/dead-key path is wired live); no
  live WindowServer smoke test is committed; Metal/CAMetalLayer zero-copy
  presentation remains out of scope as upstream.


## T263 upstream deltas (80d9660b)

- **`NSTextInputClient` protocol bridge**: `appkit_bridge.c` now registers an
  `AeSurfaceView` `NSView` subclass conforming to `NSTextInputClient` with
  safe monomorphic C IMPs for `insertText:replacementRange:`,
  `setMarkedText:selectedRange:replacementRange:`, `unmarkText`,
  `hasMarkedText`, `markedRange`, `selectedRange`,
  `attributedSubstringForProposedRange:actualRange:`,
  `firstRectForCharacterRange:actualRange:`, `characterIndexForPoint:`,
  `doCommandBySelector:`, `validAttributesForMarkedText`, and
  `acceptsFirstResponder`. It maintains marked text/selection state plus a
  bounded callback queue exposed through the `AppKitFfi` service
  (`text_input_*` symbols, with non-Apple stubs). `platform.blood` installs
  the subclass as the window content view and first responder, resets the
  queue on open/release, and the rich pump drains marked-text preedit/commit/
  cancel and command-selector callbacks into `RichEvent`s (mapping common
  command selectors such as `insertNewline:`/`deleteBackward:` back to key
  events). Added pure `TextInputClientState`/`TextInputRange`/
  `TextInputClause` models for marked text, clamped selection, clause ranges,
  and commit/unmark transitions.
- **Tests**: added 2 tests (text-input marked/selection/clause state and
  command-selector mapping). Blood `ae-appkit` now has **19** active tests, all
  passing (Rust reference remains 15 test attributes). `blood lint
  crates/ae-shell crates/ae-appkit` exits 0 with zero warnings.
- **Remaining**: no live WindowServer/system-IME smoke test is committed;
  `attributedSubstringForProposedRange` returns `nil` and
  `firstRectForCharacterRange` approximates from window/view frames; consumed
  key events are not routed through `interpretKeyEvents:`, so OS input methods
  only receive marked-text callbacks when AppKit forwards the event to the
  first responder. `Window.frame`/`screen_frame`/`visible_screen_frame` were
  added for real AppKit bounds consumption by the shell WebDriver.

## T266 upstream deltas (80d9660b)

- **`NSTextInputClient` conformance depth**: `attributedSubstringForProposedRange:actualRange:` now returns an `NSAttributedString` built from the clamped UTF-16 slice of the marked-text buffer with a clamped actual range (or `NSNotFound`); `firstRectForCharacterRange:actualRange:` converts a caret line box through `convertRect:toView:` and `NSWindow convertRectToScreen:` (frame fallback), replacing frame-addition arithmetic. Added `ae_appkit_text_input_interpret_key` C bridge/FFI routing key events through `interpretKeyEvents:` on the window content view, and wired consumed key-down events through it while marked text is active, draining resulting callbacks.
- **Native window frame helper**: added `ae_appkit_send_void_rect_bool` and `Window.set_frame` (`setFrame:display:`) for live resize paths; typed geometry validation rejects non-finite or non-positive sizes.
- **Pure models + tests**: added `TextInputSubstring`, `text_input_substring_for_proposed_range`, `text_input_view_rect`, `text_input_screen_rect`, and `text_input_should_interpret_consumed_key`, covered by 2 new tests (clamped/surrogate substring behavior and caret-to-screen conversion). Blood `ae-appkit` now has **21** active tests, all passing (Rust reference remains 15).
- **Remaining**: marked-text only substring buffer; first-rect caret x/width approximate without glyph metrics; plain consumed keys are still handled by the shell unless composition is active; no live WindowServer/system-IME smoke test; live listener still does not retain an `NSWindow` across requests.

## T273 upstream deltas (80d9660b)

- **Plain-key `interpretKeyEvents:` routing**: `lib.blood` adds
  `text_input_should_route_plain_key(modifiers, has_marked_text)`;
  `platform.blood` routes plain consumed key-down events (no
  Command/Control/Option, non-empty text, or active marked composition) through
  the content view's `interpretKeyEvents:` bridge, while shortcut chords and
  Option dead keys stay on the direct/composer path. The existing text-input
  model test covers plain routing vs shortcut suppression.
- **Counts**: Blood `ae-appkit` remains **21** active tests, all passing; no
  upstream `ae-appkit` test attributes are unported (upstream 15).

### Remaining gaps after T273

- `attributedSubstringForProposedRange` still serves the marked-text buffer only
  (not surrounding document text); `firstRectForCharacterRange` caret x/width
  still approximates without glyph metrics.
- No live WindowServer/system-IME smoke test is committed on this host.

## T278 audit (no code change)

No `ae-appkit` changes were needed in T278; all 21 active tests remain passing
(upstream 15). The T273 AppKit gaps remain exact: marked-text-only
`attributedSubstringForProposedRange`, approximate `firstRect` glyph advances,
no live WindowServer/system-IME smoke, no retained live `NSWindow` in the
WebDriver listener, profile IndexedDB beyond the Web Storage snapshot, and
unported Linux Wayland native smoke.
