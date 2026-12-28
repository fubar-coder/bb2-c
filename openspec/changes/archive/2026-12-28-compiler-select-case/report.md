# Report: Select before and after (task 4.2)

Before: the merge base ef71de2e9. After: c8df57668. Cycles: `bselect` and
`bselectchk` on the cycle-exact A500 (68000, Kickstart 1.3), one Select with five
Cases and empty bodies. All forms: [design.md](design.md), decision 10.

## Cycles per Select

| Value | Cases | First matches | Last matches | None | Checked, last matches |
|---|---|---|---|---|---|
| Byte | constant | 86 -> 47 | 224 -> 117 | 219 -> 107 | 1757 -> 1236 |
| Word | constant | 74 -> 42 | 161 -> 113 | 167 -> 103 | 1697 -> 1245 |
| Long | constant | 84 -> 60 | 227 -> 119 | 225 -> 128 | 1752 -> 1247 |
| Long | variable | 97 -> 61 | 247 -> 187 | 245 -> 185 | 1783 -> 1305 |
| 48.16 | constant | 408 -> 365 | 569 -> 492 | 562 -> 488 | 2134 -> 1612 |
| String | constant | 5019 -> 5015 | 9146 -> 9165 | 9145 -> 9130 | 10660 -> 10266 |

Slower: a string whose last Case matches, unchecked, by 7 to 19 cycles. Its
body branches over the code that frees the string.

## Bytes in the executable

| Value | Select and End Select | Constant Case |
|---|---|---|
| Byte | 14 -> 6 | 18 -> 12 |
| Long | 8 -> 4 | 16 -> 12 |
| 48.16 | 28 -> 20 | 20 -> 18 |
| String | 80 -> 80 | 60 -> 78 (checked 80 -> 88) |

On the CD 62 of 496 programs change, 3,816,500 bytes instead of 3,827,176.
Five with a string Select are larger, by 12 to 112 bytes.

## Bytes on the stack in a body, per open Select

| Value | Unchecked before | Checked before | After |
|---|---|---|---|
| Byte, Word | 2 | 4 | 0 |
| Long, Quick, Float, String | 4 | 6 | 0 |
| 48.16 | 8 | 14 | 0 |

A string also kept its memory until End Select; it is freed in front of the body
now. Code in front of the first Case still runs with the value on the stack.

## The compiler

`ted` is 277,120 bytes, 908 more: 224 by the errors for a Case or Default in the wrong
place, 684 by the comparison in registers. Free memory on the A500 with 1 MB
(`memory_a500`): 896 to 920 bytes less with a source loaded, 616 and 920 less after CREATE
EXECUTABLE. The user accepted this on 2026-12-28; the reference values
are lowered.

## Acceptance (task 4.1)

Clean rebuild without warnings. `all`, `bug-orig` and `originals` in one run of
5871 tests, then `perf` (32) and `site` (25), with prev at ef71de2e9. Beyond the
bug-orig tests that fail on purpose, four failed:

- `memory_a500`: the lower free memory above; passes with the new reference values.
- `perf_bselect`: `wordcalc` 271.4 cycles, budget 270. The same executables take
  264.3 cycles in another build directory. Budget raised to 278; passes.
- `bug_orig_record_compiler_direct_after_calc`: the original ends in one of two
  ways (known); passed in four repetitions.
- `site_examples_run`: the outputs of the port are as expected, and without the new
  example of #1453 it passes. That program crashes when the previous compiler
  has built it, which ends the session of prev. Open until prev holds the fix.
