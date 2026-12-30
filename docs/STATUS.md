# Status

This page records the current state of **Blood Engine 0.1.0** (`blood-engine/`),
the standalone Blood 0.0.26 edition of Aux Engine. **Parity target: Aux
Engine commit `80d9660b` (Dec 24, 2026).** The port started from the Dec 14
commit `47e5ce48`; 730 upstream commits followed. The 80d9660b parity wave
merged on current main covers T149–T210 and ports a substantial subset, but
this is **not full 80d9660b parity**; active workers T211–T215 are still
pending. For per-crate gaps see [PARITY.md](PARITY.md); for the crate-by-crate
mapping see [CRATE_MAP.md](CRATE_MAP.md). The Rust reference's own status is
separate: [`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md).

## Verification snapshot

Taken on **2026-12-30** on **Darwin arm64 (macOS)** with Blood **0.0.26**
(`blood 0.0.26 (#26b18274, store vintage #33f2e756)`) in worktree
`worktrees/T216/blood-engine` from current `main` at `65a8be8c5` (merge
T210; includes T149–T210, excludes active T211–T215). No Rust files were
modified or built for these checks.

| Command (run from `blood-engine/`) | Result |
| --- | --- |
| `blood check` | `ok: check` (whole workspace) |
| `blood test` | `ok listed=0 picked=5691 executed=5691 passed=5685 failed=6 skipped=47 refused=0` (6 transient timeouts/network assertions under concurrent host load; all passed individually on rerun; second full run also `passed=5685 failed=6 skipped=47 cached=1943` with all affected tests passing individually) |
| `blood test fuzz --fuzz 8` | picked=36 executed=36 passed=36 failed=0 skipped=95 refused=0 — 36 seeded targets × 8 cases; 95 non-seeded tests skipped in fuzz mode |
| `blood lint --json` | Exit 1 because findings exist: `count=1647 errors=0 warnings=129 advice=1518` |
| `blood run xtask -- status` | Status audit passed: 0 violations (workspace membership, relative links, package-attached numeric claims) |
| Markdown link/anchor checker | 0 broken relative links/anchors over `README.md`, `CHANGELOG.md`, `docs/*.md`, `fuzz/README.md` |

A warm test cache can report fewer executed tests and a cache count; picked,
passed, failed, and skipped counts are meaningful. Per-package non-skipped
source declarations: `ae-a11y` 179, `ae-agent` 14, `ae-appkit` 16, `ae-audio`
30, `ae-base` 5, `ae-codec` 108, `ae-codegen` 49, `ae-compositor` 15,
`ae-css` 335, `ae-devtools` 20, `ae-dom` 163, `ae-embed` 87, `ae-embed-ffi`
14, `ae-encoding` 68, `ae-extensions` 27, `ae-gc` 79, `ae-gpu` 44 (43
macOS-runnable + 1 Linux-only), `ae-html` 45, `ae-idl` 6, `ae-ipc` 21,
`ae-ipc-schema` 51, `ae-jit` 236, `ae-jit-masm` 2, `ae-js-bytecode` 12,
`ae-js-syntax` 32, `ae-js-vm` 264, `ae-kernel` 28, `ae-layout` 569, `ae-net`
479, `ae-page` 82, `ae-paint` 158, `ae-pdf` 47, `ae-raster` 72, `ae-regex`
60, `ae-render-tree` 35, `ae-renderer` 13, `ae-runtime` 248, `ae-sandbox` 30,
`ae-shader` 16, `ae-shell` 116, `ae-shell-headless` 212, `ae-specgen` 8,
`ae-storage` 90, `ae-storage-kv` 32 (2 upstream heavy gates skipped; 34 local
declarations), `ae-style` 297, `ae-testing` 368, `ae-text` 247, `ae-url` 72,
`ae-wasm` 173, `ae-webgpu` 12, `ae-webidl` 2, `ae-webnn` 12, `ae-webrtc` 15,
`ae-workers` 8, `ae-xml` 30, `ae-xslt` 60, `fuzz` 131, `xtask` 22, `bindings`
19, `devtools-ui` 7, `cli` 0; total 5,692 non-skipped declarations. Scoped
queries include transitive dependency tests (for example
`blood test crates/ae-testing` reports 369 picked / 368 passed / 1 skipped).
The `ae-page` package has 30 `@skip` declarations (29 dependency gaps plus the manual golden helper) and
`ae-shell-headless` has 10 skipped declarations; see the skip list below.

A separate live **x86_64 Ubuntu 24.04** run of the full `blood test` at a
pre-wave commit (before T207/T188 and the T149–T210 wave) reported **4,542
passed / 0 failed / 37 macOS-only skips / 0 refused**. The Linux-only
`ae.gpu.live linux vulkan portable device computes via wgsl spirv` test passed
there on lavapipe; T138/T141 cross-target Blood builds and aarch64 Docker
lavapipe/seccomp/Landlock probes succeeded. No full Linux run was repeated for
the T149–T210 wave; T188 added live macOS Metal IOSurface shared-surface and
`MTLSharedEvent` timeline-fence tests and did not re-run Linux. No physical GPU
was exercised, non-coherent memory paths were not forced, and many live Linux
features remain unverified.

### Intentional/document gaps skips (47)

`blood test` reports 47 skipped tests on macOS arm64. They are recorded
skips, not failures, and are excluded from picked/passed totals. The separate
6 failed cases in the full run were transient timeouts/network assertions under
concurrent worker load; each affected test passed on isolated rerun (see
[TESTING.md](TESTING.md#recorded-verification-snapshot-2026-12-30-current-main-through-t210)).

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

### Lint status

`blood lint --json` reports **0 errors** and **1,647 findings** (129 warnings,
1,518 advice; correctness 82, style 220, perf 1,345) on current main at this
snapshot. Exit status is 1 because findings exist. `unwired_export` (76
warnings) covers public test/fuzz/harness exports and public CLI wrappers;
the large mechanical advice groups are `needless_clone` (1,271),
`unmarked_copy` (70), `shadowed_param` (63), `bool_param_flag` (37),
`clone_in_loop` (27), `manual_for_else` (20), `redundant_self_copy` (19),
`unused_needs` (17), `large_copy_struct` (16), `swappable_str_params` (8),
`clone_then_clear` (6), `while_push_grow` (5), `unused_fails` (5),
`silent_catch` (4), `empty_catch_swallow` (2), `needless_get_cloned` (1).
Per package: `ae-testing` 261, `ae-shell` 253, `ae-page` 169, `ae-storage`
152, `ae-js-vm` 127, `ae-layout` 108, `fuzz` 91, `ae-ipc-schema` 85,
`ae-paint` 83, `ae-text` 82, `ae-embed` 75, `ae-css` 62, `ae-style` 31,
`ae-specgen` 19, `ae-shell-headless` 18, `ae-net` 15, `ae-appkit` 3,
`ae-js-bytecode` 3, `ae-extensions` 2, `ae-sandbox` 2, and single findings in
`ae-dom`, `ae-js-syntax`, `ae-raster`, `ae-renderer`, `ae-runtime`.
`ae-appkit` and `ae-sandbox` warnings include the C bridge-facing style debt;
lint debt is documented, not blocking check/test. See
[TESTING.md](TESTING.md#lint-status).

## Coverage

| Scope | Count | Status |
| --- | ---: | --- |
| Rust workspace crates mirrored | 56 | 56/56 Blood packages exist (54 pre-80d + `ae-idl`, `ae-page`) |
| Complete crates | 55 | Public API/module coverage and ported tests pass (with documented reference/Blood limits) |
| Partial crates | 1 | `ae-js-vm` — arena interpreter (264 tests) with T149/T153/T161/T183/T192 slices; remaining gaps in `crates/ae-js-vm/PORT_STATUS.md` |
| Ancillary packages | 5 | `xtask` (22 tests), `bindings` (19 tests), `devtools-ui` (7 tests), `fuzz` (131 tests; 36 seeded targets), and `cli` (0 tests; thin root CLI wrapper for `ae-shell-headless`) |
| Packages with `PORT_STATUS.md` | 48 | Listed below; the other 8 record limits in module comments |

"Complete" means the Blood package covers the Rust crate's modules, public API
shape, and ported test suite with documented Blood adaptations. It does not
mean the whole engine matches browsers, full 80d9660b parity, or erases
reference-scope limits.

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

- **`ae-js-vm` (partial, 264 tests):** arena interpreter with `JsValue`/`Vec`
  arenas, WebAssembly JS API, broad WebCrypto, Intl/Temporal subset, modules/
  source-phase/ShadowRealm, Worker/WebSocket interfaces, streams/fetch objects,
  DOM platform with XPath/XSLTProcessor/HTML extras/IndexedDB JS, mark-and-sweep
  reclamation (T153), and stack/Array Map Test262 fixes (T161). Remaining gaps
  are itemized in [PARITY.md](PARITY.md#ae-js-vm-the-partial-crate) and
  `crates/ae-js-vm/PORT_STATUS.md` (same-evaluation layout reads, VM animation
  fallback, glyph-coverage FontCheck, limited pseudo-element CSSOM, cooperative
  in-process Workers, host-driven WebSocket, reaction/IDB race corners,
  XPath/HTML streaming extras, stateful host traits, deterministic CSPRNG/Intl,
  metadata-only JIT hooks).
- **`ae-net` (479 tests):** clean-room TLS 1.3/X.509/OCSP/CRL, protected QUIC,
  HTTP/3/QPACK, DoH/DoT/DoQ, proxies, HTTP/2 pool, polled NetworkService,
  NET-08 privacy/cache/cookies/206, NET-12 typed cert errors/CT/CRLite/session
  store/ECH/client certs, and T203 two-tier disk cache/LRU/SWR/cookie
  persistence/multipart 206. Honest gaps: crypto/TLS/QUIC unaudited; external
  interop limited to loopback OpenSSL 3.6.3 TLS 1.3/HTTP/1.1; default
  `client_config` structural-only; no non-macOS keychain/default keychain
  unverified; snapshot revocation with explicit fetch/refresh helpers; compact
  QUIC/QPACK (no full RFC 9002 pacing; static push-promise paths); no PAC
  evaluation; Basic-only HTTP/HTTPS proxy auth (SOCKS5 no-auth/userpass); no
  MASQUE/CONNECT-UDP/H3-over-proxy; no system resolver/DNSSEC/TSIG/EDNS policy;
  same-transport retry only; all tests loopback. Active T215 work pending.
- **`ae-gpu` (44 tests: 43 macOS-runnable + 1 Linux-only):** portable `Device`
  routes Metal to native macOS arm64 (`metal_bridge.c` 2,462 lines) and Vulkan
  to native Linux 1.3 (`vulkan_bridge.c` 2,302 lines) with no silent software
  fallback; T188 adds live macOS IOSurface shared surfaces and `MTLSharedEvent`
  timeline fences. Earlier T138/T141 lavapipe compute verified on x86_64 Ubuntu
  24.04 and aarch64 Docker; Linux was not re-run after T207/T188. No physical
  GPU, non-coherent paths, async fence waits, or cross-process surface handoff
  verified; graphics/texture/render-pass entries remain typed milestone errors.
- **`ae-shell-headless` (212 tests, 10 skipped declarations):** CLI/render/
  serve, loaders, PNG, phase trace/tiers/probe/tolerant layout (T191),
  WebDriver backend/CLI/loopback server (T204), 100 top-sites gate, seeded
  HTTPS integration. 92 new upstream shell-headless tests remain unported
  (cssom_view 6, navigation_reliability 8, network_page 3, network_prefetch 6,
  progressive_loading 7, svg_effects 46, svg_scopes 2, svg_smil 14); 10
  skipped declarations are listed above.
- **`ae-page` (82 tests, 30 skips):** new 80d9660b crate (render/load/paint/
  layout/frames/settle/progressive/color glyph v0/phase trace); skipped tests
  document missing dependency surfaces, including WOFF2 until page wiring uses
  the T210 Brotli decoder. Active T212 fixes builtin NBSP fonts for css-display.
- **`ae-codec` (108 tests), `ae-text` (247 tests), `ae-pdf` (47 tests):** see
  the clean-room summary and [PARITY.md](PARITY.md#clean-room-code-data-and-codecs).
  `ae-codec` includes full RFC 7932 Brotli (T210), BMP/ICO/CMYK JPEG/gain maps/
  scaling/unified animation; `ae-text` includes COLRv1 variation deltas/clip2/
  PaintGlyph2, EBDT/CBDT bitmaps, WOFF1/2, packed shaping and R14 helpers;
  `ae-pdf` includes display-list/software rendering, image XObjects/inline
  images, clipping, shadings/patterns, CMaps/Type0/encodings, DCT/CCITT.
- **Other 80d deltas:** `ae-a11y` (179 tests) AAM/WPT corpus; `ae-audio` (30)
  OfflineAudioContext; `ae-webnn` (12) rank-8 broadcasting; `ae-webrtc` (15)
  state machines; `ae-webgpu` (12) limits/validators; `ae-compositor` (15)
  pacer/layer tree; `ae-gc` (79) moving/remembered/write barriers/deferred
  compaction; `ae-storage` (90) IndexedDB server/proto/wire/service bridge;
  `ae-storage-kv` (32 tests, 2 skipped heavy gates) durable B+tree v2/WAL/
  blobs/checkpoints; `ae-testing` (368 tests) receipt v2/replay/WPT server/
  perf_lab/js_micro/reftest/IDL cache/startup/Test262 VM/T207 R03+sandbox
  renderer tests; `ae-devtools` (20) WebDriver Classic/BiDi protocol and
  transports; `ae-embed` (87) host contract v2/v3/navigation/storage adapters/
  database thread/broker; `ae-shell` (116) WebDriver backend/broker/PresentBuffer
  live patches/perf-lab/retained scene cache/chrome pages; `ae-kernel` (28) v6
  hardening/BrowserKernel/DecoderService/frame model; `ae-sandbox` (30)
  per-role profiles/scoped policy; `ae-idl` (6) interface compiler/parser/
  validator/codegens/CLI; `ae-regex` (60) linear engine; `ae-url` (72)
  URLSearchParams; `ae-encoding` (68) 3,889 WPT rows + ISO-8859-8 fix;
  `ae-css` (335)/`ae-style` (297) webref registry/honest `CSS.supports`/
  shapes/parser/font-text wiring; `ae-layout` (569)/`ae-paint` (158)/
  `ae-raster` (72) R13–R17 slices; `ae-runtime` (248) T173/T202 fixes.
- **Fuzz package:** 131 tests across 36 seeded targets (7 original
  Rust-mirrored targets plus 29 extended Blood-only targets through T180 round
  4) and 95 deterministic non-seeded tests. `blood test fuzz --fuzz 8` runs the
  36 seeded targets for 8 cases each and skips 95 non-seeded tests. See
  [`../fuzz/README.md`](../fuzz/README.md).
- **`ae-appkit`/`ae-sandbox`/`ae-gpu`/`ae-net`/`ae-text`/`ae-embed-ffi` FFI
  bridges:** opt-in native C shims (`appkit_bridge.c` 510 lines,
  `sandbox_bridge.c` 1,185 lines, `metal_bridge.c` 2,462 lines,
  `vulkan_bridge.c` 2,302 lines, `keychain_bridge.c` 683 lines,
  `coretext_bridge.c` 365 lines). See [SECURITY.md](SECURITY.md).

## How status is tracked

1. **Code, tests, and manifests are authoritative.** `package.blood` records
   package membership, dependencies, and FFI; `*.blood` files hold source and
   tests. A status claim must be backed by a passing scoped or workspace test.
2. **48 packages carry `PORT_STATUS.md`** with module maps, deliberate
   adaptations, and dependency gaps: `ae-a11y`, `ae-agent`, `ae-appkit`,
   `ae-audio`, `ae-codec`, `ae-codegen`, `ae-compositor`, `ae-css`,
   `ae-devtools`, `ae-embed`, `ae-embed-ffi`, `ae-encoding`, `ae-extensions`,
   `ae-gc`, `ae-gpu`, `ae-idl`, `ae-ipc`, `ae-ipc-schema`, `ae-jit`,
   `ae-js-bytecode`, `ae-js-vm`, `ae-kernel`, `ae-layout`, `ae-net`, `ae-page`,
   `ae-paint`, `ae-pdf`, `ae-raster`, `ae-regex`, `ae-renderer`, `ae-runtime`,
   `ae-sandbox`, `ae-shader`, `ae-shell`, `ae-shell-headless`, `ae-specgen`,
   `ae-storage`, `ae-storage-kv`, `ae-style`, `ae-testing`, `ae-text`,
   `ae-url`, `ae-wasm`, `ae-webgpu`, `ae-webnn`, `ae-webrtc`, `ae-workers`,
   and `ae-xslt`. Eight crates without one (`ae-base`, `ae-dom`, `ae-html`,
   `ae-jit-masm`, `ae-js-syntax`, `ae-render-tree`, `ae-webidl`, `ae-xml`)
   record limits in module comments and this documentation set.
3. **Docs mirror those files.** [CRATE_MAP.md](CRATE_MAP.md) maps each crate
   and status (61 entries); [PARITY.md](PARITY.md) details gaps by area;
   [CONFORMANCE_80D9660B.md](CONFORMANCE_80D9660B.md) records Test262/WPT
   evidence; this page records the latest verification snapshot and coverage
   totals; [CHANGELOG.md](../CHANGELOG.md) records releases/parity waves;
   [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) defines the release flow;
   [`../fuzz/README.md`](../fuzz/README.md) maps fuzz targets.
4. **Status vocabulary:** *Complete* (ported API/module/test scope with notes),
   *Partial* (material unimplemented portion: currently only `ae-js-vm`), and
   the ancillary packages (complete). Reference-scope limits are kept as notes
   rather than hidden.
5. **Updating status:** when a gap closes or behavior changes, update the
   relevant `PORT_STATUS.md`/source comment, this page's snapshot, the affected
   rows in [CRATE_MAP.md](CRATE_MAP.md)/[PARITY.md](PARITY.md), `README.md`
   numbers, and [CHANGELOG.md](../CHANGELOG.md). Re-run `blood check` and the
   whole workspace `blood test` after `ae-js-vm` changes; run
   `blood test fuzz --fuzz 8` after fuzz/decoder/VM/JIT changes; run
   `blood run xtask -- status` and the Markdown link/anchor checker after
   documentation edits. **Post-T211–T215 refresh is still required**:
   re-record test counts/skips, lint findings, WPT css-color/display/nesting/
   shadow results, and remove any now-stale "pending" notes.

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
