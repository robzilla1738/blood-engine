# Item 6: release visual rerun (10 baseline sites + github.com + www.mozilla.org)

Signed-out release build (`target/release/ae-shell` sha256
`5b71d2b0372f97a0eafbdeb2422df1e5346def4f0a4a1b1d8f7454596e460330`,
`ae-renderer` `226bf0548c49f88a58785a6822aa880c17f4b55507b484f7215d5cf24f9eb0df`)
on macOS arm64 (Darwin 27.3, real WindowServer, sandboxed `ae-renderer`
child, ephemeral profile, 1024x768 content with 74 px chrome). Each site was
captured with the journey script `wait_loading 15000; screenshot <png>; close`
(www.mozilla.org used `wait_ms 2000` because `wait_loading` timed out on the
page's active CSS animation; github.com used `wait_ms 500` and timed out).

Chrome reference screenshots (`chrome-<name>.png`) were captured with
`/Applications/Google Chrome.app/Contents/MacOS/Google Chrome --headless=new
--disable-gpu --hide-scrollbars --window-size=1024,768
--virtual-time-budget=5000 --screenshot=chrome-<name>.png <url>`.

Pass rule: **a site passes only if the main content is visible, readable and
styled.** No failing site was dropped.

| site | result | reason | ae-shell screenshot | Chrome screenshot |
| --- | --- | --- | --- | --- |
| example.com | **fail** | Primary English paragraph and Arabic translation are not visible after `/s.js` `insertAdjacentHTML`; only non-Arabic translations paint. | `example.png` | `chrome-example.png` |
| en.wikipedia.org | pass | Main content visible, readable, styled. | `wikipedia.png` | `chrome-wikipedia.png` |
| developer.mozilla.org | pass | Main content visible, readable, styled. | `mdn.png` | `chrome-mdn.png` |
| news.ycombinator.com | pass | Main content visible, readable, styled. | `hackernews.png` | `chrome-hackernews.png` |
| www.python.org | pass | Main content visible, readable, styled. | `python.png` | `chrome-python.png` |
| www.rust-lang.org | pass | Main content visible, readable, styled (native select options render inline). | `rust.png` | `chrome-rust.png` |
| lite.cnn.com | pass | Main content visible, readable, styled. | `litecnn.png` | `chrome-litecnn.png` |
| www.debian.org | pass | Main content visible, readable, styled. | `debian.png` | `chrome-debian.png` |
| www.sqlite.org | pass | Main content visible, readable, styled. | `sqlite.png` | `chrome-sqlite.png` |
| git-scm.com | pass | Main content visible, readable, styled; 2 script errors logged with URL:line. | `gitscm.png` | `chrome-gitscm.png` |
| github.com | **fail** | Hung before first paint in style resolution for >30 s at 100% CPU (peak RSS 2.68 GiB at 30 s); killed by timeout; no ae-shell screenshot produced. | — | `chrome-github.png` |
| www.mozilla.org | pass | Main content visible, readable, styled; 2 script errors logged with URL:line. | `mozilla.png` | `chrome-mozilla.png` |
| stackoverflow.com | **fail (refused)** | site refused the browser | — | — |
| www.w3.org | **fail (refused)** | site refused the browser | — | — |

Per-site metrics, script errors, and reasons are in `report.json`; raw
receipts and `/usr/bin/time -l` output are alongside the screenshots.

Script errors observed and logged (not suppressed):

- git-scm.com: `https://code.jquery.com/ui/1.14.1/jquery-ui.min.js:6: RangeError: Maximum call stack size exceeded`; `https://git-scm.com/js/session.min.js:8: TypeError: Cannot read properties of null or undefined`
- www.mozilla.org: `https://www.mozilla.org/media/js/lib.2cbb43db3517.js:2: TypeError: Cannot read properties of null or undefined`; `https://www.mozilla.org/media/js/m24-animation.ff54678f00e8.js:2: TypeError: Cannot read properties of null or undefined`

Stack Overflow and W3C are listed as **site refused the browser** and were not
retried.
