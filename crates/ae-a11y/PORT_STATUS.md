# ae-a11y Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-a11y` (namespace `ae.a11y`).
It preserves the dependency-free accessibility core: explicit snapshot
validation, HTML-AAM/ARIA role mapping, `AccName` 1.2 text alternatives,
accessibility tree and panel JSON, and the owned macOS `NSAccessibility`
adapter model.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `lib_tests.blood` | `CRATE_NAME` marker and 47 ported unit tests covering snapshot validation, precedence, names, roles, panel JSON, and tree behavior. |
| `src/snapshot.rs` | `snapshot.blood` | Complete: `SnapshotNode`, `Attribute`, `Snapshot`, `SnapshotError`, validation and indexed `Forest` view. |
| `src/role.rs` | `role.blood`, `role_tests.blood` | Complete: `Role`, `mapped_role`, contextual `role_in_context`, scoping and prohibited-name rules; 16 tests ported. |
| `src/name.rs` | `name.blood`, `name_tests.blood` | Complete: `AccName` 1.2 §4.3 text-alternative machine, embedded-control values, reference cycle protection, descriptions; 26 tests ported. |
| `src/tree.rs` | `tree.blood`, `tree_tests.blood` | Complete: `accessibility_tree`, exclusion/inclusion/ownership/ignored-node rules, `States`, `Toggle`, `Invalid`, and `panel_json`; 26 tests ported. |
| `src/platform_macos.rs` | `platform_macos.blood`, `platform_tests.blood` | Complete pure-Blood `NSAccessibility` adapter model: Core-AAM role/state/action mappings, canonical attribute order, focus marking, deep-tree assembly; 15 tests ported. |
| `tests/accname_wpt.rs` | `accname_wpt_data.blood`, `accname_wpt_tests.blood` | Ported pinned WPT accname corpus rows (embedded/label/labeledby/tooltip/name-prohibited); 15 tests. |
| `tests/render_path.rs` | `render_path_tests.blood` | Adapted: the dependency-free package cannot link `ae-dom`/`ae-css`/`ae-layout`/`ae-paint`; a test-local HTML reader builds snapshots and checks the accessibility assertions; 5 tests. |

## Blood adaptations

- **Dependency-free explicit snapshot model.** Callers supply
  `SnapshotNode`/`Attribute` values; the crate does not read `ae-dom` fields.
  The Rust test helper and DOM projection are reproduced only where the sibling
  crates are available (see `render_path_tests.blood`).
- **Pure-Blood macOS adapter model.** `platform_macos.blood` is safe Blood with
  no `AppKit`/FFI link; it models `MacRole`, `MacAttribute`, `MacAction`,
  `MacValue`, and `MacNode` data for a native bridge to project onto
  `AXUIElement` values.
- **Iterative algorithms.** Deep snapshots and name/tree traversals use
  explicit heap-frame/stacks so deep finite trees cannot overflow the native
  stack.
- **Formatting and errors.** Error enums preserve Rust variants; `std.Show`
  replaces `Debug`/`Display`/`Error` formatting. No `unsafe` and no stubs.
- **Embedded WPT rows.** The accname WPT cases are restated from the pinned
  revision (`e537cb40fa870f31d68471d5ba37d72342a5acb2`) in
  `accname_wpt_data.blood` so the package needs no untracked `.corpora`
  checkout.

## Verification

- `blood check crates/ae-a11y` — ok
- `blood test crates/ae-a11y` — 150 picked / 150 passed / 0 failed / 0 skipped
- `blood check` (workspace) — ok

## Remaining gaps

- **Native macOS bridge.** The `NSAccessibility` adapter is a pure-Blood data
  model only: no `AppKit` link or live `AXUIElement` projection/registration
  exists in this crate; a native embedder must project `MacNode` values.
- **Render-path test adaptation.** `render_path_tests.blood` verifies the
  accessibility assertions against a test-local HTML reader rather than
  driving the full DOM/CSS/layout/paint pipeline (`ae-shell`, `ae-shell-headless`,
  and `ae-embed` exercise the integrated render path).
- All 150 Rust reference test functions are represented; no known Rust test
  parity gaps remain.
