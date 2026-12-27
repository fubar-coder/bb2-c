# Report: For loops before and after (task 5.2)

Before: afe5d3e0b, the frames with the second head and the old loops. After:
74f05f06c. Cycles: `bfor` and `bforchk` on the cycle-exact A500 (68000,
Kickstart 1.3), per pass of a loop with an empty body. All forms:
[design.md](design.md), decision 7.

## Cycles per pass

| Loop | Unchecked before | after | Checked before | after |
|---|---|---|---|---|
| Long, end and step constant | 125 | 58 | 566 | 503 |
| Long, end variable | 126 | 67 | 566 | 514 |
| Long, end and step variable | 125 | 105 | 566 | 552 |
| Word, constant | 104 | 44 | 542 | 484 |
| Quick, constant | 126 | 52 | 565 | 492 |
| Float, constant | 663 | 582 | 1100 | 1023 |

With runtime error checking 376 cycles of a pass are the statement trap of
Next.

Slower: the start and the end of a checked loop whose end and step are both
variables, 36 cycles once per loop.

## Bytes in the executable per loop

With the start value and an empty body; checked with the trap records.

| Loop | Unchecked before | after | Checked before | after |
|---|---|---|---|---|
| Long, end and step constant | 68 | 28 | 102 | 72 |
| Long, end variable | 66 | 34 | 100 | 84 |
| Long, end and step variable | 68 | 52 | 102 | 102 |
| Word, constant | 62 | 24 | 98 | 68 |

The CD's 43 unchecked programs with a For: 1,900,276 bytes instead of
1,916,332. The 168 checked ones that change: 6,405,252 instead of 6,407,928.

## Bytes on the stack per open loop

| Loop | Unchecked before | after | Checked before | after |
|---|---|---|---|---|
| Long, Quick or Float, end and step constant | 12 | 0 | 14 | 4 |
| the same, end variable | 12 | 4 | 14 | 8 |
| the same, end and step variable | 12 | 8 | 14 | 12 |
| Byte or Word, end and step constant | 8 | 0 | 10 | 4 |
| Byte or Word, end and step variable | 8 | 4 | 10 | 8 |

A counter that is an array element or a field behind a pointer adds 4.

## The compiler

`ted` is 276,212 bytes, 3240 more. Free memory on the A500 with 1 MB
(`memory_a500`): 2592 to 2616 bytes less with a source loaded, 1352 and 2144
less after CREATE EXECUTABLE.
