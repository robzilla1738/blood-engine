# ae-idl Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-idl` at Rust reference
commit `80d9660b` (namespace `ae.idl`, package `ae-idl`).

## Ported surface

| Rust module | Blood file | Status |
| --- | --- | --- |
| `src/ast.rs` | `ast.blood` | Complete: all AST structs, enums, `LenWidth.vest_len`. |
| `src/parser.rs` | `parser.blood` | Complete: byte lexer, recursive-descent parser, `ParseError`, `parse_file`. |
| `src/validate.rs` | `validate.blood` | Complete: `ValidationError`, `Schema`, `TypeKind`, `ResolvedInterface`, `validate`, `to_snake_case`, cycle detection, transitive owned/float analysis. |
| `src/codegen_rust.rs` | `codegen_rust.blood` | Complete: `generate_rust_modules`, `wire.rs`/`mod.rs`/per-interface Rust codecs, handler traits, trace decoders, generated tests. |
| `src/codegen_fuzz.rs` | `codegen_fuzz.blood` | Complete: `generate_fuzz_targets` and embedded `FUZZ_PREAMBLE`. |
| `src/codegen_vest.rs` | `codegen_vest.blood` | Complete: `generate_vest_specs`. |
| `src/lib.rs` | `lib.blood` | Complete: `IdlError`, `compile_dir`, `write_files`, `check_files`, `format_rust`, `CRATE_NAME`. |
| `src/main.rs` | `main.blood` | Complete CLI: `--input`, `--emit`, `--check`, `--fuzz-out`, `--vest-out`. |

No stubs, `todo!`, panics, or `unsafe` were added.

## API adaptations

- Rust `Path`/`PathBuf` parameters and paths are `str`; filesystem entry points
  (`compile_dir`, `write_files`, `check_files`) carry `needs { std.sys.Fs }`.
- `format_rust`, `generate_rust_modules`, and `generate_fuzz_targets` carry
  `needs { std.sys.Process }`; `format_rust` spawns `rustfmt --edition 2024
  --emit stdout` over pipes and returns the unformatted source when `rustfmt`
  is missing or exits non-zero, matching the Rust fallback.
- `main` (`ae.idl.main`) carries `needs { std.sys.Env, std.sys.Fs,
  std.sys.Stdio, std.sys.Process }`.
- `std::collections::BTreeMap`/`BTreeSet` map to `std.BTreeMap`/`std.BTreeSet`
  so generated file and interface iteration order stays sorted.
- `usize` maps to `u64`; `Display`/`Error` map to `std.Show`; `Box<TypeExpr>`
  maps to Blood `Box<TypeExpr>`; `Schema.resolve_type` returns owned
  `(module, type_name, kind)` tuple values instead of borrowed references.
- `ParseError`/`TokenKind` debug text is reproduced with a small Rust-compatible
  string debug formatter for parser diagnostics.

## Tests

- Rust reference tests at `80d9660b`: **6** (`#[test]` functions in
  `crates/ae-idl/src/lib.rs`; no Rust integration tests).
- Blood port: **6** tests in `lib_tests.blood`, all ported with the same inputs
  and assertions:
  `rejects_unbounded_collections`, `rejects_unowned_handle_and_owned_non_handle`,
  `rejects_duplicate_tags_and_interface_ids`,
  `rejects_version_zero_and_zero_bound_and_cycles`,
  `propagates_owned_handle_transitiveness_and_omits_clone`,
  `emits_legacy_header_len16_vest_and_handshake_fuzz_guards`.
  The two codegen tests provide `std.sys.Host` for the `Process` effect used by
  `format_rust`.
- Differential check against the Rust reference compiled from `80d9660b`:
  generated `wire.rs`, `mod.rs`, per-interface Rust codecs, fuzz targets, and
  Vest specs matched byte-for-byte on the test schemas plus a combined schema
  exercising all primitives, ids, handles, enums with payloads, options, vecs,
  imports, floats, handshakes, and legacy headers. CLI success and error
  messages matched except the OS-error suffix noted below.

## Remaining gaps

- Filesystem error text uses `std.sys.IoKind.message(kind)`; Rust's
  `std::io::Error` appends `(os error N)` on Unix, so the unreadable/missing
  file CLI diagnostics omit that suffix. Error classification and exit status
  match.
- `compile_dir` selects regular directory entries (`DirEntry.kind` `.File`);
  Rust `Path::is_file()` also follows symlinks to files, so a symlinked
  `.aeidl` file is skipped rather than followed.
- No other behavioral gaps found.
