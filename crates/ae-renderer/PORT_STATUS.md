# ae-renderer Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-renderer` (namespace
`ae.renderer`) at the protocol-v1 generation.

## Ported behavior and hardening

- Applies the `Renderer` OS sandbox before adopting the inherited IPC channel
  and serving the handshake/site-lock/ping/shutdown loop.
- macOS now fails closed before reading any IPC message when the sandbox
  forbidden-read check is not denied (`sandbox_gate_failure`), matching the
  Rust renderer's fail-closed startup. Linux reports the `sandbox_enforced`
  flag to the kernel as before.
- Protocol loop extracted as `run_protocol` for in-process tests over a Unix
  socket pair: valid handshake/assign/ping/shutdown, duplicate `InitRenderer`,
  duplicate `AssignSite`, and unsupported protocol version rejection.
- 5 tests (error display, sandbox gate, handshake lifecycle, duplicate
  init/site, unsupported version).

## Verification

`blood check crates/ae-renderer`, `blood test crates/ae-renderer` (5/5),
`blood lint crates/ae-renderer` (0 errors/warnings), workspace `blood check`.

## Remaining gaps

- The Rust renderer's page pipeline (`src/page.rs`: load/script/layout/paint/
  raster frames, view registry, mutation epochs, frame rings) is not ported;
  Blood's renderer is a minimal protocol-v1 shell.
- No protocol version negotiation/min/max, `LoadDocumentShm`, `Eval`/`Tick`,
  cancel/shutdown reasons, error codes, pixel chunk frames, or protocol-v6
  message set.
- No dedicated IPC reader thread, renderer writer split, pending command queue
  cap, or JS interrupt flag wiring.
