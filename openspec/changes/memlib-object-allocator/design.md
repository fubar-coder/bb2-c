# Design

## Context

The port's memlib owns a program's global and procedure-local allocation
lists. Each block has a link and a size. An explicit free walks the list
and uses the stored size even if the caller supplied a different one.
`freelast` already releases a whole local list in one pass. Its header buckets
serve a different lifetime from the objects below.

Implement [#1466](https://github.com/fubar-coder/bb2-c/issues/1466)
first. Its `SetErr` implementation selects a live handler and restores
the execution context, including the string work area. This change
preserves that recovery contract when the backing storage changes.
Handler syntax, nesting and rethrow policy belong to #1466.

The clients in `string-memory-management` can supply the size at
release. A string knows its capacity and a builder view has a fixed size.

## Goals / Non-Goals

Reduce Exec memory allocations and fragmentation from small requests on
the A500. Allow unrelated objects to reuse the same storage at different
times. Preserve addresses until explicit release.

Keep the existing memlib interface for existing programs and libraries.
Procedure scope, string layout, arena growth and the ownership of a
pointer's target belong to the caller. There is no garbage collection,
reference counting or compaction of live objects.

## Decisions

### 1. Share storage while keeping ownership with callers

Expose `AllocObject(bytes, flags)` and `FreeObject(address, bytes)` as
internal memlib entries for sized clients. Pass the original positive
size including any client header on both calls. For example, a string
passes its header address and capacity plus nine bytes regardless of its
current length.

Let `s` be the size before adding any marker or direct sized header.
It is the original count for `AllocObject` and the exact length stored
in the block header for `localloc` and `globalloc`. Both paths test
`s < 96` before adding or accessing a marker.

| Entry | Pool candidate including marker | Direct Exec before rounding |
| --- | --- | --- |
| Legacy, 0 to 87 payload bytes | `8 + payload + 1` | `8 + payload + 1` |
| Legacy, 88 or more | Ineligible | `8 + payload` |
| Sized, 1 to 95 bytes | `n + 1` | `16 + n + 1` |
| Sized, 96 or more | Ineligible | `16 + n` |

Both families use the same marker encoding relative to the slot start.
The legacy slot starts with its eight-byte header. Objects from
`AllocObject` belong to no procedure list and start at the slot base
when pooled. The extra byte belongs to memlib.

#### Sized entries in membase

Append two four-byte `bra.w` entries to the jump table returned by
memlib's init. `strings2lib`, `maxlenlib` and compilerlib's direct
assignments already receive membase in a6. Use the unadjusted table
base for both entries, including for global variables. The legacy
eight-byte adjustment selects only the old global pair. Keep offsets
0, 4, 8 and 12 and the token table unchanged. Offsets 16 and 20 belong to
`release` and `setlive` of the SetErr recovery
([seterr-scope](../archive/2026-12-31-seterr-scope/design.md#d6-memory)), so the new entries
follow at 24 and 28.

| Offset | Entry | Inputs | Result | Registers that may change |
| ---: | --- | --- | --- | --- |
| 24 | `AllocObject` | d0 = bytes, d1 = Exec flags | d0 = address or NULL, flags as for `tst.l d0` | d0, d1 |
| 28 | `FreeObject` | a1 = object base, d0 = original bytes | No result, condition codes unspecified | d0, a1 |

Preserve all other registers, including a6. Keep the pool address out
of both calls. The new entries require the matching port memlib.
Reject a zero byte count in `AllocObject` before selecting a class or
calling Exec. Return NULL with Z set and leave all lists unchanged.

#### Sized objects below the cutoff

Let `p` be the byte address returned by `AllocObject(n, flags)`.
The caller owns exactly `p[0]` through `p[n-1]`. For `1 <= n < 96`
reserve and write `p[n]` even when flags or a failed pool request
force individual allocation. For `n >= 96` a marked slot cannot fit.
Go straight to the direct list on release without reading `p[n]`.
The caller neither adds a byte to the size nor supplies a pool address.

| Storage | Byte at `p[n]` | Action on `FreeObject(p, n)` |
| --- | --- | --- |
| Pool | `(p - pool_base) / 4` | Subtract four times the unsigned byte from `p` and call `ReleaseSlot(pool_base, p)` |
| Individual Exec block, `n < 96` | 0 | Unlink the tracked direct block and use its recorded Exec base and count |
| Individual Exec block, `n >= 96` | Absent | Unlink the same way using the size test alone |

Use byte distances and unsigned arithmetic. The first slot starts at
offset 16. The last possible start is `16 + 384 - 12 = 388`. Every
start is divisible by four, so the encoded offsets range from 4 to 97.
Assert that the layout keeps zero distinct and the maximum within a byte.
Never derive the pool by masking the object address. Exec need not align
the allocation to a 400-byte boundary.

For example, a string of capacity 20 requests 29 bytes. The allocator
selects a 32-byte slot for 30 bytes and writes `p[29]`. The terminator
can occupy `p[28]`. Capacity 86 gives a 95-byte request with the marker
at offset 95. Capacity 87 gives a 96-byte request and a direct block of
112 bytes with no marker. Shortening either string leaves its capacity
and release path unchanged.
When the [string change](../string-memory-management/design.md) adds
the shared empty string, check its header address in `FreeObject`
before reading the marker and in the common `locfree`/`globfree`
helper before a list lookup. This static object has neither a marker
nor a list entry. Zero capacity alone does not identify it.

#### Legacy block header

Keep the two longwords written by [memlib](../../../libs/acidlibs/memlib.c).
For a request of `n` bytes let `h` be the byte address of the block
header and `p = h + 8` the returned address. Check the addition of eight
for overflow. Store the exact length `L = n + 8` even when Exec rounds up.

| Offset from h | Contents |
| ---: | --- |
| 0 | Plain `next` block address or NULL |
| 4 | Exact length `L`, excluding any marker and padding |
| 8 | The caller's `n` bytes |
| `L`, only if `L < 96` | Unsigned byte `(h - pool_base) / 4` for a slot, zero for direct Exec |

This preserves the longword at `p - 4` and its low word at `p - 2` on
the 68000. [staticslib](../../../libs/acidlibs/staticslib.c) publishes
the payload address of a plain NEWTYPE variable.
[rilinkedlistlib](../../../libs/userlibs/rwe/rilinkedlistlib.c) subtracts
eight from that word in `getvarsize` and `GetListItem`. A rounded count
would include padding in a copy. No extra variable prefix is needed.

For `n <= 87` reserve `L + 1` bytes before selecting storage. Always
write the marker at `h[L]` (equivalently `p[n]`), including for unusual
flags and fallback after a failed pool request. The first possible
marker value for a pooled block is 4 and the last is 97. A 22-byte
event occupies a 32-byte slot with eight header bytes, 22 caller bytes,
one marker and one spare byte.

At `n = 88` a marked slot would need 97 bytes. All requests from there
on go directly to Exec. Allocate only `L` bytes before rounding and
never read or write a marker, even when rounding leaves spare space.
An 88-byte payload fills its entire 96-byte allocation.

Preserve zero-byte requests through `localloc`, `globalloc` and
`banklib`'s `AllocMem`. They store 8 and use a 12-byte slot or 16 Exec
bytes. The byte at the distinct returned address is the private marker.
No payload byte is writable.

Publish only initialized blocks. With a legacy frame, `locfree` and
`globfree` verify membership before reading the length or marker.
Preserve the existing wrong-list error and ignore the supplied length,
including zero. Save `next` before each release in `freelast`.
Both release paths and cleanup
use the same decision on the stored length.

| Stored length | Marker | Action |
| --- | --- | --- |
| `L < 96` | `d = h[L]` nonzero | `ReleaseSlot(h - 4 * d, h)` |
| `L < 96` | Zero | `FreeMem(h, round8(L + 1))` |
| `L >= 96` | Absent | `FreeMem(h, round8(L))` |

The legacy list tracks its direct blocks. They have no second header
or entry in the sized clients' direct list.

Keep the old tokens, membase offsets, registers and condition codes.
Keep the list header buckets separate. Clients using only the legacy
entries can still use the CD's memlib.

#### Global block lists

Keep the first list header in the first bucket as the stable global
frame. Give this frame one table of 64 initially empty, singly linked
lists per program. The table owns every global legacy block exactly
once. There is no additional chain through the frame's old first-block
field. `globalloc` and `globfree` use the table directly. At top level
`localloc` and `locfree` use the same table, so either pair can release
the other's global blocks. Each procedure frame retains just its own
single list. A free in that frame never falls back to another owner.

Use the unsigned 32-bit block **header address** for insertion and
lookup, including zero-length allocations and direct legacy blocks.
For a release, derive it from the supplied payload address using integer
arithmetic before reading any memory at the candidate address.

```c
uint32_t h = payload_address - 8u;
unsigned index = ((h >> 5) ^ (h >> 11)) & 63u;
```

Prepend the initialized block to that head. Search only its chain,
comparing full header addresses. Collisions have no effect on ownership.
A miss takes the existing wrong-list error path after restoring task
exclusion. The index says nothing about the owning pool. Only after a
match may the release path read the length and any marker. Neither the table nor
the search cursor is part of a block header.

### 2. Use 384 bytes of slots in every small-object pool

Choose the smallest class that fits the request with its allocator
metadata. Create pools on demand. A live pool serves one class at a
time. Strings request `capacity + 9` and occupy at least
`capacity + 10` bytes. A 12-byte builder view needs 13 bytes and
therefore shares a 16-byte class pool with up to 23 other views.

| Slot bytes | Slots per pool | Maximum AllocObject request | Maximum string capacity | Maximum legacy payload |
| ---: | ---: | ---: | ---: | ---: |
| 12 | 32 | 11 | 2 | 3 |
| 16 | 24 | 15 | 6 | 7 |
| 24 | 16 | 23 | 14 | 15 |
| 32 | 12 | 31 | 22 | 23 |
| 48 | 8 | 47 | 38 | 39 |
| 64 | 6 | 63 | 54 | 55 |
| 96 | 4 | 95 | 86 | 87 |

All rows divide 384 exactly. Four 92-byte slots left 16 bytes unused.
The same storage holds four 96-byte slots. Use a 16-byte pool header,
giving a 400-byte Exec allocation. This decision covers the pool itself.
The legacy block header remains eight bytes. Direct sized objects have
their own tracking layout.

Keep the two list links, first free slot pointer, occupancy, class and
actual memory type in the pool header. The [C measurements](pool-bench/README.md)
favor this layout over storing part of the header in a free slot and
tagging both links while full. The 16-byte layout also keeps the same
fields valid across the transition to a full pool.

Keep the 384-byte slot area and 96-byte cutoff. In the
[size comparison before the trailing byte](pool-bench/sweep.md#memory-cost), doubling the
area raised the string model's extra memory from 4.41% to 16.46%.
Raising the cutoff to 128 bytes at the original area saved just 75
more Exec allocations across 25,986 requests.

#### Alignment

Guarantee longword alignment (four bytes) for caller-owned objects and
legacy payloads, including direct allocations. A 68000 can read a long
at any even address, but `dhandlerlib` converts a segment address to a
BPTR by shifting it right two bits and `fileiolib` passes a FileInfoBlock
to Examine. Both need addresses divisible by four.

Use the longword alignment guaranteed by Exec's AllocMem. The 16-byte
pool header preserves any eight-byte alignment of the base for the first
slot. Every stride in the table except 12
preserves that stronger alignment. The eight-byte legacy block header
preserves the slot's alignment as well. Make the metadata preceding a
direct allocation a multiple of eight bytes to preserve Exec's base
alignment. Rounding the byte count alone cannot align the payload.

Keep all 32 slots in the 12-byte class. With an eight-byte aligned base,
alternate slots start four bytes past an eight-byte boundary. A legacy
block in this class carries at most three bytes of payload.

Apply the 96-byte cutoff before any Exec rounding. Use `n + 1` for
sized requests below 96. A legacy request fits a pool only when the header,
payload and marker fit together. A 95-byte object and an 87-byte
legacy payload can share the same pool.

### 3. Select storage by flags and availability

Pool eligible requests for ANY, CHIP or FAST with optional PUBLIC and CLEAR.
For sized requests above 95 bytes, legacy payloads above 87 bytes
or any other flag combination, including
both CHIP and FAST together, call Exec individually with the entire
original flag word unchanged. In particular, `banklib` passes the
program's `memtype` through `globalloc`.

If no compatible space exists and Exec refuses the new pool, try the
individual path exactly once. A small object can still fit when the
pool cannot. Restore the original flags, including CLEAR and the
caller's PUBLIC setting, and compute the size from the original request.
Use the normal direct tracking for the caller's allocation family.
Overflow fails immediately. A failed individual allocation ends the
attempt without a retry.

For an individual allocation, include its metadata exactly once.
The total is `L + 1` for a legacy block with `L < 96`, otherwise `L`.
For sized objects it is `16 + n + 1` below 96 and `16 + n` from
96 on. Set every present direct marker to zero. A direct 24-byte
sized request takes 48 Exec bytes and a 96-byte request takes 112.
Check every addition for unsigned
32-bit overflow. Once the total fits, reject totals above `$FFFFFFF8` before
computing `(total + 7) & ~7UL`. Use the result for both `AllocMem` and
`FreeMem`. The padding never increases a client's logical capacity.

For example, a legacy payload of 89 bytes takes 97 bytes with its header.
Exec receives 104 bytes and the header holds 97. A 13-byte legacy
payload with `MEMF_REVERSE` stores 21 in the header and zero at offset
21, taking 24 Exec bytes. With ordinary flags and available pool memory
the same payload uses a 24-byte slot and has a nonzero marker at offset 21.

| Requested type, with or without PUBLIC | Flags for a new pool | Eligible existing memory, in order |
| --- | --- | --- |
| ANY | MEMF_PUBLIC | FAST, then CHIP |
| CHIP | MEMF_PUBLIC plus MEMF_CHIP | CHIP |
| FAST | MEMF_PUBLIC plus MEMF_FAST | FAST |

For each new pool call `TypeOfMem` once and retain the actual attributes
in its header. A pool requested without a type restriction can then serve
an explicit request for its actual type. Every pool is public, so PUBLIC
needs no separate class. Consume the free link before writing any part
of a reused slot. For CLEAR, zero exactly the caller's bytes. Write
the marker for every sized object below 96 bytes and every legacy payload below 88
bytes before publishing the allocation. For sized requests below four
bytes the marker can overlap the former free link.

Consider both available slots in the selected class and compatible empty
reserves. Prefer Fast RAM when both types can satisfy the request. Use
existing Chip RAM before asking Exec for another pool, even when Exec
has Fast RAM available. Never relax an explicit type restriction.

### 4. Return slots directly to their owning pools

For each class and actual memory type keep separate doubly linked lists
of available and full pools. Each active pool belongs to exactly one.
Take the first free slot from the head of the selected available list.
The first long of each unused slot links to the next free slot. Move a
pool to the full list when it fills. On the first release from a full
pool, move it to the head of the available list. A release from a pool
that still has both free and occupied slots leaves its position unchanged.
These moves and removal of a known empty pool need no predecessor scan.

Use the lists for allocation, state transitions and teardown. No pool
address cache, address index or pool search is needed. The empty pool
reserve retains actual storage and is independent of address lookup.

Both release paths use the private helper `ReleaseSlot(pool, slot)`.
`FreeObject` uses the caller's original size and the object address.
Legacy releases use the stored length and the block header address.
Only sizes below 96 have a marker to decode. Read it before linking the slot back into
the free list. The free link overwrites the first longword. Under task
protection the helper updates occupancy and links, moving or detaching
the supplied pool in constant time. It has no token or membase entry.
Direct blocks bypass it. For sized objects a count of at least 96 or a
zero marker selects the sized direct list. A legacy block always stays
on its owner's list until removed.

Use a 16-byte header for each direct `AllocObject` block. In the
[measured layout](pool-bench/routing.h) the four longwords hold the
next address, the rounded Exec byte count, the previous address and
padding for alignment. Insert at the head. On release subtract 16
bytes from the object address and unlink the known header under task
exclusion. Update the head or the previous link and repair the next
node's back link. Call `FreeMem` with the header address and stored
count after restoring task scheduling. No predecessor search is needed.
This list excludes pooled slots and all legacy blocks.

With [192 direct requests of 96 bytes](pool-bench/variant-a.md#where-the-result-changes),
the back link reduces cycles per allocation and release in allocation
order from 8,424 to 4,530. Reverse order rises from 4,133 to 4,639.
The extra eight bytes per direct object bound the time spent unlinking
under task exclusion regardless of release order.

When a pool empties, remove it from its class before releasing or
reusing it. Use the actual memory type recorded at creation, even
for an unrestricted request. During ordinary releases, across all
classes keep the first empty Chip RAM pool and up to two empty Fast RAM
pools. Apply the Chip RAM limit even when Fast RAM is installed. Return
excess pools of each type to Exec immediately. Partly occupied pools
do not count against either limit.

The Chip RAM spare avoids allocating, classifying and freeing a pool on
every call when a procedure holds the only object of its class. Reuse
the free links for the same class and rebuild them on a class change.
Apply the normal memory preference to spares as well as active pools.

#### Optimized C implementation

Implement [variant 4 of the direct allocation study](pool-bench/procedures/direct.md#changes-measured-separately)
(`DIRECT=4` in the benchmark). Use the standard membase register
adapters and keep the allocation and release logic in C.

- Share the small allocation path between the two families. Send
  sized requests of 96 bytes or more straight to the individual
  allocator before pool selection. Use the same individual allocator
  for small sized requests that fall back to Exec.
- Inline the small Exec wrappers, rounding and marker handling. On
  explicit release, inline the choice between returning a slot and
  freeing a direct block where the caller knows whether it already
  holds task exclusion.
- In `freelast`, inline the slot return in the loop over the detached
  private list. Save the next link first. Keep each shared slot return
  protected and return direct blocks straight to Exec.

Keep compact C variant 6 (`DIRECT=6`) in reserve for the
[linked size limit](#acceptance-limits). It changes only the last
step. Keep the length and marker decision inline in `freelast` and
call the same slot return routine as explicit release. Both variants
retain the same checks, register contracts, tracking and task protection.
The variant numbers refer to benchmark builds only.

#### Share the C pool core with host tests

Use `static inline` C helpers to take a slot when space remains,
return a slot to a partly occupied pool and encode or decode the offset.
Keep transitions to or from full or empty in shared C functions.
Check the generated 68000 code and linked size.
The [inline C measurements](pool-bench/sweep.md#c-and-assembly)
beat the tested handwritten slot operations. Keep task exclusion,
Exec calls and register preservation at the Amiga boundary. Use the
normal Forbid and Permit calls. The separate Forbid experiment remains
a measurement only.

Exercise the same C helpers and list operations with caller-supplied
storage on the host. The host adapter must preserve the target's
four-byte references and field offsets. Check real addresses, Exec
behavior and the register contract on the Amiga.

### 5. Protect shared state across tasks

The [recording handler](../../../libs/acidlibs/brexxlib.c) continues to
call `globalloc(22)` on the `input.device` task. Its wrapper passes
`MEMF_PUBLIC`. With the eight-byte legacy header a pooled event occupies
a 32-byte slot. Each event stays on its global chain until `globfree` or cleanup.

The handler can preempt the program between reading a free link
and updating it. Use short, balanced
`Forbid`/`Permit` sections for task exclusion. A higher-priority
task spinning on a lock could prevent the owner from running. This
contract covers task calls only. It does not enable interrupt callers.

[CreateThread](../../../libs/userlibs/rwe/rithreadlib.c) starts a DOS
process with its own register work area allocated by `globalloc`.
It shares the program's globals and memlib instance. A worker cannot
use `newmem`, `localloc`, `locfree` or `freelast`. This includes calls
the [compiler](../../../programs/blitz2/src/tokens2.c) generates for
procedures, even when the resulting list stays empty. Excluding task
switches during individual pushes and pops cannot keep two independent
call sequences correctly nested on a single stack. Per-task stacks
are outside this change.

- The program task alone owns the current local list, the stack links
  and bucket state. Callers must use the program task for local entries,
  frame changes, error unwinding and teardown. `newmem` needs no
  `Forbid`/`Permit` for frame or bucket changes. Keep the stable global
  frame and its [64 heads](#global-block-lists) independent of
  `firstdata`. Global calls never traverse or temporarily replace it.
  Link a direct legacy block into a private procedure list without
  task exclusion. At top level the same call inserts into a protected
  global chain.
- Protect selection and mutation together for free slots, occupancy, pool
  lists, reserves, the direct sized list, global chains and paused
  searches. At top level even local entries operate on the shared table.
  Claim a slot before clearing it. Initialize private data before
  publishing a block. Keep global list selection and insertion together.
- Leave shared state consistent before leaving a protected section.
  Call `AllocMem`, `TypeOfMem` and `FreeMem` outside it. Exec can wait
  while reclaiming memory, which can suspend task exclusion. Initialize
  new storage privately, then re-enter and use current list heads and
  links. Never carry a predecessor or selected free slot across an Exec call.
- Detach a retiring pool before handing storage back to Exec.
  In `freelast` detach the private frame without task exclusion.
  An empty local list requires no protected section. Save the next
  block before each release. Protect each shared slot return, including
  the first, and allow scheduling between releases. A direct legacy
  block on a detached frame can go straight to Exec.
- Balance every exit, including failure, before invoking a Blitz error
  handler. At normal program end the [compiler](../../../programs/blitz2/src/libcall.c)
  emits finalizers in ascending library order. `rithreadlib` (44)
  waits for workers and `brexxlib` (132) removes its input handler
  before memlib (65530) releases the global header and backing storage.
  Keep that order. memlib has no facility to stop these clients itself.

#### Resume global searches after 32 comparisons

Use the [cut64 algorithm](pool-bench/global/links.h). A search follows
the address of the link that points to the current candidate. This is
either a table entry or the preceding block's `next` field. Limit each
protected section to 32 candidate comparisons. A match on comparison
32 can be unlinked immediately. After 32 misses take the following
steps before testing another candidate.

1. Still under `Forbid`, register the address of the next link in a
   stack cursor. Link the cursor into the program's list of paused
   searches. Its three longwords are the link address, the next cursor
   and a pointer to the link that references this cursor.
2. Call `Permit` and then `Forbid`. Preserve the caller's nesting.
   An outer `Forbid` can prevent a switch. Never wait for another task.
3. Unregister the cursor in constant time and resume through its current
   link address with a fresh allowance of 32 comparisons. Do not retain
   a private copy of a predecessor across this scheduling point.

Every global unlink, including a top-level `locfree`, must repair all
affected cursors in the same protected section. For example, removing
B from A → B → C changes A's link to C. Redirect each cursor that
points at B's link to the address of A's link before reusing or freeing
B. When B was first, use the address of its table entry instead.
Neither misses nor successful returns may leave a registered cursor.
The protection limit counts block comparisons. Repair work depends on
the number of paused searches, so it imposes no fixed time guarantee.

On the 68000, 64 four-byte heads and one pointer to the first paused
cursor take 260 bytes per program. Each active global search needs
12 bytes of stack for its cursor. Keep task stacks alive through return.
Private procedure lists, pool lists and the direct sized list need none
of this search state.

### 6. Separate allocation failure from Blitz error handling

Keep all allocator checks and their error messages in normal library
code. Direct membase calls bypass optional token checks even in a
checked program. Check size and unsigned overflow, allocator and
frame state, allocation results and legacy membership with runtime
checking on or off. Return immediately from `FreeObject` on a NULL
pointer before reading any marker or header. Preserve the different
zero-byte allocation rules for sized and legacy callers.

On exhaustion or size overflow return NULL from the shared allocator.
Publish no incomplete allocation. A sized client decides how to handle
failure. Legacy callers may write through the result immediately. On
the program task, `localloc` and `globalloc` must raise "Out of Memory!"
even with checks disabled. A failed bucket allocation in `newmem` raises
the same error. Never publish a partial frame or lose the current one.

Use the [recovery path from #1466](https://github.com/fubar-coder/bb2-c/issues/1466).
Pass the target list explicitly. In particular, `globalloc` must never
hide the local chain by rebasing `firstdata`. Let the runtime choose
the unwind target. Before control reaches a handler, release the
abandoned local lists youngest first, using the same length and marker
rules as `freelast`. This also applies to ordinary trapped errors. No
allocation is needed to unwind. A failed push adds no list to pop.

Preserve the usable global header (#1071), all live global chains,
the surviving frames and independently owned sized objects. Allocations
made in those scopes after handler installation keep their lifetime.
An unwind does not undo assignments. On legacy exhaustion with an
active frame, return all empty pools, including earlier reserves and
pools emptied by the unwind. Keep pools containing surviving blocks.
For example, if a global, an abandoned local and a sized object share
one pool, only the local slot becomes free. Unhandled errors follow
the runtime reporting and termination path. Full teardown releases
all remaining storage.

Only the program task may unwind its frames. Successful global calls
from other tasks remain supported. Recovery from `globalloc` failure
on another task is outside this change, including the input handler
([#1462](https://github.com/fubar-coder/bb2-c/issues/1462)) and
`CreateThread` workers ([#1463](https://github.com/fubar-coder/bb2-c/issues/1463)).
A trap on a foreign task cannot dispatch to the program task's `SetErr`.
Keep `brexxlib` and `rithreadlib` unchanged.

A caught error leaves live global tape events and worker storage in
place. The normal finalizer order provides no protection during explicit
free-all (`$C006`). Callers must first stop other users of program storage.
In particular, the recording handler could still append through `lastrec`
after its storage was freed. See #1462 for active recording and playback.

### 7. Release backing allocations as units

For both finalization and free-all, walk each private list and all 64
global chains while their pools are still live. Walk each chain once
without looking up each member again. Save each `next` link, use the
[legacy length rules](#legacy-block-header) to free direct blocks with
their rounded counts and skip pooled slots. Drop the list
heads and their buckets. Keep the Exec size of each outstanding direct
allocation recoverable without a client call to `FreeObject` or access
to its contents. Release the sized clients' direct blocks and
all pools, including reserves, once each. Clear the tracking state so
another teardown is harmless. This order also applies after an error
or debugger exit.

Normal teardown and the last frame pop require all searches to have
returned. Never discard a live stack cursor while another task can
resume through it. Clear all heads and the paused-list pointer.

#### Popping the global frame

When `freelast` reaches the global frame, release all 64 chains in one
pass each. Return the slots individually because sized objects can
share those pools. Free every bucket and every empty pool, including
old reserves. With no sized objects left, the Exec balance must be
zero, as checked by [systest](../../../libs/tests/systest.c) before
it calls init again. Return Z clear for this pop and Z set for a
subsequent empty pop.

The allocator remains active without a legacy frame. Keep live sized
objects, their partially occupied pools and the direct sized list
usable. While the frame is absent, `locfree` and `globfree` return
without reading any header or marker. On the program task, `localloc`
and `globalloc` raise "Out of Memory!" without allocating, following a
missing list or disturbing sized storage. There is no frame to unwind.
A successful `newmem` or init restores an empty global frame. Failure
to create its first bucket leaves the frame absent and sized storage
intact. Never reset live tracking on reinitialization.

#### Inactive allocator

Only full teardown by `$C006` or finalization leaves the allocator
inactive. Distinguish this state from an active allocator without a
frame. Until the next successful init, `locfree`, `globfree` and
`FreeObject` return before accessing a list, a block header or
`p[n]`. `AllocObject` returns NULL with Z set. On the program task,
`newmem`, `localloc` and `globalloc` raise the existing "Out of Memory!"
runtime error without allocating, following a missing list or starting
another cleanup. Init must be able to create the first bucket internally
while public calls are disabled. Reinitialization never restores the
validity of addresses released by teardown.

## Evidence and trade-offs

The [combined A500 timings](pool-bench/procedures/revised.md) compare
the current port, the revised prototype and Exec. In compiled Blitz
programs on the standard machine, four local strings cost 24.2% fewer
cycles and the empty list in `scratch` costs 8.5% more. On Chip only,
`local16` takes 3,335 cycles against the 3,380 limit, with no further
Exec allocations, attribute queries or frees over 2,000 calls.
This earlier prototype occupies 3,792 linked bytes and serves as
variant 0 in the comparison below.

On the same 16,086 CD requests, the sized entries cost 8.4% more
cycles than raw Exec in reverse order, 3.2% more in allocation order
and 23.1% fewer in mixed order on the standard A500. The revised
global legacy pair costs 1.2% more than the port's global pair in
reverse order and saves 63.9% in allocation order and 53.9% in mixed
order. These figures include the library calls and exclude finalization.

The [direct allocation study](pool-bench/procedures/direct.md) measures
shorter paths with the same headers and protection for shared state.
For a single 96-byte allocation and release, C variant 4 saves 11.4%
locally, 5.9% globally and 5.7% through the sized entries compared
with the prototype above. It occupies 3,680 linked bytes, leaving
416 bytes for error recovery and forced cleanup. In the mixed
CD replay its global calls save 3.4% and its sized calls cost 0.6% more.
Sharing the slot return in `freelast` brings variant 6 down to 3,460
bytes. This saves another 220 bytes but increases the cost of four
local strings from 9,633.6 to 9,858.9 cycles on the standard A500.
Chip-only `local16` takes 3,321.0 cycles with variant 4 and 3,368.4
with variant 6, leaving about 59 and 12 cycles respectively under
the measured limit of 3,380.
The [checks experiment](pool-bench/procedures/direct.md#what-an-unchecked-build-can-omit)
also measures the cost of the entry guards. The controls that remove
checks or direct tracking do not meet the entry contracts.

The model uses the line storage pattern of the CD's
`EXAMPLES/AMIGAMODE/TEXTVIEW.BB2`. Of the 122 LF-terminated CD files
with extension `.TXT` or `.DOC` and no CR or NUL, 118 have distinct
contents. The [input list](sizing-files.txt) records one relative path
and SHA-256 digest per distinct input. For each file start with empty
pools and retain one object per line, excluding LF and including blank
lines. The 25,986 requests include nine bytes each for string metadata
and termination. Add one private byte only for requests smaller than
the largest slot. Requests at or above that width go directly to Exec
without a marker. Count one Exec
allocation per pool or direct block. Round backing allocations to eight
bytes, allowing 16 header bytes per pool and per direct sized block.
The baseline allocates every string separately with eight memlib bytes.

Run the [calculation](sizing.cmake) from the repository root with the
extracted CD available locally. Pass `-DCD=/path/to/ultimate-blitz-basic-2.1`
before `-P` to use another extraction. Override `POOL_HEADER` and
`DIRECT_HEADER` in bytes to compare layouts. Use `-DDIRECT_HEADER=16`
and `-DMARKER_BELOW_CUTOFF=ON` for the chosen layout. Replacing the
latter option with `-DEXTRA_BYTES=1` reproduces the earlier model with
a marker on every request. These parameters leave the baseline unchanged.
Add `-DSHARED_EMPTY=ON` to omit blank lines from every layout,
including the baseline.

```sh
cmake -DDIRECT_HEADER=16 -DMARKER_BELOW_CUTOFF=ON -P openspec/changes/memlib-object-allocator/sizing.cmake
```

| Largest class | Slot area for that class | Exec allocations | Total bytes | Change |
| --- | ---: | ---: | ---: | ---: |
| Individual baseline | — | 25,986 | 1,328,512 | — |
| 8 slots of 92 bytes | 736 | 2,896 | 1,372,408 | +3.30% |
| 4 slots of 92 bytes | 384 | 3,694 | 1,391,704 | +4.76% |
| 4 slots of 96 bytes | 384 | 3,682 | 1,391,512 | +4.74% |

The chosen layout needs 3,268 pools and 414 individual allocations.
It uses more bytes than the baseline in 93 of 118 files.
The extra eight bytes on those 414 direct blocks add 3,312 bytes
across the files compared with the single-link variant.
Omitting the marker on requests of 96 bytes or more saves 1,216 bytes
over the earlier model. For 152 of the 414 direct blocks that one byte
had increased the rounded count by eight. The other counts are unchanged.
To model the planned shared empty string, omit the 9,900 blank lines
before counting slots in each file. With the 16-byte direct header
the remaining 16,086 requests use 2,921 pools and 414 direct blocks,
or 1,252,712 bytes in total, excluding the shared object itself.
The corresponding individual baseline also omits blank lines and
takes 1,090,912 bytes, giving a 14.83% increase across the files.
All 118 files use more bytes with pooling under this policy. Compared
with today's 1,328,512 bytes including individual blank lines, sharing
saves 237,600 bytes and pooling adds back 161,800 bytes. Together they
save 75,800 bytes (5.71%) across the sample.

These estimates cover strings only. Measure mixed legacy and sized
workloads separately.
The other classes use 384 bytes in all three cases. Uniform pools allow
reuse between classes. The model measures neither this reuse nor cycles
or actual fragmentation.

The [C pool experiment](pool-bench/README.md) compares 8- and 16-byte
pool headers with raw Exec calls on two cycle-exact A500 configurations.
It also checks the free lists on the host. The timings cover a prototype
without the legacy wrappers. The memory comparison distinguishes raw
Exec rounding from the eight bytes added by the existing memlib.

The [pool size comparison](pool-bench/sweep.md) and
[string release experiment](pool-bench/string-release.md) measured
earlier prototypes. The latter used an offset only where padding
allowed it and still searched for other sizes.

The [Variant A measurements](pool-bench/variant-a.md) replay the
16,086 nonempty lines with a byte on every sized request. On the
standard A500, allocation and release together average 2,262 to
2,280 cycles per object across three release orders with a 16-byte
direct header. The previous class cache takes 2,418 to 3,100 and raw
Exec takes 2,711 to 3,854. The sum of live storage per file is 30.3%
above raw Exec and 56 bytes above the cache. After half the mixed releases
94.7% of the storage remains in use by the allocator. The separate
boundary cases show the cost of 12-byte views moving to 16-byte slots
and strings of capacity 87 moving to the direct list. The results
include both singly and doubly linked direct lists. These timings
predate the omission of markers on large direct objects.

The [fragmentation replay](pool-bench/fragment.md) separates free-list
length from the largest available block. Starting with a single free
extent, growing 48 numeric cells in BSPREAD's example sheet leaves 24
holes totalling 192 bytes with raw Exec. The pools leave no holes in
that run, but their backing storage leaves 1,544 fewer contiguous bytes
available. Compare shared empty strings separately from pooling when
checking the integrated allocator.

The [smaller pool experiment](pool-bench/geometry.md) uses the same
classes and trailing byte. Limiting each pool to eight slots saves
3.17% of the total live bytes in the document replay and costs 5.3%
more cycles in mixed order on the standard A500. Starting at four
slots and doubling saves 3.24% and costs 7.4% more cycles. A uniform
384-byte area also lets any spare serve a new class.

In the [class comparison](pool-bench/classes.md), four 80-byte slots
leave 64 bytes unused in a 384-byte area. Separating them from the
96-byte class costs 45 more pools in the document replay. Replacing
96 with 80 instead sends 3,836 additional objects to the direct list.
At this uniform pool size it saves 0.96% of the live bytes and raises
mixed allocation and release time by 34% on the standard A500.

A separate host check removed the prototype's search and eight cached
references, reducing its list and cache state from 152 to 120 bytes.
With ASan and UBSan, requests of 1 through 95 bytes round-tripped
the marker at every slot position for both memory types. All 4,096
slot cases and 1,020 simulated direct cases passed, including direct
headers of 8 and 16 bytes. This check covers the layout only.

The earlier procedure prototypes used a pool pointer or direct count in the
legacy header. The new legacy marker moves payloads of 4, 8, 16, 24,
40 and 56 bytes into the next class and sends 88 bytes directly to
Exec. In particular `local16` moves from 24 to 32 bytes per slot.
The revised prototype includes these shifts. Repeat the timings after
integration before judging the final budgets.

The [first procedure experiment](pool-bench/procedures/README.md) replaces
only memlib in a private copy of acidlibs. Both C prototypes pass the
standard procedure and recursion budgets. Only the version that
combines list removal with the first release and shortens reserve
handling meets the Chip-only single-block limit. A temporary string
expression with an empty local list costs about 630 extra cycles on
both machines. Keep that case distinct from local string assignments
when measuring the implementation.

The [follow-up](pool-bench/procedures/scope.md) gives the program task
exclusive ownership of its frames. The single local block now takes
3,139 cycles on the standard A500 and 3,147 on Chip only. The empty
list in `btemps.scratch` saves about 375 cycles over Short on the
standard machine, yet costs 3,306.5 cycles against the current port's
3,050.1 (+8.4%). The linked memlib including static state grows from
920 to 2,420 bytes (+1,500) before adding the sized interface and
error recovery. Every program linking memlib pays that cost. A separate
compiler probe removes that list when the only memlib dependency is
the global initialization of the string work area. Keep compiler
changes separate from the allocator and use the normal compiler
for allocator acceptance.

The SetErr recovery ([seterr-scope](../archive/2026-12-31-seterr-scope/design.md#d6-memory))
takes the current port from these 920 to **976** bytes: `release`, `setlive`,
the question before `err1` frees anything and an order of the header updates
that is safe in interrupts (#1474), less what `globalloc` and `globfree` save
by leaving `firstdata` alone. These entries move into the new
memlib as they are or in its own form, so 360 of the 416 bytes under the
4 KiB limit remain for forced cleanup and the rest of the recovery.

The [global list comparison](pool-bench/global/README.md) measured
5,000 oldest-first removals with 22-byte payloads. The single list
took 78.23 seconds, 64 heads alone took 1.65 seconds and 64 heads with
32-comparison sections took 2.44 seconds. Splitting the work also
limits comparisons when addresses collide. Peak observed section
times were 31.26, 0.63 and 0.44 ms respectively. The selected variant
adds 152 code bytes and 256 state bytes over one head in isolation.
Insertion rose from 369 to 571 cycles. Newest-first removal also cost
more. These measurements exclude allocation and slot return.

### Acceptance limits

- Limit the complete linked memlib to **4,096 bytes**. Sum text, data
  and BSS with `m68k-amigaos-size` on the linked library including the
  sized entries, all checks, error recovery and forced cleanup.
  Measure heap allocations separately. If the integrated variant 4
  exceeds the limit, try [compact variant 6](#optimized-c-implementation)
  and repeat the size and A500 measurements. Use it only if the
  complete build meets the same limits, including Chip-only `local16`.
- For [btemps.scratch](pool-bench/procedures/btemps.bas) allow at most
  **10%** above the pre-change port on the standard A500. Compare median
  cycles per call across three boots per build using the same regular
  compiler, profile and 2,000-iteration loop. Compare unrounded medians.
  The compiler probe cannot be used to meet this limit.
- On the standard A500, enforce [the perf budgets](../../../tests/perf/budgets.txt)
  on repeated runs. At review time the limits in cycles per call are
  7,343 for `bproc.pstr`, 7,419 for `bproc.fstr`, 10,058 for `bproc.pgrow`
  and 5,358 for `brec.rec20`. Apply tighter budgets if the file changes.
- Also run a Chip-only A500 with fast and slow RAM disabled. The standard
  profile includes slow RAM. At fixed procedure depth, warm up once,
  then repeat 2,000 calls with one 16-byte local payload released on
  return. Require zero further pool allocations, attribute queries or
  frees. Count these calls in a separate run so tracing does not affect
  timing. For cycles per call use the same machine and loop before and
  after the change. Use the plain perf margin on the pre-change baseline,
  `ceil(1.01 * max(run1, run2)) + 3`, as the limit for both new runs.
- Once all objects are released, empty pools may retain at most one
  pool in Chip RAM and two in Fast RAM, costing at most 400 and 800
  bytes respectively. Account for legacy buckets
  separately. After teardown require zero outstanding allocations.

## Risks / Trade-offs

- **Legacy bounds.** A one-to-three-byte payload fits a 12-byte slot.
  At every marked size the byte immediately after the payload now
  directs release. Audit callers that used incidental Exec padding.
  Exercise writes to the final legal byte and verify the marker,
  adjacent live header and payload stay intact.
- **Task latency.** Check at most 32 comparisons per protected global
  search section, including deliberate collisions. Measure the longest
  interval and cursor repair costs separately. Check that direct sized
  releases touch only the block, its neighbours and the list head. Keep memory
  calls, slot clearing and whole-list cleanup outside critical sections.
- **Incorrect size or overwritten marker.** Only the exact original
  size determines whether a marker exists and where it lies. Guard
  the end of unmarked objects against reads and writes, including
  cases with alignment padding. Test writes through the final client byte,
  shortened strings, CLEAR, mixed owners and reuse with different
  sizes. Check returned pool addresses across many full and partly
  occupied pools. Keep the legacy membership walk and the single pass
  in `freelast` separate from timed sized releases.
- **Memory held by sparse pools.** Measure peak and retained bytes,
  Exec traffic and the largest free block under changing workloads.
  Exercise full, partly full, empty and reclassified pools, including
  sized requests of 95, 96 and 97 bytes and legacy payloads of 87, 88 and 89.
  Measure repeated allocation and release
  of the last live slot on a Chip-only A500 and on a system with Fast RAM.
- **Compatibility and cleanup.** Check the old entries with KEEPS tests,
  mismatched legacy lengths and existing third-party callers. Exercise
  exhaustion, nested calls, `SetErr`, program end and repeated teardown.

### Regression checks for pooled legacy blocks

[Review 5](review-5.md) identified two ways an Exec measurement can
mislead a test. Returning a slot can leave a 400-byte pool in reserve.
Losing a slot can leave the Exec balance unchanged. An Exec guard
protects the end of the pool, hundreds of bytes away from some writes.

Before changing memlib, inventory tests that reach legacy payloads of
0 to 87 bytes, including indirect calls and mixed sizes. For each case
record the original assertion, the live blocks expected at the point
of observation, the effect of pooling and the replacement check. Flag
both changed results and checks that would silently miss the bug.
Include at least these cases.

| Case | What to check on the port |
| --- | --- |
| [newlocarr again](../../../libs/tests/systest_runtime.c) | Replacing a 64-byte array leaves one cleared array and releases the old allocation, even if it reuses the same address. |
| [freest](../../../libs/tests/systest_runtime.c) | The temporary string is gone immediately after release, even if its pool stays in reserve. |
| [CludgeSound](../../../libs/tests/rwe/risoundcludge.h) in `risoundlib` and `risoundlib2` | Replacing the 333-byte sample with the 64-byte sample releases the direct block and leaves just the new sample live. Include later replacements of pooled samples. |
| [RTEZGetString](../../../libs/tests/rwe/neilsreqtoolslib.c) (#458) | Both forms release the temporary buffer on success, empty input and cancellation. Check cancellation with a pool already available. |
| [Empty List](../../../tests/bug-orig/libs/arrayslib-newlist-overrun.test.bas) (#59) | Keep dimension −1. Check the boundary immediately after the 32-byte List header before memlib can reuse the storage. |

Observe releases before scope exit or teardown can hide leaks. A test
build can count live slots and trace releases for the owner under test.
Alternatively, warm up a controlled pool and repeat the operation
enough times that a leak would exhaust all available slots and reserves.
For example, a 40-byte request in #458 takes a 64-byte slot. Six slots
fit in one pool. With one empty compatible pool and no other capacity,
seven consecutive cancellations would force growth if each leaked one
slot. Check that the operation actually allocates its buffer and succeeds
in reaching the cancellation path. Keep instrumentation out of the
shipping library and the timing runs.

For #59 the eight-byte memlib header and 32-byte payload occupy the
first 40 bytes of a 48-byte slot. The original write corrupts bytes
40 through 47, including the marker. In a controlled fixture set a
guard in the seven spare bytes before `newlist` writes the List.
Verify the expected marker, guard and a live neighbour before release.
Keep the [CD guard observation](../../../tests/bug-orig/libs/arrayslib-newlist-overrun.test.toml)
for the original 40-byte allocation. For a size-independent bug an
additional direct case can use an Exec guard when the payload ends at
the Exec boundary. Account for rounding even on the direct path.

Keep Exec counters for backing allocations, reserves and final balance.
Preserve shared results where both builds test the same behaviour.
Where observations differ, keep the CD expectation and give the port
a separate check under the [expected-results rules](../../specs/testing/expected-results/spec.md#requirement-a-fixed-library-check-is-a-pair-of-cases).
Retain the `[orig]` and `[fixed #458]` distinction and the `fixed-orig = 59`
case. For each converted regression, temporarily disable just its fix in
an isolated test build. Require failure for the intended reason and a
pass with the fix restored. Record both observations.

## Migration Plan

Start from the tested #1466 implementation. Repeat the baseline with
that compiler and runtime so the cost of the allocator is measured
separately. Introduce and measure the sized entries first. Keep both
legacy header fields intact throughout.

This plan supersedes two assumptions in the [second](review-2-response.md)
and [third](review-3-response.md) review responses. Caught errors preserve
live global chains, and [the serial query](#stringworkremaining) follows
legacy pooling.

Enable the new legacy allocation and release formats together in one
commit. Prepare the 64 heads and cursor repair, then the global pop,
unwind and full teardown. Before any legacy allocation publishes a
marker, all paths must understand the stored length, including
`locfree`, `globfree`, `freelast` and error cleanup. The global pop
must already return every empty pool. Include the affected tests and
expected data in that same commit. Run `libs_emulator`,
`libs_emulator_originals` and the affected BASIC regressions at the switch.
Only then remove task exclusion from private frame operations.
Keep the full #548 comparison in `libs/tests/rwe/ribbmaplib.c`
independent of the size read.

Measure the linked size and A500 costs of the legacy wrappers before
migrating string clients. Compare library and program results with the
previous build and name intended differences. Revert each allocation
path with all its release paths.

### StringWorkRemaining

The fixed buffer still has its exact requested size plus eight at
`sbuf - 4`. Test both unchanged serial readers with pooled and direct
storage. The [string change](../string-memory-management/design.md#stringworkremaining)
owns [#1460](https://github.com/fubar-coder/bb2-c/issues/1460), including
the query, both readers and the RWE fixture. Only the string runtime
can describe a writable view once it can differ from the allocation.

## Site documentation during implementation

Write an illustrated page in the site's **How blitz2 works** chapter
once the layouts and lifetimes have been verified. Introduce a block,
slot, pool and list with a single worked example. Follow the same
addresses through allocation and release. Explain what the caller
knows, what memlib stores and which bytes the caller may write.
Present the membase entries as runtime internals. Identify the string
example as a planned client until the string change ships.

Use the [site tasks](tasks.md#6-explain-the-allocator-on-the-site)
as a checklist for the diagrams and check their labels against the
implemented layouts. Keep the reader-facing explanation independent
of these planning files and historical benchmark variants.
