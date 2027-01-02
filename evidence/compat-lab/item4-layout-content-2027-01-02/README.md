# Item 4: layout and content fixes (example, rust-lang, Hacker News, Debian, python.org, mozilla)

Release build on macOS arm64 (Darwin 27.3, Blood 0.0.26), signed-out,
1024x768 content with 52 px chrome, sandboxed `ae-renderer` child, ephemeral
profile. Journey scripts were `wait_loading 15000; screenshot <png>; close`
(www.mozilla.org used `wait_ms 8000` because its active animation prevented
`wait_loading` from settling).

Binary SHA-256:

- `ae-shell`: `49f006e6adc868ce7593570bc550176b9ab3c51f1a7c676f9d2787dcb8bac13c`
- `ae-renderer`: `18a3a0795f47f3379d542455c04fd27f680611e053a626fc76a64c7c6ab26775`

## Cause and fix

- **example.com Arabic/English:** `insertAdjacentHTML` mutations now refresh
  script-side layout/style state in the same evaluation, and the DOM self-insert
  no-op fix prevents the `/s.js` script from moving nodes incorrectly. All
  translations, including the shaped Arabic paragraph, paint.
- **www.rust-lang.org select:** drop-down `<select>` renders only its selected
  option, keeps all option labels in the intrinsic width (as Blink does), and
  split transparent border sides keep their miter geometry so the CSS triangle
  arrow paints correctly instead of as a rectangle.
- **news.ycombinator.com spacing/arrows:** table rows honour their specified
  `height` (empty spacer rows included), loaded/unloaded images keep aspect
  ratio when author CSS clamps `max-width`/`max-height`, and the full-quirks
  image-only line-box rule matches Chrome. Vote arrows remain painted from
  `triangle.svg`.
- **www.debian.org right column/logo:** replaced images preserve intrinsic
  aspect ratio under percentage max-width constraints, so the right-column
  Debian logo and download overlay size correctly; the top-right search field
  and button lay out on one line with intact control widths.
- **www.python.org code/icons/Donate:** inline-box decoration, background
  repeat/size/position, flex automatic minimum size, select/control rendering,
  and CSSOM opacity canonicalization fixes keep the code slide, widget icons,
  Donate button, and pager correct in live window rendering.
- **www.mozilla.org script errors:** same-evaluation layout refresh and DOM
  sync no longer leave null layout/style state; both previously failing
  scripts execute with `script_errors=0`.

## Results

| site | scripts executed | script errors | first paint ms | close | screenshot |
| --- | ---: | ---: | ---: | --- | --- |
| https://example.com/ | 1 | 0 | 1428.020709 | script-closed | `example.png` |
| https://www.rust-lang.org/ | 4 | 0 | 6219.659708 | script-closed | `rust.png` |
| https://news.ycombinator.com/ | 1 | 0 | 2470.467667 | script-closed | `hackernews.png` |
| https://www.debian.org/ | 0 | 0 | 3865.998334 | script-closed | `debian.png` |
| https://www.python.org/ | 10 | 0 | 25898.141209 | script-closed | `python.png` |
| https://www.mozilla.org/ | 12 | 0 | 9543.661708 | script-closed | `mozilla.png` |

All six runs exited 0 with raw receipts in `*.receipt.txt` and empty
`*.err.txt`. Chrome reference screenshots are in
`../item6-release-visual-12-2027-01-01/chrome-*.png`.
