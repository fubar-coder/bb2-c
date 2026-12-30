# Proposal

## Why

Today memlib calls Exec for every block and searches a list of individual
blocks on each explicit free. Existing list blocks and the persistent strings and
short-lived views planned in `string-memory-management` can share storage
on the A500 while retaining different lifetimes.

## What Changes

- Share one allocator between sized clients and the local and global list
  managers. Append `AllocObject(bytes, flags)` and
  `FreeObject(address, bytes)` at membase offsets 24 and 28 without
  adding tokens. Sized clients supply the original positive byte count.
  `AllocObject` returns NULL on a zero-byte request or allocation failure.
  Pool pointers stay internal to memlib.
  Implement this change after the [SetErr recovery work in #1466](https://github.com/fubar-coder/bb2-c/issues/1466).
  On the program task, preserve its unconditional legacy out-of-memory
  error and unwind only abandoned local lists before the handler runs.
  Return empty pools, keeping globals, surviving locals and independently
  owned objects live. A failed `newmem` bucket allocation follows the
  same rule as `localloc` and `globalloc`.
- For `AllocObject(n, flags)` with 1 to 95 bytes, reserve one private
  byte at `p[n]`. Store the distance from the pool base to the slot in
  four-byte units, or zero for a direct allocation of that size. At
  96 bytes and above go directly to Exec without a marker. `FreeObject`
  checks the original count before reading any marker. For strings
  the count is capacity plus nine, so capacity 87 starts the unmarked
  direct range. No pool search or pool address cache is needed.
- Track direct `AllocObject` blocks in a doubly linked list with a
  16-byte header. Unlink a known block in constant time and retain
  its rounded Exec byte count for cleanup.
- Keep both legacy header fields unchanged. A plain list link precedes
  the exact payload size plus eight. For 0 through 87 payload bytes,
  append a private byte giving the distance from the pool base to the
  header in four-byte units, or zero for an individual Exec allocation.
  At 88 bytes and above go directly to Exec without a marker. The stored
  length locates the marker where present and preserves the size used by
  `rilinkedlistlib` for NEWTYPE variables. `freelast` still walks each
  procedure list once.
- Split global legacy blocks across 64 singly linked lists selected by
  block header address. Top-level local calls share these lists. After
  32 unsuccessful comparisons, save the search position on the task's
  stack and allow scheduling before continuing. Redirect paused searches
  when their predecessor is removed. Each procedure keeps one private list.
- Allocate public pools with a 16-byte header and 384 bytes of slots.
  The largest slot is 96 bytes. It holds up to 95 requested bytes
  plus the offset byte, or 87 legacy bytes plus the header and offset.
  Record the actual memory type with Exec's `TypeOfMem`.
  Reuse compatible space before growing, preferring Fast RAM when both
  types are available. Honor CHIP and FAST restrictions and clear each
  allocation that requests it. If Exec cannot supply a new pool, try
  one individual allocation with the original flags before reporting
  exhaustion.
- Use [optimized C variant 4](design.md#optimized-c-implementation)
  with the standard register adapters. Keep Exec calls outside the
  host-testable C pool core. Inline ordinary slot operations and offset
  handling. Keep all allocator checks in normal code, including for
  unchecked programs and direct membase calls.
- Protect shared allocator and list state across tasks, including
  `brexxlib` calls from `input.device`. Keep Exec memory calls outside
  the short sections protected by `Forbid` and `Permit`.
- Give the program task exclusive ownership of the local list stack
  and its buckets. Push and detach local lists without task exclusion.
  Protect shared slot returns, global lists and paused searches. Document that
  `CreateThread` workers cannot use the program's local lists.
- Pass larger requests and unsupported flag combinations individually to
  Exec with the original flags unchanged. Round the total including
  metadata up to a multiple of eight bytes after selecting the direct
  path. Check for overflow and use the same count for allocation and free.
- Guarantee four-byte alignment for all returned addresses. Use 12 bytes as
  the smallest slot size. Preserve eight-byte base alignment for direct
  allocations and for slots whose size is a multiple of eight.
- Keep live addresses stable. Share up to two empty Fast RAM pools and
  one empty Chip RAM pool across all classes, even on mixed systems.
  Return excess pools immediately. Popping the global frame releases all
  legacy storage and empty pools. Live sized objects survive. Until
  `newmem` or init restores a frame, legacy frees do nothing and legacy
  allocation on the program task raises the out-of-memory error.
  Free-all and finalization release everything, including on abnormal
  exits. Until successful
  reinitialization, releases do nothing, `AllocObject` returns NULL
  and legacy allocation or `newmem` on the program task raises a
  runtime error.
- Preserve the existing local and global entries, membase offsets, register
  contracts and procedure-local list lifetimes for existing callers. A legacy
  caller may supply an unreliable length on free. Preserve releasable
  zero-byte allocations through the legacy entries.

## Capabilities

### New Capabilities

- `libs/object-memory` covers stable object storage, sized release, pool
  selection and reuse, direct allocations, failure handling and cleanup.

### Modified Capabilities

None. The existing `libs/local-memory` requirements still apply to procedure
lists and their header buckets.

## Impact

- The port's `libs/acidlibs/memlib.c`, internal library declarations
  and library tests. Measure Exec calls, bytes held and 68000 cycles,
  including task protection, offset handling and the direct block list.
  Enforce the existing perf budgets and check reuse on a Chip-only A500.
  The [selected C prototype](pool-bench/procedures/direct.md) grows
  from 920 to 3,680 linked bytes. This leaves 416 bytes for error
  recovery and forced cleanup under the **4 KiB** limit including
  static data. Keep compact C variant 6 in reserve if the complete
  library exceeds that limit. It shares the slot return in `freelast`
  and retains all checks. On the standard A500, `btemps.scratch` rises
  from 3,050.1 to 3,293.0 cycles per call (+8.0%) with variant 4.
  Allow at most **10%** above the current port for this empty-list case.
- Adapt [legacy memory tests](design.md#regression-checks-for-pooled-legacy-blocks)
  when enabling pooling. Verify individual lifetimes and payload bounds
  even when Exec sees no change. Keep the CD results and check that
  each converted regression still detects its original bug.
- During implementation add an illustrated explanation of allocation,
  ownership and release to the site's **How blitz2 works** chapter.
  Include worked examples of the two entry families, the cutoff and
  the shared pool that survives a procedure return.
- The [global list experiment](pool-bench/global/README.md) uses 260 bytes
  of shared state per program and a 12-byte stack cursor per active search.
  For 5,000 oldest-first releases, the measured list work fell from 78.23
  to 2.44 seconds. The longest observed protected interval fell from
  31.26 to 0.44 ms. The limit applies to comparisons per section.
  Measure the complete library against the same 4 KiB budget.
- Keep `brexxlib` unchanged. Its existing `globalloc` and `globfree`
  calls exercise shared storage. Normal program exit stops competing
  users before memlib finalization. [#1462](https://github.com/fubar-coder/bb2-c/issues/1462)
  tracks input-task exhaustion and program-task cleanup during recording
  or playback separately. [#1463](https://github.com/fubar-coder/bb2-c/issues/1463)
  tracks exhaustion in a running `CreateThread` worker. Recovery from
  legacy allocation failure on another task is outside this change.
- Verify both existing serial readers against the exact length at
  `sbuf - 4` for pooled and direct fixed buffers. Their migration to
  [StringWorkRemaining](../string-memory-management/design.md#stringworkremaining)
  belongs to [#1460](https://github.com/fubar-coder/bb2-c/issues/1460)
  at the start of `string-memory-management`, before arena growth.
- Check global and local NEWTYPE copies through the real `staticslib`,
  memlib and `rilinkedlistlib` before and after enabling legacy pooling.
  Keep the full `ribbmaplib` test coverage independent of the header.
- This change can proceed independently of `string-direct-paths`. Its
  interface is a prerequisite for the port's pooled string storage in
  `string-memory-management`. String ownership, the arena, compiler
  changes, integration of the new string storage with the CD routines
  and the fix for #1455 belong to that change.
- Identify intended changes to memlib, acidlibs and linked executables in
  the result comparison against the port after #1466. Existing programs
  need no source changes.

### String storage estimates

The [model](design.md#evidence-and-trade-offs) sums live string storage
over 118 files. Each row uses the same empty-string policy on both sides.
The pooled figures include a marker below 96 requested bytes and a
16-byte header for each direct block.

| Empty strings | Individual bytes | Pooled bytes | Change | Files using more | Exec allocations, individual to pooled |
| --- | ---: | ---: | ---: | ---: | ---: |
| Separate | 1,328,512 | 1,391,512 | +4.74% | 93 of 118 | 25,986 to 3,682 |
| Shared (planned) | 1,090,912 | 1,252,712 | +14.83% | 118 of 118 | 16,086 to 3,335 |

Moving from individual allocations with separate empty strings to pools
with a shared empty string saves **5.71%** overall in this model. Sharing
eliminates 9,900 allocations and accounts for the saving. Both shared
figures exclude the singleton. A 12-byte builder view uses a 16-byte slot.
Legacy payloads of up to three bytes fit the smallest class. The marker
moves 4, 8, 16, 24, 40 and 56 bytes to the next class and 88 bytes to Exec.
Measure this change separately from the string estimates.
