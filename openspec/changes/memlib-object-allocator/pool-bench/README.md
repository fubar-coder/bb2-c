# Pool header experiment, 2026-12-28

For the current design see the [A500 comparison with memlib and
Exec](procedures/revised.md). It covers compiled Blitz procedures,
both allocation interfaces and the 118-document replay.
The [direct allocation study](procedures/direct.md) measures the cost
of the register adapters, list management and checks on the Exec path.

The [C core](pool.c) uses only caller-supplied storage. Both header sizes
support constant-time removal from either a full or an available list
given the pool address. The [Amiga harness](bench.c) supplies the Exec
calls. The [host test](stress.c) uses the same core with offsets into a
test arena. This is a feasibility study for the [allocator design](../design.md).
The design now uses the 16-byte pool header. The [follow-up
measurements](sweep.md) vary the pool size and slot width and compare
address searches, known pool addresses, inline C and 68000 assembly.

**Scope of the measurements.** The original prototypes below retain
their class caches to reproduce the timings. The [current design](../design.md#sized-objects-below-the-cutoff)
reserves a marker only below 96 sized bytes or 88 legacy payload bytes
and needs no pool lookup or address cache. The [Variant A comparison](variant-a.md)
measured a marker on every sized request alongside raw Exec, the original cache and the
intermediate approaches from the [string release study](string-release.md).
The [fragmentation replay](fragment.md) examines the free extents and
largest available block for three string workloads from the CD.
The [pool size experiment](geometry.md) measures smaller uniform pools,
limits on slots per class and growth with demand in Variant A.
The [class comparison](classes.md) tests adding 80-byte slots, replacing
96-byte slots and lowering the cutoff for direct allocations.
The [procedure benchmarks](procedures/README.md) compare the current
memlib with two C pool prototypes in compiled Blitz programs, including
local variables, recursion and temporary string expressions.
The [global list experiment](global/README.md) compares lookup cost and
task exclusion with eight-byte legacy headers. The [updated sizing
model](../design.md#evidence-and-trade-offs) covers the conditional
marker. The cycle counts below are from the initial pool experiment.

## What the 68000 spent

All values below are medians of three independent boots in emulated CPU
cycles. The standard A500 profile has Chip and slow RAM. The second profile
has Chip RAM only. See [cycles.tsv](cycles.tsv) for every size, repetition
and build, including the Chip-only results.

### Isolated operations

Standard A500, GCC 16.2-rc29, memlib's `-Os` settings. Each row measures a
whole operation including any necessary list changes. The rows overlap.
The time to reopen a pool already includes returning its first freed slot.
Slot operations use the 32-byte class.

| Operation | 8-byte pool header | 16-byte pool header |
| --- | ---: | ---: |
| Set up 32 free slots of 12 bytes | 1,556 | 1,547 |
| Set up 12 free slots of 32 bytes | 753 | 745 |
| Set up 4 free slots of 96 bytes | 432 | 424 |
| Link an empty pool into an empty available list | 220 | 182 |
| Take a slot with space left | 191 | 135 |
| Return a slot while other slots remain in use | 256 | 183 |
| Take the last free slot and move to the full list | 395 | 324 |
| Reopen the head of the full list with an available pool present | 599 | 454 |
| Reopen the middle of the full list with an empty available list | 554 | 412 |
| Release the last live slot, unlink in the middle and clear the cache | 499 | 391 |
| Find the pool on a cache hit | 191 | 191 |
| Search 8 partly occupied pools without a match | 1,012 | 1,009 |
| Search 64 partly occupied pools without a match | 4,564 | 4,563 |
| Search 64 full pools without a match | 5,209 | 4,511 |
| One uncontended Forbid/Permit pair | 256 | 256 |
| Exec AllocMem for 32 bytes | 1,545 | 1,550 |
| Exec TypeOfMem | 313 | 319 |
| Exec FreeMem for 32 bytes | 1,166 | 1,161 |

The pool primitives exclude task protection and backing allocation. The
Exec rows use 64 allocations followed by 64 attribute queries and 64
releases in reverse order. A miss scans both memory types and tests a
valid address outside the class, as on a small direct allocation. It
ends before direct block handling. A large class can cost more to search
than an Exec allocation and release combined. The legacy list headers
already identify the pool and avoid this search.

The compact layout keeps the back link and counters in a free slot,
allocating that slot last. Full pools encode one of 14 class/type IDs in
the two low bits of each link. The wider layout stores all fields directly.
At `-Os` the pool core including tables takes 644 vs 548 bytes of text.
At `-O2` it takes 668 vs 564. The 8-byte header thus costs 96 more bytes
of code at `-Os`, offsetting the first 12 pools' savings in this build.

### Comparing the complete allocation and release paths in the harness

One batch allocates K objects of the same size and releases them in
reverse order. The unit is cycles **per object for allocation and release
together**. The baseline uses raw `AllocMem(bytes, MEMF_PUBLIC)` and
`FreeMem(ptr, bytes)` with the size known at release. The pooled path
includes class and type selection, Forbid/Permit around state changes,
lookup on each sized release, and actual Exec calls when needed.

- **Cold** starts without a pool, calls AllocMem and TypeOfMem, sets up
  slots, and returns the pool to Exec after the batch.
- **Warm** starts with a spare of the right class and ends with it empty
  again. This includes detaching and reattaching it on every batch.
- **Occupied** keeps one other live slot throughout. Its allocation and
  release are outside the timed interval.

The following measurements use the `prime` build with 32-byte requests.
It indexes 24 class bytes by `(bytes - 1) >> 2` and remembers the selected
pool before taking a slot. Standard A500, rounded to the nearest cycle.

| K | Exec, 16-byte build | Cold 8 | Cold 16 | Warm 8 | Warm 16 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 2,710 | 7,160 | 6,959 | 2,914 | 2,715 |
| 2 | 2,597 | 4,553 | 4,392 | 2,429 | 2,272 |
| 8 | 2,565 | 2,599 | 2,466 | 2,063 | 1,935 |
| 12 | 2,573 | 2,414 | 2,285 | 2,058 | 1,931 |

With one other object still live, one pair costs 2,164 cycles for the
compact pool and 2,040 for the wider pool. The initial `-Os` implementation
with a linear size search and a cache updated only by successful lookups
took 2,341 and 2,215. With an empty spare it took 3,175 and 2,979.
The two changes together help the 32- and 96-byte workloads. For a batch
of 32 twelve-byte strings, the linear search already stops at the first
entry. The warm 16-byte pool goes from 1,823 to 1,865 cycles per object.

First K whose median beats raw Exec in the **same** build, through one
pool's capacity. The 32-byte cold crossover at seven is a near tie
(2,558.57 vs 2,559.84 cycles). At eight the advantage is clear.

| Bytes | Capacity | Standard cold 8 / 16 | Standard warm 8 / 16 | Chip-only cold 8 / 16 | Chip-only warm 8 / 16 |
| ---: | ---: | --- | --- | --- | --- |
| 12 | 32 | 14 / 11 | 3 / 2 | 18 / 13 | 3 / 2 |
| 32 | 12 | 9 / 7 | 2 / 2 | 11 / 9 | 2 / 2 |
| 96 | 4 | neither | 2 / 2 | neither | 2 / 2 |

These are workload-specific measurements. The harness limits each batch
to one pool, requests public memory without clearing, and reuses a single
spare of the same class. It omits legacy list operations, the membase ABI,
direct fallback, allocation failures, reclassification between batches and
competing tasks. A real program's Exec free list can have a different shape.
The measured warm path does not prove that procedure or string benchmarks
will improve. Check the existing budgets after integration.

## Exec memory accounting

The [classic Exec allocation documentation](https://wiki.amigaos.net/wiki/Obsolete_Exec_Memory_Allocation)
describes the free list. The NDK's `exec/memory.h` defines an eight-byte
allocation quantum. The 68000 build checks `sizeof(struct MemChunk) == 8`
and `sizeof(struct MemHeader) == 32`. A MemHeader covers a memory region.
Each MemChunk occupies the start of a free extent. AllocMem consumes no
extra header per live allocation. The old memlib header is separate.

With task switching forbidden, the harness measured AvailMem(MEMF_PUBLIC)
before, during and after 64 simultaneous allocations. Every run recovered
the initial value after release.

| Requested bytes each | Bytes taken for 64 | Bytes each |
| --- | ---: | ---: |
| 1, 4, 8 | 512 | 8 |
| 9, 12, 16 | 1,024 | 16 |
| 24 | 1,536 | 24 |
| 32 | 2,048 | 32 |
| 96 | 6,144 | 96 |
| 97 | 6,656 | 104 |
| 392 | 25,088 | 392 |
| 400 | 25,600 | 400 |

For 32 simultaneous 12-byte objects raw Exec takes 512 bytes and a full
pool takes 392 or 400. For twelve 32-byte objects Exec takes 384 bytes
and a pool takes 392 or 400. The fixed state in this prototype costs
another 152 bytes for list heads and caches plus eight for spare tracking,
shared across pools. The prototype's backing arrays for isolated test cases
are test fixtures. An empty spare still consumes its whole allocation.

The [string model](../sizing.cmake) uses an eight-byte **memlib** header
for the individual baseline. Removing it for all 25,986 requests saves
exactly 207,888 bytes under eight-byte rounding. Raw Exec therefore takes
1,120,624 bytes against 1,328,512 for the original baseline. The 16-byte
pool and eight-byte direct header model takes 1,387,072 bytes, 23.78%
more than raw Exec and 4.41% more than the original baseline. These are
sums over separate files, excluding global bookkeeping. Raw Exec alone
provides no list of outstanding client objects for cleanup after abort.

## Reproduction

Run from the repository root with a fresh output directory for each
invocation. The host command needs a 64-bit C compiler and sanitizers.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench
cmake -DOUT=/tmp/pool-host -P "$study/run.cmake"
cmake -DOUT=/tmp/pool-amiga -DRUNNER="$PWD/build/amiga/host/tools/amiga_run/amiga_run" -P "$study/run.cmake"
```

The host test used GCC 16.2.1, ASan and UBSan. LeakSanitizer could not
inspect processes in this sandbox, so the recorded run used
`ASAN_OPTIONS=detect_leaks=0`. Each layout passed 1,041,292 takes and
returns, 11,732 invariant checks, 257,991 transitions to full and 13,019
detachments with a peak of 1,117 live objects. Tests check live data,
slot partitioning, list links, cache validity, reuse, mixed alignment and
guard bytes across all seven classes and both memory types. Host offsets
exercise the same tag logic. Target pointers, register preservation,
real task switches and OS behavior still need Amiga tests.

The second command requires the cross compiler, Amiberry and the project's
A500 setup. Point `AMIGA_EMULATION_DIR` at another local extraction if
needed. The [runner](run.cmake) uses Kickstart 1.3, the cycle-exact A500
settings from the repo's perf tests and warp mode. It repeats both profiles
three times. Use `-DRUNS=1` for a smoke test. Each boot runs six binaries
in order. `test` uses `-Os`, `opt` uses `-O2`, and `prime` uses `-Os`
with the class table and cache change. The suffix gives the pool header
size. The assembly stub only jumps to the C entry point.

The timed loop calls the operation through a function pointer with the
same arguments and result store as its control. Interrupts are disabled
during each short sample to exclude scheduler noise. The protection
measurement therefore covers the uncontended case only. The CIA-B timers
give one tick per ten CPU cycles. For each timing line in the target output
(`case arg iterations ticks control`), subtract the control ticks, multiply
by ten and divide by iterations and objects per batch. Only `exec`, `cold`
and `warm` use the batch size from the preceding `batch` line. The argument
is bytes for size-specific cases and pool count for searches. The TSV
contains median cycles and all three net tick counts in run order. Minor
differences of a few cycles can come from timer phase and DMA. No times
here are host wall-clock measurements.
