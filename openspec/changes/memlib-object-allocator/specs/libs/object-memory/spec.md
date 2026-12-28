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

#### Scenario: Procedure exit with three owners
- **WHEN** a procedure allocates a local block, a global block and a caller-owned object and then returns
- **THEN** only the local block is released by procedure exit
- **AND** the other two keep their addresses and contents and can be freed independently

#### Scenario: Clients share a size class
- **WHEN** a local allocation including its list header fits the only available slot in a compatible pool holding caller-owned objects of the same class
- **THEN** the local allocation uses that slot without another Exec allocation

### Requirement: Alignment of returned addresses
memlib SHALL return addresses divisible by four for caller-owned objects
and local and global payloads, whether pooled or allocated directly.
When the pool base is divisible by eight and the slot size is a multiple
of eight, all returned addresses in that pool SHALL be divisible by eight.

#### Scenario: Full 12-byte class
- **WHEN** 32 simultaneous 12-byte requests fill a fresh pool
- **THEN** all 32 addresses are divisible by four and the requests fit in one pool

#### Scenario: Legacy payloads after pool reuse
- **WHEN** an empty Fast RAM pool with an eight-byte aligned base is reused for 24-byte slots holding local and global blocks with 16-byte payloads
- **THEN** each payload address after its block header is divisible by eight

#### Scenario: Direct allocations
- **WHEN** a caller requests a 97-byte object and a legacy caller requests an 89-byte payload
- **THEN** both returned addresses are divisible by four

### Requirement: Legacy entry contracts
memlib SHALL preserve existing tokens, membase offsets, register and condition
code contracts, list membership and procedure header bucket lifetimes. Legacy
release SHALL use the stored block size even when the caller supplies a
different length.

#### Scenario: Mismatched length
- **WHEN** a caller frees a local or global block with a length that would select another size class
- **THEN** memlib releases the original block from the correct list and leaves other blocks intact

#### Scenario: Existing callers
- **WHEN** the memlib register tests and calls through membase run
- **THEN** the KEEPS checks pass and a successful allocation returns its address in d0 with Z clear

### Requirement: Pool eligibility and direct allocations
For requests through 96 bytes including client headers, memlib SHALL pool
ANY, CHIP or FAST memory with optional PUBLIC and CLEAR. It SHALL pass larger
requests and unsupported flag combinations directly to Exec with the entire
original flag word unchanged. Size arithmetic SHALL reject overflow.

#### Scenario: Small requests share the smallest class
- **WHEN** a fresh allocator receives 32 simultaneous MEMF_PUBLIC requests cycling through 1, 8, 9 and 12 bytes
- **THEN** all requests share one pool of 32 twelve-byte slots

#### Scenario: Size boundary
- **WHEN** the allocator receives requests of 96 and 97 bytes with MEMF_CHIP and MEMF_CLEAR
- **THEN** the first uses a CHIP pool and the second uses an individual Exec block with exactly those two flags

#### Scenario: Small block with an additional Exec option
- **WHEN** a 24-byte request specifies MEMF_REVERSE and MEMF_CLEAR
- **THEN** Exec receives exactly those flags even if a pool has space
- **AND** sized release frees the individual block without requiring the caller to repeat the flags

#### Scenario: Size overflow
- **WHEN** adding required overhead would wrap the byte count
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
- **WHEN** a nonzero object is freed and its slot is allocated with MEMF_CLEAR
- **THEN** the requested bytes are zero and neighboring live objects are unchanged

### Requirement: Bounded empty pool reserve
memlib SHALL reserve at most two empty Fast RAM pools across all size
classes. It SHALL immediately return empty Chip RAM pools and excess
empty Fast RAM pools to Exec. Only empty pools SHALL change size class.

#### Scenario: Last release on a Chip-only machine
- **WHEN** the last live object in a Chip RAM pool created for MEMF_ANY is freed
- **THEN** Exec receives the pool back during that release even if the reserve is empty

#### Scenario: Reuse across classes
- **WHEN** the only available compatible storage is a reserved Fast RAM pool previously used for 12-byte slots and a 96-byte object is requested
- **THEN** the pool supplies the object without another Exec allocation
- **AND** subsequent 12-byte allocations cannot overlap it

#### Scenario: Reserve limit across classes
- **WHEN** the reserve already holds two empty Fast RAM pools and a Fast RAM pool of another class becomes empty
- **THEN** Exec receives the excess pool during that release and the reserve still holds two pools

### Requirement: Allocation failure belongs to the caller
The internal allocator SHALL return NULL on failure without raising a Blitz
error or invalidating live objects. Local and global allocation entries
SHALL retain their existing out-of-memory cleanup and raise the Blitz
runtime error regardless of runtime checking. After a caught error the
global list header SHALL remain usable as in the fix for #1071.

#### Scenario: Internal allocation fails
- **WHEN** Exec refuses a required pool or individual block for a caller-owned object
- **THEN** the caller receives NULL and can still read and release its previous objects

#### Scenario: A legacy caller catches exhaustion
- **WHEN** localloc or globalloc fails with runtime checks on or off and SetErr catches "Out of Memory!"
- **THEN** the handler can allocate again when memory is available without corrupting ExecBase

### Requirement: Complete cleanup
Library finalization and the free-all token SHALL each release all remaining
backing allocations exactly once, including active pools, reserves, individual
blocks and legacy list buckets, even after errors or debugger exits.

#### Scenario: Interrupted recursion
- **WHEN** an error leaves nested lists open alongside live objects, a spare pool and individual blocks and the program ends
- **THEN** no memlib allocation remains with Exec

#### Scenario: Finalization after explicit cleanup
- **WHEN** the program calls the free-all token and later runs library finalization
- **THEN** the first cleanup releases everything and the second frees no block twice
