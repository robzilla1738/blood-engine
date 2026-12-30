# ae-ipc-schema Blood port status

Blood 0.0.26 port of Rust Aux Engine `crates/ae-ipc-schema` at reference
commit `80d9660b` (namespace `ae.ipc.schema` and `ae.ipc.schema.generated.*`).

## Ported surface

| Rust upstream surface | Blood location | Status |
| --- | --- | --- |
| `idl/*.aeidl` (15 fixtures) | `testdata/idl/*.aeidl` | Complete fixtures with provenance. |
| `vest/*.vest` (15 specs) | `vest/*.vest` | Complete fixtures; verified against `ae.idl.generate_vest_specs`. |
| `src/generated/wire.rs` | `generated/wire.blood` | Complete `WireWriter`, `WireReader`, `EncodedMessage`, `trace_str`, `trace_bytes`, `ok_or`. |
| `src/generated/types.rs` | `generated/types.blood` | Complete all shared IDs, `DamageRect`, `PixelFormat`. |
| `src/generated/legacy_v1.rs` | `generated/legacy_v1.blood` | Complete codec, handlers, dispatch, trace. |
| `src/generated/legacy_v5.rs` | `generated/legacy_v5.blood` | Complete codec, handlers, dispatch, trace. |
| 12 capability interfaces (`a11y`, `clipboard`, `control`, `dev_tools`, `dialogs`, `extensions`, `frame`, `gpu`, `input`, `loader`, `permissions`, `storage`) | `generated/<name>.blood` | All messages, enums, structs, IDs, handles, encode/decode, dispatch, trace ported. |
| `src/legacy_bridge.rs` | `legacy_bridge.blood` | Compatibility-subset v1/v5 bridge, `validate_version_range`, `validate_legacy_v5_kernel/renderer`, `encode_*_v5`, `decode_*_v5`, `encode_*_message_at`, `decode_*_message_v1/any`. |
| `src/lib.rs` version negotiation / error taxonomy | `lib.blood` | New `WireError` variants, protocol constants, `negotiate_version`, compatibility codec preserved. |
| `tests/idl_contracts.rs` (4 tests) | `v6_contract_tests.blood` | All 4 ported using generated Blood codecs and handler traits. |
| `tests/host10b_contracts.rs` (6 tests) | `host10b_contract_tests.blood` | All 6 ported (legacy v5 test adapted to generated codec + validation helpers). |
| `tests/verified_decoders.rs` (4 tests) | `verified_decoder_tests.blood`, `schema_fixture_tests.blood` | All 4 behavioral areas ported: vest bounds match, wire reader invariants, truncation/trailing/header rejection across all interfaces, adversarial totality sweep. |
| 28 generated per-group tests | `generated_contract_tests.blood` | Equivalent 28 round-trip/canonical/trace/trailing/truncation/header tests for every message group. |
| `src/lib.rs` tests (9 total, 5 new after 4 preserved) | `schema_tests.blood` (4 preserved), `version_tests.blood` (2 new), `generated_smoke_tests.blood` (2 bridge/frame tests) | Compatibility tests preserved; version negotiation and legacy v1/v5 bridge tests added. |

## Test counts

- Rust reference at `80d9660b`: 51 tests (28 generated + 9 lib + 6 host10b + 4 idl_contracts + 4 verified_decoders).
- Blood port: 51 tests total (4 original preserved + 47 new), all passing under `blood test crates/ae-ipc-schema`.

## API adaptations

- Blood has no associated types: generated handler traits omit `type Error` and
  return `Result<(), ae.ipc.schema.WireError>`. Dispatch functions take
  `mut receiver: H` and return `Result<(), WireError>`.
- Generated encode functions take messages by value (`move msg`) instead of
  `&T`; decode takes `bytes: [u8], handles: [u64]`; `trace_*` decodes and
  formats. `encode_*_into` appends to caller `Vec<u8>`/`Vec<u64>` and enforces
  the bulk bound on legacy codecs.
- `str` replaces `String`, `u64` replaces `usize`, `RawHandle` erases to
  `u64`, tuple newtypes become named `raw_value` structs, `raw()` borrows,
  `Region` field is `r#region`.
- `@derive(Eq)` is used instead of Rust `PartialEq`/`Eq`/`Debug` discrimination.
- `std.text.show`/`push_*` replace Rust `format!`; trace output preserves the
  upstream single-line text (`Interface.version Group::Variant { field=... }`).
- Top-level compatibility enums (`KernelToRenderer`/`RendererToKernel`) remain
  the legacy lifecycle subset used by `ae-ipc`, `ae-kernel`, `ae-renderer`,
  and `ae-testing`. `PROTOCOL_VERSION` is 6; the compatibility codec writes
  legacy v1 header bytes (`PROTOCOL_LEGACY_VERSION = 1`) and accepts header
  version 1 or 6 so existing peer tests keep their byte-level behavior.

## Remaining gaps (honest)

- Top-level `KernelToRenderer`/`RendererToKernel` in `lib.blood` are not the
  expanded 80d9660b enums (no Hello/CreateView/LoadDocument/BulkCommand/
  FrameReady/etc. variants, and Shutdown/ShuttingDown remain unit variants).
  The full v5 message set is available through
  `generated::legacy_v5::{LegacyKernel, LegacyRenderer}` and the
  `legacy_bridge` functions. Full domain-type conversions in upstream
  `legacy_bridge.rs` (A11yNode/DomOp/etc. to `A11yNode`/`DomOp` domain enums)
  are not ported because the Blood compatibility enums do not carry those
  domain structs.
- `encode_kernel_message`/`encode_renderer_message` remain the legacy v1
  compatibility codec; the v5 bridge is exposed as `encode_kernel_v5`/
  `encode_renderer_v5` (and `*_message_at(6, ...)`). Inverted version ranges
  are rejected by `validate_version_range`/`validate_legacy_v5_*`, not
  automatically inside generated legacy_v5 decoders.
- Generated trace methods consume `self` internally (they are not part of the
  public upstream surface, which had `pub(crate)`). Hidden callers should use
  `trace_<group>(bytes, handles)`.
- Generated Rust tests' per-message bit-flip loop is represented by
  truncation/trailing/header/round-trip checks plus contract tests rather than
  an exact line-by-line port of every generated bit-flip block.
- Top-level `fuzz/fuzz_targets/ipc_*.rs` live outside this crate and were not
  modified per task scope. The totality sweep test exercises all 32 generated
  decoders plus compatibility decoders with adversarial payloads; the
  generated codecs expose the same entry points those targets call.
- `examples/roundtrip_bench.rs` (Rust example) is not ported as a Blood
  benchmark.
- No external `vest` binary proof check is run by Blood tests; Vest fixtures
  are verified byte-for-byte against `ae-idl` output and generated bound
  constants.

No stubs, `todo!`, panics on wire input, or `unsafe` were added.
