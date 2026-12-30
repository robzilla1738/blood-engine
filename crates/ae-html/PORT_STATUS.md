# ae-html Blood port — status against Rust `80d9660b`

Blood 0.0.26 edition of `crates/ae-html` (namespace `ae.html`), audited
against the Dec 14 `47e5ce48` → `80d9660b` deltas
(`c9ea729c5`, `da96fcf24`, `a48bc3676`).

## Module map and deltas

| Rust source at `80d9660b` | Blood source | Status |
|---|---|---|
| `src/tree_builder/mod.rs` | `tree_builder/mod.blood` | Ported both changes: `MAX_OPEN_ELEMENTS_DEPTH = 512`, capped open-element insertion (`tree-depth-limit-exceeded` parse error, attach under the penultimate open element), hoisted `pcen_char` helper, and the declarative-partial-updates bogus-comment processing-instruction extension (`processing_instruction_parts`) applied in `append_comment`, `append_comment_to_doc`, and `append_comment_to_html`. Added a regression test covering `<!--?x y?-->` and `<?xml-stylesheet …?>` PI conversion. |
| `src/tree_builder/rules.rs` | `tree_builder/rules.blood` | Ported the declarative-shadow template depth guard (`open_elements.len() < MAX_OPEN_ELEMENTS_DEPTH - 1`). |
| `src/dom.rs` | `dom.blood` | Ported the iterative `html5lib_tree_dump` (`HtmlDumpTask` stack for nodes and deferred lines, including shadow-root and template-content ordering). |
| `src/serializer.rs` | `serializer.blood` | Ported the iterative serializer (`HtmlSerializeTask` enter/close stack) so deep programmatic DOM does not recurse. |
| `tests/depth_safety.rs` | `depth_safety_tests.blood` | Ported all three tests: parser depth cap at 512 for 1k/10k nested `div`/`span`/`table`/SVG `g`, iterative serializer/tree-dump over 10k-deep programmatic DOM, and declarative shadow templates capped at 512 (5,000-deep input). |
| Other sources (`tokenizer`, `entities`, `fast_path`, `forms`, `preload`, `html5lib_serialize`) | matching `*.blood` | Unchanged by `47e5ce48..80d9660b`; existing suites pass. |

## Blood adaptations

- **Depth-safety harness.** Rust spawns an explicit 8 MiB stack thread and
  calls `ae_base::stack::declare_thread`; Blood's test runner has no
  per-test thread stack builder, so `depth_safety_tests.blood` exercises the
  same inputs directly. The behavioral contract (depth cap ≤ 512 and iterative
  traversal/serialization/dump) is tested; the stack-size launch wrapper is a
  harness difference only.
- **No stubs, `todo`, or unsafe.**

## Verification

- Rust reference test count at `80d9660b`: **45 `#[test]`** attributes
  (up 3 from `47e5ce48`: the three `tests/depth_safety.rs` tests).
- Blood: **46 test blocks, 46 passed, 0 failed, 0 skipped, 0 refused**.
  - 3 depth-safety tests ported; 1 additional regression test added for the
    bogus-comment processing-instruction extension (which upstream exercises
    through the WPT DOM corpus rather than a crate test).
- `blood check crates/ae-html` — ok
- `blood test crates/ae-html` — 46 passed
- `blood check` (workspace) — ok

## Remaining gaps

- No functional gaps in `ae-html` for the audited `80d9660b` deltas.
- The upstream `crates/ae-page/src/render.rs` dead-local cleanup from
  `a48bc3676` belongs to `ae-page` (outside this package) and was documented as
  a separate crate delta, not part of `ae-html`.
