# ae-shell-headless Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-shell-headless`
(namespace `ae.shell.headless`). It preserves the Rust crate's public types,
constants, error variants, CLI parsing, report shape, render pipeline,
PNG encoder, and tests where the ported dependencies expose the required
behavior.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Marker `CRATE_NAME` exported; public items live in the flat `ae.shell.headless` namespace as in the other Blood ports. |
| `src/main.rs` | `main.blood` | CLI `run`, `render_command`, `serve_command`/`serve_text`, report helpers, request/JSON escaping, `parse_size`, and all 7 unit tests ported; the two `tests/cli.rs` integration cases are ported through `serve_text` and the in-process CLI path. `main()` returns the process exit status. |
| `src/page_loader.rs` | `page_loader.blood` | `ResourceFailure`, `ResourceFailureReason`, `SubdocumentLoad`, `FilePageLoader` ported. The Rust `PageLoader` trait becomes the concrete `OpenedLoader` enum in `render_resources.blood`; service-using file reads declare `needs { std.sys.Fs }`. |
| `src/net_loader.rs` | `net_loader.blood` | `FetchedDocument`, `NetworkError`, `NetworkPolicy`, `NetLoader`, all fetch/document/script/resolve/MIME/decode helpers, `fetch_for_script`, and all 5 Rust unit tests ported plus two adaptation tests (`script_header_allowed`, `document_fetch_rejects_bad_urls_without_network`). Network tests use `ae.net.ScriptedServer` for status, redirect, charset, and MIME checks. |
| `src/render.rs` | `render.blood`, `render_resources.blood`, `render_layout.blood`, `png.blood` | Public options/types/errors/live frame, render entry points, stylesheet collection, fonts, images, layout, paint style keying, glyph text provider, selection, reftest wait, scroll clamping, nested-frame child rasterization, and the deterministic PNG encoder ported. Render uses the window's live `RuntimeDomHost` document after script execution, installs the host-driven `fetch()` queue, loads dynamically inserted external classic scripts through the active loader, fires trusted `DOMContentLoaded`/`load`, then pumps animation frames. Unit tests plus static fixture probes ported in `render_tests.blood` and `golden_tests.blood` (including XHTML script, inline rAF paint, opacity transition/reftest-wait, script-built list, decoration face offsets, and the 32-frame animation-loop single-cascade invariant); nested-frame and WPT reftest cases in `replaced_tests.blood` and `wpt_render_tests.blood`. |
| `src/web_animation_paint.rs` | `web_animation_paint_tests.blood` | Test-only file (renamed from `web_animation_paint.blood` so the production loader does not resolve private test helpers); adapted to static `color-mix` / `currentColor` pixel equivalence because arena `getComputedStyle` does not fold paused Web Animations into the shell cascade. |
| `package.blood` | — | Adds `ae-js-vm` as a direct dependency so host-side geometry/computed-style tests can call `ae.js.vm.DomHost` methods (`bounding_client_rect`, `client_rects`, `computed_property_value`) returned by `ae.runtime.RuntimeDomHost`. |

## Blood adaptations

1. **Ownership / no shared-reference or trait-object runtime.** Blood 0.0.26 has
   no `Rc<RefCell<...>>`, `Arc<...>`, `Box<dyn PageLoader>`, `Box<dyn DocumentView>`,
   or `Box<dyn FnMut>` in the shapes Rust uses. Loaders are the concrete
   `OpenedLoader` enum (`Net`, `File`, `None`); styles, sheets, fonts, images,
   and documents are owned values passed by borrow/clone. `usize` counters map to
   `u64`, `PathBuf` maps to `str`, `std::time::Duration` maps to
   `std.time.Duration`, and `Result`/`fails` follow Blood conventions.
2. **Service rows.** Network and filesystem reads require the corresponding
   host services (`std.sys.Fs`, `std.sys.Net`, `std.sys.Clock`, `std.sys.Dns`);
   tests provide `std.sys.Host`. Pure traits such as `StylesheetLoader` cannot
   declare services, so file stylesheets use
   `ae.runtime.collect_stylesheets_file`, and network stylesheets prefetch
   `<link rel=stylesheet>` and leading `@import` texts into a pure cached loader
   before collection.
3. **Image URL resolution.** `ae.paint.ImagePaintStore.resolve_url` is a bare
   function pointer in Blood (no capturing closure). Paint image keys use the
   authored reference and an identity resolver, with bytes fetched through the
   active loader; the Rust captured file/HTTP resolver closure therefore maps to
   reference-keyed entries rather than canonicalized URL keys.
4. **PNG encoder.** Exact port of the fixed-Huffman DEFLATE stream, CRC-32,
   Adler-32, chunk writer, and RGBA validation; output is byte-identical with
   the committed goldens, including the fractional-coverage `inline.png`.
5. **Arena DOM platform and snapshot bridge.** `ae.js.vm` installs arena DOM
   platform wrappers (`document`, nodes/elements, selectors, events, forms,
   CSSOM inline styles and sheet lists, canvas 2D, DOMParser/XMLSerializer,
   Range/Selection, MutationObserver, shadow roots, named window access, and a
   basic `customElements` registry). `ae.runtime` imports the host document
   snapshot into the realm before script/event execution and exports scripted
   mutations back; `render.blood` runs scripts against the live document and
   rasterizes the mutated host tree. Scripts that create/append elements,
   attach shadow roots (open or closed), mutate attributes/style/classes, draw
   canvas pixels, register listeners, use `document.currentScript`,
   `window.fetch()`/`Response`/`Headers`, or run `window.onload` work
   end-to-end. Some integration tests still drive host APIs directly to
   isolate layout/style paint (the host layout cannot be called synchronously
   from script during evaluation):
   - `focus_tests.blood`: `ae.dom.Document.focus_element` / `set_focus_visible` +
     `render_live_document`.
   - `fieldset_tests.blood`, `cssom_view_tests.blood`: `RuntimeDomHost`
     `bounding_client_rect` / `client_rects` / `computed_property_value`, and
     shell `resolve_styles` / `layout_page_with_frames` / `rasterize_document_image`
     where the runtime viewport (fixed 1024x768) cannot express the test's
     96 px media query or needs layout-backed `getBoundingClientRect`.
   - `control_tests.blood`, `shadow_stylesheets_tests.blood`,
     `replaced_tests.blood`, `shadow_render_tests.blood` (generated-text case):
     live `ae.dom.Document` with `set_control_value` / attribute and stylesheet
     disabled mutations, then `rasterize_document_image`. Scripted equivalents
     for dynamic inline scripts, shadow `StyleSheetList`/`CSSStyleSheet`,
     `onload` style mutation, replaced-content CSSOM edits, textarea
     `appendChild`, closed shadow-root painting, nested frame child viewports,
     and deferred/dynamic external scripts are ported in
     `scripted_dom_tests.blood`/`replaced_tests.blood`/`shadow_render_tests.blood`.
   Remaining script-dependent gaps are listed below (synchronous layout-backed
   geometry and cascade-aware `getComputedStyle`, `Element.animate`
   `list-style-image` cascade sampling, `document.fonts` settlement,
   cross-realm frame `contentWindow`). CSS transition lifecycle/`transitionend`
   events are dispatched into the realm by `ae-runtime`, and text-only snapshot
   updates avoid per-frame restyling.

## Dependency and behavior gaps (documented, not stubs)

- **`serve` evaluation path.** The CLI expression evaluator and `serve` session
  use `ae.runtime.WindowProxy.eval` over the arena VM DOM platform instead of
  the Rust CDP `Embed` session. `serve_text` drives the line-delimited JSON-RPC
  session in-process (the test harness reads stdin to EOF before replying and
  the session persists across requests); unbound bare identifiers now raise
  `ReferenceError` through the runtime guard, so the binary error test matches
  the Rust rejection behavior.
- **Arena DOM and host seams.** Script-visible DOM wrappers exist and scripted
  mutations synchronize back to the live `ae.dom.Document`; `WINDOW_NAMED_ELEMENTS`
  and `WINDOW_LOAD_SCRIPT` run during the render script phase, and trusted
  `DOMContentLoaded`/`load` events fire before animation-frame pumping. Script
  `fetch()` requests queue through the runtime fetch bridge and are settled by
  the active `OpenedLoader`/`NetLoader`; dynamically inserted external classic
  scripts are fetched through the same loader and drained in order. Remaining
  limits are:
  - **No layout-backed synchronous geometry or cascade styles in script.**
    `getBoundingClientRect`/`getClientRects`/`offset*`/`client*` return
    zero/empty, `getComputedStyle` covers inline and UA declarations (not the
    shell cascade), and `document.elementFromPoint` returns `null`, because the
    realm cannot call the host layout/view synchronously during evaluation.
    `document.fonts.ready` resolves immediately without host font-face loading
    settlement. `Element.animate` reports `NotSupportedError` and has no shell
    cascade integration. These block `font_ready`, `list_image`, the
    `web_animation_paint` scripted variant, and layout-backed
    `document.elementFromPoint` assertions. Closed-shadow hit retargeting is
    covered host-side by `ae-runtime`'s hit test suite and the closed script
    root painting case is ported in `shadow_render_tests.blood`.
  - **Frame `contentWindow`/`contentDocument` and frame `load` event bridging
    are not available to script.** Parent scripts cannot synchronously read or
    mutate a child document during evaluation; child documents are still loaded
    and rasterized at their viewport size for static `iframe`/`object` content
    (including `srcdoc`, file, and HTTP sources and display toggles), and child
    classic scripts run in their own render pass. Parent `f.onload` handlers
    for nested browsing contexts are not dispatched.
  - **XHTML is imported and walked for scripts** rather than streamed
    incrementally at each end tag.
- **Network prefetch is sequential.** `NetLoader.prefetch` walks the same
  bounded cache/deadline/key logic as Rust but in one thread (no shared mutable
  client worker pool), so concurrency and worker-reuse observability differ;
  `split_buckets` and `NetworkPolicy.workers` are ported and unit-tested but no
  worker pool consumes them. Wiring `std.sys.Threads`/tasks would also change
  the public `render_html` service rows used by `ae-shell`/`ae-testing`, so the
  concurrent-prefetch case remains unported. `render_url` document fetches do
  acquire OS TLS entropy (`fetch_document_with_entropy`) so the live
  `https://example.com/` render case works; subresource HTTPS loads through
  `NetLoader.open` still use the unseeded client until their callers can provide
  `std.sys.Random`. `NetLoader.fetch_for_script` is wired into the headless
  render path through `OpenedLoader.fetch_for_script`; the header-filter helper
  `script_header_allowed` is ported and tested and
  `WindowProxy.set_fetch_handler_fn` still exposes the stateless VM transport.
- **`:has-slotted` fixed in `ae-style`/`ae-render-tree`.** Bare
  `:has-slotted` now requires at least one flattened assigned node, functional
  `:has-slotted(list)` requires both an assigned node and all flattened
  assigned nodes to match, and `ae-render-tree` flattening now follows
  `SlotAssignments.any_flattened` (including empty fallbacks). The three
  previously blocked `shadow_render` cases are now ported and passing.
- **`@color-profile` resolution is not invoked.** `CollectedStyles.apply_color_profiles`
  takes a pure callback and cannot call the service-using loader; sheets keep
  authored colors without ICC rewriting.
- **Raster fractional coverage.** `ae.raster` now rasterizes fractional flat
  edges with the same coverage as the Rust golden generator; all three
  committed goldens (`inline`, `block`, `flex-grid`) match byte-for-byte and the
  golden tests assert exact PNG equality.

## Testdata additions

- `testdata/codec/{tiny.png,baseline.jpg,transparent.gif,lossless.webp}` are
  copies of the tracked `crates/ae-codec/tests/fixtures/` files for image-format
  integration tests.
- `testdata/fonts/ahem.css` points at `/fonts/Ahem.ttf`. Because the upstream
  WPT `Ahem.ttf` is not a tracked repository fixture (only available in the
  untracked `.corpora` checkout), `testdata/fonts/Ahem.ttf` is a synthetic
  Ahem-metric face generated with fontTools: 1000-unit em, 1 em advance,
  full-em square ink from 0.8 em above to 0.2 em below the baseline. The
  `svg_text` expectations depend only on those documented Ahem metrics.
- `testdata/pages/` includes `script-defer-a.js`, `script-defer-b.js`, and
  `script-dynamic.js` for the deferred/dynamic external script test.
- `testdata/wpt/` vendors the committed WPT reftest fixtures for selection
  highlight and filters-under-will-change-opacity (`css/css-color/` plus the
  two `common/` scripts); the WPT cases no longer depend on an untracked
  corpus checkout.

## Tests

`blood test crates/ae-shell-headless` runs **179 passing tests plus 1 skipped
maintenance helper**. The Rust reference crate has 162 `#[test]`/`#[ignore]`
functions; 158 are represented here (some renamed or adapted as noted), and 4
remain unported (`font_ready`, two `list_image` Web Animations cases, and
concurrent `network_prefetch`). The higher Blood count comes from splitting the
single 100-app top-sites test into 20 batches (+19), adding two `net_loader`
adaptation tests, adding one nested-frame child-viewport test, and keeping the
maintenance `regenerate_goldens` helper as an `@skip` test.

- 9 CLI tests (`main.blood`): the 7 `src/main.rs` unit tests plus the two
  active `tests/cli.rs` cases (serve JSON-RPC lines via `serve_text` and binary
  value/error output; the two `#[ignore]` macOS WindowServer tests are omitted
  like upstream), including unbound-identifier `ReferenceError` rejection.
- 7 net-loader tests (`net_loader.blood`): all 5 Rust tests plus two adaptation
  tests (`script_header_allowed`, bad-URL rejection without network).
- 28 render pipeline/static probe tests in `render_tests.blood`: the complete
  `src/render.rs` suite (including the six newly ported XHTML inline script,
  inline rAF paint, opacity transition/`transitionend`, script-built element
  list, decoration face offsets, and 32-frame animation-loop tests asserting
  one style build and final label/fade pixels), the exact committed-golden
  comparison for block/inline/flex-grid, hello ink-column probes, family-list
  layout/paint probes, and the skipped `regenerate_goldens` maintenance
  helper.
- 4 golden tests in `golden_tests.blood`: strict ink columns for Aux Sans/Aux
  Mono, deterministic byte-identical repeated renders, and CLI render output
  equality with the committed goldens (byte-exact, including `inline.png`).
- 27 static integration tests in `integration_tests.blood` ported from
  `table_paint`, `table_spacing`, `contents_text`, `text_decoration`,
  `fieldset_geometry` (pixel assertions), `widget_controls`, `canvas_background`
  (including the vendored `network-page.png` repeat tile), and `canvas_fill`
  (static cases).
- 13 SVG/control-pseudo tests in `svg_tests.blood` ported from `svg_scopes`,
  `svg_effects`, and the static case of `control_render`.
- 1 adapted `web_animation_paint` color-mix/currentColor test.
- 9 scripted DOM integration tests in `scripted_dom_tests.blood`: all four
  `canvas_fill` script cases, dynamic inline script + `currentScript`,
  module-script skipping, live shadow `StyleSheetList`/`CSSStyleSheet`
  identity/disabling, `window.onload` style mutation, and deferred/dynamic
  external classic script loading.
- 9 network integration tests in `network_tests.blood`: failed subresource
  reporting, document error classification, hanging-resource deadline, document
  timeout, scripted style mutation with stylesheet/script order, post-script
  prefetch budget refresh (dynamic `img` insertion), script `fetch()` HTTP error
  and redirect/CORS rejection handling, external page CSS/script/image/font
  loading through the CLI and renderer, and the live external
  `https://example.com/` render (requires network access).
- 2 WPT reftest tests in `wpt_render_tests.blood`: selection highlight
  reference match and filters under `will-change: opacity` reference pixel.
- 20 top-sites batch tests in `driver_tests.blood` (100 synthetic web apps
  split into twenty batches of five variants each so each test stays inside the
  default timeout while covering every archetype/variant) plus 1 daily-driver
  certification smoke test.
- 17 shadow render tests in `shadow_render_tests.blood` (static/shadow-tree
  cases including the three `:has-slotted` cases, the closed script root
  painting case, and the host-adapted generated-text/dynamic-rules case).
- 6 replaced-content tests in `replaced_tests.blood` (static cases, scripted
  CSSOM `content` and textarea `appendChild` branches, nested `iframe`/`object`
  child viewport rasterization for `src`/`data`/`srcdoc`, and display-change
  rasterization).
- 3 focus tests in `focus_tests.blood`, 3 fieldset tests in
  `fieldset_tests.blood`, 1 control test in `control_tests.blood`, 1 CSSOM view
  test in `cssom_view_tests.blood`, 2 declarative shadow stylesheet tests in
  `shadow_stylesheets_tests.blood`, and 1 static `list_image` test.
- 7 marker-text tests in `marker_text_tests.blood` (all `marker_text` static
  cases), 5 media tests in `media_tests.blood` (`image_formats` 2,
  `system_fonts` 2, `css_animation_timeline` 1), and 4 SVG text tests in
  `svg_text_tests.blood` (all `svg_text` cases with the vendored synthetic
  Ahem-metric face).

### Remaining unported Rust tests (with reasons)

- `font_ready`: `ready_drives_paint_for_loaded_and_missing_faces` — host font
  loading itself works (the Ahem face installs and lays out at 60 px, the
  missing face is skipped at 40 px), but `document.fonts` is a fresh object per
  access, `ready` settles before host font loading, and `offsetHeight` is a
  zero stub in the arena DOM. The upstream script's `set !== document.fonts`
  and `offsetHeight !== 60` guards therefore never release the waiting class.
- `list_image`: `explicit_seek_samples_the_jump_and_forwards_fill_without_attribute_mutation`,
  `cancellation_and_important_preserve_the_cascade` — require `Element.animate`
  to sample `listStyleImage` into the cascade without mutating inline style and
  `getComputedStyle` to read the paused animation's cascade value; the arena
  `Element.animate` only interpolates numeric/px/colour inline styles and never
  invokes the runtime host animation hooks.
- `network_prefetch`: `independent_images_are_fetched_concurrently_and_stay_bounded`
  — Blood prefetch is sequential by documented adaptation, so at most one
  connection is ever in flight. Adding a threaded worker pool requires
  propagating the `Threads`/`Tasks` service row through public `render_html`
  callers in `ae-shell`/`ae-testing`.
- `golden_pages`: `regenerate_goldens` is represented as an `@skip` maintenance
  helper (writes `testdata/golden/*.png` when run manually) rather than a normal
  passing test, matching upstream `#[ignore]`.

### Adapted Rust tests worth noting

- `contents_text_inherits_without_the_containers_box_properties`,
  `dotted_and_dashed_underlines_paint_patterns_instead_of_refusing`,
  `link_colors_reach_each_resource_and_use_the_primitive_current_color`,
  `date_time_fields_show_a_pattern_instead_of_failing_the_page`, and
  `render_live_document_rasterizes_a_live_document` use shortened titles with
  the same assertions.
- `fixtures_match_their_goldens` is covered by the exact byte-equality golden
  comparison in `render_tests.blood` and the CLI golden test;
  `reftest_wait_is_reported_only_when_the_class_survives_idle` keeps the
  class-presence test and its rAF-removal half is now covered by
  `render opacity_transition_end_clears_reftest_wait`.
- `animation_frame_loop_paints_final_text_without_per_frame_restyle` is ported
  with its `style_builds() == 1`, final-text, and fade-pixel assertions; the
  wall-clock debug threshold is left to the `@timeout(ms: 120000)` bound because
  Blood's dev build lays out/rasterizes the 2,000-element page slower than
  release Rust.
- `local_classic_script_and_window_onload_paint_before_layout` is covered
  across `scripted_dom_tests.blood` (`onload` style mutation) and the
  local/dynamic external script tests, not as one combined test.
- `authored_font_face_uses_the_declared_family_and_size` is partially covered
  by the external network-page font-face test and media system-font tests; the
  Ahem glyph-size comparison is not ported.
- `replaced_elements`: `nested_iframe_and_object_preserve_child_dom_across_display_change`
  is adapted host-side (display-change child rasterization); its scripted
  `f.onload` + `contentWindow.document` mutation is not ported because parent
  scripts cannot synchronously cross into the child realm, and parent nested
  frame `onload` dispatch remains an arena gap.
