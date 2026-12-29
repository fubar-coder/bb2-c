# Response to the second review

The [review](review-2.md) covers the design before implementation.
All six findings have a design decision and an owner. The measurements
below cover models and prototypes. The [implementation tasks](tasks.md)
remain open, including the checks against the complete linked library.

## Findings

| Item | Decision and verification |
| --- | --- |
| 1. Live recording and cleanup | [Normal exit](specs/libs/object-memory/spec.md#requirement-normal-program-exit) runs client finalizers first. Callers must stop competing users before explicit free-all. [#1462](https://github.com/fubar-coder/bb2-c/issues/1462) now covers both exhaustion on the input task and loss of live tape events through program-task error cleanup or `$C006`. Tasks 4.8 and 4.10 cover successful concurrent use and normal shutdown. The [synchronous tape check](pool-bench/procedures/scope.md#which-state-can-be-private) did not exercise either failure. |
| 2. Serial readers | Task 4.1 implements [#1460](https://github.com/fubar-coder/bb2-c/issues/1460) in a separate commit before 4.2 enables legacy pooling. The exact length at offset -4 survives the migration. Both readers query the remaining fixed buffer at a3, including the terminator. Task 4.2 repeats the [serial checks](specs/libs/object-memory/spec.md#scenario-bounded-serial-input-with-a-prefix) with both storage paths. The [arena migration](../string-memory-management/design.md#4-only-the-active-arena-buffer-is-writable) later adapts the same query. |
| 3. CreateThread | The [program task owns the local stack](design.md#5-protect-shared-state-across-tasks). Workers cannot use local entries, including implicit procedure prologues and exits. Task 4.10 covers both library manuals, successful global access and shutdown order. |
| 4. Memory cost | The [proposal](proposal.md#string-storage-estimates) now compares both empty-string policies. Task 5.2 repeats the model. The saving from sharing empty strings is separate from the cost of pooling. |
| 5a. Linked size | The [current library](pool-bench/procedures/README.md#exec-calls-and-limits) occupies 920 bytes. The [private-frame prototype](pool-bench/procedures/scope.md#cost-of-the-local-list-stack) occupies 2,420 bytes before the sized interface, error recovery and new global table. Tasks 5.1 and 5.5 enforce [4,096 bytes](design.md#acceptance-limits) for the complete linked text, data and BSS together. |
| 5b. Empty list | Tasks 1.2 and 5.1 limit the standard A500 median for `btemps.scratch` to 110% of the current port with the regular compiler. The [current](pool-bench/procedures/cycles.tsv) and [private](pool-bench/procedures/scope-cycles.tsv) samples give 3,050.1 and 3,306.5 cycles per call (+8.4%). Use the `stock` rows for Private and the [three-boot calculation](pool-bench/procedures/README.md#reproduction). |
| 5c. Time under Forbid | Tasks 4.4, 4.5 and 5.5 cover [64 global chains](design.md#global-block-lists), [32 comparisons per section](design.md#resume-global-searches-after-32-comparisons), cursor repair, collisions and integrated timing. See the comparison below. |
| 6. Shared empty string | Both [memlib](design.md#sized-objects-below-the-cutoff) and the [string design](../string-memory-management/design.md#2-keep-the-variable-layout-and-share-the-zero-capacity-empty-string) specify the address check when the singleton is introduced. A common helper checks before either legacy list lookup. `FreeObject` checks before reading the marker. Private zero-capacity strings remain releasable. |

## Minor points

- **[Zero bytes](specs/libs/object-memory/spec.md#requirement-zero-byte-requests).**
  Tasks 1.1 and 4.2 preserve distinct releasable addresses for successful
  legacy calls, including banklib. Task 2.3 requires NULL for `AllocObject(0)`.
- **[Failed globalloc inside a procedure](specs/libs/object-memory/spec.md#scenario-global-allocation-fails-inside-a-procedure).**
  Task 4.6 tests unwinding nested local frames and draining all global
  chains before `SetErr`. The global frame stays usable and independently
  owned sized objects survive. Record the change from leaked locals as a deviation.
- **[Late releases](specs/libs/object-memory/spec.md#requirement-release-after-teardown).**
  Task 4.7 checks that `locfree`, `globfree` and `FreeObject` return
  without reading freed storage after free-all or finalization until reinit.
- **Review material.** Include [pool-bench](pool-bench/README.md), the
  [sizing script](sizing.cmake), [input manifest](sizing-files.txt), review
  and response in the change commit. A checkout needs a local CD extraction
  to rerun the model. The manifest contains paths and digests only.

## Evidence for 5c

The [experiment](pool-bench/global/README.md) isolates insertion and
removal of 5,000 global blocks with 22-byte payloads on the standard
cycle-exact A500. All variants keep an eight-byte header and use only its first longword for list operations. The [updated legacy layout](design.md#legacy-block-header) preserves both the stride of the event slots and their link positions.
The timing excludes allocation, slot return and device I/O.

| Variant | Cycles per insert | Oldest-first drain | Newest-first drain | Longest observed protected section |
| --- | ---: | ---: | ---: | ---: |
| One list (`plain`) | 369 | 78.226 s | 0.338 s | 31.263 ms |
| 64 lists (`h64`) | 496 | 1.653 s | 0.450 s | 0.626 ms |
| 64 lists, 32 comparisons (`cut64`) | 571 | 2.440 s | 0.547 s | 0.441 ms |

The extra work in `cut64` bounds comparisons even when addresses collide.
The elapsed time also depends on the number of paused searches whose
links need repair. An outer `Forbid` can still prevent a task switch.
The measured peak is an observation. The [requirement](specs/libs/object-memory/spec.md#requirement-bounded-global-search-sections)
limits comparisons per section.

In the [raw timings](pool-bench/global/timings.tsv), select `batch=layout`,
`profile=standard`, `n=5000` and `order=fifo` or `lifo`. Use the median
`detach_ticks` of the three `trace=0` runs for elapsed time. The peak
comes from the maximum FIFO `peak_ticks` in separate `trace=1` runs.
There are 709,379 timer ticks per second and ten CPU cycles per tick.
The [driver](pool-bench/global/run.cmake) and [reproduction commands](pool-bench/global/README.md#reproduction)
cover the alternatives and smaller workloads.

## Follow-up after the third review

The [third review](review-3.md) used the earlier task numbers. The list
work now precedes the dependent tasks. The references above follow the
new order. The [current estimates](proposal.md#string-storage-estimates)
use `-DMARKER_BELOW_CUTOFF=ON` instead of `-DEXTRA_BYTES=1`. Replaying
both policies saves 1,216 bytes in each model over the results below.
The change concerns 152 direct blocks whose rounded size falls by eight
bytes. Counts of allocations and files using more memory stay the same.

## Checks repeated for the original response

- The [118-file model](design.md#evidence-and-trade-offs) with
  `-DDIRECT_HEADER=16 -DEXTRA_BYTES=1` reproduced 1,328,512 individual
  versus 1,392,728 pooled bytes (+4.83%, 93 files larger). Adding
  `-DSHARED_EMPTY=ON` gave 1,090,912 versus 1,253,928 bytes (+14.94%,
  all 118 files larger). Both shared totals exclude the singleton.
- ASan and UBSan passed with leak detection disabled for the
  [pool core](pool-bench/README.md#reproduction),
  [15 class layouts](pool-bench/classes.md#how-to-reproduce-the-experiment),
  [variable areas](pool-bench/geometry.md#reproduction-and-limits) and
  [ten global list layouts](pool-bench/global/host.c). The list test
  includes two paused searches and immediate reuse of their predecessor.
- One additional boot per A500 profile with `'-DONLY=cut64;workers'`
  passed for the ordinary, traced and [two-task](pool-bench/global/worker.h)
  builds. Both workers reported `switch 3 1` and `failed 0`. The 5,000-block
  FIFO drain took 1,730,963 ticks on standard and 1,730,854 on Chip only.
  The corresponding traced peaks were 306 and 311 ticks. These spot checks
  are separate from the original timing series above.
- The procedure medians and the global comparison were recomputed from
  the archived samples. The complete procedure and alternative-list
  benchmarks were not rerun for this response.
