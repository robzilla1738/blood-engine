# Item 5: visible bugs from screenshots (2027-01-01)

Release build (`target/release/ae-shell` sha256
`5b71d2b0372f97a0eafbdeb2422df1e5346def4f0a4a1b1d8f7454596e460330`,
`ae-renderer` `226bf0548c49f88a58785a6822aa880c17f4b55507b484f7215d5cf24f9eb0df`)
against the previously committed release baseline in
`../live-window-release-10-2027-01-01/`.

Commands:

```
./target/release/ae-shell window <url> --width 1024 --height 768 \
  --timeout-ms 120000 --script <wait_loading 15000; screenshot <png>; close>
```

## Results

All five pages exit 0 with `script_errors=0` (Wikipedia 7 scripts, MDN 6,
lite.cnn.com 2, rust-lang.org 0, sqlite.org 0).

| site | script errors before -> after | first paint | wall | peak RSS | screenshot |
| --- | --- | ---: | ---: | ---: | --- |
| developer.mozilla.org | 1 -> 0 | 8240.7 ms | 8.65 s | 879.1 MiB | `final-mdn.png` (before: `before-mdn.png`) |
| rust-lang.org | 0 -> 0 | 6192.9 ms | 6.27 s | 403.1 MiB | `final-rust.png` (before: `before-rust.png`) |
| www.sqlite.org | 0 -> 0 | 1502.8 ms | 1.57 s | 219.8 MiB | `final-sqlite.png` (before: `before-sqlite.png`) |
| en.wikipedia.org | 2 -> 0 | 9796.9 ms | 21.47 s | 2669.2 MiB | `final-wiki.png` |
| lite.cnn.com | 1 -> 0 | 2345.0 ms | 2.42 s | 592.9 MiB | `final-cnn.png` |

Wikipedia's first paint stays under 10 s; the successful script run now keeps
page timers firing through the idle loop, so its finish/RSS rose from the item
4 measurement and is left visible here for the item 6 rerun.

## Fixes

- **MDN unstyled + http(s) module loading**: HTTP/3 Alt-Svc automatic upgrade
  no longer blocks document subresources in the browser loaders
  (`ae-shell-headless` and `ae-page` network clients use `without_alt_svc()`),
  and TLS session tickets only advertise `early_data` when early data is sent
  (RFC 8446 §4.2.10). Page modules now resolve against their real URL, run
  through `eval_page_module`, and prefetch dependencies with the normal CORS
  `fetch_for_script` path instead of a fixed `/entry.mjs` base.
- **Black square icons / mask-image**: `isolation_layers` now bounds nesting
  depth rather than the global count of isolated effects, so sibling mask
  groups are all retained. Regression test
  `css_mask_image_applies_to_many_sibling_masks`.
- **rust-lang.org CJK blank names**: `assemble_fonts` loads the host CJK
  fallback face when the document needs CJK coverage, and shaped glyphs carry
  their font-set face index through layout and paint (`TextProvider.glyph_face_key`)
  so fallback glyphs are rasterized from the face that shaped them.
- **sqlite.org Bloomberg logo stretched**: replaced elements with a specified
  CSS axis and an auto opposite axis derive the auto axis from the intrinsic
  aspect ratio (clamped by px min/max-width); SVG keeps its attribute sizing.
  Regression test `layout_tree: css width plus intrinsic ratio derives auto height`.
- **Script errors**: implemented `document.cookie`, accepted the Window named
  property Proxy as a Window receiver, and report `script URL:line:` for script
  exceptions. The parser records 1-based statement lines, bytecode carries an
  opcode line table, and the VM exposes `Realm.last_exception_line()`.
  `TypeError: Cannot read properties of null or undefined` / `Illegal invocation`
  are gone from MDN, Wikipedia, and lite.cnn.com. Module scripts with pending
  top-level await are treated as still running rather than as a host error.

## Tests

- `blood test crates/ae-js-syntax crates/ae-js-bytecode`: 133 passed.
- `blood test crates/ae-js-vm`: 302 passed.
- `blood test crates/ae-embed`: 112 passed.
- `blood test crates/ae-net`: 503 passed.
- `blood test crates/ae-text`: 258 passed.
- `blood test crates/ae-layout crates/ae-paint`: 739 passed.
- `blood test crates/ae-page`: 128 passed, 1 skipped golden generator.
- `blood test crates/ae-runtime`: 258 passed.
- `blood test crates/ae-shell-headless`: 315 passed, 1 skipped golden generator.
- `blood test crates/ae-shell`: 230 passed.
