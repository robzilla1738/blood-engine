# Item 3: System/named fonts, bold/fallback, and headless parity

Release build on macOS arm64 (Darwin 27.3, Blood 0.0.26), signed-out,
1024x768 content with 52 px chrome, sandboxed `ae-renderer` child, ephemeral
profile. The journey script was `wait_loading 15000; screenshot <png>; close`.

## Cause and fix

The filesystem font enumerator treated every file's stem as its family and
assigned every face `Regular`/400/upright. As a result named bold faces such as
`Arial Bold.ttf` were indexed as a separate `"Arial Bold"` family, bold text
either fell back to the regular outline or was synthetically emboldened per
glyph, and TTC collections (Helvetica, Helvetica Neue, Times, Menlo) had no
per-face descriptors. The standard-face loader also collapsed all TTF variants
of one family behind an empty PostScript key and loaded huge CJK interface
collections eagerly.

- `ae-text/coretext.blood` parses style suffixes into base family +
  weight/italic/style descriptors and reads per-face names from standard TTC
  collections.
- `ae-text/discovery.blood` deduplicates loaded faces by path + PostScript
  name, loads 400/700 upright/italic standard faces, and keeps CJK-only
  collections on the on-demand fallback path. That removes the eager
  Hiragino Sans GB double copy (47 MiB) while preserving `Apple Symbols`
  arrow fallback.
- `ae-text/color.blood` adds `Face.has_color_sources`; `GlyphText` caches it per
  face instance so ordinary text faces skip per-glyph color-lowering lookups
  (paint dropped from ~3.2 s to ~0.55 s on Wikipedia).
- `ae-page/layout.blood` and `ae-shell-headless/render_layout.blood` now share
  the same standard-face loading, charset unicode-range filtering, WOFF
  decoding, and full `GlyphText` implementation (instances, variations,
  optical/oblique/synthetic bold, palettes, color glyphs). `FontSet.new` and
  `GlyphText.new_owned*` move the face set instead of deep-cloning font bytes,
  and `FontSet.face_at` lets callers inspect faces without cloning them.

## Release measurement (target finished < 10 s and < 1 GiB)

| run | first paint ms | finished ms | wall s | peak RSS bytes | exit |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 | 5,512.870 | 8,768.897 | 9.06 | 927,383,552 | 0 |
| 2 | 5,138.959 | 8,428.092 | 8.45 | 925,925,376 | 0 |
| 3 | 5,492.135 | 8,774.139 | 8.80 | 928,841,728 | 0 |

All runs exited 0 with `frames_presented=1`, `close_reason=script-closed`,
`script_errors=0`. Peak RSS is 883.0–885.8 MiB, under 1 GiB, and finished time
is 8.43–8.77 s, under 10 s.

## Headless parity

`integration system_fonts named bold and symbol fallback match live page path`
in `crates/ae-shell-headless/media_tests.blood` passes: headless `render_html`
and `ae.page.render_live_document_view` produce byte-identical pixels for the
same named Arial regular/bold + Apple Symbols fallback document, and the bold
document produces different PNG bytes from regular. Log:
`headless-parity-test.log`.

Targeted package runs after the change: `ae-text` 258 passed; `ae-page` 128
picked (1 skipped) passed; `ae-shell-headless` 317 picked (1 skipped) passed;
`ae-shell` 237 passed; `blood check` ok.

Raw receipts and `/usr/bin/time -l` output: `wikipedia-{1,2,3}.{receipt,time}`;
screenshot: `wikipedia.png`.
