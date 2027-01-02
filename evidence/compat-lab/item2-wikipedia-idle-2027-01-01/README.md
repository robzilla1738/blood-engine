# Item 2: Wikipedia idle redraw fix

Release build on macOS arm64 (Darwin 27.3, Blood 0.0.26), signed-out, 1024x768
content with 52 px chrome, sandboxed `ae-renderer` child, ephemeral profile.
The journey script was `wait_loading 15000; screenshot <png>; close`.

## Cause and fix

The idle tick used the bare callback boolean from `browser.tick`: any timer or
animation-frame callback, even one that only updated JS state, caused a full
`window_present` rebuild. On Wikipedia the successful script run injected a
late style/class from timers and triggered a full style/layout/paint pass after
first paint; the same script execution also cloned a program's entire constant
pool for every compiled function and every call frame, driving RSS to ~2.6 GiB
and the wall time past 12 s.

`InteractiveBrowser.tick_detailed` now returns the embedder `TickReport`; the
window idle tick presents only when `dom_or_style_mutated`, a scroll, or an
active CSS animation requires it. No-op callbacks no longer redraw.
`ChromeView.page_is_current` still gates the hover-only page reuse path.
Compiled functions and call frames now reference shared constant pools in
`Interp.constant_pools` instead of deep-cloning the pool per function/call.

## Release measurement (target finished < 10 s and < 1 GiB)

| run | first paint ms | finished ms | wall s | peak RSS bytes | exit |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 | 4,958.146 | 7,677.224 | 7.70 | 771,129,344 | 0 |
| 2 | 5,008.564 | 7,748.978 | 7.77 | 768,491,520 | 0 |
| 3 | 4,683.429 | 7,497.504 | 7.52 | 775,208,960 | 0 |

All runs exited 0 with `frames_presented=1`, `close_reason=script-closed`,
`scripts_executed=7`, `script_errors=0`, and identical screenshots
(`wikipedia.png`). Peak RSS is 732.9–739.3 MiB, under 1 GiB.

Regression tests: `ae.js.vm.compiled programs share one constant pool across
their functions` and the expanded
`ae.shell.interactive input tick runs timers and animation frames once each`
(checks `tick_detailed` distinguishes a no-op frame from a DOM mutation).

Raw receipts and `/usr/bin/time -l` output: `wikipedia-{1,2,3}.{receipt,time}`.
