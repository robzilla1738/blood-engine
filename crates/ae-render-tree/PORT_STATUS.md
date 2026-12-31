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

## T254 typed `ComputedStyle` property storage (`b897d4a96`)

- `ComputedStyle.properties`, `ComputedStyle.specified`, and
  `ComputedStyle.cssom_color_tokens` are now the typed `PropertyMap`,
  `PropertyIdSet`, and `CssomColorTokens` storage primitives. Render-tree style
  reads/mutations (`inherited_only_from_originating`, text-decoration and
  first-letter propagation, table hints, viewport absolutization, transitions)
  resolve through that typed storage while preserving existing semantics.
- `inherited_only_from_originating` constructs `ae.style.PropertyMap.new()` and
  `ae.style.CssomColorTokens.new()` directly and copies only inherited
  properties/tokens, matching the upstream typed reconstruction.
- T254 verification: 35 active tests pass / 0 failed / 2 skipped (37 declarations; local Rust tree 34 `#[test]` declarations). `ae.render.tree.timing resolve cost smoke` and deep/1k first-letter tests pass with typed property storage.
