# ae-webnn Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-webnn`
(namespace `ae.webnn`). It matches the Rust reference at commit `80d9660b`.

## Implemented

- Bounded CPU `f32` tensors (`MAX_ELEMENTS` 4,096) with `Tensor.new`,
  `Tensor.matrix` (Blood extension retained), and `Tensor.from_shape` for
  shapes up to `MAX_RANK` (8), exposed through `Tensor.shape`, `Tensor.dims`,
  and `Tensor.rank`. Zero dimensions, rank overflow, and shape/data product
  mismatches are rejected.
- Graph operations with bidirectional NumPy-style broadcasting over arbitrary
  rank: `add`, `sub`, `mul`, `div`, `maximum`, `minimum`, `pow`; unary
  `abs`, `ceil`, `floor`, `neg`, `relu`, `sigmoid`, `tanh`, `softplus`,
  `softsign`, `hard_swish`; `clamp` with finite bounds and `minimum <= maximum`
  validation; stable last-axis `softmax`; `reshape`; `transpose` with
  permutation validation; rank-2 `matmul`.
- Error surface extended with `WebnnError.Param` and the Rust `Shape` display
  text ("WebNN tensor shapes are incompatible"), while retaining the Blood
  `Rank`/`Dimensions`/`Matmul` variants used by the existing matrix tests.
- Node limit (`MAX_NODES` 32), input-list matching, finite result enforcement,
  and element-count enforcement preserved.

## Test comparison

- Rust reference at `80d9660b`: 6 tests.
- Blood: 12 test declarations — the 6 Rust-equivalent behaviors (including
  `broadcasts_elementwise_ops_and_rejects_incompatible_shapes`,
  `unary_ops_clamp_and_division_by_zero`,
  `softmax_is_stable_and_normalized_on_last_axis`,
  `matmul_reshape_and_transpose_shapes`, `enforces_node_and_input_limits`)
  plus the retained Blood matrix/activation/error-format extension tests.
- `blood test crates/ae-webnn` — passed; `blood lint crates/ae-webnn` — 0
  findings.

## Deliberate Blood adaptations / remaining gaps

- **Matmul errors:** Blood keeps its existing `WebnnError.Rank` and
  `WebnnError.Matmul` variants for rank and inner-dimension errors (Rust
  reports `Shape`).
- **Shape representation:** rank-1/2 tensors keep `TensorShape.Vector` /
  `TensorShape.Matrix`; ranks 3..8 use `TensorShape.Ranked(Vec<u64>)`.
  `Tensor.dims()` returns a flat `Vec<u64>`.
- **Scope limits preserved:** CPU evaluation only; no CoreML/BNNS/Metal
  delegation, no quantized or integer tensors, no convolution/pooling/
  normalization/gather/scatter/attention operators, no dynamic shapes, and no
  model/weight file formats.
