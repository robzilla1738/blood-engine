# ae-xslt Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-xslt`
(namespace `ae.xslt`).

- XPath 1.0 and XSLT 1.0 over the strict `ae.xml` tree: location paths,
  predicates, core functions, templates, modes, variables/parameters, AVTs,
  copy/sort/keys, plus stylesheet `document()` resolution through the
  `StylesheetLoader` trait.
- 58 tests (`xpath_tests.blood` 15 and `xslt_tests.blood` 43): all 56 Rust
  reference tests (13 XPath, 42 XSLT, 1 lib) plus two T142 regression tests for
  bounded/deep XPath nesting.

## T142 stack-protection fix

- XSLT/XPath evaluation recursion limit (`STACK_PROTECTION_LIMIT`) reduced from
  16,384 to 1,024 so a deeply recursive terminating walk returns a typed
  `XsltError` before exhausting the default Linux 8 MiB stack instead of
  aborting with a stack overflow.
- XPath parser depth limit (`MAX_PARSE_DEPTH`) reduced from 2,048 to 256, and
  `Parser.binary_expr` now enters/leaves the depth counter around its RHS
  recursion so a long binary chain (e.g. thousands of `+ 1` terms) is bounded.
- Added regressions: `xpath_bounded_deep_nesting_is_accepted` (64 nested
  parentheses and 200-term sum evaluate) and
  `deep_binary_expression_returns_error_instead_of_stack_overflow` (2,000-term
  sum returns an error).

## Remaining gaps

- No XPath 2.0/XSLT 2.0 features; matches the Rust reference crate scope.
- The crate does not fetch or resolve URIs itself: callers supply a
  `StylesheetLoader`; the default `RejectingLoader` fails missing documents.
- The parser/evaluator recursion ceilings (256 parse depth, 1,024 evaluation
  depth) are stack-protection guards, not spec limits; valid expressions deeper
  than the ceiling return typed `XsltError`s rather than evaluating.
- `document()` loads through the loader once per call path and cycles stop on
  the repeated template node; no external entity resolution is added beyond the
  strict XML tree.

## Verification

- `blood check crates/ae-xslt` — ok
- `blood test crates/ae-xslt` — 58 picked / 58 passed / 0 failed / 0 skipped
- T142 Linux evidence: the lowered ceilings keep recursive parsing/evaluation
  well inside the Linux default stack, with the two new regression tests
  covering bounded acceptance and deep rejection.
