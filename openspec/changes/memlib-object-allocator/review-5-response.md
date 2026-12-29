# Response to the fifth review

The [fifth review](review-5.md) found one gap in the test plan.
Accepted. A slot can be released while its pool remains allocated.
A leaked slot or a write past a payload can also escape every check
at the Exec allocation boundary.

The [new requirement](specs/libs/object-memory/spec.md#requirement-regression-coverage-for-pooled-legacy-blocks)
covers both kinds of error. The [design](design.md#regression-checks-for-pooled-legacy-blocks)
explains how to observe the affected blocks while they are still live.

## What changes in the tests

| Case | Evidence required on the port |
| --- | --- |
| `newlocarr again` and `freest` | Verify that replacement releases the old array even on address reuse, and that the temporary string is gone immediately after release. A retained pool is allowed. |
| `CludgeSound` in both sound libraries | Check that the direct 333-byte sample is released and only the new 64-byte sample remains. Cover later replacements in a pool too. |
| `RTEZGetString` (#458) | Check both forms on success, empty input and cancellation. A lost buffer must be detected even when it fits in an existing pool. |
| Empty List (#59) | Keep dimension −1. The 32-byte payload follows the eight-byte header. The original write corrupts offsets 40 through 47 in a 48-byte slot. Check the marker, the seven spare bytes and a live neighbour before release. |

A test can trace live slots and releases. For a leak it can also repeat
the operation beyond a known supply of free slots. For example, with
one empty compatible pool and no other available slots, six 40-byte
requests fit in six 64-byte slots. If every cancellation leaks its
buffer, the seventh call must obtain more storage. A correct run can
reuse the first slot throughout.

## When to verify it

1. **Before changing memlib**, [tasks 1.3 and 1.3a](tasks.md#1-establish-the-baseline)
   inventory direct and indirect users of allocation counts, byte
   balances and guards for legacy payloads below 88 bytes. The cases
   above are starting points. Record both expected result changes and
   checks that could pass with a broken implementation.
2. **In the legacy switch commit**, [tasks 4.2a and 4.2b](tasks.md#4-route-legacy-lists-through-the-allocator)
   adapt the tests and their expected data. Keep Exec accounting for
   backing storage and final balance. Preserve CD observations, including
   the original leak in #458 and the guard failure in #59. Task 4.7 runs
   both library suites and the affected BASIC regressions.
3. **Before committing that switch**, task 4.7a requires each converted
   regression to fail for the intended reason with its fix temporarily
   disabled in isolation, then pass with the fix restored. Record both
   outcomes. [Task 5.3](tasks.md#5-measure-and-verify-integration)
   checks the results against the inventory.

## Verification so far

The revised allocator plan passes `openspec validate memlib-object-allocator --strict`.
The standalone host checks for the pool, global lists, pool sizes and
size classes passed with ASan and UBSan. The sizing replay reproduced
the [118-file estimates](proposal.md#string-storage-estimates), including
the 1,216 bytes saved by omitting the marker at and above 96 sized bytes.

The inventory and regression runs above remain implementation work.
The review's suggestion to check linked size at the switch is useful
as an early warning. The [acceptance limits](design.md#acceptance-limits)
still apply to the complete library in task 5.1.
