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
| `src/lib.rs` domain types (`ShutdownReason`, `ErrorCode`, `PointerKind`, `KeyKind`, `ImeKind`, `PixelFormat`, `ViewId`, `NavId`, `TaskId`, `FrameSeq`, `DamageRect`, `A11yNode`, `FocusStop`, `DocumentState`, `FocusAction`, `SelectionOp`, `SelectionReport`, `GeometryQuery`, `GeometryReport`, `ActivationTarget`, `ActivationResult`, `PendingNavigation`, `EditableOp`, `TextSource`, `DomOp`, `DomResult`) | `v6_domain.blood` | Complete port with methods (`ViewId.new/raw`, `TaskId.first/raw`, `FrameSeq.new/zero/first/raw/next`, `DamageRect.full/is_empty`). |
| `src/lib.rs` full `KernelToRenderer` / `RendererToKernel` message enums and `request_route`/`view`/`task`/`answered_request` helpers | `v6_messages.blood` | Complete typed v6 message sets (`KernelToRendererV6` 26 variants, `RendererToKernelV6` 24 variants) with all domain payloads and helpers. |
| `src/legacy_bridge.rs` full domain conversions and v6/v1 bridge (`encode_kernel_v6`, `decode_kernel_v6`, `encode_renderer_v6`, `decode_renderer_v6`, `*_at`, `*_any`, `*_v1`) | `v6_bridge.blood` | Complete port of all kernel/renderer/DomOp/DomResult conversions, range/site/request/blob/bulk validation, and v1 dispatch. Generated codecs remain the only binary parser/serializer. |
| `src/lib.rs` tests (kernel/renderer full round trip, malformed frames, v1, handshake tolerance, inverted ranges/bounds, bulk bounds, route helpers) | `v6_message_tests.blood` | Full 50-message kernel and 36-message renderer round trips covering every variant and nested DomOp/DomResult case; malformed/truncated/trailing/unknown-tag/noncanonical/oversize checks; v1 and version-dispatch checks. |
| `tests/idl_contracts.rs` (4 tests) | `v6_contract_tests.blood` | All 4 ported using generated Blood codecs and handler traits. |
| `tests/host10b_contracts.rs` (6 tests) | `host10b_contract_tests.blood` | All 6 ported (legacy v5 test adapted to generated codec + validation helpers). |
| `tests/verified_decoders.rs` (4 tests) | `verified_decoder_tests.blood`, `schema_fixture_tests.blood` | All 4 behavioral areas ported: vest bounds match, wire reader invariants, truncation/trailing/header rejection across all interfaces, adversarial totality sweep. |
| 28 generated per-group tests | `generated_contract_tests.blood` | Equivalent 28 round-trip/canonical/trace/trailing/truncation/header tests for every message group. |
| `src/lib.rs` tests (9 total, 5 new after 4 preserved) | `schema_tests.blood` (4 preserved), `version_tests.blood` (2 new), `generated_smoke_tests.blood` (2 bridge/frame tests), `v6_message_tests.blood` (7 new) | Compatibility tests preserved; version negotiation, legacy v1/v5 bridge, and full v6 typed message tests added. |

## Test counts

- Rust reference at `80d9660b`: 51 tests (28 generated + 9 lib + 6 host10b + 4 idl_contracts + 4 verified_decoders).
- Blood port: 58 tests total (4 original preserved + 47 existing port tests + 7 new full v6 message tests), all passing under `blood test crates/ae-ipc-schema`.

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

- The compatibility names `KernelToRenderer`/`RendererToKernel` in `lib.blood`
  remain the four-variant lifecycle subset. `ae-renderer/lib.blood` exhaustively
  matches `KernelToRenderer` without a `_` arm, and other crates construct unit
  `.Shutdown`/`.ShuttingDown`; adding variants or fields to those enums would
  break downstream crates outside this task's allowed `ae-ipc-schema` scope.
  The complete 80d9660b message set is instead exposed as top-level
  `KernelToRendererV6`/`RendererToKernelV6` in `v6_messages.blood`, with typed
  `encode_kernel_v6`/`decode_kernel_v6`/`encode_renderer_v6`/`decode_renderer_v6`
  (plus `*_at`, `*_any`, `*_v1`) in `v6_bridge.blood`. The compatibility names
  retain unit `.Shutdown`/`.ShuttingDown`; non-Clean reasons are available on
  the V6 enums and on `generated.legacy_v5`.
- `encode_kernel_message`/`encode_renderer_message` remain the legacy v1
  compatibility codec used by existing `ae-ipc`/`ae-renderer` legacy-path
  tests; the compatibility subset v5 bridge is `encode_kernel_v5`/
  `encode_renderer_v5` (and `*_message_at(6, ...)`), and the full typed v6
  bridge is `encode_kernel_v6`/`encode_renderer_v6`. Inverted version ranges
  are rejected by `validate_version_range`/`validate_legacy_v5_*` and by the
  full v6 encoders/decoders, not automatically inside generated legacy_v5
  decoders when called directly.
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
