# ae-codegen Blood port — delta status (upstream 80d9660b)

This package is the Blood edition of the Rust crate `crates/ae-codegen`
(namespace `ae.codegen`). Existing SSA IR, e-graph saturation, lowering,
register allocation, Arm64/x86-64 encoding/emulation, blinding, Spectre
masking, and leaf-publication tests are preserved.

## Ported in this delta

| Upstream source | Blood source | Ported behavior |
|---|---|---|
| `src/error.rs` | `error.blood` | Added `DuplicateLabel`, `UnboundLabel`, `BranchOutOfRange`, and `InvalidRegister` with typed fields and `Show` messages. |
| `src/wx.rs` unwind tables | `unwind.blood` | `SavedReg`, `UnwindInfo` (+ `leaf`), `CompactUnwindEntry.to_le_bytes`, `RuntimeFunction.to_x64_le_bytes` / `to_arm64_le_bytes`, and `UnwindData.build` encoding DWARF `.eh_frame` (CIE/FDE), macOS compact unwind (ARM64 frame/frameless and x86-64 rbp/stack), and Windows `.pdata`/`.xdata` (ARM64 and x64). |
| `tests/asm_diff.rs` unwind test | `unwind_tests.blood` | `unwind_tables_encode_valid_eh_frame_compact_and_windows_pdata` ported and passing. |

## Exact remaining gaps

1. **Assembler surface is absent.** Upstream's `Arm64Assembler` / `X64Assembler`,
   `Label`, `AssembledCode`, `AInst`/`XAsmInst`, label validation, and the
   `asm_diff.rs` assembler tests (including duplicate/unbound label and
   branch-range/register validation) are not ported; only the error variants
   they return are present.
2. **CFG IR and CFG compiler are absent.** Upstream's `CfgFunction`/`CfgOp`/
   `interpret_cfg`, `compile_cfg`, `CompiledCfg`, `DeoptPoint`, `StackMap`,
   `RootLocation`, `PhysicalHome`, and `cfg_diff.rs` tests are not ported.
3. **W^X native mapping absent.** `PublishedCode`, platform `mprotect`/
   `MAP_JIT`/`VirtualAlloc`, and executable publication are replaced by safe
   emulation; `UnwindData` is encoded purely but not attached to a mapping.
4. **Remaining upstream tests:** 49 Blood tests vs 61 Rust tests (12 missing:
   assembler differential/validation and CFG differential/SSA-validation
   cases).

## Verification snapshot

- `blood check crates/ae-codegen` — ok
- `blood test crates/ae-codegen` — 49 picked / 49 passed / 0 failed
  (upstream Rust at `80d9660b`: 61 tests)
- `blood check` (workspace from `blood-engine/`) — ok
- `blood lint crates/ae-codegen` — no warnings/errors
