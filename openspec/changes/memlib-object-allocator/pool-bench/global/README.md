# Legacy global lists with eight-byte headers

This experiment addresses second review item 5c in
[memlib-object-allocator](../../design.md). It isolates the work of
publishing, finding and unlinking live global blocks. The selected
design adopts `cut64`. The test fixture retains the earlier tagged
second longword as a guard. List operations use only the first longword.
The [revised layout](../../design.md#legacy-block-header) still places
each 22-byte event in a 32-byte slot.

## Results for 5,000 live events

The single list needs 78.23 seconds to drain in allocation order on
the standard A500. The difference between FIFO and LIFO implies about
44.2 cycles per skipped entry. A search can hold task exclusion for
about 31 ms. Allowing task switches every 32 misses reduces the longest
interval but raises total time to 133.08 seconds on that same list.

The best balance to test in the integrated library is **64 heads and a
break after 32 misses** (`cut64`). This keeps the block header intact
and uses 260 bytes of shared list state. At 192 entries a FIFO removal
costs about 840 cycles. At 5,000, the whole FIFO drain takes 2.44 seconds.
The combined state and routine cost in isolation is 408 bytes above
the single list. Integration must cover top-level local calls, error
cleanup and teardown across all heads.

The choice depends on workload. With 16 entries or a program that
usually frees the newest block, the extra publication cost can outweigh
the shorter search. With 128 heads and the same break interval, another
256 bytes save about one second per 5,000-entry FIFO drain. A plain
64-head table is simpler and faster than `cut64` on this layout, but
cannot bound the number of links visited while task switching is disabled.
The semaphore allows unrelated tasks to run but introduces waiting for
other global clients. A 64-miss interval saves about 0.21 seconds over
32 at 64 heads and increases the observed peak.

The three columns in seconds cover removing all 5,000 entries. FIFO starts
with the oldest block, LIFO with the newest. Insert cycles are per
entry. These are medians of three independent standard A500 boots.
Longest chain refers to the uninstrumented FIFO builds. The last column
reports the largest raw interval observed in the separate FIFO traces.
For s64 this is the time **holding the semaphore**. No explicit
`Forbid` surrounds its walk. No value is a guarantee for arbitrary address patterns.

| Variant | Insert cycles | FIFO seconds | Mixed seconds | LIFO seconds | Longest chain | Peak interval (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| plain | 369 | 78.226 | 40.061 | 0.338 | 5000 | 31.263 |
| cut1 | 442 | 133.075 | 68.002 | 0.449 | 5000 | 0.447 |
| h16 | 496 | 5.304 | 2.926 | 0.450 | 315 | 2.078 |
| h64 | 496 | 1.653 | 1.065 | 0.450 | 82 | 0.626 |
| h128 | 495 | 1.045 | 0.754 | 0.450 | 41 | 0.388 |
| cut16 | 571 | 8.648 | 4.607 | 0.547 | 314 | 0.441 |
| cut32 | 571 | 4.500 | 2.500 | 0.547 | 163 | 0.441 |
| cut64 | 571 | 2.440 | 1.465 | 0.547 | 82 | 0.441 |
| cut128 | 571 | 1.409 | 0.962 | 0.547 | 41 | 0.409 |
| long64 | 571 | 2.227 | 1.379 | 0.547 | 82 | 0.698 |
| s64 | 836 | 1.893 | 1.305 | 0.691 | 82 | 0.636 (semaphore) |

### Smaller live sets

Cycles per successful removal on the standard machine. The insert and release loops include the same harness work in each variant.

| Variant | 16 FIFO | 16 LIFO | 192 FIFO | 192 mixed | 192 LIFO | 1,000 FIFO | 5,000 FIFO |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| plain | 852 | 521 | 4,707 | 2,602 | 484 | 22,564 | 110,984 |
| cut1 | 1,125 | 678 | 7,589 | 4,036 | 640 | 38,037 | 188,802 |
| h16 | 681 | 678 | 886 | 763 | 642 | 2,000 | 7,525 |
| h64 | 678 | 678 | 688 | 665 | 642 | 964 | 2,345 |
| h128 | 679 | 678 | 657 | 651 | 642 | 792 | 1,482 |
| cut16 | 816 | 814 | 1,107 | 943 | 779 | 2,852 | 12,269 |
| cut32 | 810 | 816 | 930 | 853 | 779 | 1,675 | 6,384 |
| cut64 | 814 | 814 | 841 | 810 | 779 | 1,212 | 3,462 |
| cut128 | 816 | 814 | 799 | 790 | 779 | 981 | 1,999 |
| long64 | 816 | 816 | 841 | 810 | 778 | 1,211 | 3,160 |
| s64 | 1,020 | 1,021 | 1,030 | 1,004 | 984 | 1,305 | 2,686 |

### How to read the comparison

At 5,000 entries the measured insert cost rises by about 202 cycles
from plain to cut64. The newest entry remains a best case for plain.
With the oldest first, cut64 is about 32 times faster for the list part.
For the first removal alone, a separate run recorded 22,199 ticks for
plain and 693 for cut64, including timer and loop overhead. In the
traced builds the lookup took one section for plain, 157 for cut1 and
three for cut64. A single Chip-only control run per version gave
78.23 seconds for plain and 2.44 for cut64 for the full FIFO drain.

Each main version completed three uninstrumented runs on the standard
machine and one on Chip only. Some multi-program boots reached the
six-minute limit during later instrumented programs. Only complete
program outputs with all expected cases and `failed 0` were retained.
The long traces were rerun separately with more time. The standard
machine peak uses two full traces for plain, one for cut1 and three for
each other variant. The first-removal runs are separate from those
peaks. In the TSV, boot numbers are independent sample indices within
a variant and instrumentation mode.

All ten host layouts passed with ASan and UBSan, with leak checking
disabled. The host test uses static storage. Both A500 worker checks
reported `switch 3 1` and `failed 0`. These checks do not cover task
termination during a suspended search, exhaustion in an input handler
or every possible schedule.

## What changes in each variant

[The same C code](links.h) runs on the host and the 68000. All versions
keep the eight-byte block header, use an ordinary next link and leave
the second longword available for the tagged pool address or direct size.
Every lookup verifies membership before touching the supplied address.
There is no change to local procedure lists or sized object tracking.

- **plain** puts new entries first. Removing the oldest item examines
  every live link. Repeating that order for 5,000 blocks skips 12,497,500
  entries. The [tape handler](../../../../../libs/acidlibs/brexxlib.c)
  appends new events while `freetape_` starts at the oldest event.
  This is a plausible order even if the global list holds no other objects.
- **h16, h64, h128** split the global list by header address. Both
  operations select the same chain with
  `((address >> 5) ^ (address >> 11)) & (heads - 1)`. The header address
  for a lookup is the unsigned payload address minus eight. A collision
  only lengthens the search. With a fixed number of chains the worst case
  remains quadratic for a full FIFO drain. The host test makes 64 direct
  blocks 2,080 bytes apart starting at $20000 all select chain zero.
- **cut** adds a scheduling point after 32 unsuccessful comparisons.
  **long64** uses 64 comparisons. At a break the task publishes the
  address of its current link in a stack record, calls `Permit`, then
  `Forbid`, removes its record and resumes. If another task unlinks the
  owner of a saved link, it redirects every affected record to the
  predecessor link before returning the removed block. The test reuses
  released storage immediately. No block has an extra field.
- **s64** uses one Exec SignalSemaphore for all 64 chains. Other tasks can
  run during a search. An allocator client that needs the same semaphore
  can still wait for the full walk. This matters for `input.device`.
  The study times uncontended semaphore calls only. It gives no bound
  on blocked callers or internal Exec task exclusion.

The limit on comparisons in a cut version does not imply a hard time
bound. Redirecting saved links takes work proportional to the number of
suspended searches. A caller with outer task exclusion still owns that
nesting after the inner `Permit`. Tasks must finish their calls before
their stacks or the global state are destroyed.

### Space on the 68000

| Version | List state in bytes | Code bytes for insertion and removal |
| --- | ---: | ---: |
| plain | 4 | 108 |
| cut1 | 8 | 216 |
| h16 / h64 / h128 | 64 / 256 / 512 | 154 |
| cut16 / cut32 / cut64 / cut128 | 68 / 132 / 260 / 516 | 260 |
| long64 | 260 | 260 |
| s64 | 304 | 178 |

State covers four bytes per head, plus one four-byte pointer for cut
variants or one 46-byte semaphore with two alignment bytes for s64. Each cut search also reserves
a 12-byte cursor on the stack. Code spans the first lock helper or
`insert` through the end of `detach` in the uninstrumented GCC 16.2-rc29
object (`m68k-amigaos-nm -n`, up to `_nth`). It excludes initialization,
teardown, the pool core, registers saved by Blitz entry points and the
test fixture. The 4 KiB linked memlib budget still needs an integrated
build.

## Method and coverage

The [Amiga harness](target.h) lays out 22-byte payloads with eight-byte
headers in the 32-byte class, twelve slots per 400-byte pool. Pools are
contiguous in a fixture and starts are eight-byte aligned. Addresses,
class and release order determine the chains. The two measured loops
insert all entries and then remove them, verifying each returned address.
They include loop overhead and synchronization. They exclude pool and
Exec allocation, returning slots, payload copying, actual device I/O
and the rest of the library entry. Ordinary timing uses the cycle-exact
PAL A500, Kickstart 1.3, `-Os`, the shared CIA-B timer and a nominal
7.09379 MHz CPU. CPU cycles equal ten times the E-clock tick count.

The [raw results](timings.tsv) distinguish ordinary runs (`trace=0`)
from separate instrumented builds (`trace=1`). The latter take a timestamp
just after entering and just before leaving each section. The longest
observed interval includes timer overhead, reported separately for
32 empty sections. Do not subtract one maximum from another as an exact
correction. The timing runs disable interrupts around each batch for
repeatability. They measure isolated CPU work. Wall-clock delays under contention
can vary. The `first` runs remove only the first requested block
and then reset the fixture. The `layout` runs drain all blocks. The
deterministic shuffle uses seed 127. Instrumentation can move the backing
array slightly and change chain lengths.

[The host test](host.c) covers foreign addresses, duplicate frees, the
deliberate collision, 50,000 random operations per build and two nested
searches suspended at the same link. A third operation unlinks and
poisons their predecessor, with and without immediate reuse. The separate
[Exec test](worker.h) keeps interrupts enabled. At the first pause of a
64-chain, 32-step lookup it wakes a higher-priority task which unlinks
and poisons that exact predecessor. The original task resumes, finds its
target and verifies the remaining list and nesting. The test forces the handoff without recording live input.

## Reproduction

Run from the repository root with the usual A500 environment. Use a
fresh directory for each command. `ONLY` accepts a semicolon-separated
subset of variant names. The complete single-chain runs are slow.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench/global
runner="$PWD/build/amiga-review/host/tools/amiga_run/amiga_run"
ASAN_OPTIONS=detect_leaks=0 cmake -DOUT=/tmp/global-host -P "$study/run.cmake"
cmake -DOUT=/tmp/global-standard -DRUNNER="$runner" -DRUNS=3 -P "$study/run.cmake"
cmake -DOUT=/tmp/global-chip -DRUNNER="$runner" -DCHIP=ON -P "$study/run.cmake"
cmake -DOUT=/tmp/global-first -DRUNNER="$runner" -DFIRST_ONLY=ON \
    '-DONLY=plain;cut1;h64;cut64;workers' -P "$study/run.cmake"
```
