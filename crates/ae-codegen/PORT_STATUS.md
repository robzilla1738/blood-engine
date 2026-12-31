# ae-codegen Blood port — delta status (upstream 80d9660b)

This package is the Blood edition of the Rust crate `crates/ae-codegen`
(namespace `ae.codegen`). Existing SSA IR, e-graph saturation, lowering,
register allocation, Arm64/x86-64 encoding/emulation, blinding, Spectre
masking, and leaf-publication tests are preserved.

## Ported in this delta

| Upstream source | Blood source | Ported behavior |
|---|---|---|
| `src/error.rs` | `error.blood` | Added `DuplicateLabel`, `UnboundLabel`, `BranchOutOfRange`, and `InvalidRegister` with typed fields and `Show` messages. |
| `src/wx.rs` unwind tables | `unwind.blood` | `SavedReg`, `UnwindInfo` (`leaf`), `CompactUnwindEntry.to_le_bytes`, `RuntimeFunction.to_x64_le_bytes` / `to_arm64_le_bytes`, and `UnwindData.build` encoding DWARF `.eh_frame` (CIE/FDE), macOS compact unwind (ARM64 frame/frameless and x86-64 rbp/stack), and Windows `.pdata`/`.xdata` (ARM64 and x64). |
| `src/lib.rs` labels | `lib.blood` | `Label`, `AssembledCode` (`target`, `bytes`, `label_offset`, `unwind`). |
| `src/arm64.rs` full assembler | `arm64_asm.blood` | `FpReg`, `Arm64Cond`, `MemWidth`, `Arm64Mem`, `PairAddr`, `AInst` (all variants), `encode_a64`/`decode_a64`/`encode_a64_word`/`decode_a64_word`, `Arm64Assembler` with labels, fixups, branch-range/register/alias validation, unwind attach. |
| `src/x86_64.rs` full assembler | `x86_64_asm.blood` | `XmmReg`, `XCond`, `Scale`, `XMem`, `XWidth`, `XAsmInst` (all variants), `encode_x64`/`decode_x64`/`decode_x64_with_offsets`, `X86_64Assembler` with labels, rel32 fixups, SIB/RSP validation, unwind attach. |
| `src/emu.rs` full AArch64 emulator | `emu_asm.blood` | `EmuEnv`, `EmuOutput`, `emulate_arm64`; full GPR/FPR/SIMD (128-bit as lo/hi pair) execution, branches/calls, external callbacks, memory addressing modes, pair ops, unordered FP compare, deep ABI verification, step budget. Blood owns guest memory in `EmuEnv.memory`. |
| `src/x86_64_emu.rs` full emulator | `x86_emu_asm.blood` | `emulate_x86_64`; full GPR/XMM execution, ModRM/SIB memory, flags, branches/calls, callbacks, 128-bit SIMD ops, scalar SSE ops, ABI verification, step budget. |
| `src/ir.rs` CFG IR | `cfg_ir.blood` | `BlockId`, `CfgVal`, `ValueType`, `CfgCond`, `CfgMemWidth`, `CfgOp`, `CfgInst`, `Terminator`, `CfgBlock`, `CfgFunction` (`new`, blocks/params, `emit`, `terminate`, full dominance/type/arity SSA `validate`), `CfgOutcome`, `SafepointSnapshot`, `CfgEnv`, `interpret_cfg` reference semantics. |
| `src/regalloc.rs` CFG compiler | `cfg_compile.blood` | `PhysicalHome`, `RootLocation`, `StackMap`, `DeoptPoint`, `CompiledCfg`, `compile_cfg` for Arm64 and x86-64 through the full assemblers. Blood uses a real deterministic all-stack-slot lowering with temporary parallel-copy slots for block arguments; `split_count` reports spilled value homes, and stack maps/deopt points record exact stack-slot homes and code offsets. |
| `tests/asm_diff.rs` | `asm_tests.blood` | All remaining assembler tests ported: label/range/register/alias/ABI validation, x86-64 reference bytes and factorial, Arm64 branches/labels/calls, randomized Arm64 branch/mem/FP/SIMD round-trips, randomized x86-64 branch/mem/call/XMM determinism, and randomized x86-64 encode/decode/double-execution determinism (adapted iteration counts: 16/12/24; guest-memory model stays exact for assembler encodings; Blood has no raw native thread comparison). |
| `tests/cfg_diff.rs` | `cfg_tests.blood` | All 6 tests ported: parallel-swap loop, pressure/safepoint/deopt/FP classification, randomized differential suite (64 cases), FP compare/NaN/convert/bitcast/memory-width matrix, trap/metadata/FPR pressure, and invalid-SSA rejection. |

## Exact remaining gaps

1. **W^X native mapping absent.** `PublishedCode`, platform `mprotect`/
   `MAP_JIT`/`VirtualAlloc`, and executable publication are replaced by safe
   Blood emulation; `UnwindData` is encoded purely and attached to
   `AssembledCode` but not mapped executable. `execute` runs the emulator.

## Verification snapshot

- `blood check crates/ae-codegen` — ok
- `blood test crates/ae-codegen` — 61 picked / 61 passed / 0 failed
  (upstream Rust at `80d9660b`: 61 tests)
- `blood check` (workspace from `blood-engine/`) — ok
- `blood lint crates/ae-codegen` — no warnings/errors
