# Small and demand-sized pools for Variant A

The [current design](../design.md) gives every pool a 16-byte header
and 384 bytes of slots. Smaller pools trade unused slots for more headers,
more Exec calls and fewer opportunities to reuse an empty pool. On the
118 documents the best saving in this experiment is 4.76% of allocated
bytes. Most of the saving per object comes from small files. The cost
depends on how often the last object in a pool goes away.

## Sizes under test

Each row gives bytes of slots by class, excluding the 16-byte header.
All areas divide into whole slots and are multiples of eight. Each new
pool starts at the listed size unless the growth rule applies.

| Policy | 12 | 16 | 24 | 32 | 48 | 64 | 96 | Rule |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `fixed` | 384 | 384 | 384 | 384 | 384 | 384 | 384 | Current design |
| `half` | 192 | 192 | 192 | 192 | 192 | 192 | 192 | Smaller uniform size |
| `cap4` | 48 | 64 | 96 | 128 | 192 | 256 | 384 | Four slots |
| `cap6` | 72 | 96 | 144 | 192 | 288 | 384 | 384 | Up to six slots |
| `cap8` | 96 | 128 | 192 | 256 | 384 | 384 | 384 | Up to eight slots |
| `bands` | 96 | 96 | 192 | 192 | 192 | 384 | 384 | Three sizes |
| `grow2` | 24 | 32 | 48 | 64 | 96 | 128 | 192 | Start with two slots, then double |
| `grow4` | 48 | 64 | 96 | 128 | 192 | 256 | 384 | Start with four slots, then double |
| `step` | 192 | 192 | 192 | 192 | 192 | 192 | 192 | Switch to 384 after the first pool |

[Growth](geometry.h) only affects the next pool. Use twice the area of
the first full pool of that class, preferring the non-Chip list, up to
384 bytes. The head can change as full pools reopen and fill again.
With no full pool, start small again. Existing objects stay in place.
No growth counters are needed. The variable layouts split the class
field into two bytes for the list number and the area in eight-byte
units. The header stays at 16 bytes and fixed allocator state at 140.

The [prototype](routing.h) keeps at most two non-Chip spares and one
Chip spare. An empty pool can change class when its area matches the
new request. A mismatch leaves the spare in reserve. The allocator
does not split a larger spare or replace a retained spare with a new one.
A free non-Chip slot needs no size calculation. An available Chip slot
also bypasses the calculation when there is no non-Chip spare to check.

## How much space reaches the caller?

For a **full** pool of 16-byte slots the header takes 4% with 24 slots,
11.1% with eight, 20% with four and 33.3% with two. After the private
byte at `p[n]` the maximum available to callers is 90%, 83.3%, 75%
and 62.5% respectively. For **one live 12-byte request** those pools
cost 400, 144, 80 and 48 bytes respectively. Lower capacity can thus
improve actual utilization even with a higher header share.

The [document replay](variant-a.md#replay-of-118-documents) uses
16,086 nonempty strings, each requesting its text length plus nine bytes.
A shared empty string removes 9,900 allocations in every row. The total
is the **sum** of the live bytes at the end of each load. Each document
starts with no reserves. The peak is the highest single document.
Caller and text are 906,068 and 761,294 bytes respectively, divided by
the total allocation. The individual +8 baseline models memlib's block
header. All rows exclude static state, code and list buckets.

| Policy | Total bytes | Peak | Pool headers | Free slots, bytes | Caller | Text | Change vs fixed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Raw Exec | 962,224 | 46,504 | – | – | 94.16% | 79.12% | – |
| Individual +8 | 1,090,912 | 51,880 | – | – | 83.06% | 69.79% | – |
| `fixed` | 1,250,616 | 55,200 | 46,736 | 124,636 | 72.45% | 60.87% | – |
| `half` | 1,217,480 | 56,576 | 87,328 | 50,908 | 74.42% | 62.53% | −2.65% |
| `cap4` | 1,191,096 | 54,928 | 66,688 | 45,164 | 76.07% | 63.92% | −4.76% |
| `cap6` | 1,198,432 | 54,848 | 54,768 | 64,420 | 75.60% | 63.52% | −4.17% |
| `cap8` | 1,211,032 | 54,960 | 50,352 | 81,436 | 74.82% | 62.86% | −3.17% |
| `bands` | 1,200,616 | 54,864 | 57,120 | 64,252 | 75.47% | 63.41% | −4.00% |
| `grow2` | 1,210,192 | 55,696 | 57,504 | 73,444 | 74.87% | 62.91% | −3.23% |
| `grow4` | 1,210,104 | 55,040 | 51,488 | 79,372 | 74.88% | 62.91% | −3.24% |
| `step` | 1,228,264 | 54,848 | 50,688 | 98,332 | 73.77% | 61.98% | −1.79% |

For the 29 files with at most 32 nonempty lines, `cap4` saves 23.4%,
`grow4` saves 20.6% and `cap8` saves 12.6%. For the 13 files with more
than 300 nonempty lines the savings fall to 0.6%, 1.0% and 1.2%.
Halving the area adds 1.6% in the large group.

There is a lower bound with the current classes, one class per pool
and at most 384 bytes of slots. Occupied slots take 997,028 bytes,
including 151,914 bytes of padding after the marker. The 96-byte class
alone accounts for 101,058 padding bytes. At least 2,921 pools are
needed across the files, costing 46,736 header bytes. The 414 direct
allocations take another 82,216 bytes, including an eight-byte header,
marker and rounding. Even eliminating every empty slot would leave
**1,125,980 bytes**, 3.21% above individual +8. Varying the pool size
alone cannot close that gap in this workload.

With **private empty strings** the [memory model](geometry.cmake)
gives 1,328,512 bytes for individual +8, 1,389,416 for `fixed` and
1,343,080 for the best alternative, `bands`. That leaves a 1.10%
premium. This separate calculation includes all 25,986 requests.

## Cycles and partially empty pools

[Timings](geometry.tsv) are median 68000 cycles per allocation and
release together. The standard A500 has Chip and slow RAM. The second
machine has only Chip RAM. The last column is the share of live backing
still held after freeing half the objects in mixed order on the standard
profile. The split uses the integer part of half the count in each file.

| Policy | Exec allocations | Reverse | Forward | Mixed | Chip reverse | Chip forward | Chip mixed | Held halfway |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Raw Exec | 16,086 | 2,711 | 2,871 | 3,853 | 2,662 | 2,788 | 3,797 | 50.3% |
| `fixed` | 3,335 | 2,270 | 2,286 | 2,295 | 2,296 | 2,311 | 2,319 | 94.8% |
| `half` | 5,872 | 3,160 | 3,175 | 3,256 | 3,155 | 3,171 | 3,253 | 83.0% |
| `cap4` | 4,582 | 2,762 | 2,785 | 2,812 | 2,763 | 2,785 | 2,816 | 92.8% |
| `cap6` | 3,837 | 2,500 | 2,518 | 2,531 | 2,496 | 2,518 | 2,531 | 94.2% |
| `cap8` | 3,561 | 2,389 | 2,408 | 2,416 | 2,416 | 2,430 | 2,440 | 94.5% |
| `bands` | 3,984 | 2,563 | 2,578 | 2,596 | 2,575 | 2,589 | 2,609 | 94.1% |
| `grow2` | 4,008 | 2,568 | 2,592 | 2,602 | 2,588 | 2,611 | 2,623 | 92.0% |
| `grow4` | 3,632 | 2,439 | 2,458 | 2,465 | 2,460 | 2,479 | 2,489 | 94.3% |
| `step` | 3,582 | 2,426 | 2,442 | 2,451 | 2,447 | 2,462 | 2,472 | 93.6% |

With mixed releases, `fixed` spends about 1,351 cycles allocating and
944 releasing. The respective figures are 1,442 and 974 for `cap8`,
1,485 and 980 for `grow4`, and 1,566 and 2,288 for raw Exec. The
`cap8` limit avoids most of the extra Exec calls for large classes.
Starting at four slots and doubling saves only 928 more bytes in total
than `cap8`, while costing 49 more cycles per pair and increasing the
peak by 80 bytes.

The [timing harness](compare.h) uses m68k-amigaos-gcc 16.2-rc29 with
`-Os`, Kickstart 1.3 and three cold boots per machine. Each document
loads in order. Mixed release starts at zero and advances by 73 modulo
the count, or 71 for multiples of 73. Final reserve cleanup is timed.
Subtract the matching empty loop from each phase, sum net CIA-B ticks
across documents, multiply by ten and divide by object count. For
repeated batches also divide by iterations. Take the median across
boots independently for each phase and their sum. The greatest spread
for any complete replay was below 1.3 cycles per pair. Compare against
the `fixed` control here. The common storage return helper changes code
generation slightly from the [previous run](variant-a.md).

### Warm reserves and changing classes

These standard A500 cases measure cycles per pair. For a batch of eight
the test allocates all eight objects before freeing them in reverse.
The alternating test holds one object at a time, repeating requests
of 12, 20, 40 and 81 bytes for 24 rounds after two warmup rounds.

| Policy | One cold 12 | One warm 12 | Eight warm 12 | Alternating | Alternating peak bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Raw Exec | 2,340 | 2,356 | 2,336 | 2,328 | 88 |
| `fixed` | 6,692 | 1,939 | 1,210 | 2,764 | 400 |
| `half` | 6,083 | 1,959 | 1,219 | 2,505 | 208 |
| `cap4` | 6,099 | 2,363 | 1,666 | 4,303 | 592 |
| `cap8` | 6,373 | 2,357 | 1,365 | 4,372 | 752 |
| `grow4` | 6,243 | 2,508 | 1,609 | 4,457 | 592 |
| `step` | 6,589 | 2,439 | 1,277 | 3,075 | 208 |

An empty uniform pool can be formatted for any class. With `cap8`,
the first two spares cost 144 and 208 bytes. Neither can serve the
last two classes, which each require 400 bytes. This leaves 352 bytes
idle and adds repeated Exec calls. On Chip alone the single spare
raises the alternating cost to 5,185 cycles for `cap8` against 2,723
for `fixed`. A policy that evicts mismatched spares could change this
result and would need its own measurements.

## Fragmentation and the largest available block

The [replay](fragment.h) uses the [same CD operations](fragment.md)
plus two synthetic group release tests. The table starts from a single
free extent on the standard A500, with shared empty strings. A hole
here is an extra free extent beyond the largest. With this starting
layout the loss of contiguous capacity equals the bytes held plus the
free bytes in holes. The last two columns give only this loss after
eight inserted columns and after a synthetic mixed release of half the
672 nonempty TEXTVIEW lines.

| Policy | BSPREAD edit held | Edit holes | Bytes in holes | Edit loss | Insert 8 loss | Half text loss |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Raw Exec | 2,664 | 24 | 192 | 2,856 | 4,624 | 46,504 |
| Individual +8 | 3,592 | 24 | 384 | 3,976 | 6,336 | 51,880 |
| `fixed` | 4,400 | 0 | 0 | 4,400 | 6,400 | 55,200 |
| `half` | 4,160 | 0 | 0 | 4,160 | 6,448 | 56,576 |
| `cap4` | 3,856 | 7 | 480 | 4,336 | 6,544 | 54,928 |
| `cap6` | 4,032 | 2 | 128 | 4,160 | 6,272 | 54,848 |
| `cap8` | 3,984 | 1 | 112 | 4,096 | 6,160 | 54,960 |
| `bands` | 4,016 | 1 | 224 | 4,240 | 6,320 | 54,864 |
| `grow2` | 4,328 | 2 | 320 | 4,648 | 6,648 | 55,696 |
| `grow4` | 4,208 | 1 | 208 | 4,416 | 6,416 | 55,040 |
| `step` | 4,832 | 0 | 0 | 4,832 | 6,832 | 54,848 |

* Growing 48 numeric cells to eight characters with `cap4` saves
  544 bytes over `fixed`. Of those, 480 land in holes, leaving only 64
  more bytes for a single large allocation. With `cap8` the gain is
  304 contiguous bytes. On Chip alone `cap8` releases one more spare
  into a second 112-byte hole, leaving the same contiguous capacity.
* Halving the area releases more memory during the TEXTVIEW extension.
  Exec gets 4,784 bytes back in 23 holes. The higher initial cost still
  leaves the largest block 1,376 bytes smaller than with `fixed`.
* In the synthetic test with 192 requests of 12 bytes, releasing every
  other group of four lets `cap4` return entire pools. It holds 2,080
  bytes and leaves 1,760 bytes in 22 holes. Both `fixed` and `cap8`
  keep every pool in use and leave no holes. With requests of 81 bytes
  and groups of two, `half` leaves 46 holes while `fixed` leaves none.
  The refill and cleanup phases check reuse and restoration.
* Pre-existing holes can reverse part of the tradeoff. On the standard
  boot layout, the same sheet edit reduces the largest extent by 2,000
  bytes with `fixed` and 208 with `cap8`. Smaller pools fit into more of
  the existing gaps. The executables differ in size, so use each run's
  own initial largest extent. The [snapshots](geometry-fragment.tsv)
  include both initial layouts and both empty-string conventions.
  Each executable reproduced its snapshots across all three boots.

## Recommendation

Keep the uniform 384-byte area for the first implementation. It is the
fastest pooled case across the three document orders and allows reuse
across classes. If small workloads dominate, `cap8` is a useful second
candidate. It saved 3.17% overall for 5.3% more cycles in mixed order
on the standard A500. Growth adds little here. The next place to look
for a substantial memory saving is the gap between 64 and 96 bytes.
Any intermediate class would also need its own pools, so the padding
total alone overstates the achievable saving.

## Reproduction and limits

Use the [runner](run.cmake) and the [pinned CD inputs](../sizing-files.txt).
Set `cdroot` to the extracted CD and `runner` to an absolute path to
`amiga_run`. Use fresh output directories for each experiment.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench
cmake -DCD="$cdroot" -P "$study/geometry.cmake"
cmake -DCD="$cdroot" -DSHARED_EMPTY=OFF -P "$study/geometry.cmake"
cmake -DGEOMETRY=ON -DOUT=/tmp/pool-geometry-host -P "$study/run.cmake"
for kind in COMPARE CORPUS FRAGMENT
do
    cmake -DGEOMETRY=ON "-D$kind=ON" -DOUT="/tmp/pool-geometry-$kind" \
        -DCD="$cdroot" -DRUNNER="$runner" -P "$study/run.cmake"
done
```

The [host test](geometry-test.c) ran 33,458 slot allocation and release
pairs with ASan and UBSan, with leak detection disabled. It checks the
core, guards, payloads and marker for both memory types at each valid
area of two or more slots. The target runs exercise the policy and
reserve paths. All three repetitions on each machine passed the
allocator checks. An independent host count matched the live, halfway
and retained storage, including the fragmentation snapshots.

These are modeled requests against real Exec calls in a cycle-exact
emulator. The tests omit string copying, legacy wrappers, list buckets,
ABI stubs, MEMF_CLEAR, concurrent callers and allocation failure. The CD replays
cover selected string operations within those programs. The
synthetic tests illustrate sensitivity to allocation order. They do
not estimate how frequently the patterns occur.
