# ae-encoding Blood port — status

Blood 0.0.26 edition of `crates/ae-encoding` (namespace `ae.encoding`), updated
against upstream Rust Aux Engine commit `80d9660b` (`tests/wpt_encoding.rs`
added in `c9ea729c5`).

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `lib_tests.blood` | Complete; unchanged by `80d9660b`. |
| `src/labels.rs` | `labels.blood` | Complete; unchanged. |
| `src/sniff.rs` | `sniff.blood`, `sniff_tests.blood` | Complete; unchanged. |
| `src/change.rs` | `change.blood`, `change_tests.blood` | Complete; unchanged. |
| `src/stream.rs` | `stream.blood`, `stream_tests.blood` | Complete; unchanged. |
| `src/codec.rs` | `codec.blood`, `multibyte_codec_tests.blood` | Complete; unchanged public API. |
| `src/encoding_data.rs` (generated tables) | `encoding_data.blood` | Fixed a real gap surfaced by the new WPT corpus: `single_byte_table_value` lacked the `.Iso88598 => SB_ISO88598` arm and returned U+0000 for every high byte of ISO-8859-8; all 11 labels now decode their real table. |
| `tests/wpt_encoding.rs` | `wpt_encoding_tests.blood`, `testdata/wpt_encoding/` | Complete row-for-row port: vendored `encodings.js` and `single-byte-decoder.js` from the pinned WPT corpus; parser and all row groups (labels, replacement rejection, invalid labels, single-byte tables, fatal, API basics, BOM, ignoreBOM, streaming windows, EOF, UTF-16 surrogates) execute through the shipped `TextDecoder`. |
| `tests/html5lib_encoding.rs` | `html5lib_encoding_tests.blood`, `testdata/encoding/` | Complete; existing corpus still green. |

## WPT rows measured

The ported WPT runner measures **3889 rows**, the same row count as the upstream
`crates/ae-encoding/tests/wpt_encoding.rs` runner:

| Source | Rows |
|---|---:|
| `textdecoder-labels.any.js` | 222 |
| `api-replacement-encodings.any.js` | 6 |
| `api-invalid-label.any.js` | 3420 |
| `single-byte-decoder.any.js` | 168 |
| `textdecoder-fatal.any.js` | 37 |
| `api-basics.any.js` | 4 |
| `textdecoder-byte-order-marks.any.js` | 3 |
| `textdecoder-ignorebom.any.js` | 3 |
| `textdecoder-streaming.any.js` | 15 |
| `textdecoder-eof.any.js` | 1 |
| `textdecoder-utf16-surrogates.any.js` | 10 |
| **Total** | **3889** |

The fixture files are vendored under `crates/ae-encoding/testdata/wpt_encoding/`
so the package stays self-contained; the test reads them through
`std.sys.Fs` with `provide { std.sys.Host }`, matching the existing html5lib
corpus test pattern.

## Blood adaptations

- **Test error type.** `wpt_encoding_tests.blood` uses a private `WeFailure`
  struct implementing `std.Show` instead of `Result<(), String>` for the
  top-level test assertion.
- **No JS/browser harness.** As upstream documents, rows needing `TextEncoder`
  `USVString` coercion, `ReadableStream` wrappers, or iframe
  `document.characterSet` are not claimed; only the pure `TextDecoder`/table
  rows are measured.

## Verification

- Rust reference test count at `80d9660b`: **50 `#[test]`** attributes
  (`src` tests plus the 1 new `tests/wpt_encoding.rs` test measuring 3889
  rows).
- Blood: **68 test blocks, 68 passed, 0 failed, 0 skipped, 0 refused**;
  the WPT test block measures and passes all **3889 rows**. Blood has 18
  additional pre-existing tests beyond the Rust attribute count (inline
  Blood tests for existing coverage).
- `blood check crates/ae-encoding` — ok
- `blood lint crates/ae-encoding` — `ok: 0 lint findings`
- `blood test crates/ae-encoding` — 68 passed
- `blood check` (workspace) — ok

## Remaining gaps

- No functional gaps for the claimed WPT `TextDecoder`/label/index row set at
  `80d9660b`: all 3889 rows pass after the ISO-8859-8 table fix.
- Browser-only WPT rows (JS value coercion, streams, iframe/document charset)
  remain unclaimed exactly as upstream states.
