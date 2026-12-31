# Proposal

Status: a sketch. What is decided about it, and what is only proposed, is in
[design.md](design.md), "Decided" and "Proposed, not decided".

## Why

What a procedure or a block has taken has to be given back when it ends, on every
way out: at its end, through a Return or a Goto, and when a runtime error leaves it
for a `SetErr` handler. Today this exists for one resource only, the local memory
of memlib: a list of blocks for each procedure call, which `freelast` frees at the
end and seterrlib before a handler starts. Each block is in the list by itself, so
an explicit free searches the list, and a variable that gets another buffer changes
it. The strings of `string-memory-management` belong to their variables and need
a way of their own, also after an error. For files, windows or bitmaps a program
has nothing.

The idea: instead of `localloc` and `locfree`, a system built on that of `SetErr`, like
`defer` in other languages, with which the compiler can release memory or other
resources. It is a list with two pointers in each entry: a release routine, and what
describes the resource to be released.

## What Changes

This change is a framework; the gain comes with those who use it. The first
is to be `Defer`, then the local memory of a call, then the local variables; how these are
divided into changes is open (design, "Order of the work").

- **A list of cleanups.** An entry names a release routine and what it releases.
  The end of a scope runs the entries of that scope, the newest first; a runtime
  error runs all entries between it and the handler that takes it.
- **Local variables.** The compiler writes a table for each procedure and each NewType
  that says what has to be released and where it lies; one routine of the runtime works
  through all of them (agreed as the direction, to be confirmed by measurements).
- Programs that use none of it keep their code and their speed.
- **Fixes with it:** #1461 (a list a procedure does not need) and #1467 (the memory of a
  local array is not freed), during this change or after it.

## Not in scope

- **`Defer`, an extension of the port:** a feature of its own, to be
  revised here if it becomes the first part of this change. The
  compiler would make a routine of the deferred statement and enter it like every other
  cleanup, so the entry is designed with room for it. The groundwork is in the design.

  ```
  If ReadFile(0,"data")
    Defer CloseFile 0
    ...
  EndIf
  ```

- Freeing strings behind pointers when a scope ends: the program allocated what holds
  them and frees them itself.
- The format and the allocation of strings
  ([string-memory-management](../string-memory-management/proposal.md)) and the
  allocator ([memlib-object-allocator](../memlib-object-allocator/proposal.md)).
- Removing `localloc`, `locfree` and the local lists: libraries of others use them.

## Capabilities

### New Capabilities

- `compiler/scope-cleanup`: what is released when a procedure or a block ends or
  an error leaves it, and in which order.

### Modified Capabilities

- `libs/local-memory`: to be checked; the local lists become one kind of cleanup.
- `compiler/error-handlers` (added by `seterr-scope`): to be checked; cleanups run
  before a handler starts.

## Impact

- After [seterr-scope](../archive/2026-12-31-seterr-scope/proposal.md), whose stack of handlers and
  whose start of a handler it extends. Decided:
  the design of this change first, then `memlib-object-allocator` is
  measured against it and cut, then `string-memory-management` is built on it.
- [contradictions.md](../archive/2026-12-31-seterr-scope/contradictions.md) lists seven
  places where the plans of these two changes do not fit the recovery as built. None is
  settled. This change is expected to settle the first (how the strings of an abandoned
  call are found); the others are to be read again when the two changes are taken up.
- `programs/blitz2/src/` (procedure entry and exit), `libs/seterrlib`, memlib,
  `strings2lib`, the site.
