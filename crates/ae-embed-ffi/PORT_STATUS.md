# ae-embed-ffi Blood port — status

Blood edition of the Rust crate `crates/ae-embed-ffi`, namespace `ae.embed.ffi`.

## Modules

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Complete: status constants, `@export` C entry points `aux_engine_abi_version` and `aux_engine_eval`, pointer/UTF-8/length validation, truncation reporting, fresh-realm evaluation |
| `tests/abi.rs` | `abi_tests.blood` | Complete: all integration tests ported or adapted, plus boundary and fresh-realm coverage |

## Deliberate Blood adaptations

- **`out_len` pointee type:** Blood rejects `MutPtr<std.ffi.CSize>` as an
  `@export` parameter, so `out_len` uses `MutPtr<u64>`. On the supported 64-bit
  native targets (`size_t` is 64 bits) the binary ABI matches the C header; the
  generated Blood header spells this pointer `uint64_t *` rather than
  `size_t *`.
- **Python cdylib smoke test:** `blood test` has no built cdylib artifact to
  hand to ctypes. The test is represented by direct calls to the exported
  symbols (`aux_engine_abi_version` == 1 and `aux_engine_eval` returning `3`
  for `1+2`); the extracted C ABI was also checked with the Rust crate's
  `tests/aux_engine_smoke.py` in a standalone probe package.
- **Test heap symbols:** `abi_tests.blood` uses a private `extern service` over
  libc `malloc`/`free` to build raw buffers for the pointer-level ABI tests.
  Those two test-only symbols are listed in `package.blood`'s `ffi.symbols`
  alongside the two exported symbol names.

## Verification

- `blood check crates/ae-embed-ffi` — ok
- `blood test crates/ae-embed-ffi` — 14 picked / 14 passed / 0 failed
- `blood check` (workspace) — ok
- `blood lint crates/ae-embed-ffi` — 0 findings
