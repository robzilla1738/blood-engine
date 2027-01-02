# Blood fuzz targets (`fuzz` package)

Blood edition of the Rust fuzz harnesses under `fuzz/fuzz_targets/*.rs` and
`fuzz/targets/jit_diff/main.rs`, aligned to upstream Aux Engine parity target
`80d9660b`. The package is named `fuzz` (workspace member `fuzz` in
`blood-engine/workspace.blood`) and every source file shares the `fuzz`
namespace.

The package contains **88 total targets**: all **62 upstream libFuzzer targets**
at `80d9660b` (upstream has 62, not the 42 in the earlier plan note), plus the
**26 Blood-only targets** `jit_diff` and the extended targets listed below:
`codec_image_decode`, `codec_exif_meta`, `codec_bmp_ico_cmyk_gainmap`,
`css_selector_match`, `css_shape_parse`, `extensions_manifest_match`,
`idl_parse_validate_generate`, `ipc_v6_codec`, `net_dns_decode`,
`net_http1_h2_decode`, `net_mime_cookie_decode`, `net_ocsp_crl_decode`,
`net_proxy_decode`, `net_quic_h3_decode`, `net_tls_ct_crlite_ech`,
`net_tls_x509_decode`, `pdf_extract`, `pdf_filter_chain`, `pdf_render_parse`,
`regex_linear_heavy`, `storage_idb_wire`, `text_color_tables`,
`text_font_linebreak`, `text_woff_colrv1`, and `webdriver_http_bidi_parse`.

The Rust `fuzz/` Cargo workspace remains the authoritative libFuzzer harness
definition; this Blood package mirrors its totality/invariant checks for the
Blood port so the same inputs and edge cases can be exercised without Rust
tooling. All 82 upstream seed files are copied under `fuzz/seeds/` for the
42 targets that shipped seeds. `fuzz/registry.json` classifies all 56 crates
(30 parser crates, 26 non-parser crates) and all 88 targets, and
`blood run xtask -- fuzz-coverage` verifies the registry (Blood edition of the
upstream coverage check; the cargo-fuzz-specific upstream `farm.py` /
`test_farm.py` are not ported and are listed as a gap below).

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

### Upstream 80d9660b parity targets (62/62 ported)

Every upstream `fuzz/fuzz_targets/*.rs` target has a Blood entry point of the
same name in `fuzz/<target>.blood` with deterministic and seeded tests in
`fuzz/<target>_tests.blood`:

- **Web core:** `html_parse`, `css_parse`, `style_parse`, `svg_parse`,
  `url_parse`, `js_parse`, `js_bytecode_decode`, `regex_parse`,
  `wasm_decode`, `webidl_parse`, `xml_parse`, `xslt_parse`,
  `encoding_decode`, `data_url_decode`, `pdf_parse`
- **Networking & security headers:** `http1_parse`, `h2_decode`, `h3_decode`,
  `hpack_decode`, `qpack_dyn_decode`, `cookies_parse`,
  `csp_security_parse`, `http_cache_parse`, `net_protocols_parse`,
  `mime_parse`
- **Images, compression, fonts:** `image_decode`, `image_png_decode`,
  `image_jpeg_decode`, `image_webp_decode`, `image_gif_decode`,
  `image_bmp_decode`, `image_ico_decode`, `img_apng`, `img_avif`,
  `img_gainmap`, `img_jxl`, `compression_decode`, `font_opentype_parse`,
  `font_woff_decode`
- **Runtime, storage & IPC:** `agent_replay_decode`, `gc_snapshot_decode`,
  `extensions_parse`, `structured_clone_decode`, `storage_durable_decode`,
  `shader_parse`, `kernel_bulk_ledger`, `ipc_schema_decode`, `ipc_recv_long`,
  and the 15 generated schema targets `ipc_a11y`, `ipc_clipboard`,
  `ipc_control`, `ipc_dev_tools`, `ipc_dialogs`, `ipc_extensions`,
  `ipc_frame`, `ipc_gpu`, `ipc_input`, `ipc_legacy_v1`, `ipc_legacy_v5`,
  `ipc_loader`, `ipc_permissions`, `ipc_storage`

Blood-only additions for 80d9660b feature coverage at the end of this README's
extended table include Brotli/compression, WOFF2 decoding, image codecs,
PDF filters/rendering, SVG parsing, deep CSS/HTML seeds, IPC v6 generated
codecs, and the WebDriver HTTP/BiDi transport target.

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

| `fuzz.webdriver_http_bidi_parse(data)` | `ae-devtools`: `webdriver_parse_http_request` with header lookup and session-id path extraction, `webdriver_render_http_response`, `WebDriverError.to_json_body`, `webdriver_websocket_handshake`/`webdriver_websocket_accept`, and WebSocket/BiDi frame decoding via `WsDecoder` |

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
malformed-codec/font/XML/shader/TLS/X.509/QUIC/PDF/selector/WebIDL inputs,
malformed Brotli/zlib/WOFF2/image/PDF/SVG/IPC/WebDriver frames, and seeded
tape runs. Each of the 88 targets has exactly one
`(seed: u64, mut t: std.Tape)` test compatible with `blood test --fuzz`
(`blood test fuzz --fuzz 8` runs all 88 seeded targets with 8 cases each; the
174 non-seeded tests are skipped in fuzz mode). The package has **262 tests
total**: 88 seeded and 174 deterministic; all 131 pre-existing tests are
preserved.

### Registry, seeds, coverage, and remaining gaps

- **Target count:** upstream `80d9660b` has 62 libFuzzer targets plus the
  standalone `jit_diff` differential binary; Blood has all 62 upstream-named
  targets, `jit_diff`, and 25 additional extended targets (88 target files).
- **Seeds:** all 82 upstream files under `fuzz/seeds/**` are copied verbatim
  into `blood-engine/fuzz/seeds/**` (42 target directories).
- **Registry:** `fuzz/registry.json` uses schema
  `blood-engine/fuzz-registry/1` and records the upstream mapping alongside the
  Blood mapping; `blood run xtask -- fuzz-coverage` validates all 56 crates,
  all 88 targets, namespace references, and forbidden-marker absence.
- **Partial API differences (not stubs):**
  - `data_url_decode`: Blood `ae-runtime` exposes `sniff_format`,
    `decode_image`, `decode_data_url`, and `parse_dimension_attribute`; the
    upstream `parse_data_url_bytes` helper has no Blood counterpart, so that
    one call is omitted and the remaining four are exercised.
  - `http_cache_parse`: Blood does not expose `strong_validator`/`age_value` as
    free functions; the target exercises `parse_http_date`, range/multipart
    parsing, `Headers`, `freshness_lifetime`, and
    `CacheEntry.stale_while_revalidate_seconds`.
  - `storage_durable_decode`: Blood's durable store uses a different on-disk
    WAL/data layout and needs explicit `std.sys.Fs`/`Env` capabilities, which
    the pure fuzz runner cannot grant. The seeded `storage_durable_decode`
    target drives the pure `Store`/`Transaction`/`Store.restore` durable core;
    the deterministic `storage_durable_decode_fs`/`_in` helpers write the
    upstream-named snapshot/WAL/meta/head/rev files and open both
    `DurableStore` and `DurablePartition`, including a prepared valid store.
  - `kernel_bulk_ledger`: Blood has no `ae.kernel.fuzz_bulk_ledger` helper. The
    pure seeded target drives the public `BulkLedger` API (`admit`, `sent`,
    `expire`, `cancel`, `forget_view`, `release`, accounting) with generated
    legacy v5 messages; `kernel_bulk_ledger_stream` adds the `std.sys.Clock`
    stream-rule `receive` checks in deterministic tests.
  - Generated `ipc_*` targets: Blood decodes arbitrary bytes and input-derived
    handles, traces, and asserts canonical re-encoding (legacy v1/v5 compare
    the header suffix); deterministic tests round-trip one valid message in
    each direction from the generated contract corpus. Upstream also generates
    randomized valid messages with a Cursor; that generator is not duplicated.
  - `ipc_recv_long`: the pure seeded target exercises sealed bulk-command and
    legacy v5 payload decoding; `ipc_recv_long_channels` performs the
    `std.sys.Unix`/`Net`/`Clock` socket `send_long`/`recv_long` round-trip and
    malformed multi-frame probes with `recv_long_within` (10 ms deadline) in
    deterministic tests.
  - `img_avif` / `img_jxl`: Blood validates AVIF/JXL containers and fails
    closed with typed `CodecError.Unsupported`; the targets exercise that
    validation rather than pixel decode.
  - `webdriver_http_bidi_parse`: full `webdriver_bidi_dispatch` needs a host
    `WebDriverBackend`; the target covers HTTP parsing/rendering, error JSON,
    session path extraction, WebSocket handshake, and inbound WebSocket/BiDi
    frame decoding; full dispatch remains covered by `ae-devtools` tests.
- **Not ported (blocked / harness-specific):** upstream `fuzz/farm.py`,
  `fuzz/test_farm.py`, `fuzz/Cargo.toml`, and `cargo-fuzz` coverage/minimization
  rely on Rust nightly + libFuzzer and have no Blood equivalent in 0.0.26.
  Blood uses `blood test fuzz --fuzz N` for seeded execution and
  `blood run xtask -- fuzz-coverage` for registry coverage; Rule-10 redaction and
  libFuzzer artifact minimization remain Rust-side only.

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

Workspace-internal only: `ae-agent`, `ae-base`, `ae-codec`, `ae-css`,
`ae-devtools`, `ae-encoding`, `ae-extensions`, `ae-gc`, `ae-html`, `ae-idl`,
`ae-ipc`, `ae-ipc-schema`, `ae-jit`, `ae-js-bytecode`, `ae-js-syntax`, `ae-js-vm`,
`ae-kernel`, `ae-layout`, `ae-net`, `ae-pdf`, `ae-regex`, `ae-runtime`,
`ae-shader`, `ae-storage`, `ae-storage-kv`, `ae-style`, `ae-text`, `ae-url`,
`ae-wasm`, `ae-webidl`, `ae-xml`, `ae-xslt`, plus `ae-testing` in `test_deps`.

`ae-testing` is declared in `test_deps`, and the IPC target module
(`ipc_schema_decode.blood`) is in the manifest's `tests` `.Test` batch, because
`ae-testing` owns `pub fn main()` programs that grant `std.sys.Host`:
Blood 0.0.26 only grants program-root status to workspace members with zero
incoming ordinary `deps` edges, so listing `ae-testing` in `deps` would make
`blood check` refuse those existing mains. Keeping `ae-testing` in `test_deps`
and the IPC module in the `.Test` batch (whose `test_deps` are in scope) keeps
`blood check` clean while still calling the real
`ae.testing.ipc_fuzz.mutate_valid_frame_structured` at runtime.
