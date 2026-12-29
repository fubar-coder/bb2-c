# Response to the fourth review

The [fourth review](review-4.md) raised four points. The revised plan
addresses all four. Implementation starts after the program task's
[SetErr recovery work in #1466](https://github.com/fubar-coder/bb2-c/issues/1466).
For the allocator review, assume that recovery contract is available.
The design of the error handler itself is outside this review.

## 1. Enable legacy pooling only when every release path is ready

[Tasks 4.2 through 4.7](tasks.md#4-route-legacy-lists-through-the-allocator)
now describe one change of the block format. Task 4.2 prepares allocation.
The commit that first publishes a marked legacy block must also handle
explicit release, scope exit, error unwinding, the last frame pop and
teardown. This prevents a pool slot from reaching `FreeMem` and ensures
that individual blocks go back with the original rounded count.

Task 4.5a implements the [last frame pop](design.md#popping-the-global-frame)
immediately after the global heads and cursor repair. It returns every
empty pool, including earlier reserves. Both [systest](../../../libs/tests/systest.c)
checks must balance before the next init when no sized objects survive.
Run `libs_emulator` before and after the switch. Task 4.11 keeps the
extended state tests, so the existing task numbers remain usable.

## 2. Correct the direct allocation count

[Remove a middle block](specs/libs/object-memory/spec.md#scenario-remove-a-middle-block)
now requires **112 bytes** for the 96-byte object. [Task 2.2](tasks.md#2-add-the-sized-interface-and-individual-blocks)
checks the same count on allocation and release for all three boundary cases.

| Requested bytes | Marker on the direct path | Bytes including the 16-byte header | Exec count |
| ---: | --- | ---: | ---: |
| 95 | One zero byte | 112 | 112 |
| 96 | None | 112 | 112 |
| 97 | None | 113 | 120 |

## 3. Move the query to the string change

The [legacy header](design.md#legacy-block-header) still records the exact
payload size plus eight. Neither the marker nor padding contributes to
the size at `sbuf - 4`. Task 4.1 checks both **unchanged** serial readers
before the switch and repeats [the bounds check](specs/libs/object-memory/spec.md#scenario-bounded-serial-input-with-a-prefix)
with pooled, fallback and odd-sized direct work areas.

[Issue #1460](https://github.com/fubar-coder/bb2-c/issues/1460) and the
[string design](../string-memory-management/design.md#stringworkremaining)
now place the query, both readers and the RWE fixture in the first
commit of `string-memory-management`. That commit uses the fixed buffer.
The arena later supplies the active writable view through the same call.

- `StringWorkRemaining` uses internal token `$C602` in `strings1lib`.
  The exclusive upper bound becomes `$C603`. Both readers use `BLITZ_ALIBJSR`.
  Only a3 is an input. Only d0 changes, returning the writable byte count
  including the terminator.
- The [compatibility checks](../string-memory-management/design.md#6-keep-the-cd-path-and-test-the-pointer-case-separately)
  cover the complete port and complete CD builds. The migrated serial
  libraries require the matching port `strings1lib`. The CD version
  lacks the token. Test and document this mixed-library restriction
  when migrating the readers.

## 4. Define the two failure cases

**Active allocator without a legacy frame.** After the last pop,
`locfree` and `globfree` ignore their arguments without reading storage.
On the program task `localloc` and `globalloc` raise “Out of Memory!”
without trying to allocate. Sized calls still work. If `newmem` cannot
obtain the first bucket, the frame stays absent and live sized objects
survive. [Task 4.11](tasks.md#4-route-legacy-lists-through-the-allocator)
tests [this state](specs/libs/object-memory/spec.md#requirement-active-allocator-without-a-legacy-frame)
separately from [full teardown](specs/libs/object-memory/spec.md#requirement-release-after-teardown).

**Bucket growth with live frames.** A failed `newmem` publishes no frame
and takes the same error path as a failed legacy allocation. Under the
[assumed recovery contract](specs/libs/object-memory/spec.md#requirement-unwind-to-a-live-seterr-handler),
tasks 4.6 and 4.6a check the state inside the handler. Abandoned local
lists are gone. Globals, surviving locals and independently owned objects
remain usable. On legacy exhaustion all empty pools go back to Exec.
The tests also check subsequent calls and final memory balance in both
runtime modes.

## Verification and scope

The [migration plan](design.md#migration-plan) supersedes the earlier
responses on the timing of #1460 and the lifetime of global blocks
after a caught error. The [baseline](tasks.md#1-establish-the-baseline)
will be measured after #1466. The existing [prototype measurements](pool-bench/procedures/direct.md)
remain estimates for the integrated library. The size and cycle limits
still apply.

`openspec validate memlib-object-allocator --strict` passed for the
revised plan. The string change has a proposal and design. Its spec
and tasks are still pending. No new allocator implementation, emulator
run or benchmark was part of this response.
