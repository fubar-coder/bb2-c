# Second review, 2026-12-29

Reviewed: the uncommitted state of this change on top of `b51f00fb3`
(proposal, design, spec, tasks, measurement reports) and the edit to
[string-memory-management](../string-memory-management/design.md).

**Result:** the architecture, figures and scenarios fit together. No
finding overturns the design. Settle findings 1 to 3 before the
implementation starts. Findings 4 to 6 are additions to the texts.

## Settle before implementation

### 1. Nobody owns "Out of Memory!" during a live recording

- [Design section 5](design.md#5-protect-shared-state-across-tasks) and
  task 4.6 require competing users to stop before program-wide cleanup,
  the design also on the error path. The proposal keeps `brexxlib`
  unchanged, and memlib has no means to stop its input handler.
- When an allocation fails on the **program** task, `err1` frees every
  global block, including the tape events. The handler keeps appending
  to `lastrec`, which then points to freed memory.
- [#1462](https://github.com/fubar-coder/bb2-c/issues/1462) covers a
  failure on the **input** task only. The normal program end is not
  affected: finits run in ascending library order, so `brexxlib` removes
  its handler before memlib's finit. The free-all token `$C006` has the
  same gap as `err1`.

**Proposal:** extend #1462 by this case and limit the requirement here
to the normal program end.

### 2. #1460 is a prerequisite that no change implements

- Task 4.1 only verifies the migration of the two serial readers.
- `string-memory-management` describes it "as part of the arena
  migration", but its proposal integrates that change after this one.
  The dependency is circular. The migration plan here says the step can
  come first, but no task does the work.

**Proposal:** add a task with its own commit before 4.2 and adjust the
wording in the string design and in
[#1460](https://github.com/fubar-coder/bb2-c/issues/1460).

### 3. The task analysis omits CreateThread

- [rithreadlib](../../../libs/userlibs/rwe/rithreadlib.c) runs Blitz code
  in a separate process that shares the program's globals. If that code
  calls a procedure with local strings, it uses `newmem`, `localloc` and
  `freelast` on memlib's single list stack.
- The spec allows these entries on the program task only. Such threads
  were unsafe before this change too, but the design names only
  `brexxlib` as a second task.

**Proposal:** state explicitly that local entries on a thread are
unsupported and note it in the library documentation.

## Additions

### 4. The proposal gives only the favourable memory figure

| Model, chosen layout | Memory compared with individual blocks | Files that need more |
| --- | ---: | ---: |
| Blank lines as separate strings (in the proposal) | +4.83% | 93 of 118 |
| Shared empty string (as planned) | **+14.94%** | **118 of 118** |

The second figure appears only in the design. It describes the planned
final state and belongs in the proposal.

### 5. Known costs have no limit

- **Code size.** The linked memlib grows from 920 to 2,420 bytes in the
  [private-frame prototype](pool-bench/procedures/scope.md), without the
  sized interface and error recovery. Every program that links memlib
  pays for it. Neither the proposal nor the acceptance limits mention it.
- **Empty local list.** `scratch` takes 3,307 cycles instead of 3,050 on
  the standard A500, about 8% more. The design reports only the saving
  against the previous prototype. Name this as accepted or set a limit.
- **Time under Forbid.** `globfree` will search the global list with task
  switching disabled. At an estimated 50 cycles per block, 5,000 blocks
  take about 35 ms on an A500. This is an estimate, not a measurement.
  Task 5.1 reports the longest walk but sets no limit.

### 6. A statement in the string design no longer holds

Its section 2 says `globfree` needs no check for the shared empty string
because it calls `locfree`. With section 5 here, `globfree` uses the
global header directly. Put the check in both paths or in a helper that
both use.

## Minor points

- **Size zero.** The behaviour of the legacy entries is unspecified.
  `localloc(0)` returns a valid pointer today, and `AllocMem(0,...)` in
  `banklib` passes the zero through. The [prototype](pool-bench/procedures/legacy.c)
  stops with an error instead.
- **Failure of globalloc in a procedure.** The local lists stay allocated
  today. With the target list passed explicitly, `err1` would presumably
  free them. Specify this and record it as a deviation in task 4.4 or 4.5.
- **Release after `$C006`.** `globfree` has no effect then today. Keep
  that in the spec and define what applies to `FreeObject`.
- **Untracked files.** The design links to `pool-bench/` (about 1.3 MB),
  `sizing.cmake` and `sizing-files.txt`, none of which is committed.
  D-050 asks for them in the commit.

## What was checked

- `openspec validate memlib-object-allocator --strict` passes.
- Both variants of the sizing model were run again with
  `-DDIRECT_HEADER=16 -DEXTRA_BYTES=1`, with and without
  `-DSHARED_EMPTY=ON`. The totals match the design.
- The host tests of the pool core and of the class layouts pass with ASan
  and UBSan. Leak detection was off.
- The A500 measurements were not repeated. Figures quoted in the design
  were compared with the reports by sampling.
- Findings 1, 3 and 6 and the minor points come from reading the code and
  texts. None was reproduced in a test.
