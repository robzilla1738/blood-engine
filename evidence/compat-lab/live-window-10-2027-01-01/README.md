# Live macOS window sample: 10 public sites (2027-01-01)

Signed-out runs of `ae-shell window` on macOS arm64 (Darwin 27.3, real
WindowServer, sandboxed `ae-renderer` child, 1024x768 content with 74 px chrome,
ephemeral profile and no cookies or saved sign-in).

Each site was opened with `--timeout-ms 60000` (Wikipedia was rerun standalone
with `--timeout-ms 45000` after a transient TLS timeout in the batch) and a
journey script that waits 4 s, writes a PNG screenshot, and closes the window. `report.json` records the
per-site exit status, title, wall/user/sys time, peak resident memory and peak
memory footprint from `/usr/bin/time -l`, executed script count, and script
error messages from the window receipt.

Sites: `example.com`, `en.wikipedia.org/wiki/Main_Page`,
`developer.mozilla.org/en-US/`, `news.ycombinator.com`, `www.python.org`,
`www.rust-lang.org`, `lite.cnn.com`, `www.debian.org`, `www.sqlite.org`, and
`git-scm.com`.

The first common script error observed in reconnaissance was a parser context
leak: the single-statement lexical-declaration restriction from an outer
`if`/`for`/`with` body stayed set inside a nested function or arrow body,
rejecting valid `let`/`const` statements in minified scripts. MDN and
rust-lang.org both hit it; the fix in `ae-js-syntax/parse.blood` removes the
syntax error on both sites (rust-lang.org then reports zero script errors), and
the regression test lives in `ae-js-syntax/syntax_tests.blood`. Remaining
per-site script errors are recorded in `report.json` without being suppressed.
