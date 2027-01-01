# Release-mode live window baseline: 10 public sites (2027-01-01)

Signed-out release-build runs of `target/release/ae-shell window` on macOS arm64
(Darwin 27.3, real WindowServer, sandboxed `ae-renderer` child, 1024x768 content
with 74 px chrome, ephemeral profile, no cookies or saved sign-in). These are
the same 10 URLs as `../live-window-10-2027-01-01/`, rerun with release binaries
and without the previous 4 second `wait_ms` script step.

Each site used `--timeout-ms 60000` and the journey script
`wait_loading 15000; screenshot <png>; close`. No site was dropped: all 10
exited 0. `report.json` records:

- `time_to_first_paint_ms`: launch (`window_ui_run_config`, before renderer
  warmup, fetch, parse, scripts, style, layout, render and present) to the first
  presented frame.
- `time_to_finished_page_ms`: launch to the first idle pump tick after first
  paint with no timer/animation callback executed and no active CSS animation.
- `wall_seconds`, `user_seconds`, `sys_seconds`, `cpu_seconds` (user+sys), and
  peak memory (`maximum resident set size`, `peak memory footprint`) from
  `/usr/bin/time -l` for the whole process, including screenshot encoding and
  shutdown.

Results (first paint / finished page / wall / CPU / peak RSS / peak footprint):

| site | first paint | finished page | wall | CPU | peak RSS | peak footprint | script errors |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `example` | 1845.7 ms | 1877.4 ms | 2.61 s | 2.38 s | 253.3 MiB | 187.1 MiB | 0 |
| `wikipedia` | 347150.8 ms | 347203.6 ms | 365.06 s | 363.70 s | 2644.8 MiB | 1432.8 MiB | 2 |
| `mdn` | 47038.8 ms | 47075.0 ms | 65.21 s | 25.72 s | 849.2 MiB | 493.0 MiB | 1 |
| `hackernews` | 6587.9 ms | 6622.3 ms | 9.92 s | 8.34 s | 302.0 MiB | 173.3 MiB | 0 |
| `python` | 41612.9 ms | 41651.3 ms | 49.96 s | 44.93 s | 843.5 MiB | 533.9 MiB | 0 |
| `rust` | 15541.4 ms | 15574.2 ms | 19.70 s | 15.52 s | 468.9 MiB | 355.0 MiB | 0 |
| `litecnn` | 111430.9 ms | 111465.0 ms | 118.24 s | 117.87 s | 2304.8 MiB | 1266.9 MiB | 1 |
| `debian` | 13050.5 ms | 13082.7 ms | 20.21 s | 12.33 s | 634.4 MiB | 568.4 MiB | 0 |
| `sqlite` | 2867.5 ms | 2899.6 ms | 4.40 s | 3.53 s | 248.3 MiB | 157.2 MiB | 0 |
| `gitscm` | 18771.3 ms | 20968.7 ms | 21.05 s | 19.70 s | 3399.5 MiB | 3175.5 MiB | 2 |

Remaining script errors are recorded verbatim in `report.json` (Wikipedia 2,
MDN 1, lite.cnn.com 1, git-scm.com 2) and are not suppressed. Wikipedia and
lite.cnn.com still spend almost all wall time in initial load before first
paint; those are the item 4 profiling targets.
