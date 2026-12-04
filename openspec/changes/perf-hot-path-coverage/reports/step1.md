# Step 1: measured values

Per new loop: port (two runs, main 99c9abd14 plus the task's commit), target
(`perf_NAME.pass`, tag `orig`, after `ctest -R rwe_refbuild`, or
`perf-original`), ratio port / target. A loop 10 % or more behind its target
is marked **behind**: it is listed for the coordinator, not fixed.

| Loop | Port | Target | Ratio | Note |
|------|------|--------|-------|------|
| `banim.nextframe` | 471504.6, 471504.1 | 210304.3, 210305.7 | 2.24 | **behind**: acidlibs animlib `NextFrame` (`libs/acidlibs/animlib.c`, plain C byte loops with a per-byte `eor` test); the ANIM5 file is accepted by `LoadAnim`; budget 476223 |

Existing lines of `banim` before and after: `anim5` 196915 / 196914, `anim7`
97556 / 97543 (within their budgets).
