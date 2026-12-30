# ae-url Blood port — status

Blood 0.0.26 edition of `crates/ae-url` (namespace `ae.url`), updated against
upstream Rust Aux Engine commit `80d9660b` (URLSearchParams `parse_query`,
WPT `url_search_params.rs`, `urltestdata-javascript-only.json`, and Kani
harness updates).

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `lib_tests.blood` | Complete. Added the doubled-`??` search/query assertions to `lib_tests.blood`. |
| `src/search_params.rs` | `search_params.blood`, `search_params_tests.blood` | Complete. Added `UrlSearchParams.parse_query(query)` (no leading-`?` strip) for the URL getter; added the full WPT `URLSearchParams` row suite as three Blood tests (78 rows total, same rows as upstream `tests/url_search_params.rs`). |
| `src/parser.rs` | `parser.blood` | Complete. `Url.search_params` now calls `parse_query` on the raw query, matching WHATWG URL §6.2. |
| `src/percent.rs`, `src/host.rs`, `src/idna_data.rs`, `src/nfc_data.rs`, `src/psl_data.rs`, `src/punycode.rs`, `src/origin.rs`, `src/util.blood` | matching `*.blood` | Complete; unchanged by `80d9660b`. |
| `tests/wpt_rows.rs` | embedded corpus tests (`urltestdata_corpus_tests.blood`, `idna_corpus_tests.blood`, `toascii_corpus_tests.blood`, `percent_encoding_corpus_tests.blood`, `setter_tests.blood`, `whatwg_edge_tests.blood`) | Updated. The embedded `urltestdata.json` corpus now checks `searchParams` through `url.search_params()`; added the 3 `urltestdata-javascript-only.json` rows after the WHATWG Infra scalar-value-string conversion (lone surrogates → U+FFFD, `U+D801 U+DFFE` → `U+107FE`), bringing the embedded corpus to 979 rows. |
| `src/kani_proofs.rs` | `kani_proofs.blood` | Executable mirror updated: `kani_percent_decode_is_total` now asserts decoded length never expands, and `kani_ipv4_parse_accepts_valid` is added alongside the over-range rejection harness. |

## URLSearchParams row coverage

The 78 rows from upstream `crates/ae-url/tests/url_search_params.rs` are
partitioned across three Blood test blocks by source group:

| Group | Rows |
|---|---:|
| constructor (`urlsearchparams-constructor.any.js`) | 31 |
| append/accessor/stringifier rows | 26 |
| sort + URL search/searchParams rows | 21 |
| **Total** | **78** |

Rows the Rust API deliberately does not provide (live `url.searchParams`
identity/iteration mutation, Web IDL `USVString` coercion from arbitrary JS
values) remain owned by the JS binding in `ae-js-vm` and are not claimed here,
matching upstream's test comment.

## Blood adaptations

- **Corpus runner shape.** The Rust `tests/wpt_rows.rs` harness parses JSON at
  runtime; the Blood edition embeds the same pinned corpus rows as typed
  `PUrlCase` values in `urltestdata_corpus_tests.blood`. The three
  JavaScript-only rows are represented after the same `corpus_scalar`
  conversion Rust applies (Blood `str` cannot hold lone surrogates).
- **Kani.** Blood has no Kani toolchain integration; the proof obligations are
  kept as executable predicate mirrors over concrete witnesses, as before.
- **Error type.** `search_params_tests.blood` uses a private `UspFailure`
  `std.Show` error for its row assertion, with the measured rows retained as a
  `Vec<UspRow>`.

## Verification

- Rust reference test count at `80d9660b`: **53 `#[test]`** attributes
  (including the 1 new `tests/url_search_params.rs` test measuring 78 rows);
  Kani proof harnesses are not `#[test]`s.
- Blood: **72 test blocks, 72 passed, 0 failed, 0 skipped, 0 refused**
  (including the 3 new `search_params_tests.blood` blocks covering all 78
  rows, 1 new Kani-mirror test, and existing corpus/edge suites).
- `blood check crates/ae-url` — ok
- `blood lint crates/ae-url` — `ok: 0 lint findings`
- `blood test crates/ae-url` — 72 passed
- `blood check` (workspace) — ok

## Remaining gaps

- The runtime WPT corpus runner reads `.corpora/wpt/url` in Rust; Blood uses
  the embedded snapshots, so refreshing the corpus requires regenerating
  `urltestdata_corpus_tests.blood` (all 979 embedded rows currently pass,
  including the 3 JavaScript-only rows).
- `tests/wpt_rows.rs`'s machine-readable `$AUX_WPT_REPORT` JSON output is not
  emitted from Blood tests; row counts are asserted in the test suites and
  recorded here.
