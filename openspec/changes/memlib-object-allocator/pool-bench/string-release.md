# String release experiment

This study compared an address index with an offset stored only when
padding allowed it. The [subsequent experiment](variant-a.md)
reserved one byte for every sized request. The measurements below
retain the earlier class assignments and conditional lookup paths.

## What Exec searches

Classic Exec maintains memory regions and a list of free extents in
each. A free extent starts with a MemChunk. AllocMem leaves no per-task
list of live objects. FreeMem takes the exact address and request size.
That is enough to return the range to the region's free list. See the
[ROM Kernel Reference Manual, chapter 20](https://www.theflatnet.de/pub/cbm/amiga/AmigaDevDocs/lib_20.html)
and the [Exec structure descriptions](https://wiki.amigaos.net/wiki/Obsolete_Exec_Memory_Allocation).
For pooled strings, memlib must also update the individual pool's
occupancy and links, and may have to retire that pool. It needs to
recover outstanding storage at program exit even after an abort.

A separate untimed run counted Exec's MemChunk nodes across all
MemHeaders with interrupts disabled. The sum of mc_Bytes matched
mh_Free for each region. After 672 individual requests for 81 bytes,
each machine had 59,136 fewer free bytes, exactly 672 times 88.

| Machine | Before | All live | Half released in reverse | Half forward | Half mixed | All released |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Standard A500, two regions | 16 | 14 | 14 | 17 | 324 | 16 |
| Chip only, one region | 14 | 12 | 12 | 15 | 324 | 14 |

Adjacent ranges can merge. Scattered holes may leave long free lists.
These counts are snapshots from separate boots. They do not measure
the number of probes in a particular FreeMem call.

## Locate a pool without changing the caller

The candidate uses one byte only where **both** possible allocations
already have room. Let `n` be the original byte count including client
metadata. For a string this is capacity plus nine. Check for the shared
empty object before touching any padding.

- For `1 <= n <= 96`, `n != 12` and `(n & 7) != 0`, reserve byte
  `object[n]` inside memlib, immediately beyond the caller's bytes.
  Every slot except the 12-byte class has a stride divisible by eight.
  The exception cannot be an exact fit because 12 is excluded.
  A direct header divisible by eight and a total rounded up to eight
  guarantee a spare byte for the same sizes on the direct path.
- For a pool, store `(object - pool_base) / 4` at that byte. With a
  16-byte pool header, 384 bytes of slots and a minimum stride of 12,
  the values range from 4 to 97. Use the original allocation size on
  release, even if the string has since become shorter. Subtract four
  times the byte from the object address and call ReleaseSlot.
- For a small direct allocation of an eligible size, write zero even
  without CLEAR. Zero selects the tracked direct path. This includes
  unsupported flags and a direct allocation after pool failure.
  Clearing or copying an object must respect the original byte count.
- For 12 bytes and multiples of eight, use the existing class cache
  and lookup on a miss. Requests above 96 go directly to the tracked
  individual blocks. The normal legacy block header remains sufficient.

For a 72-character capacity the allocation needs 81 bytes. The third
96-byte slot starts at pool offset 208. The byte at object offset 81
holds 52. It follows the last possible terminator at offset 80.
With capacity 87 the request fills the slot and there is no such byte.

The [CD inputs](../sizing-files.txt) give 15,679 nonempty lines of
1 through 87 bytes. Of those, 13,806 (88.1%) qualify. The count assumes
capacity equals line length. Shared empty strings, retained capacities
and the actual order of release affect the result in programs.

## A500 results

Cycles per **release only** on the standard A500. The first three rows
replay the lengths of 672 nonempty, poolable lines of
`BUM9B/BUM9DOCS/DOCS_OTHERLIBS/NEILSREQTOOLSLIB.DOC` in file order.
The other rows use equal requests. The index column uses 128 pointers.

| Requests | Release order | Raw Exec | Class cache | Address index | Offset byte |
| --- | --- | ---: | ---: | ---: | ---: |
| 672 line lengths | Reverse | 1,149 | 1,160 | 1,220 | 1,078 |
| 672 line lengths | Forward | 1,430 | 1,699 | 1,491 | 1,097 |
| 672 line lengths | Mixed | 5,136 | 3,533 | 2,453 | 1,329 |
| 192 × 81 bytes | Mixed | 2,420 | 3,162 | 1,774 | 1,199 |
| 192 × 96 bytes | Mixed | 2,444 | 3,158 | 1,777 | 3,203 |

The extra work on allocation matters. The next table includes **both
allocation and release** per object on the same machine.

| Requests | Release order | Raw Exec | Class cache | Address index | Offset byte |
| --- | --- | ---: | ---: | ---: | ---: |
| 672 line lengths | Reverse | 2,718 | 2,580 | 2,656 | 2,586 |
| 672 line lengths | Forward | 2,999 | 3,120 | 2,927 | 2,605 |
| 672 line lengths | Mixed | 6,704 | 4,955 | 3,889 | 2,837 |
| 670 other line lengths | Mixed | 6,435 | 3,398 | 2,897 | 2,432 |
| 192 × 81 bytes | Mixed | 4,287 | 4,731 | 3,358 | 2,861 |
| 192 × 96 bytes | Mixed | 4,342 | 4,722 | 3,368 | 4,829 |
| 12 × 27 bytes, warm | Reverse | 2,673 | 1,384 | 1,401 | 1,445 |
| 32 × 12 bytes, warm | Reverse | 2,557 | 1,298 | 1,288 | 1,403 |

The 670-request case uses
`EXTRAS/LIBSDEV/USERLIBDOCS/ELMORELIBS.DOC`. The two inputs have
the largest qualifying line counts in the corpus. They stress large
classes. They do not establish how often a game releases hundreds of
strings. For sequentially filled arrays, walking backwards when safe
can help even with just the class cache. Replacing elements in arbitrary
order can remove that advantage.

## Method and limitations

A temporary variant of the [A500 experiment](README.md#reproduction)
used GCC 16.2-rc29 at `-Os`, the 16-byte header, 384-byte slot area,
inline C helpers and Exec Forbid and Permit. [Measurements](string-release.tsv)
include net CIA ticks from three boots per machine. Each batch allocated
all objects before freeing them, with a matching empty loop subtracted
separately for each phase. Divide the net ticks by repetitions and object
count and multiply by ten for cycles per object. Take the median across
boots for each phase and separately for the sum. Earlier measurements
timed whole batches with the object loops inside the timed function.
Only compare columns within the same experiment.

The release sequence is descending, ascending or `(73 * i) % count`
starting at zero. Each order visits every object once. Before release
the harness wrote and checked the first and last requested byte outside
the timed interval. Warm batches use a same-class spare. Other batches
start empty and include returning all backing storage to Exec. The
harness checks that no pool remains active after the batch. The raw
calls use MEMF_PUBLIC and the same original sizes in the same order.

The table uses `exec` from the plain build, the plain pool, page128 and
skip. The data also include the alternatives below.

- `plain` primes the class cache before taking a slot. `moved` does
  this after taking the slot, using the saved base.
- `page64` and `page128` record an attached pool at
  `(base >> 8) & (entries - 1)`. On a class cache miss check the page
  of `object - 16` and its two predecessors against the recorded
  ranges. Fall back to the class search on collisions. Invalidate the
  entry on detachment if it still refers to this pool. These tables
  cost 256 or 512 bytes plus 184 bytes of extra text in the harness.
- `tail` primes the class cache and writes an offset when possible.
  `skip` only primes the cache for unmarked objects. It adds 68 bytes
  of text in the harness. `large` marks only eligible sizes above 64.
  `table` encodes eligibility in bit 7 of a 96-entry class table.
  The harness for the old size sweep already had a 96-entry table.
  A production comparison must account for the difference from a
  compact 24-entry class table.

A separate host check with ASan and UBSan exercised sizes 1 through 96,
both memory types, every slot and direct storage with 8- and 16-byte
headers. All 4,224 pooled cases and 384 simulated direct cases preserved
the payload and guard bytes. The A500 timing runs exclude direct
fallback, legacy list handling, string copies, ABI stubs and competing
tasks. Any implementation must verify the direct marker, CLEAR, shared
empty string bypass and capacity changes on target. An incorrect size
or a write beyond the caller's allocation could corrupt routing. This
optimization depends on the strict internal sized interface.
