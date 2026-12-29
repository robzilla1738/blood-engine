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
| `src/render.rs` | `render.blood`, `render_resources.blood`, `render_layout.blood`, `png.blood` | Public options/types/errors/live frame, render entry points, stylesheet collection, fonts, images, layout, paint style keying, glyph text provider, selection, reftest wait, scroll clamping, and the deterministic PNG encoder ported. Unit tests plus static fixture probes ported in `render_tests.blood`. |
| `src/web_animation_paint.rs` | `web_animation_paint.blood` | Test adapted to static `color-mix` / `currentColor` pixel equivalence (the arena VM has no DOM CSSOM/Web Animations globals). |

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

## Dependency and behavior gaps (documented, not stubs)

- **`ae-embed` is marker-only in Blood.** The CLI expression evaluator and
  `serve` session use `ae.runtime.WindowProxy.eval` over the same arena VM
  instead of the Rust CDP `Embed` session. `serve` currently reads stdin to EOF
  before replying (line-delimited requests still parse identically and the
  session persists across requests). The arena VM also resolves an unbound
  identifier as `undefined` instead of throwing `ReferenceError`; the CLI test
  for a rejected expression uses a syntax error instead.
- **No DOM platform objects in the arena VM.** Classic scripts are prepared
  with `WindowProxy.run_classic_scripts_with` / `run_pending_scripts_with` and a
  preloaded source map, so script counts and script errors match for scripts
  that do not require DOM globals. Scripts that call `document.*`, CSSOM, Web
  Animations, canvas 2D, `getComputedStyle`, dynamic DOM insertion, or
  `window.onload` cannot observe or mutate the document in this tier.
  `WINDOW_LOAD_SCRIPT` / named-element publication are not executed against the
  DOM bridge because it is absent. XHTML is imported with
  `ae.runtime.document_from_xhtml` and then walked for scripts rather than
  streamed incrementally at each end tag.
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
  `NetLoader.fetch_for_script` (host Fetch bridge) is not wired because the
  arena VM does not retain a `FetchHost`; the header-filter helper
  `script_header_allowed` is ported and tested.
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

## Tests

`blood test crates/ae-shell-headless` runs 76 passing tests:

- 7 CLI tests (`main.blood`): expression evaluation, missing/thrown rejection,
  serve argument validation, JSON-RPC request/escape parsing, JSON string
  escaping, PNG render/report output, and typed render error reports.
- 6 net-loader unit tests plus the scripted-server document fetch test.
- 32 render pipeline unit/static tests in `render_tests.blood` (fixture
  dimensions, backgrounds, borders, flex/grid, text ink/wrapping, missing
  glyphs, live document raster/scroll, fixed fragments, opacity groups,
  first-line colors, column rule, reftest wait, Hello glyph atlas, family list
  order, golden byte/probe checks).
- 25 static integration tests in `integration_tests.blood` ported from
  `table_paint`, `table_spacing`, `contents_text`, `text_decoration`,
  `fieldset_geometry` (pixel assertions), `widget_controls`, `canvas_background`
  (including the vendored `network-page.png` repeat tile), and `canvas_fill`
  (static cases).
- 11 SVG/control-pseudo tests in `svg_tests.blood` ported from `svg_scopes`,
  `svg_effects`, and the static case of `control_render`.
- 1 adapted `web_animation_paint` color-mix/currentColor test.

Not ported as tests (all require unavailable dependency surfaces or untracked
corpora): JS DOM/script-page integration tests (`canvas_fill` script cases,
`control_render` editing, `css_animation_timeline`, `cssom_view`,
`daily_driver`, `dynamic_scripts`, `focus_ring`, `font_ready`, `list_image`,
`shadow_stylesheets`, `top_sites`), corpora-dependent tests
(`filters_under_will_change_opacity`, `selection_highlight`, `svg_text` Ahem
face, `system_fonts` host enumeration, `authored_font_face`), external network
integration tests (`network_page`, `network_prefetch`), `image_formats`
(external image fixtures), `marker_text` (mostly JS animation/counters),
`replaced_elements` nested-frame case, and the JS-driven `shadow_render` cases.
The `render.rs` script/DOM unit tests (animation loop, XHTML inline script,
transition end, local classic script, script-built elements, authored font
face) are likewise documented gaps rather than skipped stubs.
