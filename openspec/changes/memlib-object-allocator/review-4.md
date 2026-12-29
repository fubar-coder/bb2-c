# Fourth review, 2026-12-29

Reviewed: the uncommitted state of this change on `b51f00fb3`, with the [third review](review-3.md), its [response](review-3-response.md) and the related parts of the [string design](../string-memory-management/design.md).

**Verdict: ready to implement after short corrections to the texts.** There is no blocker. The preserved legacy header resolves the blocker of the third review, and its other points are answered. Findings 1 to 3 should be corrected before work starts on the tasks they name. Finding 4 is a small gap in the contract. None of them changes the allocator design.

## Findings

### 1. Medium: legacy pooling is enabled before all release paths can handle it

- [Task 4.2](tasks.md#4-route-legacy-lists-through-the-allocator) (line 36) starts to place legacy blocks in slots. The new release decision for `locfree`, `globfree` and `freelast` follows in 4.3.
- `err1` in [memlib](../../../libs/acidlibs/memlib.c) (lines 157-160) frees the global blocks with `FreeMem(b, b->len)`. It is adapted in 4.6. Until then, a caught exhaustion would pass pool slots to `FreeMem` with the wrong count.
- The return of empty pools on the last frame pop comes in 4.11, the final task of the section. [systest](../../../libs/tests/systest.c) allocates small blocks, pops the global frame and requires all memory back (lines 136-140 and 211-215). An empty reserve pool would make both checks fail from 4.2 until 4.11.
- The tasks in between therefore cannot use `libs_emulator` as a clean check, although 4.3 repeats task 1.1, which runs in that suite.

**Remedy:** move 4.11 directly after 4.5, before the cleanup work in 4.6 and 4.7. State in 4.2 that pooling goes live only in a commit where every release path, including `err1` and the last frame pop, uses the stored length and marker. The later tasks can then add their full test matrices. Update the task numbers in the two responses.

### 2. Medium: the spec gives a wrong Exec count for a 96-byte sized object

- The scenario "Remove a middle block" in the [spec](specs/libs/object-memory/spec.md) (lines 357-360) expects a direct 96-byte object to be freed with a count of 120.
- The rule in the same file gives 96 + 16 = 112 and adds no marker at this size (lines 367-373). The scenario at line 93, the [design](design.md#sized-objects-below-the-cutoff) (lines 96-97 and 272) and task 2.2 all say 112. Task 2.2 assigns 120 to 97 bytes.
- The value 120 fits the earlier layout, which put a marker on every direct block.
- Task 5.4 checks every scenario against the test results, so the conflict would surface there at the latest. A test written from this scenario would fail against a correct implementation.

**Remedy:** change 120 to 112 in line 359.

### 3. Medium: `StringWorkRemaining` has no assigned token, and its effect with the CD libraries is open

- The [design](design.md#stringworkremaining) (lines 865-883), the spec and task 4.1 fix the registers and results of the query. They do not say how another library reaches it.
- Libraries call each other through tokens (`BLITZ_ALIBJSR` in [blitzlib.h](../../../libs/include/blitzlib.h), line 580). [strings1lib](../../../libs/acidlibs/strings1lib.c) (lines 20-23) defines `$C600` and `$C601` only, with `$C602` as the end of its range. The entry needs a new token and a larger range.
- The CD's `strings1lib` has no such token. The compiler reports "Token Not Found" for an unknown token ([asmlibs.c](../../../programs/blitz2/src/asmlibs.c), lines 1735-1740). It resolves the calls inside a library when the program first uses that library (lines 1369-1394).
- From reading that code, a port `riseriallib` used with the CD's acidlibs would then fail to compile for any of its commands. Today the reader works there, because it needs only the init value and the length at `sbuf - 4`.
- Task 4.1 asks to check "CD compatibility" without saying which combination must work.

**Remedy:** name the token, for example `$C602`, in the design and the spec. State which combinations are supported. If the port's serial libraries will require the port's `strings1lib`, record that as an intended restriction in [deviations.md](../../../docs/libs/deviations.md) and in the [riseriallib notes](../../../docs/rwelibs/port/riseriallib.md). The [library notes](../../../docs/libs/bb2-readme.md) already describe such a case for `bb2mullib` (lines 252-253).

### 4. Low: two results of the legacy entries remain unstated

- **Active allocator without a frame.** After the last pop, the program must restore the frame before legacy allocations (spec lines 501-506). The spec requires checks of the frame state in both runtime modes (lines 44-50), but gives no result for `localloc`, `globalloc`, `locfree` or `globfree` in this state. Line 223 limits the membership rule to the time when a frame exists. Today `locfree` returns quietly, while the global pair follows address 0.
- **Failed bucket in `newmem`.** Today this goes through `err1`. Section 6 of the design (lines 511-514) and task 4.6 describe exhaustion only for the two allocation entries. A deep recursion can reach this case in an ordinary program.

**Remedy:** use the same visible results as in the inactive state. The two release entries return without reading a header, and the two allocation entries raise "Out of Memory!" without touching a list or a sized object. Say that a failed bucket allocation in an active frame uses the same cleanup as the allocation entries. Add one case for each to tasks 4.6 and 4.11.

## Disposition of the third review

| Item | Status |
| --- | --- |
| 1. NEWTYPE size | Settled. The word at payload - 2 keeps its exact value, so `getvarsize` and `GetListItem` in [rilinkedlistlib](../../../libs/userlibs/rwe/rilinkedlistlib.c) need no change. |
| 1. Both test passes | Settled. Task 1.3 runs the real libraries before the change. Task 4.9 repeats the cases with pooled, direct and fallback storage. |
| 1. Other header readers | Settled as planned work. The audit in 1.3 names both original-only tests. |
| 2. Order of heads and cursor repair | Settled. Tasks 4.4 and 4.5 precede cleanup, teardown and private frames. Finding 1 concerns a different dependency. |
| 3. Global pop and inactive state | Settled for the pop, live sized objects, reinitialization and full teardown. Finding 4 covers what is left. |
| 4. Worker exhaustion | Settled. The spec, the design and task 4.10 exclude it and assign it to #1463. Input task exhaustion stays with #1462. |
| Minor: string design wording | Settled in [section 6](../string-memory-management/design.md#6-keep-the-cd-path-and-test-the-pointer-case-separately). |
| Minor: serial query | Registers, bounds and the zero result are settled. The token is open, see finding 3. |
| Minor: `scratch` margin | Settled. Task 4.8 measures it right after private frames are integrated. |

## Design checks without a finding

- **Header and marker.** I recomputed the sizes at every class boundary, for zero bytes, for 87, 88 and 89 legacy bytes, and for 95, 96 and 97 sized bytes. Apart from finding 2 they agree. Marker values run from 4 to 97, so zero stays free for direct blocks. The marker always lies behind the caller's bytes.
- **Task safety.** The plan reads the length and marker only after membership is confirmed. It keeps Exec memory calls outside protected sections and repairs cursors in the same section as the unlink. [links.h](pool-bench/global/links.h) follows these rules.
- **Work area query.** The a3-only contract is sufficient for the fixed buffer. A worker that still uses its own start buffer gets zero and loses no input. String expressions compiled for a worker reload a3 through `workstart`, which selects the shared buffer. That existing fault is assigned to #1464.
- **Finalizer order and `CreateThread`.** The restrictions match [rithreadlib](../../../libs/userlibs/rwe/rithreadlib.c) and the existing [local-memory spec](../../specs/libs/local-memory/spec.md). I found no conflict with that spec.

## Prototype measurements

- **Values.** The `scratch` medians of 3,050.14 and 3,292.96 cycles follow from the [port](pool-bench/procedures/revised-procedures.tsv) and [variant 4](pool-bench/procedures/direct-procedures.tsv) samples. The increase is 7.96% and leaves about 62 cycles under the limit. The Chip-only limit of 3,380 for `local16` and the 2.44 s and 0.44 ms of `cut64` also match the raw data.
- **Strength.** The procedure data use the regular compiler, three boots and two machines, with little spread. Variant 4 meets the four named procedure budgets.
- **Limits.** The prototype traps on legacy failure and has no error recovery or forced cleanup of sized objects. It ran with a single task. The 416 free bytes must hold that missing code. The list timings use one class in contiguous pools.
- **Known cost.** One direct 96-byte pair takes about 24% more cycles locally and 33% more globally than the port. The [study](pool-bench/procedures/direct.md) says so openly.
- Tasks 4.8, 5.1, 5.3 and 5.5 repeat the relevant work on the integrated library. This is pending implementation and no planning defect.

## What was checked

- I read the proposal, design, spec, tasks, third review and both responses, plus the existing `local-memory` spec and lines 85-234 of the string design.
- In the code I read memlib, `staticslib`, `rilinkedlistlib`, `strings1lib`, `seriallib`, `rithreadlib`, `systest`, and the relevant parts of `riseriallib`, its test, and the compiler's token and library handling.
- In the experiments I read the global list code and report, the legacy, revised and direct prototypes, their reports and the procedure data. I did not review the earlier pool studies in depth again.
- No command, build, test, benchmark or `openspec validate` was run. The findings come from reading and were not reproduced.
- I did not open the GitHub issues, examine third-party binaries or read the original sources. Statements about #1460 and #1462 to #1464 rely on the documents here.
- That the tree matches the index was stated by the caller. I did not check it.
