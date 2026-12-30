# ae-xml Blood port — status against Rust `80d9660b`

Blood 0.0.26 edition of `crates/ae-xml` (namespace `ae.xml`), audited against
the Dec 14 `47e5ce48` → `80d9660b` changes (`c9ea729c5`).

## Module map and deltas

| Rust source at `80d9660b` | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Ported all three changes: `OutputNode::Removed` (hidden from `node_kind`/`text`/element accessors and string-value), `XmlDocument.strip_text_nodes(nodes: [u64])` removing text children from parents, clearing parent links, and replacing slots with `Removed`; and strict XML 1.0 §4.1 `expand_char_reference` (lowercase `#x` only, hex/decimal digits only, no sign character, overflow/invalid rejected). |
| `src/xhtml_entities.rs` | `xhtml_entities.blood` | Unchanged by `47e5ce48..80d9660b`. |
| `tests/xml.rs` | `xml_tests.blood` | Ported both new tests: lexically strict character references (`&#+65;`, `&#x+41;`, `&#X41;`, `&#;`, `&#x;`, `&#xG0;` rejected; `&#65;&#x41;` accepted) and `strip_text_nodes` removing only whitespace text from parent children/string-value while keeping index slots. |

## Blood adaptations

- **Slice parameter.** Rust `&[usize]` becomes Blood `[u64]` node-id slice
  (`text_nodes.view_of()` at call sites), matching `XmlDocument.children`'s
  `[u64]` return type.
- **No stubs, `todo`, or unsafe.**

## Verification

- Rust reference test count at `80d9660b`: **29 `#[test]`** attributes
  (up 2 from `47e5ce48`: the two new `tests/xml.rs` tests).
- Blood: **32 test blocks, 32 passed, 0 failed, 0 skipped, 0 refused**
  (30 pre-existing including Blood-inline coverage + 2 new).
- `blood check crates/ae-xml` — ok
- `blood test crates/ae-xml` — 32 passed
- `blood check` (workspace) — ok

## Remaining gaps

- **Cross-crate remainder (`ae-xslt`, outside this task's allowed files).**
  Upstream `80d9660b` calls `XmlDocument::strip_text_nodes` from
  `crates/ae-xslt/src/lib.rs` in `strip_stylesheet_whitespace` (stylesheet
  stripping) and `apply_source_whitespace_stripping` (`xsl:strip-space`).
  Blood `ae-xslt` does not yet invoke the new `strip_text_nodes` API (its
  stylesheet/source whitespace stripping paths are not wired to it). The
  `ae-xml` API and behavior are complete here; `ae-xslt` must adopt
  `doc.strip_text_nodes(...)` to close that cross-crate parity delta.
