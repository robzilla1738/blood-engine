# Blood fuzz targets (`fuzz` package)

Blood edition of the Rust fuzz harnesses under `fuzz/fuzz_targets/*.rs` and
`fuzz/targets/jit_diff/main.rs`. The package is named `fuzz` (workspace member
`fuzz` in `blood-engine/workspace.blood`) and every source file shares the
`fuzz` namespace, so the public entry points are `fuzz.css_parse`,
`fuzz.html_parse`, `fuzz.ipc_schema_decode`, `fuzz.js_parse`, `fuzz.url_parse`,
`fuzz.wasm_decode`, and the `jit_diff` API/CLI.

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
invalid, malformed, invalid-UTF-8, unpaired-surrogate, malformed-WASM, and
invalid-IPC inputs. Each byte-oriented target also has a `(seed: u64, mut t:
std.Tape)` test compatible with `blood test --fuzz` (verified with
`blood test fuzz -k "css_parse taped totality" --fuzz 8`).

```sh
cd blood-engine
blood check fuzz
blood test fuzz
blood test fuzz --fuzz 8
```

## Dependencies

Workspace-internal only: `ae-css`, `ae-html`, `ae-ipc-schema`, `ae-jit`,
`ae-js-syntax`, `ae-js-vm`, `ae-testing`, `ae-url`, `ae-wasm`.

`ae-testing` is declared in `test_deps`, and the IPC target module
(`ipc_schema_decode.blood`) is in the manifest's `tests` `.Test` batch, because
`ae-testing` owns `pub fn main()` programs that grant `std.sys.Host`:
Blood 0.0.26 only grants program-root status to workspace members with zero
incoming ordinary `deps` edges, so listing `ae-testing` in `deps` would make
`blood check` refuse those existing mains. Keeping `ae-testing` in `test_deps`
and the IPC module in the `.Test` batch (whose `test_deps` are in scope) keeps
`blood check` clean while still calling the real
`ae.testing.ipc_fuzz.mutate_valid_frame_structured` at runtime.
