# ae-a11y Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-a11y` (namespace `ae.a11y`),
synced to the Rust parity target `80d9660b` (`47e5ce48..80d9660b` port).
It preserves the dependency-free accessibility core: explicit snapshot
projection validation, HTML-AAM/ARIA role mapping, `AccName` 1.2 text
alternatives, accessibility tree and panel JSON, and the owned macOS
`NSAccessibility` adapter model.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood`, `lib_tests.blood` | `CRATE_NAME`, `accessible_name_of`, and 47 ported unit tests covering snapshot validation, precedence, names, roles, panel JSON, and tree behavior. |
| `src/snapshot.rs` | `snapshot.blood` | Complete: `SnapshotNode`, `Attribute`, `Display`, `Visibility`, `TextTransform`, `NodeFacts`, `SnapshotProjection`, `Snapshot::with_projection`, `SnapshotError::UnknownProjectionNode`, validation, flattened shadow/slot `Forest` view, style/text-transform/generated-content accessors, cached visible labels, and resolved `aria-owns` edges. |
| `src/role.rs` | `role.blood`, `role_tests.blood` | Complete: all ARIA/HTML-AAM/SVG-AAM `Role` variants and names, contextual `role_in_context` (summary/li/img/region/form/svg/input switch/minimum roles), author-name fallback for conditional `region`/`form`, and name-from-content rules; 16 unit tests ported. |
| `src/name.rs` | `name.blood`, `name_tests.blood` | Complete: `AccName` 1.2 §4.3 text-alternative machine with generated `::marker`/`::before`/`::after` targets, display separators, text-transform, `visibility`/`display` exclusion, `aria-actions` exclusion, `aria-owns` reparenting and caching, invalid heading nesting, optgroup/SVG names, and name-from-heading; 26 unit tests ported plus AAM/style tests. |
| `src/tree.rs` | `tree.blood`, `tree_tests.blood` | Complete: `accessibility_tree`, `computed_role_of`, exclusion/inclusion/ownership/ignored-node rules, minimum-role upgrades, visibility-hidden flattening, switch/menu/tab children-presentational rules, generated-content text, `States`, `Toggle`, `Invalid`, and `panel_json`; 26 unit tests ported. |
| `src/platform_macos.rs` | `platform_macos.blood`, `platform_tests.blood` | Complete pure-Blood `NSAccessibility` adapter model: Core-AAM role/state/action mappings including all new ARIA/SVG roles, canonical attribute order, focus marking, deep-tree assembly; 15 unit tests ported, with the role-list and Core-AAM role-pair tables extended to cover every `Role` variant (including `graphics-document`/`graphics-symbol`, `switch`, `tab`, `feed`, `mark`/`term`/`time`, `treeitem`, `alertdialog`, menu/menubar/menuitem*, `radiogroup`, `scrollbar`, `tablist`, `toolbar`, `tooltip`, `tree`, and the new group-mapped roles). |
| `tests/aam_rules.rs` | `aam_rules_tests.blood` | Complete: 16 ported AAM role/name/attribute rule tests from the pinned WPT-backed suite. |
| `tests/style_projection.rs` | `style_projection_tests.blood` | Complete: 11 ported style/generated-content/shadow-projection/computed-role/projection-validation tests. |
| `tests/accname_wpt.rs` | `accname_wpt_data.blood`, `accname_wpt_tests.blood` | Ported pinned WPT accname corpus rows (embedded/label/labeledby/tooltip/name-prohibited) and switched `name_of_markup` to `accessible_name_of`; 15 tests. |
| `tests/render_path.rs` | `render_path_tests.blood` | Adapted: the dependency-free package cannot link `ae-dom`/`ae-css`/`ae-layout`/`ae-paint`; a test-local HTML reader plus the style projection in `wpt_corpus_harness.blood` builds snapshots, checks the updated paragraph-object accessibility assertions, and verifies sheet collection, resolved element facts, node stability, and deterministic style projection across repeated passes; 5 tests. |
| `tests/wpt_a11y_corpus.rs` | `wpt_a11y_corpus_data.blood`, `wpt_a11y_corpus_tests.blood`, `wpt_corpus_harness.blood` | Complete static corpus: embeds all 75 corpus files containing static rows from all five directories and runs the full pinned static counts (`accname` 510, `wai-aria` 264, `html-aam` 362, `core-aam` 8, `svg-aam` 44; 1,188 rows total) through the test-local HTML/CSS/CSSOM/shadow reader and the in-package snapshot/tree/name APIs; 2 tests (pinned-row ratchet + directory coverage). |

## Blood adaptations

- **Dependency-free explicit snapshot model.** Callers supply
  `SnapshotNode`/`Attribute`/`SnapshotProjection` values; the crate does not
  read `ae-dom`, `ae-css`, or `ae-render-tree` fields. The caller resolves the
  cascade and presents computed display/visibility/text-transform, generated
  text alternatives, and shadow/slot assignments.
- **Projection ownership.** Rust borrows `SnapshotProjection` maps in
  `Forest`; Blood owns the indexed maps (`Map`/`Set`) with the same flattened
  child expansion, parent links, labels cache, and `aria-owns` reparent cache.
- **Pure-Blood macOS adapter model.** `platform_macos.blood` is safe Blood with
  no `AppKit`/FFI link; it models `MacRole`, `MacAttribute`, `MacAction`,
  `MacValue`, and `MacNode` data for a native bridge to project onto
  `AXUIElement` values.
- **Iterative algorithms.** Deep snapshots, shadow/slot expansion, name/tree
  traversals, and `aria-owns` resolution use explicit bounds/stacks so deep
  finite trees cannot overflow the native stack.
- **Formatting and errors.** Error enums preserve Rust variants including
  `UnknownProjectionNode`; `std.Show` replaces `Debug`/`Display`/`Error`
  formatting. No `unsafe` and no stubs.
- **Embedded WPT rows and test-local projection reader.** The accname WPT
  cases and all corpus files with static rows are restated verbatim from the
  pinned corpus revision in package-local data files so the package needs no
  untracked `.corpora` checkout. `wpt_corpus_harness.blood` supplies the
  dependency-free reader those rows need: HTML tokenization with RAWTEXT/RCDATA
  bodies, a deterministic CSS cascade subset (type/class/id/attribute/
  pseudo-class selectors, `display`/`visibility`/`text-transform`/`content`/
  counter/`list-style` properties), `::before`/`::after`/`::marker` generated
  content and counters, declarative `shadowrootmode` templates and inline
  `attachShadow(...).innerHTML` static setup statements, slot assignment and
  fallback, and inline-script CSSOM `cssRules[n].style.<prop>` edits. This
  reader is test-local and does not execute arbitrary WPT harness scripts.
- **Case mapping.** `TextTransform::Capitalize` uses Blood's Unicode
  alphanumeric classification and `std.text.upper`/`lower` simple case maps
  (ASCII test cases match Rust; full Unicode multi-scalar expansions such as
  `ß`→`SS` follow the standard library's simple mapping).

## Verification

- `blood check crates/ae-a11y` — ok
- `blood test crates/ae-a11y` — 179 picked / 179 passed / 0 failed / 0 skipped
- `blood lint crates/ae-a11y` — 0 lint findings
- `blood check` (workspace) — ok
- **Consumer integration note:** adding the new `Role` variants required
  completing the exhaustive `role_debug_name` match in
  `crates/ae-shell/interactive/replay.blood` (outside `ae-a11y`); no other
  crate needed changes.

## Remaining gaps

- **Full external WPT runner and dynamic rows.** The adapted corpus runner now
  reproduces every pinned static row count (`accname` 510, `wai-aria` 264,
  `html-aam` 362, `core-aam` 8, `svg-aam` 44; 1,188 rows across 75 embedded
  files) and handles the static fixture setup patterns it needs (inline
  `attachShadow` and CSSOM rule edits). It still does not link
  `ae-dom`/`ae-css`/`ae-render-tree`/`ae-runtime` or execute general WPT
  harness scripts, so rows generated at runtime by `aria-utils.js`
  (`assignAndVerifyRolesByRoleNames`, `HtmlAamAccnameUtils`) or requiring the
  `test_driver` WebDriver extension are not run in Blood; the test-local CSS
  reader covers the corpus subset rather than the complete `ae-css` cascade
  (e.g. `@media` rules and full selector list).
- **Native macOS bridge.** The `NSAccessibility` adapter is a pure-Blood data
  model only: no `AppKit` link or live `AXUIElement` projection/registration
  exists in this crate; a native embedder must project `MacNode` values.
- **Render-path test adaptation.** `render_path_tests.blood` verifies the
  accessibility assertions and style-projection stability against a test-local
  HTML/style reader rather than driving the full DOM/CSS/layout/paint pipeline
  (`ae-shell`, `ae-shell-headless`, and `ae-embed` exercise the integrated
  render path).
- All 179 Rust reference test functions at `80d9660b` are represented by 179
  Blood tests; the only adaptations are the two WPT corpus tests (embedded
  static full-corpus runner with the test-local reader instead of the external
  corpora/DOM pipeline) and the existing render-path reader.
