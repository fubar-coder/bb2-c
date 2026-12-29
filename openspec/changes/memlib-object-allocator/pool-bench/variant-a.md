# Variant A on the A500

The experimental sized allocator
with a byte at `p[n]` uses **16.6% to 40.7% fewer cycles than raw Exec**
on the standard A500 in this string model. It uses **30.0% more memory**
while all objects are live. Compared with the class cache at the same
pool size, it saves 6.5% to 26.3% of the cycles and 0.26% of the memory.
The main gain comes from releasing objects in arbitrary order.

These are measurements of the [prototype](routing.h). The primary
comparison used an eight-byte direct header. The 16-byte alternative
below changes only direct tracking. Both use a 16-byte **pool** header
and 384 bytes of slots. Both include markers on large direct objects.
The [later design](../design.md#sized-objects-below-the-cutoff) keeps
the 16-byte direct header and omits markers at 96 bytes and above.

## Replay of 118 documents

Each [input](../sizing-files.txt) starts empty. Allocate one object
per nonempty line in file order, then release all objects in reverse,
forward or mixed order. Include returning all reserves to Exec before
the next document. A request is the line length plus nine bytes for
string metadata and termination. The shared empty string removes 9,900
requests from every variant, leaving 16,086 objects. Allocation and
release use the same original size.

Median 68000 cycles **per allocation and release together**, weighted
by object count. The last three columns use the Chip-only profile.

| Variant | Reverse | Forward | Mixed | Chip reverse | Chip forward | Chip mixed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Raw Exec | 2,711 | 2,871 | 3,854 | 2,667 | 2,790 | 3,800 |
| Compact 8-byte pool header and cache | 2,719 | 2,877 | 3,411 | 2,763 | 2,925 | 3,530 |
| Class cache | 2,418 | 2,554 | 3,100 | 2,461 | 2,602 | 3,218 |
| Cache and 128-entry address index | 2,516 | 2,538 | 2,735 | 2,545 | 2,571 | 2,786 |
| Offset only when padding permits | 2,612 | 2,643 | 2,691 | 2,644 | 2,677 | 2,726 |
| **A, eight-byte direct header** | **2,260** | **2,276** | **2,284** | **2,271** | **2,291** | **2,297** |
| A, 16-byte direct header | 2,262 | 2,267 | 2,280 | 2,274 | 2,283 | 2,293 |
| Class cache, 768 bytes of slots | 1,960 | 2,006 | 2,389 | 2,013 | 2,059 | 2,509 |
| Class cache, 1,536 bytes of slots | 1,771 | 1,792 | 2,045 | 1,832 | 1,853 | 2,160 |

In mixed order on the standard A500, allocation takes 1,351 cycles
with A, 1,340 with the class cache and 1,566 with Exec. Release alone
takes **933**, **1,759** and **2,288** respectively. A reads the byte
and subtracts four times its value to recover the pool. Zero selects
a tracked individual allocation. The cache and search disappear.
The [earlier conditional byte](string-release.md) still needs a size
test and a lookup for unmarked objects. The [larger pools](sweep.md)
reduce the number of backing allocations but leave more slots empty.

## Memory cost

These are sums of separate per-file snapshots from `AvailMem(MEMF_PUBLIC)`.
No program held all 118 files at once. The second snapshot follows
half the releases in mixed order on the standard A500, rounded down per
file. The fraction in use divides the 906,068 client bytes by all live
backing bytes. Counts of Exec allocations follow from the class counts
per input and the number of direct allocations. Fixed state is paid
once per allocator and excluded from the snapshots.

| Variant | Exec allocations | All live, bytes | Client share | Half released, bytes | Fixed state, bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Raw Exec | 16,086 | 962,224 | 94.16% | 484,464 | 0 |
| Compact | 3,341 | 1,230,400 | 73.64% | 1,165,112 | 172 |
| Cache or conditional byte | 3,341 | 1,253,872 | 72.26% | 1,187,960 | 172 |
| Address index | 3,341 | 1,253,872 | 72.26% | 1,187,960 | 684 |
| **A, eight-byte direct header** | **3,335** | **1,250,616** | **72.45%** | **1,185,096** | **140** |
| A, 16-byte direct header | 3,335 | 1,253,928 | 72.26% | 1,186,976 | 140 |
| Cache, 768 bytes of slots | 2,099 | 1,406,800 | 64.41% | 1,364,248 | 172 |
| Cache, 1,536 bytes of slots | 1,515 | 1,799,888 | 50.34% | 1,763,624 | 172 |

The largest single file by live allocation cost uses 46,504 bytes
with Exec and 55,200 with A. For this file of 672 lines, after 336
mixed releases the figures are 23,360 and 55,200. A free slot can serve
another object of its class immediately. Exec can reuse the storage
only after the whole pool empties and leaves the reserve. Across the
118 files A still holds 94.8% of its backing bytes halfway through
mixed release, compared with 62.1% in reverse order. Raw Exec holds
about 50% in both cases. Every cold run recovered the starting value.

Here is the accounting for A with 2,921 pools and 414 direct objects.

| Component | Bytes |
| --- | ---: |
| Requests including string metadata and terminators | 906,068 |
| Private bytes at the ends of the requests | 16,086 |
| Remainder of occupied slots | 151,914 |
| Entire unused slots | 124,636 |
| Pool headers | 46,736 |
| Direct headers | 3,312 |
| Direct rounding | 1,864 |
| **Total** | **1,250,616** |

The smaller total than the class cache depends on this distribution.
Class changes leave 13 fewer pools across file boundaries and move
seven 96-byte requests to Exec. The sum for individual allocations
including the old eight-byte memlib header is 1,090,912 bytes, so A
costs 14.64% more by that comparison. The [earlier model](../design.md#evidence-and-trade-offs)
counts every blank line as a separate allocation. With those 25,986
requests, A costs 1,389,416 bytes against 1,387,072 for the cache,
1,328,512 with individual memlib headers and 1,120,624 for raw Exec.

## Where the result changes

Standard A500, cycles per pair. Warm runs start with a same-class spare
where pooling applies. The two line counts refer to the [same two
documents](string-release.md#a500-results) used in the earlier study.
All columns were timed again with the same harness.

| Requests | Order | Exec | Cache | Index | Conditional byte | A | A, 16-byte direct |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| One 12-byte view, cold | Reverse | 2,350 | 7,320 | 7,611 | 7,603 | 6,662 | 6,765 |
| One 12-byte view, warm | Reverse | 2,344 | 2,104 | 2,438 | 2,432 | 1,919 | 1,919 |
| 24 × 12, warm | Reverse | 2,410 | 1,249 | 1,314 | 1,550 | 1,191 | 1,190 |
| 32 × 12, cold | Reverse | 2,445 | 1,411 | 1,492 | 1,715 | 1,498 | 1,508 |
| 192 × 12 | Mixed | 3,671 | 1,969 | 1,697 | 2,276 | 1,394 | 1,390 |
| 192 × 32 | Mixed | 3,787 | 2,600 | 2,036 | 2,840 | 1,865 | 1,872 |
| 192 × 81 | Mixed | 4,129 | 4,676 | 3,298 | 2,972 | 2,613 | 2,641 |
| 192 × 95 | Mixed | 4,042 | 4,673 | 3,304 | 2,972 | 2,605 | 2,633 |
| 192 × 96 | Mixed | 4,041 | 4,672 | 3,299 | 4,913 | 7,316 | 5,487 |
| 192 × 97 | Mixed | 4,206 | 7,377 | 7,420 | 7,567 | 7,309 | 5,483 |
| 672 lines | Reverse | 2,641 | 2,533 | 2,659 | 2,705 | 2,322 | 2,347 |
| 672 lines | Mixed | 6,613 | 4,906 | 3,783 | 2,957 | 2,414 | 2,436 |
| 670 lines | Mixed | 6,399 | 3,350 | 2,742 | 2,552 | 2,092 | 2,110 |

- A single cold view pays for a whole 400-byte pool. One warm view
  leaves the same 400 bytes reserved. Raw Exec takes 16 bytes while
  live and returns them all. A 12-byte view now needs a 16-byte slot.
  For 32 live views A needs 800 bytes, the old cache 400 and Exec 512.
  For 192 live 32-byte requests A needs 9,600 bytes in 48-byte slots,
  the cache 6,400 and Exec 6,144.
- String capacity 86 requests 95 bytes and still fits a 96-byte slot.
  Capacity 87 requests 96 bytes and goes directly to Exec. With 192
  such objects A grows from 19,200 to 21,504 bytes. Raw Exec uses
  18,432 in both cases. The byte eliminates the pool search, but
  the eight-byte direct header has a single link and the size.
  Unlinking a direct block can still require a predecessor search.
- For 192 direct 96-byte requests the eight-byte header takes 4,133
  cycles in reverse and 8,424 forward. Adding a back link and padding
  gives a 16-byte header, 4,639 cycles in reverse and 4,530 forward.
  It costs eight bytes per direct object. Only 2.6% of document
  requests go direct, so the two headers differ by less than 0.4% in
  the complete replay. The chosen back link bounds the time spent
  under task exclusion even with many large live strings.

## Reproduction and limits

Use the [original setup](README.md#reproduction), the extracted CD and
fresh output directories. Add `-DCD=/path/to/ultimate-blitz-basic-2.1`
before `-P` if needed.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench
runner="$PWD/build/amiga/host/tools/amiga_run/amiga_run"
cmake -DCOMPARE=ON -DOUT=/tmp/pool-cases -DRUNNER="$runner" -P "$study/run.cmake"
cmake -DCORPUS=ON -DOUT=/tmp/pool-files -DRUNNER="$runner" -P "$study/run.cmake"
cmake -DSHARED_EMPTY=ON -DEXTRA_BYTES=1 -P "$study/../sizing.cmake"
```

[All samples](variant-a.tsv) contain three net CIA-B tick counts per
phase. The two runs above each boot both cycle-exact A500 profiles
three times with Kickstart 1.3, using m68k-amigaos-gcc 16.2-rc29 at
`-Os`. The standard profile includes slow RAM. The pooled builds use
inline C for common slot operations except for the compact header,
which requires its own free-slot bookkeeping. The raw reference in
the `fixed` binary uses `AllocMem(n, MEMF_PUBLIC)` and `FreeMem(p, n)`.
It has no abort cleanup list. `fixed` is A and `double` changes the
direct list. `padding` uses the conditional byte. `index128` adds a
page index to the class cache.

The [harness](compare.h) precomputes each release order. Mixed visits
index zero then advances by 73 modulo the count, or 71 for multiples
of 73. Each permutation visits every object once. Interrupts are off
during each timed loop. Subtract the matching empty loop for each
phase. Multiply net ticks by ten and divide by iterations and object
count. For the corpus sum ticks across files first. Take the median
across boots separately for allocation, release and their sum. The
largest spread across boots for a complete replay was under 1.3 cycles
per pair. Compare variants within this study because the earlier
harnesses differ in timing loops, direct handling and spare limits.

Memory readings, payload checks and permutation setup are outside
the timed loops. Halfway readings cover batches of 192 or more and
each file in the corpus. Retained bytes are measured before draining
warm reserves. The harness checks the first and last client byte,
alignment, empty lists, task nesting and return to the initial free
memory. The measured live and halfway values matched an independent
count of occupied pools, reserves and rounded direct allocations.

The prototype includes uncontended Forbid and Permit, TypeOfMem on
new pools, up to two Fast and one Chip spare, and real Exec calls.
It omits string copying, CLEAR, legacy list operations and ABI stubs.
The workload exercises neither allocation failure nor concurrent tasks,
interleaved allocation and release, or reuse between classes. Results
for these batches do not predict the final procedure timings.
