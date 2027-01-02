# Item 7: site rerun with fresh Chrome comparisons

Signed-out release build (`ae-shell` sha256
`b93e362538384c3f3328c2bc63fe31f33fa931fd266ca0fa34f9a7ea18fe2394`,
`ae-renderer` `b686adf46c6ceed3fb57d3ec4daa8e7914b923c889502f6843d7a1994415717e`)
on macOS arm64 (Darwin 27.3, real WindowServer, sandboxed `ae-renderer` child,
ephemeral profile, 1024x768 content with 74 px chrome). Each site was captured
with `wait_loading 15000; screenshot <png>; close` (github.com used
`wait_ms 16000`; www.mozilla.org used `wait_ms 8000`).

Chrome reference screenshots (`chrome-<name>.png`) were captured with
`/Applications/Google Chrome.app/Contents/MacOS/Google Chrome --headless=new
--disable-gpu --hide-scrollbars --window-size=1024,768
--virtual-time-budget=5000 --screenshot=chrome-<name>.png <url>`.

Pass rule: **a site passes only if the main content is visible, readable and
styled.** No failing site was dropped. Every visible difference from the fresh
Chrome screenshot is listed below, including on passing sites.

Changes since item 6: arrow functions now capture lexical `this` and
`new.target` (fixing MDN's Glean upload-worker retry loop), and
`dom_import_snapshot` detaches stale nodes before custom-element upgrades
(fixing git-scm.com's pagefind `for(;this.firstChild;)` loop). MDN and
git-scm.com now finish with zero script errors.

| site | result | first paint | finished | peak RSS | wall | script errors | ae-shell screenshot | Chrome screenshot |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| example.com | pass | 1.04 s | 1.07 s | 503.4 MiB | 1.16 s | 0 | `example.png` | `chrome-example.png` |
| en.wikipedia.org | pass | 5.64 s | 8.96 s | 890.5 MiB | 8.99 s | 0 | `wikipedia.png` | `chrome-wikipedia.png` |
| developer.mozilla.org | pass | 6.22 s | 6.25 s | 686.2 MiB | 6.35 s | 0 | `mdn.png` | `chrome-mdn.png` |
| news.ycombinator.com | pass | 2.50 s | 2.53 s | 475.0 MiB | 2.63 s | 0 | `hackernews.png` | `chrome-hackernews.png` |
| www.python.org | pass | 21.13 s | 26.09 s | 854.4 MiB | 26.11 s | 0 | `python.png` | `chrome-python.png` |
| www.rust-lang.org | pass | 6.20 s | 6.23 s | 546.6 MiB | 6.32 s | 0 | `rust.png` | `chrome-rust.png` |
| lite.cnn.com | pass | 1.44 s | 1.47 s | 559.6 MiB | 1.57 s | 0 | `litecnn.png` | `chrome-litecnn.png` |
| www.debian.org | pass | 3.44 s | 3.47 s | 619.4 MiB | 3.60 s | 0 | `debian.png` | `chrome-debian.png` |
| www.sqlite.org | pass | 1.65 s | 1.68 s | 446.7 MiB | 1.78 s | 0 | `sqlite.png` | `chrome-sqlite.png` |
| git-scm.com | pass | 3.68 s | 5.45 s | 694.9 MiB | 5.47 s | 0 | `gitscm.png` | `chrome-gitscm.png` |
| github.com | **fail** | 13.76 s | 42.42 s | 4,308.1 MiB | 42.47 s | 3 | `github.png` | `chrome-github.png` |
| www.mozilla.org | pass | 8.70 s | 21.32 s | 1,030.5 MiB | 21.35 s | 0 | `mozilla.png` | `chrome-mozilla.png` |
| stackoverflow.com | **fail (refused)** | — | — | — | — | — | — | — |
| www.w3.org | **fail (refused)** | — | — | — | — | — | — | — |

Per-site metrics, script errors, and machine-readable reasons are in
`report.json`; raw receipts and `/usr/bin/time -l` output are alongside the
screenshots. Matching of ae-shell and Chrome captures was visual, at their
native 2048x1536 (ae-shell 2x backing) and 1024x768 (Chrome) sizes.

## Visible differences from fresh Chrome (all sites)

- **example.com (pass):** ae-shell renders the light color scheme while Chrome
  rendered dark mode; ae-shell includes 74 px of browser chrome so the bottom
  Spanish line and Learn more link are below the fold; the Arabic translation
  uses a lighter fallback face with slightly different glyph shaping/spacing.
- **en.wikipedia.org (pass):** ae-shell includes 74 px of browser chrome so
  Chrome shows more below the fold; the featured-article text column is
  narrower and wraps mid-word (for example "Educati on", "expande d") while
  Chrome fits words on fewer lines; the small Chrome font/accessibility toolbar
  icon beside search is absent.
- **developer.mozilla.org (pass):** ae-shell has no top/bottom ad banners and
  no decorative illustration background to the right of the hero; ae-shell
  leaves a blank dark band below the browser chrome before the logo; hero body
  text wraps differently (ae-shell fits "since 2005." on one line, Chrome wraps
  "2005."); ae-shell shows the Featured articles cards where Chrome shows a
  bottom ad at capture time.
- **news.ycombinator.com (pass):** ae-shell includes 74 px of browser chrome so
  two fewer list rows are visible (19 vs 21); live points/comment counts and
  timestamps differ slightly between captures.
- **www.python.org (pass):** ae-shell includes 74 px of browser chrome so the
  lower four-column section visible in Chrome is below the fold; the main hero,
  code sample, carousel slide, and bottom blue band match Chrome in position,
  color, typography, and content.
- **www.rust-lang.org (pass):** ae-shell includes 74 px of browser chrome so
  the green Why Rust? section visible in Chrome is below the fold; the language
  selector renders as an empty control with only the dropdown arrow instead of
  Chrome's "English (en-US)"; the main hero text, logo, navigation, and Get
  Started button match Chrome.
- **lite.cnn.com (pass):** ae-shell includes 74 px of browser chrome yet shows
  slightly more list rows because its line spacing is tighter/smaller than
  Chrome; headlines, links, header, styling, CNN logo, and date otherwise match.
- **www.debian.org (pass):** ae-shell includes 74 px of browser chrome so the
  People row and lower content visible in Chrome are clipped/below the fold;
  the banner tagline "The universal operating system" is not visible in
  ae-shell; the top header background is white in ae-shell versus light gray in
  Chrome; the Community and Operating System columns, image, Download button,
  and links match.
- **www.sqlite.org (pass):** ae-shell includes 74 px of browser chrome,
  reducing the visible viewport; the sponsor logo grid is arranged differently
  (ae-shell places Navigation Data Standard to the right of Bloomberg with
  Expensify/Bentley below, while Chrome places Expensify top-right and
  Bentley/NDS on the lower row); all text, navigation, Common Links box, and
  logo content are present and readable.
- **git-scm.com (pass):** ae-shell renders the light color scheme while Chrome
  rendered the site dark mode; the Install button label reads "Install" in
  ae-shell versus "Install for Mac" in Chrome; ae-shell includes 74 px of
  browser chrome so the lower rule/section visible in Chrome is clipped; all
  header, hero copy, diagram, feature links, and release card content match.
- **github.com (fail):** ae-shell and Chrome both show only the top navigation
  in the captured viewport; the page h1 ("Software still starts with you") and
  marketing hero content are not visible in either screenshot. ae-shell
  additionally omits the colored border and grid background visible below the
  blank hero area in Chrome. This misses the pass rule (main content not
  visible) and stays a fail.
- **www.mozilla.org (pass):** ae-shell includes 74 px of browser chrome so the
  Learn about us link visible at the bottom of Chrome is below the fold; the
  animated green Mozilla logo is at a different animation phase/frame; the
  donation banner, navigation, hero heading, body text, Pause animation
  control, and layout match Chrome.

## Script errors observed and logged (not suppressed)

github.com (3 errors, all from the same core bundle parse failure, repeated by
dependent bundles):

- `https://github.githubassets.com/assets/core-ecc944df721024a4.js: syntax error: https://github.githubassets.com/assets/core-ecc944df721024a4.js: syntax error at 152:55071: expected ';'`
- `https://github.githubassets.com/assets/marketing-essentials-a5b1b6dc04567b1c.js: syntax error: https://github.githubassets.com/assets/core-ecc944df721024a4.js: syntax error at 152:55071: expected ';'`
- `https://github.githubassets.com/assets/landing-pages-431bfd572b8a5721.js: syntax error: https://github.githubassets.com/assets/core-ecc944df721024a4.js: syntax error at 152:55071: expected ';'`

All other captured sites logged zero script errors.

Stack Overflow and W3C are listed as **site refused the browser** and were not
retried.
