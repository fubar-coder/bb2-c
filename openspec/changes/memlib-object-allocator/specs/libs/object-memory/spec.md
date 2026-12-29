# Spec Delta

## Purpose

Define how memlib shares storage between caller-owned objects and legacy
allocation lists while preserving lifetimes, memory attributes and error handling.

## ADDED Requirements

### Requirement: Shared storage with independent lifetimes
memlib SHALL serve caller-owned objects and the local and global allocation
entries through one allocator. A live object SHALL keep its address until
release or teardown. A caller-owned object SHALL be releasable by its base
address and original positive byte count, including any client header.
Pooled caller-owned objects SHALL occupy slots without a memlib block header.

#### Scenario: Procedure exit with three owners
- **WHEN** a procedure allocates a local block, a global block and a caller-owned object and then returns
- **THEN** only the local block is released by procedure exit
- **AND** the other two keep their addresses and contents and can be freed independently

#### Scenario: Clients share a size class
- **WHEN** a local allocation including its eight-byte block header and one-byte marker fits the only available slot in a compatible pool holding caller-owned objects of the same class
- **THEN** the local allocation uses that slot without another Exec allocation

### Requirement: Sized calls through membase
memlib SHALL expose AllocObject at membase offset 16 and FreeObject at
offset 20 without adding tokens. AllocObject SHALL take bytes in d0 and
flags in d1, return the address or NULL in d0 with condition codes as
for `tst.l d0`, and preserve all other registers except d1. FreeObject
SHALL take the base in a1 and original size in d0, preserve all other
registers and leave condition codes unspecified. Neither call SHALL
require a pool pointer.

#### Scenario: Allocate and release through the same base
- **WHEN** a caller uses the init result in a6 to allocate successfully through 16(a6) and release through 20(a6)
- **THEN** allocation returns a nonzero d0 with Z clear and preserves d2-d7 and a0-a6
- **AND** release preserves d1-d7, a0 and a2-a6

#### Scenario: Failed allocation through the table
- **WHEN** a request through 16(a6) fails
- **THEN** d0 is zero, Z is set and d2-d7 and a0-a6 retain their values

### Requirement: Allocator checks in both runtime modes
With runtime error checking enabled or disabled, memlib SHALL enforce
the same rules for request sizes, overflow, allocator and frame state,
allocation failures and legacy list membership. FreeObject SHALL ignore
a NULL pointer. These checks SHALL apply to direct membase calls
independently of any token checks. Required runtime errors and their
messages SHALL remain available in both modes.

#### Scenario: Direct calls with runtime checking disabled
- **WHEN** an unchecked program with a live allocator calls AllocObject through membase with zero and with `$FFFFFFFF`
- **THEN** both calls return NULL with Z set without allocating or modifying live objects

#### Scenario: NULL sized release
- **WHEN** an active allocator receives FreeObject(NULL, 24) or FreeObject(NULL, 96) through membase in either mode
- **THEN** it returns without reading a marker or header, changing any list, calling FreeMem or raising an error

### Requirement: Trailing byte for sized release
For 1 through 95 bytes AllocObject(n, flags) SHALL reserve a private
unsigned byte at `p[n]` after the n caller bytes. It SHALL store
`(p - pool_base) / 4` for a slot and zero for a direct allocation in
that range. For n of 96 or more it SHALL allocate directly without
reserving or writing a marker.

#### Scenario: Release by the original size
- **WHEN** a 29-byte object occupies a 32-byte slot and the caller writes all 29 bytes
- **THEN** the byte at offset 29 still identifies the pool
- **AND** FreeObject with 29 returns the slot to that pool without consulting the unused bytes at offsets 30 and 31

#### Scenario: First and last slots
- **WHEN** 32 objects of 11 bytes fill one pool
- **THEN** the slots at offsets 16 and 388 contain markers 4 and 97 respectively at object offset 11
- **AND** freeing either object returns that slot to the same pool without affecting its neighbors

### Requirement: Release without pool lookup
For a live sized object, FreeObject(p, n) SHALL test the original count
first. At 96 bytes or more it SHALL unlink the direct block without
reading `p[n]`. Below 96 it SHALL read `d = p[n]`. For nonzero d it SHALL
return the slot to the pool at byte address `p - 4 * d`. Zero SHALL select
the tracked direct block. memlib SHALL neither search pools by address
nor maintain a pool address cache.

#### Scenario: Equal requests with different backing storage
- **WHEN** one 24-byte object occupies a slot and another is allocated directly without MEMF_CLEAR
- **THEN** the byte at offset 24 is nonzero for the pooled object and zero for the direct object
- **AND** either release order sends only the direct block to individual allocation tracking

#### Scenario: String capacity determines the release
- **WHEN** string buffers with capacities 86 and 87 are allocated with 95 and 96 bytes respectively, then shortened without resizing
- **THEN** FreeObject on each buffer header with the original count reads a marker only for the 95-byte request
- **AND** the 96-byte request occupies 112 Exec bytes including its direct header and neither allocation nor release accesses the byte at offset 96 from the returned address

### Requirement: Concurrent task calls
Concurrent global and sized calls SHALL keep shared state and the global
lists consistent across Exec calls. Live allocations SHALL never overlap.
Calls SHALL restore task exclusion nesting on success and failure,
including before entering an error handler. Legacy exhaustion outside
the program task and cleanup during recording or playback remain outside
this change ([#1462](https://github.com/fubar-coder/bb2-c/issues/1462),
[#1463](https://github.com/fubar-coder/bb2-c/issues/1463)).

#### Scenario: Recording during a procedure
- **WHEN** the program uses localloc for a 22-byte payload and the input task uses globalloc for a 22-byte recording event, both from the same pool of 32-byte slots
- **THEN** the live blocks have distinct addresses and retain their contents
- **AND** procedure exit releases only local blocks and the event remains reachable on its global chain for globfree

#### Scenario: Task switch during pool growth
- **WHEN** another task changes the pool and global lists while Exec is servicing a request for a new pool
- **THEN** both tasks' successful allocations remain reachable and no retired pool is reused through a stale reference

### Requirement: Program-owned local list stack
Only the program task SHALL use local entries, manage frames and buckets
or unwind scopes. Global calls SHALL use a stable frame independent of
the current local frame. Without Forbid or Permit, memlib SHALL push
and detach private frames and link direct blocks into them. It SHALL
protect global chains even for top-level local calls and protect every
shared slot return. CreateThread workers have no local list stack of their own.

#### Scenario: An empty local list
- **WHEN** the program pushes and pops an empty procedure list in an existing bucket
- **THEN** neither operation calls Forbid or Permit and the caller's nesting is unchanged

#### Scenario: Direct local allocation inside and outside a procedure
- **WHEN** the program uses localloc for a 96-byte payload in a private procedure frame and again at top level
- **THEN** memlib links the first block without task exclusion and protects insertion of the second into the global table

#### Scenario: Shared pool during private scope exit
- **WHEN** a second task allocates a global block between successive local slot releases in freelast
- **THEN** only the returning procedure's blocks are released and each live block remains reachable from its own list
- **AND** the global caller never reads or replaces the program's local stack pointer

#### Scenario: Worker using global storage
- **WHEN** a CreateThread worker makes a successful global allocation while a procedure has a local frame
- **THEN** the worker uses the global table and leaves the procedure's frame intact
- **AND** the worker cannot rely on local entries, including implicit newmem and freelast calls in compiled procedures

### Requirement: Global legacy block membership
memlib SHALL track global legacy blocks in 64 singly linked chains per
program. Both insertion and lookup SHALL select only the head at
`((h >> 5) ^ (h >> 11)) & 63` for unsigned 32-bit block header address h.
Top-level local calls SHALL use this same table. Each procedure frame
SHALL keep a single independent list.

#### Scenario: Both entry pairs at top level
- **WHEN** a program uses localloc for a pooled block and globalloc for a direct legacy block outside any procedure
- **THEN** globfree can release the first block and locfree can release the second
- **AND** both releases select the chain using the payload address minus eight regardless of the supplied length

#### Scenario: Colliding addresses
- **WHEN** a procedure calls globfree with the address of a private block that hashes to an occupied global chain
- **THEN** the search compares full addresses in that chain alone and reports the existing wrong-list error
- **AND** it never reads the unverified header or releases a block from either scope

### Requirement: Bounded global search sections
A global membership search SHALL compare at most 32 candidate addresses
per protected section. After 32 misses it SHALL register its position
under task exclusion, call Permit then Forbid, unregister and resume
through the current saved link. Every exit SHALL leave the caller's
nesting unchanged and remove the search's cursor.

#### Scenario: Match at the section boundary
- **WHEN** the requested block is the 32nd member of its chain
- **THEN** the first section can unlink it without a pause
- **AND** a search for the 33rd member must pass a scheduling point before comparing it

#### Scenario: Long unsuccessful search
- **WHEN** a chain of 65 blocks contains no match
- **THEN** the search compares 32, 32 and 1 candidates in successive sections
- **AND** no cursor remains registered when the error is raised

### Requirement: Safe resumption of global searches
memlib SHALL use a 12-byte stack cursor per paused search on the 68000.
Before a removed block can be reused or freed, its unlink operation
SHALL redirect every cursor referring to that block's next field to the
link that now holds its successor. The 64 heads and paused-list pointer
SHALL occupy 260 shared bytes per program.

#### Scenario: Predecessor removed during a pause
- **WHEN** two searches pause on the same link and another task removes its owner and immediately reuses the storage
- **THEN** both searches resume through the repaired link without accessing retired storage
- **AND** each surviving target remains reachable and can be unlinked exactly once

### Requirement: Pool storage
Each pool SHALL have one 16-byte header followed by 384 bytes of slots.
The header SHALL retain the pool links, free slot pointer, occupancy,
size class and memory type while the pool is active. The last slot
SHALL remain available to clients without any further allocation.

#### Scenario: Fill and reopen a 32-byte class pool
- **WHEN** twelve 31-byte objects fill a new pool and the caller releases one and allocates another of the same size
- **THEN** a single 400-byte Exec allocation supplies all thirteen requests
- **AND** the eleven continuously live objects retain their addresses and contents

### Requirement: Alignment of returned addresses
memlib SHALL return addresses divisible by four for caller-owned objects
and local and global payloads, whether pooled or allocated directly.
When the pool base is divisible by eight and the slot size is a multiple
of eight, all returned addresses in that pool SHALL be divisible by eight.
Individual allocations SHALL preserve any eight-byte alignment of the
address returned by Exec.

#### Scenario: Full 12-byte class
- **WHEN** 32 simultaneous 11-byte sized requests fill a fresh pool
- **THEN** all 32 addresses are divisible by four and the requests fit in one pool

#### Scenario: Small adjacent legacy blocks
- **WHEN** a caller writes the full requested one to three bytes of a local payload in a 12-byte slot and releases it
- **THEN** the marker survives those writes and an adjacent global block retains its header, payload and marker

#### Scenario: Legacy payloads after pool reuse
- **WHEN** an empty Fast RAM pool with an eight-byte aligned base is reused for 32-byte slots holding local and global blocks with 16-byte payloads
- **THEN** each payload address after its block header is divisible by eight

#### Scenario: Direct allocations
- **WHEN** Exec supplies eight-byte aligned storage for a 97-byte object and an 89-byte legacy payload
- **THEN** both returned addresses are divisible by eight

### Requirement: Legacy entry contracts
memlib SHALL preserve existing tokens, membase offsets, register and condition
code contracts, list membership and procedure header bucket lifetimes.
While a legacy frame exists, legacy release SHALL check membership in the
selected list before reading the block header or marker and ignore the caller's length.

#### Scenario: Mismatched length
- **WHEN** a caller frees a local or global block with a length that would select another size class
- **THEN** memlib releases the original block from the correct list and leaves other blocks intact

#### Scenario: Existing callers
- **WHEN** the memlib register tests and calls through membase run
- **THEN** the KEEPS checks pass and a successful allocation returns its address in d0 with Z clear

### Requirement: Zero-byte requests
localloc and globalloc SHALL accept a zero-byte request and return a
releasable address on success. The caller owns no writable payload bytes.
AllocObject SHALL return NULL with Z set for a zero-byte request without
allocating storage or raising a Blitz error.

#### Scenario: Zero-byte legacy requests
- **WHEN** localloc(0) and banklib AllocMem(0, memtype) succeed in a procedure
- **THEN** they return distinct nonzero addresses with Z clear
- **AND** the stored length is 8 and the returned address points to memlib's marker in a 12-byte slot or a 16-byte direct allocation
- **AND** the local and global entries release their respective blocks exactly once

#### Scenario: Zero-byte sized request
- **WHEN** a caller requests zero bytes through the sized entry
- **THEN** d0 is zero, Z is set and all pools, lists and Exec allocation counts remain unchanged

### Requirement: Legacy block ownership
Each legacy block SHALL retain the existing eight-byte header at h.
The first longword SHALL be an untagged next pointer or NULL. The
second SHALL hold the exact payload byte count plus eight, excluding
any marker and rounding. The payload SHALL start at h + 8. Only the
legacy list SHALL track a direct legacy allocation.

#### Scenario: NEWTYPE size remains exact
- **WHEN** staticslib allocates global and local NEWTYPE variables of 8 and 90 bytes through memlib
- **THEN** the longword at payload minus four and the word at payload minus two both read 16 for an 8-byte variable and both read 98 for a 90-byte variable
- **AND** rilinkedlistlib reports sizes 8 and 90, copies the exact contents and respects the smaller size in GetListItem

#### Scenario: Bounded serial input with a prefix
- **WHEN** the existing ReadSerialString or SerialReadString appends to a fixed work area allocated by globalloc, with more input than fits
- **THEN** the length at `sbuf - 4` gives the requested size plus eight for pooled, fallback and direct buffers
- **AND** the reader reserves the last byte for the terminator and leaves excess input pending without using the marker or padding

### Requirement: Legacy release by stored length
For stored length L below 96 memlib SHALL reserve one byte at `h[L]`.
It SHALL store `(h - pool_base) / 4` for a pooled slot or zero for a
direct allocation, including fallback. At L of 96 or more it SHALL
use direct Exec storage without reserving or accessing a marker.
Individual release, scope exit and cleanup SHALL use L to identify
direct blocks and recover the same rounded counts used to allocate them.

#### Scenario: Same payload with different allocation flags
- **WHEN** a global list contains a pooled 13-byte payload and a 13-byte payload allocated with MEMF_REVERSE
- **THEN** both headers record 21 and the markers at offset 21 from each header are nonzero and zero respectively
- **AND** only the individual block uses a 24-byte Exec allocation
- **AND** freeing either with length zero releases the correct storage and leaves the other block usable

#### Scenario: Mixed local list
- **WHEN** procedure exit releases a list of interleaved pooled and direct blocks
- **THEN** one pass returns each pooled slot at h to the pool at `h - 4 * h[L]` without a search and frees each direct block at its header address with the reconstructed count
- **AND** live objects of other owners in those pools retain their contents

### Requirement: Regression coverage for pooled legacy blocks
Regression tests for pooled legacy callers SHALL detect a missing release
or a write past the payload even if the Exec balance and the guard at
the end of the pool stay unchanged. Tests SHALL distinguish a live block
from a retained empty pool and preserve the original library observations.

#### Scenario: Replace an array without another Exec allocation
- **WHEN** newlocarr replaces a 64-byte array in an existing pool
- **THEN** the check verifies the old allocation was released and one cleared replacement remains even if both use the same address

#### Scenario: Release a string into a retained pool
- **WHEN** freest returns the last occupied slot in a pool and memlib retains that pool
- **THEN** the check verifies the string is gone immediately even though Exec still accounts for 400 bytes

#### Scenario: Replace a direct sample with a pooled sample
- **WHEN** CludgeSound in either sound library replaces a 333-byte sample with a pooled 64-byte sample
- **THEN** the check verifies the direct block was released and only the new sample remains live regardless of whether a pool had to be allocated

#### Scenario: Cancellation with spare slots
- **WHEN** either form of RTEZGetString cancels with a 40-byte buffer in an existing pool
- **THEN** the port check detects a leaked slot even when the pool has room for further calls
- **AND** the original library case still observes the leak from #458

#### Scenario: Write past an empty List inside a slot
- **WHEN** an empty List from dimension -1 occupies a 48-byte slot with its 32-byte payload starting at offset 8
- **THEN** the port check verifies the marker at offset 40, the seven bytes that follow it and a live neighbour before release
- **AND** the check detects the eight-byte overrun from #59 even when the Exec guard stays intact

### Requirement: Pool eligibility and direct allocations
Let s be the positive sized request or the legacy payload plus eight.
For s below 96 and ANY, CHIP or FAST memory with optional PUBLIC and
CLEAR, memlib SHALL first try the smallest class fitting s + 1 bytes
among 12, 16, 24, 32, 48, 64 and 96. For s of 96 or more or unsupported
flags it SHALL call Exec directly with the entire original flag word unchanged.

#### Scenario: Small requests share the smallest class
- **WHEN** a fresh allocator receives 32 simultaneous sized MEMF_PUBLIC requests cycling through 1, 8, 9 and 11 bytes
- **THEN** all requests share one pool of 32 twelve-byte slots

#### Scenario: An exact class width needs space for the marker
- **WHEN** 24 simultaneous 12-byte sized requests arrive at a fresh allocator with MEMF_PUBLIC
- **THEN** one pool supplies 24 slots of 16 bytes each with the marker at offset 12

#### Scenario: Size boundary
- **WHEN** AllocObject receives requests of 95 and 96 bytes with MEMF_CHIP and MEMF_CLEAR
- **THEN** the first uses a 96-byte CHIP slot and the second uses an individual Exec block with exactly those two flags
- **AND** all requested bytes are clear, the first marker is nonzero and the second object has no marker

#### Scenario: Small block with an additional Exec option
- **WHEN** a 24-byte request specifies MEMF_REVERSE and MEMF_CLEAR
- **THEN** Exec receives exactly those flags even if a pool has space
- **AND** sized release frees the individual block without requiring the caller to repeat the flags

### Requirement: Individual allocation after pool exhaustion
If compatible space is unavailable and Exec refuses the new pool, memlib
SHALL attempt one individual allocation for the original request with
its original flags. It SHALL use the normal direct size, tracking and
release rules for that caller. Size overflow SHALL fail without retry.

#### Scenario: Only the individual object fits
- **WHEN** Exec refuses a CHIP pool but can supply a 24-byte object plus its trailing byte and direct header for a MEMF_CHIP and MEMF_CLEAR request
- **THEN** Exec receives exactly those flags on the individual attempt and the caller receives 24 cleared bytes
- **AND** FreeObject with the original 24 bytes releases the direct allocation even if a pool of that class now exists

#### Scenario: Small legacy allocation under memory pressure
- **WHEN** Exec refuses a pool for a 13-byte global MEMF_ANY payload but accepts the individual request
- **THEN** the selected global chain holds a block with length 21 and marker zero, Exec supplies 24 bytes and no Blitz error is raised
- **AND** globfree with length zero frees the block at its header address with that count

### Requirement: Direct sized allocation list
memlib SHALL track direct AllocObject blocks in a doubly linked list.
Each block SHALL have one 16-byte header with forward and backward
links, the rounded Exec byte count and padding. FreeObject SHALL
unlink a known direct block in constant time without a predecessor
search. Legacy blocks SHALL remain on their own allocation lists.

#### Scenario: Remove a middle block
- **WHEN** three direct 96-byte sized objects are live and the middle one is released
- **THEN** its neighbours link to each other in both directions and the middle block is returned to Exec with its original address and 112-byte count
- **AND** releasing either remaining object first leaves the other reachable until its release or teardown

#### Scenario: Direct fallback joins the same list
- **WHEN** a 24-byte sized request falls back to Exec after the pool request fails
- **THEN** the block occupies 48 Exec bytes and its object base is 16 bytes past the Exec address
- **AND** its zero marker selects the same constant-time removal as the size test for an unmarked direct object

### Requirement: Direct allocation size
For direct allocation memlib SHALL count the legacy length or the sized
request plus its 16-byte direct header. It SHALL add one byte only for
legacy payloads below 88 or sized requests below 96. It SHALL round
the total up to a multiple of eight and use that count for AllocMem
and FreeMem, rejecting unsigned overflow. Padding SHALL leave the
caller size and stored legacy length unchanged.

#### Scenario: Legacy cutoff and direct rounding
- **WHEN** a legacy caller requests payloads of 3, 4, 87, 88 and 89 bytes with MEMF_PUBLIC and available pool memory
- **THEN** the first three use 12-byte, 16-byte and 96-byte slots with markers at header offsets 11, 12 and 95 respectively
- **AND** the last two store lengths 96 and 97, use matching Exec counts of 96 and 104 respectively and never access a marker

#### Scenario: Both sides of the cutoff need the same Exec count
- **WHEN** 87-byte and 88-byte legacy payloads are both allocated directly
- **THEN** each uses 96 Exec bytes, with a zero marker at offset 95 only in the first block
- **AND** writing the last payload byte of the second block cannot change the release path

#### Scenario: Size overflow
- **WHEN** adding a header would wrap the byte count or the total before rounding exceeds `$FFFFFFF8`
- **THEN** allocation fails without passing a truncated size to Exec

### Requirement: Public pools with known memory attributes
Every new pool SHALL request MEMF_PUBLIC and the requested CHIP or FAST
restriction, if any. memlib SHALL determine the pool's actual attributes
once with TypeOfMem and honor them throughout reuse, including after a
size class change.

#### Scenario: Unrestricted allocation on a Chip-only machine
- **WHEN** MEMF_ANY requires a new pool and TypeOfMem reports CHIP
- **THEN** the pool can serve later CHIP and PUBLIC requests but cannot serve FAST requests

#### Scenario: Explicit memory type
- **WHEN** a FAST request finds only CHIP storage and no FAST memory is available from Exec
- **THEN** allocation fails and the CHIP storage remains available

### Requirement: Reuse before growth
memlib SHALL use compatible existing pool space, including reusable empty
pools, before allocating a new pool. When both memory types are suitable
and available, it SHALL prefer Fast RAM over Chip RAM.

#### Scenario: Choice of memory type
- **WHEN** both a FAST pool and a CHIP pool have suitable slots for an unrestricted request
- **THEN** the request uses Fast RAM

#### Scenario: Only Chip RAM has space
- **WHEN** only a CHIP pool has suitable space for a PUBLIC request and Exec could provide more Fast RAM
- **THEN** the request uses the CHIP pool without allocating another pool

### Requirement: Clear on each allocation
memlib SHALL zero every requested byte before handing out a pooled object
with MEMF_CLEAR, including when a previously used slot is returned.

#### Scenario: Reusing a dirty slot
- **WHEN** a nonzero 11-byte object is freed and its slot is allocated for a one-byte object with MEMF_CLEAR
- **THEN** the first byte is zero and offset 1 holds the correct nonzero marker
- **AND** freeing the object preserves the free list and neighboring live objects

### Requirement: Bounded empty pool reserve
During ordinary operation memlib SHALL keep the first empty Chip RAM
pool and up to two empty Fast RAM pools across all classes, independently
of the other memory type. It SHALL return excess pools of each type to Exec
immediately. Only empty pools SHALL change size class. A global frame
pop, legacy exhaustion on the program task with a frame and full
teardown SHALL return all empty pools to Exec.

#### Scenario: Repeated calls on a Chip-only machine
- **WHEN** a procedure repeatedly allocates one 16-byte local MEMF_ANY payload at fixed depth and releases it on return
- **THEN** the next 2,000 calls after the first reuse the Chip RAM pool without further pool AllocMem, TypeOfMem or FreeMem calls

#### Scenario: Chip RAM reserve on a machine with Fast RAM
- **WHEN** two Chip RAM pools of different classes become empty while the reserve holds two Fast RAM pools
- **THEN** memlib retains the first Chip RAM pool, immediately returns the second to Exec and retains both Fast RAM pools
- **AND** an explicit CHIP request of another class can reuse the retained Chip RAM pool without another Exec allocation

#### Scenario: Reuse across classes
- **WHEN** the only available compatible storage is a reserved Fast RAM pool previously used for 12-byte slots and a 95-byte sized object is requested
- **THEN** the pool supplies the object without another Exec allocation
- **AND** subsequent 11-byte sized allocations cannot overlap it

#### Scenario: Reserve limit across classes
- **WHEN** the reserve already holds two empty Fast RAM pools and a Fast RAM pool of another class becomes empty
- **THEN** Exec receives the excess pool during that release and the reserve still holds two pools

### Requirement: Allocation failure belongs to the caller
The internal allocator SHALL return NULL on failure without raising a Blitz
error or invalidating live objects. On the program task, localloc and
globalloc failures and a failed bucket allocation in newmem SHALL raise
"Out of Memory!" regardless of runtime checking. A failed operation
SHALL leave no partial block or frame linked.

#### Scenario: Internal allocation fails
- **WHEN** Exec refuses the individual allocation for a caller-owned object, whether requested directly or after refusing a new pool
- **THEN** the caller receives NULL and can still read and release its previous objects

#### Scenario: A legacy caller catches exhaustion
- **WHEN** both a new pool and the individual attempt fail for localloc or globalloc with runtime checks on or off and SetErr catches "Out of Memory!"
- **THEN** the handler can allocate again when memory is available without corrupting ExecBase

### Requirement: Unwind to a live SetErr handler
On transfer to a SetErr handler, memlib SHALL follow the unwind target
chosen by the runtime. It SHALL release only abandoned local lists,
youngest first, without allocating. The global list header, its chains,
surviving local lists and independently owned sized objects SHALL remain
usable. On legacy exhaustion with a frame, memlib SHALL return all empty
pools to Exec before the handler runs.

#### Scenario: Global allocation fails inside a procedure
- **GIVEN** all 64 global chains are populated and a local block shares a pool with a global and an independently owned sized object
- **WHEN** globalloc fails in a nested procedure and SetErr unwinds the local block's frame
- **THEN** before SetErr receives control the abandoned local is released once and the other two blocks remain live at the same addresses
- **AND** all 64 populated global chains remain usable and empty pools including earlier reserves have returned to Exec

#### Scenario: A new bucket cannot be allocated
- **WHEN** all header buckets are full and Exec refuses the next bucket in newmem on the program task
- **THEN** no frame is pushed and the same out-of-memory error reaches the runtime as for localloc and globalloc
- **AND** a catching handler retains its live lists and can enter and leave a new procedure once memory is available

#### Scenario: An ordinary error abandons part of the call stack
- **WHEN** a trapped error transfers control to a handler whose context remains live
- **THEN** the handler sees every younger discarded list already released exactly once
- **AND** globals and locals belonging to surviving calls remain usable, including those allocated after handler installation

### Requirement: Normal program exit
Normal program exit SHALL run the finalizers of active client libraries
before memlib releases their storage. Explicit free-all requires callers
to stop competing users first. Error cleanup and free-all do not run the
normal client finalizer sequence.

#### Scenario: Normal exit with active clients
- **WHEN** a program using rithreadlib and brexxlib ends normally
- **THEN** rithreadlib waits for its workers and brexxlib removes its handler before memlib finalization

### Requirement: Complete cleanup
Library finalization and the free-all token SHALL each release all remaining
backing allocations exactly once, including active pools, reserves, individual
blocks and legacy list buckets, even after errors or debugger exits.

#### Scenario: Interrupted recursion
- **WHEN** the program ends after an error with mixed legacy lists, live sized objects in pools and direct storage, and a spare pool
- **THEN** no memlib allocation remains with Exec
- **AND** teardown releases the direct legacy blocks before releasing the pools that hold other list entries

#### Scenario: Outstanding objects without a sized release
- **WHEN** a program fills two individual caller-owned objects of different sizes and exits without calling FreeObject for either
- **THEN** memlib supplies the original Exec address and rounded allocation count for each block exactly once

#### Scenario: Finalization after explicit cleanup
- **WHEN** the program calls the free-all token and later runs library finalization
- **THEN** the first cleanup releases everything and the second frees no block twice

### Requirement: Global frame removal
The final freelast SHALL release all legacy chains, buckets and empty
pools. The sized allocator SHALL stay active and preserve all live sized
objects and their tracking. Before further legacy allocations the program
SHALL restore the global frame with newmem or init. Either entry SHALL
restore an empty global frame on success without losing sized storage.

#### Scenario: One global scope across all heads
- **WHEN** freelast pops the global frame with pooled and direct blocks spread over all 64 chains, existing reserves and no live sized objects
- **THEN** the pop drains each chain in one pass, returns Z clear and leaves no memlib allocation outstanding with Exec
- **AND** a further freelast finds no frame and returns Z set
- **AND** init can start a new global frame without an intervening finalizer

#### Scenario: Sized objects survive a global pop
- **WHEN** a global block shares a pool with a sized object and a direct sized object is also live when freelast removes the global frame
- **THEN** both sized objects keep their addresses and contents and FreeObject can still release them
- **AND** restoring the global frame with newmem or init preserves the tracking of each surviving object and starts with all 64 heads empty
- **AND** subsequent finalization returns all remaining storage to Exec exactly once

### Requirement: Active allocator without a legacy frame
While the allocator is active without a frame, locfree and globfree SHALL
ignore their arguments without inspecting storage. On the program task,
localloc and globalloc SHALL raise "Out of Memory!" without allocating
or starting list cleanup. Failed frame restoration SHALL preserve the
active sized allocator and leave the frame absent.

#### Scenario: Legacy calls with an active allocator and no frame
- **WHEN** the program calls the legacy entries after the last pop and before restoring the global frame, with checks on or off
- **THEN** locfree and globfree return without reading a list, header or marker and without raising an error
- **AND** localloc and globalloc raise the runtime error without accessing address 4 through a missing list
- **AND** AllocObject and FreeObject remain usable and previously live sized objects retain their addresses and contents

#### Scenario: Restoring the global frame fails
- **WHEN** Exec refuses the first bucket during newmem after the last pop
- **THEN** the out-of-memory error leaves the allocator active without a frame and all sized objects intact
- **AND** a subsequent successful newmem restores an empty global frame

### Requirement: Release after teardown
After free-all or finalization and until the next successful init,
locfree, globfree and FreeObject SHALL return without reading lists,
block headers or trailing bytes, calling Exec to free storage or raising
an error. AllocObject SHALL return NULL with Z set. On the program task
newmem, localloc and globalloc SHALL raise "Out of Memory!" without
accessing a missing frame or reactivating the allocator.

#### Scenario: Late releases
- **WHEN** the three release entries receive former addresses after $C006 and again after finalization
- **THEN** none accesses the released storage or follows a list link
- **AND** after reinitialization newly allocated blocks can be released normally

#### Scenario: Allocation after full teardown
- **WHEN** the program calls the allocation entries and newmem after free-all or finalization and before successful init
- **THEN** AllocObject returns NULL with Z set and each legacy entry raises the runtime error
- **AND** no call allocates memory, touches address 4 through a missing list, repeats cleanup or creates a new frame
- **AND** only successful init restores allocation and a usable global frame

### Requirement: Linked size and empty procedure cost
The complete linked memlib SHALL occupy at most 4,096 bytes including
static data. The median cost of btemps.scratch on the standard A500
SHALL be at most 110% of the pre-change port's median.

#### Scenario: Complete linked library
- **WHEN** the release build includes the sized interface and error handling
- **THEN** the sum of linked memlib text, data and BSS is at most 4 KiB

#### Scenario: Empty procedure list with temporary strings
- **WHEN** both builds run the same 2,000-iteration scratch loop with the regular compiler across three boots each
- **THEN** the unrounded median cycles per call increase by at most 10% on the standard A500
