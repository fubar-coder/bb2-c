# Proposal

## Why

Today memlib calls Exec for every block and searches a list of individual
blocks on each explicit free. The first users of a general small-object
allocator will be persistent strings and short-lived view descriptors in
`string-memory-management`. Both need stable addresses and frequent reuse on
the A500.

## What Changes

- Add an internal allocation and sized-free interface to memlib. The caller
  knows the requested byte count and decides when the object dies.
- Serve small requests from equal-sized pools. Reuse an empty pool for any
  size class and bound the memory kept in reserve. Send requests above
  96 bytes to Exec individually.
- Keep each live object at its address. Release all pools, reserves and
  outstanding large blocks on memlib teardown, including abnormal exits.
- Preserve the existing local and global entries, the membase table, register
  contracts and procedure-local list lifetimes for existing callers. A legacy
  caller may supply an unreliable length on free.

## Capabilities

### New Capabilities

- `libs/object-memory` covers stable object storage, sized release, pool
  reuse and reclamation, large allocations and cleanup.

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
