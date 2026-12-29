# A500 cycles with exact legacy lengths and conditional markers

The [direct allocation follow-up](direct.md) breaks down the overhead
of individual Exec blocks and measures smaller C variants. This page
records the baseline for that comparison.

Measured on 2026-12-29 against the C port at `b51f00fb3`. The
[revised prototype](revised.h) uses both entry families in one
memlib. It keeps the legacy eight-byte header and the length at
`payload - 4`. The marker follows payloads up to 87 bytes through
the legacy entries and requests up to 95 bytes through the sized entries.
The pool has 384 bytes of slots after its 16-byte header. Direct sized
allocations have a doubly linked 16-byte header. The legacy entries
use the [64 global chains and 32-comparison steps](../global/links.h),
one list per procedure and the program task's private frame stack.

**Main result.** On the standard A500, four local strings cost 24.2%
fewer cycles in a compiled function. A temporary expression with an
empty list costs 8.5% more. On the CD line sizes the current global
list is competitive for newest-first release. The revised global lists
cut oldest-first release and allocation together by 63.9%. With the
sized entries, mixed release and allocation together beat Exec by 23.1%.
Exec leads the sized entries by cycle count in the two ordered runs.

## Compiled Blitz procedures

Median 68000 cycles per invocation over three cold boots. Percentages
use the current port on the same machine as denominator. Standard has
Chip and slow RAM. Chip has Chip RAM only. Both run the regular compiler,
unchanged string libraries and the same programs. These programs call
the legacy entries. They have no direct Exec equivalent because raw
Exec provides no procedure stack or automatic cleanup.

| Case | Standard current | Revised | Change | Chip current | Revised | Change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `pstr` | 7,269.8 | 5,792.4 | -20.3% | 8,333.9 | 6,018.4 | -27.8% |
| `fstr` | 7,344.7 | 5,864.9 | -20.1% | 8,411.5 | 6,091.9 | -27.6% |
| `pgrow` | 9,957.8 | 8,697.0 | -12.7% | 11,595.7 | 8,935.9 | -22.9% |
| `rec20` | 5,094.2 | 4,107.3 | -19.4% | 5,216.1 | 4,436.8 | -14.9% |
| `local16` | 3,584.7 | 3,331.4 | -7.1% | 3,343.2 | 3,335.0 | -0.2% |
| `numbers` | 532.5 | 532.5 | +0.0% | 534.4 | 532.6 | -0.3% |
| `four` | 12,735.4 | 9,654.6 | -24.2% | 12,209.9 | 10,006.9 | -18.0% |
| `scratch` | 3,050.1 | 3,310.8 | +8.5% | 3,050.6 | 3,311.1 | +8.5% |
| `store` | 6,793.8 | 6,805.1 | +0.2% | 6,564.0 | 6,817.5 | +3.9% |
| `join` | 7,564.2 | 6,086.9 | -19.5% | 8,399.5 | 6,311.4 | -24.9% |
| `wide` | 9,747.7 | 7,663.6 | -21.4% | 9,977.4 | 7,890.5 | -20.9% |
| `step` | 16,946.6 | 14,262.9 | -15.8% | 17,752.6 | 14,617.8 | -17.7% |

Each [additional case](btemps.bas) runs 2,000 times after one warmup
call. The [case descriptions](README.md#what-each-case-measures) also
cover the regular procedure and recursion fixtures. For `rec20`, divide
the time for 100 descents by 2,100 calls after subtracting the outer loop.
The [procedure data](revised-procedures.tsv) include all raw ticks.
The largest spread over three boots was 8.1 cycles or less.

- `local16` makes one local assignment with a seven-character string.
  Its 16-byte payload now needs a 32-byte slot. On Chip the current
  first two runs set the limit at 3,380 cycles. The three revised
  results were 3,334.97, 3,334.89 and 3,335.06. The [separate counters](revised-traffic.tsv)
  confirm 2,000 allocations and releases with zero further AllocMem,
  TypeOfMem and FreeMem calls on both machines.
- `four` amortizes frame entry and exit across four such blocks.
  `join` and `wide` each use a string parameter and a local result.
  The revised library meets the four [standard budgets](../../../../../tests/perf/budgets.txt)
  for `pstr`, `fstr`, `pgrow` and `rec20` in every run.
- `scratch` opens and closes 2,000 empty lists with no allocated
  blocks. Its cost stays within the 10% limit. `store` adds a second
  frame and one local allocation per iteration. These calls explain
  why a temporary expression can behave differently from a function
  that allocates several locals.

## Direct comparison of allocation and release

The [driver](pairs.h) loads the build's actual `memlib.obj` and the
same revised hunk used by the compiled programs into one machine.
It calls Exec's AllocMem and FreeMem vectors or a pair of membase
entries with the same payload size and MEMF_PUBLIC. Local means
`localloc` and `locfree` inside a procedure. Global means `globalloc`
and `globfree` at program level. Sized means `AllocObject` and
`FreeObject` through offsets 16 and 20. Exec and the sized calls need
the original count on release. The legacy entries check membership.

Standard A500 cycles per **allocation plus release** in a repeated batch.
First allocate all K blocks, then release them. LIFO releases newest
first, FIFO oldest first. Mixed visits index zero then advances by 73
modulo 192. A single block returns the pool to the reserve every time.
For larger batches extra pools beyond the reserve must be obtained again.

| Bytes | K | Order | Exec | Current local | Revised local | Current global | Revised global | Sized |
| ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 8 | 1 | LIFO | 1,688 | 2,571 | 2,589 | 2,900 | 2,911 | 2,134 |
| 16 | 1 | LIFO | 2,073 | 2,822 | 2,583 | 3,157 | 2,918 | 2,135 |
| 22 | 1 | LIFO | 2,331 | 2,821 | 2,580 | 3,157 | 2,912 | 2,134 |
| 29 | 1 | LIFO | 2,327 | 2,825 | 2,589 | 3,159 | 2,921 | 2,135 |
| 87 | 1 | LIFO | 2,330 | 2,943 | 2,588 | 3,271 | 2,917 | 2,137 |
| 88 | 1 | LIFO | 2,331 | 2,951 | 4,101 | 3,285 | 4,621 | 2,137 |
| 95 | 1 | LIFO | 2,331 | 2,942 | 4,101 | 3,271 | 4,626 | 2,145 |
| 96 | 1 | LIFO | 2,329 | 2,937 | 4,101 | 3,268 | 4,628 | 4,056 |
| 97 | 1 | LIFO | 2,330 | 2,938 | 4,101 | 3,270 | 4,625 | 4,056 |
| 16 | 4 | LIFO | 2,187 | 2,881 | 2,268 | 3,213 | 2,593 | 1,808 |
| 22 | 12 | LIFO | 2,397 | 2,838 | 2,257 | 3,173 | 2,586 | 1,736 |
| 29 | 8 | LIFO | 2,388 | 2,912 | 2,309 | 3,238 | 2,642 | 1,756 |
| 95 | 4 | LIFO | 2,444 | 2,995 | 4,158 | 3,336 | 4,672 | 2,006 |
| 22 | 192 | LIFO | 2,881 | 3,186 | 2,621 | 3,518 | 2,958 | 2,049 |
| 22 | 192 | FIFO | 2,884 | 8,217 | 6,846 | 8,548 | 3,023 | 2,046 |
| 22 | 192 | mixed | 3,904 | 6,744 | 4,776 | 7,070 | 3,016 | 2,065 |
| 96 | 192 | FIFO | 3,107 | 8,632 | 9,109 | 8,965 | 5,489 | 4,651 |
| 22 | 1000 | FIFO | 3,049 | 29,102 | 24,781 | 29,435 | 3,467 | 2,115 |

For 29 bytes the first sized pair costs 5,490 cycles, including a new
pool and TypeOfMem, against 2,330 for Exec. A repeat with a matching
spare costs 2,135 against 2,327. With eight live 29-byte objects the
repeated cost falls to 1,756 against 2,388. A 96-byte sized request
always needs Exec plus direct tracking. The new legacy path pays a
similar penalty from 88 payload bytes onward. The 87/88 and 95/96
steps change the storage provider as well as marker handling.

The 22-byte event cases distinguish list cost from pool cost. At 1,000
oldest-first releases, each explicitly freed local block still requires
searching the single procedure list. The 64 heads apply to global
blocks only. Ordinary procedure exit walks the detached list once.

[All 444 results](revised-pairs.tsv) include first and repeated batches on
both machines. The first batch starts without a spare. Its final reserve
is returned to Exec during untimed teardown. For a single pair its
timer granularity is ten cycles and phase effects matter more than in
the repeated loop. Avoid inferring a universal crossover from one heap
shape or a small difference.

## Replay of the 118 CD documents

The [sizing inputs](../../sizing-files.txt) supply 16,086 nonempty line
lengths plus nine bytes each. All four paths omit the same 9,900 empty
lines to isolate allocator cost. This models shared empty strings.
It measures allocation and release without text processing, copying or
a string arena. Each file starts fresh. All its objects are live before
the first release. Mixed uses the [earlier permutation](../compare.h).
The results are weighted by object count, in cycles per pair.

| Machine | Release | Exec | Current global | Revised global | Sized | Revised global vs current | Sized vs Exec |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Standard | LIFO | 2,612.2 | 3,655.7 | 3,698.5 | 2,831.6 | +1.2% | +8.4% |
| Standard | FIFO | 2,783.4 | 10,677.1 | 3,853.5 | 2,871.8 | -63.9% | +3.2% |
| Standard | Mixed | 3,760.8 | 8,295.5 | 3,826.4 | 2,892.0 | -53.9% | -23.1% |
| Chip | LIFO | 2,561.5 | 3,521.6 | 3,755.3 | 2,896.3 | +6.6% | +13.1% |
| Chip | FIFO | 2,687.7 | 10,532.6 | 3,914.2 | 2,937.0 | -62.8% | +9.3% |
| Chip | Mixed | 3,694.9 | 8,165.3 | 3,887.8 | 2,957.3 | -52.4% | -20.0% |

Use these [matched runs](revised-documents.tsv) when comparing APIs.
The [earlier Variant A study](../variant-a.md) called specialized C
helpers and included draining spares. Here the timed loops go through
the library vectors with register preservation, flag checks, actual
Forbid and Permit calls, and all required pool and direct allocations.
Init, procedure entry and exit, finalization and the release of retained
spares are outside the pair and document timers. The difference between
studies cannot be attributed to the marker byte alone.

## Limits of this prototype

The [library experiment](legacy.c) inlines slot selection and the
return of detached procedure blocks. Fresh pool creation stays in a
shared function. It uses C for the allocator, with the regular entry
thunks. The linked hunk including static state is 3,792 bytes, up from
920 bytes. That leaves **304 bytes** under the 4 KiB target. The
benchmark traps on unexpected legacy failures and checks for survivors
instead of implementing error recovery and forced cleanup of outstanding
sized objects. Check size again after integration. These tests cover
successful single-task execution and uncontended protection. They do
not measure simultaneous users, task latency or allocation failures.

## Reproduction

Use an Amiga build of the pre-change port and the normal emulator
setup. The runs used m68k-amigaos-gcc 16.2-rc29, `-m68000 -Os`,
Kickstart 1.3 and the project's cycle-exact Amiberry A500 profiles.
The [procedure runner](run.cmake) uses a separate session for each
program, build and profile. It verifies the original acidlibs by
rejoining the installed objects. Use a fresh directory for each driver.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench/procedures
build="$PWD/build/amiga-review"
out=$(mktemp -d)
cmake -DBUILD="$build" -DOUT="$out/current" -DLAYOUT=current -P "$study/run.cmake"
cmake -DBUILD="$build" -DOUT="$out/revised" -DLAYOUT=revised -P "$study/run.cmake"
cmake -DBUILD="$build" -DOUT="$out/revised" -DLAYOUT=revised -DTRAFFIC=ON -P "$study/run.cmake"
cmake -DBUILD="$build" -DOUT="$out/pairs" -P "$study/pairs.cmake"
cmake -DBUILD="$build" -DOUT="$out/docs" -DDOCUMENTS=ON -DCD="$CD" -P "$study/pairs.cmake"
m68k-amigaos-size "$build/libs/acidlibs/memlib.linked" "$out/revised/timed-revised/memlib.linked"
```

Set `CD` to the root of the local Ultimate Blitz Basic 2.1 extraction.
Only the last replay needs it. The [pair runner](pairs.cmake) needs no
CD for the fixed sizes. It checks the RAM profile and requires zero
failures. The driver checks task nesting and free memory after teardown,
and validates payloads, legacy lengths and pooled markers in a separate
untimed pass over fixed sizes. Interrupts are disabled during each pair
or document sample. The control loop uses the same register assignments
and omits the two vector calls. Inspect the loops with
`m68k-amigaos-objdump -dr "$out/pairs/pairs.o"`.

One CIA-B tick equals ten cycles. Subtract controls for each boot
before taking the median across three boots. For procedures use
`(10 * ticks / iterations - 10 * control_ticks / 20000) / calls_per_iteration`.
For pairs use `10 * (ticks - control) / (count * repeat)`, with repeat
one for the first batch. For documents sum ticks per order and method
over all files and divide the net cycles by 16,086. The TSV columns
with comma-separated values retain boot order.
