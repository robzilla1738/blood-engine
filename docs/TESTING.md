# Testing

Blood Engine 0.1.0 uses Blood's built-in test runner (`test "..."` blocks) and
workspace-wide `blood check` / `blood test` / `blood lint` commands. Run all
commands from `blood-engine/` so workspace-relative fixture paths resolve.

## Commands

```sh
export PATH="$HOME/.blood/bin:$PATH"
cd blood-engine

blood check                        # typecheck & ownership for whole workspace
blood test                         # whole workspace test suite
blood test fuzz                    # fuzz package tests
blood test fuzz --fuzz 8           # fuzz package tests + VM fuzz search
blood lint                         # style/soundness/dead-code lints

blood check crates/ae-net          # one package graph
blood test crates/ae-net           # one package graph (includes transitive tests)
blood test -k "idna"               # filter by test title text
blood test --list                  # list selected test names
blood lint crates/ae-net           # scoped lint
blood lint --json                  # machine-readable findings
```

`blood test` accepts multiple `TARGET...` paths, `-k TEXT` (repeatable),
`--exact`, `--list`, `--failed`, `--last`, `--seed`/`--seeds`/`--fuzz` for
property/fuzz tests, and other flags shown by `blood test --help`. `blood check`
accepts `PATH|SYM...` targets. `blood lint` accepts `NAME|FILE...` targets and
`--json`, `--fix [--dry-run]`, and `--dead`.

A scoped `blood test crates/<name>` query is graph-scoped: it picks the
package's local tests plus transitive tests from test dependencies (reported as
`omitted=...` for the rest of the workspace). For example
`blood test crates/ae-testing` picks 369 tests (369 passed / 0 skipped) while
its local non-skipped declarations are 369, and the full `blood test` runs each
local declaration once. Package-attached test counts in the documentation are
local non-skipped source declarations, which is also what the `xtask status`
numeric-claim audit checks.

### Recorded verification snapshot (2026-12-30, current main through T243)

Taken in worktree `worktrees/T244/blood-engine` (branch `sg/T244`) from current
`main` at `f5100bac9` (includes T149–T243) on macOS arm64 with Blood 0.0.26:

```text
$ blood check
ok: check

$ blood test --timeout 180
...
ok listed=0 picked=6149 executed=6149 passed=6149 failed=0 skipped=80 refused=0

$ blood test fuzz --fuzz 8   # abridged
... 88 seeded targets each pass cases=8 ...
ok listed=0 picked=88 executed=88 passed=88 failed=0 skipped=174 refused=0

$ blood lint --json
{"schema_version":1,"count":2056,"errors":0,"warnings":183,"advice":1873,...}
(exit status 1 because warnings/advice exist)
```

A separate live x86_64 Ubuntu 24.04 full `blood test` at a pre-wave commit
(before T207/T188 and T149–T243) reported 4,542 passed / 0 failed / 37
macOS-only skips / 0 refused. The Linux-only
`ae.gpu.live linux vulkan portable device computes via wgsl spirv` test passed
there on lavapipe. T138/T141 cross-target Blood builds and aarch64 Docker
lavapipe/seccomp/Landlock probes succeeded. No full Linux run was repeated for
the T149–T243 wave; fresh Linux Docker arm64 verification is planned after
this docs snapshot and will be recorded in
[CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md).

There were no failures in the recorded macOS full run. If the test verdict
store is warm, `executed` is smaller and a `cached` count is reported;
picked/passed/failed/skipped are the tracked numbers. The current snapshot
numbers are also in [STATUS.md](STATUS.md). Conformance evidence for the final
T237 Test262 and T243 WPT runs is recorded in
[CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md).

### Intentional/document gaps skips

`blood test` reports 80 skipped tests on macOS arm64 (79 `@skip` declarations
plus the Linux-only `ae-gpu` test skipped by target OS):

| Package | Test | Reason |
| --- | --- | --- |
| `ae.gpu` | `ae.gpu.live linux vulkan portable device computes via wgsl spirv` | target os mismatch (requires linux) |
| `ae.page` | `ae.page.a_body_nobody_consumes_stops_at_the_delivery_window` | Blood ae-net has no NetworkService reactor/credit-window delivery; ae-page fetch host executes synchronously |
| `ae.page` | `ae.page.a_large_streamed_fetch_body_arrives_whole` | requires streaming fetch body delivery through async NetworkServiceFetchHost |
| `ae.page` | `ae.page.abort_controller_cancels_in_flight_fetch_and_closes_socket` | requires async NetworkServiceFetchHost cancellation and AbortController event-loop integration |
| `ae.page` | `ae.page.an_unread_fetch_body_stops_the_producer_at_the_credit_window` | requires NetworkService delivery-credit backpressure window |
| `ae.page` | `ae.page.async_xhr_emits_headers_loading_progress_and_done_events` | requires async XMLHttpRequest progress/readystatechange delivery through async fetch host |
| `ae.page` | `ae.page.golden_pages regenerate_goldens` | writes testdata/golden; run manually to regenerate |
| `ae.page` | `ae.page.login_post_redirect_two_navigations_fetch_and_iframe_share_cookie_and_tls` | requires ae-net NetworkService reactor session pooling, cookie jar, TLS/H2 fixture wiring not present in Blood ae-net |
| `ae.page` | `ae.page.path2d_svg_path_fills_canvas_with_context_transform` | ae-js-vm 0.0.26 has no Path2D global |
| `ae.page` | `ae.page.prefetch_work_queue_does_not_serialize_behind_slow_resources` | concurrency timing fixture requires a custom multi-connection loopback server; ae-net ScriptedServer is single-connection |
| `ae.page` | `ae.page.render_html_fires_ready_state_dom_content_loaded_and_body_onload` | ae-runtime/ae-js-vm report document.readyState as complete and do not dispatch readystatechange transitions |
| `ae.page` | `ae.page.render_html_window_named_access_covers_canonical_numeric_ids` | ae-js-vm 0.0.26 has no numeric Window named-property access for element ids |
| `ae.page` | `ae.page.send_beacon_is_non_blocking_and_enforces_keepalive_budget` | requires async keepalive/sendBeacon budget integration in ae-runtime |
| `ae.page` | `ae.page.serial_sync_fetch_host_exceeds_single_rtt_negative_control` | requires stateless synchronous fetch handler timing semantics not present in Blood ae-runtime fetch bridge |
| `ae.page` | `ae.page.streaming_reader_observes_first_chunk_before_second_chunk_arrives` | requires streaming ReadableStream fetch bodies delivered through async NetworkServiceFetchHost |
| `ae.page` | `ae.page.twenty_concurrent_100ms_fetches_take_the_time_of_one_while_raf_fires` | requires asynchronous NetworkServiceFetchHost polling and ae-runtime async fetch integration |
| `ae.page` | `ae.page.twenty_fetches_are_in_flight_together` | requires asynchronous NetworkServiceFetchHost polling and ae-runtime async fetch integration |
| `ae.render` | `ae.render.tree.tests paired cached versus uncached timing` | manual measurement: paired cached vs uncached build timing |
| `ae.render` | `ae.render.tree.timing resolve cost grid full` | full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node |
| `ae.shell` | `ae.shell.headless.css_transforms_context block_inside_inline_is_flattened_by_the_inline_parent` | Blood ae-layout does not propagate 3D rendering contexts through inline boxes (pixel comparison against blank fails) |
| `ae.shell` | `ae.shell.headless.css_transforms_context implied_tbody_remains_a_flat_rendering_context_boundary` | Blood ae-layout does not treat implied table row groups as flat 3D rendering context boundaries |
| `ae.shell` | `ae.shell.headless.css_transforms_context perspective_does_not_cross_a_plain_inline_parent` | Blood ae-layout applies perspective across plain inline parents (pixel comparison against green box fails) |
| `ae.shell` | `ae.shell.headless.golden_pages regenerate_goldens` | writes testdata/golden; run manually to regenerate |
| `ae.shell` | `ae.shell.headless.integration cssom_view a_huge_nested_document_paints_its_viewport_only` | Blood ae-raster sizes the nested frame raster to the 10000000px child document and traps arena_out_of_memory; child frame painting does not clamp to the frame viewport |
| `ae.shell` | `ae.shell.headless.integration cssom_view element_from_point_sees_fixed_and_scrolled_boxes_where_they_paint` | Blood ae-embed realm does not expose document.elementFromPoint: eval_js throws TypeError: Cannot read properties of null or undefined |
| `ae.shell` | `ae.shell.headless.integration cssom_view nested_document_metrics_use_the_frame_viewport` | Blood ae-runtime builds the layout snapshot only for the primary document: iframe contentDocument metrics log Log: 0,0,0,0 and child 50vw/50vh reads 0x0 instead of matching the primary 100,50,1600,1550 and 50x40 |
| `ae.shell` | `ae.shell.headless.integration cssom_view scroll_top_inside_an_iframe_document_changes_pixels` | Blood ae-runtime child frame document scroller does not persist scrollTop: setting s.scrollTop = 20 reads back 0 and the script throws Error 1 |
| `ae.shell` | `ae.shell.headless.integration cssom_view scrolled_rects_and_frame_root_metrics_are_reported` | Blood layout snapshot does not reflect element scrollLeft in same-evaluation getBoundingClientRect (logs Log: false,true instead of true,true) and iframe contentDocument root metrics read Log: 0,0,0 instead of 120,90,0 |
| `ae.shell` | `ae.shell.headless.nested_filter_budget wide_nested_3d_blur_groups_fall_back_instead_of_failing` | 6000x400 nested 3D blur groups exceed the 180s test timeout in Blood ae-paint; no lower-resolution filter fallback yet |
| `ae.shell` | `ae.shell.headless.phase_trace http_page_records_network_and_render_phases` | Blood ae-net HttpClient exposes no per-hop DNS/connect/TLS timing hooks; render_url records only the Fetch span and page_url, so the Dns/Connect phase counts asserted here stay zero |
| `ae.shell` | `ae.shell.headless.r01 deep_10k_documents_render_without_layout_error_or_abort_on_8mib_stack` | Blood std.sys.Thread has no spawn stack-size control and rendering a 10,000-deep document exceeds the 180s test timeout (Blood ae-html caps parser depth at 512 but style/layout of the resulting 10k-node tree is superlinear) |
| `ae.shell` | `ae.shell.headless.svg_effects a_d3_style_chart_draws_its_axes_grid_labels_and_series` | Blood ae-runtime vector collector drops <text> descendants (no text-glyph path in SvgNode walk); axes/grid/series samples pass but the rotated 'kg' label ink count is <= 8. |
| `ae.shell` | `ae.shell.headless.svg_effects a_filter_too_costly_for_its_area_runs_at_lower_resolution` | Rect-only SVG stays on the ae-runtime legacy rect filter path, which only accepts a single feFlood/feDiffuseLighting primitive; the feConvolveMatrix chain reports unsupported_svg_elements > 0 (ae-layout filter graph is not reached). |
| `ae.shell` | `ae.shell.headless.svg_effects a_filtered_group_filters_its_images_and_nested_filters` | Rect-only <g filter> graph stays on the ae-runtime legacy path (only single-primitive rect filters are handled; images and feColorMatrix are unsupported), so unsupported_svg_elements > 0. |
| `ae.shell` | `ae.shell.headless.svg_effects a_long_chain_of_references_is_drawn_to_its_end` | Blood ae-runtime legacy rect path does not resolve a 2000-deep <use> chain of rects (unsupported_svg_elements > 0); the ae-layout vector <use> expansion is not entered without a non-rect graphic or SMIL. |
| `ae.shell` | `ae.shell.headless.svg_effects a_translucent_dashed_stroke_cut_into_pieces_paints_once` | Blood ae-layout/ae-paint dashed path flattening for the 8000x100 101-subpath translucent grid exceeds the 180 s test timeout. |
| `ae.shell` | `ae.shell.headless.svg_effects an_illustrator_style_export_draws_every_layer` | Blood ae-runtime legacy rect path lacks use-in-clipPath, gradient fills with multi-primitive filters, and mask composition (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects an_invalid_filter_value_is_not_a_declaration` | Blood ae-runtime legacy rect path ignores invalid CSS filter declarations differently from the reference (pixel mismatch on the filter: alpha(opacity=50) / url(#f) + blur(2) groups). |
| `ae.shell` | `ae.shell.headless.svg_effects clip_and_mask_both_apply_after_the_filter` | Blood ae-runtime legacy rect path does not implement mask plus filter composition (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects css_filter_functions_apply_to_svg_groups` | Blood ae-runtime legacy rect path does not apply CSS filter functions (invert/opacity/drop-shadow/blur) to SVG groups; pixel assertions fail. |
| `ae.shell` | `ae.shell.headless.svg_effects css_transforms_apply_in_standalone_svg_images` | Standalone SVG images decoded from a data: URL do not apply CSS transforms in Blood's image/SVG decode path; pixel sample at the translated rect fails. |
| `ae.shell` | `ae.shell.headless.svg_effects css_transforms_apply_inside_clip_paths_and_use_content` | Blood ae-runtime legacy rect path rejects CSS transforms on clipPath contents and <use> targets (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects css_transforms_place_svg_content_about_their_origin` | Blood ae-runtime legacy rect path rejects CSS transform/translate/transform-box declarations on rects and groups (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects dash_lengths_far_below_a_pixel_keep_their_coverage` | Blood ae-layout/ae-paint vector dashed path handling for 1e-300/1e300 dasharray and dashoffset values exceeds the 180 s test timeout. |
| `ae.shell` | `ae.shell.headless.svg_effects dashes_on_a_path_that_runs_far_outside_the_viewport_stay_in_phase` | Blood ae-layout vector path dashing for M-2e9..2e9 with dasharray 10 10 expands the full segment range and exceeds the 180 s test timeout. |
| `ae.shell` | `ae.shell.headless.svg_effects deeply_nested_effects_and_masks_are_drawn` | Blood ae-layout/ae-paint vector walk over 2000 nested effect/clip groups and 300 nested masks exceeds the 60 s test timeout (superlinear effect traversal). |
| `ae.shell` | `ae.shell.headless.svg_effects dilating_by_more_than_the_region_fills_it` | Blood ae-runtime legacy rect path does not implement feMorphology (only feFlood/feDiffuseLighting), so the rect is not dilated to fill the 780x580 filter region. |
| `ae.shell` | `ae.shell.headless.svg_effects element_opacity_applies_to_the_filter_result` | Blood ae-runtime legacy rect filter path does not compose element/group opacity with the filter result at the expected pixel values (pixel assertion mismatch). |
| `ae.shell` | `ae.shell.headless.svg_effects eroding_treats_the_outside_of_the_region_as_transparent` | Blood ae-runtime legacy rect path does not implement feMorphology (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects every_filtered_card_of_a_long_document_is_drawn` | Blood ae-runtime legacy rect path does not implement feOffset filters (unsupported_svg_elements > 0); the ae-layout filter graph is not reached for rect-only SVG. |
| `ae.shell` | `ae.shell.headless.svg_effects fe_image_draws_image_and_element_references` | Blood ae-runtime legacy rect path does not implement feImage (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects fe_offset_shifts_the_source_graphic_inside_the_filter_region` | Blood ae-runtime legacy rect path only handles feFlood/feDiffuseLighting, so the feOffset filter is unsupported (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects filtered_svg_group_projects_through_a_3d_transform` | Blood ae-paint does not project the filtered SVG group through perspective/rotateY (green projected pixels <= 100; filter and 3D context composition gap). |
| `ae.shell` | `ae.shell.headless.svg_effects filters_run_at_the_resolution_they_are_shown_at` | Blood RenderOptions has no device_scale field (HiDPI output cannot be requested), and rect-only feOffset filters are unsupported by the ae-runtime legacy rect path. |
| `ae.shell` | `ae.shell.headless.svg_effects hidden_shapes_still_size_and_run_a_filter` | Blood ae-runtime legacy rect path does not implement visibility:hidden interacting with filters; pixel expectations fail. |
| `ae.shell` | `ae.shell.headless.svg_effects image_orientation_none_shows_the_stored_arrangement` | Blood ae-runtime legacy SVG path does not handle <image> elements/image-orientation inside inline SVG (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects luminance_masks_weigh_images_and_auto_image_sizes_reach_filters` | Blood ae-runtime legacy rect path lacks luminance mask weighting and feColorMatrix over SVG images (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects output_past_the_budget_is_left_out_without_failing_the_page` | Blood ae-layout vector walk for 20,000 <use> expansions and 4,000-point dashed paths exceeds the 60 s test timeout (budget truncation path is much slower than the reference). |
| `ae.shell` | `ae.shell.headless.svg_effects smil_syncbase_begin_waits_for_the_other_animation` | Blood ae-runtime smil_parse_time_ms only parses duration clock values; event-value begin="a.end" is rejected, so the second animation is skipped and the rect stays red instead of green. |
| `ae.shell` | `ae.shell.headless.svg_effects stroke_dasharray_splits_a_line_into_butt_capped_dashes` | Blood ae-layout/ae-paint vector line dash output differs from the exact CSS reference RGBA bytes (dash boundary coverage/cap pixel mismatch). |
| `ae.shell` | `ae.shell.headless.svg_effects svg_var_fill_substitutes_custom_properties_and_active_mask_skips_unmasked_paint` | Var fill paints correctly, but the masked rect-only SVG goes through the ae-runtime legacy path which reports mask as unsupported_svg_elements (1 != 0). |
| `ae.shell` | `ae.shell.headless.svg_effects text_is_transformed_clipped_masked_and_filtered_by_its_glyphs` | Blood ae-runtime legacy text path does not support clipPath/mask/filter/transform on text glyphs (unsupported_svg_elements > 0). |
| `ae.shell` | `ae.shell.headless.svg_effects thousands_of_dashes_draw_in_pieces` | Blood ae-layout/ae-paint vector dashed paths for 400 round-capped lines and a 600,000px dashed line exceed the 180 s test timeout. |
| `ae.shell` | `ae.shell.headless.svg_effects use_applies_the_transform_and_effects_of_its_target` | Blood ae-runtime legacy rect path rejects <use> targets with transforms/clips (unsupported_svg_elements > 0; vector walk handles them). |
| `ae.shell` | `ae.shell.headless.svg_effects visibility_hidden_skips_painting_until_a_child_restores_it` | Blood ae-runtime legacy rect path ignores visibility:hidden and paints the hidden red rect; pixel assertion fails. |
| `ae.shell` | `ae.shell.headless.svg_effects zero_length_dashes_draw_their_caps` | Blood ae-layout/ae-paint vector path does not draw square caps for zero-length dashes (stroke-dasharray="0 25") at the expected x positions. |
| `ae.shell` | `ae.shell.headless.svg_scopes css_transforms_place_shapes_and_an_invalid_root_transform_is_counted` | Blood ae-runtime legacy rect path rejects CSS transform on the rect and clipPath transform and counts the invalid root transform separately, so unsupported_svg_elements differs from the expected 1 (the ae-layout vector transform pipeline is not used for rect-only SVG). |
| `ae.shell` | `ae.shell.headless.svg_scopes supported_svg_transforms_position_and_scale_shapes` | Blood ae-runtime keeps rect-only inline SVG on the legacy rect path because svg_vector_has_graphic only detects path/line/circle/ellipse/polyline/polygon; that path rejects transform attributes and CSS transforms and reports unsupported_svg_elements > 0 (ae-layout vector walk supports them). |
| `ae.shell` | `ae.shell.headless.svg_scopes zero_and_nonzero_css_transforms_both_place_their_groups` | Blood ae-runtime legacy rect path does not apply CSS transforms to rect/g and reports unsupported_svg_elements > 0 (vector collector is only entered for non-rect graphics or SMIL). |
| `ae.shell` | `ae.shell.headless.svg_smil smil_animates_outer_svg_transform_beyond_its_box` | Outer <svg> SMIL translate beyond the 20px box is clipped to the original viewport; the animated render differs from the shifted CSS box reference. |
| `ae.shell` | `ae.shell.headless.svg_smil smil_animates_root_svg_size_in_headless_render` | Blood ae-page outer SVG box sizing ignores SMIL width overrides; the animated root stays 20px wide instead of resizing to 40px and repainting 100% width content. |
| `ae.shell` | `ae.shell.headless.svg_smil smil_animates_text_fill` | Blood ae-runtime applies SMIL overrides only in the vector collector, which rejects <text> subtrees; the legacy text path counts <animate> as unsupported_svg_elements and leaves the text red instead of green. |
| `ae.shell` | `ae.shell.headless.svg_smil smil_animates_text_opacity_and_visibility` | Blood ae-runtime SMIL sampling skips <text> subtrees (legacy text path counts <animate> unsupported), so animated opacity on text is not applied. |
| `ae.shell` | `ae.shell.headless.svg_smil smil_identity_transform_keeps_css_translate_longhand` | SMIL identity transform on the outer <svg> does not cancel the static transform property while keeping translate longhand on the outer box; pixel mismatch in ae-page/runtime outer SVG transform handling. |
| `ae.shell` | `ae.shell.headless.svg_smil smil_identity_transform_overrides_static_root_transform` | SMIL transform overrides on the outer <svg> are not applied to the outer layout/paint box; the static root CSS translate(10px) still shifts the animated render (pixel mismatch). |
| `ae.shell` | `ae.shell.headless.svg_smil smil_rotates_the_outer_svg_box_like_the_static_attribute` | Blood ae-runtime Viewport.draw rejects a root <svg transform="rotate(90)"> attribute as unsupported_svg_elements > 0 (is_viewport guard), so the static reference render fails the unsupported==0 assertion. |
| `ae.shell` | `ae.shell.headless.svg_smil smil_transform_respects_css_transform_origin` | Blood ae-layout vector walk reports unsupported_svg_elements > 0 for the SMIL-transformed rect carrying CSS transform-origin (svg_local_transform/transform_origin_offset refuses the declaration set), failing the unsupported==0 assertion. |
| `ae.storage` | `ae.storage.kv.crash wal crash recovery 100k points` | 100,000 crash points gate; run with --release -- --ignored |
| `ae.storage` | `ae.storage.kv.scaling commit cost 1mib vs 1gib within 10 percent` | writes a 1 GiB database; run with --release -- --ignored |
| `ae.style` | `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` | relative scoped selectors gain :scope specificity in ae-css desugaring |

All skips are excluded from picked/passed totals. `ae-page` accounts for 16
skipped declarations (15 dependency-gated tests plus the manual golden helper),
`ae-shell-headless` for 58 skipped declarations (57 documented 80d dependency
blockers plus the manual golden helper), `ae-storage-kv` for 2 upstream
`#[ignore]` heavy gates, `ae-render-tree` for 2 timing harnesses, `ae-style`
for 1 WPT relative-specificity skip, and `ae-gpu` for the Linux-only Vulkan
test.

## Fuzz targets

The `fuzz` package (`blood-engine/fuzz/`, workspace member `fuzz`) ports all
62 upstream libFuzzer targets at `80d9660b` and adds 26 Blood-only targets:
`jit_diff` and 25 extended parser/codec/network targets (`codec_image_decode`,
`codec_exif_meta`, `codec_bmp_ico_cmyk_gainmap`, `css_selector_match`,
`css_shape_parse`, `extensions_manifest_match`, `idl_parse_validate_generate`,
`ipc_v6_codec`, `net_dns_decode`, `net_http1_h2_decode`,
`net_mime_cookie_decode`, `net_ocsp_crl_decode`, `net_proxy_decode`,
`net_quic_h3_decode`, `net_tls_ct_crlite_ech`, `net_tls_x509_decode`,
`pdf_extract`, `pdf_filter_chain`, `pdf_render_parse`, `regex_linear_heavy`,
`storage_idb_wire`, `text_color_tables`, `text_font_linebreak`,
`text_woff_colrv1`, and `webdriver_http_bidi_parse`). It contains **262 tests
total**: 88 seeded targets (one `(seed: u64, mut t: std.Tape)` test per target,
86 total-decoder targets plus `jit_diff`'s tape-driven expression generator)
and 174 deterministic non-seeded tests, with all 82 upstream seed files copied
under `fuzz/seeds/` across 42 target seed directories. `fuzz/registry.json`
and `fuzz/check_coverage.py` validate the 56 crates/88 targets mapping. See
[`../fuzz/README.md`](../fuzz/README.md) for the complete target-to-entry-point
table and URL structural invariants.

```sh
blood check fuzz
blood test fuzz
blood test fuzz --fuzz 8
blood test fuzz -k "css_parse taped totality" --fuzz 8
```

`--fuzz N|Ns` runs a VM candidate search (`N`) or timed search (`Ns`) over tests
that take a seed/tape; it requires the VM engine (the default). The workspace
suite (`blood test`) includes the deterministic `fuzz` tests; the explicit
`--fuzz` run exercises all 88 seeded targets for 8 cases each and skips the 174
non-seeded tests. The `fuzz` manifest keeps `ae-testing` in `test_deps` and
places `ipc_schema_decode.blood` in its `Test` batch so `ae-testing`'s
program-root capability rules stay satisfied while the IPC target still calls
`ae.testing.ipc_fuzz.mutate_valid_frame_structured`.

## Test conventions

- **Placement.** Small crates and modules put `test "..."` blocks directly in
  the `.blood` source file (mirroring Rust `#[cfg(test)]`); larger suites use
  `*_tests.blood` siblings. Test-only shared helpers live in `test_support.blood`
  (for example `ae-a11y`, `ae-layout`) or at the bottom of the test file.
- **Namespace.** Every `.blood` file starts with `namespace <package namespace>`
  (for `ae-testing` submodules use `ae.testing.<module>`; `fuzz` files share
  `namespace fuzz`). Tests inherit the file's namespace; the runner reports
  qualified names such as `ae.render.tree.tests ...`.
- **Titles.** Use a unique, descriptive `test "..."` title. Ported tests keep
  the Rust test's intent and, where practical, its name; adapted tests state
  why they differ in a comment or in the package `PORT_STATUS.md`.
- **Assertions and failures.** Use `assert` expressions and `?` to propagate
  `fails`/`Result` values inside test blocks. Blood tests report failures
  without panicking across FFI boundaries.
- **Skips.** Annotate with `@skip("reason")` immediately above the test. Do not
  use skips to hide missing functionality; record the gap in `PORT_STATUS.md`
  or the test comment. Unported tests are documented as gaps, not turned into
  no-op passing tests.
- **Services.** Tests that touch filesystem, network, clock, randomness, or
  environment wrap their body in a service provider, for example:

  ```blood
  test "workspace root walks up to the ledger marker" {
      provide { std.sys.MemFs } {
          // ...
      }
  }
  ```

  Filesystem tests use `std.sys.MemFs` or `provide { std.sys.Host } { ... }`;
  live loopback tests provide `std.sys.Net`, `std.sys.Clock`, `std.sys.Dns`,
  and `std.sys.Threads` as needed. The public headless render entry points
  (`render_html`, `render_xhtml`, `render_url`, `render_live_document*`) now
  require `std.sys.Threads` for bounded worker-thread prefetch; callers and
  tests provide `std.sys.Threads.Live` (and `cli.headless.main` needs both
  `std.sys.Random` and `std.sys.Threads`). Native `ae-gpu` tests/programs require an
  `allow_ffi: true` root and `provide { ae.gpu.MetalFfi, ae.gpu.VulkanFfi }`;
  workspace manifests grant `allow_ffi: true` on `ae-gpu` in `ae-raster`,
  `ae-compositor`, `ae-webgpu`, and `ae-paint`, and on `ae-gpu`/`ae-raster`/
  `ae-compositor`/`ae-paint` in `ae-shell`, whose test/`main` roots provide
  both `MetalFfi` and `VulkanFfi`. Opt-in `ae-sandbox` Linux enforcement
  (`LinuxSandboxFfi`),
  `ae-net` macOS Keychain (`KeychainFfi`), and `ae-text` CoreText
  (`CoreTextFfi`) require the caller to add the matching capability/provide
  row; the committed workspace tests exercise only the pure/stub paths for
  those opt-in bridges.
- **Seeded/tape tests.** `(seed: u64)` runs seeds 0–7; `(seed: u64, mut t:
  std.Tape)` draws from the tape and supports `--fuzz`/`--replay`/shrinking.
  Keep tape-based tests deterministic and bounded.
- **Adapted tests.** Where the arena VM, missing host retention, or trait-object
  limits prevent asserting Rust's exact JS result, tests assert host-level
  equivalents, direct compiler/leaf invariants, or parity with actual Tier 0
  `Realm.eval` behavior. Inputs are not silently changed. A test that asserts
  an old arena-VM gap can become stale when `ae-js-vm` improves; after any
  `ae-js-vm` change run the **whole** `blood test` suite and update the
  observed expectations (see [PORTING.md](PORTING.md#updating-adapted-tests)).
- **Determinism.** Tests avoid host-clock, scheduler, and thread-order
  dependence; `ae-testing` runners execute deterministically in input order
  with no OS thread pools. Timing-grid tests are `@skip` unless explicitly run
  for measurement.

## Fixtures and test data

Blood tests are self-contained. They never require an untracked `.corpora/`
checkout (which worktrees do not have); corpus slices are either embedded in
`.blood` data files or committed under package `testdata/` directories.

| Package | Vendored fixtures / embedded corpora |
| --- | --- |
| `ae-style` | `crates/ae-style/testdata/wpt/css/css-cascade/` and `crates/ae-style/testdata/wpt/css/selectors/` (WPT cascade and selector cases) |
| `ae-testing` | `testdata/wpt-dom/`, `testdata/wpt-dom-external/`, `testdata/wpt-wasm/`, `testdata/wpt/css/selectors/`, `testdata/idlharness/`, `testdata/receipt-v2/`, `testdata/replay-corpus/` (curated DOM/WASM/selector/idlharness/receipt/replay fixtures) |
| `ae-shell-headless` | `testdata/pages/` HTML fixtures, `testdata/golden/` PNG goldens, `testdata/codec/` image samples, `testdata/fonts/` Ahem-metric face + CSS, `testdata/color-profile/swap.icc` synthetic ICC fixture, and `testdata/wpt/` vendored selection/filters reftest fixtures and common scripts |
| `ae-css` | `testdata/css-syntax/` WPT CSS Syntax slices |
| `ae-encoding` | `testdata/encoding/` html5lib slices and `testdata/wpt_encoding/` (encodings.js/single-byte-decoder.js for the 3,889-row WPT runner); tables/vectors from `encoding_rs` 0.8.44 |
| `ae-a11y` | `accname_wpt_data.blood` and `wpt_a11y_corpus_data.blood` (143 embedded WPT a11y rows) |
| `ae-net` | `testdata/wpt/mimesniff/mime-types/` MIME type slice |
| `ae-text` | `testdata/fonts/` generated OpenType/CFF/CFF2/GSUB/GPOS/Variation fixture fonts plus inline outline bytes |
| `ae-ipc-schema` | generated/v5/vest codec fixtures under `testdata/` |

Other large data sets are embedded directly as generated `.blood` constants or
inline test-corpora arrays:

- `ae-url`: `idna_data.blood` and `nfc_data.blood` (Unicode 18.0),
  `psl_data.blood` (latest PSL, 10,637 rules), full WPT corpora in
  `idna_corpus_tests.blood` (2,675 IdnaTestV2 rows),
  `urltestdata_corpus_tests.blood` (976 rows),
  `percent_encoding_corpus_tests.blood`, and `toascii_corpus_tests.blood` (93
  embedded rows).
- `ae-regex`: `unicode_data.blood`, `unicode17.blood`, emoji sequences
  (Unicode 17 property data).
- `ae-text`: `unicode_data.blood` (Unicode 18.0 case/grapheme tables), builtin
  font tables, and `testdata/fonts/`.
- `ae-encoding`: `encoding_data.blood` (encoding_rs 0.8.44 derived WHATWG
  tables for single-byte, Big5, Shift_JIS, EUC-JP, GBK/gb18030, EUC-KR, and
  ISO-2022-JP).
- `ae-js-vm`: `intl/cldr49/data.blood`, `native.blood`/`native_stdlib.blood`.
- `ae-a11y`: `accname_wpt_data.blood`.
- `ae-net`: `hpack_huffman_table.blood`, `hpack_static_table.blood`,
  `h3_qpack_static.blood`, `wpt_fetch_rows.blood`, and
  `test_tls_fixture_ext.blood` X.509/TLS test fixtures.
- `ae-codec`: generated/embedded PNG/GIF/WebP/JPEG fixtures built in tests
  (including 16-bit/Adam7 PNG and animated WebP/GIF coverage); no external
  files are read.

Guidelines for fixtures:

- Keep fixtures committed inside the package that uses them; path constants
  should be relative to `blood-engine/` (for example
  `crates/ae-style/testdata/...`).
- Prefer small, curated slices that exercise the ported behavior; do not make
  tests depend on external downloads, `/tmp` state, or `.corpora`. Full
  embedded corpora (URL/IDNA) are committed as `.blood` data.
- Keep upstream notices/licenses with copied fixtures; the
  [`THIRD_PARTY.md`](../THIRD_PARTY.md) records third-party data and WPT/
  html5lib terms.
- Goldens are byte comparisons where behavior matches. T95 made `ae-raster`
  match Rust fractional-edge coverage, so the `ae-shell-headless`
  `inline.png`, `block.png`, and `flex-grid.png` goldens are byte-exact; the
  T97 golden tests assert exact byte equality.
- T97 vendored the WPT selection-highlight and filters-under-opacity reftest
  fixtures under `ae-shell-headless/testdata/wpt/` so those cases run without an
  untracked `.corpora` checkout.

## Lint status

`blood lint --json` currently reports **0 errors** and **2,056 findings**:
183 warnings and 1,873 advice entries on current main at this snapshot (T149–T243).
Exit status is 1 because findings exist. This is measurable debt from the parity
wave; check/test remain green and no lint config disables were added.

| Rule | Severity | Count | Notes |
| --- | --- | ---: | --- |
| `needless_clone` | advice (1 warning) | 1,602 | Value-semantics clones in ports |
| `unwired_export` | warning | 131 | Public test/fuzz/harness/CLI exports |
| `shadowed_param` | advice | 76 | Nested parameter names |
| `unmarked_copy` | advice | 76 | Public copyable API shape |
| `bool_param_flag` | advice | 37 | Public bool-parameter API shape |
| `redundant_self_copy` | warning | 23 | Mechanical self-copy |
| `manual_for_else` | advice | 22 | Loop/else style |
| `clone_in_loop` | warning | 22 | Mechanical clone cleanup |
| `unused_needs` | advice | 18 | Service rows |
| `large_copy_struct` | advice | 17 | Public API shape |
| `swappable_str_params` | advice | 8 | Public API shape |
| `clone_then_clear` | advice | 6 | Mechanical clone cleanup |
| `unused_fails` | advice | 5 | Failure sets |
| `while_push_grow` | advice | 4 | Mechanical loop cleanup |
| `silent_catch` | warning | 4 | Catch handling |
| `empty_catch_swallow` | warning | 2 | Catch handling |
| `redundant_overflow_wrap` | advice | 2 | Wrapping arithmetic annotation |
| `needless_get_cloned` | advice | 1 | Mechanical clone cleanup |

By tier: correctness 137, style 242, perf 1,677. By package: `ae-shell` 332,
`ae-testing` 261, `ae-page` 211, `ae-storage` 181, `fuzz` 146, `ae-js-vm` 142,
`ae-layout` 134, `ae-style` 114, `ae-paint` 95, `ae-ipc-schema` 85, `ae-text`
82, `ae-embed` 76, `ae-css` 62, `ae-kernel` 33, `ae-shell-headless` 30,
`ae-specgen` 19, `ae-net` 15, `ae-codegen` 12, `ae-runtime` 7, `ae-jit` 5,
`ae-appkit` 3, `ae-extensions` 2, `ae-js-bytecode` 2, `ae-sandbox` 2, and
single findings in `ae-dom`, `ae-js-syntax`, `ae-raster`, `ae-renderer`,
`ae-wasm`. `ae-pdf` and many others are at 0.

Notes:

- There is no `blood-lint.json` configuration in the workspace. Blood supports
  an optional `blood-lint.json` with `allow`, `affine`, `lexicon`, and
  `cache_keys` settings; adding one is a policy change, not part of routine
  porting.
- `blood lint --fix` exists but was not applied wholesale. Cleanup remains a
  focused per-package effort, non-test source first, leaving generated data
  tables, adapted test harnesses, and test blocks alone unless a change is
  behavior-neutral.
- `blood lint` findings do not fail `blood check` or `blood test`. Still re-run
  `blood lint <changed package>` after edits and avoid introducing new errors
  in non-test source. This snapshot was refreshed in T244 after T243.

## Documentation links

Release checks verify that every relative Markdown link and heading anchor in
`blood-engine/README.md`, `blood-engine/CHANGELOG.md`,
`blood-engine/fuzz/README.md`, and `blood-engine/docs/*.md` resolves; the
current tree has 238 Markdown links and 28 anchors and the local checker
reports 0 broken relative links or anchors (absolute upstream links are
checked by format/shape, not fetched).
The link checker is a small local/temporary script and is not committed; run
it before hand-off and fix any broken path or renamed heading (for example
anchor links into [TESTING.md](#lint-status) or [PARITY.md](PARITY.md)). The
`xtask status` audit also checks relative paths in `docs/STATUS.md` and
`README.md`, workspace membership, and package-attached numeric test-count
claims against non-skipped source `test "..."` declarations (currently 6,150
non-skipped declarations; the macOS full run picks 6,149 because the
Linux-only Vulkan test is skipped on macOS). Also confirm [CRATE_MAP.md](CRATE_MAP.md) lists all
61 entries: 56 crates plus `xtask`, `bindings`, `devtools-ui`, `fuzz`, and
`cli`. The
upstream Aux Engine repository's
[`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md)
links to this Blood Engine edition.

## Verification checklist

Before handing off a change:

1. `blood check` from `blood-engine/` (whole workspace).
2. `blood check crates/<changed-crate>` and `blood test crates/<changed-crate>`
   for fast iteration.
3. `blood test` for the whole workspace — required after `ae-js-vm` or shared
   package changes because adapted tests are sensitive to VM behavior.
4. `blood test fuzz --fuzz 8` when touching decoders/parsers, `fuzz`,
   `ae-js-vm`, or `ae-jit` behavior used by the JIT differential harness.
5. `blood lint` (or scoped `blood lint crates/<changed-crate>`): confirm 0
   errors and no unexpected new violations.
6. Update the relevant `PORT_STATUS.md`, `docs/STATUS.md`, `docs/PARITY.md`,
   `docs/CRATE_MAP.md`, `README.md` numbers, and `CHANGELOG.md` as needed; run
   the Markdown link/anchor check and the `xtask status` audits; follow
   [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) for a release snapshot.

The Rust reference verification (`cargo xtask verify`) is separate and is not
part of Blood Engine's check/test commands. The Blood `xtask` package mirrors the
Rust CLI/tests but shells out to Cargo/Node for Rust gates; see
[BUILDING.md](BUILDING.md#what-about-xtask).

## Related documents

- [STATUS.md](STATUS.md) — recorded results and coverage.
- [PARITY.md](PARITY.md) — known gaps and why some tests are adapted/omitted.
- [PORTING.md](PORTING.md) — adding/adapting tests while porting.
- [BUILDING.md](BUILDING.md) — toolchain setup and commands.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release verification flow.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target details.
