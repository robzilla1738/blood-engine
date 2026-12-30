# ae-xslt Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-xslt`
(namespace `ae.xslt`), audited against the Rust reference at `80d9660b`
(Dec 14 `47e5ce48` → `80d9660b`).

## Module map and deltas

| Rust source at `80d9660b` | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | Ported the `ae-xslt` deltas: stylesheet and source whitespace stripping through `XmlDocument.strip_text_nodes` (§3.4 `xsl:strip-space`/`xsl:preserve-space`, `xml:space`, `xsl:text`, namespace `NameTest` precedence); expanded-name, per-document, lazy and recursive-checked `key()` indexes over elements and attributes (also available from top-level variables); lazy top-level variable resolution through called templates with cycle errors; `xsl:attribute-set`/`use-attribute-sets` merging and recursion checks; literal-result and copied-source in-scope namespaces, `exclude-result-prefixes`, attribute namespace declarations/conflicts, default-namespace undeclaration; HTML void/PI/attribute newline serialization; `xsl:message terminate="yes"`; non-node-set `xsl:apply-templates select` errors. |
| `src/number.rs` | `number.blood` | Ported negative-subpattern positive-digit semantics, quoted/unquoted currency-sign rejection, exact `i`/`I`/`a`/`A` tokens, exact zero-prefix decimal tokens, and full Unicode `Nd` digit blocks. |
| `src/xpath.rs` | `xpath.blood` | Ported expanded key lookup with lazy per-document cache in `DocSet`, recursive key detection, and actual undefined-variable names for lazy global resolution. |
| `src/assemble.rs`, `src/docs.rs` | `assemble.blood`, `docs.blood` | Kept existing include/import assembly; `docs.blood` now owns the per-transform lazy key cache and key-building stack. |
| `tests/xslt.rs` | `xslt_tests.blood` | Ported the 8 new upstream tests; all prior tests retained. |
| `tests/xpath.rs` | `xpath_tests.blood` | Upstream unchanged; Blood retains 2 T142 depth-regression tests. |
| `tests/depth_safety.rs` | `depth_safety_tests.blood` | Ported as Blood's 2 1k/10k template and deep-XML tests returning success or a structured `XsltError` without aborting. |
| `tests/wpt_xml_xslt.rs` | `wpt_xml_xslt_tests.blood` | Ported the static WPT `/xml/xslt` fixture checks, sort.html, xml2html, reqLine and the four reentrancy/import-precedence transforms with fixtures embedded in the test file. |

## Blood adaptations

- `XmlDocument.strip_text_nodes` from the `ae-xml` port is now invoked from
  both `strip_stylesheet_whitespace` and `apply_source_whitespace_stripping`;
  the cross-crate `ae-xml` gap noted by T221 is closed.
- `key()` lazy indexing uses the transform's mutable `DocSet` cache instead of
  Rust `RefCell` fields on `XsltStylesheet`, so no interior mutability is
  needed.
- Lazy top-level variables resolve forward references discovered through
  called templates by retrying the binding after resolving the named top-level
  variable, and report cycles through the active resolution stack.
- WPT fixtures are embedded under `wpt_xml_xslt_tests.blood` because
  `.corpora/` is untracked. `large_CDATA.xml` keeps all 26 `<cd>` entries but
  replaces its multi-megabyte CDATA padding with a compact CDATA slice;
  `testu1LINE.xml` keeps the same root element without the padding spaces. All
  other 30 XML/XSL/XHTML fixtures are verbatim.
- Stack protection remains Blood's T142 typed ceilings (256 evaluation depth,
  256 parse depth) instead of upstream `ae_base::stack::exhausted` with a
  16,384 ceiling; deep valid inputs return typed `XsltError`s.

## Verification

- Rust reference test count at `80d9660b`: **67** `#[test]` attributes
  (13 `tests/xpath.rs`, 50 `tests/xslt.rs`, 2 `tests/depth_safety.rs`,
  1 `tests/wpt_xml_xslt.rs`, 1 `src/lib.rs`).
- Blood: **69** test blocks, all passed (xpath 15 = 13 upstream + 2 T142,
  xslt 51 = 50 upstream + 1 lib smoke, depth 2, WPT 1).
- `blood check crates/ae-xslt` — ok
- `blood lint crates/ae-xslt` — 0 findings
- `blood test crates/ae-xslt` — 69 passed / 69 picked / 0 failed / 0 skipped
- `blood check` (workspace) — ok

## Remaining gaps

- No XPath 2.0/XSLT 2.0 features; matches the Rust reference crate scope.
- The crate does not fetch or resolve URIs itself: callers supply a
  `StylesheetLoader`; the default `RejectingLoader` fails missing documents.
- The parser/evaluator recursion ceilings (256 parse depth, 256 evaluation
  depth) are stack-protection guards, not spec limits; valid expressions
  deeper than the ceiling return typed `XsltError`s rather than evaluating.
- Browser `XSLTProcessor` API tests in the WPT `/xml/xslt` directory remain
  non-runnable without a browser DOM, matching the Rust harness.
- The upstream `depth_safety.rs` tests spawn an explicit 8 MiB thread through
  `ae_base::stack`; Blood's adapted tests exercise the same 1k/10k depths
  without a separate stack-size thread API.
