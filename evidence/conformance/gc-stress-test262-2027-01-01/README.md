# 9-suite Test262 tier 0 with --gc-stress (2027-01-01)

Clean worktree of `ff413d983c05b403ab39b4e4ba1caad6d5faa0da` (item 6 tree),
release `test262_runner` binary sha256
`dbdbf60d6b5e12abb48eaa8416873bef24ee9cd9ddcbe72dce5b470e6567feca`.

```
/tmp/item7/test262_runner_final --tests .corpora/test262/test/<suite> \
  --harness .corpora/test262/harness --tier 0 --gc-stress --jobs 3 \
  --out <suite>.json
```

All 9 suites exited 0 with clean `aux-engine/receipt/2` receipts
(`dirty: false`), 1,328/1,328 passed, 0 failed, 0 harness errors, 0 tier0
failures (`summary.json`).

| suite | cases | passed | failed | harness errors |
| --- | ---: | ---: | ---: | ---: |
| built-ins/Array/from | 47 | 47 | 0 | 0 |
| built-ins/Array/prototype/every | 218 | 218 | 0 | 0 |
| built-ins/Array/prototype/filter | 242 | 242 | 0 | 0 |
| built-ins/Array/prototype/map | 216 | 216 | 0 | 0 |
| built-ins/Array/prototype/some | 219 | 219 | 0 | 0 |
| language/arguments-object | 263 | 263 | 0 | 0 |
| language/expressions/less-than | 45 | 45 | 0 | 0 |
| language/expressions/modulus | 40 | 40 | 0 | 0 |
| language/statements/while | 38 | 38 | 0 | 0 |
| **Total** | **1328** | **1328** | **0** | **0** |
