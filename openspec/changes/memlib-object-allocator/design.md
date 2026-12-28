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

### 1. Share storage while keeping ownership with callers

Use `AllocObject(bytes, flags)` and `FreeObject(address, bytes)` inside
memlib and expose them as internal entries for sized clients. Pass the
original positive size including any client header on both calls. For
example, a string passes its header address and capacity plus nine bytes
regardless of its current length.

```text
localloc / globalloc --> eight-byte block header   --+
                                                      +--> AllocObject
caller-owned objects ---------------------------------+
```

For a legacy block include the eight bytes for its link and size in the
request. Record the total size and link the block only after success.
Return the address past the header. On explicit free, unlink the block
and pass its base and stored size to the allocator. Ignore the caller's
length as before. On procedure exit, save the next link before releasing
each block in one pass. Keep the list header buckets separate. An object
allocated directly by a sized client belongs to no procedure list.

Keep the old tokens, membase offsets, registers and condition codes.
A program using the CD's memlib needs no new entry.

### 2. Use 384 bytes of slots in every small-object pool

Round each eligible request up to the smallest class that fits. Requests
of 1 through 12 bytes share one class. The eight-byte legacy header
already puts every positive legacy payload above eight bytes. Strings
need at least nine bytes and builder views need twelve. Create pools on
demand. A live pool serves one class at a time.

| Slot bytes | Slots per pool | Largest string capacity in bytes |
| ---: | ---: | ---: |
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

#### Alignment

Guarantee longword alignment (four bytes) for caller-owned objects and
legacy payloads, including direct allocations. A 68000 can read a long
at any even address, but `dhandlerlib` converts a segment address to a
BPTR by shifting it right two bits and `fileiolib` passes a FileInfoBlock
to Examine. Both need addresses divisible by four.

Use the longword alignment guaranteed by Exec's AllocMem. Make the pool
header a multiple of eight bytes so that the first slot also retains any
eight-byte alignment of the base. Every stride in the table except 12
preserves that stronger alignment. The eight-byte legacy block header
preserves the slot's alignment as well. Keep direct block metadata a
multiple of four bytes. No per-allocation alignment adjustment is needed.

Keep all 32 slots in the 12-byte class. With an eight-byte aligned base,
alternate slots start four bytes past an eight-byte boundary. A legacy
block in this class carries at most four bytes of payload.

Check size arithmetic before adding any overhead. The 96-byte cutoff
applies before allocator overhead, so a legacy payload of 88 bytes fits
with its eight-byte header and 89 bytes goes directly to Exec.

### 3. Select storage by flags and availability

Pool requests for ANY, CHIP or FAST with optional PUBLIC and CLEAR.
For requests above 96 bytes or any other flag combination, including
both CHIP and FAST together, call Exec individually with the entire
original flag word unchanged. In particular, `banklib` passes the
program's `memtype` through `globalloc`. Track these direct blocks for
explicit release and teardown, including small ones.

| Requested type, with or without PUBLIC | Flags for a new pool | Eligible existing memory, in order |
| --- | --- | --- |
| ANY | MEMF_PUBLIC | FAST, then CHIP |
| CHIP | MEMF_PUBLIC plus MEMF_CHIP | CHIP |
| FAST | MEMF_PUBLIC plus MEMF_FAST | FAST |

For each new pool call `TypeOfMem` once and retain the actual attributes
in its header. A pool requested without a type restriction can then serve
an explicit request for its actual type. Every pool is public, so PUBLIC
needs no separate class. Handle CLEAR on every slot assignment by zeroing
the requested bytes before returning the object. This also clears stale
free links and data left by previous occupants.

Consider both available slots in the selected class and compatible empty
reserves. Prefer Fast RAM when both types can satisfy the request. Use
existing Chip RAM before asking Exec for another pool, even when Exec
has Fast RAM available. Never relax an explicit type restriction.

### 4. Link free slots and search only one class

Each class tracks all its pools, the pools with free space and the last
successful lookup. Each pool tracks occupancy and links its free slots
through the first long of each unused slot. Take the first free slot from
a compatible pool. Remove it from the available list when it fills.

On release, try the cached pool first, then search the class by address
range. A full pool must still be findable. A small request with special
flags can have an individual block of the same size. If no pool contains
the address, look it up among tracked direct blocks. For sizes above 96
bytes go straight to the direct blocks. This keeps flags out of the free
interface. For a pooled object, return the slot to its pool
and restore a formerly full pool to the available list. No slot needs a
permanent owner pointer or offset word. This trades a search per cache
miss for lower overhead on the smallest objects. A bitmap would also
require finding a free bit and converting between addresses and indices.

When a pool empties, remove it from its class and invalidate cached
references before releasing or reusing it. Use the actual memory type
recorded at creation, even for an unrestricted request. Return every
empty Chip RAM pool to Exec immediately to conserve scarce Chip RAM.
On a Chip-only machine the reserve therefore stays empty. Free slots
in partly occupied Chip RAM pools remain available as usual.

Keep up to two empty Fast RAM pools in one reserve shared by all classes.
Return further empty pools to Exec immediately. Rebuild the slot links
for the new class when reusing a reserved pool.

### 5. Separate allocation failure from Blitz error handling

On exhaustion or size overflow return NULL from the shared allocator.
Leave live objects and lists intact and publish no incomplete allocation.
A sized client decides how to handle failure. Existing `localloc` and
`globalloc` callers can immediately write through the returned pointer,
so the wrappers must take memlib's existing `err1` path on failure even
with runtime checks disabled. An optional token check would miss direct
membase calls as well.

Preserve the legacy cleanup before raising "Out of Memory!" and the
empty global list header retained by #1071 for a continuing `SetErr`
handler. Release list blocks through the shared allocator. Keep the
distinction between a caught error and final teardown when a pool also
contains objects owned independently of the abandoned lists.

### 6. Release backing allocations as units

Track every pool, including spares, and every individual Exec block.
Both memlib finalization and the free-all path must release each backing
allocation once, including after errors or debugger exits. At final teardown,
discard list references before releasing their backing storage in bulk. Avoid
freeing the same blocks again through the list traversal. Preserve cleanup of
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

These estimates cover strings only. Recheck the header size with the
attribute field and measure mixed legacy and sized workloads separately.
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
  transitions at 96 and 97 bytes. Measure repeated allocation and release
  of the last live slot on a Chip-only A500 and on a system with Fast RAM.
- **Compatibility and cleanup.** Check the old entries with KEEPS tests,
  mismatched legacy lengths and existing third-party callers. Exercise
  exhaustion, nested calls, `SetErr`, program end and repeated teardown.

## Migration Plan

Introduce and measure the internal entries independently of compiler
changes. Measure the linked size and A500 costs of the legacy wrappers
before migrating string clients.
Compare library and program results with the previous build and name
intended differences. Keeping the old entries allows reverting a client
and its matching free path together.
