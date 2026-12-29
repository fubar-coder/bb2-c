# Review 1: memlib-object-allocator

Date: 2026-12-28. Reviewed: `proposal.md`, `design.md`, `tasks.md` and
`specs/libs/object-memory/spec.md` as of commit `b51f00fb3`, against
`libs/acidlibs/memlib.c`, its callers and the recorded decisions.

**Result:** the design is sound but not ready to implement. Findings 1 to 3
need changes to the design and the spec first; finding 4 is a decision for
the user.

This was a review by reading. Nothing was built or measured, and the figures
of the sizing model were not recalculated. `openspec validate
memlib-object-allocator --strict` passes, and the slot table is consistent
(384 bytes per row, string capacity = slot - 9).

## To settle before the implementation

### 1. Calls from other tasks are not covered

- brexxlib's input handler calls `globalloc` on input.device's task while
  it records (`libs/acidlibs/brexxlib.c:91`, `:1049`).
- Today Exec protects its own free lists. Only memlib's block list is
  unprotected; an interrupted insertion there can lose a list entry.
- With pools the handler can interrupt the program while it takes or
  returns a slot. The same slot can then be handed out twice, or the free
  list is corrupted.

**Proposal:** protect the allocator's state with `Forbid`/`Permit`, the way
Exec protects its own memory lists.

- Cover taking and returning slots, the pool lists, the reserve, the cached
  lookup and the list of individual blocks. Include linking and unlinking in
  memlib's block lists, which closes the existing gap too.
- `Forbid` can be inlined as `addq.b #1,TDNestCnt(a6)` with ExecBase in a6,
  like the `FORBID` macro of `exec/ables.i`. Call `Permit` normally, since it
  has to make up for a postponed task switch.
- Keep the state consistent across every call of `AllocMem`. When memory is
  short, Exec can expunge libraries, and a `Wait` there suspends the
  `Forbid`. Link a new pool only after the call, and do not rely on list
  positions read before it.
- `Forbid` does not stop interrupts. That adds no restriction: `AllocMem`
  must not be called from interrupts either.

Alternatives that do not work: the 68000 has no `CAS` (68020 and later), and
taking a slot from a linked list needs more than one instruction. With a
spin lock the input handler, which has the higher priority, would wait
forever for the interrupted program.

Add a requirement and a test with allocations from a second task, and measure
the cost per allocation and release.

### 2. Individually allocated blocks can lose their eight-byte alignment

This is about the blocks that memlib gets from Exec one by one (above 96
bytes, or with unsupported flags). It is not about the pools: the 12-byte
class can stay as it is.

- Exec allocates in units of eight bytes and memlib's block header has eight
  bytes, so in practice payloads are aligned to eight bytes today.
- The allocator puts its own metadata in front of such a block. The design
  only asks for a multiple of four bytes there ("Alignment"), which allows 12:

  ```text
  Exec address 1000 + metadata  8 + block header 8 -> payload at 1016, divisible by 8
  Exec address 1000 + metadata 12 + block header 8 -> payload at 1020, divisible by 4 only
  ```

- Bitmaps and sprites in Chip RAM are almost always larger than 96 bytes and
  take this path (`libs/acidlibs/bitmaplib.c:238`,
  `libs/acidlibs/spriteslib.c:378`). 64-bit fetches on AGA, for example with
  `SpriteMode 2`, need an address divisible by eight. A size divisible by
  eight does not ensure that.

The guarantees by path:

| Path | Guarantee | State |
| --- | --- | --- |
| 12-byte slots | divisible by 4 | Sufficient: a legacy block has at most 4 bytes of payload there, less than one 64-bit fetch. |
| 16 to 96-byte slots | divisible by 8 if the pool base is | Already in the spec. |
| Individual blocks | divisible by 8 if Exec's address is | Missing: the spec only guarantees 4. |

**Proposal:** require a multiple of eight bytes for the metadata of
individual blocks only, and add the third guarantee to the spec. The sizing
model already assumes eight bytes per direct block. Pools and slot sizes do
not change.

### 3. Repeated calls may get slower on Chip-only machines

- An empty Chip RAM pool goes back to Exec at once. If a local string is the
  only live block of its class, every procedure call costs `AllocMem` for a
  pool, `TypeOfMem`, linking the slots and `FreeMem`. Today it costs one
  `AllocMem` and one `FreeMem` for that block.
- This works against the goal of fewer Exec calls on the A500.
- The perf budgets do not show it: the A500 configuration has 1 MB of slow
  RAM (`tools/lib/amiga_emulation/a500.uae:94`), which counts as Fast RAM.

**Proposal:** keep one empty Chip RAM pool (about 400 bytes), or measure a
prototype on a Chip-only configuration first. Task 5.1 measures this only
after the implementation.

### 4. Small requests can fail earlier when memory is short

When no 400-byte pool can be allocated, the allocator returns NULL even if
Exec could still supply the requested 24 bytes. Legacy callers then end with
"Out of Memory!".

**To decide:** fall back to an individual block, whose tracking exists
anyway, or accept the drawback and state it in the design.

## To make precise

5. **Internal interface.** The design does not say whether the sized entries
   are new tokens from `$C007` on, an extension of the `membase` table, or
   both. Registers and condition codes are missing too.
   `string-memory-management` depends on this interface, so it belongs in the
   design and not only in task 2.1.
6. **No acceptance limits.** Task 5.1 only says "Explain regressions". Name
   limits, for example for `bproc.pstr` and `brec.rec20` (8037 and 5328
   cycles in the 2026-11-16 notes in `tests/perf/budgets.txt`).
7. **Cost of a free.** `freelast` knows address and length and calls `FreeMem`
   directly. With the shared allocator each block also needs a search for its
   pool or direct block, quadratic in the worst case with many pools. The
   data structure for direct blocks is not specified.
8. **Less slack behind small blocks.** For payloads of 1 to 4 bytes Exec
   rounds the block to 16 bytes today; the smallest slot has 12. Small
   overruns that had no effect so far would then hit the neighbouring slot.
   List this under the risks.
9. **The sizing model cannot be repeated.** Its script and file list are not
   in the change directory (D-050). The model also shows 4.4% more memory
   than the baseline for the chosen layout; the proposal should say so.

## Recommended order

1. Work findings 1, 2 and 5 into the design and the spec.
2. Measure finding 3 with a small prototype; decide finding 4.
3. Add findings 6 to 9 and adjust the tasks.
