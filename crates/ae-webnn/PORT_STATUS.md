# ae-webnn Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-webnn`
(namespace `ae.webnn`).

- CPU `f32` tensors stay bounded by `MAX_ELEMENTS` (4,096) and graphs by
  `MAX_NODES` (32), with finite-value validation and typed `WebnnError` values.
- Rust reference surface: rank-1 `Tensor.new`, `Graph.input`/`add`/`relu`,
  and `Graph.evaluate` remain source-compatible (2 ported tests).
- Blood extension beyond the Rust reference: `Tensor.matrix`, `Tensor.shape`,
  element-wise `sub`/`mul`/`div`, unary `sigmoid`/`tanh`, whole-vector or
  row-wise `softmax`, and bounded matrix `matmul` with rank/dimension checks
  (5 added tests; 7 tests total).
- Scope limit preserved: CPU evaluation only, no CoreML/BNNS/Metal, no
  broadcasting, no rank above 2, no model/weights formats, and no quantized or
  integer tensors.
