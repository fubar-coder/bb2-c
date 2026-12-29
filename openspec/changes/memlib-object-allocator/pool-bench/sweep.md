# Pool size, release order and inlining

Keep the 16-byte header, 384 bytes of slots and 96-byte cutoff as the
starting point. Larger pools help sustained demand, especially when
many objects in a class are released out of order. They cost more when
a class has few users. Keep the common slot operations in inline C.
The measurements below are from an isolated prototype predating
the [unconditional trailing byte experiment](variant-a.md).
Request sizes and searches in this report describe that prototype.

## Which releases search for a pool?

- For a legacy block, the second longword gives the pool or the Exec
  byte count. Returning a slot to that pool takes constant time.
  `locfree` and `globfree` still have to find the block in their own
  list. `freelast` already visits each block once.
- A pooled object from `AllocObject` has no memlib header. The
  corresponding `FreeObject` checks the class cache and on a miss
  searches by address. The head of the available list answers where
  the next allocation can go. The object being released may be anywhere
  in either list. Returning the first slot of a full pool moves the pool
  to the head of the available list. A second release need not move it.
- The [string design](../../string-memory-management/design.md) gives
  owned buffers and builder views to the sized interface. Reusing an
  existing capacity needs no release. Changing capacity, cleaning up
  parameters or discarding an array with owned strings can require
  individual releases. Final teardown can instead free the backing pools.
  The number of legacy call sites gives no runtime frequency for these
  future operations.

## Cost with 192 live slots

Standard A500, median 68000 cycles **per allocation and release together**.
Allocate all 192 objects, then free them in reverse order or in steps of
73 modulo 192. Each batch starts and ends with no pools. Compare inline C
using the class cache and address search with the same slot width and a
tagged pool pointer at slot offset 4. The known-pool case includes writing,
reading and decoding the tag. It omits legacy list insertion, membership
checks and unlinking. A 96-byte slot holds up to 88 legacy payload bytes.
This comparison isolates routing and makes no prediction of total
`locfree` time.

| Slot bytes | Slot area | Pools | Reverse, sized | Reverse, known | Mixed, sized | Mixed, known |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 32 | 384 | 16 | 1,931 | 1,796 | 2,844 | 1,858 |
| 32 | 768 | 8 | 1,679 | 1,558 | 2,348 | 1,621 |
| 32 | 1,536 | 4 | 1,551 | 1,438 | 2,103 | 1,502 |
| 96 | 384 | 48 | 2,968 | 2,786 | 4,912 | 2,887 |
| 96 | 768 | 24 | 2,197 | 2,053 | 3,382 | 2,118 |
| 96 | 1,536 | 12 | 1,810 | 1,684 | 2,601 | 1,748 |

For 96-byte requests, raw Exec takes about 3,232 cycles in reverse and
4,366 in mixed order. On the Chip-only profile the mixed order takes
4,356 with raw Exec and 5,079, 3,560 and 2,788 with sized release as
the slot area increases. For the 48 full pools on a single memory type
the release order explains much of the difference. Reverse order hits
the cache 145 times. The last pool allocated is already cached, and
each of the other 47 needs only one list probe before its remaining
three hits. The mixed permutation changes pools at every step and misses
on its first release too. These hit counts follow from the sequence,
without instrumenting the timed code.

## Setup and reuse

With just one 32-byte object, a new pool costs more as the number of
free links to initialize grows. The warm case takes a previously empty
pool of the right class and returns it to the reserve. Formatting is a
separate measurement already included in the cold case.

| Slot area | Exec bytes per pool | Set up 32-byte slots | One cold pair | One warm pair |
| ---: | ---: | ---: | ---: | ---: |
| 384 | 400 | 749 | 6,818 | 2,461 |
| 768 | 784 | 1,229 | 7,408 | 2,459 |
| 1,536 | 1,552 | 2,195 | 8,825 | 2,459 |

The next table fills one new pool completely and releases every object
in reverse. Values use inline C and sized release. Each row compares
against the same number of individual raw Exec requests. Classes above
96 bytes are experimental alternatives for the final class.

| Slot area | Slot bytes | Slots | Standard cold / Exec | Chip only cold / Exec |
| ---: | ---: | ---: | ---: | ---: |
| 384 | 64 | 6 | 2,376 / 2,749 | 2,432 / 2,727 |
| 384 | 96 | 4 | 2,855 / 2,823 | 2,905 / 2,739 |
| 768 | 128 | 6 | 2,394 / 2,878 | 2,432 / 2,740 |
| 768 | 192 | 4 | 2,884 / 2,907 | 2,906 / 2,760 |
| 1,536 | 256 | 6 | 2,469 / 2,990 | 2,525 / 2,915 |
| 1,536 | 384 | 4 | 2,995 / 3,131 | 3,048 / 2,815 |

For all tested exact divisors giving at least six slots, the cold full
batch beats raw Exec on both machines. Four slots are marginal and five
do not divide any of the areas. Reusing a pool changes that result.
Four 96-byte objects in the smallest warm pool take 1,841 cycles each
on the standard A500. With known pointers the same pool takes 2,738
cold and 1,727 warm. A slot width alone gives no universal crossover.

## C and assembly

Standard A500, twelve 32-byte objects, 384 bytes of slots. All builds
use the same class table, prime the cache on sized allocation and use
the same slow C paths for full and empty transitions.

| Build | Cold pair | Warm pair |
| --- | ---: | ---: |
| Separate C helpers | 2,291 | 1,928 |
| Inline C for the common cases and cache hit | 1,899 | 1,530 |
| Replace just the inline slot operations with 68000 assembly | 1,934 | 1,568 |
| Inline C with only Forbid in assembly | 1,801 | 1,451 |

The [two assembly experiments](fast.h) are independent. Inlining the
small C operations saves about 21% on the warm batch. Handwritten slot
instructions lose about 2.5% against that C. Using the NDK
`exec/ables.i` FORBID sequence saves about 5% against inline C.
That variant always calls Exec for Permit and checks the nesting count
after each class. Keep this option at the platform boundary and retest
with the real calling convention before adopting it.

## Memory cost

The [string model](../design.md#evidence-and-trade-offs) starts each of
118 inputs with empty pools and retains all its lines, including blanks.
These sums across files use 16 bytes per pool and assume eight bytes per
direct sized block. The comparison uses the current individual memlib
allocations. Neither the sum nor the number of strings predicts runtime
peak use or individual release counts with shared empty strings.

| Slot area | Cutoff | Exec allocations | Total bytes | Change from current memlib |
| ---: | ---: | ---: | ---: | ---: |
| 384 | 64 | 8,419 | 1,314,904 | −1.02% |
| 384 | 96 | 3,674 | 1,387,072 | +4.41% |
| 384 | 128 | 3,599 | 1,392,136 | +4.79% |
| 384 | 192 | 3,563 | 1,397,280 | +5.18% |
| 768 | 96 | 2,278 | 1,547,136 | +16.46% |
| 1,536 | 96 | 1,631 | 1,979,920 | +49.03% |

Moving the cutoff from 64 to 96 saves 4,745 Exec allocations. Extending
it to 128 saves only another 75. At 96 the three area sizes have 407
direct allocations each. A 16-byte direct header would change the
three deltas to +4.65%, +16.70% and +49.28%. Separately, a full reserve
of one Chip and two Fast pools would hold 1,200, 2,352 or 4,656 bytes.

## Reproduction

Use the [original experiment setup](README.md#reproduction) and fresh
directories. The size model also needs the extracted CD.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench
runner="$PWD/build/amiga/host/tools/amiga_run/amiga_run"
cmake -DSWEEP=ON -DOUT=/tmp/area-host -P "$study/run.cmake"
cmake -DSWEEP=ON -DOUT=/tmp/area-amiga -DRUNNER="$runner" -P "$study/run.cmake"
cmake -DSWEEP=ON -DOWNER=ON -DOUT=/tmp/area-owner -DRUNNER="$runner" -P "$study/run.cmake"
cmake -DSWEEP=ON -P "$study/../sizing.cmake"
```

[All samples](sweep.tsv) give median cycles per object and three net
CIA tick counts per build. Multiply net ticks by ten and divide by
iterations and objects. For `format` the unit is one pool. The first
four result columns correspond to FAST 0 through 3 in the order of the
C and assembly table. The fifth uses FAST 1 with OWNER. In each build
`exec` and `mixed-exec` use the same raw Exec baseline code.
`cold` and `mixed-pool` include return of all storage to Exec.
`warm` uses one spare. The same timing and emulator limitations as
in the original experiment apply. The A500 binaries check slot addresses,
payloads, full and empty transitions and cache invalidation for each
tested size on synthetic pools of both memory types. Host ASan and UBSan
runs of the shared C core passed 1,041,292, 1,123,798 and 1,126,926
slot operations respectively, with leak detection disabled as before.
