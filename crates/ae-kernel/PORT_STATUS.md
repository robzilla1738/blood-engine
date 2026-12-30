# ae-kernel Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-kernel` (namespace
`ae.kernel`) at the protocol-v1 generation. It keeps the trusted kernel
broker's site-per-process pool, handshake, frame tree, site-scoped storage
partition, history, and site isolation behavior.

## Ported behavior and hardening

- Sandboxed renderer pool (`RendererPool`, `RendererHandle`,
  `KernelSandbox.Live`/`.InProcess`), site/origin/unique process assignment,
  OOPIF frame tree, partition cookies/cache, history, session restart and
  cross-site process isolation.
- Fail-closed renderer-ready handshake validation extracted as
  `validate_renderer_ready`: a renderer reporting `sandbox_enforced: false`, a
  mismatched process id, or a non-ready first reply is rejected and the child
  is killed/reaped. Covered by 3 new security tests in
  `kernel_security_tests.blood` (sandbox-unenforced, wrong pid, unexpected
  reply/matching ready).
- 12 tests total (assign 2, frame 2, history 3, partition 1, session 1,
  kernel security 3).

## Verification

`blood check crates/ae-kernel`, `blood test crates/ae-kernel` (12/12),
`blood lint crates/ae-kernel` (0 findings), workspace `blood check`.

## Remaining gaps (HOST-04/HOST-05/HOST-06/HOST-09a/HOST-12/SEC-04)

The Rust reference at `80d9660b` is substantially ahead of Blood and depends
on the unported IPC v6 schema and `ae-page`/`ae-embed` v2 surfaces. Not yet
ported:

- Shared `BrowserKernel` / `SparePolicy` / memory-pressure spare trimming and
  async spare pool (`browser.rs`), `TabId` lifecycle/tab metadata/discard/
  restore.
- Sandboxed `ae-decoder`, `ae-gpu-proc`, `ae-storage-proc` services and their
  clients, GPU surface contract 3 / IOSurface/MTLSharedEvent, kernel hang
  monitor and renderer cancel thread/interrupt wiring.
- Kernel-owned SHM rings, view frame rings, bulk streams ledger, view book,
  inbound frame assembly, decoder/gpu/storage session plumbing, IndexedDB
  broker, trace counters, and peer tests.
- Queued renderer command budgets charged by encoded message length; current
  Blood handle has no command queue/credit accounting.
- Protocol-v6 handshake negotiation, error codes, request/cancel semantics,
  and view-scoped routing.
