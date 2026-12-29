# Response to the third review

The [third review](review-3.md) identified a compatibility blocker in
the proposed legacy header. The revised design preserves the exact
length that existing libraries read. All four findings and three minor
points have a disposition below. The [tasks](tasks.md) describe the
work still to implement and test.

## 1. Preserve the NEWTYPE size

[staticslib](../../../libs/acidlibs/staticslib.c) publishes the payload
address returned by `localloc`. Both `getvarsize` and `GetListItem` in
[rilinkedlistlib](../../../libs/userlibs/rwe/rilinkedlistlib.c) read the
word two bytes before that address and subtract eight. A pool pointer
or a rounded allocation size there would give the wrong copy length.

The [eight-byte legacy header](design.md#legacy-block-header) keeps
the plain next pointer and the exact payload size plus eight. For up
to 87 payload bytes, memlib puts the pool offset after the payload.
A direct allocation in that range carries a zero marker. From 88 bytes
onward, the allocation always comes from Exec and needs no marker.
This keeps the published address and alignment without an extra prefix
in `staticslib`.

| NEWTYPE bytes | Length at payload − 4 | Word at payload − 2 | Size read by rilinkedlistlib |
| ---: | ---: | ---: | ---: |
| 0 | 8 | 8 | 0 |
| 8 | 16 | 16 | 8 |
| 90 | 98 | 98 | 90 |

The [existing fixture](../../../libs/tests/rwe/rilinkedlistlib.c) writes
the size word itself. To test the actual contract, [task 1.3](tasks.md#1-establish-the-baseline)
runs the three libraries together before changing memlib. It also
audits other header reads, including the two original-only tests named
in the review. [Task 4.9](tasks.md#4-route-legacy-lists-through-the-allocator)
repeats the [same cases](specs/libs/object-memory/spec.md#scenario-newtype-size-remains-exact)
with pooling enabled and forces a small direct fallback. Compare both
global and local variables, including copies between unequal sizes.
Check the untouched tail of a larger destination and the neighbors of
a smaller one.

## 2. Implement the global lists before their users

In the [reordered tasks](tasks.md#4-route-legacy-lists-through-the-allocator),
4.4 introduces all 64 heads and 4.5 adds the 32-comparison sections
and cursor repair. These were 4.9 and 4.10 in the reviewed draft.
Error cleanup in 4.6, teardown in 4.7 and private frames in 4.8 can
then rely on those mechanisms. The [second response](review-2-response.md)
uses the current numbers. Tasks 4.5 and 5.5 repeat the
[list experiments](pool-bench/global/README.md) with the integrated code.

## 3. Distinguish the last frame pop from full teardown

| Operation | State afterwards | Verification |
| --- | --- | --- |
| [Pop the global frame](design.md#popping-the-global-frame) | All 64 chains, buckets and empty pools are gone. Live sized objects remain usable. Either `newmem` or init restores an empty global frame and preserves their tracking. | Task 4.11 checks Z clear on the pop and Z set on a second empty pop. With no sized objects, both [systest](../../../libs/tests/systest.c) cases require all memory back before init. |
| [Free-all or finalization](design.md#inactive-allocator) | All storage is released. Until successful init, releases do nothing, `AllocObject` returns NULL with Z set, and `newmem`, `localloc` and `globalloc` on the program task raise the out-of-memory error. | Task 4.7 checks for stale reads, double frees, repeated cleanup and writes through address 4. |

The [global pop scenarios](specs/libs/object-memory/spec.md#requirement-global-frame-removal)
also cover a pool shared with a sized object and a live direct sized
object. Task 4.11 checks release without a frame and survival across
each way of restoring the frame.

## 4. Assign worker exhaustion to a separate issue

The [task contract](specs/libs/object-memory/spec.md#requirement-concurrent-task-calls)
allows successful global calls from another task. Only the program
task may use local entries or unwind program scopes. Legacy allocation
failure on any other task remains unsupported. The allocator change
adds no task check to `err1` and keeps the existing legacy failure
convention. [Task 4.10](tasks.md#4-route-legacy-lists-through-the-allocator)
documents the restriction and checks normal shutdown.

[#1463](https://github.com/fubar-coder/bb2-c/issues/1463) tracks
exhaustion in a running `CreateThread` worker.
[#1462](https://github.com/fubar-coder/bb2-c/issues/1462) covers input
task exhaustion and cleanup during recording or playback. If a worker
or the input task runs out of memory, cleanup can run there and raise
`TRAP #0` outside the program task's `SetErr` handler.

## Minor points

- **String ownership.** The [string design](../string-memory-management/design.md#6-keep-the-cd-path-and-test-the-pointer-case-separately)
  pairs `AllocObject` with `FreeObject` even for direct Exec storage.
  Blocks on a legacy list can also occupy pool slots.
- **Serial readers.** Task 4.1 implements [#1460](https://github.com/fubar-coder/bb2-c/issues/1460)
  before enabling legacy pooling. [StringWorkRemaining](design.md#stringworkremaining)
  takes only a3 and returns the writable byte count including the
  terminator in d0.l. It preserves all other data and address registers.
  Outside the known buffer it returns zero and neither reader consumes
  input or writes a byte. One remaining byte allows only the terminator.
  Selecting the correct work area for a worker belongs to
  [#1464](https://github.com/fubar-coder/bb2-c/issues/1464).
- **Empty procedure cost.** Task 4.8 repeats `btemps.scratch` as soon
  as private frames are integrated. Task 5.1 checks the complete
  library against the [acceptance limits](design.md#acceptance-limits).

## Evidence for the empty procedure cost

The review quotes 3,306.5 cycles for the [earlier private-frame
prototype](pool-bench/procedures/scope.md). For the selected
[C variant 4](pool-bench/procedures/direct.md#effect-on-pooled-requests-and-compiled-programs),
the archived measurements give the following medians on the standard A500.

| Build | Cycles per call | Source |
| --- | ---: | --- |
| Current port | 3,050.14 | [current, btemps, scratch](pool-bench/procedures/revised-procedures.tsv) |
| Variant 4 | 3,292.96 | [4, btemps, scratch](pool-bench/procedures/direct-procedures.tsv) |

Recomputing the [three-boot medians](pool-bench/procedures/README.md#reproduction)
from the raw ticks gives a 7.96% increase and about 62 cycles of
headroom under the 10% limit. These are prototype results. The final
comparison must include the global frame check in `freelast` and use
the unrounded baseline from task 1.2 with the regular compiler.
