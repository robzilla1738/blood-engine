# ae-agent Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-agent` (namespace `ae.agent`).
It preserves the agent-native primitives over an `ae.a11y.Snapshot` and an
`ae.storage.kv` MVCC store (SPEC §22): semantic tree, budgeted outline, diff,
`read_page`, quiescence and generation-stamped node refs, atomic/SoM snapshots,
ephemeral copy-on-write store fork and cold snapshot, provenance audit,
WebMCP structured tools, and deterministic session record/replay.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | `CRATE_NAME` marker and module documentation; public items live in the flat `ae.agent` namespace. |
| `src/fork.rs` | `fork.blood` | Complete: `AgentStore`, `EphemeralFork`, committed revision/snapshot, fork insert/read/parent_read, commit over `ae.storage.kv`; 1 test ported. |
| `src/provenance.rs` | `provenance.blood` | Complete: `TrustTier`, `NodeBounds`, `ViewportRect` constructor shim, `Rgba8`, `StyleProbe`, `HiddenTextReason`, `NodeProvenance`, contrast math, and `audit_provenance`; 1 test ported. |
| `src/quiescence.rs` | `quiescence.blood` | Complete: open-task counter and `QuiescenceError` wrap checks; 1 test ported. |
| `src/read.rs` | `read.blood` | Complete: `ReadOptions`, `StructuredPage`, headings/landmarks/tables/links/controls/prose extraction from a snapshot with provenance filtering; 1 test ported. |
| `src/replay.rs` | `replay.blood` | Complete: `ResourceBudget`, usage tracking, deterministic clock/PRNG, session recording serialization/replay, cold store snapshot/restore; 3 tests (2 Rust tests plus an added multi-commit cold-restore test). |
| `src/som.rs` | `som.blood` | Complete: `NodeRef`, viewport-partitioned diffs, occlusion-aware hit checks, atomic visual+semantic snapshots and Set-of-Mark overlays; 1 test ported. |
| `src/tree.rs` | `tree.blood` | Complete: owned semantic tree, budgeted preorder outline, id-ordered diff; 5 tests ported. |
| `src/webmcp.rs` | `webmcp.blood` | Complete: JSON manifest and declarative form tool discovery, JSON Schema validation, deterministic invocation dispatch; 1 test ported. |

## Blood adaptations

- **No trait objects or shared interior mutability.** Public API types are
  concrete structs/enums over `ae.a11y` snapshots and `ae.storage.kv` values;
  ordered maps/sets use `std.BTreeMap`/`std.BTreeSet` where deterministic
  ordering matters.
- **`ViewportRect` is a constructor shim.** As in `ae-embed`, the Rust type
  alias is represented by an empty `ViewportRect` shim whose `.new` returns
  `NodeBounds`; callers use `NodeBounds` for stored viewport values.
- **Error and display shape.** Error enums keep the Rust variant names and
  payloads; `std.Show` replaces `Debug`/`Display`/`Error` formatting.
- **No `unsafe` and no stubs.** No platform services are required by this
  package; all behavior is implemented in pure Blood over `ae-a11y` and
  `ae-storage-kv`.

## Verification

- `blood check crates/ae-agent` — ok
- `blood test crates/ae-agent` — 15 picked / 15 passed / 0 failed / 0 skipped
  (14 local `ae.agent` tests plus the transitive
  `ae.embed.webview_exposes_agent_semantic_tree_read_page_webmcp_and_atomic_snapshot`
  implementation-edge test)
- `blood check` (workspace) — ok

## Remaining gaps

All 13 Rust reference tests are represented, plus one added Blood cold-restore
test; no known Rust parity gaps remain in this crate. Like the Rust crate it has
no network, filesystem, rendering, or native OS surface, and parity is verified
by the ported unit tests rather than an external audit.
