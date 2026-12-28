# Proposal

## Why

Today memlib calls Exec for every block and searches a list of individual
blocks on each explicit free. Existing list blocks and the persistent strings and
short-lived views planned in `string-memory-management` can share storage
on the A500 while retaining different lifetimes.

## What Changes

- Share `AllocObject(bytes, flags)` and `FreeObject(address, bytes)` between
  caller-owned objects and the existing local and global list managers.
  The allocator returns NULL on failure. The list managers retain their
  unconditional Blitz out-of-memory error and cleanup.
- Allocate public pools for supported requests through 96 bytes including
  client headers. Record the actual memory type with Exec's `TypeOfMem`.
  Reuse compatible space before growing, preferring Fast RAM when both
  types are available. Honor CHIP and FAST restrictions and clear each
  allocation that requests it.
- Pass larger requests and unsupported flag combinations individually to
  Exec with the original flags unchanged.
- Guarantee four-byte alignment for all returned addresses. Use 12 bytes as
  the smallest slot size and preserve any eight-byte alignment of the pool base in classes
  whose slot size is a multiple of eight.
- Keep live addresses stable. Share at most two empty Fast RAM pools across
  all classes. Return empty Chip RAM pools to Exec immediately. Release
  all backing allocations at teardown, including on abnormal exits.
- Preserve the existing local and global entries, the membase table, register
  contracts and procedure-local list lifetimes for existing callers. A legacy
  caller may supply an unreliable length on free.

## Capabilities

### New Capabilities

- `libs/object-memory` covers stable object storage, sized release, pool
  selection and reuse, direct allocations, failure handling and cleanup.

### Modified Capabilities

None. The existing `libs/local-memory` requirements still apply to procedure
lists and their header buckets.

## Impact

- The port's `libs/acidlibs/memlib.c`, internal library declarations and
  library tests. Measure Exec calls, bytes held and 68000 cycles, including
  the cost of locating a pool at free time.
- This change can proceed independently of `string-direct-paths`. Its
  interface is a prerequisite for the port's pooled string storage in
  `string-memory-management`. String ownership, the arena, the compiler,
  compatibility with the CD's string routines and the fix for #1455 belong
  to that change.
- Identify intended changes to memlib, acidlibs and linked executables in
  the result comparison. Existing programs need no source changes.
