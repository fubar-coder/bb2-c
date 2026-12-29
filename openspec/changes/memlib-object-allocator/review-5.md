# Fifth review, 2026-12-29

Reviewed: the staged state of this change on `b51f00fb3`, with the [fourth review](review-4.md) and its [response](review-4-response.md). As instructed, this review assumes that the recovery contract of #1466 works as specified and is available. It does not assess that work.

**Verdict: ready to implement under that assumption.** There is no blocker, and I found no new defect in the allocator design. The four findings of the fourth review are settled in the plan. One new finding concerns the test plan. Add it to the tasks before the switch of the legacy format in section 4. It does not hold up sections 1 to 3.

## Finding

### 1. Medium: existing tests treat Exec traffic as proof of release, and pooling invalidates them

The tasks require `libs_emulator` to pass before and after the switch ([lines 38-42](tasks.md#4-route-legacy-lists-through-the-allocator)). For the memory balance they name only the two checks in `systest.c`. Other tests also count Exec calls or bytes around a single small legacy block. A correct pool allocator changes those counts.

**Checks that will fail with a correct implementation.** The results below follow from the size classes and the reserve rules. I did not run them.

| Test | Today | With pooling |
| --- | --- | --- |
| [systest_runtime.c](../../../libs/tests/systest_runtime.c), lines 188-190, `newlocarr again` with 64 bytes | Requires at least one new `AllocMem` call | The first call created a pool for 96-byte slots. The second call reuses it without calling Exec. |
| The same file, lines 240-246, `freest: freed` with a 16-byte payload | Requires an unchanged byte balance | The pool for 32-byte slots is new and stays in the reserve, so the balance rises by 400. |
| [risoundcludge.h](../../../libs/tests/rwe/risoundcludge.h), lines 117 and 174-180, a 64-byte sample after one of 333 bytes | [Expects](../../../libs/tests/expected/rwe_risoundlib.txt) `$FFFFFEF0`, which is 72 - 344 | A new Chip RAM pool gives 400 - 344. Other cases with samples below 88 bytes can shift too, in both sound libraries. |
| [neilsreqtoolslib.c](../../../libs/tests/rwe/neilsreqtoolslib.c), lines 817-826, the first string request | [Expects](../../../libs/tests/expected/rwe_neilsreqtoolslib.txt) zero bytes kept | The buffer needs a slot. If no compatible pool is available, the new one stays and the result is 400. |

Many of these expected values have one key for the port and the CD originals. Changing a shared value would break `libs_emulator_originals`.

**Checks that will pass without testing anything.** This is the more serious part, because no run reports it.

- The `RTEZGetString` cancel cases guard the fix of #458. If the leak came back, the lost buffer would take a slot in the pool left by the previous call. The Exec balance would stay at zero, which is the expected value.
- [arrayslib-newlist-overrun](../../../tests/bug-orig/libs/arrayslib-newlist-overrun.test.bas) guards the fix of #59 with a pattern behind every `AllocMem` block. Its 40-byte memlib block moves into a 48-byte slot. The faulty 8-byte write would stay inside that slot and overwrite the marker. The pattern lies behind the 400-byte pool and would remain intact.

[Task 1.3](tasks.md#1-establish-the-baseline) audits injected failures and expected Exec sizes. It does not mention balance checks, allocation counts or guard patterns. The run at the switch would show the failing cases, with no plan for resolving them. No run would show the second group.

**Remedy**

1. Extend task 1.3 to list every test that uses `rwe_mem_mark`, `rwe_mem_back`, `AvailMem`, or `inject` with `guard` or `track` around a legacy payload below 88 bytes. Include the tests above. Record for each whether its result changes or its check loses its meaning.
2. Update them in the same commit as the switch in 4.2 to 4.7. Give the port its own expected cases where the originals still use Exec for each block.
3. Prove release in a way that sees slots. Repeating the call often enough for lost slots to outgrow the reserve works for leaks. A count of live slots in an instrumented test build also works.
4. For overruns of small blocks, check the marker and the neighbouring slot. Where the bug does not depend on the size, a payload above the cutoff keeps the Exec guard useful. The empty list of #59 does depend on it.
5. For each converted regression of a fixed bug, confirm once that the test fails when the fix is removed.

## Disposition of the fourth review

| Item | Status |
| --- | --- |
| 1. Order of the legacy switch | Settled. Section 4 treats 4.2 to 4.7 as one change of the format. Task 4.5a moves the last frame pop before error cleanup and returns all empty pools. The finding above concerns other tests in the same suite. |
| 2. Exec count for 96 bytes | Settled. The [scenario](specs/libs/object-memory/spec.md#scenario-remove-a-middle-block) now gives 112. The design and task 2.2 agree, including 112 for 95 bytes and 120 for 97. |
| 3. Serial query | Settled for this change. Both readers stay unchanged and use the exact length at `sbuf - 4`. The [string design](../string-memory-management/design.md#stringworkremaining) now owns #1460, names token `$C602` with the upper bound `$C603`, and records the restriction with the CD's `strings1lib`. |
| 4. Missing frame and failed bucket | Settled for memlib's own state. Releases without a frame return before any read. Legacy allocations raise the error without allocating. A failed bucket publishes no frame. Tasks 4.6, 4.6a and 4.11 test these cases, including surviving sized objects. |

## Design checks without a finding

- **Sizes and markers.** The limits at 87 and 88 legacy bytes and at 95 and 96 sized bytes agree across the proposal, design, spec and tasks. Marker values run from 4 to 97. Allocation and release derive the same rounded count from the same length.
- **Storage after an error.** The rules release only abandoned local lists and keep pools that still hold a live block. A shared pool therefore survives while its abandoned slot becomes free. On legacy exhaustion empty pools, including earlier reserves, go back to Exec without a new allocation.
- **Three allocator states.** The spec separates an active allocator with a frame, an active allocator without one, and the inactive state after full teardown. Each state has defined results for the allocation and release entries. Restoring a frame keeps the tracking of live sized objects.
- **Task safety.** A slot is claimed before it is cleared, and a pool with a claimed slot cannot be retired. Exec calls stay outside protected sections. Cursor repair happens in the same section as the unlink, as in [links.h](pool-bench/global/links.h). Private lists need no protection as long as only the program task uses them, which the spec requires.
- **Legacy callers.** The next link, exact length, alignment and register contracts are preserved. The size read by [rilinkedlistlib](../../../libs/userlibs/rwe/rilinkedlistlib.c) stays correct.

## Measurements

The planned acceptance measurements are meaningful. They use the complete linked library, the regular compiler, three boots for `scratch` and a separate Chip-only machine. Tracing runs separately from timing.

The tightest limit is the linked size. Variant 4 leaves 416 bytes for error recovery and forced cleanup, and variant 6 offers another 220. The plan first checks the complete size in section 5. I suggest recording it at the switch as well, once 4.7 is complete. This is advice for the implementation and no planning defect.

## What was checked

- I read the current proposal, design, spec and tasks, the fourth review and its response, and the responses to the second and third reviews.
- I read the string change's design and searched its proposal for the boundary and #1460. I did not review that change.
- In the code I read memlib, `rwemem.h`, `risoundcludge.h`, and the relevant parts of `systest`, `systest_runtime`, `arrayslib`, `maxslib`, `neilsreqtoolslib` and `risoundlib`. I also read the existing `local-memory` spec and selected leak and guard tests with their expected data.
- In the experiments I read the prototype sources for the legacy, sized and global paths and the direct allocation report.
- The list of affected tests comes from searches and sampling. It is incomplete, which is why task 1.3 needs the full audit.
- I ran no command, build, test, benchmark or `openspec validate`. I did not open the GitHub issues, read the original sources or examine third-party binaries. I did not recompute the timing data.
- The caller stated that the files match the staged tree. I did not verify that.
