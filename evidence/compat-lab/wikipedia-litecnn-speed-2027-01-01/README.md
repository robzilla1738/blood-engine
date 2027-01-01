# Wikipedia and lite.cnn.com release speed: profile split and fixes (2027-01-01)

Signed-out release-build runs of `target/release/ae-shell window` on macOS arm64
(Darwin 27.3, real WindowServer, sandboxed `ae-renderer` child, 1024x768 content
with 74 px chrome, ephemeral profile). Parent commit `c811e2eeb`. Target for
this item: Wikipedia first paint < 10 s and peak RSS < 1 GiB, or state the
blocker. Target met; no blocker.

Commands (same shape for every run):

```
blood build ae.shell.main --release -o target/release/ae-shell
/usr/bin/time -l ./target/release/ae-shell window <url> --width 1024 --height 768 \
  --timeout-ms 120000 --script <script>
# script: wait_loading 15000; screenshot <png>; close
```

Each run exited 0. The two Wikipedia script errors and the lite.cnn.com script
error are recorded verbatim in the receipts and were not suppressed (same
errors as the baseline).

## Results

Receipt metrics (ms) and `/usr/bin/time -l` whole-process values (wall, CPU,
peak RSS, peak memory footprint). `style` = CSS collection + cascade + fonts +
images; `css collect` / `css cascade` split the CSS portion (the early
baseline profiles did not yet emit the split and show `—`). `composite` is the
sum of window composite frames; it was the dominant cost before round 2.

| run | first paint | finished | network | open | parse | script | style | css collect | css cascade | images | layout | paint | raster | composite | wall | CPU | peak RSS | peak footprint |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Wikipedia baseline (item 4 start) | 347359.8 ms | 347412.9 ms | 292.0 | 164753.8 | 36.5 | 1284.8 | 7464.0 | — | — | — | 5391.1 | 4740.0 | 565.3 | 326679.4 | 365.25 s | 363.36 s | 2637.0 MiB | 1427.8 MiB |
| Wikipedia after round 1 | 29022.6 ms | 29071.5 ms | 362.0 | 9314.2 | 38.0 | 1075.3 | 7321.0 | — | — | — | 1770.2 | 1273.3 | 565.2 | 15615.3 | 39.89 s | 38.40 s | 1915.5 MiB | 1053.6 MiB |
| Wikipedia final run 1 | 9315.7 ms | 9364.6 ms | 302.6 | 1248.6 | 41.9 | 906.7 | 4488.6 | 275.7 | 3364.7 | 638.8 | 1658.8 | 999.8 | 180.5 | 0.0 | 9.71 s | 8.42 s | 835.4 MiB | 612.4 MiB |
| Wikipedia final run 2 | 9344.9 ms | 9393.3 ms | 256.0 | 1284.6 | 41.0 | 1022.8 | 4565.6 | 398.3 | 3348.8 | 623.8 | 1652.6 | 999.5 | 182.3 | 0.0 | 9.46 s | 8.28 s | 815.5 MiB | 615.1 MiB |
| lite.cnn.com baseline (item 4 start) | 110283.3 ms | 110315.5 ms | 288.3 | 51438.1 | 7.7 | 17.3 | 2358.4 | — | — | — | 445.0 | 4002.1 | 71.1 | 102440.5 | 117.20 s | 116.68 s | 2307.4 MiB | 1269.9 MiB |
| lite.cnn.com after round 1 | 11166.1 ms | 11198.4 ms | 217.8 | 3397.3 | 6.1 | 22.4 | 2347.0 | — | — | — | 402.9 | 852.0 | 71.2 | 6610.0 | 14.68 s | 14.40 s | 1460.0 MiB | 958.1 MiB |
| lite.cnn.com final | 2418.3 ms | 2450.4 ms | 267.3 | 59.4 | 9.2 | 20.6 | 806.0 | 23.3 | 519.3 | 113.4 | 298.3 | 568.6 | 70.8 | 0.0 | 2.50 s | 2.22 s | 592.0 MiB | 394.2 MiB |

Final binary hashes: `ae-shell` `3a2f6be6fed03a6d2a830b8d496edfa0f15bb03e8e1f4105c5cd4bc31370a37f`, `ae-renderer` `226bf0548c49f88a58785a6822aa880c17f4b55507b484f7215d5cf24f9eb0df`.

## What was slow and what changed

1. **Duplicate composites (biggest baseline cost).** Opening a window ran two
   full style+layout+paint composite frames (`InteractiveBrowser.open_configured`
   and the `resize_root_frame` in `window_new_browser`) before the real retained
   render. Wikipedia spent 326.7 s in composites, lite.cnn.com 102.4 s. Added
   `InteractiveBrowser.open_window_sized` with an explicit viewport that skips
   the throwaway initial composite, removed the resize composite, and made
   script screenshots reuse the presented pixels. Composite is now 0.
2. **Duplicate serialized render + font shaping clones (round 1).** Removed the
   duplicate `render_html` serialization inside `paint_live_document` (direct
   display-list rasterization), and removed per-glyph/per-run `Face`/`FontSet`
   clones via `face_at`/`resolve_coords`/`glyph_advance_with`/`line_metrics_with`.
   Wikipedia dropped 347.4 s to 29.0 s first paint; lite.cnn.com 110.3 s to
   11.2 s.
3. **Style cascade (3.4 s Wikipedia / 0.53 s lite.cnn.com final).**
   - Rules are filtered by a per-rule rightmost subject pseudo-element mask, so
     `::before`/`::after` resolution only tests rules that can match that pseudo.
   - Static `@media`/`@supports` conditions are evaluated once per resolver
     (rebuilt on `set_media`) instead of per candidate per element; container
     conditions remain dynamic.
   - Pseudo-element resolution is gated by whether any candidate rule could
     target that pseudo, and empty CSSOM pseudo styles are no longer stored.
   - Matcher: `element.state()` is only computed for pseudo-classes that need
     it; descendant bloom pruning applies to single-compound prefixes and checks
     every id/class/type key; attribute buckets are probed by actual element
     attributes; candidates are sorted/deduplicated once.
   - Receipt now reports css collect, css cascade, fonts, images split.
4. **Render-tree finish (644 ms to 76 ms Wikipedia).** Transition passes read
   style views instead of cloning every style; text-decoration propagation
   memoizes ancestor decoration sources instead of re-cloning ancestor styles
   per hop; blockification reads views before cloning.
5. **JavaScript / DOM selectors (script 1.10 s to 0.91 s).** Bootstrap scripts
   called `querySelectorAll` heavily; selector matching cloned the parsed
   complex/compound/simple AST per element and every attribute lookup walked
   the owner-document chain. Selector match functions now take views and
   `dom_find_attr` has an exact-name fast path.
6. **Raster (565 ms to 181 ms).** `composite_srgb` ran `srgb_encode`/`srgb_decode`
   (software `pow`) per channel even for opaque sources or transparent
   destinations; added algebraic fast paths for those cases.

## Validation

- `blood check` on `ae-style`, `ae-render-tree`, `ae-page`, `ae-shell`,
  `ae-shell-headless`, `ae-text`, `ae-layout`, `ae-js-vm`, `ae-raster`,
  `ae-sandbox`, `ae-renderer`.
- Tests passed: `ae-style` 337, `ae-render-tree` 35, `ae-text`+`ae-layout`
  867, `ae-page` 127, `ae-js-vm` 301, `ae-raster` 91, `ae-shell-headless` 315
  (with `BLOOD_TEST_TIMEOUT_MS=120000`; the pre-existing 10k-deep-document case
  takes ~57 s here and also exceeded the 30 s default at parent commit),
  `ae-shell` 228 + 2 slow cases that pass with a 120 s timeout and also take
  >30 s at parent commit.

## Files

- `report.json` — machine-readable receipts, timings, hashes, profiles.
- `wikipedia-final*.{receipt,txt,time.txt,png}`, `litecnn-final.*` — final runs.
- `wikipedia-before.*`, `litecnn-before.*`, `wikipedia-after1.*`,
  `litecnn-after1.*` — baseline and round-1 receipts/timings for comparison.
