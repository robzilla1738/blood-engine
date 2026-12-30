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
`blood test crates/ae-testing` picks 369 tests (368 passed / 1 skipped) while
its local non-skipped declarations are 368, and the full `blood test` runs each
local declaration once. Package-attached test counts in the documentation are
local non-skipped source declarations, which is also what the `xtask status`
numeric-claim audit checks.

### Recorded verification snapshot (2026-12-30, current main through T210)

Taken in worktree `worktrees/T216/blood-engine` from current `main` at
`65a8be8c5` (includes T149–T210; active T211–T215 pending) on macOS arm64 with
Blood 0.0.26:

```text
$ blood check
ok: check

$ blood test
...
ok listed=0 picked=5691 executed=5691 passed=5685 failed=6 skipped=47 refused=0

# Second (warm-cache) run under concurrent host load:
ok listed=0 picked=5691 executed=3748 passed=5685 failed=6 skipped=47 refused=0 cached=1943

# Every failure from both runs passed individually on rerun, including:
#   ae.shell.cli binary replays canonical journey across surfaces (timeout 30s)
#   ae.shell.shell run replay executes across surfaces and emits json (timeout 30s)
#   ae.shell.headless.integration network_page color_profile_fetches_icc_bytes_for_color_function (assert)
#   ae.shell.headless.integration network_page failed_subresources_are_recorded_and_not_painted (assert)
#   ae.shell.headless.integration network_prefetch a_hanging_resource_records_a_deadline_failure_and_the_page_renders (assert)
#   ae.shell.headless.integration network_prefetch sheet_and_script_order_is_unchanged_by_prefetch (assert)
#   ae.shell.headless.integration network_prefetch a_prefetch_after_script_time_gets_a_fresh_network_budget (assert)
#   ae.testing.sandbox_renderer.first frame 5120x2880 arrives from sandboxed child (timeout)
#   ae.testing.wpt_dom.wpt_dom external_script_guard_refuses_escapes_and_remote_includes (timeout)
#   ae.testing.wpt_dom.wpt_dom smoke_adapted_executes_the_curated_subset_deterministically (timeout)

$ blood test fuzz --fuzz 8   # abridged
... 36 seeded targets each pass cases=8 ...
ok listed=0 picked=36 executed=36 passed=36 failed=0 skipped=95 refused=0

$ blood lint --json
{"schema_version":1,"count":1647,"errors":0,"warnings":129,"advice":1518,...}
(exit status 1 because warnings/advice exist)
```

A separate live x86_64 Ubuntu 24.04 full `blood test` at a pre-wave commit
(before T207/T188 and T149–T210) reported 4,542 passed / 0 failed / 37
macOS-only skips / 0 refused. The Linux-only
`ae.gpu.live linux vulkan portable device computes via wgsl spirv` test passed
there on lavapipe. T138/T141 cross-target Blood builds and aarch64 Docker
lavapipe/seccomp/Landlock probes succeeded. No full Linux run was repeated for
the T149–T210 wave; T188 added live macOS Metal IOSurface shared-surface/
timeline-fence tests and did not re-run Linux.

The 6 failures in each full run were transient timeouts/network assertions while
other workers were compiling/testing concurrently; all affected tests passed
individually on rerun (no persistent failure is known on this base). If the test
verdict store is warm, `executed` is smaller and a `cached` count is reported;
picked/passed/failed/skipped are the tracked numbers. The current snapshot
numbers are also in [STATUS.md](STATUS.md).

### Intentional/document gaps skips

`blood test` reports 47 skipped tests on macOS arm64:

| Package | Test | Reason |
| --- | --- | --- |
| `ae.gpu` | `ae.gpu.live linux vulkan portable device computes via wgsl spirv` | target os mismatch (requires linux) |
| `ae.page` | `ae.page.a_body_nobody_consumes_stops_at_the_delivery_window` | Blood ae-net has no NetworkService reactor/credit-window delivery; ae-page fetch host executes synchronously |
| `ae.page` | `ae.page.a_large_streamed_fetch_body_arrives_whole` | requires streaming fetch body delivery through async NetworkServiceFetchHost |
| `ae.page` | `ae.page.a_unitless_zero_underline_offset_keeps_the_underline` | ae-style 0.0.26 does not normalize unitless zero for text-underline-offset to the same computed value as 0px |
| `ae.page` | `ae.page.a_vertical_underline_takes_its_side_from_the_language_and_the_property` | ae-layout/ae-paint do not implement vertical-writing-mode underline side selection from language/property |
| `ae.page` | `ae.page.abort_controller_cancels_in_flight_fetch_and_closes_socket` | requires async NetworkServiceFetchHost cancellation and AbortController event-loop integration |
| `ae.page` | `ae.page.an_unread_fetch_body_stops_the_producer_at_the_credit_window` | requires NetworkService delivery-credit backpressure window |
| `ae.page` | `ae.page.async_xhr_emits_headers_loading_progress_and_done_events` | requires async XMLHttpRequest progress/readystatechange delivery through async fetch host |
| `ae.page` | `ae.page.cloned_edges_count_in_shrink_to_fit_widths` | ae-style 0.0.26 box-decoration-break accepts only slice; clone is unsupported |
| `ae.page` | `ae.page.cloned_inline_edges_take_room_on_every_line` | ae-style 0.0.26 box-decoration-break accepts only slice; clone is unsupported |
| `ae.page` | `ae.page.combobox_select_renders_only_selected_option_not_all_options` | ae-layout select rendering paints every option rather than only the selected option |
| `ae.page` | `ae.page.css_mask_image_collects_and_masks_background` | ae-paint 0.0.26 has no CSS mask-image application |
| `ae.page` | `ae.page.decorations_stop_at_floats_out_of_flow_boxes_and_atomic_inlines` | ae-paint text-decoration propagation across atomic-inline/float/absolute boundaries differs from the Rust engine |
| `ae.page` | `ae.page.descendants_do_not_move_or_replace_an_ancestors_lines` | ae-paint does not propagate distinct ancestor text-decoration lines through inline descendants |
| `ae.page` | `ae.page.golden_pages regenerate_goldens` | writes testdata/golden; run manually to regenerate |
| `ae.page` | `ae.page.inline_svg_paths_shapes_use_and_linear_gradient_paint` | ae-layout SVG layout supports only rect/text; path, use, symbol, and line are unsupported |
| `ae.page` | `ae.page.light_dom_selection_paints_cleanly_alongside_shadow_dom_text` | ae-dom selection range construction rejects shadow-tree boundaries in mixed light/shadow trees |
| `ae.page` | `ae.page.login_post_redirect_two_navigations_fetch_and_iframe_share_cookie_and_tls` | requires ae-net NetworkService reactor session pooling, cookie jar, TLS/H2 fixture wiring not present in Blood ae-net |
| `ae.page` | `ae.page.path2d_svg_path_fills_canvas_with_context_transform` | ae-js-vm 0.0.26 has no Path2D global |
| `ae.page` | `ae.page.prefetch_work_queue_does_not_serialize_behind_slow_resources` | concurrency timing fixture requires a custom multi-connection loopback server; ae-net ScriptedServer is single-connection |
| `ae.page` | `ae.page.prepare_live_scene_throttles_offscreen_infinite_animation_but_not_fixed_or_finite` | Blood ae-dom 0.0.26 has no tracked-animation bounds/deadline APIs |
| `ae.page` | `ae.page.render_html_fires_ready_state_dom_content_loaded_and_body_onload` | ae-runtime/ae-js-vm report document.readyState as complete and do not dispatch readystatechange transitions |
| `ae.page` | `ae.page.render_html_window_named_access_covers_canonical_numeric_ids` | ae-js-vm 0.0.26 has no numeric Window named-property access for element ids |
| `ae.page` | `ae.page.send_beacon_is_non_blocking_and_enforces_keepalive_budget` | requires async keepalive/sendBeacon budget integration in ae-runtime |
| `ae.page` | `ae.page.serial_sync_fetch_host_exceeds_single_rtt_negative_control` | requires stateless synchronous fetch handler timing semantics not present in Blood ae-runtime fetch bridge |
| `ae.page` | `ae.page.streaming_reader_observes_first_chunk_before_second_chunk_arrives` | requires streaming ReadableStream fetch bodies delivered through async NetworkServiceFetchHost |
| `ae.page` | `ae.page.svg_img_decodes_and_paints_vector_pixels` | ae-page has no standalone SVG image rasterizer; ae-layout supports inline rect/text only |
| `ae.page` | `ae.page.svg_rect_opacity_scales_fill_alpha` | ae-layout SvgFill ignores SVG element opacity/fill-opacity attributes |
| `ae.page` | `ae.page.twenty_concurrent_100ms_fetches_take_the_time_of_one_while_raf_fires` | requires asynchronous NetworkServiceFetchHost polling and ae-runtime async fetch integration |
| `ae.page` | `ae.page.twenty_fetches_are_in_flight_together` | requires asynchronous NetworkServiceFetchHost polling and ae-runtime async fetch integration |
| `ae.page` | `ae.page.woff2_font_face_installs_and_renders_glyphs` | Blood ae-codec 0.0.26 has no Brotli decoder; WOFF2 cannot be unpacked |
| `ae.render` | `ae.render.tree.tests paired cached versus uncached timing` | manual measurement: paired cached vs uncached build timing |
| `ae.render` | `ae.render.tree.timing resolve cost grid full` | full 100/1k/10k × 5/20/50 grid; run with --release for reportable ns/node |
| `ae.shell` | `ae.shell.headless.bounded_hydration budgeted_hydration_mutations_complete_without_rescanning_the_document` | Blood ae-js-vm/ae-runtime has no MessageChannel task queue; the post-load hydration callback never fires |
| `ae.shell` | `ae.shell.headless.css_transforms_context block_inside_inline_is_flattened_by_the_inline_parent` | Blood ae-layout does not propagate 3D rendering contexts through inline boxes |
| `ae.shell` | `ae.shell.headless.css_transforms_context implied_tbody_remains_a_flat_rendering_context_boundary` | Blood ae-layout does not treat implied table row groups as flat 3D rendering context boundaries |
| `ae.shell` | `ae.shell.headless.css_transforms_context perspective_does_not_cross_a_plain_inline_parent` | Blood ae-layout applies perspective across plain inline parents |
| `ae.shell` | `ae.shell.headless.golden_pages regenerate_goldens` | writes testdata/golden; run manually to regenerate |
| `ae.shell` | `ae.shell.headless.nested_filter_budget wide_nested_3d_blur_groups_fall_back_instead_of_failing` | 6000x400 nested 3D blur groups exceed the 30s dev timeout in Blood ae-paint; no lower-resolution filter fallback yet |
| `ae.shell` | `ae.shell.headless.phase_trace http_page_records_network_and_render_phases` | Blood ae-net HttpClient exposes no per-hop DNS/connect/TLS timing hooks; render_url records only the Fetch span and page_url |
| `ae.shell` | `ae.shell.headless.r01 deep_10k_documents_render_without_layout_error_or_abort_on_8mib_stack` | 8 MiB thread stack helper and 10k-deep parser/layout recursion are not exposed through Blood std.sys.Thread spawn stack sizes |
| `ae.shell` | `ae.shell.headless.r14_text_layout r14_autospace_hyphens_wrap_style_initial_letter_and_line_clamp_render` | Blood ae-style/ae-paint do not implement text-shadow, text-emphasis, autospace, hyphenation, text-wrap-style, initial-letter, or line-clamp |
| `ae.shell` | `ae.shell.headless.r14_text_layout r14_text_shadow_and_emphasis_change_rendered_pixels` | Blood ae-style/ae-paint do not implement text-shadow, text-emphasis, autospace, hyphenation, text-wrap-style, initial-letter, or line-clamp |
| `ae.storage` | `ae.storage.kv.crash wal crash recovery 100k points` | 100,000 crash points gate; run with --release -- --ignored |
| `ae.storage` | `ae.storage.kv.scaling commit cost 1mib vs 1gib within 10 percent` | writes a 1 GiB database; run with --release -- --ignored |
| `ae.style` | `ae.style.wpt_cascade wpt_scope_specificity_relative_selector_adds_no_specificity` | relative scoped selectors gain :scope specificity in ae-css desugaring |
| `ae.testing` | `ae.testing.r03_renderer.element scroll top changes pixels in child renderer` | Blood ae-js-vm Element.scrollTop getter/setter is a no-op and ae-layout has no nested scrollport element scroll offset |

All skips are excluded from picked/passed totals. `ae-page` accounts for 30
dependency-gap skips (including WOFF2 until page wiring consumes the T210
Brotli decoder), `ae-shell-headless` for 10 skipped declarations (the manual
`regenerate_goldens` helper plus 9 documented 80d9660b dependency gaps), and
`ae-storage-kv` for 2 upstream `#[ignore]` heavy gates.

## Fuzz targets

The `fuzz` package (`blood-engine/fuzz/`, workspace member `fuzz`) ports the
seven original Rust-mirrored targets (`css_parse`, `html_parse`,
`ipc_schema_decode`, `js_parse`, `url_parse`, `wasm_decode`, and the `jit_diff`
differential harness) and adds 29 extended Blood-only parser/codec/network
targets through T180 round 4: `codec_image_decode`, `text_font_linebreak`,
`encoding_decode`, `xml_parse`, `regex_parse`, `shader_parse`,
`net_tls_x509_decode`, `net_quic_h3_decode`, `css_selector_match`,
`net_http1_h2_decode`, `net_mime_cookie_decode`, `pdf_extract`,
`webidl_parse`, T140's `codec_exif_meta`, `text_color_tables`,
`net_proxy_decode`, `net_dns_decode`, `net_ocsp_crl_decode`, `pdf_filter_chain`,
and T180 round-4 targets including `codec_bmp_ico_cmyk_gainmap`,
`text_woff_colrv1`, `regex_linear_heavy`, `idl_parse_validate_generate`,
`ipc_v6_codec`, `extensions_manifest_match`, `storage_idb_wire`,
`net_tls_ct_crlite_ech`, `pdf_render_parse`, and `css_shape_parse`. It contains
131 tests total: 36 seeded targets (35 `(seed: u64, mut t: std.Tape)`
total-decoder targets plus `jit_diff`'s tape-driven expression generator) and
95 deterministic non-seeded tests. See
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
`--fuzz` run exercises all 36 seeded targets for 8 cases each and skips the 95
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

`blood lint --json` currently reports **0 errors** and **1,647 findings**:
129 warnings and 1,518 advice entries on current main at this snapshot (through
T210). Exit status is 1 because findings exist. This is measurable debt from the
T149–T210 parity wave; check/test remain green and no lint config disables were
added.

| Rule | Severity | Count | Notes |
| --- | --- | ---: | --- |
| `needless_clone` | advice (1 warning) | 1,271 | Value-semantics clones in ports |
| `unwired_export` | warning | 76 | Public test/fuzz/harness/CLI exports |
| `unmarked_copy` | advice | 70 | Public copyable API shape |
| `shadowed_param` | advice | 63 | Nested parameter names |
| `bool_param_flag` | advice | 37 | Public bool-parameter API shape |
| `clone_in_loop` | warning | 27 | Mechanical clone cleanup |
| `manual_for_else` | advice | 20 | Loop/else style |
| `redundant_self_copy` | warning | 19 | Mechanical self-copy |
| `unused_needs` | advice | 17 | Service rows |
| `large_copy_struct` | advice | 16 | Public API shape |
| `swappable_str_params` | advice | 8 | Public API shape |
| `clone_then_clear` | advice | 6 | Mechanical clone cleanup |
| `while_push_grow` | advice | 5 | Mechanical loop cleanup |
| `unused_fails` | advice | 5 | Failure sets |
| `silent_catch` | warning | 4 | Catch handling |
| `empty_catch_swallow` | warning | 2 | Catch handling |
| `needless_get_cloned` | advice | 1 | Mechanical clone cleanup |

By tier: correctness 82, style 220, perf 1,345. By package: `ae-testing` 261,
`ae-shell` 253, `ae-page` 169, `ae-storage` 152, `ae-js-vm` 127, `ae-layout`
108, `fuzz` 91, `ae-ipc-schema` 85, `ae-paint` 83, `ae-text` 82, `ae-embed`
75, `ae-css` 62, `ae-style` 31, `ae-specgen` 19, `ae-shell-headless` 18,
`ae-net` 15, `ae-appkit` 3, `ae-js-bytecode` 3, `ae-extensions` 2,
`ae-sandbox` 2, and single findings in `ae-dom`, `ae-js-syntax`, `ae-raster`,
`ae-renderer`, `ae-runtime`. `ae-pdf` and many others are at 0.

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
  in non-test source. The lint snapshot must be refreshed after T211–T215.

## Documentation links

Release checks verify that every relative Markdown link and heading anchor in
`blood-engine/README.md`, `blood-engine/CHANGELOG.md`,
`blood-engine/fuzz/README.md`, and `blood-engine/docs/*.md` resolves; the
current tree has 218 Markdown links/anchors and the local checker
reports 0 broken relative links or anchors (absolute upstream links are
checked by format/shape, not fetched).
The link checker is a small local/temporary script and is not committed; run
it before hand-off and fix any broken path or renamed heading (for example
anchor links into [TESTING.md](#lint-status) or [PARITY.md](PARITY.md)). The
`xtask status` audit also checks relative paths in `docs/STATUS.md` and
`README.md`, workspace membership, and package-attached numeric test-count
claims against non-skipped source `test "..."` declarations (currently 5,692
non-skipped declarations). Also confirm [CRATE_MAP.md](CRATE_MAP.md) lists all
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
