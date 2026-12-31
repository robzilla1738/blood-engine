# Status

This page records the current state of **Blood Engine 0.1.0** (`blood-engine/`),
the standalone Blood 0.0.26 edition of Aux Engine. **Parity target: Aux
Engine commit `80d9660b` (Dec 24, 2026).** The port started from the Dec 14
commit `47e5ce48`; 730 upstream commits followed. The 80d9660b parity wave
merged on current main covers T149–T243 and ports a substantial subset, but
this is a **parity port in progress, not full 80d9660b parity**; exact
remaining gaps are documented per crate in `PORT_STATUS.md` files and
[PARITY.md](PARITY.md). For the crate-by-crate mapping see
[CRATE_MAP.md](CRATE_MAP.md). The Rust reference's own status is separate:
[`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md).

## Verification snapshot

Taken on **2026-12-30** on **Darwin arm64 (macOS)** with Blood **0.0.26**
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) in worktree
`worktrees/T244/blood-engine` on branch `sg/T244` from current `main` at
`f5100bac9` (merge T243; includes T149–T243). No Rust files were modified or
built for these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test --timeout 180` | `ok listed=0 picked=6150 executed=4031 passed=6150 failed=0 skipped=80 refused=0 cached=2119` |
| `blood test fuzz --fuzz 8` | `ok listed=0 picked=88 executed=88 passed=88 failed=0 skipped=174 refused=0` — 88 seeded targets × 8 cases; 174 non-seeded tests skipped in fuzz mode |
| `blood lint --json` | Exit 1 because findings exist: `count=2057 errors=0 warnings=183 advice=1874` |
| `blood run xtask -- status` | Status audit passed: 0 violations (workspace membership, relative links, package-attached numeric claims) |
| Markdown link/anchor checker | 0 broken relative links/anchors over `README.md`, `CHANGELOG.md`, `docs/*.md`, `fuzz/README.md` |

A warm test cache can report fewer executed tests and a cache count; picked,
passed, failed, and skipped counts are meaningful. Per-package non-skipped
source declarations: `ae-a11y` 179, `ae-agent` 14, `ae-appkit` 16, `ae-audio`
30, `ae-base` 5, `ae-codec` 109, `ae-codegen` 61, `ae-compositor` 15, `ae-css`
336, `ae-devtools` 20, `ae-dom` 198, `ae-embed` 100, `ae-embed-ffi` 17,
`ae-encoding` 68, `ae-extensions` 27, `ae-gc` 79, `ae-gpu` 54 (53
macOS-runnable + 1 Linux-only), `ae-html` 46, `ae-idl` 6, `ae-ipc` 28,
`ae-ipc-schema` 58, `ae-jit` 257, `ae-jit-masm` 2, `ae-js-bytecode` 12,
`ae-js-syntax` 32, `ae-js-vm` 277, `ae-kernel` 36, `ae-layout` 572, `ae-net`
489, `ae-page` 107, `ae-paint` 165, `ae-pdf` 47, `ae-raster` 88, `ae-regex`
60, `ae-render-tree` 35, `ae-renderer` 20, `ae-runtime` 256, `ae-sandbox` 30,
`ae-shader` 19, `ae-shell` 144, `ae-shell-headless` 243, `ae-specgen` 8,
`ae-storage` 92, `ae-storage-kv` 32 (2 upstream heavy gates skipped; 34 local
declarations), `ae-style` 330 (1 WPT skip; 331 declarations), `ae-testing` 369,
`ae-text` 253, `ae-url` 72, `ae-wasm` 173, `ae-webgpu` 12, `ae-webidl` 3,
`ae-webnn` 12, `ae-webrtc` 15, `ae-workers` 12, `ae-xml` 32, `ae-xslt` 69,
`fuzz` 262, `xtask` 22, `bindings` 19, `devtools-ui` 7, `cli` 0; total **6,151
non-skipped source declarations** and **79 `@skip` declarations** (6,230
declarations). Scoped queries include transitive dependency tests (for example
`blood test crates/ae-testing` reports 369 picked / 369 passed / 0 skipped).
`ae-page` has 16 `@skip` declarations (15 dependency gaps plus the manual
golden helper), `ae-shell-headless` has 58 `@skip` declarations (57 documented
80d dependency blockers plus the manual golden helper), and `ae-render-tree`
has 2 timing-skip declarations; see the skip list below.

Fresh Docker **Ubuntu 24.04 arm64** (native arm64, Blood 0.0.26 linux-arm64)
full `blood test` on the final tree passed **6,105 picked / 6,105 passed /
0 failed / 125 skipped / 0 refused** (`blood check` ok); see
[CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md) for the Linux fixlog
(cross-signed root selection and macOS-only test gating). The Linux-only
`ae.gpu.live linux vulkan portable device computes via wgsl spirv` test passed
on lavapipe inside that container; T138/T141 aarch64 Docker
seccomp/Landlock probes passed. Earlier live x86_64 Ubuntu 24.04 evidence
(pre-wave) was 4,542 passed / 0 failed / 37 macOS-only skips / 0 refused. No
physical GPU was exercised, non-coherent memory paths were not forced, and
many live Linux features remain unverified.

### Intentional/document gaps skips (80)

`blood test` reports 80 skipped tests on macOS arm64: 79 `@skip` declarations
plus the Linux-only `ae-gpu` live Vulkan test skipped by target OS. They are
recorded skips, not failures, and are excluded from passed totals.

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

### Lint status

`blood lint --json` reports **0 errors** and **2,057 findings** (183 warnings,
1,874 advice; correctness 137, style 242, perf 1,677) on current main at this
snapshot. Exit status is 1 because findings exist. `unwired_export` (131
warnings) covers public test/fuzz/harness exports and public CLI wrappers; the
large mechanical advice groups are `needless_clone` (1,602, including 1
warning), `unmarked_copy` (76), `shadowed_param` (76), `bool_param_flag` (37),
`redundant_self_copy` (23), `manual_for_else` (22), `clone_in_loop` (22),
`unused_needs` (18), `large_copy_struct` (17), `swappable_str_params` (8),
`clone_then_clear` (6), `unused_fails` (5), `while_push_grow` (4),
`silent_catch` (4), `empty_catch_swallow` (2), `redundant_overflow_wrap` (2),
`needless_get_cloned` (1). Per package: `ae-shell` 332, `ae-testing` 261,
`ae-page` 211, `ae-storage` 181, `fuzz` 146, `ae-js-vm` 142, `ae-layout` 134,
`ae-style` 114, `ae-paint` 95, `ae-ipc-schema` 85, `ae-text` 82, `ae-embed`
76, `ae-css` 62, `ae-kernel` 33, `ae-shell-headless` 30, `ae-specgen` 19,
`ae-net` 15, `ae-codegen` 12, `ae-runtime` 7, `ae-jit` 5, `ae-appkit` 3,
`ae-extensions` 2, `ae-js-bytecode` 2, `ae-sandbox` 2, and single findings in
`ae-dom`, `ae-js-syntax`, `ae-raster`, `ae-renderer`, `ae-wasm`.
`ae-appkit` and `ae-sandbox` warnings include the C bridge-facing style debt;
lint debt is documented, not blocking check/test. See
[TESTING.md](TESTING.md#lint-status).

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 56 | 56/56 Blood packages exist (54 pre-80d + `ae-idl`, `ae-page`) |
| Complete port scope | 55 | Public API/module coverage and ported tests pass (with documented reference/Blood gaps and limits; not full 80d9660b parity) |
| Partial crates | 1 | `ae-js-vm` — arena interpreter (277 tests) with T149/T153/T161/T183/T192/T214/T229/T237 slices; remaining gaps in `crates/ae-js-vm/PORT_STATUS.md` |
| Ancillary packages | 5 | `xtask` (22 tests), `bindings` (19 tests), `devtools-ui` (7 tests), `fuzz` (262 tests; 88 seeded targets, 82 seed files), and `cli` (0 tests; thin root CLI wrapper for `ae-shell-headless`) |
| Packages with `PORT_STATUS.md` | 52 | Listed below; `ae-base`, `ae-jit-masm`, `ae-js-syntax`, and `ae-render-tree` record limits in module comments/docs |

"Complete" means the Blood package covers the Rust crate's modules, public API
shape, and ported test suite with documented Blood adaptations and remaining
gaps. It does not mean the whole engine matches browsers, full 80d9660b parity,
or erases reference-scope limits.

### Complete crates (55)

`ae-a11y`, `ae-agent`, `ae-appkit`, `ae-audio`, `ae-base`, `ae-codec`,
`ae-codegen`, `ae-compositor`, `ae-css`, `ae-devtools`, `ae-dom`, `ae-embed`,
`ae-embed-ffi`, `ae-encoding`, `ae-extensions`, `ae-gc`, `ae-gpu`, `ae-html`,
`ae-idl`, `ae-ipc`, `ae-ipc-schema`, `ae-jit`, `ae-jit-masm`,
`ae-js-bytecode`, `ae-js-syntax`, `ae-kernel`, `ae-layout`, `ae-net`,
`ae-page`, `ae-paint`, `ae-pdf`, `ae-raster`, `ae-regex`, `ae-render-tree`,
`ae-renderer`, `ae-runtime`, `ae-sandbox`, `ae-shader`, `ae-shell`,
`ae-shell-headless`, `ae-specgen`, `ae-storage`, `ae-storage-kv`, `ae-style`,
`ae-testing`, `ae-text`, `ae-url`, `ae-wasm`, `ae-webgpu`, `ae-webidl`,
`ae-webnn`, `ae-webrtc`, `ae-workers`, `ae-xml`, `ae-xslt`.

Several have honest limits that do not reduce port scope but matter for users:

- **`ae-js-vm` (partial, 277 tests):** arena interpreter with `JsValue`/`Vec`
  arenas, WebAssembly JS API, broad WebCrypto, Intl/Temporal subset, modules/
  source-phase/ShadowRealm, Worker/WebSocket interfaces, streams/fetch objects,
  DOM platform with XPath/XSLTProcessor/HTML extras/IndexedDB JS, mark-and-sweep
  reclamation (T153), T214/T229 scroll state/APIs/events, and T237 Test262
  tier0 fixes (9-suite CI scope 1,328/1,328). Remaining gaps are itemized in
  [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate) and
  `crates/ae-js-vm/PORT_STATUS.md` (same-evaluation layout reads, smooth scroll/
  scrollend/scrollbar painting, VM animation fallback, glyph-coverage FontCheck,
  limited pseudo-element CSSOM, cooperative in-process Workers, host-driven
  WebSocket, reaction/IDB race corners, XPath/HTML streaming extras, stateful
  host traits, deterministic CSPRNG/Intl, metadata-only JIT hooks, Test262
  tiers 1–3/full corpus unmeasured beyond recorded tests).
- **`ae-net` (489 tests):** clean-room TLS 1.3/X.509/OCSP/CRL, protected QUIC,
  HTTP/3/QPACK, DoH/DoT/DoQ, proxies, HTTP/2 pool, polled NetworkService,
  NET-08 privacy/cache/cookies/206, NET-12 typed cert errors/CT/CRLite/session
  store/ECH/client certs, T203 two-tier disk cache/LRU/SWR/cookie
  persistence/multipart 206, T215 stale-if-error/bounded SWR drain+telemetry/
  disk index digests/partial persistence, and T228 Brotli Content-Encoding.
  Honest gaps: crypto/TLS/QUIC unaudited; external interop limited to loopback
  OpenSSL 3.6.3 TLS 1.3/HTTP/1.1; default `client_config` structural-only; no
  non-macOS keychain/default keychain unverified; snapshot revocation with
  explicit fetch/refresh helpers; compact QUIC/QPACK (no full RFC 9002 pacing;
  static push-promise paths); no PAC evaluation; Basic-only HTTP/HTTPS proxy
  auth (SOCKS5 no-auth/userpass); no MASQUE/CONNECT-UDP/H3-over-proxy; no
  system resolver/DNSSEC/TSIG/EDNS policy; same-transport retry only; no
  autonomous background SWR thread; all tests loopback.
- **`ae-gpu` (54 tests: 53 macOS-runnable + 1 Linux-only):** portable `Device`
  routes Metal to native macOS arm64 (`metal_bridge.c` 2,462 lines) and Vulkan
  to native Linux 1.3 (`vulkan_bridge.c` 2,302 lines) with no silent software
  fallback; T188 adds live macOS IOSurface shared surfaces and `MTLSharedEvent`
  timeline fences; T235 adds the R20a GPU raster core (retained target, 12 AOT
  pipelines, strip/glyph/compute passes, live Metal tests); T238 adds unsnapped
  quad integration. Earlier T138/T141 lavapipe compute verified on x86_64
  Ubuntu 24.04 and aarch64 Docker; Linux was not re-run after
  T207/T188/T235/T238. No physical GPU, non-coherent paths, async fence waits,
  or cross-process surface handoff verified; persistent GPU glyph-atlas upload
  caching absent; HAL graphics/texture/render-pass entries remain typed
  milestone errors.
- **`ae-shell-headless` (243 active tests, 58 skipped declarations, 301
  declarations):** CLI/render/serve, loaders, PNG, phase trace/tiers/probe/
  tolerant layout (T191), WebDriver backend/CLI/loopback server (T204), 100
  top-sites gate, seeded HTTPS integration, T236 unskips/navigation wrappers,
  T240 71 ported upstream tests/`SharedSubresourceCache`/stylesheet URL bases.
  14 upstream shell-headless tests remain unported (1 dynamic-stylesheet
  `network_page` case, 6 `network_prefetch` module-graph cases, 7
  `progressive_loading` async-reactor cases); 58 skipped declarations are 57
  precise blockers plus the manual golden helper (listed above).
- **`ae-page` (107 active tests, 16 skipped declarations, 123 declarations):**
  new 80d9660b crate (render/load/paint/layout/frames/settle/progressive/color
  glyph v0/phase trace); T212 adds the full color-glyph provider, T231 SVG
  runtime/image integration, T234 WOFF1/WOFF2 loading through `ae.text`
  decoders, T239 closes 10 dependency skips. Remaining 15 dependency skips are
  12 async/streaming `ae-net`/`ae-runtime` fetch-host/reactor tests plus 3
  `ae-js-vm`/`ae-runtime` gaps (Path2D, readyState transitions, numeric Window
  named access); additional non-skipped behavior gaps are in
  `crates/ae-page/PORT_STATUS.md`.
- **`ae-codec` (109 tests), `ae-text` (253 tests), `ae-pdf` (47 tests):** see
  the clean-room summary and [PARITY.md](PARITY.md#clean-room-code-data-and-codecs).
  `ae-codec` includes full RFC 7932 Brotli (T210, wired to HTTP br/WOFF2 in
  T228), BMP/ICO/CMYK JPEG/gain maps/scaling/unified animation; `ae-text`
  includes COLRv1 variation deltas/clip2/PaintGlyph2, EBDT/CBDT bitmaps,
  WOFF1/2 (T228/T234), packed shaping and R14 helpers; `ae-pdf` includes
  display-list/software rendering, image XObjects/inline images, clipping,
  shadings/patterns, CMaps/Type0/encodings, DCT/CCITT.
- **Other 80d deltas:** `ae-a11y` (179 tests) AAM/WPT corpus; `ae-audio` (30)
  OfflineAudioContext; `ae-webnn` (12) rank-8 broadcasting; `ae-webrtc` (15)
  state machines; `ae-webgpu` (12) limits/validators; `ae-compositor` (15)
  pacer/layer tree; `ae-gc` (79) moving/remembered/write barriers/deferred
  compaction; `ae-storage` (92) IndexedDB server/proto/wire/service bridge +
  T232 IDB batch round trip; `ae-storage-kv` (32 tests, 2 skipped heavy gates)
  durable B+tree v2/WAL/blobs/checkpoints; `ae-testing` (369 tests) receipt v2/
  replay/WPT server/perf_lab/js_micro/reftest/IDL cache/startup/Test262 VM/
  T207 R03+sandbox renderer tests/T242 Test262 VM expectations; `ae-devtools`
  (20) WebDriver Classic/BiDi protocol and transports; `ae-embed` (100) host
  contract v2/v3/navigation/storage adapters/database thread/broker + T224
  tick_detailed/CSS animations/SPA/history/dynamic scripts/script tiers;
  `ae-embed-ffi` (17) C ABI + contract exports; `ae-shell` (144) WebDriver
  backend/broker/PresentBuffer live patches/perf-lab/retained scene cache/chrome
  pages + T213/T233/T241 deltas; `ae-kernel` (36) v6 hardening/BrowserKernel/
  DecoderService/frame model/T211 ring book/T232 storage channel/T241 shared
  kernel; `ae-renderer` (20) T211 v6 page routing/ring publication/decoder
  sandbox handshake; `ae-ipc` (28) T211 SHM ring/descriptor models; `ae-ipc-schema`
  (58) T223 full typed v6 messages/domain bridge/codecs; `ae-sandbox` (30)
  per-role profiles/scoped policy; `ae-idl` (6) interface compiler/parser/
  validator/codegens/CLI; `ae-codegen` (61) T218 full assemblers/emulators/CFG
  IR/compiler/stack maps/deopt; `ae-dom` (198) T217/T225 DOM deltas; `ae-jit`
  (257) T227 script tier/region deltas/deopt tests; `ae-js-bytecode` (12) `Op`
  `Copy`; `ae-regex` (60) linear engine; `ae-url` (72) URLSearchParams;
  `ae-encoding` (68) 3,889 WPT rows + ISO-8859-8 fix; `ae-css` (336)/
  `ae-style` (330) webref registry/honest `CSS.supports`/shapes/parser/
  font-text/T219 wiring; `ae-layout` (572)/`ae-paint` (165)/`ae-raster` (88)
  R13–R20a/T214/T229/T231/T238/T239 slices; `ae-runtime` (256)
  T173/T202/T214/T229/T231/T239 deltas; `ae-html` (46)/`ae-xml` (32)/
  `ae-webidl` (3)/`ae-workers` (12) T221 deltas; `ae-xslt` (69) T226 deltas;
  `ae-shader` (19) T141/T177/T220 fixes.
- **Fuzz package:** 262 tests across 88 seeded targets (all 62 upstream
  libFuzzer targets plus 26 Blood-only targets: `jit_diff` and 25 extended
  parser/codec/network targets) with 82 upstream seed files across 42 target
  seed directories and 174 deterministic non-seeded tests. `blood test fuzz
  --fuzz 8` runs the 88 seeded targets for 8 cases each and skips 174
  non-seeded tests. See [`../fuzz/README.md`](../fuzz/README.md).
- **`ae-appkit`/`ae-sandbox`/`ae-gpu`/`ae-net`/`ae-text`/`ae-embed-ffi` FFI
  bridges:** opt-in native C shims (`appkit_bridge.c` 510 lines,
  `sandbox_bridge.c` 1,185 lines, `metal_bridge.c` 2,462 lines,
  `vulkan_bridge.c` 2,302 lines, `keychain_bridge.c` 683 lines,
  `coretext_bridge.c` 365 lines). See [SECURITY.md](SECURITY.md).

## How status is tracked

1. **Code, tests, and manifests are authoritative.** `package.blood` records
   package membership, dependencies, and FFI; `*.blood` files hold source and
   tests. A status claim must be backed by a passing scoped or workspace test.
2. **52 packages carry `PORT_STATUS.md`** with module maps, deliberate
   adaptations, and dependency gaps: `ae-a11y`, `ae-agent`, `ae-appkit`,
   `ae-audio`, `ae-codec`, `ae-codegen`, `ae-compositor`, `ae-css`,
   `ae-devtools`, `ae-dom`, `ae-embed`, `ae-embed-ffi`, `ae-encoding`,
   `ae-extensions`, `ae-gc`, `ae-gpu`, `ae-html`, `ae-idl`, `ae-ipc`,
   `ae-ipc-schema`, `ae-jit`, `ae-js-bytecode`, `ae-js-vm`, `ae-kernel`,
   `ae-layout`, `ae-net`, `ae-page`, `ae-paint`, `ae-pdf`, `ae-raster`,
   `ae-regex`, `ae-renderer`, `ae-runtime`, `ae-sandbox`, `ae-shader`,
   `ae-shell`, `ae-shell-headless`, `ae-specgen`, `ae-storage`,
   `ae-storage-kv`, `ae-style`, `ae-testing`, `ae-text`, `ae-url`, `ae-wasm`,
   `ae-webgpu`, `ae-webidl`, `ae-webnn`, `ae-webrtc`, `ae-workers`, `ae-xml`,
   and `ae-xslt`. Four crates without one (`ae-base`, `ae-jit-masm`,
   `ae-js-syntax`, `ae-render-tree`) record limits in module comments and this
   documentation set.
3. **Docs mirror those files.** [CRATE_MAP.md](CRATE_MAP.md) maps each crate
   and status (61 entries); [PARITY.md](PARITY.md) details gaps by area;
   [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md) records Test262/WPT
   evidence; this page records the latest verification snapshot and coverage
   totals; [CHANGELOG.md](../CHANGELOG.md) records releases/parity waves;
   [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) defines the release flow;
   [`../fuzz/README.md`](../fuzz/README.md) maps fuzz targets.
4. **Status vocabulary:** *Complete* (ported API/module/test scope with notes,
   not full 80d parity), *Partial* (material unimplemented portion: currently
   only `ae-js-vm`), and the ancillary packages (complete). Reference-scope
   limits and remaining parity gaps are kept as notes rather than hidden.
5. **Updating status:** when a gap closes or behavior changes, update the
   relevant `PORT_STATUS.md`/source comment, this page's snapshot, the affected
   rows in [CRATE_MAP.md](CRATE_MAP.md)/[PARITY.md](PARITY.md), `README.md`
   numbers, and [CHANGELOG.md](../CHANGELOG.md). Re-run `blood check` and the
   whole workspace `blood test` after `ae-js-vm` changes; run
   `blood test fuzz --fuzz 8` after fuzz/decoder/VM/JIT changes; run
   `blood run xtask -- status` and the Markdown link/anchor checker after
   documentation edits. This page was refreshed in T244 after the T243 wave;
   keep the pending-gap list current as remaining blockers close.

## Related documents

- [ARCHITECTURE.md](ARCHITECTURE.md) — pipeline and Blood adaptations.
- [PARITY.md](PARITY.md) — honest gap detail per crate/area.
- [CRATE_MAP.md](CRATE_MAP.md) — all 56 crates and five ancillary packages (61 entries).
- [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md) — Test262/WPT records.
- [TESTING.md](TESTING.md) — commands, fuzz runs, skips, fixtures, lint status.
- [SECURITY.md](SECURITY.md) — experimental security posture.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release identity and checks.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target mapping and invariants.
- [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) — Rust reference status.
- [`README.md`](https://github.com/robzilla1738/aux-engine/blob/main/README.md) — upstream Rust reference overview.
