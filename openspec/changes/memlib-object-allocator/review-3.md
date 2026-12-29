# Third review, 2026-12-29

Reviewed: the uncommitted state of this change on `b51f00fb3`, with the [second review](review-2.md), its [response](review-2-response.md) and the edited [string design](../string-memory-management/design.md).

**Verdict: not ready to implement as written.** There is one blocker. A library that no document here mentions reads the memlib length field that this change replaces. Findings 2 to 4 need short corrections to the plan. The pool design, the 64 chains and the cursor algorithm hold up, and all second-review items are answered in the texts.

## Findings

### 1. Blocker: rilinkedlistlib takes variable sizes from the legacy header

- [staticslib](../../../libs/acidlibs/staticslib.c) (lines 31-41 and 83-94) allocates every plain NEWTYPE variable with `localloc` and stores the payload address in the variable.
- [rilinkedlistlib](../../../libs/userlibs/rwe/rilinkedlistlib.c) computes the variable's size as the word at -2 minus 8. This is in `getvarsize` (lines 221-264) and in the assembler of `GetListItem` (lines 554-557). That word is the low half of memlib's stored length.
- After task 4.2 it is the low half of `pool_base | 1` for a pooled block. With a pool at `$20100`, an 8-byte variable appears to have 249 bytes.
- `InitList` and `SetListItem` would then copy 249 bytes. `GetListItem` would write 249 bytes into a 16-byte slot and overwrite its neighbours.
- A low word below 8 gives a request of almost 4 GB. Direct blocks report the rounded size, for example 96 instead of 89.
- The design (lines 708-718), the proposal (lines 109-112) and tasks 4.1 and 4.2 name only the two serial readers and the `ribbmaplib` test.
- The [library test](../../../libs/tests/rwe/rilinkedlistlib.c) replaces memlib with stubs and writes the size word itself (lines 183-187). It would stay green. The BASIC tests and `perf_blist` would show the fault only in task 5.3.

**Remedy:** memlib cannot supply the exact size, because `pool_or_size` holds no request size. Add a separate commit before 4.2 that lets `staticslib` own this word:

- Request four extra bytes, store `size + 8` as a word at payload + 2 and publish payload + 4 as the variable's address.
- This keeps longword alignment, though not an eight-byte alignment of the base. It also keeps `rilinkedlistlib` and its original binary working with either memlib.
- Check first that nothing releases such a variable by its address.
- Add a test that runs `staticslib`, the real memlib and `rilinkedlistlib` together, with pooled and direct variables.
- Extend the audit in task 1.3 from Exec sizes to every read of a block header. Include the tests [riamosfunclib-reserve-all-used](../../../tests/bug-orig/rwe/riamosfunclib-reserve-all-used.test.bas) and [richunkylib-raycastsky-x-negative](../../../tests/bug-orig/rwe/richunkylib-raycastsky-x-negative.test.bas), whose comments refer to the memlib header.

### 2. The task order contradicts the migration plan

- The [migration plan](design.md#migration-plan) (lines 703-706) requires the 64 heads and cursor repair before task exclusion is removed from private frames.
- In [tasks.md](tasks.md), task 4.6 removes that exclusion and already uses the 64 heads. Tasks 4.4 and 4.5 test all 64 heads and the paused-list pointer.
- The heads and the cursor repair are only implemented in 4.9 and 4.10.

**Remedy:** move 4.9 and 4.10 directly after 4.3 and renumber. Update the task references in the response or note the old numbers there.

### 3. The state after popping the global frame is undefined

- [systest.c](../../../libs/tests/systest.c) (lines 136-141 and 211-216) pops the global list with `freelast`, expects all memory back and then calls init again without the finalizer. The [expected data](../../../libs/tests/expected/systest.txt) (lines 42-43) records this twice.
- Design section 7 releases pools and reserves only for finalization and free-all. For the global pop it covers just the 64 chains and Z. An empty reserve pool would remain, so these two existing checks would fail.
- An init that clears the pool state would also leak that reserve.
- The inactive state is defined only for the three release entries. After `$C006`, a call to `newmem`, `localloc`, `globalloc` or `AllocObject` has no specified result. Today `newmem` creates a first bucket again, while `globalloc` finds no list and writes through address 4.

**Remedy:**

- Specify that popping the last frame also returns all empty pools. State what happens to live sized objects and whether the allocator is inactive afterwards.
- Require init to release or keep existing pool state, never to discard it.
- Define the allocation entries and `newmem` while inactive. The simplest rule is NULL from `AllocObject` and the out-of-memory error from the legacy entries, without touching a list.
- Add the memory balance to task 4.5 and to the spec scenario "One global scope across all heads".

### 4. Exhaustion on a CreateThread worker has no owner

- The spec allows workers to call `globalloc`. It also says only the program task may unwind program scopes ([spec](specs/libs/object-memory/spec.md), lines 90-91).
- Failure behaviour is specified for the program task only (lines 387-393). The exclusion in lines 75-78 names the input task and recording, not workers.
- The design limits [#1462](https://github.com/fubar-coder/bb2-c/issues/1462) to `brexxlib` (lines 468-476). It mentions workers only as victims of cleanup elsewhere.
- An implementer cannot tell whether `err1` must check the calling task.

**Remedy:** state one rule for every task other than the program task. If today's behaviour stays, name worker exhaustion as an unsupported existing hazard in the spec, in task 4.8 and in #1462 or its own issue. Reword lines 90-91 as a caller precondition.

## Minor points

- **Ambiguous sentence in the string design.** Line 192 of the [string design](../string-memory-management/design.md) says never to pass a pooled block to a legacy free routine. After this change legacy blocks are pooled too. Write "a block from `AllocObject`".
- **Query for the serial readers.** Task 4.1 leaves open how the readers obtain the remaining extent. Name the entry, its registers and the result when a3 lies outside the fixed buffer. That happens in a worker, which has its own string buffer ([rithreadlib](../../../libs/userlibs/rwe/rithreadlib.c), lines 147-151).
- **Little room in the `scratch` limit.** The private prototype uses 3,306.5 of about 3,355 allowed cycles. The check for the global frame in `freelast` is still missing from it. This is a risk to watch, not a planning error. Measure it as soon as private frames are integrated, before task 5.1.

## Disposition of the second review

| Item | Status |
| --- | --- |
| 1. Live recording and cleanup | Settled. Limited to normal exit, the rest assigned to #1462. Workers remain open, see finding 4. |
| 2. Serial readers (#1460) | Settled for both readers, with its own commit before 4.2. The list of header readers is incomplete, see finding 1. |
| 3. CreateThread and local entries | Settled in the design, the spec and task 4.8. |
| 4. Memory figures in the proposal | Settled. Both policies are shown and the arithmetic is consistent. |
| 5a. Linked size | Settled. 4,096 bytes including static data, enforced in 5.1 and 5.5. |
| 5b. Empty local list | Settled. 10% limit with a defined measurement. |
| 5c. Time under Forbid | Settled. Comparisons are bounded and the design claims no fixed time. The task order needs finding 2. |
| 6. Shared empty string | Settled in both designs. |
| Zero bytes | Settled in the spec and tasks 1.1, 2.3 and 4.2. |
| Failed `globalloc` in a procedure | Settled and recorded as a deviation. |
| Late releases | Settled for the three release entries. Other entries are open, see finding 3. |
| Review material | The files are present. I could not confirm that all are staged. |

## Global chains and evidence

- **Algorithm.** I found no defect in [links.h](pool-bench/global/links.h). A paused search always refers to a live link, and an unlink redirects every affected cursor inside the same protected section. The 32nd match and the 65-block miss behave as the spec describes.
- **Timings.** The medians and peaks quoted for `plain`, `h64` and `cut64` match the [raw data](pool-bench/global/timings.tsv). So do the `scratch` medians in the procedure data.
- **Limits of the evidence.** The timings use contiguous pools of one class and exclude allocation and slot return. The two-task test forces one handoff. The documents say so, and tasks 4.10 and 5.5 repeat the work on the integrated code. That is pending implementation, not a planning flaw.

## What was checked

- I read the proposal, design, spec, tasks, second review, response, string design and proposal, and the existing `local-memory` spec.
- In the sources I read memlib, `brexxlib`, `rithreadlib`, `strings1lib`, `staticslib`, and the relevant parts of `seriallib`, `rilinkedlistlib` and the compiler's finalizer order.
- I searched the libraries and tests for other reads in front of an allocation. The search used text patterns, so finding 1 may not be the only case. Third-party binaries were not examined.
- I read the global list experiment, its host and two-task tests, the procedure prototype and its reports. The other pool reports were not reviewed in depth.
- No command, test, benchmark or `openspec validate` was run. Findings 1 and 3 come from reading code and expected data and were not reproduced.
- The GitHub issues were not opened. Statements about #1460 and #1462 rely on the documents here.
