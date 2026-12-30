# Blood fuzz targets (`fuzz` package)

Blood edition of the Rust fuzz harnesses under `fuzz/fuzz_targets/*.rs` and
`fuzz/targets/jit_diff/main.rs`. The package is named `fuzz` (workspace member
`fuzz` in `blood-engine/workspace.blood`) and every source file shares the
`fuzz` namespace, so the public entry points are `fuzz.css_parse`,
`fuzz.html_parse`, `fuzz.ipc_schema_decode`, `fuzz.js_parse`, `fuzz.url_parse`,
`fuzz.wasm_decode`, the twenty-nine extended targets `fuzz.codec_image_decode`,
`fuzz.text_font_linebreak`, `fuzz.encoding_decode`, `fuzz.xml_parse`,
`fuzz.regex_parse`, `fuzz.shader_parse`, `fuzz.net_tls_x509_decode`,
`fuzz.net_quic_h3_decode`, `fuzz.css_selector_match`,
`fuzz.net_http1_h2_decode`, `fuzz.net_mime_cookie_decode`, `fuzz.pdf_extract`,
`fuzz.webidl_parse`, `fuzz.codec_exif_meta`, `fuzz.text_color_tables`,
`fuzz.net_proxy_decode`, `fuzz.net_dns_decode`, `fuzz.net_ocsp_crl_decode`,
`fuzz.pdf_filter_chain`, `fuzz.codec_bmp_ico_cmyk_gainmap`, `fuzz.text_woff_colrv1`,
`fuzz.regex_linear_heavy`, `fuzz.idl_parse_validate_generate`, `fuzz.ipc_v6_codec`,
`fuzz.extensions_manifest_match`, `fuzz.storage_idb_wire`,
`fuzz.net_tls_ct_crlite_ech`, `fuzz.pdf_render_parse`, `fuzz.css_shape_parse`,
and the `jit_diff` API/CLI.

The Rust `fuzz/` Cargo workspace remains the authoritative libFuzzer harness
definition; this Blood package mirrors its totality/invariant checks for the
Blood port so the same inputs and edge cases can be exercised without Rust
tooling.

## Target mapping

| Rust target | Blood entry point | Coverage |
| --- | --- | --- |
| `css_parse` | `fuzz.css_parse(data)` | lossy UTF-8 decode; `tokenize` → `serialize_tokens` → `tokenize`; component values, stylesheet rules, declarations; selector-list parse + `max_specificity` + `selectors.len`; `Stylesheet.parse` with `rules`/`style_rules`/`diagnostics`/`source_len` |
| `html_parse` | `fuzz.html_parse(data)` | lossy UTF-8; `parse_document` → `serialize_document` → `parse_document`; `scan_preloads`; fragments in Html/Svg/MathMl namespaces; `Tokenizer.from_units` + `tokenize_all_units` from little-endian UTF-16 pairs |
| `ipc_schema_decode` | `fuzz.ipc_schema_decode(data)` | raw bytes through kernel and renderer decoders; structure-aware `ae.testing.ipc_fuzz.mutate_valid_frame_structured` output through both decoders |
| `js_parse` | `fuzz.js_parse(data)` | lossy UTF-8 `parse_script` and `parse_module`; little-endian UTF-16 pairs through `parse_script_units` with `inherited_strict` false and true |
| `url_parse` | `fuzz.url_parse(data)` | lossy UTF-8 absolute `Url.parse`, `set_href`, relative resolution against http and file bases, every named setter, and `check_url_invariants` on every accepted URL |
| `wasm_decode` | `fuzz.wasm_decode(data)` | raw bytes into `Module.parse`; on success reads `import_entries`/`export_entries` lengths and `exported_memory_limits`/`exported_table_limits` for every export |
| `jit_diff` | `fuzz.jit_diff_*` + `fuzz.main` | full differential runner: SplitMix64 per-case streams, expression generator, Tier 0 vs Tier 1 bit-exact comparison, NaN payload accounting, deopt counting, minimization, reporting, option parser and CLI `main` |

### Extended Blood-only targets

The following targets cover Blood Engine parsers and state machines added after
the original seven Rust-mirrored targets. Each takes raw bytes, decodes them
lossily as UTF-8 where text is needed, validates structural invariants on
accepted results, and has deterministic edge-case tests plus a
`(seed: u64, mut t: std.Tape)` seeded run.

| Blood entry point | Coverage |
| --- | --- |
| `fuzz.codec_image_decode(data)` | `ae-codec`: `image_sniff`/`decode_image`/`decode_png`; image invariants (`width > 0`, `height > 0`, `rgba.len == width * height * 4 <= MAX_IMAGE_BYTES`); `inflate_zlib`/`inflate_raw`/`inflate_http_deflate`/`inflate_gzip` bounded by caps `0/64/4096`; `parse_icc_profile`, `extract_icc_profile`, `IccMatrixProfile.map_rgb`/`map_pixel`/`apply_rgba` |
| `fuzz.text_font_linebreak(data)` | `ae-text`: `Face.from_bytes` at indices 0/1 and `from_bytes_named`, face metadata/cmap/coverage/optional `instantiate`, `line_breaks` across all 5 × 3 CSS line-break/word-break option pairs with sorted boundary invariants, `line_break_opportunities`, UAX #9 `resolved_levels` (one level per scalar, `<= 125`), `parse_variation_settings`, generic-family classification, case transforms |
| `fuzz.encoding_decode(data)` | `ae-encoding`: label lookup in text and byte forms (equality + canonical-name round-trip + output encoding never UTF-16/replacement), BOM sniff, `determine_character_encoding` precedence, prescan/meta/XML extraction, legacy UTF-8 hooks, `TextEncoder` round-trip and `encode_into`, `TextDecoder` over arbitrary labels and representative label sweep (streaming split/finish/fatal reset) |
| `fuzz.xml_parse(data)` | `ae-xml`: `XmlParser.parse_document`/`parse_xhtml`, tree invariants (root element linked to document node, node accessors in/out of range), streaming `next_event` balance with 4096-byte expansion limit; malformed corpus and entity-expansion bomb tests |
| `fuzz.regex_parse(data)` | `ae-regex`: `Flags.parse`, `RegExp.validate`/`compile` agreement on both acceptance and diagnostics, compiled metadata (`source`, flags, engine kind, named groups), bounded exec/test invariants (`start <= end <= utf16 len`, `groups.len == group_spans.len == group_count + 1`) |
| `fuzz.shader_parse(data)` | `ae-shader`: bounded WGSL/GLSL parse for all stages, `validate_module`, `emit_msl`, `emit_spirv` + `validate_spirv` summary invariants; raw little-endian byte chunks through `validate_spirv` |
| `fuzz.net_tls_x509_decode(data)` | `ae-net` TLS/X.509: handshake split and all TLS 1.3 message-body/complete decoders, extension decoders for every extension payload, QUIC transport parameters at TLS extension layer; X.509 certificate/CRL/OCSP DER parsing with field invariants, PEM decoding, hostname matching, ECDSA/RSA-PSS/SPKI helpers, civil-time helpers |
| `fuzz.net_quic_h3_decode(data)` | `ae-net` QUIC/H3: QUIC/H3 varint minimal round-trips, HTTP/3 `H3Frame.parse_all` + serialize round-trip, QPACK int/string/decode/encode round-trip, HPACK encoder/decoder + dynamic-table cap, Huffman encode/decode round-trip, QUIC long/short/retry/version-negotiation headers, coalescing split bound, frame decode/encode, transport-parameter decode/validate/canonical re-encode and negotiation |
| `fuzz.css_selector_match(data)` | `ae-css` + `ae-style`: strict, forgiving, relative, and restrictive selector-list parsing and An+B parsing over lossy text; selector-list/relative-selector metadata and specificity invariants; deterministic matching against a fixed element tree |
| `fuzz.net_http1_h2_decode(data)` | `ae-net` HTTP/1.1 + HTTP/2: request/response head parse with canonical serialize/reparse round-trip, body framing, bounded chunked decode/encode, `Http1Reader` responses and `HEAD`, HTTP/2 frame decode/validate/serialize, RFC 9218 priority parse/serialize round-trip, and `H2Connection` client/server event and output-frame invariants |
| `fuzz.net_mime_cookie_decode(data)` | `ae-net` MIME/cookies/headers: `MimeType.parse` with serialize/reparse/minimize/charset invariants, `parse_set_cookie` field invariants across host/path/secure/time combinations, cookie store round-trip, `parse_cookie_date` bounds, `HeaderName`/`HeaderValue` validation and round-trips |
| `fuzz.pdf_extract(data)` | `ae-pdf`: `extract_text` over arbitrary bytes, bounded generated single-page PDFs with hex-string content streams (exact Latin-1 extraction and UTF-16BE BOM handling), output-size bound, input-selected truncation, and the `MAX_PDF_BYTES` file limit |
| `fuzz.webidl_parse(data)` | `ae-webidl`: `bindings_from_idl` over lossy text and a comment-wrapped variant; accepted binding map/descriptor name agreement, member interface ownership, exposure/accessor/query totality, DOMJIT error path, and `core_dom_bindings` invariants |
| `fuzz.codec_exif_meta(data)` | `ae-codec`: `exif_parse_tiff`, `extract_exif_metadata`, `extract_exif_orientation`, and `exif_orientation_inverse` over arbitrary bytes; accepted metadata respects `MAX_EXIF_ENTRIES`/`MAX_EXIF_IFDS`, tag/`tag_in` lookups and all `ExifValue` accessors are total, and orientation is always in 1..=8; generated little/big-endian TIFF headers exercise data-controlled directories and inline Orientation round-trips |
| `fuzz.text_color_tables(data)` | `ae-text`: builds fonts from the builtin monospaced face with COLR/CPAL tables carrying arbitrary split/table bytes; accepted faces exercise `colr_version`, `color_layers`, `is_color_glyph`, `cpal_palette_count`/`entries`/`palette`, and the `Font` wrappers across in/out-of-range indices; deterministic COLR v0/CPAL v1 tables sourced from input bytes assert exact layer records and BGRA-to-RGBA conversion |
| `fuzz.net_proxy_decode(data)` | `ae-net`: `parse_pac_result`/`ProxySettings.from_pac_result`/`from_url`, `with_basic_auth`, bypass CSV parsing and `should_bypass` (IPv4/IPv6 CIDR, domain/port wildcards), dedicated HTTPS proxy TLS config (`with_tls_config`/`proxy_tls_config`), `connect_request` authority/header validation, and RFC 1928/1929 SOCKS5 greeting/method/auth/connect request/reply codecs over arbitrary bytes and lossy text |
| `fuzz.net_dns_decode(data)` | `ae-net`: `build_query`/`build_query_with_edns` round-trip through `parse_edns` with data-derived EDNS payload/version/DO/options, `dns_extended_rcode` composition, `parse_edns`/`parse_response` over arbitrary bytes (including compression loops), and `doh_request_body`/`doh_get_target` helpers without network calls |
| `fuzz.net_ocsp_crl_decode(data)` | `ae-net`: `x509_parse_crl`/`x509_parse_ocsp_response` with field invariants, OCSP nonce/freshness/signature/status helpers, PEM block/certificate decoding, atomic `X509RevocationMaterial` add/clear/`refresh_from_pem`/`refresh_from_der` snapshot behavior, `x509_build_ocsp_request`/`_with_nonce`/`_full` and requestorName wrapping for accepted certificates, and civil-time/ECDSA helpers |
| `fuzz.pdf_filter_chain(data)` | `ae-pdf`: generated single-page PDFs whose content stream is encoded with ASCIIHex, ASCII85, RunLength, stored-zlib Flate, and an ASCIIHex→RunLength chain assert exact extracted text; arbitrary bytes drive data-selected filter names, `/DecodeParms` predictor parameters, filter arrays, malformed filter/DecodeParms shapes, and input-selected truncation through `extract_text` |
| `fuzz.codec_bmp_ico_cmyk_gainmap(data)` | `ae-codec`: BMP/ICO generation and exact pixel decode, pinned CMYK JPEG and gain-map application, arbitrary `image_sniff`/`decode_image`/`extract_exif_orientation`/`applied_orientation`/`decode_animation`/`extract_gain_map`, orientation inverse, and `fit_within`/`downscale_image` dimension invariants |
| `fuzz.text_woff_colrv1(data)` | `ae-text`: arbitrary bytes through `decode_woff1_with`/`decode_woff2_with` with bounded decompression; generated WOFF1/WOFF2 containers built from the builtin font must decode to a usable face; COLR v1/CPAL, SVG, and sbix tables wrapped into the builtin SFNT exercise palette, `has_color_glyph`, `svg_glyph`, and `bitmap_glyph` APIs |
| `fuzz.regex_linear_heavy(data)` | `ae-regex`: hostile nested-quantifier patterns on bounded haystacks for the linear NFA, compiled backtracker, normalized character classes, Unicode properties, lookaround, inline modifiers, and backreferences; `validate`/`compile` agreement and match span/capture invariants over lossy text |
| `fuzz.idl_parse_validate_generate(data)` | `ae-idl`: lossy text and the pinned `FuzzPing` interface through `parse_file`/`validate`, schema metadata invariants, `generate_vest_specs` map checks, `to_snake_case` lowercasing, and truncated/prefixed fixture error paths; deterministic tests also exercise `generate_rust_modules` under `provide { std.sys.Host }` |
| `fuzz.ipc_v6_codec(data)` | `ae-ipc-schema`: every generated decoder/trace/encoder across all 15 interfaces and 28 directional groups with input-derived handles (canonical byte/handle round-trip for modern groups, header-suffix round-trip for legacy v1/v5), plus the hand-written legacy bridge, `validate_version_range`, `negotiate_version`, and v1/v5 message round-trips |
| `fuzz.extensions_manifest_match(data)` | `ae-extensions`: manifest JSON parsing and pinned MV3 manifest, match-pattern parse/match, redirect validation, declarative rule construction and domain filters, storage quotas/isolation, content-script registry planning, and native-message frame/JSON codecs; deterministic tests also exercise `FilterEngine.intercept` and isolated-host runtime messaging |
| `fuzz.storage_idb_wire(data)` | `ae-storage`: `IdbKey` constructors, `validate`/`encode`/`decode` canonical round-trip and `spec_cmp` ordering agreement, key paths parse/encode/decode, `IdbKeyRange` edges/`single`, arbitrary command/event decode and canonical re-encode round-trip, `encode_events_within` truncation, and generated command/event batches |
| `fuzz.net_tls_ct_crlite_ech(data)` | `ae-net`: CT `parse_sct_list`/`build_sct_signed_input`/`verify_certificate_transparency`, CRLite `build`/`check`/`encode`/`decode` exact partition and stale/uncovered behavior, ECH config parsing/policy validation/acceptance, and HTTPS SVCB `ech` selection |
| `fuzz.pdf_render_parse(data)` | `ae-pdf`: `page_count`/`page_display_list`/`render_page` over arbitrary bytes, generated single-page PDFs with input-derived text and path operators, display-list operation/run/item bounds and finiteness, raster size/pixel bounds and out-of-bounds access, and scale validation |
| `fuzz.css_shape_parse(data)` | `ae-css`: `parse_component_values_str`, `parse_shape_outside`/`parse_shape_margin`, `transpose_shape_outside`/`transpose_corner_radius_tokens`, generated valid `circle`/`ellipse`/`inset`/`polygon`/`path`/`shape` strings, and malformed shape rejection |

### URL invariants and continuation checks

`fuzz.check_url_invariants` mirrors the Verus structural invariants asserted by
the Rust fuzz target:

- special non-`file` URLs have a non-empty host;
- an accepted port is never the scheme's default port;
- `file:` URLs have no credentials and no port.

It also checks `port_or_known_default` agreement with `default_port` for empty
ports, matching the extended `check_structural_invariant` in
`crates/ae-url/tests/verus_model_conformance.rs` (the 80-line Rust fuzz target
ends at the setter block). The deterministic tests exercise the same kind of
percent-encoding, UTF-8, host, port, and relative-resolution edge corpus as that
Verus conformance bridge, plus invalid UTF-8 and raw unpaired-surrogate byte
inputs.

### `jit_diff` notes

The `fuzz/targets/jit_diff` runner was feasible to port and is included rather
than left as a gap:

- `JitDiffOptions`, `jit_diff_parse_args`, `jit_diff_parse_u64`,
  `jit_diff_help_requested` mirror `Options::{default,parse}` and `parse_u64`.
- `JitRng`, `jit_case_rng`, `jit_generate_case`, `jit_generate`,
  `jit_reductions`, `JitExpected`, `jit_diff_diverges`,
  `jit_diff_nan_payload_diff` port the SplitMix64 stream, literal pools,
  special values, AST rendering, reductions, and bit-exact comparison rules.
- `JitOracle` recycles its `ae.js.vm.Realm` every 2,048 evaluations, probes
  `1/value < 0` for `-0`, and parses completion text with `std.num.parse_f64`.
- `JitOracle.check` calls `ae.jit.emit` inside `provide { std.sys.Random.Fixed }`
  so the harness is deterministic in tests and needs no host randomness grant;
  the emitted value comparison is unchanged. `ae.jit.exact_i64` supplies the
  shared exact-integer rule (the Rust harness had a private copy).
- `jit_diff_run` returns `JitRun { stats, output }`; `main` parses
  `std.os.args()` and prints the report, returning the process exit status.

## Tests

`*_tests.blood` files hold deterministic tests with representative valid,
invalid, malformed, invalid-UTF-8, unpaired-surrogate, malformed-WASM,
malformed-codec/font/XML/shader/TLS/X.509/QUIC/PDF/selector/WebIDL inputs. Each
of the 36 seeded targets (including `jit_diff`'s tape-driven expression test)
has a `(seed: u64, mut t: std.Tape)` test compatible with `blood test --fuzz`
(`blood test fuzz --fuzz 8` runs all 36 seeded targets with 8 cases each; the
95 non-seeded tests are skipped in fuzz mode). The package has 131 tests total
(7 original targets + 29 extended targets = 36 seeded, plus 95 deterministic
tests).

### Previously exposed upstream bugs (fixed)

Fuzzing exposed two non-ASCII byte-indexing traps in crate code; both have
since been fixed with regression tests, and the fuzz targets now exercise the
raw text directly without projections:

- `ae.text.parse_variation_settings`: `trim_css_end_at` called
  `std.text.decode_char(text, end - 1)` at a non-character boundary when the
  last scalar was multibyte (trap `requires_violation`); fixed in `ae-text`.
- `ae.net.x509_dns_matches`: byte slicing assumed ASCII boundaries and trapped
  `utf8_boundary` on non-ASCII host/pattern text; fixed in `ae-net`.

```sh
cd blood-engine
blood check fuzz
blood test fuzz
blood test fuzz --fuzz 8
```

## Dependencies

Workspace-internal only: `ae-codec`, `ae-css`, `ae-encoding`, `ae-extensions`,
`ae-html`, `ae-idl`, `ae-ipc-schema`, `ae-jit`, `ae-js-bytecode`, `ae-js-syntax`,
`ae-js-vm`, `ae-net`, `ae-pdf`, `ae-regex`, `ae-shader`, `ae-storage`,
`ae-style`, `ae-text`, `ae-url`, `ae-wasm`, `ae-webidl`, `ae-xml`, plus
`ae-testing` in `test_deps`.

`ae-testing` is declared in `test_deps`, and the IPC target module
(`ipc_schema_decode.blood`) is in the manifest's `tests` `.Test` batch, because
`ae-testing` owns `pub fn main()` programs that grant `std.sys.Host`:
Blood 0.0.26 only grants program-root status to workspace members with zero
incoming ordinary `deps` edges, so listing `ae-testing` in `deps` would make
`blood check` refuse those existing mains. Keeping `ae-testing` in `test_deps`
and the IPC module in the `.Test` batch (whose `test_deps` are in scope) keeps
`blood check` clean while still calling the real
`ae.testing.ipc_fuzz.mutate_valid_frame_structured` at runtime.
