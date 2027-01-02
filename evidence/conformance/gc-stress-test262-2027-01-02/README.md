# 9-suite Test262 tier 0 with --gc-stress (2027-01-02)

Clean worktree of `0c69d13328ffe8f709d403f73f821f58cf8c7bcc` (item 7 tree,
`blood-engine/main`), release `test262_runner` binary sha256
`e376b2378ad85edf5e9af8a959ac7cd23707d456061b05fd5d0e1bd30bc05240`.

```
/tmp/item8/test262_runner --tests .corpora/test262/test/<suite> \
  --harness .corpora/test262/harness --tier 0 --gc-stress --jobs 3 \
  --out <suite>.json
```

All 9 suites exited 0 with clean `aux-engine/receipt/2` receipts
(`dirty: false`, engine sha `0c69d1332...`, tree
`c36239ce15025b9e075a58f9114ad0664080f77f`), 1,328/1,328 passed, 0 failed,
0 harness errors, 0 tier0 failures (`summary.json`).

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
