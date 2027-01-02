# Item 1: github.com style-resolution hang

Release build on macOS arm64 (Darwin 27.3, Blood 0.0.26), signed-out, 1024x768
content with 74 px chrome, sandboxed `ae-renderer` child, ephemeral profile.
The script was `wait_ms 16000; screenshot <png>; close`; `ae-shell` exited 0
on every run with `frames_presented=1` and `close_reason=script-closed`.

## Root cause and fixes

Sampling the hung process located the >30 s loop in style resolution: the
GitHub page has 2,176 inherited custom properties on `:root`, 26 stylesheets
with 61,318 rules, and 2,592 elements. The style resolver copied and flattened
inherited custom-property maps per element, cloned parent `ComputedStyle` and
hot-box facts during matching, and re-evaluated candidate selectors without
index/bloom pruning. Additional time went to duplicate CSS prefetch parsing,
repeated shaping during layout, full-style/image-store clones in paint and
lowering, and per-row 8x8 glyph rasterization.

The fixes keep the existing semantics while removing those costs: borrowed
parent-style views and in-place inherited custom-property mutation with
sharing-cache strip/rebuild, deterministic style sharing ids, indexed/bloomed
matching with `:has()` subtree bloom pruning and cheap ancestor fast paths,
single-parse CSS collection when no `@import` candidate exists, a per-font-set
shaped-run cache released at frame end, view-based paint/lower pipelines, and
active-edge glyph rasterization. A reduced regression page and test were added
at `crates/ae-shell-headless/testdata/pages/github-style-loop.html` and
`ae.shell.headless.render github-style custom-property cascade fixture finishes`.

## Release measurements (first paint target < 15 s)

| run | time_to_first_paint_ms | time_to_finished_page_ms | wall s | peak RSS bytes | exit |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 | 13,949.671 | 42,426.890 | 42.69 | 4,268,654,592 | 0 |
| 2 | 13,619.270 | 42,342.508 | 42.40 | 4,375,543,808 | 0 |
| 3 | 13,363.102 | 41,888.667 | 41.95 | 4,241,211,392 | 0 |

All three runs painted the full page screenshot (`github.png`), logged the same
three external script syntax errors as the prior item 6 rerun, and reported
`profile_unsupported_layout_values=0`. Peak RSS shown is `/usr/bin/time -l`
over the whole scripted session including page shutdown.

## fd 3 crash

The prior guarded-parent-fd-3 crash does not reproduce on github.com: all three
release runs completed without a crash report, signal, or stderr, and exited 0
with the scripted screenshot written. The `ae-sandbox` regression
`spawn_sandboxed_child succeeds while parent fd 3 is guarded` passes in the full
suite; the sandbox launcher now moves the IPC endpoint to fd 3 inside the
child, leaving the parent's fd 3 untouched.

Raw receipts and `/usr/bin/time -l` output: `github-1.*`, `github-2.*`,
`github-3.*`.
