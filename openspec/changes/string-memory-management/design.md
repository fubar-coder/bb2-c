# Design

## Context

See [the proposal](proposal.md) for the ownership bug in #1455. Today
`dolet2` in `programs/blitz2/src/tokens2.c` selects a local or global
assignment by the first variable in the path. A pointer's storage tells
us nothing about its target. The expression evaluator already does
something worth preserving. It lets a called Function build its result
directly at the caller's current position in the string work area
(`procenter`, `procresult` in `eval.c`).

## Goals / Non-Goals

Preserve BB2 value semantics, raw access to variable contents and the
evaluation order of expressions. Reduce fragmentation and avoid temporary
allocations and copies on the A500, including in nested calls.

[The memlib change](../memlib-object-allocator/design.md) owns the general
allocator. This change uses it. String v2 library parameters, garbage
collection, reference counting, copy-on-write and a builder that defers
copying literals are outside this change. So is #1456.

## Decisions

### 1. Let the owner determine the lifetime

Use one allocation domain for persistent strings throughout a program.
Many physical pools can serve it. All paths that create, resize or free a
given string use the same allocation family, including ordinary assignment,
compilerlib's direct paths and `MaxLen`. A variable owns its allocated
buffer. The port's `memlib` owns the shared empty string for the life of the
program. A pointer can change a variable without acquiring ownership
of its contents.

| Storage | Owner and release |
| --- | --- |
| Global or Shared variable, including a field | Survives the call. Release on replacement, explicit release or program end. |
| Local variable or local NewType field | The owning invocation releases the current contents on exit. |
| Array or List element | Release owned string fields before discarding the element storage, including on re-dimensioning. |
| Statement or Function string parameter | The call owns an independent writable copy and releases it on exit. |
| Pointer parameter | The caller's target retains its own lifetime, even after assignment through the pointer. |

Keep local memlib lists for containers and existing third-party users.
Use the runtime extent for arrays and the backing slots for Lists.
`KillItem` can leave data in a free slot, so walking only the active
chain would miss strings. Follow embedded fields, never pointer targets.
Each recursion level owns its own copies. A pointer to a departed local
remains invalid.

Route normal ends and early returns through the same cleanup after
preserving the return value. Extend the unwind from
[#1466](https://github.com/fubar-coder/bb2-c/issues/1466) to release
strings owned by abandoned calls, including parameter copies, before
their storage goes away. Recover the handler's saved builder state
and preserve surviving values. Program termination and debugger aborts
must still release all backing allocations. Keep the existing frame and
parameter offsets and avoid adding cleanup to procedures without strings.

### 2. Keep the variable layout and share the zero-capacity empty string

The variable contains the address of the characters. Capacity is a long
at offset -8, length a long at -4 and the byte at `chars[length]` is
zero. Embedded zeros remain part of the length. For an owned buffer,
reserve and release `capacity + 9` bytes starting at the header, as in `struct bb_strmem`,
`strings2lib.c` and `maxlenlib.c`. For capacities through 86, memlib
reserves its own marker after the buffer, including on direct fallback.
Capacity 87 requests 96 bytes and starts the direct range without a
marker. Use the original capacity even after shortening the string.
Neither markers nor padding change the caller's count.

For a zero-length result and a null destination, use the empty string
provided by `memlib`. Its header holds capacity 0 and length 0, followed
by one NUL byte. The terminator is outside the capacity, so the usual
capacity check forces a private allocation even for one character.
The same rules apply to computed results and compilerlib's direct
assignments.

| Case | Result |
| --- | --- |
| Never assigned | A null pointer and no allocation. |
| Assign `""` to a null variable | Point at the shared NUL byte without allocating a buffer. |
| Assign `""` to a non-null variable | Retain its address and capacity. The length and terminator are both zero. |
| Assign a nonempty value to a shared empty variable | Allocate a private buffer for that variable. |
| `MaxLen a$=n` with positive n | An empty private writable string with capacity n. |
| `MaxLen a$=0` | Release any owned buffer and clear the variable. |

After `a$=""`, `&a$` still addresses a NUL byte. The original `sortlib`
also expects to read the length at -4 even for empty array elements
(#276). Empty variables may have equal addresses. Before writing through
`&a$`, `Poke`, inline assembler or an OS call, the program must reserve
enough capacity. Writable buffers stay independent after a copy.

Only `memlib` checks for the shared object on release. `maxlenlib`,
`strings2lib`, compilerlib and scope cleanup pass every non-null buffer
they release to the usual free entry for its allocation family. In
`memlib`, compare the supplied header address with the shared object's
header in `FreeObject` before reading the trailing byte and in a common
helper for `locfree` and `globfree` before checking list membership.
Return immediately on a match. The global entry selects its own stable
list header independently of the current local frame. An individually
allocated empty string with capacity 0 has a different address and must
still be freed. Keep the shared object in writable memory because an
empty assignment can rewrite its zero length and terminator.

### 3. Give each active builder one contiguous view

Use one shared growable character arena. Start with 32 bytes when only
arena-aware string code uses it. If the compiled program uses the legacy
string ABI, start with the configured **String Buffer** size (default
10,240 bytes). This is a program option. `MaxLen` controls one variable.

Allocate stable view descriptors from the object allocator. A parent
pointer, base offset and current offset take 12 bytes on the 68000.
Keep the lower bound even when the active cursor lives in a3. A rewind
must stay at or above the view's base. The character buffer contains
only data, so its growth leaves the descriptors at their original
addresses and consumes no extra descriptor space on the CPU stack.

For `r$=a$+f{}+b$`, capture the characters of `a$` before calling
`f{}`. Start the child view at the parent's cursor. The Function can
discard its own scratch space and write its result at that base. On
return, advance the parent to the child's result end, excluding the
trailing zero, and release the child view. Append `b$` there. An empty
return advances by zero. No copy crosses the return boundary.

A chain of simple operands uses one builder. Sibling calls can reuse a
descriptor. Reset scratch views without disturbing the parent's prefix.
Keep the existing direct paths where applicable. Otherwise copy the
completed result into the destination, reusing its capacity where safe.
The arena keeps its buffer for the next expression. Moving that buffer
into a variable would take it away from other views.

### 4. Only the active arena buffer is writable

Before a controlled write, check the required extent including any
terminator and guard the arithmetic against overflow. If necessary,
allocate a larger contiguous buffer, copy the live prefix and publish
the new base. Restore cursors from offsets, including saved values of
a3. Failed growth must leave the live prefix intact.

Previously issued read pointers can still designate the old buffer.
Keep superseded buffers read-only until the outermost evaluation that
can still use them finishes, then release them together. Include values
retained across nested calls or statements, such as a Select operand.
A child return alone cannot establish that earlier pointers have expired.
Growth by doubling is a candidate for measurement.

Re-resolve writable arena addresses against the active base before a
call. While a legacy routine holds a raw output pointer, keep that
buffer fixed. Retaining an old buffer protects readers only. A write to
it would never reach the active result.

#### StringWorkRemaining

Implement [#1460](https://github.com/fubar-coder/bb2-c/issues/1460)
in a separate first commit while the work area is still fixed.
[Legacy pooling](../memlib-object-allocator/design.md#stringworkremaining)
keeps the original length at `sbuf - 4`. A writable view can end before
the allocation does and a retired buffer can still be readable. The
readers need the string runtime to distinguish these cases.

Add internal token `$C602` to [strings1lib](../../../libs/acidlibs/strings1lib.c)
after `$C600` and `$C601`. Advance the exclusive upper bound to `$C603`.
Keep the existing init value and `workstart` convention. Use an internal
library call (`BLITZ_ALIBJSR`) in each reader. Expose no BASIC command.

At initialization, `strings1lib` saves the start and exclusive end of
the fixed work area using the requested buffer size. Keep these bounds
separate from the `workstart` base that nested expressions can temporarily
move. A pool marker and allocation padding are outside the writable range.

The internal `StringWorkRemaining` entry takes only the output cursor in
a3. It returns an unsigned byte count in d0.l and preserves every other
data and address register, including a0 and a3. Compare addresses as
unsigned values before subtracting. For `start <= a3 < end`, return
`end - a3`, including space for the terminating zero. Otherwise return
zero, including for an unknown worker buffer. Task-specific work area
selection belongs to [#1464](https://github.com/fubar-coder/bb2-c/issues/1464).

Both readers call the entry directly. Drop their `BL_LA0` load of the
buffer base and the read at `sbuf - 4`. Keep `strings1lib` as a linked,
initialized dependency through the internal call. In `ReadSerialString`,
use or save the unit in d0.w before the query overwrites d0.

| Bytes returned | What the reader may do |
| --- | --- |
| 0 | Return length zero with a3 unchanged. Consume no input and write nothing, even a terminator. |
| 1 | Consume no input. Only the terminator fits. |
| n > 1 | Accept at most `n - 1` characters. Leave excess input pending. |

With space for a terminator, `seriallib`'s `ReadSerialString` leaves a3
after the last character for the compiler to write the zero.
`riseriallib`'s `SerialReadString` writes the zero itself and leaves a3
on it. Check for zero space before subtracting one in either reader.

In the same commit change the [RWE fixture](../../../libs/tests/rwe/riseriallib.c)
to use the query in place of its synthetic length at `SBUF - 4`.
Run the #256 and #1161 regressions for pooled, direct fallback and
odd-sized direct buffers. Vary a0 independently, verify register
preservation and check that either reader used alone pulls in and
initializes `strings1lib`. Test a3 at the start, after a live prefix,
on the last byte, below the start, at and beyond the exclusive end
and in an unknown worker buffer. Check oversized reads, pending input,
guard bytes, the prefix, final a3 and termination.

When the arena replaces the fixed buffer, keep the same entry and
reader code. Query the active writable view for the calling task.
Repeat the tests after growth and relocation. Reject cursors into
a retired buffer even while earlier readers can still use it. A cursor
inside the allocation but outside the active view also returns zero.
Keep the view fixed during each reader call.

#### Work areas in worker tasks

[CreateThread workers can overwrite the main task's string work area
(#1464)](https://github.com/fubar-coder/bb2-c/issues/1464). A worker
starts with its own a3, but `workstart` reloads the base from a slot
relative to the shared a5. Nested expressions also save and restore
that slot. When designing the arena, account for the calling task
both when selecting the writable view and when saving and restoring
its base. Registering buffer bounds for #1460 alone cannot isolate
the writes. Test a worker expression while the main task holds a live
prefix and verify that the main task can finish its string intact.

### 5. Use the calling convention to distinguish values and variables

- **Statements and Functions.** Supply address and length. For
  `s{a$}` the source can be the variable's characters. For
  `s{"x"+a$}` it is the finished view. Both produce the same private
  parameter copy. Preserve the earlier value in `s{a$,changeA$()}`
  if a later argument can modify it. An arena offset protects against
  relocation, but cannot preserve a variable overwritten by another call.
- **Legacy BlitzLibs.** Keep the register, length stack and a3 conventions.
  Materialize ordinary string arguments together in source order. For
  `Replace$("a"+a$,b$,c$)`, the search argument bounds the first
  argument and output starts after the arguments. `FileRequest$` and
  `ASLFileRequest$` reuse the title's position for their result.
  Their `BL_VARPTR | BL_STRING` path and file arguments point at real
  variable buffers with capacity at -8. An ordinary argument has no such
  header guarantee. Treat unknown libraries conservatively.
- **Future String v2.** A read-only ByVal span can carry address and length
  for the call. ByRef needs the variable's address so it can replace the
  allocation. A builder can receive output directly. These are design
  constraints for later work, with no new public ABI in this change.

### 6. Keep the CD path and test the pointer case separately

The new string storage requires the port's `memlib` with sized allocation
and release and the shared empty string. The CD's `memlib` lacks these
features and cannot be paired with the new string routines. The original
string routines work with either `memlib` through the legacy entries.
With the CD's `memlib`, retain the nine-byte allocation for a first empty
assignment. Verify the complete CD path, including work area initialization.

Test complete port and complete CD builds separately. The migrated
`seriallib` and `riseriallib` require the port's `strings1lib`. The CD
version has no `$C602`. Since the compiler resolves internal calls on
first use of a library, even a different command can pull in the missing
token. Check this with a mixed build and document the limitation in
[the library deviations](../../../docs/libs/deviations.md) and
[the riseriallib notes](../../../docs/rwelibs/port/riseriallib.md).

Keep allocation, assignment, `MaxLen`, compilerlib's direct paths and
cleanup in the same allocation family for each buffer. Release blocks
from `AllocObject` through `FreeObject` even when Exec supplied them
individually. Legacy blocks can also occupy pool slots.

The updated `string-direct-paths` decision (commit `e52c9383d`) keeps the
work area wherever a concatenation has a pointer in an operand or target.
With Exec, `*p\name=a$+b$` took 5,374 cycles with fresh storage versus
2,160 with the work area. Re-evaluate allocation, copy, then release
with the pool, inside and outside procedures. Preserve the original
operand values when aliases coincide. Fixing #1455 is independent of
that performance decision.

## Open: strings in one list of the program

A leaning, still to be clarified. Every string of the runtime in one doubly linked list, used only to free what is left at
the end of the program. It takes 4 bytes more for each string than today's header and
needs no search when a string is freed.

## Risks / Trade-offs

- **Shared empty string.** Assign empty results to two fresh variables.
  Verify zero capacity, zero length, a readable NUL and no per-variable
  allocation. Starting each time with both variables sharing the object,
  try `MaxLen a$=0`, `MaxLen a$=1` and `a$="x"` separately. Verify that
  `b$` keeps its address and contents in all three cases. Exercise
  `FreeObject`, `locfree` and `globfree` in the port's `memlib`. Each
  must ignore the shared header and release a separately allocated
  zero-capacity buffer from its own allocation family. Include scope
  cleanup and calls through the original string routines.
- **Pre-existing raw pointers.** Exercise growth during later arguments,
  successive growths and nested returns. Check the original prefix, empty
  results, the lower bound and release of retired buffers.
- **Legacy writes have no universal bound.** The configured initial size
  preserves the previous reserve. It cannot guarantee that an unknown
  library will fit. Check known output requirements before exposing a3
  and test original and third-party calling conventions.
- **Lost ownership or double release.** Test #1455 with
  `compiler-ptr-string-list` and an initially unallocated global, a
  caller's local passed by pointer, recursion, local fields, arrays,
  inactive List slots, early returns, `SetErr` and program termination.
  Check memory during repeated calls as well as after exit.

## Migration Plan

Integrate after the allocator and direct paths. Start with
[the fixed-buffer query](#stringworkremaining), both serial readers,
their fixtures and compatibility checks. Name changed library files
and linked programs in `PREV_INTENDED` for that commit. This completes
#1460. Repeat the checks against the active view when integrating the
arena. Verify the two allocation families separately with error checking
on and off. Compare values, raw writes, allocation counts, peak memory
and A500 cycles for `bproc`,
`bstr`, nested builders and many live strings. Name changed results in
`PREV_INTENDED`. Switch each creation path together with all corresponding
release paths so the same pairing also holds on rollback.
