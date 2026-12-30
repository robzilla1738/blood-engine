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
| `src/main.rs` | `main.blood` | CLI `run`, `render_command`, `serve_command`, report helpers, request/JSON escaping, `parse_size`, and all 7 unit tests ported. `main()` returns the process exit status. |
| `src/page_loader.rs` | `page_loader.blood` | `ResourceFailure`, `ResourceFailureReason`, `SubdocumentLoad`, `FilePageLoader` ported. The Rust `PageLoader` trait becomes the concrete `OpenedLoader` enum in `render_resources.blood`; service-using file reads declare `needs { std.sys.Fs }`. |
| `src/net_loader.rs` | `net_loader.blood` | `FetchedDocument`, `NetworkError`, `NetworkPolicy`, `NetLoader`, all fetch/document/script/resolve/MIME/decode helpers, and all 6 unit tests ported. Network tests use `ae.net.ScriptedServer` for status, redirect, charset, and MIME checks. |
| `src/render.rs` | `render.blood`, `render_resources.blood`, `render_layout.blood`, `png.blood` | Public options/types/errors/live frame, render entry points, stylesheet collection, fonts, images, layout, paint style keying, glyph text provider, selection, reftest wait, scroll clamping, and the deterministic PNG encoder ported. Render uses the window's live `RuntimeDomHost` document after script execution, fires trusted `DOMContentLoaded`/`load`, then pumps animation frames. Unit tests plus static fixture probes ported in `render_tests.blood` and `golden_tests.blood`. |
| `src/web_animation_paint.rs` | `web_animation_paint.blood` | Test adapted to static `color-mix` / `currentColor` pixel equivalence (arena `getComputedStyle` does not fold paused Web Animations into the shell cascade). |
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
   Adler-32, chunk writer, and RGBA validation; output is byte-identical for
   integer-aligned fixtures.
5. **Arena DOM platform and snapshot bridge.** `ae.js.vm` installs arena DOM
   platform wrappers (`document`, nodes/elements, selectors, events, forms,
   CSSOM inline styles and sheet lists, canvas 2D, DOMParser/XMLSerializer,
   Range/Selection, MutationObserver, shadow roots, named window access, and a
   basic `customElements` registry). `ae.runtime` imports the host document
   snapshot into the realm before script/event execution and exports scripted
   mutations back; `render.blood` runs scripts against the live document and
   rasterizes the mutated host tree. Scripts that create/append elements,
   attach shadow roots, mutate attributes/style/classes, draw canvas pixels,
   register listeners, use `document.currentScript`, or run `window.onload`
   work end-to-end. Some integration tests still drive host APIs directly to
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
     `onload` style mutation, replaced-content CSSOM edits, and textarea
     `appendChild` are ported in `scripted_dom_tests.blood`/`replaced_tests.blood`.
   Remaining script-dependent gaps are listed below (layout-backed geometry and
   cascade-aware `getComputedStyle`, `Element.animate` cascade effects,
   `document.fonts` settlement, script `fetch()` transport, dynamic external
   script loader, external WPT corpora).

## Dependency and behavior gaps (documented, not stubs)

- **`serve` evaluation path.** The CLI expression evaluator and `serve` session
  use `ae.runtime.WindowProxy.eval` over the arena VM DOM platform instead of
  the Rust CDP `Embed` session. `serve` reads stdin to EOF before replying
  (line-delimited requests still parse identically and the session persists
  across requests). The arena VM resolves an unbound identifier as `undefined`
  instead of throwing `ReferenceError`; the CLI test for a rejected expression
  uses a syntax error instead.
- **Arena DOM and host seams.** Script-visible DOM wrappers exist and scripted
  mutations synchronize back to the live `ae.dom.Document`; `WINDOW_NAMED_ELEMENTS`
  and `WINDOW_LOAD_SCRIPT` run during the render script phase, and trusted
  `DOMContentLoaded`/`load` events fire before animation-frame pumping. Remaining
  limits are:
  - **No layout-backed synchronous geometry or cascade styles in script.**
    `getBoundingClientRect`/`getClientRects`/`offset*`/`client*` return
    zero/empty, `getComputedStyle` covers inline and UA declarations (not the
    shell cascade), and `document.elementFromPoint` returns `null`, because the
    realm cannot call the host layout/view synchronously during evaluation.
    `document.fonts.ready` resolves immediately without host font-face loading
    settlement. `Element.animate` reports `NotSupportedError` and has no shell
    cascade integration. These block `font_ready`, `list_image`, the
    `web_animation_paint` scripted variant, and the closed-shadow
    `elementFromPoint` case.
  - **No script `fetch()` transport in the headless renderer.**
    `WindowProxy.set_fetch_handler_fn` accepts a stateless function pointer,
    but the shell render pipeline does not bridge `OpenedLoader`/`NetLoader`
    into that pointer (stateful `FetchHost` cannot cross Blood's trait-object
    boundary), and `NetLoader.fetch_for_script` remains host-side. This blocks
    the script `fetch()` redirect/status case.
  - **No dynamic external script loader in the render preload map.** Pending
    script drains use the preloaded source map; dynamically inserted inline
    scripts execute, while dynamically inserted external `src` nodes not
    present in the preload map remain inert. This blocks the deferred/dynamic
    external `src` case.
  - **XHTML is imported and walked for scripts** rather than streamed
    incrementally at each end tag.
- **Nested browsing contexts (`iframe`/`object`) are not loaded or painted.**
  Layout still gives frame slots their 300x150 intrinsic size per the layout
  dependency only if the frame map is populated; the Rust `sync_nested_frames`,
  `LoadedFrame`, `attach_nested_document` glue, and child-viewport rasterization
  are not ported because `RuntimeDomHost` owns child documents behind an index
  token without a mutable borrow seam for recursive rendering. The static
  portion of the nested-frame integration test is therefore not ported.
- **Network prefetch is sequential.** `NetLoader.prefetch` walks the same
  bounded cache/deadline/key logic as Rust but in one thread (no shared mutable
  client worker pool), so concurrency and worker-reuse observability differ.
  `NetLoader.fetch_for_script` (host Fetch bridge) is not wired into the
  headless render path; the header-filter helper `script_header_allowed` is
  ported and tested and `WindowProxy.set_fetch_handler_fn` exposes the
  stateless VM transport.
- **`:has-slotted` fixed in `ae-style`/`ae-render-tree`.** Bare
  `:has-slotted` now requires at least one flattened assigned node, functional
  `:has-slotted(list)` requires both an assigned node and all flattened
  assigned nodes to match, and `ae-render-tree` flattening now follows
  `SlotAssignments.any_flattened` (including empty fallbacks). The three
  previously blocked `shadow_render` cases are now ported and passing.
- **`@color-profile` resolution is not invoked.** `CollectedStyles.apply_color_profiles`
  takes a pure callback and cannot call the service-using loader; sheets keep
  authored colors without ICC rewriting.
- **Raster edge snapping.** The Blood `ae.raster` port snaps flat rectangle
  edges to whole pixels (its own tests document this), while the committed
  `inline.png` golden was generated by the Rust rasterizer's fractional-edge
  coverage. Block and flex-grid fixtures match their goldens byte-for-byte; the
  inline fixture matches dimensions and semantic ink bands, with a one-row
  antialiasing difference on 0.8px auto text decorations. Goldens are vendored
  under `testdata/`.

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

## Tests

`blood test crates/ae-shell-headless` runs **141 passing tests**:

- 7 CLI tests (`main.blood`): expression evaluation, missing/thrown rejection,
  serve argument validation, JSON-RPC request/escape parsing, JSON string
  escaping, PNG render/report output, and typed render error reports.
- 7 net-loader tests (`net_loader.blood`): 6 unit tests plus the
  scripted-server document fetch test.
- 21 render pipeline unit/static tests in `render_tests.blood`.
- 4 golden tests in `golden_tests.blood` (strict ink columns for Aux Sans/Aux
  Mono, deterministic repeated renders, and CLI render output equality).
- 27 static integration tests in `integration_tests.blood` ported from
  `table_paint`, `table_spacing`, `contents_text`, `text_decoration`,
  `fieldset_geometry` (pixel assertions), `widget_controls`, `canvas_background`
  (including the vendored `network-page.png` repeat tile), and `canvas_fill`
  (static cases).
- 13 SVG/control-pseudo tests in `svg_tests.blood` ported from `svg_scopes`,
  `svg_effects`, and the static case of `control_render`.
- 1 adapted `web_animation_paint` color-mix/currentColor test.
- 8 scripted DOM integration tests in `scripted_dom_tests.blood`: all four
  `canvas_fill` script cases, dynamic inline script + `currentScript`,
  module-script skipping, live shadow `StyleSheetList`/`CSSStyleSheet`
  identity/disabling, and `window.onload` style mutation.
- 6 network integration tests in `network_tests.blood`: failed subresource
  reporting, document error classification, hanging-resource deadline, document
  timeout, scripted style mutation with stylesheet/script order, and a
  post-script prefetch budget refresh (dynamic `img` insertion).
- 16 shadow render tests in `shadow_render_tests.blood` (static/shadow-tree
  cases including the three `:has-slotted` cases, plus the host-adapted
  generated-text/dynamic-rules case).
- 4 replaced-content tests in `replaced_tests.blood` (static cases plus the
  scripted CSSOM `content` and textarea `appendChild` branches).
- 3 focus tests in `focus_tests.blood`, 3 fieldset tests in
  `fieldset_tests.blood`, 1 control test in `control_tests.blood`, 1 CSSOM view
  test in `cssom_view_tests.blood`, 2 declarative shadow stylesheet tests in
  `shadow_stylesheets_tests.blood`, and 1 static `list_image` test.
- 7 marker-text tests in `marker_text_tests.blood` (all `marker_text` static
  cases), 5 media tests in `media_tests.blood` (`image_formats` 2,
  `system_fonts` 2, `css_animation_timeline` 1), and 4 SVG text tests in
  `svg_text_tests.blood` (all `svg_text` cases with the vendored synthetic
  Ahem-metric face).

### Remaining unported integration tests (with reasons)

- `cli`: `serve_answers_json_rpc_lines_until_eof` (needs controllable stdin
  stream/process; host has no in-process stdin harness), and
  `binary_prints_the_value_and_fails_on_errors` (VM unbound identifier yields
  `undefined` rather than `ReferenceError`; equivalent CLI coverage uses a
  syntax error).
- `daily_driver`: `daily_driver_certification_smoke` — requires process
  spawning (`ps` RSS probing) and full headed/browser workflow outside the
  headless render tier.
- `dynamic_scripts`: `deferred_scripts_keep_document_order_and_dynamic_src_loads`
  — deferred parser-inserted scripts and dynamic inline scripts work; the
  dynamically inserted external `src` still needs the render preload loader
  wired into `run_pending_scripts_with`.
- `filters_under_will_change_opacity`: `filtered_box_matches_the_reference_pixel`
  — requires untracked `AUX_CORPORA_DIR/wpt` reftest HTML and scripted animation
  frame mutation.
- `font_ready`: `ready_drives_paint_for_loaded_and_missing_faces` — needs
  layout-backed `offsetHeight` and `document.fonts.ready` settlement after host
  font-face loading (plus the upstream Ahem face); layout-after-style behavior
  is covered in `ae-runtime` host tests.
- `list_image`: `explicit_seek_samples_the_jump_and_forwards_fill_without_attribute_mutation`,
  `cancellation_and_important_preserve_the_cascade` — require `Element.animate`
  and cascade-aware `getComputedStyle` for paused animations.
- `network_page`: `script_fetch_preserves_http_errors_and_checks_redirects`
  (needs a `fetch()` transport bridged from `OpenedLoader`/`NetLoader`),
  `external_page_paints_css_script_image_and_font` (needs a URL-routing HTTP
  server harness and CLI subprocess spawn to match the Rust local site),
  `example_domain_renders_a_png` (requires live external network access to
  `https://example.com/`).
- `network_prefetch`: `independent_images_are_fetched_concurrently_and_stay_bounded`
  (Blood prefetch is sequential by documented adaptation, so at most one
  connection is ever in flight).
- `replaced_elements`: `nested_iframe_and_object_preserve_child_dom_across_display_change`
  — nested browsing contexts are not loaded/painted by this tier.
- `selection_highlight`: `selected_text_matches_highlight_reference` — requires
  untracked WPT corpus HTML (`css/css-color/system-color-hightlights-vs-getSelection-001*`).
- `shadow_render`: `closed_script_root_paints_but_document_hits_retarget_to_host`
  — requires layout-backed `document.elementFromPoint` plus closed-root
  retargeting during script evaluation. The three `:has-slotted` cases are
  ported and passing in `shadow_render_tests.blood`.
- `top_sites`: `top_100_web_apps_pass_end_to_end` — requires the untracked WPT
  top-sites corpus, live network/process checks, accessible names, and full
  script-driven evaluation.
- `golden_pages`: `regenerate_goldens` is an `#[ignore]` maintenance helper
  rather than a test expectation. `fixtures_match_their_goldens` is represented
  by the existing adapted render golden test (block/flex byte-exact, inline
  semantic probes due the documented raster fractional-edge difference).
