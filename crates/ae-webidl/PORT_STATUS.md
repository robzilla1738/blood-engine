# ae-webidl Blood port — status against Rust `80d9660b`

Blood 0.0.26 edition of `crates/ae-webidl` (namespace `ae.webidl`), audited
against the Dec 14 `47e5ce48` → `80d9660b` change (`c9ea729c5`).

## Module map and deltas

| Rust source at `80d9660b` | Blood source | Status |
|---|---|---|
| `src/bind.rs` | `bind.blood` | Ported `InterfaceBinding.is_no_interface_object` (set from `[LegacyNoInterfaceObject]` on interfaces and mixins), `InterfaceBinding.is_exposed(target)` (empty `[Exposed]`, `[Exposed=*]`, and matching target all expose), and the new `records_no_interface_object_and_exposure` test covering `Exposed=*`, `Exposed=Window`, `Exposed=Worker`, `LegacyNoInterfaceObject`, and unstated exposure. |
| `src/ty.rs`, `src/parse.rs` and other modules | matching `*.blood` | Unchanged by `47e5ce48..80d9660b`. |

## Verification

- Rust reference test count at `80d9660b`: **3 `#[test]`** attributes
  (up 1 from `47e5ce48`: `records_no_interface_object_and_exposure`).
- Blood: **3 test blocks, 3 passed, 0 failed, 0 skipped, 0 refused**
  (`lowers pinned core dom without string kinds`, `rejects a domjit flag with
  no column`, `records no interface object and exposure`).
- `blood check crates/ae-webidl` — ok
- `blood test crates/ae-webidl` — 3 passed
- `blood check` (workspace) — ok

## Remaining gaps

- No functional gaps in `ae-webidl` for `80d9660b`.
- The downstream consumer `ae-testing/idlharness.blood` already reads
  `interface.is_no_interface_object` and `interface.is_exposed(...)` (matching
  upstream `ae-testing/src/idlharness.rs`), so no cross-crate API change is
  outstanding.
