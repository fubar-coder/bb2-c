# Design

## Context

The port's memlib owns a program's global and procedure-local allocation
lists. Each block has a link and a size. An explicit free walks the list
and uses the stored size even if the caller supplied a different one.
`freelast` already releases a whole local list in one pass. Its header buckets
serve a different lifetime from the objects below.

The first clients in `string-memory-management` can supply the size at
release. A string knows its capacity and a builder view has a fixed size.

## Goals / Non-Goals

Reduce calls to Exec and fragmentation from repeated small allocations on
the A500. Allow unrelated objects to reuse the same storage at different
times. Preserve addresses until explicit release.

Keep the existing memlib interface for existing programs and libraries.
Procedure scope, string layout, arena growth and the ownership of a
pointer's target belong to the caller. There is no garbage collection,
reference counting or compaction of live objects.

## Decisions

### 1. Add a sized interface in memlib

Use a separate internal pair of entries, described here as
`AllocObject(bytes)` and `FreeObject(address, bytes)`. The size is the
original positive request including any client header. The allocator
selects the same class on both calls. Freeing a string, for example,
passes the address of its header and capacity plus nine bytes, independent
of its current length.

Keep the old tokens, membase offsets, registers and condition codes.
Changing the meaning of the length passed to `locfree` or `globfree`
would break callers. Keep the two allocation families paired throughout
an object's lifetime. A program using the CD's memlib needs no new entry.

### 2. Use 384 bytes of slots in every small-object pool

Round a request up to the smallest enabled class that fits. Create pools
on demand. A live pool serves one class at a time.

| Slot bytes | Slots per pool | Largest string capacity in bytes |
| ---: | ---: | ---: |
| 8 (candidate) | 48 | No string fits |
| 12 | 32 | 3 |
| 16 | 24 | 7 |
| 24 | 16 | 15 |
| 32 | 12 | 23 |
| 48 | 8 | 39 |
| 64 | 6 | 55 |
| 96 | 4 | 87 |

All rows divide 384 exactly. Four 92-byte slots left 16 bytes unused.
The same storage holds four 96-byte slots. The pool header is additional.
The model below assumes 16 bytes for it, giving a 400-byte allocation.

From 97 bytes on, allocate one block directly from Exec and track it
for explicit free and teardown. Check size arithmetic before adding any
overhead. This avoids reserving a whole pool for an occasional large
buffer such as a file requester's path.

### 3. Link free slots and search only one class

Each class tracks all its pools, the pools with free space and the last
successful lookup. Each pool tracks occupancy and links its free slots
through the first long of each unused slot. Take the first free slot from
an available pool. Remove the pool from the available list when it fills.

On release, try the cached pool first, then search the class by address
range. A full pool must still be findable. Return the slot to its pool
and restore a formerly full pool to the available list. No slot needs a
permanent owner pointer or offset word. This trades a search per cache
miss for lower overhead on the smallest objects. A bitmap would also
require finding a free bit and converting between addresses and indices.

When a pool empties, remove it from its class and invalidate cached
references before reuse. Keep a bounded reserve shared across classes.
Rebuild the slot links for the new class when reusing an empty pool.
Return excess empty pools to Exec. Neither alignment to a pool boundary
nor a separate spare for every class is needed.

### 4. Release backing allocations as units

Track every pool, including spares, and every individual large block.
Both memlib finalization and the free-all path must release each backing
allocation once, including after errors or debugger exits. Avoid walking
every object's class list at shutdown. Preserve the existing cleanup of
procedure lists and their buckets. Allocation failure must leave the
allocator in a state that the error and teardown paths can traverse.

## Evidence and trade-offs

A sizing model used the CD's `EXAMPLES/AMIGAMODE/TEXTVIEW.BB2` and 118
distinct LF-terminated CD text files (`.TXT` and `.DOC`, excluding CR and
NUL). For each file start with empty pools and retain one object per
line, excluding LF, including blank lines. The 25,986 requests include
nine bytes each for string metadata and termination. Count one Exec
allocation per pool or direct block. Round backing allocations to eight
bytes, allowing 16 header bytes per pool and eight per direct block.
The baseline allocates every string separately with eight memlib bytes.

| Largest class | Pool payload for that class | Exec allocations | Total bytes vs baseline |
| --- | ---: | ---: | ---: |
| 8 slots of 92 bytes | 736 | 2,898 | +2.83% |
| 4 slots of 92 bytes | 384 | 3,689 | +4.39% |
| 4 slots of 96 bytes | 384 | 3,674 | +4.41% |

The other classes use 384 bytes in all three cases. Uniform pools allow
reuse between classes. The model measures neither this reuse nor cycles
or actual fragmentation. The four-slot class can produce longer searches.

## Risks / Trade-offs

- **Slow frees in a large class.** Measure sequential, reverse, mixed
  and repeated same-pool releases, including cache misses. Compare
  individual frees with the current list walk and scope exit with
  `freelast` separately.
- **Memory held by sparse pools.** Measure peak and retained bytes,
  Exec traffic and the largest free block under changing workloads.
  Exercise full, partly full, empty and reclassified pools, including
  transitions at 96 and 97 bytes.
- **Compatibility and cleanup.** Check the old entries with KEEPS tests,
  mismatched legacy lengths and existing third-party callers. Exercise
  exhaustion, nested calls, `SetErr`, program end and repeated teardown.

## Migration Plan

Introduce and measure the internal entries independently of compiler
changes. Check the linked size and A500 costs before switching clients.
Compare library and program results with the previous build and name
intended differences. Keeping the old entries allows reverting a client
and its matching free path together.

## Open Questions

- **Eight-byte class.** Compare 48 eight-byte slots with routing requests
  of 1 to 8 bytes to the 12-byte class (32 slots). A separate class helps
  dense workloads, while sharing can save a pool for sparse ones. Neither
  strings nor 12-byte views use the smaller class. Omitting it leaves the
  model above unchanged. Measure actual small clients before choosing.
- **Spare count.** Measure the trade-off between retained bytes and
  repeated calls to Exec when the working set crosses a pool boundary.
