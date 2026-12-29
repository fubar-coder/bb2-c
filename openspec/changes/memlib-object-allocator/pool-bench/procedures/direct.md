# Direct Exec allocations in the memlib prototype

Measured 2026-12-29 on the cycle-exact A500 profiles against the port at
`b51f00fb3`. This study extends the [conditional marker measurements](revised.md).
All variants use the same 8-byte legacy header, 16-byte direct sized
header, 384 bytes of slots per pool, 64 global chains and 32 comparisons
per protected search step. The production library has not changed.

**Recommendation.** Start with variant 4. It keeps the standard register
adapters and the C pool core. Relative to the previous prototype, one
96-byte allocation and release costs 11.4% less locally, 5.9% less
globally and 5.7% less through the sized entries. It saves 112 linked
bytes. Variant 6 offers a further 220 bytes if the final hunk needs
space. Check the Chip-only procedure limit again if using it.

## Where the cycles go

For a 96-byte payload all paths go to Exec. The legacy entries ask for
104 bytes and the sized entry asks for 112. No marker is read and there
is no pool search. Compare the physical request sizes first. On the
standard machine, one pair of raw Exec calls costs 2,439.1 cycles at
96 bytes, 2,443.1 at 104 and 2,442.2 at 112. The header space itself
explains very little of the single-pair gap.

For the next table, allocate 32 blocks, then release them newest first.
All values are median 68000 cycles **per object** on the standard A500.
The allocation and release columns come from separate timers. The last
column measures a complete batch independently.

| Path | Allocation | Release | Pair |
| --- | ---: | ---: | ---: |
| Exec, 96 | 1,692.9 | 1,221.7 | 2,919.4 |
| Exec, 104 | 1,739.7 | 1,257.8 | 3,001.1 |
| Exec, 112 | 1,645.0 | 1,187.0 | 2,829.2 |
| Exec, 96 through register adapters | 1,875.8 | 1,393.2 | 3,266.9 |
| Same plus one Forbid/Permit pair | 1,874.1 | 1,584.5 | 3,460.6 |
| Port local | 1,997.2 | 1,500.3 | 3,499.1 |
| Port global | 2,170.3 | 1,655.2 | 3,831.4 |
| Previous prototype local | 2,664.1 | 1,996.2 | 4,658.8 |
| Previous prototype global | 2,748.4 | 2,428.5 | 5,177.2 |
| Previous prototype sized | 2,544.8 | 1,936.9 | 4,481.2 |
| Sized without linking or unlinking (`u1`) | 2,423.5 | 1,807.2 | 4,233.6 |
| Same without the two list protection sections (`u2`) | 2,218.8 | 1,606.4 | 3,826.6 |
| Variant 4 local | 2,367.8 | 1,831.0 | 4,194.8 |
| Variant 4 global | 2,711.2 | 2,198.4 | 4,913.3 |
| Variant 4 sized | 2,434.8 | 1,824.5 | 4,257.3 |

The previous sized pair costs **1,652 cycles** above Exec for the same
112-byte request. Two independent experiments explain part of that gap.

- The [register adapter controls](bridge.s) add about 348 cycles for
  both calls together. They include the vector branches, nested calls,
  register saves and restores, Exec base loads and the result test.
  Adding one real Forbid/Permit pair after FreeMem costs another 194.
- Keeping the sized header, size checks and task protection but
  omitting the doubly linked list saves about 248 cycles. Removing
  both protection sections as well saves another 407. The latter is
  consistent with the separate 194-cycle estimate for one section.
  Count that cost only once. Both controls lose the ability to reclaim
  outstanding objects at shutdown. They are diagnostic only.

These differences include changes to register allocation and code layout.
They give the scale of each cost. The rest includes size and state tests,
rounding, header access, branching and extra C calls. In the baseline
disassembly, `_allocate` saves eight registers and `_take_sized` saves
six even for a large request. GCC emits calls to `_obtain`, `_give`
and `_owner`. The latter immediately returns zero for a large object.
Variant 4 inlines those helpers. Its separate `_individual` saves four
registers, plus the saves in its callers.

## Changes measured separately

These are repeated 96-byte pairs with **one** live object. Local calls
use a procedure frame and an explicit `locfree`. Global calls use
`globalloc` and `globfree`. Sized calls use `AllocObject` and
`FreeObject`. Scope includes `newmem`, one local allocation and
`freelast` with an existing bucket. Bytes include the linked code,
data and static storage. The current port has no sized entries.

| Build | Linked bytes | Local | Global | Sized | Scope |
| --- | ---: | ---: | ---: | ---: | ---: |
| Current port | 920 | 2,940.2 | 3,283.6 | — | 3,175.3 |
| 0, previous prototype | 3,792 | 4,102.3 | 4,628.1 | 4,063.1 | 4,332.7 |
| 1, private insertion | 3,820 | 3,890.3 | 4,664.2 | 4,055.9 | 4,126.1 |
| 2, inline helpers | 3,840 | 3,634.7 | 4,443.9 | 3,879.7 | 3,846.2 |
| 3, shared allocation | 3,668 | 3,654.1 | 4,456.2 | 3,865.0 | 3,862.8 |
| 4, C with shorter release | 3,680 | 3,636.6 | 4,354.2 | 3,831.9 | 3,861.6 |
| 5, shorter register adapters | 3,604 | 3,614.7 | 4,320.3 | 3,814.4 | 3,858.4 |
| 6, C with shared slot return | 3,460 | 3,651.4 | 4,353.0 | 3,832.2 | 3,843.4 |

Steps 1 through 4 are cumulative. Variants 5 and 6 each start at 4.

1. Insert a direct private block into the program task's own list
   without Forbid/Permit. Top-level local entries still use the
   protected global table. Shared slot returns remain protected.
   This saves about 212 cycles locally but adds work to the global path.
2. Force inlining of the small Exec and marker helpers. Use a single
   addition of either 8 or 7 before masking off the bottom three bits
   when rounding, depending on whether a marker is present.
3. [Share the allocation code](shared-take.h) for both families.
   Sized requests of 96 bytes and up branch to the individual allocator
   before entering pool selection. The two families share the small
   request path, saving space at a cost for small sized requests.
4. [Inline the release decision](revised.h) where the caller already
   knows whether it holds task exclusion. Read the marker only below
   the cutoff. Release protection before calling FreeMem.
5. [Shorten the register adapters](dispatch.h) in assembly. The pool
   and list logic stays in C. This saves another 76 bytes and 18 to 34
   cycles per direct pair on this profile. Verify the register, flag,
   error and overflow contracts before considering these adapters.
6. In [freelast](legacy.c), inline the same length and marker decision
   as in explicit release and call the common slot return routine.
   This avoids a second copy of the slot code. It costs a call on
   each pooled release at procedure exit.

Even variant 4 costs about 24% more locally and 33% more globally
than the current port for one direct pair. At 192 live direct objects
with mixed release, the previous prototype and variant 4 take 8,083
and 7,621 cycles locally, 6,518 and 6,254 globally, and 5,659 and 5,433
through the sized entries. An explicit local free still searches one
procedure list. Ordinary scope exit walks the detached list once.

## What an unchecked build can omit

The [compiler](../../../../../programs/blitz2/src/asmlibs.c) copies the
error check area according to the program's initial `chklayout`.
[Token calls](../../../../../programs/blitz2/src/libcall.c) can have
optional before and after checks. `RunErrsOff` can suppress calls in
part of a checked program while the area remains present. All current
[memlib token entries](../../../../../libs/acidlibs/memlib.c) have
empty check fields. A direct jump through the membase table, including
the [string assignment calls](../../../../../libs/acidlibs/strings2lib.c)
and both new sized entries, bypasses token checks even in a checked
program. A call from regular library code into the omitted section
would be invalid in an unchecked executable.

The following **diagnostic builds** use only valid inputs in a live
library. They remove code at C compile time to estimate its cost. They
do not represent executable modes supported by the compiler.

| Variant 4 with one 96-byte pair | Linked bytes | Local | Global | Sized |
| --- | ---: | ---: | ---: | ---: |
| All guards | 3,680 | 3,636.6 | 4,354.2 | 3,831.9 |
| Skip size checks (`g1`) | 3,652 | 3,602.0 | 4,317.2 | 3,800.8 |
| Also skip state and null checks (`g2`) | 3,604 | 3,508.8 | 4,249.8 | 3,728.8 |

The size checks cost roughly 31 to 37 cycles per pair. They reject
overflow in both families and zero in the sized family. The second
control also assumes a valid frame on legacy allocation, a global
frame on legacy release, a live allocator on both sized calls and a
non-null pointer on sized release. It still checks Exec results and
performs all list operations. Neither control implements the
[specified contracts](../../specs/libs/object-memory/spec.md).

Keep these checks in normal code. A release must locate the link to
remove even if the caller is trusted. The inactive allocator must reject
old pointers before dereferencing them. An oversized request must never
wrap around to a small allocation. A real failure can occur on a valid
call. The legacy cleanup, trap and messages must work with `SetErr`
even without runtime checking. [Regression #956](../../../../../tests/bug-orig/libs/memlib-messages-errarea.test.bas)
covers the missing message when it lived in the optional area.

Optional token checks could add diagnostics for caller mistakes. They
cannot speed up the current direct calls. For deeper checks such as pool
link consistency, use an instrumented test build that covers both entry
families and leaves the timed build unchanged.

## Effect on pooled requests and compiled programs

A single warmed 22-byte sized pair goes from 2,135.8 cycles to
2,173.6 with variant 4 and 2,142.5 with variant 5. With 12 live
objects the figures are 1,737.8, 1,780.8 and 1,753.7. Variant 2
is faster on these small sizes at 2,079.1 and 1,689.5, but leaves
only 256 bytes under the 4 KiB limit.

The [document replay](direct-documents.tsv) repeats the
[118-file workload](revised.md#replay-of-the-118-cd-documents)
on the standard A500. With shared empty strings, just 414 of
16,086 sized requests go directly to Exec. The model uses line
lengths plus nine bytes and does no copying or text processing.
Each row gives cycles per allocation and release, weighted by object
count. The [previous run](revised-documents.tsv) supplies column 0.

| Entry and order | 0 | 4 | 5 | 6 |
| --- | ---: | ---: | ---: | ---: |
| Global LIFO | 3,698.5 | 3,567.6 | 3,535.3 | 3,567.7 |
| Global FIFO | 3,853.5 | 3,723.9 | 3,688.6 | 3,723.6 |
| Global mixed | 3,826.4 | 3,697.3 | 3,662.7 | 3,697.4 |
| Sized LIFO | 2,831.6 | 2,849.5 | 2,823.4 | 2,849.6 |
| Sized FIFO | 2,871.8 | 2,890.2 | 2,863.7 | 2,890.3 |
| Sized mixed | 2,892.0 | 2,910.4 | 2,883.8 | 2,910.4 |

In mixed order, variant 4 saves 3.4% on the global path and costs
0.6% more on the sized path than variant 0. In the same run Exec
costs 3,760.9 cycles per pair in mixed order, 2,612.3 in LIFO order
and 2,783.3 in FIFO order. The larger direct gains do not predict the
overall result of a workload dominated by small objects.

The [compiled procedures](direct-procedures.tsv) use the legacy entries.
Here are median cycles per call for selected cases alongside the
[earlier builds](revised-procedures.tsv). Only the final row is Chip-only.

| Case | Port | 0 | 4 | 5 | 6 |
| --- | ---: | ---: | ---: | ---: | ---: |
| One local string, `local16` | 3,584.7 | 3,331.4 | 3,317.1 | 3,307.2 | 3,365.4 |
| Four local strings, `four` | 12,735.4 | 9,654.6 | 9,633.6 | 9,592.1 | 9,858.9 |
| Empty frame, `scratch` | 3,050.1 | 3,310.8 | 3,293.0 | 3,293.0 | 3,284.7 |
| Recursive procedure, `rec20` | 5,094.2 | 4,107.3 | 4,083.7 | 4,074.9 | 4,133.5 |
| Chip-only `local16` | 3,343.2 | 3,335.0 | 3,321.0 | 3,310.8 | 3,368.4 |

All three variants pass the four standard procedure budgets and the
10% limit for `scratch`. All three Chip-only `local16` runs for variant 6
round to 3,368.4 cycles, leaving about 12 cycles under the 3,380 limit.
Variant 4 leaves 59 cycles and takes 2.3% less time than 6 for four
locals. The untimed counters match [the earlier traces](revised-traffic.tsv)
in all 24 cases per build, including zero further AllocMem, TypeOfMem
and FreeMem calls over 2,000 warmed `local16` iterations.

## Reproduction and limits

Use the [previous study's setup](revised.md#reproduction), including
Kickstart 1.3, cycle-exact Amiberry, m68k-amigaos-gcc 16.2-rc29 and
`-m68000 -Os`. Set `CD` to the root of the local Ultimate Blitz Basic
2.1 extraction for the document runs. The [pair runner](pairs.cmake)
builds a private hunk and loads it with the unchanged port. The
[procedure runner](run.cmake) uses the same timed hunk in a private
acidlibs. Each timing uses three cold boots per profile.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench/procedures
build="$PWD/build/amiga-review"
out=$(mktemp -d)
for v in 0 1 2 3 4 5 6; do
    cmake -DBUILD="$build" -DOUT="$out/series$v" -DDIRECT_TIMES=ON -DDIRECT="$v" -P "$study/pairs.cmake"
    m68k-amigaos-size "$out/series$v/lib/memlib.linked"
    m68k-amigaos-objdump -dr "$out/series$v/lib/legacy.o" > "$out/series$v.s"
done
for i in 1 2; do
    cmake -DBUILD="$build" -DOUT="$out/u$i" -DDIRECT_TIMES=ON -DUNTRACKED="$i" -P "$study/pairs.cmake"
    cmake -DBUILD="$build" -DOUT="$out/g$i" -DDIRECT_TIMES=ON -DDIRECT=4 -DSKIP_GUARDS="$i" -P "$study/pairs.cmake"
    m68k-amigaos-size "$out/g$i/lib/memlib.linked"
done
for v in 4 5 6; do
    cmake -DBUILD="$build" -DOUT="$out/proc$v" -DLAYOUT=revised -DDIRECT="$v" -P "$study/run.cmake"
    cmake -DBUILD="$build" -DOUT="$out/trace$v" -DLAYOUT=revised -DDIRECT="$v" -DTRAFFIC=ON -P "$study/run.cmake"
    cmake -DBUILD="$build" -DOUT="$out/docs$v" -DDOCUMENTS=ON -DPROFILE=standard -DCD="$CD" -DDIRECT="$v" -P "$study/pairs.cmake"
    cmake -DBUILD="$build" -DOUT="$out/bounds$v" -DRUNS=1 -DPROFILE=standard -DDIRECT="$v" -P "$study/pairs.cmake"
done
```

[Raw direct measurements](direct-cycles.tsv) keep CIA-B ticks and
control ticks in boot order. For each boot, use
`10 * (ticks - control) / (objects * repeats)`, then take the median.
The [driver](direct.h) measures 64 single pairs, two batches of 32 for
the pair timer and four batches of 32 for the separate phase timers.
The mixed batch visits 192 objects with stride 73. The
[control loops](pairs.h) keep the register setup and omit the calls.
For `scope` the control omits the frame calls too. The pair timers run
with interrupts disabled. They include actual uncontended Forbid/Permit
calls. The direct driver holds an initialized 68-byte list bucket even
for raw Exec and the two adapter controls. The earlier driver did not
do this for raw Exec. Changes in heap placement and free extents affect
the absolute Exec counts, so use controls from the same experiment.

The additional fixed-size runs checked payloads, legacy lengths, marker
origins, nesting and free memory after teardown, including 87/88/89 and
95/96/97 bytes. The prototypes measure successful single-task calls.
They trap on unexpected legacy failures and expect all sized objects
to be released by the test. The complete error paths, forced cleanup,
interleaving and ABI checks remain integration work. The free space
under 4,096 bytes is 416 bytes for variant 4, 492 for 5 and 636 for 6
before that work. These are linked library sizes, independent of the
unchanged per-object storage costs.
