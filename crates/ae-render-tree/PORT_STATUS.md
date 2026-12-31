# ae-render-tree Blood port — status

Blood edition of `crates/ae-render-tree`, namespace `ae.render.tree`.
Cascade construction over the DOM document matches the Rust target for
selectors, inheritance, scoped/shadow assignments, container and style
features.

## T247 viewport-relative length resolution

- `StyleBuilder` records the cascade media viewport (`media.width/height`) in
  both the direct `build_with_projection` and scoped `build_scoped_with_options`
  paths. Computed styles rewrite viewport-relative `LengthPercentage` values
  (`vw`, `vh`, `vmin`, `vmax`, `svw`/`lvh`/...) to CSS pixels once against the
  matching media viewport, so nested frame documents and layout resolve
  `50vw`/`50vh` against their own frame viewport instead of the hardcoded
  1280x720 `ValueContext` default.
- Verification: `blood test crates/ae-render-tree --timeout 120` — 35 passed /
  0 failed / 2 skipped (manual timing harnesses); `ae-layout` 569, `ae-paint`
  158, `ae-raster` 88, `ae-runtime` 266 tests pass; shell
  `cssom_view nested_document_metrics_use_the_frame_viewport` passes.

## Remaining gaps (exact)

- Viewport-relative values inside `calc()` expressions or token streams are
  only absolutized where parsed as `LengthPercentage`; `Tokens` values keep
  their original units. Computed-style serialization now reports the resolved
  px value for viewport-relative lengths, matching used-value behavior rather
  than the authored token text.
