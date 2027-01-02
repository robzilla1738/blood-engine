# Item 5: script performance and git-scm.com recursion (2027-01-02)

Release build on macOS arm64 (Darwin 27.3, Blood 0.0.26), signed-out, 1024x768
content with 52 px chrome, sandboxed `ae-renderer` child, ephemeral profile,
backing scale 2x. Journey script: `wait_loading 30000; screenshot <png>; close`.
Binary SHA-256 (`binary-sha256.txt`):

- `ae-shell`: `4661630b241bae913eb541246c14deca41960a0ccf47afc989e2d54aa9498040`
- `ae-renderer`: `aef195b63d07a8c4e9f975386ed218044a5324b9ad26655e8801cffc5dcdbb9e`

## Root causes and fixes

- **jquery-ui `Maximum call stack size exceeded`:** `Object.prototype.toString.call(window)`
  returned `[object Object]` because the Window global did not define
  `Symbol.toStringTag`. jQuery 1.8.2's `$.isPlainObject(window)` therefore
  returned true, and `$.widget.extend` recursively cloned `globalThis` until
  the stack limit. The global object now defines an own `Symbol.toStringTag`
  value `"Window"` (`writable: false`, `enumerable: false`, `configurable: true`).
  Regression tests: `window global reports Window tag and is not a plain object`
  (`ae-js-vm/platform_gaps_tests.blood`).
- **git-scm.com `session.js` failure:** `document.referrer` was missing and
  `HTMLAnchorElement`/`HTMLAreaElement` lacked URL decomposition accessors.
  Added `document.referrer` (returning `""` when absent) and anchor/area `href`
  getter/setter resolved against the document base plus `protocol`, `username`,
  `password`, `host`, `hostname`, `port`, `pathname`, `search`, `hash`, and
  `origin` via `vm.resolve_web_url`. Regression test:
  `document referrer and anchor url components follow base`
  (`ae-js-vm/dom_tests.blood`).
- **python.org largest script cost:** item 4 introduced synchronous layout
  refresh on same-evaluation DOM/style mutations, and python.org's jQuery
  ready callbacks then rebuilt the full style/layout snapshot repeatedly. A
  1024x768 layout read after a hidden-element style swap rebuilt ~432–466 ms
  of work, and flexslider/jQuery support callbacks triggered several such
  rebuilds. Layout refresh now:
  - reuses the computed-style snapshot when only unrelated inline style values
    changed (descendants and the edited element still refresh; structural,
    class, and attribute-removal mutations invalidate fully);
  - tracks style-only changes separately and invalidates fully for structural
    changes;
  - reuses a prepared `StyleResolver` across identical snapshot stylesheet keys
    and shares the resolver pass cache in `ae-render-tree`;
  - serves layout reads from the cached pass for both `PreloadedWithFonts` and
    `Preloaded` views (falling back for container queries);
  - avoids synchronizing layout for computed-style reads covered by the last
    snapshot.

## Results

Request baseline: git-scm.com 13.6 s script / 3.3 GB; python.org 8.2 s script.
The pre-fix numbers below are measured on the same item-4 tree, host, and
journey script as the post-fix runs.

| site | run | script ms | first paint ms | finished ms | peak RSS bytes | script errors |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| git-scm.com | before | 5433.354 | 7422.946 | 8509.478 | 1,123,745,792 | 2 |
| git-scm.com | after | 1365.683 | 3539.792 | 4632.496 | 683,573,248 | 0 |
| www.python.org | before | 18304.612 | 25319.961 | 30317.763 | 858,521,600 | 0 |
| www.python.org | after | 13678.992 | 20664.516 | 25619.638 | 899,448,832 | 0 |

On the local python mirror, headless release `script_run` fell from 13.927 s
(`python-local-before.json`) to 7.782 s (`python-local-after.json`); the
request's 8.2 s reference predates item 4's synchronous refresh change.

Before runs: `gitscm-before.receipt`/`.time`, `python-before.receipt`/`.time`.
After runs: `gitscm-after.receipt`/`.time`, `python-after.receipt`/`.time`,
screenshots `gitscm-after.png`, `python-after.png`.

## Remaining cost and native-JIT estimate

After the fixes, the remaining python.org `script_run` on the local mirror is
dominated by the page's own ready/load callbacks:
- initial page scripts: ~1.88 s;
- DCL/load callbacks: ~7.49 s (instrumented mirror), of which `main-min`
  jQuery ready is ~5.27 s (Masonry ~1.3 s, flexslider ~3.95 s) and jQuery's
  internal ready-support callback is ~1.78 s from hidden-element style swaps
  triggering full refreshes;
- post-pump: ~0.42 s.

Host layout refresh remains a large share of the callback time (the jQuery
support callback alone is roughly four ~432–466 ms refreshes). Only the
interpreted JS dispatch in those callbacks is addressable by native
machine-code execution; a rough estimate is **~3–4 s of the 7.78 s local
`script_run` (~40–50%; ~6–7 s of the 13.7 s live profile script)** could shrink
with real native codegen. The remaining layout/style refresh work is host work
that a JIT would not remove. No native JIT work was started.

## Tests

- `blood test --timeout 300`: `picked=6554 executed=4825 passed=6554 failed=0
  skipped=8 refused=0 cached=1729`.
- `blood check`: ok.
- `blood run xtask -- status`: 0 violations.
